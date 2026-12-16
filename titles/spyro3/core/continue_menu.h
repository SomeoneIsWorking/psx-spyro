// continue_menu.h — Spyro 3's Continue (G008). The boot overlay (WAD 0x23000 at 0x800742D0) runs
// the front end, a screen machine (FUN_8007566C, draw FUN_80077CFC) whose screen 0xC is Load Game /
// New Game. The game keeps its own newest slot: every save writes the file's game header (offset
// 0x200) with the session slot in byte 3, which screen 0xB reads into the session slot 0x800725E4.
// That screen gets a selected Continue row under its options that loads that slot as the slot
// picker's confirm does. Each save the game verifies (the title's new-game save, the loading
// screens' autosave) becomes the newest CardAutosave copy.
#pragma once

#include "guest_code_module.h"

class Core;

namespace spyro3::continue_menu {

// Installs the overrides on the boot and loading overlays as they land.
void landed(Core &core, const psx::code_module::Digest &content);

} // namespace spyro3::continue_menu
