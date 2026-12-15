// stick_camera.h — the right-stick camera (plan 0252): the stick's deflection, read through the pad
// owner, for each title to feed into its own camera inputs. Never written into the guest's pad
// words.
#pragma once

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
// than straight overhead.
StickLook stickLook(const Core &core, std::int32_t elevation);

// The camera the stick left (issue 0258): the follow's pull back behind Spyro stays off until he
// moves with the stick untouched for the `right_stick_camera_hold_ms` grace. L2/R2, the game's
// refusals and its scripted cameras drop it at once.
class StickHold {
public:
  // The stick moved the camera this tick.
  void touched(const Core &core);
  void drop() {
    touched_.reset();
  }
  [[nodiscard]] bool on() const {
    return touched_.has_value();
  }
  // Whether the pull stays off this tick; `moving`: Spyro's state picks the camera mode that
  // trails him.
  bool holds(const Core &core, bool moving);

private:
  std::optional<std::uint64_t> touched_; // the display field of the last touch
};

// The settings row: Off / On, on by default.
const psx::game::TitleIntSetting &rightStickCameraSetting();

} // namespace spyro
