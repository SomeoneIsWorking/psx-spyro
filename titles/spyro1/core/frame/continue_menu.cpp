#include "spyro1/core/frame/continue_menu.h"

#include "core.h"
#include "core/newest_slot.h"
#include "core/session.h"
#include "core/single_card.h"
#include "execution_control.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro1/core/frame/guest_update_budget.h"
#include "spyro1/core/frame/save_screens.h"
#include "spyro1/core/frame/title_menu_draw.h"
#include "spyro1/core/frame/title_menu_facts.h"
#include "spyro1/core/frame/title_sprites.h"
#include "spyro1/core/guest_globals.h"

#include <lucent/log.h>

#include <array>
#include <string_view>
#include <utility>

namespace spyro1::continue_menu {
namespace {

// The title overlay (WAD.WAD 0x5B800, 0x3800 bytes at 0x8007AA38), as its read lands.
constexpr std::string_view kTitleOverlaySha256 =
    "8ee66fe644407bf15f93af1615045fbaca17fe3daa9f3b67f38bee2277a94c7c";

using namespace title_menu;

// SaveSlotInfo g_nSaveSlotLoaded_s: the session's slot, which the save menu writes.
constexpr std::uint32_t kSessionSlot = 0x80078D1Cu;

constexpr std::uint32_t kSlots = 3;
constexpr std::uint32_t kFirstSlot = 0x200u;
constexpr std::uint32_t kSlotBytes = 0x600u;
constexpr std::uint32_t kFileBytes = 0x1400u;
constexpr std::uint32_t kMemCardSaveName = 0x80010DB8u; // g_szMemCardSaveName

constexpr std::uint32_t kMovedFrames = 16;
constexpr std::uint32_t kNoMenu = 0xFFFFFFFFu;

constexpr std::uint32_t kTitleUpdate = 0x8007ABACu;
constexpr std::uint32_t kPlayUiSound = 0x8007AAD4u;  // TITLE_SFX_*
constexpr std::uint32_t kMemCardWrite = 0x800670E4u; // (port, name, buffer, offset, bytes)
constexpr std::uint32_t kSaveMenuUpdate = 0x800314B4u;
constexpr std::uint32_t kBeginSaveMenu = 0x8002CCC8u; // BeginSaveMenuFromWorld(host)
constexpr std::uint32_t kSfxMove = 0;
constexpr std::uint32_t kSfxSelect = 1;
// MemCardSync, and the port word MemCardLoad and RunMemCardInfoOp set.
constexpr spyro::CardLibrary kCardLibrary{.sync = 0x80067628u, .probedPort = 0x80075B5Cu};

// GS_SAVE_MENU's record (open-spyro save_menu.h).
constexpr std::uint32_t kSaveMenuMode = 0x80078D00u;
constexpr std::uint32_t kSaveMenuPhase = 0x80078D04u;
constexpr std::uint32_t kSaveMenuCursor = 0x80078D08u;
constexpr std::uint32_t kSaveMenuScreen = 0x80078D0Cu;
constexpr std::uint32_t kGamestateSaveMenu = 11; // GS_SAVE_MENU
constexpr std::uint32_t kSaveModeMenu = 1;
constexpr std::uint32_t kScreenMain = 0;
constexpr std::uint32_t kScreenSaving = 2;
constexpr std::uint32_t kScreenNoCard = 3;
constexpr std::uint32_t kScreenNoFile = 4;
constexpr std::uint32_t kScreenError = 5;
constexpr std::uint32_t kScreenSaved = 7;
constexpr std::uint32_t kRowSave = 0;
constexpr std::uint32_t kSaveInputPhase = 8;

spyro::ContinueState &state(Core &core) {
  return spyro::session(core).continueMenu;
}

std::uint32_t saveAt(Core &core, std::uint32_t slot) {
  return core.mem_r32(kSaves + slot * 4u);
}

// The stamped newest slot of the file the card check read, else the first used, as LOAD_SLOT's
// default.
std::optional<std::uint32_t> continueSlot(Core &core) {
  const auto used = [&core](std::uint32_t slot) {
    return core.mem_r8(saveAt(core, slot) + kSaveLevelVisited) != 0u;
  };
  const std::optional<std::uint32_t> stamped = spyro::newestSlot(core, core.mem_r32(kFile), kSlots);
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

void titleUpdate(Core *core) {
  spyro::ContinueRow &row = state(*core).row;
  const bool saveSelect = core->mem_r32(kMode) == kSaveSelect;
  const bool newOrLoad = saveSelect && core->mem_r32(kMenu) == kNewOrLoad;
  const std::uint32_t previous =
      std::exchange(row.lastMenu, saveSelect ? core->mem_r32(kMenu) : kNoMenu);
  const bool entered = newOrLoad && previous != kNewOrLoad;
  const std::uint32_t pressed = core->mem_r32(guest::kPad);
  std::uint32_t seen = save_screens::answerTitle(*core, previous);
  if (!entered && newOrLoad && core->mem_r32(kAnimTimer) >= kInputFrames) {
    const spyro::MenuMove move = spyro::moveMenu(row, core->mem_r32(kSelection) == 0u, seen);
    if (move.moved) {
      psx::cpu::callGuestNow(*core, "continue", kPlayUiSound, kSfxMove);
      core->mem_w32(kAnimTimer, kMovedFrames);
      core->mem_w32(kSelection, move.choice == spyro::MenuChoice::LoadGame ? 1u : 0u);
    } else if (move.picked && row.selected) {
      // LOAD_SLOT's confirm on the slot: Sparx reset, ApplySaveGameBuffer, START_GAME.
      core->mem_w32(kMenu, kLoadSlot);
      core->mem_w32(kSelection, *row.slot);
      seen = kPadCross;
      lucent::info("continue", "slot {} loading", *row.slot);
    } else if (move.picked && row.options) {
      psx::cpu::callGuestNow(*core, "options", kPlayUiSound, kSfxSelect);
      spyro::openOptions(*core);
      seen = 0u;
    }
    seen &= ~spyro::kPadDirections;
  }
  core->mem_w32(guest::kPad, seen);
  // The update's own bound: START_GAME's MemCardSync(0) waits on the card across fields.
  const spyro::SingleCardScope oneCard(*core);
  const bool returned = psx::cpu::completeOrPropagate(
      *core,
      psx::cpu::callOriginal(
          *core, kTitleUpdate, psx::cpu::ExecutionBudget::fromCycles(kGuestUpdateCycles)));
  core->mem_w32(guest::kPad, pressed);
  if (!returned) {
    return;
  }
  if (entered) {
    // The update points apSaves at the file's saves each SAVE_SELECT frame.
    row.slot = continueSlot(*core);
    // Selected on entry from the card check, not on a return from a slot picker.
    row.selected = row.slot.has_value() && previous == kNoMenu;
    row.options = false;
    if (!row.slot) {
      // Retail opens on LOAD GAME, which the list leaves out without a save.
      core->mem_w32(kSelection, 0u);
    }
  }
}

// Titlescreen_EmitSpriteQuad(x, y, sprite, colour).
void emitSprite(Core *core) {
  const std::uint32_t sprite = core->r[psx::cpu::kA2];
  if (sprite == title_sprites::kPressStart && core->game->nobodyPlays) {
    return;
  }
  if (title_menu_draw::drawSprite(*core, state(*core).row)) {
    return;
  }
  if (sprite != title_sprites::kBorder && save_screens::drawTitleMessage(*core)) {
    return;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kEmitSprite);
}

void cardSync(Core *core) {
  spyro::syncSingleCard(*core, kCardLibrary);
}

// MemCardWrite(port, name, buffer, offset, bytes).
void memCardWrite(Core *core) {
  const std::uint32_t name = core->r[psx::cpu::kA1];
  const std::uint32_t buffer = core->r[psx::cpu::kA2];
  const std::uint32_t offset = core->r[psx::cpu::kA3];
  const std::uint32_t bytes = core->mem_r32(core->r[psx::cpu::kSp] + 0x10u);
  if (offset == 0u) {
    spyro::carryNewestSlot(*core, name, buffer);
  }
  if (!psx::cpu::callOriginalOrPropagate(*core, kMemCardWrite)) {
    return;
  }
  if (bytes == kSlotBytes && offset >= kFirstSlot && (offset - kFirstSlot) % kSlotBytes == 0u) {
    spyro::stampNewestSlot(*core, name, (offset - kFirstSlot) / kSlotBytes);
  }
}

void saveMenuUpdate(Core *core) {
  spyro::ContinueState &continueState = state(*core);
  if (core->mem_r32(kSaveMenuMode) != kSaveModeMenu) {
    save_screens::rewordSavePrompt(*core);
  }
  const std::uint32_t screen = core->mem_r32(kSaveMenuScreen);
  const std::uint32_t pressed = core->mem_r32(guest::kPad);
  const bool takesInput = core->mem_r32(kSaveMenuMode) == kSaveModeMenu &&
                          core->mem_r32(kSaveMenuPhase) >= kSaveInputPhase;
  if (continueState.saveRequest && takesInput &&
      (screen == kScreenMain || screen == kScreenSaved)) {
    if (screen == kScreenMain) {
      core->mem_w32(kSaveMenuCursor, kRowSave);
    }
    core->mem_w32(guest::kPad, pressed | kPadCross);
  }
  const bool returned = psx::cpu::callOriginalOrPropagate(*core, kSaveMenuUpdate);
  core->mem_w32(guest::kPad, pressed);
  if (!returned) {
    return;
  }
  const std::uint32_t now = core->mem_r32(kSaveMenuScreen);
  if (screen == kScreenSaving && now == kScreenSaved) {
    std::array<char, 32> name{};
    core->readCString(kMemCardSaveName, name.data(), name.size());
    core->game->cardAutosave.kept(name.data(), kFileBytes);
  }
  if (!continueState.saveRequest) {
    return;
  }
  if (now == kScreenNoCard || now == kScreenNoFile || now == kScreenError) {
    lucent::warn(
        "continue", "save {} refused by the card: screen {}", *continueState.saveRequest, now);
    continueState.saveRequest.reset();
  } else if (screen == kScreenSaved && core->mem_r32(guest::kGamestate) != kGamestateSaveMenu) {
    lucent::info("continue", "save {} written", *continueState.saveRequest);
    continueState.saveRequest.reset();
  }
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kMemCardWrite, "spyro1-card-write", memCardWrite);
  psx::cpu::installNativeOverride(core, kSaveMenuUpdate, "spyro1-save-menu", saveMenuUpdate);
  psx::cpu::installNativeOverride(core, kCardLibrary.sync, "spyro1-card-sync", cardSync);
}

void landed(Core &core, const psx::code_module::Digest &content) {
  if (content.hex != kTitleOverlaySha256) {
    return;
  }
  (void)psx::cpu::tryInstallNativeOverride(
      core, kTitleUpdate, "spyro1-continue-update", titleUpdate);
  (void)psx::cpu::tryInstallNativeOverride(core, kEmitSprite, "spyro1-continue-sprite", emitSprite);
}

std::string openSaveMenu(Core &core, std::uint32_t host, std::uint32_t slot) {
  state(core).saveRequest = slot;
  core.mem_w32(kSessionSlot, slot);
  psx::cpu::callGuestNow(core, "save", kBeginSaveMenu, host);
  return lucent::format("save prompt opened for slot {}", slot);
}

} // namespace spyro1::continue_menu
