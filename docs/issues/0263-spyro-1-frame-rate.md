---
id: 0263
title: Spyro 1 frame rate
status: resolved
created: 2026-12-05
updated: 2026-12-25
---
# 0263 — Spyro 1 frame rate

User, 2026-12-03, Fedora (feedback report `20261203-201140`, Spyro the Dragon): frame rate problems

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201140` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Status: open (2026-12-05). Owner: psxport's per-frame host cost (psxport plan 0219, psx-tomba issue 0105), not a
Spyro owner.

The report's `state.bin` no longer loads (gpu section layout 10, this build writes 13). Its `repro.pad` replayed from
boot on HEAD (`scratch/fan/r0263`, unpaced, `PSXPORT_DEBUG=perf`, 3200 presents) reaches the Artisans corridor with
no held in-betweens (3071 in-betweens, 3 without, 0 repeats); the owner journal of the report has no held interval
near the report either. What the run shows is host cost: `cpu frame` p50 128 Minsn per logic frame (present 87,
replay 35, game logic 6), the same layers psx-tomba 0105 measures at 250 Minsn in Tomba 2's town. The guest's own
code is about 5% of it. Pacing was not measured (host loaded by other agents); the fix is psxport plan 0219's, owned
in psxport.

## Transcripts (2026-12-05)

The transcripts show only this pass and the psxport cost work (psx-tomba 0105); the user's 2026-12-03 Tomba! 2 still performs terribly is the same cost. Stays open.

## Re-measured (2026-12-15)

HEAD, `warp ARTISANS/STONE HILL/portal`, then 600 steps walking (ires 0, fps60, 3840x2160 sink, unpaced,
`PSXPORT_DEBUG=perf`, `scratch/reports-1215/perf/run.log`): `cpu frame` p50 37 Minsn per logic frame (p99 67), down
from 128 on 2026-12-05: present 22.8, replay 13.9, game logic 0.15; the render thread 12.6 more. GPU per present: p50
169 draws, 2.9k triangles, 38 Mpx drawn. Every in-between was built (1185 in-betweens, 1 interval without one, 0
held). What remains is psxport's per-present cost (about 11 Minsn a present for 3k triangles), owned by psxport
plan 0219; Spyro's own guest code is under 1% of the frame. Pacing needs the player's display and was not measured.
Stays open until the user plays it on the lowered cost.

## Closed (2026-12-25)

The cost fell from 128 to 37 Minsn a logic frame. What remains is every title's cost (psx-tomba 0105).
