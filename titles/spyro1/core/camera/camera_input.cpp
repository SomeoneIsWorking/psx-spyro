#include "spyro1/core/camera/camera_input.h"

#include "core/native_execution.h"
#include "core/session.h"
#include "core/stick_camera.h"
#include "spyro1/core/guest_globals.h"
#include "spyro1/core/guest_gp.h"
#include "spyro1/core/native_state.h"

#include "gte_registers.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace spyro1::native {
namespace {

using spyro1::guest::kGp;
using spyro1::guest::kPlayerControlFlags;

// open-spyro names (config/symbol_addrs.txt, include/camera.h).
constexpr std::uint32_t kManualYawInput = kGp + 0x6C0u; // g_nCameraManualYawInput 0x80075924
constexpr std::uint32_t kCameraCurrentMode = 0x80076E28u;
constexpr std::uint32_t kCameraTargetYaw =
    0x80076E30u; // then pitch, distance, roll, pitch bias, yaw bias
constexpr std::uint32_t kCameraTargetPitch = kCameraTargetYaw + 4u;
constexpr std::uint32_t kCameraTargetPitchBias = kCameraTargetYaw + 0x10u;
constexpr std::uint32_t kCameraSpringYaw = 0x80076E48u; // the yaw the spring steps from
constexpr std::uint32_t kCameraSpringPitch = kCameraSpringYaw + 4u;
constexpr std::uint32_t kCameraSpringPitchBias = kCameraSpringYaw + 0x10u;
constexpr std::uint32_t kCameraYaw = 0x80076E60u; // re-derived from where the eye ended
constexpr std::uint32_t kCameraSpringYawBias = 0x80076E5Cu;
constexpr std::uint32_t kCameraSnapped = 0x80076E9Cu; // set when the walk reached its eye untouched
constexpr std::uint32_t kCameraLosClear = 0x800756B8u;
constexpr std::uint32_t kCameraStuckFrames = 0x80076E98u;
constexpr std::uint32_t kCameraParamsReferenceYaw = 0x80076EA4u;
constexpr std::uint32_t kCameraTargetParams = 0x80076EA8u;
constexpr std::uint32_t kPadHeld = 0x80077380u;
constexpr std::uint32_t kLockOnRequest = 0x1000u; // SPYRO_RQ_LOCK_ON
constexpr std::uint32_t kPadR2 = 0x2u;
constexpr std::uint32_t kPadL2 = 0x1u;
constexpr std::uint32_t kManualYawRight = 0xFFFFFC00u;
constexpr std::uint32_t kManualYawLeft = 0x400u;
constexpr std::int32_t kManualYawFull = 0x400;
constexpr std::uint32_t kAngleMask = 0xFFFu;
constexpr std::uint32_t kFreeLookMode = 0x80000009u; // CAM_HELD | CAM_MODE_FREE_LOOK
// g_anCameraScriptStickIntegrator: the free look's turn and lift. UpdateCameraSpringForMode adds
// the directions to them, clamps them and adds them to the target after this load.
constexpr std::uint32_t kFreeLookTurn = 0x80076EACu;
constexpr std::uint32_t kFreeLookLift = kFreeLookTurn + 4u;
constexpr std::int32_t kFreeLookStick = 0x3F;        // a full push of the left stick in a tick
constexpr std::uint32_t kTargetLoadHi = 0x80070000u; // the body's last `lui $at`
constexpr std::int32_t kAngleTurn = 0x1000;
constexpr std::int32_t kAngleHalf = 0x800;
// UpdateGameplayCamera's on-screen test (open-spyro camera.h, gpu_prim.h): Spyro projected more
// than this far from the screen's centre counts the camera stuck, and a stuck camera refuses the
// manual yaw.
constexpr std::int32_t kScreenWidth = 0x200;
constexpr std::int32_t kOnscreenMarginX = 0x20;
constexpr std::int32_t kOnscreenHalfWidth = kScreenWidth / 2 - kOnscreenMarginX - 1;
// AdvanceCameraSpringStep's tables, six halfwords an axis, one a tuning column; the yaw bias is
// axis 5. A bias state under the snap threshold is zeroed, so the spring leaves a bias that close
// to its target where it is.
constexpr std::uint32_t kSpringDriveGains = 0x8006C754u;
constexpr std::uint32_t kSpringDampingGains = 0x8006C79Cu;
constexpr std::uint32_t kSpringSnapThresholds = 0x8006C7E4u;
constexpr std::uint32_t kSpringColumns = 6u;
constexpr std::uint32_t kYawBiasAxis = 5u;
constexpr std::uint32_t kLastColumn = 4u;
constexpr double kSpringShift = 256.0;

constexpr std::uint32_t kCameraHeld = 0x80000000u;
// The per-state modes that leave Spyro where he stands (open-spyro camera.h): stand, and the
// passive option's hold and settle.
constexpr std::uint32_t kStandingModes[] = {0u, 0x10u, 0x11u};

// The modes UpdateCameraSpringForMode (0x80035FB4) refuses the manual yaw in: CAM_HELD with free
// look, scripted target, level transition, portal path and scripted vantage, and the charge.
constexpr std::uint32_t kNoManualModes[] = {
    kFreeLookMode, 0x80000007u, 0x80000012u, 0x8000000Bu, 0x8000000Eu, 3u};

std::int32_t wrapped(std::uint32_t angle) {
  const auto value = static_cast<std::int32_t>(angle & kAngleMask);
  return value > kAngleHalf ? value - kAngleTurn : value;
}

// The yaw bias row's entry of one spring table for the column the stuck count picks.
std::int32_t yawBiasGain(Core &core, std::uint32_t table) {
  const std::uint32_t column = std::min((core.mem_r32(kCameraStuckFrames) + 1u) >> 1u, kLastColumn);
  return static_cast<std::int16_t>(
      core.mem_r16(table + (kYawBiasAxis * kSpringColumns + column) * 2u));
}

// The widest pan: Spyro kept inside the on-screen test (its half width at the projection distance,
// as a 12-bit angle), and short of the bias the spring would pull back.
double panLimit(Core &core) {
  const auto distance = static_cast<double>(core.gte().readControl(psx::gte::kH) & 0xFFFFu);
  const double radians = std::atan2(static_cast<double>(kOnscreenHalfWidth), distance);
  const double onScreen = radians * kAngleTurn / (2.0 * std::numbers::pi);
  return std::min(onScreen, static_cast<double>(yawBiasGain(core, kSpringSnapThresholds) - 1));
}

// The pan laid on the guest's yaw bias, from the bias it found when it began.
void layPan(Core &core, StickPan &pan) {
  if (!pan.base) {
    if (pan.angle == 0.0) {
      return;
    }
    pan.base = static_cast<std::int32_t>(core.mem_r32(kCameraSpringYawBias));
  }
  const auto angle = static_cast<std::int32_t>(std::lround(pan.angle));
  core.mem_w32(kCameraSpringYawBias, static_cast<std::uint32_t>(*pan.base + angle));
  if (pan.angle == 0.0) {
    pan.base.reset();
  }
}

// Back to rest the way the guest springs a bias: drive toward it, damping on the speed, without the
// snap that would hold a small one.
void returnPan(Core &core, StickPan &pan) {
  if (pan.angle == 0.0) {
    return;
  }
  const double drive = yawBiasGain(core, kSpringDriveGains);
  const double damping = yawBiasGain(core, kSpringDampingGains);
  pan.speed += (drive * -pan.angle - damping * pan.speed) / kSpringShift;
  pan.angle += pan.speed / kSpringShift;
  if (std::abs(pan.angle) < 0.5) {
    pan.angle = 0.0;
    pan.speed = 0.0;
  }
}

// A refusal takes the pan off at once, the guest's own bias back as it found it.
void dropPan(Core &core, StickPan &pan) {
  pan.angle = 0.0;
  pan.speed = 0.0;
  layPan(core, pan);
}

bool followsSpyro(Core *c) {
  const std::uint32_t mode = c->mem_r32(kCameraCurrentMode);
  return std::find(std::begin(kNoManualModes), std::end(kNoManualModes), mode) ==
         std::end(kNoManualModes);
}

// UpdateCameraManualYawInput's own refusals, which the stick shares with L2/R2.
bool manualInputRefused(Core *c) {
  return (c->mem_r32(kPlayerControlFlags) & kLockOnRequest) != 0u ||
         c->mem_r32(kCameraStuckFrames) != 0u;
}

void turnSpring(Core &core, std::uint32_t word, std::int32_t by) {
  if (by != 0) {
    core.mem_w32(word, (core.mem_r32(word) + static_cast<std::uint32_t>(by)) & kAngleMask);
  }
}

// ── 0x80035F58 — the L2/R2 manual yaw, cleared first, so both early exits leave it at zero.
//     Every branch has an `addiu` delay slot, so v0 never carries out what the branch tested: a
//     refusal hands back the word its `lw` loaded, R2 hands back -1024, and the L2 slot runs on
//     both arms, so "neither held" hands back 1024 having stored nothing. v1 holds the pad word
//     only where the button tests are reached. With neither held, the right stick's x drives the
//     same word, full deflection matching a shoulder.
void cameraManualYawInput(Core *c) {
  StickPan &pan = nativeState(*c).stickPan;
  pan.turn = 0;
  pan.mouseMoved = false;
  c->mem_w32(kManualYawInput, 0u);
  spyro::StickHold &hold = spyro::session(*c).stickHold;
  const std::uint32_t controlFlags = c->mem_r32(kPlayerControlFlags);
  c->r[2] = controlFlags & kLockOnRequest;
  if (c->r[2] != 0u) {
    dropPan(*c, pan);
    hold.drop();
    return;
  }
  const std::uint32_t stuckFrames = c->mem_r32(kCameraStuckFrames);
  c->r[2] = stuckFrames;
  if (stuckFrames != 0u) {
    dropPan(*c, pan);
    hold.drop();
    return;
  }
  const std::uint32_t held = c->mem_r32(kPadHeld);
  c->r[3] = held;
  if ((held & (kPadR2 | kPadL2)) != 0u) {
    returnPan(*c, pan);
    layPan(*c, pan);
    hold.drop();
  }
  if ((held & kPadR2) != 0u) {
    c->r[2] = kManualYawRight;
    c->mem_w32(kManualYawInput, kManualYawRight);
    return;
  }
  const bool leftHeld = (held & kPadL2) != 0u;
  c->r[2] = kManualYawLeft;
  if (leftHeld) {
    c->mem_w32(kManualYawInput, kManualYawLeft);
    return;
  }
  const psx::input::CameraLook stick = spyro::rightStickCamera(*c);
  if (stick.x != 0.0 || stick.y != 0.0) {
    hold.touched(*c);
  }
  // A rising yaw, L2's turn, looks right.
  const std::int32_t stickYaw = spyro::scaledBy(stick.x, kManualYawFull);
  const spyro::MouseLook mouse = hold.takeMouse(
      *c, static_cast<std::int32_t>(c->mem_r32(c->mem_r32(kCameraTargetParams) + 4u)));
  const std::int32_t mouseYaw = mouse.turn;
  pan.turn = stickYaw != 0 ? stickYaw : mouseYaw;
  // Let go, or turned the other way: the pan goes back to rest.
  if (pan.turn == 0 || (pan.angle != 0.0 && (pan.turn > 0) != (pan.angle > 0.0))) {
    returnPan(*c, pan);
  } else {
    pan.speed = 0.0;
  }
  layPan(*c, pan);
  if (stickYaw != 0) {
    c->mem_w32(kManualYawInput, static_cast<std::uint32_t>(stickYaw));
  }
  // The mouse's motion is a distance: the spring's own angles move by it. The least manual yaw goes
  // with it: it keeps the follow's own error out of this tick, and the passive camera, which holds
  // the eye while Spyro stands and nothing turns it, takes the angles.
  turnSpring(*c, kCameraSpringYaw, mouseYaw);
  if (mouse.look.elevation != 0) {
    c->mem_w32(kCameraSpringPitch,
               static_cast<std::uint32_t>(mouse.elevationFrom(c->mem_r32(kCameraSpringPitch))) &
                   kAngleMask);
  }
  turnSpring(*c, kCameraSpringPitchBias, mouse.look.bias);
  pan.mouseMoved = mouseYaw != 0 || mouse.look.elevation != 0 || mouse.look.bias != 0;
  if (pan.mouseMoved && stickYaw == 0) {
    c->mem_w32(kManualYawInput, static_cast<std::uint32_t>(mouseYaw < 0 ? -1 : 1));
  }
  if (pan.heldYaw) {
    *pan.heldYaw += mouseYaw;
  }
}

// The stick's y on the freshly loaded target pitch, in the modes the manual yaw is taken in.
void applyStickPitch(Core *c) {
  if (!followsSpyro(c) || manualInputRefused(c)) {
    return;
  }
  const auto pitch = static_cast<std::int32_t>(c->mem_r32(kCameraTargetPitch));
  const spyro::StickLook look = spyro::stickLook(*c, pitch);
  c->mem_w32(kCameraTargetPitch, static_cast<std::uint32_t>(pitch + look.elevation));
  const auto bias = static_cast<std::int32_t>(c->mem_r32(kCameraTargetPitchBias));
  c->mem_w32(kCameraTargetPitchBias, static_cast<std::uint32_t>(bias + look.bias));
}

// The free look on the mouse and the right stick. The mouse's part moves the spring's angles too,
// so it shows in this tick.
void turnFreeLook(Core &core) {
  if (core.mem_r32(kCameraCurrentMode) != kFreeLookMode) {
    return;
  }
  const spyro::FreeLookStep step =
      spyro::moveFreeLook(core,
                          {.turn = static_cast<std::int32_t>(core.mem_r32(kFreeLookTurn)),
                           .lift = static_cast<std::int32_t>(core.mem_r32(kFreeLookLift))},
                          spyro::kFreeLookLimits,
                          kFreeLookStick);
  core.mem_w32(kFreeLookTurn, static_cast<std::uint32_t>(step.to.turn));
  core.mem_w32(kFreeLookLift, static_cast<std::uint32_t>(step.to.lift));
  turnSpring(core, kCameraSpringYaw, step.turned);
  turnSpring(core, kCameraSpringPitch, step.look.elevation);
  turnSpring(core, kCameraSpringPitchBias, step.look.bias);
}

// While the stick's hold is on, AdvanceCameraSpringStep's yaw error, the follow's pull back
// behind Spyro, is zero: the target yaw is the spring's. With the stick at rest the spring also
// keeps the yaw the eye ended on last tick, where Active's FollowBehind re-seats it on that eye
// seen from Spyro's new place, which trails the camera behind him as he moves.
void holdTargetYaw(Core *c) {
  StickPan &pan = nativeState(*c).stickPan;
  spyro::StickHold &hold = spyro::session(*c).stickHold;
  if (!followsSpyro(c) || manualInputRefused(c)) {
    hold.drop();
  }
  const std::uint32_t mode = c->mem_r32(kCameraCurrentMode) & ~kCameraHeld;
  const bool moving = std::find(std::begin(kStandingModes), std::end(kStandingModes), mode) ==
                      std::end(kStandingModes);
  if (!hold.holds(*c, moving)) {
    pan.heldYaw.reset();
    return;
  }
  if (pan.heldYaw && spyro::rightStickCamera(*c).x == 0.0) {
    c->mem_w32(kCameraSpringYaw, static_cast<std::uint32_t>(*pan.heldYaw));
  }
  c->mem_w32(kCameraTargetYaw, c->mem_r32(kCameraSpringYaw) & kAngleMask);
}

// ── 0x80034198 — the camera target from the mode's parameter record: yaw relative to the reference
// yaw,
//     wrapped to 12 bits, then the other five words verbatim. Exits with a0 the record, v1 the
//     reference yaw, v0 the last word copied and at the last store's `lui`.
void loadCameraTargetAngles(Core *c) {
  const std::uint32_t params = c->mem_r32(kCameraTargetParams);
  const std::uint32_t referenceYaw = c->mem_r32(kCameraParamsReferenceYaw);
  c->mem_w32(kCameraTargetYaw, (c->mem_r32(params) - referenceYaw) & kAngleMask);
  std::uint32_t word = 0u;
  for (std::uint32_t index = 1; index < 6u; ++index) {
    word = c->mem_r32(params + index * 4u);
    c->mem_w32(kCameraTargetYaw + index * 4u, word);
  }
  c->r[1] = kTargetLoadHi;
  c->r[2] = word;
  c->r[3] = referenceYaw;
  c->r[4] = params;
  applyStickPitch(c);
  turnFreeLook(*c);
  holdTargetYaw(c);
}

} // namespace

