#include "spyro3/core/continue_menu.h"

#include "core.h"
#include "core/session.h"
#include "core/single_card.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro3/core/boot_facts.h"
#include "spyro3/core/front_end_facts.h"
#include "spyro3/core/save_screens.h"

#include <lucent/log.h>

#include <array>
#include <string_view>
#include <utility>

namespace spyro3::continue_menu {
namespace {

using namespace front_end;

// Overlays as their stock reads land: the boot overlay (title front end) and the loading screens,
// both at 0x800742D0.
constexpr std::string_view kBootOverlaySha256 =
    "675044820f58e521ae2f5ae67f3d050ba37d604d4f06fec20dcd8806fd1b90f9";
constexpr std::string_view kLoadingOverlaySha256 =
    "0e94063f258479586ae630c23260b77014be18bac5891fbb9a894156b5763ae2";

// The front end's frames on this step (the blink); frames without input.
constexpr std::uint32_t kStepFrames = 0x8007F134u;
constexpr std::uint32_t kIdleFrames = 0x8007F138u;
constexpr std::uint32_t kPressed = 0x8006E53Cu;

constexpr std::uint32_t kSlots = 3;
constexpr std::uint32_t kFileBytes = 0x1D80u;

// The session: the card port, the slot (the header's newest after screen 0xB), the flag that skips
// the autosave of the level a load enters.
constexpr std::uint32_t kSessionSlot = 0x800725E4u;
constexpr std::uint32_t kSkipAutosave = 0x800725E8u;

constexpr std::uint8_t kCardRead = 0xB;  // the file read, then 0xC with a used slot
constexpr std::uint8_t kNewOrLoad = 0xC; // choice 0 Load Game, 1 New Game
constexpr std::uint8_t kLoadPicker = 0x11;
constexpr std::uint8_t kLoadSlot = 0x12; // reads the session slot back, applies it, starts
constexpr std::uint8_t kInputStep = 1;
constexpr std::uint8_t kLoadGame = 0;
constexpr std::uint8_t kNoOption = 2; // neither retail option lit while Continue is selected

// Draw: the slot panels (FUN_8007AB24(lit slot or -1, y)), the text drawer (string, centre x, y,
// 2 or 3 lit) and the blink; the options' row at y 0x62, Continue one row under it.
constexpr std::uint32_t kTitleUpdate = 0x8007566Cu;
constexpr std::uint32_t kTitleDraw = 0x80077CFCu;
constexpr std::uint32_t kSlotPanels = 0x8007AB24u;
constexpr std::uint32_t kDrawText = 0x800202DCu;
constexpr std::uint32_t kContinueText =
    0x80069DE8u; // the pause menu's "Continue" in its item table
constexpr std::uint32_t kContinueX = 0x100u;
constexpr std::uint32_t kContinueY = 0x7Au;
constexpr std::uint32_t kTextLit = 3u;
constexpr std::uint32_t kTextPlain = 2u;
constexpr std::uint32_t kBlinkMask = 0x1Fu;
constexpr std::uint32_t kBlinkLit = 0x16u;

// The menu's move sound: the sound player (sound, 0, 0x80) with the table's move entry.
constexpr std::uint32_t kPlaySound = 0x8003BB50u;
constexpr std::uint32_t kSoundTable = 0x8006C654u;
constexpr std::uint32_t kSoundMove = 0x18u;

// The save routines: header, slot, read back and verify, step 5 once verified; the step's byte and
// the card file name pointer in each overlay.
struct SaveRoutine {
  std::uint32_t entry;
  std::uint32_t step;
  std::uint32_t fileName;
};
constexpr std::uint32_t kSaveVerify = 4;
constexpr std::uint32_t kSaveVerified = 5;
constexpr SaveRoutine kTitleSave{
    .entry = 0x800793C8u, .step = 0x8007F12Eu, .fileName = 0x8007EC9Cu};
constexpr SaveRoutine kLoadingSave{
    .entry = 0x80079240u, .step = 0x8007B956u, .fileName = 0x8007B710u};

// libmcrd in the boot overlay: MemCardSync and the port of the last probe.
constexpr spyro::CardLibrary kCardLibrary{.sync = 0x8007D218u, .probedPort = 0x80080F24u};

spyro::ContinueRow &row(Core &core) {
  return spyro::session(core).continueMenu.row;
}

bool used(Core &core, std::uint32_t slot) {
  return core.mem_r8(kSlotImage + slot * kSlotBytes + kSlotUsed) != 0u;
}

// The slot the picker opens on (FUN_8007566C screen 0x11): the session slot, else the first used.
std::optional<std::uint32_t> continueSlot(Core &core) {
  const std::uint32_t newest = core.mem_r32(kSessionSlot);
  if (newest < kSlots && used(core, newest)) {
    return newest;
  }
  for (std::uint32_t slot = 0; slot < kSlots; ++slot) {
    if (used(core, slot)) {
      return slot;
    }
  }
  return std::nullopt;
}

bool menuTakesInput(Core &core) {
  return core.mem_r8(kScreen) == kNewOrLoad && core.mem_r8(kStep) == kInputStep;
}

void titleUpdate(Core *core) {
  spyro::ContinueRow &continueRow = row(*core);
  const std::uint8_t screen = core->mem_r8(kScreen);
  const std::uint32_t previous = std::exchange(continueRow.lastMenu, screen);
  if (screen == kNewOrLoad && previous != kNewOrLoad) {
    continueRow.slot = continueSlot(*core);
    // Selected on entry from the card read, not on a return to the menu.
    continueRow.selected = continueRow.slot.has_value() && previous == kCardRead;
  }
  const std::uint32_t pressed = core->mem_r32(kPressed);
  bool load = false;
  if (menuTakesInput(*core) && continueRow.slot) {
    const spyro::ContinueInput input = spyro::takeContinueInput(continueRow, pressed);
    std::uint32_t seen = pressed & ~input.taken;
    if (input.moved) {
      psx::cpu::callGuestNow(*core,
                             "continue",
                             kPlaySound,
                             core->mem_r8(core->mem_r32(kSoundTable) + kSoundMove),
                             0u,
                             0x80u);
      core->mem_w32(kStepFrames, 0u);
      core->mem_w32(kIdleFrames, 0u);
    }
    if (input.load) {
      // Load Game's confirm, which the update turns into the picker; the picker's confirm follows.
      load = true;
      core->mem_w8(kChoice, kLoadGame);
      seen |= kPadCross;
    }
    core->mem_w32(kPressed, seen);
  }
  core->mem_w32(kPressed, save_screens::answerPicker(*core, core->mem_r32(kPressed)));
  const bool returned = [core] {
    const spyro::SingleCardScope oneCard(*core);
    return psx::cpu::callOriginalOrPropagate(*core, kTitleUpdate);
  }();
  core->mem_w32(kPressed, pressed);
  if (returned) {
    save_screens::answerCreate(*core);
  }
  if (!returned || !load || core->mem_r8(kScreen) != kLoadPicker) {
    return;
  }
  // Screen 0x11's confirm: the session slot, the first level's autosave skipped, screen 0x12. The
  // update already reset the step state for the screen it changed to.
  core->mem_w32(kSessionSlot, *continueRow.slot);
  core->mem_w32(kSkipAutosave, 1u);
  core->mem_w8(kScreen, kLoadSlot);
  core->mem_w8(kScreenSeen, kLoadSlot);
  lucent::info("continue", "slot {} loading", *continueRow.slot);
}

void cardSync(Core *core) {
  spyro::syncSingleCard(*core, kCardLibrary);
}

void titleDraw(Core *core) {
  spyro::ContinueRow &continueRow = row(*core);
  if (core->game->nobodyPlays && core->mem_r8(kScreen) == kTitleWaiting) {
    // Step 0 draws the same screen without "press start".
    const std::uint8_t step = core->mem_r8(kStep);
    core->mem_w8(kStep, 0u);
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
    core->mem_w8(kStep, step);
    return;
  }
  if (!menuTakesInput(*core) || !continueRow.slot) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
    return;
  }
  const std::uint8_t choice = core->mem_r8(kChoice);
  if (continueRow.selected) {
    core->mem_w8(kChoice, kNoOption);
  }
  continueRow.lowered = true;
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
  continueRow.lowered = false;
  core->mem_w8(kChoice, choice);
  if (!returned) {
    return;
  }
  const bool lit = continueRow.selected && (core->mem_r32(kStepFrames) & kBlinkMask) < kBlinkLit;
  psx::cpu::callGuestNow(*core,
                         "continue",
                         kDrawText,
                         core->mem_r32(kContinueText),
                         kContinueX,
                         kContinueY,
                         lit ? kTextLit : kTextPlain);
}

// FUN_8007AB24 inside the menu's draw: the slot Continue loads lit while it is selected.
void slotPanels(Core *core) {
  const spyro::ContinueRow &continueRow = row(*core);
  if (continueRow.lowered && continueRow.selected) {
    core->r[psx::cpu::kA0] = *continueRow.slot;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kSlotPanels);
}

template <const SaveRoutine &routine> void save(Core *core) {
  const std::uint8_t step = core->mem_r8(routine.step);
  if (!psx::cpu::callOriginalOrPropagate(*core, routine.entry)) {
    return;
  }
  if (step == kSaveVerify && core->mem_r8(routine.step) == kSaveVerified) {
    std::array<char, 32> name{};
    core->readCString(core->mem_r32(routine.fileName), name.data(), name.size());
    core->game->cardAutosave.kept(name.data(), kFileBytes);
  }
}

} // namespace

void landed(Core &core, const psx::code_module::Digest &content) {
  if (content.hex == kBootOverlaySha256) {
    (void)psx::cpu::tryInstallNativeOverride(
        core, kTitleUpdate, "spyro3-continue-update", titleUpdate);
    (void)psx::cpu::tryInstallNativeOverride(core, kTitleDraw, "spyro3-continue-draw", titleDraw);
    (void)psx::cpu::tryInstallNativeOverride(
        core, kSlotPanels, "spyro3-continue-slots", slotPanels);
    (void)psx::cpu::tryInstallNativeOverride(
        core, kTitleSave.entry, "spyro3-title-save", save<kTitleSave>);
    (void)psx::cpu::tryInstallNativeOverride(core, kCardLibrary.sync, "spyro3-card-sync", cardSync);
    save_screens::rewordFrontEnd(core);
  } else if (content.hex == kLoadingOverlaySha256) {
    (void)psx::cpu::tryInstallNativeOverride(
        core, kLoadingSave.entry, "spyro3-autosave", save<kLoadingSave>);
    save_screens::rewordLoading(core);
  } else {
    save_screens::rewordOptions(core);
  }
}

} // namespace spyro3::continue_menu
