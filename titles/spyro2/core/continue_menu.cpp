#include "spyro2/core/continue_menu.h"

#include "core.h"
#include "core/newest_slot.h"
#include "core/session.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro2/render/title_strings.h"

#include <lucent/log.h>

#include <array>
#include <utility>

namespace spyro2::continue_menu {
namespace {

using title_strings::kImageDrawer;

// The boot overlay's menu record (spyro-2 titlescreen_and_loading): mode, its menu, the menu's
// frame count (input waits for 4), the selection; the loaded save's slot, flag and card port, the
// card port in use; the 0x1400-byte card file image and the three slot pointers into it.
constexpr std::uint32_t kTick = 0x80067E00u;
constexpr std::uint32_t kMode = 0x80067E04u;
constexpr std::uint32_t kMenu = 0x80067E0Cu;
constexpr std::uint32_t kMenuFrames = 0x80067E10u;
constexpr std::uint32_t kSelection = 0x80067E14u;
constexpr std::uint32_t kLoaded = 0x80067E20u;
constexpr std::uint32_t kLoadedSlot = 0x80067E24u;
constexpr std::uint32_t kLoadedPort = 0x80067E28u;
constexpr std::uint32_t kPort = 0x80067E30u;
constexpr std::uint32_t kFileImage = 0x80067E70u;
constexpr std::uint32_t kSlotPointers = 0x80067E78u;
constexpr std::uint32_t kFileName = 0x80066E6Cu; // pointer to "BASCUS-94425SP2RR"
constexpr std::uint32_t kPressed = 0x800683A4u;

constexpr std::uint32_t kSlots = 3;
constexpr std::uint32_t kSlotUsed = 0x11u;     // slot byte, nonzero once saved
constexpr std::uint32_t kFirstSlot = 0x200u;   // file offset of slot 0
constexpr std::uint32_t kSlotBytes = 0x600u;
constexpr std::uint32_t kFileBytes = 0x1400u;

// Title save select: mode 2, menu 1 is New Game / Load Game.
constexpr std::uint32_t kSaveSelect = 2;
constexpr std::uint32_t kNewOrLoad = 1;
constexpr std::uint32_t kMenuInputFrames = 4;
constexpr std::uint32_t kNoMenu = 0xFFFFFFFFu;

constexpr std::uint32_t kPadUp = 0x1000u;
constexpr std::uint32_t kPadRight = 0x2000u;
constexpr std::uint32_t kPadDown = 0x4000u;
constexpr std::uint32_t kPadLeft = 0x8000u;
constexpr std::uint32_t kPadStart = 0x0800u;
constexpr std::uint32_t kPadCross = 0x0040u;

// Overlay functions: the card write (port << 4, name, buffer, offset, bytes), the slot apply, the
// leave-to-game (0 loads, 1 starts new), the sound player (0, sound, 1), the card line drawer.
constexpr std::uint32_t kCardWrite = 0x8007D9D0u;
constexpr std::uint32_t kTitleUpdate = 0x80079DF0u;
constexpr std::uint32_t kTitleDraw = 0x8007BFC4u;
constexpr std::uint32_t kCardLine = 0x80077E3Cu;
constexpr std::uint32_t kSaveMenu = 0x80077E70u;
constexpr std::uint32_t kAutosave = 0x800709FCu;
constexpr std::uint32_t kApplySlot = 0x800769BCu;
constexpr std::uint32_t kLeaveTitle = 0x800771FCu;
constexpr std::uint32_t kPlaySound = 0x800506ACu;
constexpr std::uint32_t kSoundMove = 0;

// The draw's places: option row y, the line under it, slot pictures; the Continue line's image
// ("Continue", 128 wide) centred on the 512-wide screen, the slot cursor image.
constexpr std::uint32_t kLineY = 0x68u;
constexpr std::uint32_t kLoweredLineY = 0x78u;
constexpr std::uint32_t kContinueX = 0xC0u;
constexpr std::uint32_t kContinueImage = 0x47u;
constexpr std::uint32_t kCardLineImage = 0x3Cu; // + card port
constexpr std::uint32_t kSlotY = 0x1Fu;
constexpr std::uint32_t kSlotX = 0x85u;
constexpr std::uint32_t kSlotStep = 0x53u;
constexpr std::uint32_t kSlotCursorImage = 7u;
constexpr std::uint32_t kBlinkMask = 0xFu;
constexpr std::uint32_t kBlinkLit = 0xBu;
// A selection neither retail option is, so the draw highlights neither while Continue is selected.
constexpr std::uint32_t kNoOption = 2;

// Pause menu (0x800176A4): enter (func_800175A4), its phase, frame count, item and submenu; the
// save submenu 1 loads this overlay and runs the save menu from item 0, once the phase-1 count is 6.
constexpr std::uint32_t kEnterPause = 0x800175A4u;
constexpr std::uint32_t kPausePhase = 0x800698F0u;
constexpr std::uint32_t kPauseFrames = 0x800698ECu;
constexpr std::uint32_t kPauseItem = 0x800698F4u;
constexpr std::uint32_t kPauseSubmenu = 0x800698F8u;
constexpr std::uint32_t kPauseMenuPhase = 1;
constexpr std::uint32_t kPauseMenuFrames = 6;
constexpr std::uint32_t kSaveSubmenu = 1;

// Save menu (FUN_80077E70) states that wait for Cross, and the frame count they take it from.
constexpr std::uint32_t kSaveSameSlot = 1;   // save over the loaded slot: 0 yes, 1 pick
constexpr std::uint32_t kSavePickCard = 3;   // both ports answer: the selection is the port
constexpr std::uint32_t kSaveCreate = 5;     // no file: 0 creates it
constexpr std::uint32_t kSavePickSlot = 0xC; // selection is the slot
constexpr std::uint32_t kSaveWriting = 0xD;
constexpr std::uint32_t kSaveDone = 0xF;
constexpr std::uint32_t kSaveOverwrite = 0x10; // 0 overwrites
constexpr std::uint32_t kSaveInputFrames = 8;

// Retail autosave (FUN_800709FC, from the loading screens while a loaded save's slot is known): its
// mode word steps 1-4 through read, write, read back and verify, then 5 with the result, 0 verified.
constexpr std::uint32_t kAutosaveVerify = 4;
constexpr std::uint32_t kAutosaveEnd = 5;
constexpr std::uint32_t kAutosaveResult = 0x80067E1Cu;

spyro::ContinueState &state(Core &core) {
  return spyro::session(core).continueMenu;
}

// The slot Continue loads from the file image the card check read: the stamped newest, else the
// first used, as the load picker's default.
std::optional<std::uint32_t> continueSlot(Core &core) {
  const auto used = [&core](std::uint32_t slot) {
    return core.mem_r8(core.mem_r32(kSlotPointers + slot * 4u) + kSlotUsed) != 0u;
  };
  const std::optional<std::uint32_t> stamped =
      spyro::newestSlot(core, core.mem_r32(kFileImage), kSlots);
  if (stamped && used(*stamped)) {
    return stamped;
  }
  for (std::uint32_t slot = 0; slot < kSlots; ++slot) {
    if (used(slot)) {
      return slot;
    }
  }
  return std::nullopt;
}

// FUN_8007D9D0(port << 4, name, buffer, offset, bytes).
void cardWrite(Core *core) {
  const std::uint32_t name = core->r[psx::cpu::kA1];
  const std::uint32_t buffer = core->r[psx::cpu::kA2];
  const std::uint32_t offset = core->r[psx::cpu::kA3];
  const std::uint32_t bytes = core->mem_r32(core->r[psx::cpu::kSp] + 0x10u);
  if (offset == 0u) {
    spyro::carryNewestSlot(*core, name, buffer);
  }
  if (!psx::cpu::callOriginalOrPropagate(*core, kCardWrite)) {
    return;
  }
  const bool slotWrite = bytes == kSlotBytes && offset >= kFirstSlot &&
                         (offset - kFirstSlot) % kSlotBytes == 0u;
  if (slotWrite && psx::cpu::guestReturnValue(*core) == 1u) {
    spyro::stampNewestSlot(*core, name, (offset - kFirstSlot) / kSlotBytes);
  }
}

// The slot picker's confirm (menu 2, FUN_80079DF0): the slot applied, then the title left for the
// game as a load, after this frame's update has run.
void loadContinueSlot(Core &core, std::uint32_t slot) {
  psx::cpu::callGuestNow(core, "continue", kApplySlot, core.mem_r32(kSlotPointers + slot * 4u));
  core.mem_w32(kLoadedSlot, slot);
  core.mem_w32(kLoaded, 1u);
  core.mem_w32(kLoadedPort, core.mem_r32(kPort));
  psx::cpu::callGuestNow(core, "continue", kLeaveTitle, 0u);
  // The update's tail as it ends a frame that changed menu.
  core.mem_w32(kTick, 1u);
  core.mem_w32(kMenuFrames, 0u);
  lucent::info("continue", "slot {} loaded", slot);
}

void titleUpdate(Core *core) {
  spyro::ContinueRow &row = state(*core).row;
  const bool saveSelect = core->mem_r32(kMode) == kSaveSelect;
  const bool newOrLoad = saveSelect && core->mem_r32(kMenu) == kNewOrLoad;
  const std::uint32_t previous = std::exchange(row.lastMenu, saveSelect ? core->mem_r32(kMenu) : kNoMenu);
  if (newOrLoad && previous != kNewOrLoad) {
    row.slot = continueSlot(*core);
    // Selected on entry from the card check (menu 0), not on a return from a slot picker.
    row.selected = row.slot.has_value() && previous == 0u;
  }
  const std::uint32_t pressed = core->mem_r32(kPressed);
  bool load = false;
  if (newOrLoad && row.slot && core->mem_r32(kMenuFrames) >= kMenuInputFrames) {
    std::uint32_t taken = 0;
    if (row.selected) {
      taken = kPadUp | kPadDown | kPadLeft | kPadRight | kPadStart | kPadCross;
      if ((pressed & kPadUp) != 0u) {
        row.selected = false;
      } else {
        load = (pressed & (kPadStart | kPadCross)) != 0u;
      }
    } else if ((pressed & kPadDown) != 0u) {
      taken = kPadDown;
      row.selected = true;
    }
    if ((pressed & (kPadUp | kPadDown) & taken) != 0u && !load) {
      psx::cpu::callGuestNow(*core, "continue", kPlaySound, 0u, kSoundMove, 1u);
      core->mem_w32(kMenuFrames, 0x10u);
    }
    core->mem_w32(kPressed, pressed & ~taken);
  }
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, kTitleUpdate);
  core->mem_w32(kPressed, pressed);
  if (!returned) {
    return;
  }
  if (load && core->mem_r32(kMode) == kSaveSelect && core->mem_r32(kMenu) == kNewOrLoad) {
    loadContinueSlot(*core, *row.slot);
  }
}

void titleDraw(Core *core) {
  spyro::ContinueRow &row = state(*core).row;
  const bool shown = core->mem_r32(kMode) == kSaveSelect && core->mem_r32(kMenu) == kNewOrLoad &&
                     row.slot.has_value();
  if (!shown) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
    return;
  }
  const std::uint32_t selection = core->mem_r32(kSelection);
  if (row.selected) {
    core->mem_w32(kSelection, kNoOption);
  }
  row.lowered = true;
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, kTitleDraw);
  row.lowered = false;
  core->mem_w32(kSelection, selection);
  if (!returned) {
    return;
  }
  const bool lit = row.selected && (core->mem_r32(kMenuFrames) & kBlinkMask) < kBlinkLit;
  psx::cpu::callGuestNow(*core, "continue", kImageDrawer, kContinueX, kLineY, kContinueImage, lit ? 1u : 0u);
  if (lit) {
    psx::cpu::callGuestNow(
        *core, "continue", kImageDrawer, kSlotX + *row.slot * kSlotStep, kSlotY, kSlotCursorImage, 0u);
  }
}

