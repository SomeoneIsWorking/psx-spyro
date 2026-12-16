// continue_row.h — the Continue row a title adds to its save-select menu (G008) and the debug
// save request that writes a test save through the game's own save menu.
#pragma once

#include <cstdint>
#include <optional>

namespace spyro {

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

struct ContinueState {
  ContinueRow row;
  // `save <slot>`: the slot the game's own save menu is being walked to write.
  std::optional<std::uint32_t> saveRequest;
};

} // namespace spyro
