// engine_light_aim.h — Spyro 2 and 3's aim at the sun for psxport's shadow pass (plan 0258): the
// draw body's play state run from a camera standing toward the light from Spyro, looking along it.
#pragma once

#include "core/draw_section.h"
#include "shadow_scene.h"

#include <cstdint>
#include <span>

namespace spyro {

struct EngineLightFacts {
  std::uint32_t spyro = 0;    // his record, the position words first
  std::uint32_t farDepth = 0; // the far pass's draw distance, a depth from the eye
  // The switch's states that draw the level through the play handler.
  std::span<const std::uint32_t> playStates;
};

class EngineLightAim final : public psx::present::ShadowAim {
public:
  EngineLightAim(const DrawSectionFacts &section, const EngineLightFacts &light)
      : section_(section), light_(light) {}

  [[nodiscard]] std::optional<psx::present::ShadowScene> scene(Core & /*core*/) override {
    return std::nullopt;
  }
  [[nodiscard]] std::optional<psx::present::ShadowLight>
  aim(Core &core, psx::present::GuestRedraw &redraw) const override;

private:
  const DrawSectionFacts &section_;
  const EngineLightFacts &light_;
};

} // namespace spyro
