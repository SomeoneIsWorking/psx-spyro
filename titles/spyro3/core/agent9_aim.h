// agent9_aim.h — Agent 9's aims on the mouse and the right stick: the sniper view (camera mode
// 0x1F), the first-person walk of Fireworks Factory (0x28) and the strafe with L1 or R1 held (8,
// 0x27).
#pragma once

class Core;

namespace spyro3 {

// Before the camera's target function each tick (spyro::LookViewFacts::otherAims).
void aimAgent9(Core &core);

} // namespace spyro3
