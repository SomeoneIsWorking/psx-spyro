#include "spyro1/core/frame/title_menu_draw.h"

#include "core.h"
#include "core/continue_row.h"
#include "r3000.h"
#include "spyro1/core/frame/save_screens.h"
#include "spyro1/core/frame/title_menu_facts.h"
#include "spyro1/core/frame/title_sprites.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace spyro1::title_menu_draw {
namespace {

using namespace title_menu;
using namespace title_sprites;

// The frame Titlescreen_Draw sets at (108, 9): one line parts it into a panel and a strip under it,
// a second the strip into two cells. Offsets from the frame's corner, which are the picture's own.
constexpr std::int32_t kMirroredX = 255 - 108; // the right half's corner
constexpr std::int32_t kStripLineX = 15;
constexpr std::int32_t kStripLineY = 77;
constexpr std::int32_t kCellLineX = 146;
constexpr std::int32_t kCellLineY = 79;
// Rows of plain panel, from the rim to the middle. A mirrored picture starts one column further.
constexpr Part kStripLineCover{.u = 15, .v = 40, .width = 133, .height = 2};
constexpr Part kMirroredStripLineCover{.u = 14, .v = 40, .width = 134, .height = 2};
constexpr Part kCellLineCover{.u = 40, .v = 40, .width = 4, .height = 16};

enum class Frame : std::uint8_t { Open, Strip, Cells };

// The list: each option's letters start at the same column.
constexpr std::int32_t kListX = 146;
constexpr std::int32_t kListY = 29;
constexpr std::int32_t kListStep = 17;
constexpr std::int32_t kAloneX = 220; // New Game and Options alone, in the middle of the frame
constexpr std::int32_t kAloneY = 42;
constexpr std::int32_t kAloneStep = 23;

// The title has no OPTIONS picture: its letters from the others, the P an R without its leg and the
// small S the tall one without its waist.
struct Cut {
  std::int32_t x;
  std::int32_t y;
  std::uint32_t sprite;
  Part part;
};
constexpr std::array kOptionsWord{
    Cut{0, 0, kOverwritePicture, {.u = 26, .v = 1, .width = 10, .height = 13}},
    Cut{10, 6, kStartNewGame, {.u = 30, .v = 6, .width = 9, .height = 4}},
    Cut{10, 10, kStartNewGame, {.u = 30, .v = 10, .width = 3, .height = 3}},
    Cut{18, 0, kContinue, {.u = 59, .v = 0, .width = 14, .height = kTextRows}},
    Cut{32, 0, kContinue, {.u = 37, .v = 0, .width = 11, .height = kTextRows}},
    Cut{43, 0, kContinue, {.u = 48, .v = 0, .width = 11, .height = kTextRows}},
    Cut{54, 5, kStartNewGame, {.u = 3, .v = 2, .width = 7, .height = 4}},
    Cut{54, 9, kStartNewGame, {.u = 3, .v = 9, .width = 7, .height = 4}}};

struct Option {
  spyro::MenuChoice choice;
  std::uint32_t sprite; // none for Options
  std::int32_t ink;     // the empty columns before its letters
};
constexpr std::array kOptions{
    Option{.choice = spyro::MenuChoice::Continue, .sprite = kContinue, .ink = 28},
    Option{.choice = spyro::MenuChoice::NewGame, .sprite = kNewGame, .ink = 29},
    Option{.choice = spyro::MenuChoice::LoadGame, .sprite = kLoadGame, .ink = 24},
    Option{.choice = spyro::MenuChoice::Options, .sprite = 0, .ink = 0}};

// Where retail draws save i's picture, dragons and count, and where the list has the one it shows.
constexpr std::int32_t kSaveX = 140;
constexpr std::int32_t kSaveStep = 80;
constexpr std::int32_t kNewestX = 282;
constexpr std::int32_t kNewestDown = 8;

constexpr std::int32_t kStripTextY = 88;
constexpr std::uint32_t kBlinkMask = 0xFu;
constexpr std::uint32_t kBlinkLit = 8u;

bool onMenu(Core &core, std::uint32_t menu) {
  return core.mem_r32(kMode) == kSaveSelect && core.mem_r32(kMenu) == menu;
}

Frame frameOf(Core &core) {
  if (save_screens::asksOnCells(core) || onMenu(core, kOverwrite)) {
    return Frame::Cells;
  }
  const bool picking =
      onMenu(core, kLoadSlot) || (onMenu(core, kNewSlot) && !save_screens::takesUnusedSave(core));
  return picking ? Frame::Strip : Frame::Open;
}

// The two halves are down: lines this screen has no use for go back to plain panel.
void coverLines(Core &core, std::int32_t x, std::int32_t y) {
  const Frame frame = frameOf(core);
  if (frame == Frame::Cells) {
    return;
  }
  if (!drawPart(core,
                kBorder,
                kCellLineCover,
                {.x = x + kCellLineX, .y = y + kCellLineY, .colour = kNormal}) ||
      frame == Frame::Strip) {
    return;
  }
  (void)(drawPart(core,
                  kBorder,
                  kStripLineCover,
                  {.x = x + kStripLineX, .y = y + kStripLineY, .colour = kNormal}) &&
         drawPart(core,
                  kMirroredBorder,
                  kMirroredStripLineCover,
                  {.x = x + kMirroredX, .y = y + kStripLineY, .colour = kNormal}));
}

bool drawOption(Core &core, const Option &option, const Place &place) {
  if (option.choice != spyro::MenuChoice::Options) {
    return draw(
        core, option.sprite, {.x = place.x - option.ink, .y = place.y, .colour = place.colour});
  }
  return std::ranges::all_of(kOptionsWord, [&](const Cut &cut) {
    return drawPart(core,
                    cut.sprite,
                    cut.part,
                    {.x = place.x + cut.x, .y = place.y + cut.y, .colour = place.colour});
  });
}

void drawList(Core &core, const spyro::ContinueRow &row) {
  const spyro::MenuChoice chosen = spyro::menuChoice(row, core.mem_r32(kSelection) == 0u);
  const bool lit = (core.mem_r32(kAnimTimer) & kBlinkMask) < kBlinkLit;
  Place place{.x = kAloneX, .y = kAloneY, .colour = kNormal};
  std::int32_t step = kAloneStep;
  if (row.slot) {
    place = {.x = kListX, .y = kListY, .colour = kNormal};
    step = kListStep;
  }
  for (const Option &option : kOptions) {
    if (!spyro::offers(row, option.choice)) {
      continue;
    }
    place.colour = lit && option.choice == chosen ? kHighlight : kNormal;
    if (!drawOption(core, option, place)) {
      return;
    }
    place.y += step;
  }
}

// One of retail's sprites for its three saves: only those of the save Continue loads are kept,
// lit while Continue is chosen.
void drawNewestSave(Core &core, const spyro::ContinueRow &row, std::uint32_t sprite) {
  if (!row.slot) {
    return;
  }
  const auto x = static_cast<std::int32_t>(core.r[psx::cpu::kA0]) - kSaveX -
                 static_cast<std::int32_t>(*row.slot) * kSaveStep;
  if (x < 0 || x >= kSaveStep) {
    return;
  }
  (void)draw(core,
             sprite,
             {.x = kNewestX + x,
              .y = static_cast<std::int32_t>(core.r[psx::cpu::kA1]) + kNewestDown,
              .colour = row.selected ? kNormal : kDimmed});
}

} // namespace

