---
id: fewer-memory-card-screens
title: Spyro 1/2/3 talk about saves, not memory cards
status: done
created: 2026-12-22
updated: 2026-12-23
---
# Spyro 1/2/3 talk about saves, not memory cards

User, 2026-12-22, for every port. The rules (what goes, what is answered for the player, what stays) are psxport
`docs/plans/0245-fewer-memory-card-screens.md`. The card file, its format and saving by hand do not change. "Continue" and
the kept autosaves were built before (issue 0267).

## What retail showed

Walked in the port on a blank card, 2026-12-23. psxport has one card file and answers both card ports with it, so every
title asked which card to use on every start; it formats a blank card itself, so no format screen can come up.

| title | from PRESS START to the first level |
|---|---|
| Spyro 1 | ACCESSING MEMORY CARDS; SELECT MEMORY CARD, slot 1 / 2; THE MEMORY CARD IN SLOT 1 DOES NOT HAVE A SAVE FILE, CREATE SAVE FILE NOW?; NEW GAME / LOAD GAME over "Using Card In Slot 1, Press Triangle To Go Back"; Select Slot For New Game |
| Spyro 2 | Accessing MEMORY CARDS; Select MEMORY CARD, Slot 1 / 2; This MEMORY CARD does not have a Spyro2 save block, create one?; Creating save block, Do not remove MEMORY CARD; New Game / Load Game over "Memory Card 1, Triangle to Return"; Select File for New Game |
| Spyro 3 | (from its code, FUN_8007566C) Please wait, Accessing MEMORY CARDS; Please select a MEMORY CARD; This MEMORY CARD does not contain a Spyro 3 save block, create one?; Creating save block; the slot picker; Select an icon; Saving, Do not remove MEMORY CARD |

## How it is done

- **Which card**: while a title's front end or save menu updates, its probe of the second port finds no card
  (`spyro::SingleCardScope`, `game/core/single_card.*`, over each title's `MemCardSync`), so the title goes on by itself.
  Reads and writes are left alone, so a session on the second port keeps working.
- **Create a save file?** is answered yes, and **New Game takes the first unused save** by itself. With all three used the
  picker and the game's own overwrite question stay.
- **Checking and creating** draw the empty frame only.
- **Words** are the game's own strings reworded in memory (`game/core/guest_text.*`), or, where the title's messages are
  pictures (Spyro 1 and 2), lines set from cuts of those pictures (`save_screens.*` of each title).

## The screens now

| | Spyro 1 | Spyro 2 | Spyro 3 |
|---|---|---|---|
| PRESS START to the menu, no save file yet | an empty frame for 14 frames, then NEW GAME / LOAD GAME on NEW GAME | the same, 21 frames | no menu: the first new game's Select an icon |
| New Game, a save unused | starts | starts | Select an icon, Saving, starts |
| New Game, all three used | Select Save For New Game, OVERWRITE? | Select File for New Game, Overwrite | the picker; This save game is already in use |
| Load Game | Select Save To Load | Select File to Load Game | the picker, Loading |
| under the menu | CONTINUE | Continue, Triangle to Return | Continue, Press Triangle to reset |
| saving by hand | the save host's SAVE GAME, SAVING, GAME SAVED, no slot named | Save to same file?, or the list; Saving, Save Complete, no card named | has none: it saves as a level loads (Saving your progress, Saved successfully) |
| the save cannot be read | SAVE FILE UNAVAILABLE | Could not access a Spyro2 save | Saved games were not found; An error has occurred, Saved games may be corrupt |
| no room | UNABLE TO CREATE SAVE FILE, SAVE DATA IS FULL | Could not create a save, Spyro2 requires 1 free block | The saved games are full |

Spyro 3's icon choice stays: it is the picture a save has in the list, not a question about the card.

Left as they are: the format screens, which psxport's card never raises. Spyro 3's options overlay (WAD 0x9654000) has its
own copy of the front end's strings, reworded as it takes the level overlay's place (0x80056CF0); the pause menu's Save Game
(plan 0282) loads it.

## Seen, 2026-12-23

In the port, hidden runs: a fresh card, one save, every save taken, in all three; Continue, Load Game's picker, the
overwrite question refused, a save by hand in Spyro 1 and from Spyro 2's pause menu, Spyro 3's save on a level change.
The failure screens were shown by setting the title's screen, not by a failing card. Spyro 2's pause menu and autosave
failures and Spyro 3's autosave failures are reworded and were not shown.

## Done when

As 0245 says: in all three a player starts, saves, continues and loads without reading "memory card" or answering a
question about one, shown in the running port.
