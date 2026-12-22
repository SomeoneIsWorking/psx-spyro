---
id: 0271
title: Spyro draws over the grass in front of him
status: open
created: 2026-12-22
updated: 2026-12-22
---
# 0271 — Spyro draws over the grass in front of him

User report, 2026-12-18 (Spyro 1, Artisans Home, build 0e85800 + psxport 1fb80e71, `more_vegetation` on;
`~/.config/spyro1/bug-reports/20261218-155816-…`): Spyro looks as if he stands on top of the lawn, not in it. No blade
between the camera and his feet covers them.

## Cause

The guest sorts Spyro nearer than he lies by his record's depth bias (`spyro_record::kDepthBias`, bins of 32 view
units), so the ground at his feet never covers them. A blade draws in the bin of its own depth, which is behind his
biased bin although the blade stands in front of him.
