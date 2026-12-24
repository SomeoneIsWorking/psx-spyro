#include "spyro3/core/title_menu_draw.h"

#include "core.h"
#include "core/continue_row.h"
#include "guest_call.h"
#include "r3000.h"
#include "spyro3/core/front_end_facts.h"
#include "spyro3/core/save_screens.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace spyro3::title_menu_draw {
namespace {

using namespace front_end;

constexpr std::uint32_t kBeginDraw = 0x8001E460u; // (what to clear)
constexpr std::uint32_t kBeginFrontEnd = 0xDu;
constexpr std::uint32_t kSlotPanels = 0x8007AB24u;  // (lit slot or -1, y)
constexpr std::uint32_t kDrawText = 0x800202DCu;    // (string, centre x, y, 2 or 3 lit)
constexpr std::uint32_t kShadeColour = 0x8001FABCu; // the dark of the box under the frame
constexpr std::uint32_t kShadeBox = 0x8001FC90u;    // (left, right, top, bottom)
constexpr std::uint32_t kPictureById = 0x80027934u; // an animation's place in the table
constexpr std::uint32_t kAnimate = 0x80028378u;     // (a slot's animation, 0): its picture now
constexpr std::uint32_t kDrawPicture = 0x800289C8u; // (atlas record, x, y): its POLY_FT4
constexpr std::uint32_t kSlotPercent = 0x8007928Cu; // (slot image, 0): below 0 when empty

// The animation table, 8 bytes an entry with the picture at 2, and the atlas: u0, v0, clut, u1, v1,
// tpage.
constexpr std::uint32_t kAnimations = 0x8006C738u;
constexpr std::uint32_t kAtlas = 0x8006C788u;
constexpr std::uint32_t kEntryBytes = 8;
constexpr std::uint32_t kFramePicture = 0x44D;
constexpr std::uint32_t kSaveBox = 1000;
// The slots' animations, 8 bytes each with the picture shown at 3; a slot's icon is byte 4.
constexpr std::uint32_t kSlotAnimations = 0x8007F13Cu;
constexpr std::uint32_t kSlotIcon = 4;

// Strings of the overlay and the pause menu.
constexpr std::uint32_t kContinueText = 0x80069DE8u;
constexpr std::uint32_t kOptionsText = 0x80069DF4u;
constexpr std::uint32_t kNewGameText = 0x8007EEA4u;
constexpr std::uint32_t kLoadGameText = 0x8007EEC4u;

constexpr std::int32_t kMiddleX = 0x100;
constexpr std::int32_t kFrameY = 0x10;
constexpr std::uint32_t kShade = 0x18;
constexpr std::int32_t kStripTextY = 0x62;
constexpr std::int32_t kPickerY = 0x30;

constexpr std::int32_t kListX = 196;
constexpr std::int32_t kListY = 28;
constexpr std::int32_t kListStep = 19;
constexpr std::int32_t kAloneY = 42; // New Game and Options alone, in the middle of the frame
constexpr std::int32_t kAloneStep = 26;
constexpr std::int32_t kSaveX = 316;
constexpr std::int32_t kSaveY = 0x38;
constexpr std::int32_t kPercentDown = 0x14;

constexpr std::uint32_t kTextPlain = 2;
constexpr std::uint32_t kTextLit = 3;
constexpr std::uint32_t kBlinkMask = 0x1Fu;
constexpr std::uint32_t kBlinkLit = 0x16u;
constexpr std::uint32_t kDimmedColour = 0x404040u;

struct Option {
  spyro::MenuChoice choice;
  std::uint32_t text;
};
constexpr std::array kOptions{Option{.choice = spyro::MenuChoice::Continue, .text = kContinueText},
                              Option{.choice = spyro::MenuChoice::NewGame, .text = kNewGameText},
                              Option{.choice = spyro::MenuChoice::LoadGame, .text = kLoadGameText},
                              Option{.choice = spyro::MenuChoice::Options, .text = kOptionsText}};

// Rows of the frame's picture (256 x 96): a line at 16 parts the title bar off, one at 78 the two
// cells; from 18 to 77 there are only the sides.
struct Rows {
  std::uint8_t from;
  std::uint8_t to;
  std::uint8_t count;
};
constexpr std::array kOpen{Rows{.from = 0, .to = 0, .count = 16},
                           Rows{.from = 18, .to = 16, .count = 60},
                           Rows{.from = 18, .to = 76, .count = 18},
                           Rows{.from = 94, .to = 94, .count = 2}};
constexpr std::array kStrip{Rows{.from = 0, .to = 0, .count = 16},
                            Rows{.from = 18, .to = 16, .count = 60},
                            Rows{.from = 76, .to = 76, .count = 4},
                            Rows{.from = 18, .to = 80, .count = 14},
                            Rows{.from = 94, .to = 94, .count = 2}};

template <typename... Args> std::uint32_t call(Core &core, std::uint32_t entry, Args... args) {
  return psx::cpu::callGuestNowResult(
      core, "save menu", entry, static_cast<std::uint32_t>(args)...);
}

std::uint32_t atlasRecord(Core &core, std::uint32_t picture) {
  return core.mem_r32(kAtlas) + picture * kEntryBytes;
}

std::uint32_t recordOf(Core &core, std::uint32_t animation) {
  const std::uint32_t entry =
      core.mem_r32(kAnimations) + call(core, kPictureById, animation) * kEntryBytes;
  return atlasRecord(core, core.mem_r8(entry + 2u));
}

struct Size {
  std::int32_t width;
  std::int32_t height;
};
Size sizeOf(Core &core, std::uint32_t record) {
  return {.width = core.mem_r8(record + 4u) - core.mem_r8(record),
          .height = core.mem_r8(record + 5u) - core.mem_r8(record + 1u)};
}

// The POLY_FT4's corners: y at 0xA + 8 * corner, v at 0xD + 8 * corner, the top two first.
void keepRows(Core &core, std::uint32_t packet, std::uint8_t v, const Rows &rows) {
  for (std::uint32_t corner = 0; corner < 4; ++corner) {
    const std::int32_t down = corner < 2 ? 0 : rows.count;
    core.mem_w16(packet + 0xAu + corner * 8u, static_cast<std::uint16_t>(kFrameY + rows.to + down));
    core.mem_w8(packet + 0xDu + corner * 8u, static_cast<std::uint8_t>(v + rows.from + down));
  }
}

void drawFrameRows(Core &core, std::span<const Rows> pieces) {
  const std::uint32_t record = recordOf(core, kFramePicture);
  const Size size = sizeOf(core, record);
  const std::int32_t left = kMiddleX - (size.width + 1) / 2;
  call(core, kShadeColour, kShade);
  call(core, kShadeBox, left, left + size.width + 1, kFrameY, kFrameY + size.height + 1);
  const std::uint8_t v = core.mem_r8(record + 1u);
  for (const Rows &rows : pieces) {
    keepRows(core, call(core, kDrawPicture, record, left, kFrameY), v, rows);
  }
}

bool lit(Core &core) {
  return (core.mem_r32(kStepFrames) & kBlinkMask) < kBlinkLit;
}

void drawText(Core &core, std::uint32_t text, std::int32_t x, std::int32_t y, bool bright) {
  call(core, kDrawText, text, x, y, bright ? kTextLit : kTextPlain);
}

// The drawer reads a guest string: `text` in this call's own stack frame.
void drawHostText(
    Core &core, const std::string &text, std::int32_t x, std::int32_t y, bool bright) {
  constexpr std::uint32_t kFrameBytes = 0x40;
  constexpr std::uint32_t kText = 0x20;
  std::uint32_t &sp = core.r[psx::cpu::kSp];
  sp -= kFrameBytes;
  for (std::size_t i = 0; i <= text.size(); ++i) {
    core.mem_w8(sp + kText + static_cast<std::uint32_t>(i),
                i < text.size() ? static_cast<std::uint8_t>(text[i]) : std::uint8_t{0});
  }
  drawText(core, sp + kText, x, y, bright);
  sp += kFrameBytes;
}

void drawPicture(Core &core, std::uint32_t record, std::int32_t x, std::int32_t y, bool dimmed) {
  const std::uint32_t packet = call(core, kDrawPicture, record, x, y);
  if (dimmed) {
    const std::uint32_t colour = core.mem_r32(packet + 4u);
    core.mem_w32(packet + 4u, (colour & 0xFF000000u) | kDimmedColour);
  }
}

// FUN_8007AB24 for the one save, its box always around it.
void drawNewestSave(Core &core, std::uint32_t slot, bool selected) {
  const std::uint32_t box = recordOf(core, kSaveBox);
  const Size size = sizeOf(core, box);
  const std::int32_t x = kSaveX - size.width / 2;
  const std::int32_t y = kSaveY - size.height / 2;
  const std::uint32_t animation = kSlotAnimations + slot * 8u;
  const std::uint32_t picture = call(core, kAnimate, animation, 0u) & 0xFFu;
  core.mem_w8(animation + 3u, static_cast<std::uint8_t>(picture));
  drawPicture(core, atlasRecord(core, picture), x, y, !selected);
  const std::uint32_t image = kSlotImage + slot * kSlotBytes;
  if (core.mem_r8(image + kSlotIcon) != 0u) {
    drawPicture(core, box, x, y, !selected);
  }
  const auto percent = static_cast<std::int32_t>(call(core, kSlotPercent, image, 0u));
  drawHostText(core, lucent::format("{}%", percent), kSaveX, kSaveY + kPercentDown, false);
}

void drawList(Core &core, const spyro::ContinueRow &row) {
  const spyro::MenuChoice chosen = spyro::menuChoice(row, core.mem_r8(kChoice) == kChoiceNewGame);
  const std::int32_t x = row.slot ? kListX : kMiddleX;
  std::int32_t y = row.slot ? kListY : kAloneY;
  for (const Option &option : kOptions) {
    if (spyro::offers(row, option.choice)) {
      drawText(core, core.mem_r32(option.text), x, y, option.choice == chosen && lit(core));
      y += row.slot ? kListStep : kAloneStep;
    }
  }
  if (row.slot) {
    drawNewestSave(core, *row.slot, row.selected);
  }
}

void drawPicker(Core &core, std::uint8_t inputStep) {
  const bool picking = core.mem_r8(kStep) >= inputStep;
  call(core, kSlotPanels, picking ? core.mem_r8(kChoice) : ~0u, kPickerY);
  drawText(core, save_screens::kPickSaveText, kMiddleX, kStripTextY, false);
}

} // namespace