// Orbiting and panning turn the view the same way (UpdateCameraEulerAngles takes the yaw bias off
// the yaw), so the yaw the walk could not reach keeps the picture turning with the eye held at the
// wall.
void noteOrbitShortfall(Core &core, std::uint32_t commandedYaw) {
  StickPan &pan = nativeState(core).stickPan;
  if (spyro::session(core).stickHold.on()) {
    pan.heldYaw = static_cast<std::int32_t>(core.mem_r32(kCameraYaw));
  }
  // The walk counts the camera as stuck while Spyro projects outside the screen's middle, by the
  // view of the frame before, which a mouse step leaves behind; and a mouse look may hold him
  // there. The count refuses the camera's input, and the passive camera would keep it.
  if ((pan.mouseMoved || spyro::session(core).stickHold.lift() != 0) &&
      core.mem_r32(kCameraLosClear) != 0u) {
    core.mem_w32(kCameraStuckFrames, 0u);
  }
  if (pan.turn == 0 || core.mem_r32(kCameraSnapped) != 0u || core.mem_r32(kCameraLosClear) == 0u) {
    return;
  }
  const std::int32_t shortfall = wrapped(commandedYaw - core.mem_r32(kCameraYaw));
  if (shortfall == 0 || (shortfall > 0) != (pan.turn > 0)) {
    return;
  }
  const double limit = panLimit(core);
  pan.angle = std::clamp(pan.angle + shortfall, -limit, limit);
}

void registerCameraInputOverrides(Core &core) {
  psx::cpu::installNativeOverride(
      core, 0x80035F58u, "camera_shoulder_rotation_input", cameraManualYawInput);
  psx::cpu::installNativeOverride(
      core, 0x80034198u, "camera_target_from_mode", loadCameraTargetAngles);
}

} // namespace spyro1::native
