// title_menu_draw.h — Spyro 2's save menu as a list (docs/plans/0277): Continue, New Game and Load
// Game in one open frame beside the save Continue loads, and the save pickers with their line
// inside the frame, from the title picture's own panel, pictures and words
// (render/title_strings.h).
#pragma once

namespace spyro {
struct ContinueRow;
}

class Core;

namespace spyro2::title_menu_draw {

// The image drawer's arguments in the registers: draws the image as the new menu has it, or leaves
// it out. False when it is not the menu's to place.
bool drawImage(Core &core, const spyro::ContinueRow &row);

} // namespace spyro2::title_menu_draw
