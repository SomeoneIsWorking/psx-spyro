---
id: 0283
title: Spyro 3 ended when a minigame area was left
status: resolved
symptom: "The program closes on the way out of a level's minigame area"
state_items: S027
tags: spyro3,interpolation,crash
created: 2026-12-25
updated: 2026-12-26
---

# 0283 — Spyro 3 ended when a minigame area was left

Found by the level scan, leaving the first minigame area of world 1's fifth level.

**Cause.** The in-between compares each object's mesh at both ticks. During the load the level's data is replaced, so an object's mesh
pointer named a device address; the read reached the device and the exception left the replay.

**Fix.** The mesh and animation readers refuse a pointer outside main memory (`guest_moby_visibility.cpp`, S1 `MobyMotion::frameHeader`),
and psxport's `ReplayFrame` drops the in-between instead of ending. The margin mobys no longer end the program either when the idle
pool is full: that in-between or margin is dropped with a warning.

**Seen.** The same scan again, every level and minigame area of world 1 entered and left: no fault, no in-between refused.
