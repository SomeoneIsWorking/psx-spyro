---
id: 0269
title: Real shadows come and go with the camera and miss distant ground
status: resolved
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

## Fix

The level's terrain casts whole, wherever the camera and the light's eye stand: `titles/spyro1/render/terrain_casters.*`
places every sector's near mesh (its far mesh when it has no near one) in the frame's shadow scene as static meshes the
GPU keeps, reading a sector again only when its vertices or records change. The light's own draw no longer draws terrain.
`game/render/terrain/near_sector.*` reads a sector's near polygons, for this and for the added grass. psxport's
`ShadowLight::behind` keeps casters and receivers behind the light's eye, and `ShadowLight::grazing` fades the shadow on
a surface nearly edge-on to the light (slope 4, about 76 degrees), where the map's texels drew dark smudges on the far
hills (psxport issue 0256).

Spyro 2 and 3 keep the light draw's terrain: their shadows still depend on the light's screen.

## Proof

Both reports' `state.bin`, ires 0, fps60, 3840x2160 sink, unpaced: the castle, the hills and the bridge throw whole
shadows across the hollow, and on a walk of 200 steps from the first report the shadows ahead stay where they were. At the
second report's place, 300 frames: CPU of all threads p50 125.8 to 91.2 Minsn per logic frame (replay 71.3 to 36.7),
triangles 122.5k to 210.5k per present with the grass casting too (0270).
