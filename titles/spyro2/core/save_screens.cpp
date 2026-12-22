#include "spyro2/core/save_screens.h"

#include "core.h"
#include "core/guest_text.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro2/core/title_menu_facts.h"
#include "spyro2/render/render_facts.h"
#include "spyro2/render/title_strings.h"

#include <array>
#include <span>

namespace spyro2::save_screens {
namespace {

using namespace title_menu;
using title_strings::kImageDrawer;
using title_strings::kSpriteOffset;

// The card check's steps (kMenu in mode 1).
constexpr std::uint32_t kProbe = 0;
constexpr std::uint32_t kRead = 1;
constexpr std::uint32_t kNoCard = 2;
constexpr std::uint32_t kUnreadable = 3;
constexpr std::uint32_t kCreateAsk = 9; // 0 creates the file
constexpr std::uint32_t kCreating = 10;
constexpr std::uint32_t kFull = 0xB;

// The save prompt's (FUN_80077E70).
constexpr std::uint32_t kPromptProbe = 0;
constexpr std::uint32_t kPromptRead = 4;
constexpr std::uint32_t kPromptCreateAsk = 5;
constexpr std::uint32_t kPromptCreating = 9;

// The drawer's images: the panel's halves, then one line of words each.
constexpr std::uint32_t kPanelLeft = 1;
constexpr std::uint32_t kPanelRight = 2;
constexpr std::uint32_t kNotInserted = 0x22;    // MEMORY CARD is not inserted.
constexpr std::uint32_t kCouldNotAccess = 0x25; // Could not access a Spyro2 save
constexpr std::uint32_t kBlockOnThis = 0x26;    // block on this MEMORY CARD.
constexpr std::uint32_t kStartAnyway = 0x27;    // Start a new game anyway?
constexpr std::uint32_t kHaveASave = 0x33;      // have a Spyro2 save block.
constexpr std::uint32_t kCreateOne = 0x34;      // Would you like to create one?
constexpr std::uint32_t kCardIsFull = 0x37;     // This MEMORY CARD is full.
constexpr std::uint32_t kReturnLine = 0x3C;     // Memory Card 1 Triangle to Return
constexpr std::uint32_t kSelectForNew = 0x3E;   // Select File for New Game

// A two-line message's lines.
constexpr std::uint32_t kFirstOfTwoY = 0x23;
constexpr std::uint32_t kSecondOfTwoY = 0x33;

// The drawer's sprite: x, u and width.
constexpr std::uint32_t kSpriteX = 8;
constexpr std::uint32_t kSpriteU = 0xC;
constexpr std::uint32_t kSpriteWidth = 0x10;
constexpr std::uint32_t kLineX = 0x80;

// Columns of a line's picture, and where they go from the line's left edge.
struct Cut {
  std::uint8_t x;
  std::uint8_t image;
  std::uint8_t u;
  std::uint8_t width;
};

// "Could not create a save."
constexpr std::array kCouldNotCreate{Cut{48, kCouldNotAccess, 26, 60},
                                     Cut{116, kCreateOne, 151, 40},
                                     Cut{164, kHaveASave, 79, 6},
                                     Cut{178, kHaveASave, 143, 26},
                                     Cut{205, kHaveASave, 209, 3}};
constexpr Cut kReturn{80, kReturnLine, 156, 96};

constexpr std::array kTexts{
    // Autosave
    spyro::Rewording{0x800101B4u, "MEMORY CARD has been removed!", "The save could not be read!"},
    spyro::Rewording{0x800101D4u, "MEMORY CARD has changed!", "The saved game changed!"},
    spyro::Rewording{
        0x800101F0u, "Could not write to MEMORY CARD!", "The game could not be saved!"},
    // Save prompt
    spyro::Rewording{0x80010470u, "MEMORY CARD is", "Saved games"},
    spyro::Rewording{0x80010460u, "not inserted.", "not found."},
    spyro::Rewording{0x8001038Cu, "Do not remove card.", ""},
    spyro::Rewording{0x800103E0u, "This MEMORY CARD is", "The saved games are"}};
static_assert(spyro::rewordingsFit(kTexts));

void placeCut(Core &core, std::uint32_t packet, const Cut &cut) {
  const std::uint32_t sprite = packet + kSpriteOffset;
  core.mem_w16(sprite + kSpriteX, static_cast<std::uint16_t>(kLineX + cut.x));
  core.mem_w8(sprite + kSpriteU, static_cast<std::uint8_t>(core.mem_r8(sprite + kSpriteU) + cut.u));
  core.mem_w16(sprite + kSpriteWidth, cut.width);
}

void drawCuts(Core &core, std::span<const Cut> cuts) {
  const std::uint32_t y = core.r[psx::cpu::kA1];
  const std::uint32_t colour = core.r[psx::cpu::kA3];
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  for (const Cut &cut : cuts) {
    const std::uint32_t packet = core.mem_r32(kRenderGlobals.primitiveCursor);
    core.r[psx::cpu::kA0] = kLineX;
    core.r[psx::cpu::kA1] = y;
    core.r[psx::cpu::kA2] = cut.image;
    core.r[psx::cpu::kA3] = colour;
    core.r[psx::cpu::kRa] = ra;
    if (!psx::cpu::callOriginalOrPropagate(core, kImageDrawer)) {
      return;
    }
    placeCut(core, packet, cut);
  }
}

bool saveUsed(Core &core, std::uint32_t slot) {
  return core.mem_r8(core.mem_r32(kSlotPointers + slot * 4u) + kSlotUsed) != 0u;
}

// Not a card the format screens still have to be asked about.
bool formatted(Core &core) {
  return core.mem_r32(kUnformatted + core.mem_r32(kPort) * 4u) == 0u;
}

} // namespace

std::uint32_t answerTitle(Core &core, std::uint32_t previousMenu) {
  const std::uint32_t mode = core.mem_r32(kMode);
  const std::uint32_t menu = core.mem_r32(kMenu);
  const bool create = mode == kCardCheck && menu == kCreateAsk;
  const bool unusedSave = mode == kSaveSelect && menu == kNewSlot && previousMenu == kNewOrLoad &&
                          !saveUsed(core, core.mem_r32(kSelection));
  if (!create && !unusedSave) {
    return core.mem_r32(kPressed);
  }
  if (create) {
    core.mem_w32(kSelection, 0u);
  }
  core.mem_w32(kMenuFrames, kMenuInputFrames);
  return kPadCross;
}

bool drawTitleImage(Core &core) {
  const std::uint32_t image = core.r[psx::cpu::kA2];
  const std::uint32_t mode = core.mem_r32(kMode);
  const std::uint32_t menu = core.mem_r32(kMenu);
  if (mode == kSaveSelect) {
    // On an unused save the picker passes by itself.
    return image == kSelectForNew && !saveUsed(core, core.mem_r32(kSelection));
  }
  if (mode != kCardCheck) {
    return false;
  }
  switch (menu) {
  case kProbe:
  case kRead:
  case kCreateAsk:
  case kCreating:
    return image != kPanelLeft && image != kPanelRight;
  case kNoCard:
    if (image == kNotInserted) {
      core.r[psx::cpu::kA2] = kCouldNotAccess;
    }
    return false;
  case kUnreadable:
    // Three lines become two.
    if (image == kCouldNotAccess) {
      core.r[psx::cpu::kA1] = kFirstOfTwoY;
    } else if (image == kStartAnyway) {
      core.r[psx::cpu::kA1] = kSecondOfTwoY;
    }
    return image == kBlockOnThis;
  case kFull:
    if (image == kCardIsFull) {
      drawCuts(core, kCouldNotCreate);
      return true;
    }
    return false;
  default:
    return false;
  }
}

void drawReturnLine(Core &core, std::uint32_t y) {
  const std::uint32_t packet = core.mem_r32(kRenderGlobals.primitiveCursor);
  psx::cpu::callGuestNow(
      core, "saves", kImageDrawer, kLineX, y, static_cast<std::uint32_t>(kReturn.image), 0u);
  placeCut(core, packet, kReturn);
}

bool answerSavePrompt(Core &core, std::uint32_t previousMenu) {
  if (core.mem_r32(kMenu) != kPromptCreateAsk || previousMenu == kPromptCreateAsk ||
      !formatted(core)) {
    return false;
  }
  core.mem_w32(kSelection, 0u);
  core.mem_w32(kMenuFrames, kSaveInputFrames);
  core.mem_w32(kPressed, kPadCross);
  return true;
}

bool savePromptIsSilent(Core &core) {
  const std::uint32_t menu = core.mem_r32(kMenu);
  return menu == kPromptProbe || menu == kPromptRead || menu == kPromptCreating;
}

void rewordTexts(Core &core) {
  spyro::rewordTexts(core, kTexts);
}

} // namespace spyro2::save_screens
