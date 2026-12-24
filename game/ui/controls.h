// controls.h — the controls of the three games: keyboard and mouse, controller, and touch screen.
// The reasons are in docs/controls.md.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace spyro::controls {

struct Controls {
  psx::input::KeyLayout keys;
  psx::input::TouchLayout touch;
};

Controls spyro1();
Controls spyro2();
Controls spyro3();

} // namespace spyro::controls
