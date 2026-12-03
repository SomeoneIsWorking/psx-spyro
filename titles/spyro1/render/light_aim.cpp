#include "spyro1/render/light_aim.h"

#include "core.h"
#include "guest_redraw.h"
#include "render/real_shadows.h"
#include "spyro1/core/guest_globals.h"
#include "spyro1/render/terrain_facts.h"
#include "spyro1/render/terrain_image.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace spyro1::light {
namespace {

// InitLightVectorConstants' light vector; the sun stands the other way.
constexpr std::array<double, 3> kLightVector{-0x9D5, -0x99A, -0xB20};
// The light's eye stands this many times the camera's distance from Spyro.
constexpr double kEyeDistance = 3.0;
constexpr float kStrength = 0.45F;
// Half the shadow map's width across the light, in world units: about what the camera sees around
// Spyro.
constexpr float kReach = 10240.0F;
constexpr double kTurn = 4096.0;

std::array<std::int32_t, 3> words(Core &core, std::uint32_t at) {
  std::array<std::int32_t, 3> out{};
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    out.at(axis) = static_cast<std::int32_t>(core.mem_r32(at + 4u * axis));
  }
  return out;
}

// In the guest's unit, 4096 a turn.
std::uint32_t angle(double radians) {
  return static_cast<std::uint32_t>(std::lround(radians / (2.0 * std::numbers::pi) * kTurn)) &
         0xFFFu;
}

} // namespace

std::optional<psx::present::ShadowLight> LightAim::aim(Core &core,
                                                       psx::present::GuestRedraw &redraw) const {
  if (!spyro::real_shadows::enabled() ||
      core.mem_r32(guest::kGamestate) != guest::kGamestatePlaying) {
    return std::nullopt;
  }
  const std::array<std::int32_t, 3> spyro = words(core, guest::kSpyro);
  const std::array<std::int32_t, 3> camera = words(core, guest::kCameraPosition);
  double reach = 0.0;
  for (std::size_t axis = 0; axis < 3; ++axis) {
    const double d = static_cast<double>(camera.at(axis)) - spyro.at(axis);
    reach += d * d;
  }
  const double cameraReach = std::sqrt(reach);
  reach = cameraReach * kEyeDistance;
  // The level's near/far handover and draw distance are depths from the drawing eye: from the
  // light's, what lies within them of the camera stays within them.
  const auto further = static_cast<std::uint32_t>(std::lround(reach + cameraReach));
  for (const std::uint32_t depth : {terrain::lod::kNearDepth, terrain::lod::kFarDepth}) {
    const std::uint32_t at = terrain::kFacts.lodTable + depth;
    redraw.writeWord(at, core.mem_r32(at) + further);
  }
  const double length = std::hypot(kLightVector[0], kLightVector[1], kLightVector[2]);
  // The light looks along its vector; the builder's view z row is (-sin b sin a, sin b cos a, cos
  // b) for angles a, b.
  std::array<double, 3> look{};
  std::array<std::int32_t, 3> eye{};
  for (std::size_t axis = 0; axis < 3; ++axis) {
    look.at(axis) = kLightVector.at(axis) / length;
    eye.at(axis) = spyro.at(axis) - static_cast<std::int32_t>(std::lround(look.at(axis) * reach));
    redraw.writeWord(guest::kCameraPosition + 4u * static_cast<std::uint32_t>(axis),
                     static_cast<std::uint32_t>(eye.at(axis)));
  }
  // The matrix turns (-y, -z, x) of a world offset.
  const std::array<double, 3> turned{-look[1], -look[2], look[0]};
  const std::uint32_t aroundX = angle(std::atan2(-turned[0], turned[1]));
  const std::uint32_t aroundY = angle(std::acos(turned[2]));
  redraw.writeHalf(guest::kCameraRotationX, static_cast<std::uint16_t>(aroundX));
  redraw.writeHalf(guest::kCameraRotationY, static_cast<std::uint16_t>(aroundY));
  redraw.writeHalf(guest::kCameraRotationZ, 0);
  const spyro::guest_camera::Angles fine{
      .aroundX = static_cast<std::int32_t>(aroundX << spyro::guest_camera::kFineBits),
      .aroundY = static_cast<std::int32_t>(aroundY << spyro::guest_camera::kFineBits),
      .aroundZ = 0};
  return psx::present::ShadowLight{
      .camera = spyro::real_shadows::sceneCamera(
          core, terrain::kTerrainImage.camera(core, fine).projection, eye),
      .strength = kStrength,
      .reach = kReach};
}

} // namespace spyro1::light
