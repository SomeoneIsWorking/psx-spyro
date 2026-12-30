#include "core/follow_camera.h"

#include "core.h"
#include "core/boot_prefix_runtime.h"
#include "core/guest_camera.h"
#include "core/session.h"
#include "core/stick_camera.h"
#include "native_dispatch.h"

namespace spyro {
namespace {

using namespace guest_camera;

constexpr std::uint32_t kRotating = 1u;
constexpr std::uint32_t kPollModes[] = {0u, 1u, 6u};
// The mode Spyro's moving states pick (S2 D_80061468, S3 D_80068CAC); 0 stands, 6 holds after a
// shoulder turn until he moves.
constexpr std::uint32_t kTrailMode = 1u;
constexpr std::uint32_t kStandMode = 0u;
constexpr std::uint32_t kWaitMode = 6u;
constexpr std::uint32_t kWaitOver = 1u; // the stand mode's substate that does not wait again

const FollowCameraFacts &factsOf(const Core &core) {
  return static_cast<const BootPrefixRuntime &>(core.runtime).followCamera();
}

bool pollRefused(Core &core, const FollowCameraFacts &facts) {
  const std::uint32_t held = core.mem_r32(facts.padHeld);
  return (facts.gamestate != 0u && core.mem_r32(facts.gamestate) == facts.refusedGamestate) ||
         (held & facts.refusedHeld) != 0u || core.mem_r32(facts.spyroBusy) != 0u;
}

// The stick takes the camera only where the poll ran unrefused and nothing locked the camera.
bool stickFollows(Core &core, const FollowCameraFacts &facts) {
  const std::uint32_t mode = core.mem_r32(facts.camera + kMode);
  bool polled = false;
  for (const std::uint32_t pollMode : kPollModes) {
    polled = polled || mode == pollMode;
  }
  return polled && core.mem_r32(facts.camera + kLocked) == 0u && !pollRefused(core, facts);
}

// With no shoulder held, the stick's x sets the override and the rotating state as a shoulder press
// does. The mouse's motion is a distance, so it moves the camera's own angles by it.
void shoulderPoll(Core *core) {
  const FollowCameraFacts &facts = factsOf(*core);
  const auto speed = static_cast<std::int32_t>(core->r[4]);
  if (!psx::cpu::callOriginalOrPropagate(*core, facts.shoulderPoll)) {
    return;
  }
  StickHold &hold = session(*core).stickHold;
  if (pollRefused(*core, facts) || (core->mem_r32(facts.padHeld) & facts.turnButtons) != 0u) {
    hold.drop();
    return;
  }
  const psx::input::CameraLook stick = rightStickCamera(*core);
  if (stick.x != 0.0 || stick.y != 0.0) {
    hold.touched(*core);
  }
  // A falling azimuth looks right.
  const std::int32_t yaw = scaledBy(-stick.x, speed);
  if (yaw != 0) {
    core->mem_w32(facts.camera + kAzimuthOverride, static_cast<std::uint32_t>(yaw));
    core->mem_w32(facts.camera + kRotationState, kRotating);
  }
  const MouseLook mouse = hold.takeMouse(
      *core, static_cast<std::int32_t>(core->mem_r32(facts.camera + kTargetElevation)));
  if (core->mem_r32(facts.camera + kLocked) != 0u) {
    return;
  }
  // The wait after a shoulder turn steps its elevation toward a fixed one (S2 0x80021558), so a
  // look ends it the way the game does when its time is up (S2 0x80021DC0, S3 0x80017028). The
  // hold then keeps the azimuth.
  if ((stick.y != 0.0 || mouse.look.elevation != 0 || mouse.look.bias != 0) &&
      core->mem_r32(facts.camera + kMode) == kWaitMode) {
    core->mem_w32(facts.camera + kMode, kStandMode);
    core->mem_w32(facts.camera + kSubstate, kWaitOver);
    core->mem_w32(facts.camera + kModeTimer, 0u);
  }
  turnAngle(*core, facts.camera + kAzimuth, -mouse.turn);
  if (mouse.look.elevation != 0) {
    core->mem_w32(
        facts.camera + kElevation,
        static_cast<std::uint32_t>(mouse.elevationFrom(core->mem_r32(facts.camera + kElevation))));
  }
  turnAngle(*core, facts.camera + kBias, mouse.look.bias);
}

// Row 1 holds the stick's look for the one error computation and gets the game's own target back
// after it.
void errorCompute(Core *core) {
  const FollowCameraFacts &facts = factsOf(*core);
  StickLook look;
  const bool follows = stickFollows(*core, facts);
  if (follows) {
    look =
        stickLook(*core, static_cast<std::int32_t>(core->mem_r32(facts.camera + kTargetElevation)));
  }
  const auto shift = [&](std::uint32_t offset, std::int32_t by) {
    core->mem_w32(facts.camera + offset,
                  core->mem_r32(facts.camera + offset) + static_cast<std::uint32_t>(by));
  };
  shift(kTargetElevation, look.elevation);
  shift(kTargetBias, look.bias);
  (void)psx::cpu::callOriginalOrPropagate(*core, facts.errorCompute);
  shift(kTargetElevation, -look.elevation);
  shift(kTargetBias, -look.bias);
  // While the stick's hold is on, the follow's azimuth error, its pull back behind Spyro, is zero.
  StickHold &hold = session(*core).stickHold;
  if (!follows) {
    hold.drop();
    return;
  }
  const bool moving = core->mem_r32(facts.camera + kMode) == kTrailMode;
  if (hold.holds(*core, moving) && core->mem_r32(facts.camera + kAzimuthOverride) == 0u) {
    core->mem_w32(facts.camera + kAzimuthError, 0u);
  }
}

} // namespace

void registerFollowCamera(Core &core, const FollowCameraFacts &facts) {
  psx::cpu::installNativeOverride(
      core, facts.shoulderPoll, "spyro-shoulder-camera-poll", shoulderPoll);
  psx::cpu::installNativeOverride(core, facts.errorCompute, "spyro-camera-error", errorCompute);
}

} // namespace spyro