// FUN_80077E3C: the card line under the options, a row lower while Continue sits there.
void cardLine(Core *core) {
  const std::uint32_t y = state(*core).row.lowered ? kLoweredLineY : kLineY;
  psx::cpu::callGuestNow(
      *core, "continue", kImageDrawer, 0x80u, y, kCardLineImage + core->mem_r32(kPort), 0u);
}

// The answer `save <slot>` gives a save menu state waiting for Cross; empty to leave it waiting.
std::optional<std::uint32_t> saveAnswer(Core &core, std::uint32_t menu, std::uint32_t slot) {
  switch (menu) {
  case kSaveSameSlot:
    return core.mem_r32(kLoaded) != 0u && core.mem_r32(kLoadedSlot) == slot ? 0u : 1u;
  case kSavePickCard:
  case kSaveCreate:
  case kSaveOverwrite:
    return 0u;
  case kSavePickSlot:
    return slot;
  case kSaveDone:
    return core.mem_r32(kSelection);
  default:
    return std::nullopt;
  }
}

// A save the game wrote and verified becomes the newest CardAutosave copy, its stamp with it.
void keepFile(Core &core) {
  std::array<char, 32> name{};
  core.readCString(core.mem_r32(kFileName), name.data(), name.size());
  core.game->cardAutosave.kept(name.data(), kFileBytes);
}

