#include "spyro3/core/save_screens.h"

#include "core.h"
#include "core/guest_text.h"
#include "spyro3/core/front_end_facts.h"

#include <array>

namespace spyro3::save_screens {
namespace {

using namespace front_end;

constexpr std::uint8_t kCreateAsk = 7;
constexpr std::uint8_t kCreating = 0xA;

// The card port in use and, by port, whether its card is formatted.
constexpr std::uint32_t kPort = 0x800725E0u;
constexpr std::uint32_t kFormatted = 0x800725D4u;

constexpr std::array kFrontEnd{
    // The label over every screen names the one card's port, so the other port's string is free
    spyro::Rewording{kPickSaveText, "MEMORY CARD SLOT 2", "Select a save"},
    spyro::Rewording{0x8007471Cu, "MEMORY CARD SLOT 1", ""},
    // Silent: the check, creating the file
    spyro::Rewording{0x80074794u, "Accessing", ""},
    spyro::Rewording{0x8007488Cu, "Creating save block.", ""},
    // No card
    spyro::Rewording{0x800747D0u, "MEMORY CARD", "Saved games"},
    spyro::Rewording{0x800747BCu, "is not inserted.", "were not found."},
    // Under "Saving." and "Loading."
    spyro::Rewording{0x8007487Cu, "Do not remove", ""},
    // An error has occurred: a gap, then "Saved games / may be corrupt."
    spyro::Rewording{0x80074968u, "The data on this", " "},
    // Full
    spyro::Rewording{0x800748D4u, "This MEMORY CARD", "The saved games"},
    spyro::Rewording{0x800749ACu, "is full. This game", "are full. A save"},
    spyro::Rewording{0x80074994u, "requires 1 free block.", "needs 1 free block."}};
static_assert(spyro::rewordingsFit(kFrontEnd));

constexpr std::array kLoading{
    // Under "Saving"; its drawer puts a box behind every string, an empty one too
    spyro::Rewording{0x80074534u, "Do not remove MEMORY CARD", "your progress"},
    spyro::Rewording{0x80074594u, "MEMORY CARD has been removed", "The save could not be read"},
    spyro::Rewording{0x800745B4u, "MEMORY CARD has changed", "The saved game changed"}};
static_assert(spyro::rewordingsFit(kLoading));

// The options overlay (WAD 0x9654000) holds the same strings this far below the boot overlay's.
constexpr std::uint32_t kOptionsBelow = 0xFCu;
constexpr auto kOptions = [] {
  auto texts = kFrontEnd;
  for (spyro::Rewording &text : texts) {
    text.address -= kOptionsBelow;
  }
  return texts;
}();

} // namespace

bool takesUnusedSave(Core &core) {
  for (std::uint32_t slot = 0; slot < kSlots; ++slot) {
    if (core.mem_r8(kSlotImage + slot * kSlotBytes + kSlotUsed) == 0u) {
      return true;
    }
  }
  return false;
}

std::uint32_t answerPicker(Core &core, std::uint32_t pressed) {
  const bool unused = core.mem_r8(kScreen) == kNewSlot && core.mem_r8(kStep) == kNewSlotInput &&
                      core.mem_r8(kSlotImage + core.mem_r8(kChoice) * kSlotBytes + kSlotUsed) == 0u;
  return unused ? kPadCross : pressed;
}

void answerCreate(Core &core) {
  if (core.mem_r8(kScreen) != kCreateAsk ||
      core.mem_r32(kFormatted + core.mem_r32(kPort) * 4u) == 0u) {
    return;
  }
  // Screen 7's confirm; the update already reset the step state for the screen it changed to.
  core.mem_w8(kScreen, kCreating);
  core.mem_w8(kScreenSeen, kCreating);
}

void rewordFrontEnd(Core &core) {
  spyro::rewordTexts(core, kFrontEnd);
}

void rewordLoading(Core &core) {
  spyro::rewordTexts(core, kLoading);
}

void rewordOptions(Core &core) {
  if (spyro::holdsText(core, kOptions.front().address, kOptions.front().retail)) {
    spyro::rewordTexts(core, kOptions);
  }
}

} // namespace spyro3::save_screens
