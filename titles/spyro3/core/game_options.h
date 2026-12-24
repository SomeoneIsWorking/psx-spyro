// game_options.h — Spyro 3's own options (ui/game_options.h), each applied as the options overlay's
// pages applied it (0x80075B18), and the pause menu around them: Options opens the port's menu, and
// Save Game, which stood on the options overlay's first page, is a row of the pause menu itself.
#pragma once

#include "ui/game_options.h"

#include <span>

class Core;

namespace spyro3 {

std::span<const spyro::GuestOption> gameOptions();

void registerPauseOptions(Core &core);

} // namespace spyro3
