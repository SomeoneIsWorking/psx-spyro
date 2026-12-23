---
id: 0278
title: Infinite lives
status: done
created: 2026-12-23
---

# 0278 — Infinite lives

The user (2026-12-23): lives are useless in Spyro too (psxport plan 0267).

A setting in the port's menu, off by default. `spyro::installSpareLife` holds psxport's `SpareLife` around the routine
that ends a death's fade: `TriggerRespawnOrGameOver` 0x8002C85C in Spyro 1, 0x80032E74 in Spyro 2 and 0x800498C0 in
Spyro 3. Spyro 1's caller at 0x80042F10 gives a life before it asks for the respawn, so that call is left alone.

Seen in all three with the count at 0: the respawn runs and the count stays 0; with the setting off the same call
starts the game over. The routine was called at the first level's start through the control channel's `call` (health
below 0 in Spyro 2 and 3), not by a played death.
