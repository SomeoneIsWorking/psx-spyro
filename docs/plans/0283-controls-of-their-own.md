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
