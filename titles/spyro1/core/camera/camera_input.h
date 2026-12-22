// camera_input.h — Spyro 1 camera inputs, owned natively: the L2/R2 manual yaw (0x80035F58) and the
// target load from the mode's parameter record (0x80034198), each with the right-stick camera's
// share.
#pragma once

#include "core.h"

#include <cstdint>
#include <optional>

namespace spyro1::native {

// The right stick's pan of the view where a wall stops its orbit (issue 0265): the angle, its speed
// back to rest once the stick lets go, and the guest's yaw bias it is laid on.
struct StickPan {
  double angle = 0.0;
  double speed = 0.0;
  std::optional<std::int32_t> base;
  // Which way the stick or the mouse turned the camera this frame, 0 for neither.
  std::int32_t turn = 0;
  // The mouse moved the camera's angles this frame.
  bool mouseMoved = false;
  // Where the eye ended last tick while the stick's hold is on (issue 0258).
  std::optional<std::int32_t> heldYaw;
};

void registerCameraInputOverrides(Core &core);

// After UpdateGameplayCamera's walk (0x80034480): the yaw a wall withheld from the spring's eye
// `commandedYaw` while the stick turns the camera, kept as a pan of the view; and where the eye
// ended, which the stick's hold keeps.
void noteOrbitShortfall(Core &core, std::uint32_t commandedYaw);

} // namespace spyro1::native
