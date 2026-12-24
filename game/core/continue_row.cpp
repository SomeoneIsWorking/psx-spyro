#include "core/continue_row.h"

namespace spyro {
namespace {

constexpr std::uint32_t kPadStart = 0x0800u;
constexpr std::uint32_t kPadUp = 0x1000u;
constexpr std::uint32_t kPadDown = 0x4000u;
constexpr std::uint32_t kPadCross = 0x0040u;

} // namespace

bool offers(const ContinueRow &row, MenuChoice choice) {
  return row.slot.has_value() || choice == MenuChoice::NewGame || choice == MenuChoice::Options;
}

MenuChoice menuChoice(const ContinueRow &row, bool newGame) {
  if (row.options) {
    return MenuChoice::Options;
  }
  if (row.selected) {
    return MenuChoice::Continue;
  }
  return newGame ? MenuChoice::NewGame : MenuChoice::LoadGame;
}

MenuMove moveMenu(ContinueRow &row, bool newGame, std::uint32_t pressed) {
  constexpr std::uint32_t kChoices = 4;
  const MenuChoice choice = menuChoice(row, newGame);
  const bool up = (pressed & kPadUp) != 0u;
  if (!up && (pressed & kPadDown) == 0u) {
    return {.choice = choice, .picked = (pressed & (kPadStart | kPadCross)) != 0u};
  }
  auto at = static_cast<std::uint32_t>(choice);
  do {
    at = (at + (up ? kChoices - 1u : 1u)) % kChoices;
  } while (!offers(row, static_cast<MenuChoice>(at)));
  const auto next = static_cast<MenuChoice>(at);
  row.selected = next == MenuChoice::Continue;
  row.options = next == MenuChoice::Options;
  return {.choice = next, .moved = true};
}

} // namespace spyro
