---
id: 0294
title: The takes of the trailer, filmed by one command
status: done
created: 2026-12-25
updated: 2026-12-25
---
# The takes of the trailer

psxport plan 0294, for Spyro 1, 2 and 3: what the port adds, filmed from the running games. The cut, the captions and the music are made elsewhere.

`tools/trailer.py` holds every take: the place it starts from, the presses at each picture, and the setting it compares. It drives psxport's
`tools/port/film.py` and writes `scratch/film/takes/<name>.mov` (1920x1080, 60 pictures a second). On the Ally:

    python3 coord/ally.py run psx-spyro --minutes 90 --memory 1500 -- python3 tools/trailer.py

- **Pairs.** Both takes of a pair load one state and get the same presses, so they show the same movement picture by picture.
- **Settings read when a run starts** (4:3, 60 fps off) get a run of their own over the states the plain run saved.
- **Rate.** Without 60 fps the game shows 30 pictures in a second, and 90 at three times its speed. Such a take is filmed at its own rate and
  then put at 60, so it lasts as long as it does for the player.
- **Touch.** The buttons come with the first touch. A finger that lands before they are drawn holds no stick, so a take touches the screen once before it
  begins. They then stay for the rest of the run, so the touch take has a run of its own. The charge button stays on until its next tap.
- **A warp** is over when the level word is the level asked for and the state word is 0. A state loaded while a warp is still pending is carried off to
  the warp's level.
- **An attract demo** cannot be warped out of cleanly in Spyro 2: a warp taken there ends in a pause menu that takes no presses. The first warp goes from
  the title screen, before a demo starts.
- **Sound.** Music and voices are off by the games' own options; the effects stay.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
