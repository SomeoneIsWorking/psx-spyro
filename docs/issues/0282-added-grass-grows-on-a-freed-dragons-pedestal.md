---
id: 0282
title: Added grass grows on the stone plate of a freed dragon's pedestal
status: resolved
symptom: "With more vegetation on, grass blades stand on the round stone plate a freed dragon leaves, when Spyro is close to it"
state_items: S039
tags: spyro1,vegetation
created: 2026-12-25
updated: 2026-12-25
---

# 0282 — Added grass grows on a freed dragon's pedestal

Seen in Spyro 1, Artisans, at the pedestal in front of the fountain: the blades of the lawn below came through the plate.

**Cause.** Spyro 1's grass keeps clear of no object at all: the test against every object's cull sphere was turned off when the lawn was
made denser (plan more-vegetation), because those spheres left the start area bare. The plate is an object of its own, the checkpoint
(classes 331 to 333), there from the level's start.

**Fix.** The test is on again for the checkpoints alone, over the reach that sets one (0x380 world units), `plateRadius` in
`titles/spyro1/render/terrain_facts.h`.
