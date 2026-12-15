---
id: 0266
title: "Real shadows: triangles on the ground, short reach, coarse map"
status: resolved
created: 2026-12-15
updated: 2026-12-15
---
# 0266 — Real shadows: triangles on the ground, short reach, coarse map

User, 2026-12-15: the real shadows put triangles on the ground, do not reach far enough and look too rough. Continues 0259's
blur and distance threads.

## Reproduced

Spyro 1, Stone Hill (`warp Artisans/Stone Hill/portal`), `real_shadows=1`, ires=0, fps60=1, a 3840x2160 sink, unpaced
(`scratch/shadows/on_stonehill_s.png`, off: `off_stonehill_s.png`). The ground carries large dark triangular patches and
fan-shaped streaks that the off picture does not have.

## Causes (a shadow-map view on the receivers, `scratch/shadows/dbgmap2_s.png`, `c1dbg_s.png`)

- Triangles: the receiver was shaded when any caster in a 3x3 patch was a fixed 1.2% of its depth nearer the light. The
  ground's own caster triangles differ from the receiver's by up to that and more on slopes, so patches of ground shadowed
  themselves. A bias of a quarter of the depth removed them (`exp_bias125_s.png`) but also Spyro's contact shadow.
- Rough edges: one 2048x1536 map across 20480 view units made a texel 10 view units (40 world units) and the filter was a
  hard 3x3 vote, so every shadow edge was a staircase and Spyro (a few texels) a blob. The big diamond patches near the
  camera were the shadow of the "STONE HILL" letters at that resolution.
- Reach: the light draw covers only what the guest draws from an eye three camera distances out, and the map reached
  +-10240 across the light; the far ground and hills (blue in `dbgmap2_s.png`) held no caster.

## Fix

psxport `record.frag`, `record_shadow_map.*`, `shadow.vert`: the bias is 0.4% of depth plus three texels of the receiver's
own depth slope (from screen derivatives, capped); the filter is a bilinear-weighted 3x3 box; the map is two cascades in one
texture, a near one fixed at 2560 world units either side of the light's axis (2.5 view units a texel) and a far one at the
title's reach. psx-spyro `real_shadows.cpp`: `real_shadows_eye` (light eye distance in camera distances, now 5) and
`real_shadows_reach` (far cascade half width, now 16384) are settings keys.

## Proof

Stone Hill `fin_stonehill_s.png` and Dark Hollow `fin_darkhollow_s.png`: no ground triangles, Spyro's and the flowers'
shadows sharp, the right-hand hill shaded. Cost (`PSXPORT_DEBUG=perf`, `perf_on.log` against `perf_off.log`): triangles
per present p99 6.3k off, 9.9k on; pixels, shaded pixels and copy pixels unchanged. Spyro 2/3 have no light aim yet (plan
0258) and are untouched.
