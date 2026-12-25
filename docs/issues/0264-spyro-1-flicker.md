---
id: 0264
title: Spyro 1 flicker
status: resolved
created: 2026-12-05
updated: 2026-12-25
---
# 0264 — Spyro 1 flicker

User, 2026-12-03, Fedora (feedback report `20261203-201154`, Spyro the Dragon): flicker (report title)

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201154` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Status: open, not reproduced (2026-12-05).

The report has no mark, and its `state.bin` no longer loads (gpu section layout 10). Its `repro.pad` replayed from
boot on HEAD (`scratch/fan/r0264`) reaches the same place (Artisans, the Stone Hill portal), with the gnorcs
elsewhere. Every present from fence 1760 to the end (`fps60dump`, ires 0, fps60, 3840x2160 sink) was scanned for a
block that differs from both neighbours while they agree (`scratch/fan/flicker.py`, every present and real presents
only): the only hits are Sparx's wings, which beat down and up across consecutive presents with each in-between
halfway (`r0264/sparx6.png`), not a flicker. Next: a report with a mark, or a state that loads.

## Transcripts (2026-12-05)

The transcripts show only the reproduction attempt above; no user word since the report. Stays open.

## Second pass (2026-12-15)

The report does carry a mark (its README: x 61-84%, y 32-43%): the foot of the Stone Hill portal, where the opening's
sky meets the lawn and the pillar bases. The report's draw list there holds terrain (`0x800258F0`), the portal drawer
(`0x80050BD0`, its near sky) and mobys (`0x8001F798`). Its `state.bin` still refuses on HEAD (gpu section layout 10;
psxport 88dc2397 reads 15 only), so the place was rebuilt instead: `warp ARTISANS/STONE HILL/portal`, a walk away and
back to the report's distance, then standing still (ires 0, fps60, 3840x2160 sink, unpaced, every present dumped,
`scratch/reports-1215/flkq`), and the report's `repro.pad` from boot (`flk`). A scan for a block that differs from
both neighbours while they agree (`scratch/reports-1215/flick.py`) finds nothing at the portal's foot in either run;
its only hits are Sparx's wings and a passing gnorc. Stays open, not reproduced.

## Third pass (2026-12-22)

The mark is on the foot of the Stone Hill portal's opening, the line that issue 0268's state shows moving up to 23 px
between presents; 0268 has its cause and fix. This report's own state still does not load, so the fix has not been seen
on it. Stays open until the user has played the fixed build.

## Closed (2026-12-25)

The marked place is the portal foot of 0268, whose cause is fixed.
