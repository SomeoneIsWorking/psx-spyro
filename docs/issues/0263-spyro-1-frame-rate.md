---
id: 0263
title: Spyro 1 frame rate
status: open
created: 2026-12-05
updated: 2026-12-05
---
# 0263 — Spyro 1 frame rate

User, 2026-12-03, Fedora (feedback report `20261203-201140-frame-rate-issues`, Spyro the Dragon): frame rate problems

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201140-frame-rate-issues` and the others named) hold the screenshot the user marked (`screen.png`),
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

The transcripts show only this pass and the psxport cost work (psx-tomba 0105); the user's 2026-12-03 report that Tomba! 2 still performs terribly is the same cost. Stays open.
