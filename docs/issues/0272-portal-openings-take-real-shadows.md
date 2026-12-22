---
id: 0272
title: Portal openings take real shadows
status: open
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
