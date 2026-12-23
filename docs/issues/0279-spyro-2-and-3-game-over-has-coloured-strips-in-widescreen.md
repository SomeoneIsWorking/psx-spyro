---
id: 0279
title: Spyro 2 and 3's game over has flat coloured strips in widescreen
status: resolved
symptom: "At 16:9 the game-over picture is 4:3 with a pink (Spyro 2) or blue (Spyro 3) strip at each side"
state_items: S019
tags: spyro2,spyro3,widescreen
created: 2026-12-23
updated: 2026-12-23
---

# 0279 — Spyro 2 and 3's game over has flat coloured strips in widescreen

Seen at 16:9 on 2026-12-23 with infinite lives off (plan 0278's control run). The mountains, sky and castle stop at the
4:3 edges and the clear colour fills the margins. Spyro 1's game over is a 3D scene and fills the width.

## Cause

The backdrop is not a scene. Game state 9's handler (Spyro 2 `0x800154F8`, Spyro 3 `0x8001E32C`) draws the fall in 3D in
step 0, then in steps 1 and 2 a still picture: four 128x216 sprites at x 0..511 from the whole 512-dot right half of
VRAM (spyro-2 `spyro2.game-over-picture`), with Spyro's model over it. The picture has no dots past the 4:3 edges. The
strips were the draw buffers' clear colour, the sky colour the last level left there (the play handlers write it).

## Resolution (2026-12-23)

`spyro::still_picture_margins` runs after that handler and before PutDrawEnv: while the picture shows on a widened canvas,
both draw buffers clear to black. The picture stays 4:3, as decided for the story pictures in 0234: stretching it bends the
art, zooming it cuts 36 of its 216 rows, and there is nothing drawn to put at its sides.

Seen in hidden runs of both titles, `warp 0/1/0`, no lives left, the death routine called: at 16:9 the sides are black from
the first picture to the last (level 0 in every pixel), and after Start the game goes on in its homeworld with its sky and full
width. At 4:3 the override changes nothing, and the picture is the same one.