void autosave(Core *core) {
  const std::uint32_t mode = core->mem_r32(kMode);
  if (!psx::cpu::callOriginalOrPropagate(*core, kAutosave)) {
    return;
  }
  if (mode == kAutosaveVerify && core->mem_r32(kMode) == kAutosaveEnd &&
      core->mem_r32(kAutosaveResult) == 0u) {
    keepFile(*core);
  }
}

void saveMenu(Core *core) {
  spyro::ContinueState &continueState = state(*core);
  const std::uint32_t menu = core->mem_r32(kMenu);
  const std::uint32_t pressed = core->mem_r32(kPressed);
  if (continueState.saveRequest && core->mem_r32(kMenuFrames) >= kSaveInputFrames) {
    if (const std::optional<std::uint32_t> answer = saveAnswer(*core, menu, *continueState.saveRequest)) {
      core->mem_w32(kSelection, *answer);
      core->mem_w32(kPressed, pressed | kPadCross);
    }
  }
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, kSaveMenu);
  core->mem_w32(kPressed, pressed);
  if (!returned) {
    return;
  }
  const std::uint32_t now = core->mem_r32(kMenu);
  if (menu == kSaveWriting && now == kSaveDone) {
    keepFile(*core);
  }
  if (continueState.saveRequest && menu == kSaveDone && now != kSaveDone) {
    lucent::info("continue", "save {} written", *continueState.saveRequest);
    continueState.saveRequest.reset();
  }
}

} // namespace

