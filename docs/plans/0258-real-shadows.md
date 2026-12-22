---
id: 0258
title: Real shadows
status: in-progress
created: 2026-12-02
updated: 2026-12-16
---
# 0258 — Real shadows

User, 2026-12-02 (Fedora): real shadows and less wobble for Spyro, after asking for sun, clouds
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
or from a second draw for the light, the user chose the second draw only (the second draw only, Fedora). So each present also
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
- Per-level sun directions for Spyro 2 and 3 (below): each level casts from the one family sun.

## Built: Spyro 2 and 3 (2026-12-16)

- **Light.** Neither image loads a light: every write of the GTE light matrix (SCUS_944.25 `0x8004A91C`,
  `0x8004ACD0`, `0x8004B970`; SCUS_944.67 the same at `0x8002ECF0`, `0x8002F0F0`, `0x8002FDAC`) loads the camera
  matrix or a scratch matrix for an MVMVA, and their models and terrain carry baked colours. So both cast from
  Spyro 1's sun (`real_shadows::kLightVector`). A direction per level from its sky is not done.
- **Aim** (`game/render/engine_light_aim`, facts per title in `render_facts.h:kLight`). In the play handler's states
  (S2 0; S3 0 and 0xE), the light's eye stands on the sun's line through Spyro, `real_shadows_eye` camera distances
  back (`real_shadows::lightEye`, which Spyro 1's aim now uses as well). It writes the camera position and the three
  angle halfwords. The builder is Rx * Ry * Rz (`0x8001C2F8`'s two MulMatrix calls, `0x80059D6C` = a0 * a1), so the
  angles are no roll, pitch asin, yaw atan2. The aim runs the image's own builder in the sandbox and reads the
  projection back. The run log shows its view z row (2221, 2578, -2278)/4096 matching the axis (0.543, 0.629,
  -0.556) in both images. The far pass's draw distance (`0x80067400` / `0x8006D074`) is pushed out by the eye's
  distance.
- **Scene entry.** The shared flatten (`engine_render_overrides.h`) links the scene before a binned chain, seen
  through `real_shadows::sceneCamera` over the image's globals.
- **Out of the light draw.** The sky drawer and the HUD pass (`0x80053E78` / `0x80029E48`, whose gems go through
  the GTE).
- **Blobs.** Spyro's drop shadow (`0x800495E8` / `0x8002D9BC`) takes its own hidden exit, and the moby shadow
  drawer draws no squares while a scene is current. A frame the section declines clears the current scene.

Proof: hidden, unpaced, ires 0, fps60, a 3840x2160 sink (`scratch/shadows23/`). At Glimmer and Sunny Villa
(`warp 0/1/0`), Spyro, Sparx, the NPCs, the banners and pickaxes, the ledges and the arches cast onto the ground
and the walls. Spyro walks into the arch's shadow, and there are no ground triangles. Two on runs are
byte-identical. The off build matches the pre-change build. Cost (`PSXPORT_DEBUG=perf`, on against off, the p99s being the level): one more render pass a present;
triangles p99 7.7k to 11.3k (S2) and 9.3k to 12.3k (S3) a present; pixels, shaded and copy pixels unchanged. The
replay's CPU p99 goes from 38 to 103 (S2) and 42 to 92 (S3) Minsn a frame, the light draw being a second run of the
section. Spyro 1 with `real_shadows=1` at the Artisans start is byte-identical to the pre-change build after its aim
moved onto `real_shadows::lightEye`.

## Reports of 2026-12-18 (2026-12-22)

Spyro 1's terrain casts as placed static meshes, not from the light's draw, so shadows hold still and reach the whole level
(issue 0269); the added grass takes and casts shadows (0270); portal openings take none (0272). Spyro 2 and 3 still cast
their terrain from the light's draw.
