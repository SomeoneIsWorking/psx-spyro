// light_aim.h — Spyro 1's aim at its light for psxport's shadow pass (plan 0258): GS_Playing's draw
// section run from a camera standing toward the light from Spyro, looking along the light.
//
// The light is g_anWorldLightDirVec's default (InitLightVectorConstants 0x80058C7C), the direction
// that lights the sprite queue and the secondary actors: a sun about 39 degrees up, on the side
// opposite that vector.
#pragma once

#include "shadow_scene.h"

namespace spyro1::light {

class LightAim final : public psx::present::ShadowAim {
public:
  [[nodiscard]] std::optional<psx::present::ShadowScene> scene(Core & /*core*/) override {
    return std::nullopt;
  }
  [[nodiscard]] std::optional<psx::present::ShadowLight>
  aim(Core &core, psx::present::GuestRedraw &redraw) const override;
};

} // namespace spyro1::light
