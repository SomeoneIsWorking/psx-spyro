// stick_camera.h — the right-stick camera (plan 0252) and the mouse's look (psxport plan 0241): the
// stick's deflection and the mouse's turn, read through the pad owner, for each title to feed into
// its own camera inputs. Never written into the guest's pad words.
#pragma once

#include "mouse_look.h"
#include "title_settings.h"

#include <cstdint>
#include <optional>

class Core;

namespace spyro {

// The right stick past its rest deadzone, each axis in [-1, 1]: +x pushed right, +y pushed up.
struct StickDeflection {
  double x = 0.0;
  double y = 0.0;
};

// Centred while the setting is off, in a comparison run, during a pad replay, or while the host
// holds the input.
StickDeflection rightStickCamera(const Core &core);

// `full` scaled by a deflection, truncated toward zero as the guest's own integer scaling does.
std::int32_t scaledBy(double deflection, std::int32_t full);

// What the stick's y adds to a follow camera's target: its elevation over Spyro, and the view's own
// pitch bias.
struct StickLook {
  std::int32_t elevation = 0;
  std::int32_t bias = 0;
};

// The stick's y on a target elevation `elevation` (12-bit angle), the way each title's free look
// puts its stick there (S1 UpdateCameraSpringForMode, S2 0x8001FA58: up 0x500, down 0x3D0, past
// 0x140 down into the bias), but not inverted: stick up lowers the camera to look up. No higher
// than straight overhead. The mouse's lift (StickHold) adds to it.
StickLook stickLook(const Core &core, std::int32_t elevation);

// How far one tick's mouse motion moves the camera: `turn` (12-bit angle, + right), the change of
// its look, and the elevation the look now asks for.
struct MouseLook {
  std::int32_t turn = 0;
  StickLook look;
  std::int32_t goal = 0;

  // The camera's own elevation (12-bit angle) moved by the look, not past what it asks for: a
  // camera the ground held short of the last look has less far to go back.
  [[nodiscard]] std::int32_t elevationFrom(std::uint32_t current) const;
};

// The camera the stick left (issue 0258): the follow's pull back behind Spyro stays off until he
// moves with the stick untouched for the `right_stick_camera_hold_ms` grace. L2/R2, the game's
// refusals and its scripted cameras drop it at once. The mouse holds it the same way.
class StickHold {
public:
  // The stick moved the camera this tick.
  void touched(const Core &core);
  // The mouse's motion of one pad frame. A tick spans several, so they add up until the camera
  // takes them.
  void mouseMoved(psx::input::MouseMotion motion) {
    moved_.x += motion.x;
    moved_.y += motion.y;
  }
  // The motion since the last tick, taken once a tick where the camera reads its input. Its x turns
  // the camera; its y lifts it until the hold drops, stopping short of overhead, from a target of
  // `elevation`. The caller moves the camera's own angles by both, so they show in this tick.
  MouseLook takeMouse(const Core &core, std::int32_t elevation);
  // The mouse's lift of the target elevation, within the free look's limits.
  [[nodiscard]] std::int32_t lift() const {
    return lift_;
  }
  void drop() {
    touched_.reset();
    moved_ = {};
    lift_ = 0;
  }
  [[nodiscard]] bool on() const {
    return touched_.has_value();
  }
  // Whether the pull stays off this tick; `moving`: Spyro's state picks the camera mode that
  // trails him.
  bool holds(const Core &core, bool moving);

private:
  std::optional<std::uint64_t> touched_; // the display field of the last touch
  psx::input::MouseMotion moved_;
  std::uint64_t taken_ = 0; // the display field of the last take
  psx::input::MouseTurn mouse_;
  std::int32_t lift_ = 0;
};

// The settings row: Off / On, on by default.
const psx::game::TitleIntSetting &rightStickCameraSetting();

} // namespace spyro
