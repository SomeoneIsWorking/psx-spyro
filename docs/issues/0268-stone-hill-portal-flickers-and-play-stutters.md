---
id: 0268
title: Stone Hill portal flickers and play stutters
status: resolved
created: 2026-12-16
updated: 2026-12-22
---

# 0268 — Stone Hill portal flickers and play stutters

User reports 2026-12-16 (build 1c2130a + psxport da060b0c, Spyro 1, Artisans by the Stone Hill portal; state and pad
repro in `~/.config/psxport/bug-reports/20261216-182058-gate-portal-flickering-and-overall-poor-performa` and
`…/20261216-182130-poor-performance`): "gate portal flickering and overall poor performance", "poor performance".
Crash 1-3 showed the same stutter and flicker that day.

Cause of the stutter: psxport's swapchain acquire stopped waiting on shown windows that morning (psxport issue 0236),
so a show the Wayland compositor had not released an image for was dropped. Fixed in psxport `acquireSink`
(2026-12-16). The portal flicker is to be judged again on the fixed build from the report's state; if it remains,
it is its own defect at the portal's draw.

## Portal flicker (2026-12-22)

Reproduction: the first report's `state.bin`, standing still, ires 0, fps60, 3840x2160 sink, unpaced, presents 20-60.
The foot of the opening, where its sky meets the lawn, moved up to 23 px between presents, over 2 px in 37 of 40.

Cause, in `titles/spyro1/render/portals.*`: the drawer cuts the turning sky by the outline with retail's whole-pixel
arithmetic, and the exact places were laid on afterwards.

- A corner's side of an edge came from its rounded pixel, which can lie across the edge from its place.
- A far sky corner's word stops at the GTE's screen limit (+-1024) and its place does not. The crossing's word and
  place then named points 2 px or more apart, where psxport's `applyPlace` keeps the word, so that corner was drawn
  on whole pixels, elsewhere on each step of the sky's spin.
- A sky triangle whose words all missed the window was dropped though its places reached the outline.

Fix: side, crossing and colour fraction come from the places, and the word is the pixel nearest the place. The window
that drops triangles is a pixel wider on each side. Corners on the outline are not welded to one another.

Proof: same state and presents. The sill holds still in all 40 steps; the detector's only hits (3-7 px, 8 presents) are
the one pixel column on the pillar's vertical edge. Two runs are byte-identical.
