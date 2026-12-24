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
#include "spyro3/core/title_menu_draw.h"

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

// The front end's frames without input.
constexpr std::uint32_t kIdleFrames = 0x8007F138u;
constexpr std::uint32_t kPressed = 0x8006E53Cu;

constexpr std::uint32_t kFileBytes = 0x1D80u;

// The session: the card port, the slot (the header's newest after screen 0xB), the flag that skips
// the autosave of the level a load enters.
constexpr std::uint32_t kSessionSlot = 0x800725E4u;
constexpr std::uint32_t kSkipAutosave = 0x800725E8u;

constexpr std::uint8_t kCreating = 0xA;  // a new card file
constexpr std::uint8_t kCardRead = 0xB;  // the file read, then 0xC with a used slot
constexpr std::uint8_t kLoadSlot = 0x12; // reads the session slot back, applies it, starts
constexpr std::uint8_t kInputStep = 1;

constexpr std::uint32_t kTitleUpdate = 0x8007566Cu;
constexpr std::uint32_t kTitleDraw = 0x80077CFCu;
constexpr std::uint32_t kTitleFrame = 0x8007AA54u; // (y)

// The menu's move sound: the sound player (sound, 0, 0x80) with the table's move entry.
constexpr std::uint32_t kPlaySound = 0x8003BB50u;
constexpr std::uint32_t kSoundTable = 0x8006C654u;
constexpr std::uint32_t kSoundMove = 0x18u;
constexpr std::uint32_t kSoundSelect = 0x8002A6E4u;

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

// Without a save the update goes from the card straight to a new game; the list, which has New Game
// and Options then, comes first.
void listFirst(Core &core, std::uint8_t before) {
  if (core.mem_r8(kScreen) != kNewSlot || (before != kCardRead && before != kCreating) ||
      continueSlot(core)) {
    return;
  }
  core.mem_w8(kScreen, kNewOrLoad);
  core.mem_w8(kScreenSeen, kNewOrLoad);
  core.mem_w8(kStep, 0u);
  core.mem_w32(kStepFrames, 0u);
  core.mem_w8(kChoice, kChoiceNewGame);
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
    continueRow.options = false;
  }
  const std::uint32_t pressed = core->mem_r32(kPressed);
  bool load = false;
  if (menuTakesInput(*core)) {
    const spyro::MenuMove move =
        spyro::moveMenu(continueRow, core->mem_r8(kChoice) == kChoiceNewGame, pressed);
    std::uint32_t seen = pressed & ~spyro::kPadDirections;
    if (move.moved) {
      psx::cpu::callGuestNow(*core,
                             "continue",
                             kPlaySound,
                             core->mem_r8(core->mem_r32(kSoundTable) + kSoundMove),
                             0u,
                             0x80u);
      core->mem_w32(kStepFrames, 0u);
      core->mem_w32(kIdleFrames, 0u);
      core->mem_w8(kChoice,
                   move.choice == spyro::MenuChoice::NewGame ? kChoiceNewGame : kChoiceLoadGame);
    }
    if (move.picked && continueRow.selected) {
      // Load Game's confirm, which the update turns into the picker; the picker's confirm follows.
      load = true;
      core->mem_w8(kChoice, kChoiceLoadGame);
      seen |= kPadCross;
    }
    if (move.picked && continueRow.options) {
      psx::cpu::callGuestNow(*core, "options", kSoundSelect);
      spyro::openOptions(*core);
      seen = 0u;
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
    listFirst(*core, screen);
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
  if (core->game->nobodyPlays && core->mem_r8(kScreen) == kTitleWaiting) {
    // Step 0 draws the same screen without "press start".
    const std::uint8_t step = core->mem_r8(kStep);
    core->mem_w8(kStep, 0u);
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
    core->mem_w8(kStep, step);
    return;
  }
  if (!title_menu_draw::drawScreen(*core, row(*core))) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
  }
}

void titleFrame(Core *core) {
  if (!title_menu_draw::drawFrame(*core)) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleFrame);
  }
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
    (void)psx::cpu::tryInstallNativeOverride(core, kTitleFrame, "spyro3-title-frame", titleFrame);
    (void)psx::cpu::tryInstallNativeOverride(
        core, kTitleSave.entry, "spyro3-title-save", save<kTitleSave>);
    (void)psx::cpu::tryInstallNativeOverride(core, kCardLibrary.sync, "spyro3-card-sync", cardSync);
    save_screens::rewordFrontEnd(core);
  } else if (content.hex == kLoadingOverlaySha256) {
    (void)psx::cpu::tryInstallNativeOverride(
        core, kLoadingSave.entry, "spyro3-autosave", save<kLoadingSave>);
    save_screens::rewordLoading(core);
  }
}

} // namespace spyro3::continue_menu
