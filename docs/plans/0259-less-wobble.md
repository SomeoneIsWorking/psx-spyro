---
id: 0259
title: Less wobble
status: in-progress
created: 2026-12-02
updated: 2026-12-05
---
# 0259 — Less wobble

User, 2026-12-02 (Fedora): real shadows and less wobble for Spyro. Spyro 1, 2 and 3.

The wobble is the PlayStation's: textures warp across large near polygons because the record renderer interpolates
texture coordinates in screen space as the console does (`noperspective` in psxport's `record.vert`/`record.frag`;
issue 0213 closed the near-stone shimmer as that), and vertices step with the GTE's fixed-point precision.

## Design

A setting (default off; off in the faithful mode and under oracle comparison) for steadier geometry:

1. **Perspective-correct textures.** Polygons whose vertices carry a view depth (`GtePlace.z`) interpolate their
   texture coordinates (and colour) perspective-correct in the record shaders; a polygon with any unknown depth stays
   affine. Texture windows, CLUTs and the in-pass blend are unchanged.
2. **Steady vertices.** Where the vertex step still shows, the draw sites that project geometry (terrain, mobys)
   project in float from the guest's own model and camera instead of rounding through the GTE's integer results, as
   psx-tomba's `ViewClip::placeExact` does, keeping the guest's culls and sort.

## Proof

Issue 0213's near path stones in Artisans and a moving moby, consecutive presents at 8x with fps60: on, the texel grid
holds its shape as the camera moves; off, byte-identical to the current build (two runs). Cost against the off run.

## Step 1 built (2026-12-02)

psxport 04b3ea77: the `perspective` setting (menu "Perspective Textures", `PSXPORT_PERSPECTIVE`) textures every
depth-tested triangle perspective-correct (psxport `docs/presentation.md`, Perspective textures). Spyro 1, Artisans
start (`warp Artisans/Artisans/start`), the near wall over eight consecutive presents while Spyro turns and walks
(fps60, 8x, 4K sink): on, its stripes stay straight and converge into the distance; off, the lower stripes bend at the
triangle seam and the bend moves between presents. Step 2 waits on whether vertex steps still show with it on.

## Step 2 built (2026-12-02)

With perspective on, Spyro 1 at the Artisans start (`warp Artisans/Artisans/start`) turning in place over twelve
presents (fps60, 8x): a fence corner slides evenly with no snapping, and what vertex step remains is the GTE's
truncation of each vertex's view position to whole near units (Beetle `gte.c` `TransformXY` placing from IR1/IR2).
psxport's `steady_vertices` setting (menu "Steady Vertices", default off; psxport `docs/presentation.md`, Steady
vertices) places vertices from the untruncated position: edges move 1 to 2 pixels at 8x against off, no cracks open
between polygons, two runs on are identical. It is its own row because perspective textures need native depth and
steady vertices do not.

Since 2026-12-31 both, with native depth, are one psxport setting: "Steady 3D" (`steady_3d`, psxport plan 0341).
