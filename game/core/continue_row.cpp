#include "core/continue_row.h"

namespace spyro {
namespace {

constexpr std::uint32_t kPadStart = 0x0800u;
constexpr std::uint32_t kPadUp = 0x1000u;
constexpr std::uint32_t kPadRight = 0x2000u;
constexpr std::uint32_t kPadDown = 0x4000u;
constexpr std::uint32_t kPadLeft = 0x8000u;
constexpr std::uint32_t kPadCross = 0x0040u;

} // namespace

ContinueInput takeContinueInput(ContinueRow &row, std::uint32_t pressed) {
  ContinueInput input;
  if (row.selected) {
    input.taken = kPadUp | kPadDown | kPadLeft | kPadRight | kPadStart | kPadCross;
    if ((pressed & kPadUp) != 0u) {
      row.selected = false;
      input.moved = true;
    } else {
      input.load = (pressed & (kPadStart | kPadCross)) != 0u;
    }
  } else if ((pressed & kPadDown) != 0u) {
    input.taken = kPadDown;
    row.selected = true;
    input.moved = true;
  }
  return input;
}

MenuMove moveMenu(MenuChoice choice, std::uint32_t pressed) {
  constexpr std::uint32_t kChoices = 3;
  const auto at = static_cast<std::uint32_t>(choice);
  if ((pressed & kPadUp) != 0u) {
    return {.choice = static_cast<MenuChoice>((at + kChoices - 1u) % kChoices), .moved = true};
  }
  if ((pressed & kPadDown) != 0u) {
    return {.choice = static_cast<MenuChoice>((at + 1u) % kChoices), .moved = true};
  }
  return {.choice = choice, .picked = (pressed & (kPadStart | kPadCross)) != 0u};
}

} // namespace spyro