void landed(Core &core, const psx::code_module::Digest &content) {
  if (content.hex != title_strings::kBootOverlaySha256) {
    return;
  }
  (void)psx::cpu::tryInstallNativeOverride(core, kCardWrite, "spyro2-card-write", cardWrite);
  (void)psx::cpu::tryInstallNativeOverride(core, kTitleUpdate, "spyro2-continue-update", titleUpdate);
  (void)psx::cpu::tryInstallNativeOverride(core, kTitleDraw, "spyro2-continue-draw", titleDraw);
  (void)psx::cpu::tryInstallNativeOverride(core, kCardLine, "spyro2-continue-card-line", cardLine);
  (void)psx::cpu::tryInstallNativeOverride(core, kSaveMenu, "spyro2-save-menu", saveMenu);
  (void)psx::cpu::tryInstallNativeOverride(core, kAutosave, "spyro2-autosave", autosave);
}

std::string openSaveMenu(Core &core, std::uint32_t slot) {
  state(core).saveRequest = slot;
  psx::cpu::callGuestNow(core, "save", kEnterPause);
  core.mem_w32(kPausePhase, kPauseMenuPhase);
  core.mem_w32(kPauseFrames, kPauseMenuFrames);
  core.mem_w32(kPauseSubmenu, kSaveSubmenu);
  core.mem_w32(kPauseItem, 0u);
  return lucent::format("save menu opened for slot {}", slot);
}

} // namespace spyro2::continue_menu
