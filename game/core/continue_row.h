// continue_row.h — the title menu's list, Continue at its head (G008, plan 0277) and Options at its
// foot (plan 0282), and the debug save request that writes a test save through the game's own save
// menu.
#pragma once

#include <cstdint>
#include <optional>

namespace spyro {

// The title menu's list, from the top. Without a save it has only New Game and Options.
enum class MenuChoice : std::uint8_t { Continue, NewGame, LoadGame, Options };

struct ContinueRow {
  // The slot Continue loads: the stamped newest, else the first used; empty without a save.
  std::optional<std::uint32_t> slot;
  // Continue or Options is the chosen line rather than one of the title's own New Game and Load
  // Game.
  bool selected = false;
  bool options = false;
  // The menu the last update started in, to tell an entry from the menu before it.
  std::uint32_t lastMenu = 0xFFFFFFFFu;
};

// One frame of that list: Up and Down move and wrap, Cross or Start picks.
struct MenuMove {
  MenuChoice choice;
  bool moved = false;
  bool picked = false;
};
// `newGame` is the title's own choice between New Game and Load Game. A move is taken into `row`;
// the title takes it into its own choice.
MenuMove moveMenu(ContinueRow &row, bool newGame, std::uint32_t pressed);
// The list's chosen line.
MenuChoice menuChoice(const ContinueRow &row, bool newGame);
// The list has this line.
bool offers(const ContinueRow &row, MenuChoice choice);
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