bool drawFrame(Core &core) {
  constexpr std::array<std::uint8_t, 9> kQuestions{3, 4, 5, 7, 8, 9, 0xE, 0x16, 0x17};
  const std::uint8_t screen = core.mem_r8(kScreen);
  if (std::ranges::find(kQuestions, screen) != kQuestions.end()) {
    return false;
  }
  const bool picking =
      screen == kLoadPicker || (screen == kNewSlot && !save_screens::takesUnusedSave(core));
  drawFrameRows(core, picking ? std::span<const Rows>(kStrip) : std::span<const Rows>(kOpen));
  return true;
}

bool drawScreen(Core &core, const spyro::ContinueRow &row) {
  const std::uint8_t screen = core.mem_r8(kScreen);
  if (screen != kNewOrLoad && screen != kNewSlot && screen != kLoadPicker) {
    return false;
  }
  call(core, kBeginDraw, kBeginFrontEnd);
  (void)drawFrame(core);
  if (screen == kNewOrLoad) {
    if (core.mem_r8(kStep) != 0u) {
      drawList(core, row);
    }
  } else if (screen == kLoadPicker) {
    drawPicker(core, 1);
  } else if (!save_screens::takesUnusedSave(core) && core.mem_r8(kStep) != 0u) {
    drawPicker(core, kNewSlotInput);
  }
  return true;
}

} // namespace spyro3::title_menu_draw
