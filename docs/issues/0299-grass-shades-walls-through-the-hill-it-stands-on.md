---
id: 0299
title: In Spyro 2 and 3 the added grass throws its shadows through the hill it stands on
status: resolved
created: 2026-12-31
updated: 2026-12-31
---
# 0299 - In Spyro 2 and 3 the added grass throws its shadows through the hill it stands on

Seen in Summer Forest with real shadows and the added grass on (2026-12-31): shadows of single blades lie on walls, on water and on floors
indoors, while the hill the grass stands on throws none there.

## Cause

The grass near the camera is placed whole in the shadow scene, but the terrain cast only what the draw from the light's eye reached (what
0269 left for Spyro 2 and 3).

## Fix

The terrain casts whole in all three games: `game/render/terrain/terrain_casters.*` (until now Spyro 1's own) places every sector's mesh in the
shadow scene. The draw from the light's eye only sorts out which sectors it sees, for the objects that still cast from it.

Looked at with shadows off and on in Summer Forest, Hurricos, Idol Springs, Sunrise Spring, Sunny Villa and Artisans: walls and hills throw
whole shadows, and none of single blades lies on walls or floors. The cost was not measured.
