// guest_camera.h — the camera record Spyro 2 and 3 share (spyro-2 include/camera.h), by the words
// the port reads and moves.
#pragma once

#include "core.h"

#include <cstdint>

namespace spyro::guest_camera {

inline constexpr std::uint32_t kMode = 0x4Cu;
inline constexpr std::uint32_t kSubstate = 0x50u;
inline constexpr std::uint32_t kModeTimer = 0x54u;
inline constexpr std::uint32_t kTargetElevation = 0x94u; // m_CameraPositions[1].pos.elevation
inline constexpr std::uint32_t kTargetBias =
    0x9Cu; // m_CameraPositions[1].yaw, where the free look splits to
inline constexpr std::uint32_t kAzimuth =
    0xA4u; // m_CameraPositions[2].pos.azimuth, where the camera is
inline constexpr std::uint32_t kElevation = 0xA8u;
inline constexpr std::uint32_t kBias = 0xB0u;         // m_CameraPositions[2].yaw
inline constexpr std::uint32_t kAzimuthError = 0xB8u; // m_CameraPositions[3].pos.azimuth
inline constexpr std::uint32_t kLocked =
    0x134u; // nonzero: modes 0 and 6 drop the override, mode 1 skips the poll
// The look view's own angles (m_CameraAzimuthAdjustment, m_CameraElevationAdjustment).
inline constexpr std::uint32_t kLookTurn = 0x148u;
inline constexpr std::uint32_t kLookLift = 0x14Cu;
inline constexpr std::uint32_t kAzimuthOverride = 0x150u;
inline constexpr std::uint32_t kRotationState = 0x154u;

// An angle as the camera's step leaves it: signed 12 bits, past half a turn wrapped.
[[nodiscard]] constexpr std::int32_t signedAngle(std::int32_t angle) {
  const std::int32_t word = angle & 0xFFF;
  return word > 0x800 ? word - 0x1000 : word;
}

inline void turnAngle(Core &core, std::uint32_t address, std::int32_t by) {
  if (by != 0) {
    core.mem_w32(address,
                 static_cast<std::uint32_t>(
                     signedAngle(static_cast<std::int32_t>(core.mem_r32(address)) + by)));
  }
}

} // namespace spyro::guest_camera
