// continue_row.h — the Continue row a title adds to its save-select menu (G008) and the debug
// save request that writes a test save through the game's own save menu.
#pragma once

#include <cstdint>
#include <optional>

namespace spyro {

// The title menu's list, from the top (docs/plans/0277).
enum class MenuChoice : std::uint8_t { Continue, NewGame, LoadGame };

struct ContinueRow {
  // The slot Continue loads: the stamped newest, else the first used; empty without a save.
  std::optional<std::uint32_t> slot;
  // Continue is the selected row rather than the retail New Game / Load Game row.
  bool selected = false;
  // The title's menu draw is moving the line below the options down under the Continue row.
  bool lowered = false;
  // The menu the last update started in, to tell an entry from the menu before it.
  std::uint32_t lastMenu = 0xFFFFFFFFu;
};

// What one frame's pressed buttons did to the row while its menu takes input.
struct ContinueInput {
  // Buttons the row took, hidden from the menu's own update.
  std::uint32_t taken = 0;
  bool moved = false;
  bool load = false;
};

// Spyro's pad word (all three titles): Up leaves a selected Continue for the retail row and Down
// comes back to it; while Continue is selected the d-pad and the confirm buttons are its own, and
// Cross or Start loads.
ContinueInput takeContinueInput(ContinueRow &row, std::uint32_t pressed);

// One frame of that list: Up and Down move and wrap, Cross or Start picks.
struct MenuMove {
  MenuChoice choice;
  bool moved = false;
  bool picked = false;
};
MenuMove moveMenu(MenuChoice choice, std::uint32_t pressed);
// The d-pad, which the list keeps from the title's own update.
inline constexpr std::uint32_t kPadDirections = 0xF000u;

struct ContinueState {
  ContinueRow row;
  // `save <slot>`: the slot the game's own save menu is being walked to write.
  std::optional<std::uint32_t> saveRequest;
  // A title update that sees one card is running (single_card.h).
  bool singleCard = false;
};

} // namespace spyro
