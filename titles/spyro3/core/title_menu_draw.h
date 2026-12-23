// title_menu_draw.h — Spyro 3's save menu as a list (docs/plans/0277): Continue, New Game and Load
// Game in one open frame beside the save Continue loads, and the save pickers with one line in the
// frame's strip. Drawn with the front end's own frame picture, save pictures and text drawer.
#pragma once

namespace spyro {
struct ContinueRow;
}

class Core;

namespace spyro3::title_menu_draw {

// The front end's draw (FUN_80077CFC) for the menu and its two pickers. False on another screen.
bool drawScreen(Core &core, const spyro::ContinueRow &row);

// The front end's frame (FUN_8007AA54), without its cells on a screen that asks nothing. False for
// the original.
bool drawFrame(Core &core);

} // namespace spyro3::title_menu_draw
