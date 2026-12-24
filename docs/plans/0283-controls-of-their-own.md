---
id: 0283
title: Controls of their own for keyboard and mouse, controller and touch
status: done
created: 2026-12-24
updated: 2026-12-24
---
# Controls of their own

psxport plan 0282, for Spyro 1, 2 and 3. `docs/controls.md` is the page: what the player does, the keys, buttons and touch controls that follow, and why.

- `spyro::controls` (`game/ui/controls.*`) holds the three layouts; `spyro::Runtime::controls()` picks one. An action the games share has one id and one set of
  usual keys, because they share one settings file.
- The mouse camera was there already (plan 0252), with inversion settings of its own.
- Prompts: the 2D font of Spyro 2 and 3 already draws the button pictures as the key or button that is set (`game/render/text_font.h`). Spyro 1 has no button
  pictures.
- Touch, after the user saw it (2026-12-24): fewer buttons, no arrows, and nothing over the game's own display. The rolls and dodges are off until the player adds
  them; the gem counter stays at the top left edge, and every other gauge keeps its 4:3 place while the touch controls show (`game/render/hud/ui_anchor.*`,
  `psx::present::hudMargins`). Seen at 20:9 with the counters of Spyro 1 and 2, a flight's clock in each, Spyro 2's level map
  and Spyro 3's Sparx health bar.
- Quick saves and the speed-up key (psxport plan 0288) are project-state S045.
