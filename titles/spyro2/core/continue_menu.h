// continue_menu.h — Spyro 2's Continue (G008) on the boot overlay (WAD 0x23000 at 0x8006D264),
// which holds the title's save-select menu (update FUN_80079DF0, draw FUN_8007BFC4), the pause
// menu's save menu (FUN_80077E70) and the loading screens' autosave of the loaded slot
// (FUN_800709FC): the card write FUN_8007D9D0 stamps the slot it writes as the newest, the New Game
// / Load Game menu becomes a list, Continue first and selected, that loads that slot as the slot
// picker's confirm does, and each save the save menu or the autosave verifies becomes the newest
// CardAutosave copy.
#pragma once

#include "guest_code_module.h"

#include <cstdint>
#include <string>

class Core;

namespace spyro2::continue_menu {

// Installs the overrides on the boot overlay as it lands.
void landed(Core &core, const psx::code_module::Digest &content);

// `save <slot>` at a frame boundary in gameplay: enters the pause menu and its save menu, which the
// save menu's override then walks to write `slot`.
std::string openSaveMenu(Core &core, std::uint32_t slot);

} // namespace spyro2::continue_menu
