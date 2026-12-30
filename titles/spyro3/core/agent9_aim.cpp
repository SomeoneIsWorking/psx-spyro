#include "spyro3/core/agent9_aim.h"

#include "core.h"
#include "core/guest_camera.h"
#include "core/session.h"
#include "core/stick_camera.h"
#include "guest_call.h"

#include <algorithm>
#include <cstdint>

namespace spyro3 {
namespace {

using namespace spyro::guest_camera;

constexpr std::uint32_t kCamera = 0x8006DFF8u;
constexpr std::uint32_t kPadHeld = 0x8006E538u;
constexpr std::uint32_t kPadL1R1 = 0xCu;

// The camera modes, named as spyro-3 include/camera.h does.
constexpr std::uint32_t kCentre = 0x8u;
constexpr std::uint32_t kPov = 0x1Fu;
constexpr std::uint32_t kStrafe = 0x27u;
constexpr std::uint32_t kDoom = 0x28u;

// g_Spyro (spyro-3 include/spyro.h).
constexpr std::uint32_t kSpyro = 0x80070328u;
constexpr std::uint32_t kAnimationState = kSpyro + 0x48u;
constexpr std::uint32_t kTargetYaw = kSpyro + 0xA4u;
constexpr std::uint32_t kBusy = kSpyro + 0x240u;
constexpr std::uint32_t kCritterMode = kSpyro + 0x24Cu;
constexpr std::uint32_t kCritterMoby = kSpyro + 0x250u;
constexpr std::uint32_t kAgent9 = 4u;
constexpr std::uint32_t kBombRaise = 0x7Au; // then hold and throw

constexpr std::uint32_t kTurnBody = 0x80041404u; // (angle): his yaw and, on a slope, his tilt

// The sniper view's level code (0x80095668 in Haunted Tomb) keeps its zoom in his tag.
constexpr std::uint32_t kTagZoom = 0x58u;
constexpr std::int32_t kPovLift = 0x200;

// What a full push of the left stick turns him by in a tick (0x80095D10 in Fireworks Factory).
constexpr std::int32_t kDoomStick = 30;
constexpr std::int32_t kStrafeStick = 20;

// The left stick's full speed in the sniper view: slower zoomed in, half with a bomb in hand.
std::int32_t povStick(Core &core) {
  const std::uint32_t tag = core.mem_r32(core.mem_r32(kCritterMoby));
  const auto zoom = static_cast<std::int32_t>(core.mem_r32(tag + kTagZoom));
  const std::int32_t speed = std::clamp(((0x555 - zoom) >> 8) + 1, 1, 5) * 0x10;
  const bool bomb = core.mem_r32(kAnimationState) - kBombRaise < 3u;
  return bomb ? speed / 2 : speed;
}

// The view's yaw and pitch are the look view's two words; it turns all the way round, and here a
// falling turn looks right.
void aimPov(Core &core) {
  const auto word = [&core](std::uint32_t offset) {
    return static_cast<std::int32_t>(core.mem_r32(kCamera + offset));
  };
  const spyro::FreeLookStep step =
      spyro::moveFreeLook(core,
                          {.turn = -word(kLookTurn), .lift = word(kLookLift)},
                          {.turn = 0x800, .up = kPovLift, .down = kPovLift, .around = true},
                          povStick(core));
  core.mem_w32(kCamera + kLookTurn, static_cast<std::uint32_t>(signedAngle(-step.to.turn)));
  core.mem_w32(kCamera + kLookLift, static_cast<std::uint32_t>(step.to.lift));
}

// He shoots where he faces, and the camera stays behind him.
void turnAgent9(Core &core, std::int32_t stick, bool cameraFollows) {
  const std::int32_t mouse = spyro::session(core).stickHold.takeSteps(core).x;
  const std::int32_t right = mouse + spyro::scaledBy(spyro::rightStickCamera(core).x, stick);
  if (right == 0) {
    return;
  }
  psx::cpu::callGuestNow(core, "Agent 9's aim", kTurnBody, static_cast<std::uint32_t>(-right));
  core.mem_w32(kTargetYaw, (core.mem_r32(kTargetYaw) - static_cast<std::uint32_t>(right)) & 0xFFFu);
  if (cameraFollows) {
    turnAngle(core, kCamera + kAzimuth, -mouse);
  }
}

} // namespace

void aimAgent9(Core &core) {
  if (core.mem_r32(kCritterMode) != kAgent9 || core.mem_r32(kBusy) != 0u) {
    return;
  }
  switch (core.mem_r32(kCamera + kMode)) {
  case kPov:
    aimPov(core);
    break;
  case kDoom:
    turnAgent9(core, kDoomStick, false);
    break;
  case kCentre:
  case kStrafe:
    if ((core.mem_r32(kPadHeld) & kPadL1R1) != 0u) {
      turnAgent9(core, kStrafeStick, true);
    }
    break;
  default:
    break;
  }
}

} // namespace spyro3
