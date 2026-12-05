---
id: 0262
title: Spyro 1 screen should be skippable earlier
status: resolved
created: 2026-12-05
updated: 2026-12-05
---
# 0262 — Spyro 1 screen should be skippable earlier

User, 2026-12-03, Fedora (feedback report `20261203-201221-should-be-skippable-earlier`, Spyro the Dragon): the skip should take effect sooner

Status: fixed (2026-12-05). Owner: `titles/spyro1/core/frame/transition_skip.cpp` (`DragonApproach`).

## Reproduction
The report's `state.bin` no longer loads (gpu section layout 10). Its screen is the dragon rescue ("RESCUED
DELBIN", the crystal bursting), GS_Dragon before the speech. `warp 0/0/3` (Argus), Start at m_State 1 tick 10:
before the fix only the speech (m_State 4, issue 0256) took a press.

## Cause
`func_8002F3E4` runs m_State 0 (fade-in, 0x30 ticks), 1 (walk-up, length 0x40-0x80 plus 0x20), 2 (crystal
release, 0x10 ticks and its load) and 3 (crystal fade, 0x18) on their tick counts alone; none reads the pad, and
`TransitionSkip` only covered m_State 4.

## Fix
A press during m_State 0-4 is held (`dragonPress_`), and each update brings `m_CutsceneTicks` to the next tick its
state tests: m_State 1's animation change at length - 0x10, its placing of Spyro at the dragon at length, its end at
length + 0x20, then each other state's end. Every one-shot branch and terminal runs as the guest wrote it; m_State 2
still waits for its load. The speech then ends through the existing `DragonSpeech` arm.

## Proof
`scratch/fan/dragon_live.py`, hidden, unpaced, ires 0, fps60, 3840x2160 sink: Start at walk-up tick 10
(`scratch/fan/d1`) reaches m_State 2 four updates later, the speech's end at step 39 and gameplay at step 117; the
unpressed run (`d0`) reaches gameplay at step 547. At gameplay+30 Spyro (118400, 82821, 5876) and the camera
(116686, 81366, 7099) are equal in both. `d1/sheet.png`: the burst, the crystal breaking, Argus freed, the shrink,
gameplay.