bool drawSprite(Core &core, const spyro::ContinueRow &row) {
  const std::uint32_t sprite = core.r[psx::cpu::kA2];
  const auto x = static_cast<std::int32_t>(core.r[psx::cpu::kA0]);
  const auto y = static_cast<std::int32_t>(core.r[psx::cpu::kA1]);
  const bool list = onMenu(core, kNewOrLoad);
  if (sprite == kBorder) {
    return false;
  }
  if (sprite == kMirroredBorder) {
    if (draw(core, sprite, {.x = x, .y = y, .colour = core.r[psx::cpu::kA3]})) {
      coverLines(core, x - kMirroredX, y);
      if (list) {
        drawList(core, row);
      }
    }
    return true;
  }
  if (list) {
    if (sprite != kNewGame && sprite != kLoadGame && !save_screens::isMessage(sprite)) {
      drawNewestSave(core, row, sprite);
    }
    return true;
  }
  if (onMenu(core, kNewSlot) && save_screens::takesUnusedSave(core)) {
    return true;
  }
  if (onMenu(core, kNewSlot) || onMenu(core, kLoadSlot)) {
    if (sprite == kNewGame || sprite == kLoadGame) {
      return true;
    }
    if (save_screens::isMessage(sprite)) {
      core.r[psx::cpu::kA1] = static_cast<std::uint32_t>(kStripTextY);
    }
  }
  return false;
}

} // namespace spyro1::title_menu_draw
