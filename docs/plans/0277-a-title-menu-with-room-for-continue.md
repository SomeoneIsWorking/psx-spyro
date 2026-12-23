---
id: 0277
title: A title menu with room for Continue, in Spyro 1, 2 and 3
status: done
created: 2026-12-23
updated: 2026-12-23
---
# A title menu with room for Continue

Asked for 2026-12-23: the save menu needs a new layout that fits Continue. Before the next Spyro release.

## Now

The retail frame has two cells, New Game and Load Game, under the three save pictures. Continue hangs under the frame on a line of its
own (issue 0267), so the choice picked by default looks like an afterthought, and it is reached by Up and Down while the other
two are side by side.

## The menu

PRESS START opens one frame of the title's own art, with a list read from the top:

| Row | With a save | Without one |
|---|---|---|
| Continue | first and selected | left out |
| New Game | second | first and selected |
| Load Game | third, opens the three saves | left out |

- Beside the list stands the picture of the save Continue loads, with its progress as the title counts it (Spyro 1 its
  dragons, Spyro 2 its orbs, Spyro 3 its eggs), so the player sees what Continue opens.
- The three save pictures show only where a save is chosen: Load Game, and New Game when all three are used, which still asks before
  it overwrites one.
- Up and Down move, Cross or Start picks, Triangle leaves a save picker for the list. No line under the frame; button hints use the port's own glyphs.
- All three titles have the same order and behaviour, each in its own frame, letters and sounds. Spyro behind it stays in
  view and keeps animating.
- Continue, New Game and Load Game keep running the title's own confirm paths, as issue 0267 built them. Only layout and
  movement change.

## Order

1. Spyro 1, shown in pictures at 4:3 and 16:9 with no save, one save and three.
2. Spyro 2 and Spyro 3 after it, including whether Spyro 3, which has no menu before the first save, needs one there.

## Done when

In all three titles each row is picked with the pad from a card with no save, one save and three, and does what it did before, at
4:3 and 16:9.

## Progress

- 2026-12-23, Spyro 1: built (`titles/spyro1/core/frame/title_menu_draw.*`, `title_sprites.*`, `moveMenu` in
  `game/core/continue_row.*`). The frame is the title's own picture with its dividing lines covered by plain panel; the
  question in the save pickers stands inside the frame, under the pictures. The newest save's picture dims while another row is
  chosen. Shown in hidden runs with no save, one and three: Continue, New Game (an unused slot by itself; all used: the
  picker, Overwrite) and Load Game (second save) each reached play; pictures at 4:3 and 16:9.
- 2026-12-23, the user approved Spyro 1's picture. Spyro 2 (`titles/spyro2/core/title_menu_draw.*`): the frame set from pieces of
  the title's two panel images without the dividing line. Spyro 3 (`titles/spyro3/core/title_menu_draw.*`): the title's open
  yellow frame, the save's own icon and percentage beside the list; the "Press Triangle to reset" line shows only on the title's
  own questions.
- Shown in hidden runs, 4:3 and 16:9. Spyro 2: no save (New Game alone, started), one, three; Continue and New Game reached
  play, the load and new-game pickers and the overwrite question looked right. Spyro 3: Continue left the menu for its load,
  Load Game reached play, the new-game picker reached its overwrite question. Spyro 3 without a save starts a new game with no
  menu, as retail does: a list of one row adds nothing there.
