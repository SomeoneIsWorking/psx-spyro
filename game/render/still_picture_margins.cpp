#include "render/still_picture_margins.h"

#include "core.h"
#include "game.h"

#include <cstdint>

namespace spyro::still_picture_margins {
namespace {

constexpr std::uint32_t kFirstPictureStep = 1u;
constexpr std::uint32_t kLastPictureStep = 2u;
constexpr std::uint32_t kClearColour = 0x19u; // DRAWENV r0, g0, b0

} // namespace

void blacken(Core &core, const Facts &facts, const DrawSectionFacts &section) {
  const std::uint32_t step = core.mem_r32(facts.step);
  if (!core.game->guestDisplay.plan().widescreen() || step < kFirstPictureStep ||
      step > kLastPictureStep) {
    return;
  }
  for (const std::uint32_t buffer : {section.buffer0, section.buffer1}) {
    for (std::uint32_t channel = 0; channel < 3u; ++channel) {
      core.mem_w8(buffer + kClearColour + channel, 0u);
    }
  }
}

} // namespace spyro::still_picture_margins
