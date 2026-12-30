---
id: 0285
title: The added grass ends in a line close to Spyro and looks like thin spikes
status: resolved
symptom: grass looks bad, stops at a short distance, bare hill behind the garden wall in Artisans
state_items: []
tags: [vegetation, graphics]
created: 2026-12-30
updated: 2026-12-30
---

# 0285: Added grass: short reach, thin blades

Seen by the user on 2026-12-30 in the picture of the Reimagined preset (Artisans Home, 16:9): the grass looks bad, and it stops just past
the garden wall while the lawn goes on over the hill. A player had also disliked the grass.

The reach (`vegetation_distance`) was cut from 0x1400 to 0xA00 on 2026-12-15 to pay for eight times the tufts, so it ends well inside the
view. Near the camera the blades are few, tall and thin, so the ground shows between them and they read as spikes.

Also from the user, the same day: tall blades are too straight; grass that long arches over. And the cost must not limit the distance:
it is to be drawn as a PC game draws a lawn (psxport plan 0305, phase 4).

## Fixed (2026-12-30)

The lawn is drawn a new way (plan more-vegetation, Design; psxport presentation.md, Ground cover): one instanced draw in
true depth, over every lawn in view to the far hills, fading into ground of its own colour. Blades are short, dense and curved,
arching more the taller. The old bins, reach and density settings are gone.

Cost at ires 0, 1920x1080, fps60, real shadows and smooth models on, p50 a present (CPU a logic frame), standing at the start:

| | draws | triangles | CPU present, Minsn | render thread, Minsn | load present, Minsn |
|---|---|---|---|---|---|
| Stone Hill before, on | 807 | 252k | 49.3 | 40.9 | 202 |
| now, on | 543 | 688k | 49.3 | 39.8 | 76 |
| now, off | 483 | 41k | 48.2 | 39.3 | 53 |
| Artisans before, on | 911 | 260k | 50.3 | 46.7 | 125 |
| now, on | 527 | 532k | 50.3 | 44.6 | 63 |
| now, off | 431 | 34k | 49.3 | 43.5 | 54 |

The 60 to 96 draws over off are the actors tested against the blades (one more a run of an actor's parts); the
lawn is one draw on each of the picture and its two margins. GPU time was not measured.

Known: in Spyro 2 and 3 a blade may stand through a flat object lying on the grass.
