---
id: 0272
title: Portal openings take real shadows
status: resolved
created: 2026-12-22
updated: 2026-12-22
---
# 0272 — Portal openings take real shadows

User report, 2026-12-18 (Spyro 1, Artisans Home, build 0e85800 + psxport 1fb80e71, `real_shadows` on;
`~/.config/spyro1/bug-reports/20261218-155543-…`): the letters "STONE HILL" throw their shadow on the sky seen through
the portal. The opening is a view of another place, not a surface.

## Cause

The opening's fill and the sky through it are depth-tested at the outline's plane (`portals.cpp`
`Portals::onOutlinePlane`, issue 0224), and psxport's planner shades every depth-tested triangle after the scene entry.

## Fix

The portal drawer is marked as no surface of the place (psxport `DepthTest::mark(..., shadowed = false)`), so neither the
opening's fill nor the sky through it takes a shadow.

## Proof

The report's `state.bin`, ires 0, fps60, 3840x2160 sink: no letter shadow on the sky; the letters' shadows on the pillars
stay.
