#include "core/guest_text.h"

#include "core.h"

#include <lucent/log.h>

namespace spyro {

bool holdsText(Core &core, std::uint32_t address, std::string_view text) {
  for (const char letter : text) {
    if (core.mem_r8(address++) != static_cast<std::uint8_t>(letter)) {
      return false;
    }
  }
  return core.mem_r8(address) == 0u;
}

void rewordTexts(Core &core, std::span<const Rewording> texts) {
  for (const Rewording &text : texts) {
    if (holdsText(core, text.address, text.words)) {
      continue;
    }
    if (!holdsText(core, text.address, text.retail)) {
      lucent::error(
          "saves", "0x{:08X} does not hold '{}'; left as it is", text.address, text.retail);
      continue;
    }
    std::uint32_t at = text.address;
    for (const char letter : text.words) {
      core.mem_w8(at++, static_cast<std::uint8_t>(letter));
    }
    core.mem_w8(at, 0u);
  }
}

} // namespace spyro
