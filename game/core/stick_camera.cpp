#include "core/stick_camera.h"

#include "core.h"
#include "enhancement_gate.h"
#include "game.h"
#include "host_input.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace spyro {
namespace {

psx::config::Var<long> cv_right_stick_camera("right_stick_camera", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_right_stick_camera};

const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "right_stick_camera",
                                          .label = "Right-stick camera",
                                          .unit = "",
                                          .var = &cv_right_stick_camera,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn};

constexpr std::int32_t kLookMaxUp = 0x500;
constexpr std::int32_t kLookMaxDown = 0x3D0;
constexpr std::int32_t kLookSplit = 0x140;
// A quarter turn: past it the orbit goes over the top.
constexpr std::int32_t kOverhead = 0x400;

} // namespace

StickDeflection rightStickCamera(const Core &core) {
  if (psx::config::enh_int(cv_right_stick_camera) == 0) {
    return {};
  }
  const psx::input::StickAxes stick = core.game->pad.rightStick();
  return {.x = psx::input::stickDeflection(stick.x), .y = -psx::input::stickDeflection(stick.y)};
}

std::int32_t scaledBy(double deflection, std::int32_t full) {
  return static_cast<std::int32_t>(std::trunc(deflection * static_cast<double>(full)));
}

StickLook stickLook(const Core &core, std::int32_t elevation) {
  const double lift = -rightStickCamera(core).y;
  const std::int32_t look = scaledBy(lift, lift > 0.0 ? kLookMaxUp : kLookMaxDown);
  if (look < -kLookSplit) {
    return {.elevation = -kLookSplit, .bias = kLookSplit + look};
  }
  return {.elevation = std::min(look, std::max(0, kOverhead - elevation)), .bias = 0};
}

const psx::game::TitleIntSetting &rightStickCameraSetting() {
  return kSetting;
}

} // namespace spyro
