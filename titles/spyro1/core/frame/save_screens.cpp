#include "spyro1/core/frame/save_screens.h"

#include "core.h"
#include "core/guest_text.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro1/core/frame/title_menu_facts.h"
#include "spyro1/core/guest_globals.h"

#include <array>
#include <span>

namespace spyro1::save_screens {
namespace {

using namespace title_menu;

// CARD_CHECK's steps (TITLE_CARD_*).
constexpr std::uint32_t kProbe = 0;
constexpr std::uint32_t kRead = 1;
constexpr std::uint32_t kCreateAsk = 10; // 0 creates the file
constexpr std::uint32_t kCreating = 11;
constexpr std::uint32_t kFull = 12;

// g_aTitlescreenSprites: tpage, clut, width, height, u, v.
constexpr std::uint32_t kSprites = 0x8006FACCu;
constexpr std::uint32_t kSpriteBytes = 8;
constexpr std::uint32_t kSpriteWidth = 4;
constexpr std::uint32_t kSpriteU = 6;

constexpr std::uint32_t kBorder = 1; // -1 draws it mirrored
constexpr std::uint32_t kFirstMessage = 24;
constexpr std::uint32_t kLastMessage = 51;
constexpr std::uint32_t kNoCard = 25;
constexpr std::uint32_t kCardUnusable = 26;
constexpr std::uint32_t kCardInSlot = 31; // + card port
constexpr std::uint32_t kSaveDataLine = 35;
constexpr std::uint32_t kFullLine = 43;
constexpr std::uint32_t kFullNeedsBlock = 44;
constexpr std::uint32_t kCreateFailed = 45;
constexpr std::uint32_t kPickNewSlot = 46;
constexpr std::uint32_t kPickLoadSlot = 47;
constexpr std::uint32_t kNoActiveCard = 48; // the card label: port -1, 0, 1
constexpr std::uint32_t kLastCardLabel = 50;
constexpr std::uint32_t kFullToCreate = 63;

// Columns of a message's picture, and where they go from the line's left edge.
struct Cut {
  std::uint8_t x;
  std::uint8_t sprite;
  std::uint8_t u;
  std::uint8_t width;
};

// "SAVE FILE UNAVAILABLE"
constexpr std::array kUnavailable{Cut{30, kCreateFailed, 171, 75},
                                  Cut{112, kCardUnusable, 134, 113}};
// "SAVE DATA IS FULL."
constexpr std::array kDataFull{Cut{47, kSaveDataLine, 66, 94}, Cut{149, kFullLine, 53, 59}};
// "Select Save For New Game", "Select Save To Load": S, a and ve from three lines.
constexpr std::array kPickNewSave{Cut{42, kPickNewSlot, 45, 42},
                                  Cut{87, kPickNewSlot, 90, 8},
                                  Cut{96, kNoActiveCard, 230, 7},
                                  Cut{103, kNoActiveCard, 50, 14},
                                  Cut{122, kPickNewSlot, 120, 92}};
constexpr std::array kPickLoadSave{Cut{61, kPickLoadSlot, 43, 41},
                                   Cut{106, kPickNewSlot, 90, 8},
                                   Cut{115, kNoActiveCard, 230, 7},
                                   Cut{122, kNoActiveCard, 50, 14},
                                   Cut{141, kPickLoadSlot, 119, 53}};

constexpr std::array kSavePrompt{
    // SAVE_SCREEN_NO_SESSION, under NO SAVE FILE
    spyro::Rewording{0x80010BE0u, "PLEASE RESTART WITH", "PLEASE RESTART AND "},
    spyro::Rewording{0x80010BF4u, "A MEMORY CARD TO", "START A NEW GAME"},
    spyro::Rewording{0x80010C08u, "ENABLE GAME SAVES.", " TO ENABLE SAVES. "},
    // SAVE_SCREEN_NO_CARD: as many letters as the wave rocks
    spyro::Rewording{0x80010C28u, "NO MEMORY CARD", "SAVING FAILED"},
    // and SAVE_SCREEN_NO_FILE
    spyro::Rewording{0x80010C38u, "PLEASE INSERT THE", "THE SAVE FILE FOR"},
    spyro::Rewording{0x80010C4Cu, "MEMORY CARD WITH", "THIS GAME CANNOT"},
    spyro::Rewording{0x80010C60u, "THIS GAME SAVE FILE", " BE FOUND OR READ. "},
    // SAVE_SCREEN_ERROR
    spyro::Rewording{0x80010C80u, "PLEASE CHECK THAT", "THE GAME COULD   "},
    spyro::Rewording{0x80010C94u, "THE MEMORY CARD", "NOT BE SAVED.  "},
    spyro::Rewording{0x80010CA4u, "IS STILL IN PLACE.", "PLEASE TRY AGAIN. "},
    // The card slot over every screen from SAVING on.
    spyro::Rewording{0x80075630u, "SLOT 1", ""},
    spyro::Rewording{0x80075638u, "SLOT 2", ""}};
static_assert(spyro::rewordingsFit(kSavePrompt));

bool saveUsed(Core &core, std::uint32_t slot) {
  return core.mem_r8(core.mem_r32(kSaves + slot * 4u) + kSaveLevelVisited) != 0u;
}

// The steps that pass by themselves: only the empty frame shows.
bool passesSilently(std::uint32_t step) {
  return step == kProbe || step == kRead || step == kCreateAsk || step == kCreating;
}

void drawCuts(Core &core, std::span<const Cut> cuts) {
  const std::uint32_t x = core.r[psx::cpu::kA0];
  const std::uint32_t y = core.r[psx::cpu::kA1];
  const std::uint32_t colour = core.r[psx::cpu::kA3];
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  for (const Cut &cut : cuts) {
    const std::uint32_t entry = kSprites + cut.sprite * kSpriteBytes;
    const std::uint8_t width = core.mem_r8(entry + kSpriteWidth);
    const std::uint8_t u = core.mem_r8(entry + kSpriteU);
    core.mem_w8(entry + kSpriteWidth, cut.width);
    core.mem_w8(entry + kSpriteU, static_cast<std::uint8_t>(u + cut.u));
    core.r[psx::cpu::kA0] = x + cut.x;
    core.r[psx::cpu::kA1] = y;
    core.r[psx::cpu::kA2] = cut.sprite;
    core.r[psx::cpu::kA3] = colour;
    core.r[psx::cpu::kRa] = ra;
    const bool returned = psx::cpu::callOriginalOrPropagate(core, kEmitSprite);
    core.mem_w8(entry + kSpriteWidth, width);
    core.mem_w8(entry + kSpriteU, u);
    if (!returned) {
      return;
    }
  }
}

} // namespace

std::uint32_t answerTitle(Core &core, std::uint32_t previousMenu) {
  const std::uint32_t pressed = core.mem_r32(guest::kPad);
  const std::uint32_t mode = core.mem_r32(kMode);
  if (mode == kCardCheck && core.mem_r32(kSubState) == kCreateAsk) {
    core.mem_w32(kSelection, 0u);
    core.mem_w32(kAnimTimer, kInputFrames);
    return kPadCross;
  }
  if (mode != kSaveSelect) {
    return pressed;
  }
  const std::uint32_t menu = core.mem_r32(kMenu);
  if (menu == kNewSlot && previousMenu == kRoute && !saveUsed(core, core.mem_r32(kSelection))) {
    core.mem_w32(kAnimTimer, kInputFrames);
    return kPadCross;
  }
  // Triangle only runs the card check again.
  return menu == kNewOrLoad ? pressed & ~kPadTriangle : pressed;
}

bool drawTitleMessage(Core &core) {
  const std::uint32_t sprite = core.r[psx::cpu::kA2];
  const std::uint32_t mode = core.mem_r32(kMode);
  const std::uint32_t step = core.mem_r32(kSubState);
  if (mode == kCardCheck && passesSilently(step)) {
    return sprite != kBorder && sprite != 0u - kBorder;
  }
  const bool message =
      (sprite >= kFirstMessage && sprite <= kLastMessage) || sprite == kFullToCreate;
  if (!message) {
    return false;
  }
  if (sprite >= kNoActiveCard && sprite <= kLastCardLabel) {
    return true;
  }
  if (mode == kCardCheck && step == kFull) {
    // Four lines about the card and its free block become two.
    if (sprite == kCardInSlot || sprite == kCardInSlot + 1u || sprite == kFullToCreate) {
      return true;
    }
    if (sprite == kFullLine) {
      drawCuts(core, std::array{Cut{0, kCreateFailed, 0, 255}});
      return true;
    }
    if (sprite == kFullNeedsBlock) {
      drawCuts(core, kDataFull);
      return true;
    }
  }
  switch (sprite) {
  case kNoCard:
  case kCardUnusable:
    drawCuts(core, kUnavailable);
    return true;
  case kPickNewSlot:
    // On an unused save the screen passes by itself.
    if (saveUsed(core, core.mem_r32(kSelection))) {
      drawCuts(core, kPickNewSave);
    }
    return true;
  case kPickLoadSlot:
    drawCuts(core, kPickLoadSave);
    return true;
  default:
    return false;
  }
}

void rewordSavePrompt(Core &core) {
  spyro::rewordTexts(core, kSavePrompt);
}

} // namespace spyro1::save_screens
