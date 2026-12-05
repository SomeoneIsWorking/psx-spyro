---
id: 0258
title: Real shadows
status: in-progress
created: 2026-12-02
updated: 2026-12-05
---
# 0258 — Real shadows

User, 2026-12-02 (Fedora): "Also want real shadows for Spyro and less wobbling for Spyro", after asking for sun, clouds
and real shadows in Tomba! 2 (psx-tomba plan 0069). Spyro 1, 2 and 3.

## Design

Under a setting (default off), each level's 3D geometry casts shadows from the level's light onto itself: Spyro, the
mobys, the terrain's hills and buildings shade the ground and walls, moving with them. It is the same psxport shadow
pass as psx-tomba plan 0069 (casters and receivers from the record's vertex places and view depth, a depth map from
the light, receivers shaded against it, replayed in-betweens included), switched on by the title with its light
direction.

- **The light.** Each level's direction comes from the guest: the light the level's moby shading uses where it has
  one, RE'd per title into the decomp's symbol map; a level without one is recorded and gets a direction from its sky.
- **Which draws.** Draw sites say what casts and receives; the skybox, HUD, sprites, particles and the guest's own
  blob shadow under Spyro and the mobys (hidden where a real shadow replaces it) do not cast.
- **Off screen.** Only what the guest draws this frame casts; where a missing caster shows, the plan records it.

## Proof

One level per title, on and off: shadows fall away from the light, follow Spyro and moving mobys across consecutive
presents, nothing else changes; off is unchanged. Cost against the off run (`perf-units`).
## Casters decided (2026-12-02)

Asked whether casters come from the geometry the camera already drew (cheap, but back faces and off-screen objects
are culled for the camera, so a shadow changes shape as the camera turns and an object just off screen casts nothing)
or from a second draw for the light, the user chose the second draw only ("B only", Fedora). So each present also
re-runs the title's draw section in the replay sandbox with the camera inputs set to a camera at the light, looking
along it at the field around the camera's view: the guest's own culls then keep what the light sees, and that run's
polygons, at their places and view depth from the light, are the shadow map's depth. Receivers look a pixel's view
position up in it through the two cameras. Casters are never taken from the camera's draw.

## Built: Spyro 1 (2026-12-02)

Setting `real_shadows` (Mods, "Real shadows", default off), shared by the three titles (`game/render/real_shadows`).

- **Light.** Spyro 1's one world light, `g_anWorldLightDirVec` {-0x9D5, -0x99A, -0xB20} (`InitLightVectorConstants`
  0x80058C7C), which the moby shading loads into the GTE light matrix; the sun lies the other way, about 39 degrees
  up. No level replaces it.
- **Aim** (`titles/spyro1/render/light_aim`). While playing, the light's eye sits on the light's line through Spyro,
  three times the camera's distance from him back. It writes the camera position and the builder's roll and pitch
  halfwords (yaw 0), and pushes the LOD table's near and far depths out by that distance plus the camera's, so what
  lay within them of the camera stays within them. The draw section keeps the replayed camera out of a light draw,
  and the portal fills and skies do not cast.
- **Scene entry.** The flatten (`ordering_table`) starts the frame's chain with the current scene and the camera the
  frame drew through (`sceneCamera`: the guest matrix turns (-y, -z, x) of a world offset >> 2).
- **Blobs.** The guest's drop shadow and moby blob shadows draw nothing while real shadows are on.
- **Framework.** True depth for casters and receivers (`GtePlace::nearer`, psxport `docs/presentation.md` Shadows):
  Spyro's draw sites sort his polygons near the eye, which left their depth at 0.

Seen at the Artisans start (16:9, 8x): Spyro and the fences cast long shadows away from the sun, the fences shade
their own far faces, Spyro's shadow climbs a fence beside him, and his blob is gone. The motion is even across
60 fps presents.

Still open:

- Ground behind the light's eye or outside the map's +-480x+-360 reach of the light's screen (far hills, the castle)
  takes no shadow.
- Spyro 2 and 3: their light direction is not found in the decomps yet; each needs it RE'd, then an aim and the
  flatten's scene entry.
