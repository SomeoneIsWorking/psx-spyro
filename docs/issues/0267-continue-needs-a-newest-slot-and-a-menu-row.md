---
id: 0267
title: "Continue (G008): no retail newest-slot signal and no free menu row; parked as too costly for its gain"
status: open
created: 2026-12-16
updated: 2026-12-16
---
# 0267 — Continue (G008): no retail newest-slot signal and no free menu row

G008 wants the title menu to lead with a selected "Continue" that loads the newest save. Checked 2026-12-16. All three
titles need the same expensive parts, so none was built (user rule 2026-12-16: no tremendous work for small gains).
Retail already selects LOAD GAME when a save exists: S1 `Titlescreen_Update` card read sets selection 1, and S2
state 0 sets `0x80067E14` 1 when any slot is used. Retail Continue would save one press, the slot pick.

## What psxport has
- `Memcard::writtenAt` (`runtime/psx/platform/memcard.h`): per card *file*. Tomba 2 picks its newest file with it
  (`psx-tomba/game/scene/continue_save.cpp`).
- `CardAutosave` (`runtime/psx/platform/card_autosave.*`, `Game::cardAutosave`): the newest copy plus three backups,
  restored from the menu's Game pane when `GameRuntime::autosaves()`. Spyro does not call it yet.

## Why it is expensive here
1. **Newest slot.** Each title keeps all three slots in one card file, so the file's `writtenAt` cannot tell which
   slot is newest. Spyro 1's slot is 0x600 bytes after the header, and its in-game save writes one slot with
   `MemCardWrite` 0x800670E4 (open-spyro `SaveMenu_Update`). Spyro 2's file is `BASCUS-94425SP2RR`, its slots at
   0x200 + slot * 0x600, the used flag at slot + 0x11. Its only libmcrd copy, the card write `FUN_8007D778(port << 4,
   name, buf, offset, len)`, is in the boot overlay (WAD 0x23000, landing at 0x8006D264). That overlay is also the
   one resident for the autosave. Spyro 3 has libmcrd in three overlays (boot at WAD 0x23000, portal at 0x0322C800,
   one more at about 0x9654000). The chosen design: on a slot-sized write, the port writes a magic byte plus
   slot + 1 into the file's header frame reserved bytes (0x44). The stamp travels with `CardAutosave`
   backups. Without a stamp, the port falls back to retail's own load-picker default, the first used slot. Each
   copy of the write needs a native override.
2. **No free row.** The save-select frame holds the three slot pictures, the NEW GAME | LOAD GAME row, then the
   card line (Spyro 2: `scratch/continue/look_small.png`; Spyro 1 sprites at y 38 and 88, card label at 106). A
   Continue row has no room above the options. It needs a new layout made by overriding each title's draw
   (Spyro 1 `Titlescreen_Draw`, Spyro 2 `FUN_8007BFC4`).
3. **Spyro 3's front end is a rewrite.** It is a 20-state byte machine at 0x8007F12C/E (`FUN_8007566C`, boot
   overlay), not the Spyro 1/2 menu. It needs its own RE.
4. **Proof needs real saves.** Spyro 1 saves only by hand, through its in-game save menu. Spyro 2 New Game writes
   no slot, and a `warp 0/2/1` homeworld exit raised no autosave (game state 6 at step 9685, slots unused).
   Neither title has a route to a saved card yet.

## RE landed for the next pass
Spyro 2 save select (boot overlay `FUN_80079DF0`, mode `0x80067E04` 2):
- `0x80067E0C` is the menu: 1 New/Load, 2 load slot, 3 new slot, 4 overwrite.
- `0x80067E14` is the selection, `0x80067E10` the anim timer (input gated at >= 4), `0x80067E78[3]` the slot
  pointers.
- `0x800683A4` holds the pressed buttons.
- Load confirm is `FUN_800769BC(slot)`, then `0x80067E24` = slot, `0x80067E20` = 1, `0x80067E28` = `0x80067E30`,
  then `FUN_800771FC(0)`.
- Strings come from `FUN_80079878(x, y, image, highlight)`; image 0x47 is "Continue".

Spyro 1: open-spyro `Titlescreen_Update` / `_Draw`. The load is `ApplySaveGameBuffer` then
`START_GAME(TITLE_EXIT_LOADED_GAME)` from `TITLE_MENU_LOAD_SLOT`, and sprite 57 is "CONTINUE".

Decompiles of the Spyro 2 and Spyro 3 stock overlay reads are in `scratch/continue/d2`, `d3`. Their SHA-1s differ
from the psxport manifest's RAM-dump entries, so a local manifest copy in `scratch/continue/tools` points at them.
