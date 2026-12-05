---
id: 0259
title: "Real shadows: tree shadows move with the player, Spyro's is too blurry, the distance is wrong"
status: open
created: 2026-12-02
updated: 2026-12-05
---
# 0259 — Real shadows: tree shadows move with the player, Spyro's is too blurry, the distance is wrong

User, 2026-12-02 (device not named): "real shadows behave weird like trees shadow moves while I'm moving around,
Spyro's shadow is too blurry and shadow distance is not good".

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
