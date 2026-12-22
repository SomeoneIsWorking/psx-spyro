---
id: fewer-memory-card-screens
title: Spyro 1/2/3 talk about saves, not memory cards
status: planned
created: 2026-12-22
updated: 2026-12-22
---
# Spyro 1/2/3 talk about saves, not memory cards

User, 2026-12-22, for every port. The rules (what goes, what is answered for the player, what stays) are psxport
`docs/plans/0245-fewer-memory-card-screens.md`. The card file, its format and saving by hand do not change. Not started:
the logged reports (0269-0272, 0268, 0264, 0263) land first.

"Continue" and the kept autosaves are built already (issue 0267); this covers the screens around them.

## The screens

Read from the images' strings and, for Spyro 1, open-spyro's `titlescreen.h` and `SaveMenu_Update.c`. No screen has been
walked in the port for this list yet: how Spyro 2 and 3 reach each message, and which ones the port's card can still
raise, is the first step. "Intent" applies 0245's rules.

### Spyro 1

The title's messages are pictures (sprite ids `TITLE_SPR_MSG_*`), not text, so rewording one needs new lettering.

| where | message | intent |
|---|---|---|
| title, `TITLE_CARD_PROBE` / `_READ` | checking (24) | not shown |
| title, `TITLE_CARD_PICK_SLOT` | pick a card, slot 1 or 2 (51, 60, 61) | answered |
| title, not formatted | warning, format?, sure?, formatting, done (27, 33-38) | answered |
| title, `TITLE_CARD_CREATE_ASK` | no file, create? creating (40-42) | answered |
| title, `TITLE_CARD_NONE`, continue without saving | no card, warning (25, 27-30, 52) | not reached with the port's card; check |
| title, New Game / Load Game | "memory card in slot N" label (31, 49) | dropped or reworded |
| title, failures | unusable, format failed, card full, create failed (26, 39, 43-45, 63) | kept, about the save |
| save host in a level (`SaveMenu_Update`) | SAVE GAME, REPLAY DRAGON, leave; SAVING..., GAME SAVED | kept |
| same, `SAVE_SCREEN_NO_SESSION`, `_NO_FILE` | NO SAVE FILE, "restart with a memory card" | the game gets a save file at New Game; reworded |
| same, `SAVE_SCREEN_NO_CARD`, `_ERROR` | NO MEMORY CARD, SAVE ERROR, SAVE FAILED | kept, about the save |

### Spyro 2

| where | message | intent |
|---|---|---|
| title save select | "Memory Card N, Triangle to Return" (`0x80077E3C`) | dropped |
| title and pause save menus | Accessing MEMORY CARDS; Select MEMORY CARD | not shown; answered |
| same | not formatted, format? Formatting; no Spyro2 save block, create one? Creating | answered |
| same | Select Save File, Overwrite?, Save to same file?, Saving, Save Complete | kept |
| same | not inserted; full, 1 free block; Format Error; Save Error | kept, about the save |
| loading screens' autosave (`0x800709FC`) | Auto Saving..., Save Complete! | the autosave icon |
| same | No save file selected!, card removed, card changed, could not write | kept, about the save |

### Spyro 3

| where | message | intent |
|---|---|---|
| title front end (screen byte `0x8007F12C`) | Accessing MEMORY CARDS; MEMORY CARD SLOT 1 / 2 | not shown; answered |
| same | not formatted, format it? Formatting; no Spyro 3 save block, create one? Creating | answered |
| same | not inserted, will not be able to save, start anyway? | not reached with the port's card; check |
| same | already in use, overwrite it? save to the same game? | kept |
| same | full, 1 free block; an error has occurred; data may be corrupt | kept, about the save |
| loading screens' autosave (`0x80077438`) | Saving, Do not remove MEMORY CARD, Saved successfully | the autosave icon |
| same | No save game selected, card removed, card changed, SAVE ERROR | kept, about the save |

## Order

1. A blank card in each title: walk New Game, a save, a reboot and a load, and note every screen shown.
2. The title checks and one-answer questions, one title at a time, through each screen's own transition.
3. The words left on screen, in each game's own lettering, then the failure texts.

## Done when

As 0245 says: in all three a player starts, saves, continues and loads without reading "memory card" or answering a
question about one, shown in the running port.
