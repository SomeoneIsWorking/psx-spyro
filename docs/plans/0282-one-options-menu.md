---
id: 0282
title: Options in Spyro 1, 2 and 3 opens one menu with the PC options and the game's own
status: done
created: 2026-12-24
updated: 2026-12-24
---
# One Options menu

Asked for 2026-12-24 (psxport plan 0281, after psx-tomba plan 0078): a player who opens the game's Options finds resolution, 60 fps
and the picture's shape there, beside the game's own volumes and camera.

## The form

Options opens the port's menu over the game's screen, in all three games. Adding the port's rows to the game's own pages was the
other choice. It costs more here: Spyro 1 has one page of six fixed rows, Spyro 2 two pages in a small panel of its guidebook, Spyro 3 three
pages of an overlay that loads from the disc, so each would need its own scrolling list, value names and help lines. The
port's menu has the rows, one piece of code serves the three games, and it opens at once.

The menu wears the look of the game that runs: `assets/menu/menu.rml.in` and `menu.rcss` are shared, `assets/menu/spyro<n>/look.rcss`
has the colours, the frame and the cursor (drawn by `tools/art/menu_art.py`) and the font: Caesar Dressing for Spyro 1, Sniglet for 2 and 3,
both under the Open Font License.

## Where Options is

- Title menu: Options is the last line of the list of plan 0277, with or without a save. Spyro 1 has no such word among its pictures, so it is
  set from letters of the others; Spyro 2's is too, with a p and an s drawn in the lines' outline font; Spyro 3 has the string.
  Spyro 3 used to start a new game at once without a save; it now shows New Game and Options first.
- Pause menu: the game's own Options, and Spyro 2's Sound, which opens on the menu's Sound page. Spyro 3 kept Save Game on its options page, so
  Save Game moved up to the pause menu itself, and returns to the game after the save as a save fairy does.

## The game's settings

`game/ui/game_options.*` owns them as saved settings; each title lists the guest's words in `titles/spyro<n>/core/game_options.*`. Before
each logic frame a word that differs from the setting is written and applied the way the game's own page applied it, so
neither a new game nor a loaded save changes what the player chose.

| Setting | Spyro 1 | Spyro 2 | Spyro 3 |
|---|---|---|---|
| Music, Sound effects (0 to 10) | yes | yes | yes |
| Speakers (stereo, mono) | yes | yes | yes |
| Camera (passive, active) | yes | yes | yes |
| Voices | - | yes | yes |
| Map | - | yes | - |

The defaults are those of a new game. The settings file is new to these rows, so a player who had changed a volume inside an old save hears
the default until they set it once in the menu.

Left out: Vibration (the port drives no motor) and Horizontal and Vertical, the picture's place on a television.

## Done when

In each game Options from the title and from the pause opens the menu; a volume changes the guest's word and stays through a restart and a loaded
save; closing returns to the screen it was opened on and the closing press does nothing there.

## Progress

2026-12-24: done in all three, each played hidden with a save of its own:

- Options opened the menu from the title and from the pause, and closing went back to the same row with nothing pressed there.
- Music changed in the menu changed the game's level and the sound library's volume, and stayed through a restart, a new game and
  Continue over a save made with another volume.
- Spyro 3's save page, which the options overlay draws, had a frame drawn as a giant digit: `sprite_fonts.cpp` took the overlay's code
  for a glyph table. It now refuses a table with entries larger than a font's. The page's texts are reworded as the overlay takes its place
  (`PauseEnterOptions`, 0x80056CF0).

Not checked: the sound by ear, touch, the keyboard, 4:3, Windows and macOS.
