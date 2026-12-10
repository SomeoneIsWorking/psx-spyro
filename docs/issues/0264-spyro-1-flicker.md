---
id: 0264
title: Spyro 1 flicker
status: open
created: 2026-12-05
updated: 2026-12-05
---
# 0264 — Spyro 1 flicker

User, 2026-12-03, Fedora (feedback report `20261203-201154-flicker`, Spyro the Dragon): flicker (report title)

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201154-flicker` and the others named) hold the screenshot the user marked (`screen.png`),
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
