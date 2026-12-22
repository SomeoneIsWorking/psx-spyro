---
id: "0276"
title: Revision 1 of Spyro 3 is refused
status: wontfix
symptom: a player's Spyro - Year of the Dragon (USA) (Rev 1) disc is not accepted
state_items: []
tags: [discs]
created: 2026-12-22
updated: 2026-12-22
---

A player asked for this disc on Quiver (2026-12-22).

Not supported for now. Everything the port owns in Spyro 3 is tied to addresses in the first release's `SCUS_944.67` and
its overlays, so the later revision needs its own address map and its own checks, and there is no copy of that disc to
make them from. What would change it: such a disc at hand, and a comparison of the two executables that shows how much moved.

The refusal gave only a serial and byte counts, which name the same serial for both discs. It now says the disc is another
revision and which one is needed (`disc_name` in `titles/spyro3/executable.json`, psxport 0260), from the next release.
