---
id: 0261
title: Spyro 1 screen not skippable
status: resolved
created: 2026-12-05
updated: 2026-12-05
---
# 0261 — Spyro 1 screen not skippable

User, 2026-12-03, Fedora (feedback report `20261203-201045-should-be-able-to-skip-this-part-too`, Spyro the Dragon): "should be able to skip this part too"

Status: fixed (2026-12-05). Owner: `titles/spyro1/core/frame/transition_skip.cpp` (`TitleIntroFlyby`).

## Reproduction
The report's `state.bin` no longer loads (gpu section layout 10, this build writes 13). Its `repro.pad` from boot
with `PSXPORT_PAD_SHOT_AT=159` reaches the report's screen: the opening flyby over Artisans with the Insomniac
card, GS_TitleScreen, TSM_Init substate 2, layout tick about 90.

## Cause
`TitlescreenUpdate` (spyro-1 `titlescreen.c`) takes a held Start or Cross in substate 2 only once the layout tick
reaches 300; below it the press does nothing, and the port had no arm for that range.

## Fix
`TransitionSkip`'s `TitleIntroFlyby` arm does the guest's own skip from the first flyby tick: `StopSound(voice, 4)`
(`0x80056200`), the tick set so the update sees 1170, `m_Tick` zeroed. A press while the title data still loads
(substates 0-1) is held until the flyby starts.

## Proof
Boot, Start at flyby tick 86 (hidden, unpaced, ires 0, fps60, 3840x2160 sink, `scratch/fan/f0261/sheet.png`):
`title flyby skipped (1) at tick 92; tick -> 1170`; the next frames show Spyro on the platform, then the logo and
PRESS START; substate 3 is reached and stays (the press does not carry into the menu).
