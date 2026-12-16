---
id: 0268
title: Stone Hill portal flickers and play stutters
status: open
created: 2026-12-16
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
