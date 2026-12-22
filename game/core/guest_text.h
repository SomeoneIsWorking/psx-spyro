// guest_text.h — a title's own strings reworded in guest memory, so its text drawer shows the
// port's words in the game's lettering.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

class Core;

namespace spyro {

struct Rewording {
  std::uint32_t address = 0;
  std::string_view retail;
  std::string_view words; // no longer than `retail`
};

// Whether `text`, ended by a zero, is at `address`.
bool holdsText(Core &core, std::uint32_t address, std::string_view text);

// Writes each entry whose retail words are in memory; one already reworded is left, and other bytes
// there are reported and left.
void rewordTexts(Core &core, std::span<const Rewording> texts);

constexpr bool rewordingsFit(std::span<const Rewording> texts) {
  for (const Rewording &text : texts) {
    if (text.words.size() > text.retail.size()) {
      return false;
    }
  }
  return true;
}

} // namespace spyro
