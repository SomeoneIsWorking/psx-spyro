---
id: 0275
title: Borrow what is useful from OpenPete
status: planned
created: 2026-12-22
---

# Borrow what is useful from OpenPete

The user (2026-12-22): OpenPete was open in name only for a long time and is now really open, so useful things in it
can be borrowed.

`github.com/tyscorp/openpete`, MIT, opened 2026-11-20, Spyro 1/2/3 (looked at on 2026-12-21's `master`). Its own code
may be copied with its notice; its `third_party/` and decomp submodules keep their own terms (`NOTICE.md`). It compiles
the games to C at build time, which is not our route, so what carries over is how it reads and draws the games, not its
runtime. It takes no pull requests.

What every title could use (rates above 60, runahead, rewind, vibration, packs) is psxport plan 0258.

Read from its documentation and file list, not from running it. Each is weighed when it is picked up:

| what | where in it |
|---|---|
| Full-detail level geometry at every distance, with a matching fog (per pixel, no steps) | `docs/src/user/graphics/quality.md`, `games/common/renderer/terrain.h` |
| Portal views, water, flame, glow and sparkle drawing, to compare with ours (the portal flicker first) | `games/common/renderer/portal_*`, `water_plane.h`, `flame.h`, `glow.h`, `glint.h` |
| Which level parts are hidden, for widescreen and a turned camera | `games/common/renderer/sector_pvs.h` |
| The games' own cheats (the option is psxport's); level, area and cutscene entry; free camera | `games/*/features/`, `docs/src/user/playing/practice-tools.md` |
| Split-screen co-op for Spyro 1 (a mod by another author, `Tokatta007/Spyro-1-Co-Op-OpenPete`, MIT) | that repository |
