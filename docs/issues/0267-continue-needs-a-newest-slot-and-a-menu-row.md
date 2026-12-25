---
id: 0267
title: "Continue (G008): a newest-slot stamp, a Continue row in each title's save-select menu, saves into CardAutosave"
status: resolved
created: 2026-12-16
updated: 2026-12-25
---
# 0267 — Continue (G008)

The layout below is replaced by the list of plan 0277; loading and saving are as described here.

The user asked for G008 to be built after an earlier pass parked it as too costly; there is no such cost rule.
Spyro 1, 2 and 3 are done.

## Design (all titles)
- **Newest slot.** Spyro 1 and 2 keep their three slots in one card file, so the file's `Memcard::writtenAt` cannot
  name a slot. When the title's own card write is handed a slot (0x600 bytes at 0x200 + slot * 0x600), the port
  writes a magic 0xC5 and slot + 1 into the header frame's reserved bytes 0x44/0x45 (`game/core/newest_slot.*`).
  Retail ignores those bytes, so the file stays retail-readable. A write of the whole header carries the stamp the
  card holds. Continue reads the stamp from the file image the title's card check already read. Without a stamp
  (a save made before this) it takes the first used slot, as retail's load picker does. Spyro 3 records the newest
  slot itself (file header byte 0x203), so it needs no stamp.
- **Menu.** The save-select frame has no free row above New Game | Load Game, so Continue is a centred row on the
  line under them, the card line moved one row lower. It is selected on entry from the card check when a slot is
  used: Up goes to the retail row, Down comes back, Cross or Start loads. The slot picture of the save it loads
  carries the slot cursor while it is selected. Without a used slot the menu is retail's.
- **Load.** Continue runs what the slot picker's confirm runs, so the game state comes from the title's own apply.
- **CardAutosave.** Each save the title writes and verifies becomes the newest copy, the stamp with it, and the
  older copies rotate (newest plus three). The menu's Game pane restores a backup (`autosaves()`).
- **Test saves.** `save <slot>` (debug menu, gameplay only) opens the title's own save menu at a frame boundary and
  answers its prompts with that slot (Spyro 1 and 2). Spyro 3 has no hand save to open: its saves are the title's
  New Game save and the loading screens' autosave, which a `warp` runs.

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

## Spyro 1 (done 2026-12-16)
Title overlay (WAD.WAD 0x5B800, 0x3800 bytes at 0x8007AA38), `titles/spyro1/core/frame/continue_menu.*`, names from
open-spyro:
- The title overlay was not published as code. `ArchiveTransfer::read` now hands each landed WAD read to
  `Runtime::codeLanded`, as the S2/S3 stock reads do, and the overlay's overrides install on its digest.
- NEW_OR_LOAD (Titlescreen_Update 0x8007ABAC, Titlescreen_EmitSpriteQuad 0x8007CD38): Continue is sprite 57 between
  the option cells (x 192, y 106), the card label moved to y 122, the slot cursor (sprite 9) on the newest slot's
  picture while lit. The update points `apSaves` at the file each SAVE_SELECT frame, so Continue's slot is read
  after the update on the entry frame.
- Load: menuState set to TITLE_MENU_LOAD_SLOT with the slot as the selection and Cross, so the update's own
  confirm runs (Sparx reset, ApplySaveGameBuffer, START_GAME). START_GAME's MemCardSync(0) waits on the card
  across fields, so the original runs under the frame update's own bound (`kGuestUpdateCycles`), not one field.
- Saves: the resident MemCardWrite 0x800670E4 stamps the slot; SaveMenu_Update 0x800314B4 hands SAVING to SAVED to
  CardAutosave. `save <slot>` calls BeginSaveMenuFromWorld on the level's save host (class 110).

Proof: `save 0` in level 10, `save 2` in level 20; the header named slot 2, the autosave copies rotated. On reboot
Continue showed under the options, the label a row lower; Cross landed in level 20 with the session slot
`0x80078D1C` = 2 (the picker's default would have been slot 0).

Since 2026-12-23 the menu is a list with Continue first (plan 0277).

## Spyro 3 (done 2026-12-16)
Boot overlay (WAD 0x23000 at 0x800742D0), `titles/spyro3/core/continue_menu.*`, names in the spyro-3 fork's
`docs/our-names.md`:
- The front end is a screen machine (FUN_8007566C, screen byte 0x8007F12C, step 0x8007F12E, choice 0x8007F130):
  0xB reads the file (game header at file 0x200 into 0x8007F354, slots at 0x280 + 0x900 * slot into 0x8007F3D4)
  and sets the session slot 0x800725E4 from header byte 3; 0xC is Load Game / New Game; 0x11 the load picker,
  which opens on the session slot; 0x12 reads the slot back and applies it.
- Every save writes the header with the session slot first: the title's New Game save 0x800793C8, the loading
  screens' autosave 0x80079240 (FUN_80077438, on each level load while 0x800725B8 is set, skipped once after a
  load by 0x800725E8) and the options overlay's 0x80077C94. So the newest slot is the game's own record.
- Continue (resident "Continue" from the pause item table 0x80069DE4, drawn with 0x800202DC at 0x100, 0x7A under
  the options); the slot panels FUN_8007AB24 light the newest slot. Load: Load Game's confirm (choice 0 and Cross)
  turns into screen 0x11, which is then confirmed as its Cross does: session slot, 0x800725E8 = 1, screen 0x12.
- Each save routine's step going 4 to 5 (verified) is kept by CardAutosave (file 0x1D80 bytes). The options
  overlay (WAD 0x9654000) has the same routine at 0x80077C94 (step byte 0x8007AFB6), but a pause did not load it,
  so its digest and the screen that loads it are still unknown and its save is not kept.

Proof: New Game on a fresh card (slot 0), reboot, New Game again (slot 1), warp to Sunny Villa (the loading
autosave wrote slot 1 and was kept). The header named slot 1. On reboot Continue showed under the options with
slot 1's panel lit; Cross landed in level 11 with the session slot 1 (the first used slot is 0).

## Closed (2026-12-25)

Built in all three games; the menu's layout is plan 0277's.
