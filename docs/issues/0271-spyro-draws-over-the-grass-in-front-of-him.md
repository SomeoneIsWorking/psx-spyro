---
id: 0271
title: Spyro draws over the grass in front of him
status: resolved
created: 2026-12-22
updated: 2026-12-30
---
# 0271 — Spyro draws over the grass in front of him

User report, 2026-12-18 (Spyro 1, Artisans Home, build 0e85800 + psxport 1fb80e71, `more_vegetation` on;
`~/.config/spyro1/bug-reports/20261218-155816-…`): Spyro looks as if he stands on top of the lawn, not in it. No blade
between the camera and his feet covers them.

## Cause

The guest sorts Spyro nearer than he lies by his record's depth bias (`spyro_record::kDepthBias`, bins of 32 view
units), so the ground at his feet never covers them. A blade draws in the bin of its own depth, which is behind his
biased bin although the blade stands in front of him.

## Fix

The blades about Spyro are drawn once more after his packets, over his pixels only and only where they stand no farther
than his own biased depth (psxport `CoverRun::tested`, `DepthTest::standsAmidCover`). His drawer hands the vegetation
the bin he was sorted into and his bias (`Vegetation::playerDrawn`).

Since 2026-12-30 (issue 0285) none of this is needed and it is gone: the lawn stands in true depth and an actor's parts
are tested against it there.

## Proof

The report's `state.bin`, ires 0, fps60, 3840x2160 sink: blades between the camera and Spyro cover his feet and tail, those
behind him stay behind, and Sparx and his glow keep no blade over them.
