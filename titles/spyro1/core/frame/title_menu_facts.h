// title_menu_facts.h — the title overlay's menu state and sprites, open-spyro names (titlescreen.h,
// title_state.h).
#pragma once

#include "core.h"
#include "core/continue_row.h"
#include "spyro1/core/guest_globals.h"

#include <cstdint>

namespace spyro1::title_menu {

// TitleState g_nTitleMode fields, after guest::kTitlescreenState.
inline constexpr std::uint32_t kTitle = guest::kTitlescreenState;
inline constexpr std::uint32_t kMode = kTitle + 0x00u;
inline constexpr std::uint32_t kMenu = kTitle + 0x04u;
inline constexpr std::uint32_t kAnimTimer = kTitle + 0x0Cu;
inline constexpr std::uint32_t kSubState = kTitle + 0x10u;
inline constexpr std::uint32_t kSelection = kTitle + 0x14u;
inline constexpr std::uint32_t kFile =
    kTitle + 0x4Cu; // MemCardSaveFile *: header, then three saves
inline constexpr std::uint32_t kSaves = kTitle + 0x50u;
// SaveGameBuffer levelVisited[0], set once played.
inline constexpr std::uint32_t kSaveLevelVisited = 0x40u;

// TITLE_MODE_*, and SAVE_SELECT's TITLE_MENU_*.
inline constexpr std::uint32_t kCardCheck = 1;
inline constexpr std::uint32_t kSaveSelect = 2;
inline constexpr std::uint32_t kRoute = 0;
inline constexpr std::uint32_t kNewSlot = 1;
inline constexpr std::uint32_t kOverwrite = 2;
inline constexpr std::uint32_t kLoadSlot = 3;
inline constexpr std::uint32_t kNewOrLoad = 4;

// The frames a screen shows before it takes a button.
inline constexpr std::uint32_t kInputFrames = 8;

inline constexpr std::uint32_t kEmitSprite =
    0x8007CD38u; // Titlescreen_EmitSpriteQuad(x, y, sprite, colour)
inline constexpr std::uint32_t kPadCross = 0x0040u;
inline constexpr std::uint32_t kPadTriangle = 0x0010u;

// NEW_OR_LOAD's chosen line: Continue is the port's, the other two are kSelection.
inline spyro::MenuChoice menuChoice(Core &core, const spyro::ContinueRow &row) {
  if (row.selected) {
    return spyro::MenuChoice::Continue;
  }
  return core.mem_r32(kSelection) == 0u ? spyro::MenuChoice::NewGame : spyro::MenuChoice::LoadGame;
}

} // namespace spyro1::title_menu
