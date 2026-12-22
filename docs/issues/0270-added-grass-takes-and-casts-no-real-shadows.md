---
id: 0270
title: Added grass takes no real shadows and casts none
status: resolved
created: 2026-12-22
updated: 2026-12-22
---
# 0270 — Added grass takes no real shadows and casts none

User report, 2026-12-18 (Spyro 1, Artisans Home, build 0e85800 + psxport 1fb80e71, `real_shadows` and
`more_vegetation` on; `~/.config/spyro1/bug-reports/20261218-155745-…`): the blades standing in the bridge's shadow are
as bright as those in the sun, so the shadow reads as painted under the lawn. The user would also like the grass to cast
shadows, as a maybe.

## Cause

The blades are ground cover (plan more-vegetation). psxport's `RecordPlanner::Builder::addCoverGroup` gives a cover
group's op the Object depth flags and never `kOpShadow`, the flag `record.frag` shades a receiver by.

## Fix

psxport's planner now gives a cover group `kOpShadow`, and a blade takes the shadow at any slope to the light (it stands
nearly along it). The blades cast too: `Vegetation::castShadows` places each built piece's blades, standing whole and
still, in the frame's shadow scene. A blade's shadow does not sway with it.

## Proof

The report's `state.bin`, ires 0, fps60, 3840x2160 sink: the blades in the bridge's shadow are as dark as the ground
there, those in the sun keep their colour, and each tuft darkens the ground beside it. Casting adds about 82k triangles a
present there and no measurable CPU (all threads p50 79.7 Minsn per logic frame with and without).
