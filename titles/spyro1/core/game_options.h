// game_options.h — Spyro 1's own options (ui/game_options.h), each applied as PauseMenu_Update's
// options screen (0x8002E12C, screen 1) applied it.
#pragma once

#include "ui/game_options.h"

#include <span>

namespace spyro1 {

std::span<const spyro::GuestOption> gameOptions();

} // namespace spyro1
