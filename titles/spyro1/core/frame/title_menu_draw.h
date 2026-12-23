// title_menu_draw.h — Spyro 1's save menu as a list (docs/plans/0277): Continue, New Game and Load
// Game in one open frame beside the save Continue loads, and the save pickers with their line
// inside the frame. The pictures, letters and frame are the title's own (title_sprites.h).
#pragma once

namespace spyro {
struct ContinueRow;
}

class Core;

namespace spyro1::title_menu_draw {

// Titlescreen_EmitSpriteQuad's arguments in the registers: draws the sprite as the new menu has it,
// or leaves it out. False when it is not the menu's to place.
bool drawSprite(Core &core, const spyro::ContinueRow &row);

} // namespace spyro1::title_menu_draw
