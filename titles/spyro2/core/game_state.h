// game_state.h — SCUS_944.25's game state word and the states the render owners test.
#pragma once

#include <cstdint>

namespace spyro2 {

// The draw's switch operand (lw in 0x800156FC).
inline constexpr std::uint32_t kGameState = 0x800681C8u;
// The title screen's state.
inline constexpr std::uint32_t kTitleScreenGameState = 11u;
// The title screen's own state word; 2 holds the finished logo while "press start" waits.
inline constexpr std::uint32_t kTitleScreenState = 0x80067E0Cu;
inline constexpr std::uint32_t kTitleScreenWaiting = 2u;
// The title scene's frame. FUN_80079DF0 plays it to 0x654 and from there goes round from 0x408: the others have left.
inline constexpr std::uint32_t kTitleSceneFrame = 0x80068C44u;
inline constexpr std::uint32_t kTitleSceneLoop = 0x408u;
// Its cues: state 0 gives way to the menu's states at the first, where a press takes it too; state 2 puts the logo up
// at the second.
inline constexpr std::uint32_t kTitleSceneMenu = 0x294u;
inline constexpr std::uint32_t kTitleSceneLogo = 0x348u;

} // namespace spyro2
