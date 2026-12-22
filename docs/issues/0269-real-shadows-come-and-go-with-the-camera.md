---
id: 0269
title: Real shadows come and go with the camera and miss distant ground
status: open
created: 2026-12-22
updated: 2026-12-22
---
# 0269 — Real shadows come and go with the camera and miss distant ground

Two user reports, 2026-12-18 (Spyro 1, Artisans Home, build 0e85800 + psxport 1fb80e71, `real_shadows` on;
`~/.config/spyro1/bug-reports/20261218-155642-…` and `…/20261218-155711-…`, each with a loading `state.bin`):

- A large shadow lies on the hillside right of the castle and goes away as Spyro walks toward it.
- The bridge overhead throws only a scrap of shadow on the wall beside it, and the shadow distance as a whole is far too
  short.

Continues 0266, which widened the map but kept the casters.

## Cause

The casters are what the guest draws from the light's eye (plan 0258, the light draw). The terrain drawer culls that
draw to the light camera's screen, picks each sector's low or high detail by its depth from the eye, and the eye stands
a number of camera distances back from Spyro. So which sectors cast, and in which shape, changes as Spyro and the
camera move, and a sector outside that screen casts nothing.
