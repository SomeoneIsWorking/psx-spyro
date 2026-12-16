// continue_menu.h — Spyro 1's Continue (G008), open-spyro names. The title overlay (Titlescreen_*,
// keyed on its WAD read) gets a selected Continue row under NEW GAME / LOAD GAME that loads the
// newest slot as TITLE_MENU_LOAD_SLOT's confirm does; MemCardWrite (resident) stamps the slot it is
// handed as the newest; each save SaveMenu_Update reports GAME SAVED becomes the newest
// CardAutosave copy.
#pragma once

#include "guest_code_module.h"

#include <cstdint>
#include <string>

class Core;

namespace spyro1::continue_menu {

// The resident overrides: MemCardWrite and SaveMenu_Update.
void registerOverrides(Core &core);
// The title overlay's overrides, as its WAD read lands.
void landed(Core &core, const psx::code_module::Digest &content);
// `save <slot>` at a frame boundary in gameplay: the session's slot set to `slot`, then the save
// prompt the level's save host `host` opens (BeginSaveMenuFromWorld), walked to GAME SAVED by
// SaveMenu_Update's override.
std::string openSaveMenu(Core &core, std::uint32_t host, std::uint32_t slot);

} // namespace spyro1::continue_menu
