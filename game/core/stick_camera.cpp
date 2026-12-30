#include "core/stick_camera.h"

#include "core.h"
#include "core/guest_camera.h"
#include "core/session.h"
#include "enhancement_gate.h"
#include "field_rate.h"
#include "game.h"
#include "host_input.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace spyro {
namespace {

psx::config::Var<long> cv_right_stick_camera("right_stick_camera", 1, psx::config::kSaved);
// How long the stick must rest, with Spyro moving, before the follow pulls the camera back.
psx::config::Var<long> cv_hold_ms("right_stick_camera_hold_ms", 1500, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_right_stick_camera, cv_hold_ms};

const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "right_stick_camera",
                                          .label = "Right-stick camera",
                                          .unit = "",
                                          .var = &cv_right_stick_camera,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn,
                                          .preset = psx::game::presetModern(0, 1)};

constexpr std::int32_t kLookMaxUp = kFreeLookLimits.up;
constexpr std::int32_t kLookMaxDown = kFreeLookLimits.down;
constexpr std::int32_t kLookSplit = 0x140;
// A quarter turn: past it the orbit goes over the top.
constexpr std::int32_t kOverhead = 0x400;
// Where the mouse stops, about 11 degrees short of overhead: from straight above, the eye's place
// gives the camera no yaw, and it swings round.
constexpr std::int32_t kMouseHighest = 0x380;
// A count of the mouse turns the camera one 12-bit angle step at 100% sensitivity.
constexpr double kMouseStepsPerCount = 1.0;
// A quarter second of fields: no played tick takes that long.
constexpr std::uint64_t kUnreadFields = 15;

// A free look's lift as the camera takes it: past the split down, the view tilts instead.
StickLook splitLift(std::int32_t lift) {
  if (lift < -kLookSplit) {
    return {.elevation = -kLookSplit, .bias = kLookSplit + lift};
  }
  return {.elevation = lift, .bias = 0};
}

} // namespace

psx::input::CameraLook rightStickCamera(const Core &core) {
  return psx::config::enh_int(cv_right_stick_camera) == 0 ? psx::input::CameraLook{}
                                                          : core.game->pad.cameraStick();
}

std::int32_t scaledBy(double deflection, std::int32_t full) {
  return static_cast<std::int32_t>(std::trunc(deflection * static_cast<double>(full)));
}

StickLook stickLook(const Core &core, std::int32_t elevation) {
  const double lift = -rightStickCamera(core).y;
  StickLook look = splitLift(std::clamp(scaledBy(lift, lift > 0.0 ? kLookMaxUp : kLookMaxDown) +
                                            session(core).stickHold.lift(),
                                        -kLookMaxDown,
                                        kLookMaxUp));
  look.elevation = std::min(look.elevation, std::max(0, kOverhead - elevation));
  return look;
}

FreeLookStep
moveFreeLook(Core &core, FreeLook from, const FreeLookLimits &limits, std::int32_t stick) {
  const auto within = [&limits](FreeLook look) {
    return FreeLook{.turn = limits.around ? guest_camera::signedAngle(look.turn)
                                          : std::clamp(look.turn, -limits.turn, limits.turn),
                    .lift = std::clamp(look.lift, -limits.down, limits.up)};
  };
  const psx::input::MouseSteps mouse = session(core).stickHold.takeSteps(core);
  const psx::input::CameraLook push = rightStickCamera(core);
  const FreeLook before = within(from);
  // A mouse pulled toward the player looks down.
  const FreeLook moved = within({.turn = before.turn + mouse.x, .lift = before.lift + mouse.y});
  const StickLook was = splitLift(before.lift);
  const StickLook is = splitLift(moved.lift);
  return {.to = within({.turn = moved.turn + scaledBy(push.x, stick),
                        .lift = moved.lift + scaledBy(-push.y, stick)}),
          .turned = guest_camera::signedAngle(moved.turn - before.turn),
          .look = {.elevation = is.elevation - was.elevation, .bias = is.bias - was.bias}};
}

void StickHold::touched(const Core &core) {
  touched_ = core.game->timing.displayField();
}

std::int32_t MouseLook::elevationFrom(std::uint32_t current) const {
  constexpr std::int32_t kHalf = 0x800;
  constexpr std::int32_t kTurn = 0x1000;
  const auto word = static_cast<std::int32_t>(current & 0xFFFu);
  const std::int32_t from = word > kHalf ? word - kTurn : word;
  if (look.elevation > 0) {
    return std::max(from, std::min(from + look.elevation, goal));
  }
  return std::min(from, std::max(from + look.elevation, goal));
}

psx::input::MouseSteps StickHold::takeSteps(const Core &core) {
  const std::uint64_t now = core.game->timing.displayField();
  const psx::input::MouseMotion moved = std::exchange(moved_, {});
  // Motion gathered while no camera read it (a cutscene, a pause, a load) must not turn it after.
  const bool unread = now - std::exchange(taken_, now) > kUnreadFields;
  return mouse_.take(unread ? psx::input::MouseMotion{} : moved, kMouseStepsPerCount);
}

MouseLook StickHold::takeMouse(const Core &core, std::int32_t elevation) {
  const psx::input::MouseSteps steps = takeSteps(core);
  if (steps.x != 0 || steps.y != 0) {
    touched(core);
  }
  const StickLook before = stickLook(core, elevation);
  const std::int32_t highest = std::clamp(kMouseHighest - elevation, 0, kLookMaxUp);
  lift_ = std::clamp(lift_ + steps.y, -kLookMaxDown, highest);
  const StickLook after = stickLook(core, elevation);
  return {
      .turn = steps.x,
      .look = {.elevation = after.elevation - before.elevation, .bias = after.bias - before.bias},
      .goal = elevation + after.elevation};
}

bool StickHold::holds(const Core &core, bool moving) {
  if (!touched_) {
    return false;
  }
  const auto graceFields = static_cast<std::uint64_t>(psx::config::enh_int(cv_hold_ms)) *
                           psx::frame::FIELD_RATE_NTSC_MILLIHZ / 1'000'000u;
  if (moving && core.game->timing.displayField() - *touched_ >= graceFields) {
    drop();
    return false;
  }
  return true;
}

const psx::game::TitleIntSetting &rightStickCameraSetting() {
  return kSetting;
}

} // namespace spyro
