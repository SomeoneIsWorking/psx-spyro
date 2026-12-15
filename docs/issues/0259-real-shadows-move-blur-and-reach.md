---
id: 0259
title: "Real shadows: tree shadows move with the player, Spyro's is too blurry, the distance is wrong"
status: resolved
created: 2026-12-02
updated: 2026-12-15
---
# 0259 — Real shadows: tree shadows move with the player, Spyro's is too blurry, the distance is wrong

User, 2026-12-02 (device not named): real shadows misbehave: tree shadows move as Spyro moves,
Spyro's shadow is too blurry and the shadow distance is wrong.

Expected (plan 0258): a still tree's shadow stays still on the ground while Spyro moves, Spyro's own shadow is sharp,
and shadows reach as far as the player expects to see them.

## Shadows moving with the player (2026-12-03)

Cause, shared with psx-tomba 0092: psxport's shadow map was drawn in perspective from the light's camera, which
`LightAim` stands three camera distances out along the light from Spyro, so the light was a near point light that
followed Spyro and still casters' shadows swung as he moved. psxport now draws the map along the light camera's axis
with parallel rays on a world-fixed grid (`ShadowLight::reach`, 10240 world units across half the map for Spyro 1,
about the old map's reach). Tomba 2's proof is in its issue 0092. Here, at the Artisans start with `real_shadows` on,
walking forward, Spyro and the walls still cast (`scratch/i0259/walk_fix/sheet.png`); a tree's shadow over a walk has
not been looked at yet.

Still open: Spyro's own shadow is too blurry, and the shadow distance.

## Transcripts (2026-12-05)

The transcripts show the moving-shadow fix (2026-12-03, recorded above) and no user check of it; blur and distance have no work. Stays open.

## Resolved (2026-12-15)

All three threads are closed. Still casters' shadows: the parallel light on a world-fixed grid (2026-12-03, above).
Spyro's blur and the reach: issue 0266, the user's later report of the same two (psxport 528b436f: a near cascade of
2560 world units either side of the light's axis for Spyro-sized casters, a far one at `real_shadows_reach`; psx-spyro
1ef02395). Checked on HEAD at the Artisans start with `real_shadows=1` (ires 0, 3840x2160 sink, unpaced), Spyro
walking toward the statue (`scratch/reports-1215/tree/crop.png`): the statue's and the low wall's shadows hold their
place on the lawn across the walk, and Spyro's own shadow has a sharp outline.
