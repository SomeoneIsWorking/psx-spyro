#include "render/engine_light_aim.h"

#include "core.h"
#include "guest_redraw.h"
#include "render/real_shadows.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace spyro {

std::optional<psx::present::ShadowLight> EngineLightAim::aim(Core &core,
                                                             psx::present::GuestRedraw &redraw) const {
  if (!real_shadows::enabled() ||
      std::ranges::find(light_.playStates, core.mem_r32(section_.gameState)) ==
          light_.playStates.end()) {
    return std::nullopt;
  }
  const real_shadows::LightEye light =
      real_shadows::lightEye(core, light_.spyro, section_.cameraPosition);
  // The far pass's draw distance is a depth from the drawing eye: from the light's, what lies
  // within it of the camera stays within it.
  redraw.writeWord(light_.farDepth, core.mem_r32(light_.farDepth) + light.further);
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    redraw.writeWord(section_.cameraPosition + 4u * axis,
                     static_cast<std::uint32_t>(light.eye.at(axis)));
  }
  // Rx * Ry * Rz (SCUS_944.25 0x8001C2F8's two MulMatrix calls) with no roll: the view z row is
  // (-cos b sin c, sin b, cos b cos c) for the second and third angles b, c.
  const std::array<double, 3> &turned = light.turned;
  const std::array<std::uint32_t, 3> angles{
      0u,
      real_shadows::guestAngle(std::asin(turned[1])),
      real_shadows::guestAngle(std::atan2(-turned[0], turned[2]))};
  for (std::uint32_t i = 0; i < 3; ++i) {
    redraw.writeHalf(section_.cameraAngles + 2u * i, static_cast<std::uint16_t>(angles.at(i)));
  }
  // The section builds the same matrices again from these angles as its first step.
  const std::array<std::uint32_t, 3> builder{
      section_.cameraAngles, section_.viewRotation, section_.projectionRotation};
  if (!redraw.dispatch(section_.cameraBuilder, builder)) {
    return std::nullopt;
  }
  std::array<std::uint32_t, 5> projection{};
  for (std::uint32_t i = 0; i < projection.size(); ++i) {
    projection.at(i) = core.mem_r32(section_.projectionRotation + 4u * i);
  }
  lucent::debug("shadow",
                "light axis ({:.3f},{:.3f},{:.3f}), view z row ({},{},{})",
                turned[0],
                turned[1],
                turned[2],
                static_cast<std::int16_t>(core.mem_r16(section_.viewRotation + 12u)),
                static_cast<std::int16_t>(core.mem_r16(section_.viewRotation + 14u)),
                static_cast<std::int16_t>(core.mem_r16(section_.viewRotation + 16u)));
  return real_shadows::light(core, projection, light.eye);
}

} // namespace spyro
