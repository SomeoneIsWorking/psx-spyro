---
id: 0280
title: Spyro 2's drop shadow is cut in a straight line in Glimmer
status: resolved
symptom: "At Glimmer's start, while Spyro's wings are open, the far side of his round shadow ends in a straight horizontal line"
state_items: S026
tags: spyro2,shadow
created: 2026-12-23
updated: 2026-12-25
---

# 0280 — Spyro 2's drop shadow is cut in a straight line in Glimmer

Seen on 2026-12-23 at 4:3 and 16:9 (`warp 0/1/0`, real shadows off, 60 fps, ires 0): with the wings folded the shadow is
round; with them open it grows wider and its far side stops at one screen row. Summer Forest and Spyro 3's Bamboo Terrace show
a round shadow with the wings open.

**Cause.** The drawer (`0x800495E8`, Spyro 3 `0x8002D9BC`) sorts each of the shadow's sixteen triangles by its own depth. The wider the
shadow, the farther back its far triangles sort, until the ground polygon under them, sorted as one, is painted over them. The original
game's code sorts it the same way.

**Fix.** `spyro_shadow::draw` in `game/render/engine_render_overrides.h`: the shadow is sorted nearer by the bins it spans, so all of it
comes after the ground, and its triangles are tested against the depth already drawn, so what stands in front still hides it.
