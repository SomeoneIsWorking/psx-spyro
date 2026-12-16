---
id: 0267
title: "Continue (G008): a newest-slot stamp, a Continue row in each title's save-select menu, saves into CardAutosave"
status: open
created: 2026-12-16
updated: 2026-12-16
---
# 0267 — Continue (G008)

The user asked for G008 to be built after an earlier pass parked it as too costly; there is no such cost rule.
Spyro 2 is done; Spyro 1 and Spyro 3 are next.

## Design (all titles)
- **Newest slot.** Each title keeps its three slots in one card file, so the file's `Memcard::writtenAt` cannot
  name a slot. When the title's own card write is handed a slot (0x600 bytes at 0x200 + slot * 0x600), the port
  writes a magic 0xC5 and slot + 1 into the header frame's reserved bytes 0x44/0x45 (`game/core/newest_slot.*`).
  Retail ignores those bytes, so the file stays retail-readable. A write of the whole header carries the stamp the
  card holds. Continue reads the stamp from the file image the title's card check already read. Without a stamp
  (a save made before this) it takes the first used slot, as retail's load picker does.
- **Menu.** The save-select frame has no free row above New Game | Load Game, so Continue is a centred row on the
  line under them, the card line moved one row lower. It is selected on entry from the card check when a slot is
  used: Up goes to the retail row, Down comes back, Cross or Start loads. The slot picture of the save it loads
  carries the slot cursor while it is selected. Without a used slot the menu is retail's.
- **Load.** Continue runs what the slot picker's confirm runs, so the game state comes from the title's own apply.
- **CardAutosave.** Each save the title writes and verifies becomes the newest copy, the stamp with it, and the
  older copies rotate (newest plus three). The menu's Game pane restores a backup (`autosaves()`).
- **Test saves.** `save <slot>` (debug menu, gameplay only) opens the title's own save menu at a frame boundary and
  answers its prompts with that slot.

## Spyro 2 (done 2026-12-16)
Boot overlay (WAD 0x23000 at 0x8006D264), `titles/spyro2/core/continue_menu.*`, names in the spyro-2 fork's
`docs/our-names.md`:
- `0x8007D9D0` is the card write and `0x8007D778` the read (the earlier pass had them swapped).
- Title save select `0x80079DF0` / `0x8007BFC4`: mode `0x80067E04` 2, menu `0x80067E0C` 1 New/Load; the card line
  `0x80077E3C` draws at y 0x68 and moves to 0x78 under the Continue row.
- Load: `0x800769BC(slot image)`, then `0x80067E24` = slot, `0x80067E20` = 1, `0x80067E28` = `0x80067E30`,
  `0x800771FC(0)`.
- Saves: the pause menu's save menu `0x80077E70` (submenu 1, state 0xD write, 0xF saved), and the loading screens'
  autosave `0x800709FC` of the loaded slot (mode 4 verify, then 5 with result 0). Both are kept by CardAutosave.

Proof (hidden runs, `ires=0`, `fps60=1`, `PSXPORT_PRESENT_SINK=3840x2160`, own card under `scratch/continue/`):
`save 0` in level 0x0B, then `save 2` in level 0x1F. The loading-screen autosave rewrote slot 0 on the way and was
kept as well: four copies rotated. The card header named slot 2. On reboot with that card the menu showed Continue
selected and slot 3's picture under the cursor. Cross landed in level 0x1F with `0x80067E24` = 2; retail's picker
default would have been slot 0. A card whose file holds no used slot showed the retail menu with New Game
selected. Up moved the highlight to Load Game.

## Spyro 1 (next)
open-spyro: the title overlay's `Titlescreen_Update` (0x8007ABAC) / `Titlescreen_Draw` (0x8007CEE4) have the same
layout (options at y 88, card label at 106, sprite 57 "CONTINUE"). Load from `TITLE_MENU_LOAD_SLOT`:
`ApplySaveGameBuffer` then `START_GAME(TITLE_EXIT_LOADED_GAME)`. The only save is the fairy's save menu
(`SaveMenu_Update`), which writes the session's slot with the resident `MemCardWrite` 0x800670E4. The title
overlay is not published as a code module in Spyro 1, so its functions take no override yet.

## Spyro 3 (next)
The front end is a 20-state byte machine at 0x8007F12C/E (`FUN_8007566C`, boot overlay), not the Spyro 1/2 menu,
and its card code is in three overlays (boot at WAD 0x23000, portal at 0x0322C800, one near 0x9654000). It needs
its own RE.
