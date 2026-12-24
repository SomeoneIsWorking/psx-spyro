// game_options.h — Spyro 2's own options (ui/game_options.h), each applied as the pause menu's
// options and sound screens (0x800176A4, submenus 2 and 3) applied it, and those two entries of it
// opened on the port's menu.
#pragma once

#include "ui/game_options.h"

#include <span>

class Core;

namespace spyro2 {

std::span<const spyro::GuestOption> gameOptions();

void registerPauseOptions(Core &core);

} // namespace spyro2
