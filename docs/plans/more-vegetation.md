---
id: more-vegetation
title: More vegetation (G006)
status: in-progress
created: 2026-11-12
updated: 2026-12-16
---
# More vegetation (G006)

Denser grass, plants and flowers in Spyro 1, 2 and 3, grown where each level already grows them, drawn
by the host and never written into guest state.

## What the levels hold

Measured 2026-11-12 on RAM dumps of Spyro 2 and 3 at `warp 0/0/0`, `0/1/0` and `1/1/0`
(`scratch/veg/census.py`). It walks the near-sector table the S2/S3 terrain drawer walks (Spyro 2 table
`0x800673D4`, count `0x800673D8`, textures `0x800673F4`; Spyro 3 `0x8006D048`, `0x8006D04C`, `0x8006D068`) with
the layout of `game/render/terrain/guest_terrain_mesh.h` and `guest_terrain_polygon.h`:

- Ground vegetation is ordinary terrain: grass is a texture record on flat or sloped near faces. There
  are almost no plant cards. Two-sided faces are rare: Spyro 2 Summer Forest's texture 87 (173 faces,
  flat, on a semi-transparent page, most likely water) and Spyro 3's textures 32 (198 faces, flat), 97, 51
  and 52.
- None of Spyro 1's special-surface kinds (`external/spyro-1` `special_surfaces.c`: 0 normal, 1, 2 spiders,
  4 supercharge, 5 invisible wall, 6 portal, 7 electric) marks vegetation.
- Collision faces carry what placement must avoid (Spyro-Scope's format, GPL-3.0, read as evidence only:
  `scratch/s1load/TerrainCollision.bf.txt`, `TerrainRegion.bf.txt`): per-triangle flag byte, low 6 bits
  the special-surface index (0x3F none), high 2 bits the footstep sound (Spyro 2 `0x80034E0C` plays
  `table[0x80066F54 * 4 + (byte >> 6)]`); water is a triangle's z & 0x4000; walkable slope is below 0x17
  (Spyro 2 `0x80035E44`).

Not yet measured: Spyro 1's census (its decomp's `environment.h` structs replace the S2/S3 table walk),
and the scenery mobys that are plants (trees, bushes and flowers drawn as mobys in some levels).

## Design

1. **Which faces grow.** A title-owned, per-level data table names the ground texture records that are
   vegetation (grass, flower beds, leaf litter). A maintainer listing tool produces the candidate list
   from a level's texture records, each with a texture crop and its face count, and a reviewer marks the
   vegetation ones; the table is checked in. No runtime heuristic decides it.
2. **Where it may not grow.** At level load the host reads the collision faces under each grown face and
   drops it when it is water, carries a special surface, is steeper than the walkable slope, or lies on a
   path texture the table marks. Gameplay moby spawn points and their collision radius are cut out the
   same way.
3. **What grows.** Blades, tufts and flower heads built from the level's own textures: a tuft is a few
   crossed quads sampling the grown face's own texture record (its top rows read as blades against the
   ground's alpha), and flowers reuse the level's flower moby textures where the level has them. Placement
   is a hash of the face's guest address and a per-face index, so it is identical every run and every
   frame.
4. **How it draws.** Host-native, after the guest's terrain in the same ordering-table buckets as the
   face it stands on, through the existing terrain owner (`game/render/terrain/`), with the blended camera
   of the 60 fps in-betweens so it interpolates like the ground. Margin sectors drawn at widened aspects
   (S026, S027) grow it too. Density and draw distance come from the config owner.
5. **Switch.** A saved setting, off by default, forced off in the faithful mode and under oracle
   comparison. It writes no guest RAM, VRAM or GPU state the guest reads, and adds no collision.

## Steps

1. Spyro 1 census and the plant-moby inventory for all three titles (decomp names for Spyro 1, moby type
   ids and model counts for Spyro 2 and 3). **Partial:** the near-face census of all three step-2 levels is
   `tools/vegetation_listing.py`'s report (Spyro 1 Stone Hill: 40 textures, 6,659 near faces, lawn record
   40 alone 3,160; Spyro 2 Summer Forest: 87 textures, 8,160 faces; Spyro 3 Sunny Villa: 89 textures,
   5,791 faces). Spyro 1 reads `g_Environment` (`0x800785A8`: sectors +0, count +4, 16-byte detail
   texture records +0x18), names its texture by the polygon's links byte (+8) and packs height as
   `(word << 2) & 0xFFC`. The plant-moby inventory is not done.
2. The listing tool and the reviewed vegetation tables for one level per title (Spyro 1 Stone Hill,
   Spyro 2 Summer Forest, Spyro 3 Sunny Villa). **Done:** `tools/vegetation_listing.py <title> <ram>
   <vram> <out>` (inputs `dumpram`/`vramraw` at the level's warp) lists each record with its face count,
   flatness, two-sided and translucent faces, and cuts its full-bright 32x32 tile from VRAM into
   `tex_<n>.png` and `sheet.png`; the reviewed tables are `titles/<t>/render/vegetation_table.h`, each
   record with the crop judged.
3. Exclusion from collision and mobys, shown as a debug overlay on those levels. **Done:** placement
   drops a grown face that shares a corner with a path record of the table, or lies in a translucent
   sector. Each tuft then looks up the world collision triangle under it
   (`game/render/terrain/vegetation_ground.*`: the header's triangle count +0, surface count +4, packed
   triangles +0x10 in Spyro 1 / +0x14 in Spyro 2 and 3, surface bytes +0x18, unpacked as
   `UnpackWorldCollisionTri` 0x80017CB8 / 0x8001C214 / 0x8004F5DC do) and is dropped where none lies
   under it (not ground: Summer Forest's tree canopies share its lawn texture), on water (Spyro 2/3:
   the triangle's z word & 0x4000; Spyro 1: at or below `g_anLevelDeathPlaneZTable`), on a special
   surface (low six bits not 0x3F) or on a slope at or past 0x17. A tuft is also dropped while any of its
   blades could reach into a level object's cull sphere at placement: the object's radius is the one its
   drawer culls by (Spyro 2/3 the moby walk's mesh radius; Spyro 1 the list builder's first-frame radius,
   or the sprite queue's fixed sphere for a gem or other queued record), plus the blades' farthest
   reach. Radii are view units (world >> 2). `PSXPORT_DEBUG=vegetationmap` draws every tuft tinted by why
   it grows or not: green grown, white on no collision, yellow on a path, orange beside one, cyan
   translucent, blue water, magenta special, red steep, dark grey at an object.
4. Tuft geometry and the draw in the terrain buckets, judged unpaced at `ires=0`, `fps60=1`, 3840x2160,
   then the cost in `perf-units` (GPU work per present, CPU instructions per frame) against the run spread.
   **Drawn, cost too high:** a tuft is four GT3 blades cut from its face's own texture tile and shaded
   from its face's near colour, placed by a hash of the polygon record's address and index,
   projected host-side with the draw's camera (the replay's blended one in an in-between) and inserted
   after the last terrain packet of its depth bin through `psx::gpu::HostPackets::insertAfter` at the
   flatten. Guest RAM is byte-identical with the setting on and off at a fixed
   step on all three levels. Cost before the batching (2026-11-14): Summer Forest GPU draws/present p50 543 -> 1,967, Stone Hill
   823 -> 4,735; each blade cost about one record draw, because overlapping blades of the polygon depth
   order open a new depth group each. **Batched (2026-11-17):** every blade is one draw site and model
   (`kBladeSite`) marked `DepthOrder::Model`, so a bin's blades are one run whatever they overlap
   (about four draws per bin that holds blades), and each blade's shape is fixed at placement. Same
   warps and recipe on the Ally, two or more runs a side: Stone Hill (0/1/0, step 3000) draws p50
   767-823 -> 1,439, CPU present 145-155 -> 302 Minsn/frame; Summer Forest (0/0/0, step 1400) draws
   551 -> 1,663, CPU present 151 -> 239. The remaining CPU is in the framework: a profile of the on run
   against the off one puts the added samples in `RecordPlanner::Builder::addTriangle` (16%),
   `PlaceWeld::weld` and its sort of every sited vertex (14%), with the blade build itself at 9%.
   Cutting further needs blades the planner and the weld can take more cheaply (a framework change).
   **Cost cut (2026-12-09, Stone Hill `warp 0/1/0`, 2,500 steps, `perf-units`, 4,455 terrain draws, on and off in
   one build):** present phase total 283.6 G on / 176.7 G off before, 197.3 G on / 165.6 G off after (+19%); GPU
   draws p99 1,407 -> 879 (off 535), triangles p99 14.2 k -> 7.3 k. Where it went: (1) `FrameRecord`'s entry variant
   was 9,140 bytes because `SkyScene` (9 KB) was an alternative, so appending every primitive, blade or not, copied
   9 KB (memmove was 29-35% of cycles, off or on): `SkyScene` is now held by reference (`present::SkyEntry`, entry 336
   bytes), which also took the off run's present total 176.7 -> 165.6 G; (2) a blade wholly past the drawn window (the
   title's margins and rows) is never built, and a tuft whose bounding sphere is behind the near plane or past an edge
   builds none of its four; (3) tufts are kept in 1,024-unit cells, so a draw reads only the cells within reach;
   (4) blades are `DepthOrder::Object` in their own bin, linked after the bin's anchor farthest first through
   `HostPackets::insertTrianglesAfter` (screen-space triangles with their site; `GtePlace::placed` keeps `PlaceWeld`
   off them), so a bin's blades are one draw that paints over what the guest's ordering table drew before it (as
   `Model` they tested and marked and cost four draws a bin); each blade stays in its own bin; (5) beyond 0.4-0.5 of
   the reach a tuft's last two blades thin out. Blades per present 5,997 -> 2,310. Profile of on against off, share of
   the added cycles: record planner setup 16% (`addTriangle` 9%, `addPolygon` and `commit` 7%), GPU driver submission
   of the added draws 10%, memmove 7%, `Vegetation::draw` 4%. Extracting the planner's triangle setup would remove
   only the `addPolygon`/`commit` share, so it was not done. Placement runs once per level (one 425 Minsn present at
   the level's load).
   **On the GPU (2026-12-09):** the blades are static ground cover kept on the GPU (psxport
   `present::GroundCover`, `render::RecordCover`, `cover.vert`; presentation.md Ground cover). Placement builds the
   level's cover once: each tuft's four blades as triangles with world corners (the tip a rise from its base), its
   colour and texels, a texture group per (page, CLUT), grouped in 512-unit cells. Each terrain draw stores a
   `CoverView` (the draw's camera, so an in-between's replay draws with its blended one), sorts the cells within reach
   and on the window farthest first, and links one `CoverRun` after the anchor of each stretch of bins the cells' first
   base corners reach that share an anchor; `cover.vert` keeps a blade only in the run whose depths hold its first base
   corner (polygonBin of four times it, the guest terrain's), so each blade still draws in its own bin, as an Object.
   The two fades (`grown` to the reach for the first two blades, `thick` between 0.4 and 0.5 of it for the last two)
   run on the GPU from the anchor's distance. Stone Hill (`warp 0/1/0`, 2,500 steps, two runs a side, identical
   within a side): present phase 168.9 G on / 166.1 G off (+1.7%; 199.3 G before), replay 115.0 / 113.9 G, render
   thread 151.0 / 124.9 G (182.5 G before), GPU draws p99 1,167 / 535 (879 before: a run is one draw per plane it
   reaches), candidate triangles p99 393 k on the GPU. The CPU's work a present is the cells within reach and the
   runs; no blade is touched. Placement and the cover's one upload happen at the level's load.
   **Fewer draws (2026-12-09):** consecutive cover shapes draw as one, each shape's view and run read from a storage
   buffer instead of a uniform, and the terrain's depth-group marks are held across a cover draw instead of flushed
   before it (psxport presentation.md Ground cover). Stone Hill as above: render thread 141.5 G on / 125.2 G off
   (+13%; it was 151.1 G), GPU draws p99 855 / 535 (1,167 before), pipeline binds p99 855 / 527 (1,151 before); the
   pictures (Stone Hill presents 4500, 5001, 5502, 5803, 6001 and the run's end, Dark Hollow's end, two runs a side) and guest RAM are
   identical to before the change (`scratch/veg3/`). The rest is about two draws and two pipeline switches a cover
   draw while blades keep their bins (the terrain is a depth group, the cover an Object), each switch costing SDL's
   descriptor-set rewrite.
5. Tables for the remaining levels, then the setting in the menu. **Menu done; Spyro 1 tables done 2026-12-09** (State).

The setting is `more_vegetation` (saved, off by default, `enh_int`, so off in a comparison run);
`vegetation_density` (tufts per million square vertex units) and `vegetation_distance` (vertex units)
are its config knobs. Blade size is the image's `VegetationFacts::bladeHeight`.

## Lawn rework (2026-12-15, Spyro 1 first)

The user found the vegetation not what they hoped and pointed at the z3d-mods lawn as the model (z3d-mods
`docs/plans/3d-vegetation.md` "Lawn grass drawn by the host GPU", issue 0001): dense blades over every grass
ground, drawn by the host GPU in few grouped draws, swaying, and parting under the player's feet.

What carries over, and how Spyro's version differs from the table-driven one above:

- **Which ground is grass: from the level's data, not a list.** The reviewed `grows` tables go. Placement decides
  per terrain face: the face's full-bright texel tile is read from VRAM through the record's own page and CLUT
  (`textureOf` already names the record; `VegetationFacts::fullBright` its pair), its opaque texels' mean colour is
  multiplied by the face's own vertex colour (the terrain shades texel x colour / 128, so a white tile tinted
  green by vertex colours counts, as Stone Hill's near lawn does), and the face is lawn when that colour is green
  (green clearly above red and blue). Then the existing collision tests still apply: no collision under the tuft,
  water, special surface, steeper than the walkable slope and objects drop it, as before. The `paths` tables stay
  as exclusions only; a level without a table now grows lawn too. (Spyro 1's collision triangles carry no
  ground-type byte: its special-surface index marks only spiders, supercharge, invisible walls, portals and
  electricity, so the texture is the game's only record of what a ground is.)
- **Density.** z3d-mods puts a tuft of 80 blades per 1 to 400 square units around the eye with a level of detail
  by distance (450 units whole, 900 half, 1500 quarter). Spyro's: six blades a tuft (the first three shrink to
  nothing at the reach, the others thin out at 0.4-0.5 of it, as now), `vegetation_density` default raised
  from 48 to 400 tufts per million square vertex units (eight times the tufts, twelve times the blades) and the
  reach (`vegetation_distance`) cut from 0x1400 to 0xA00 so the candidates stay near a million a present. Cost is bounded because tufts are static GPU
  cover read by cell; the check is `PSXPORT_DEBUG=perf` GPU draws and triangles against the setting off.
- **Sway.** `cover.vert` offsets each blade's tip (a corner with a rise) sideways by two travelling waves over the
  lawn, scaled by the tip's height, phase from the display field the draw is made in (so in-betweens move with it).
  Amplitude and speed are config knobs.
- **Bending under Spyro.** Spyro's planted position is sampled per field into a trail of eight points, a point added
  when he has moved a blade height since the last, each fading out over about half a second. Each draw hands the
  GPU the trail (cover coordinates plus its strength): a tuft within a foot's radius leans away from the point by
  up to its blade's height and sinks by a third, by the strongest point, not the sum (z3d-mods issue 0001:
  summed overlap flattened a swath like a tank; too weak showed nothing).
- **Framework.** psxport `present::CoverView` gains `wind` and `feet`, `RecordCover::Draw` and `cover.vert` read
  them; only Spyro draws cover, so no other title is touched. Static cover and its single upload are unchanged.
- **Proof.** Stone Hill, ires 0, fps60, 3840x2160 unpaced: crops off and on; two frames a second apart for
  sway; Spyro standing in lawn after a walk for the trail; `perf` lines on against off.

### Built, Spyro 1 (2026-12-15)

Lawn is read from each face's own tile and vertex colour (`tileMean`, `lawnColour`); a level without a table grows
lawn; the grown census of Artisans Home is 50,828 tufts at density 240. The objects test is off for Spyro 1: the
cull spheres of its mobys (3,000 view units for high decorations, 900-1,100 for props at ground level) swallowed the
whole start area, and a prop in the grass is no defect; since issue 0282 it is on for the checkpoint plates alone. Sway and bend are `cover.vert`'s (`CoverView::wind`, `bend`,
`feet`; `Vegetation::move` samples Spyro's position per display field).
Evidence (`scratch/shadows/`, Artisans Home through `warp Artisans/Stone Hill/portal`, ires 0, fps60, 3840x2160,
unpaced): `veg_off_s.png` and `veg_final_s.png` (off and on), `walk_crop.png` (Spyro walking toward the camera, two
frames 25 fields apart: blades lean away from his feet), `sway_on` against `sway_off` (the lawn region between two
fields 20 apart differs by 5.8 grey levels on and 0.0 off). Cost, `PSXPORT_DEBUG=perf`, `veg_off.log` against
`veg_final.log`: GPU draws p99 479 -> 679, candidate triangles p99 6.3k -> 1,589k, CPU present p50 unchanged
(23.6 Minsn), render thread p99 35.0 -> 38.3 Minsn. Spyro 2 and 3 get the lawn classifier and sway, no bend (no
player word in their facts yet) and keep their old object test.

**Cost cut (2026-12-15).** A run drew every cell whose far side lay within the largest cell's depth span of its
own, and a 512-unit cell spans about 18 of the 32-unit bins, so Stone Hill's start handed the GPU 541k candidate
blades for 30.6k in reach (17.7x). Cells are now 128 units (`kCellSize`), and each run lists only the cells whose
depths overlap its own (`viewCells_` per run; `vegetation` channel: triangles seen, candidates). Stone Hill: 61k
candidates, GPU triangles p99 598k to 67k; Summer Forest 351k to 281k; Spyro 3's Sunny Villa start has no lawn in
reach. CPU per present is unchanged (31 Minsn p50). The picture differs from 512-unit cells only in which of two
blades sharing a bin draws first (279 of 8.3M pixels), and is identical across runs (`scratch/fwcheck/vs_*`). The
level-load placement went from 2,491 to 1,595 Minsn at Stone Hill: the collision lookup's grid is 512 world units,
not 4096 (`vegetation_ground.cpp`), tufts are scattered into cells by their counts instead of stable-sorted, and the
cover is reserved. The rest was building the cover's 2M triangles (128 bytes each, 256 MB at Stone Hill), one
frame; under host load it once outran the 3 s watchdog (`scratch/fwcheck/vs_run_b/run.log`).

**Bounded load (2026-12-16).** The level's load no longer builds the cover. It reads the lawn faces (tile colour,
path and translucent status), files every tuft by cell as a (face half, index) entry (8 bytes; only its x and z are
worked out to file it), and keeps the collision grid and the objects it tests against. A draw builds the cells newly
within its reach (a cell's square, widened by the blades' spread, within `vegetation_distance` of the eye across the
ground) as one immutable piece of cover, and drops built cells more than two cells past the reach. A piece goes when
its last cell does. psxport's cover takes pieces: a `CoverView` names the pieces its cells come from, and
`RecordCover` uploads only pieces new to it, appending them, and lays out the plan's pieces again only when the buffer
is full (presentation.md Ground cover). A cell's triangles and their order are as before, so the picture is
unchanged. Placement also stopped settling all of VRAM once per texture record (`tileMean` reads one settled VRAM),
the collision lookup grid is a dense array instead of a hash map of vectors, and the object test rejects an object by
any one axis before its `hypot`. The `vegetation-place` and `vegetation-build` perf operations meter both.
Cost (`PSXPORT_DEBUG=perf`, ires 0, fps60, 3840x2160 unpaced, `warp` then a walk up and left; two runs a side,
identical within a side, `scratch/vegload/`): Spyro 1 Stone Hill (`warp 0/1/0`): load present 1,609 to 186 Minsn
(placement 129, first build of 1,381 cells and 56k triangles 34; 33 with the setting off), largest upload 250 MB to
9.9 MB, GPU draws and triangles per present unchanged, present p50 23.3 unchanged. Spyro 2 Summer Forest (`warp
0/0/0`, placed in a replay): frame max 1,977 to 457 Minsn (placement 98, builds 182 in the worst frame). Spyro 3 (`warp
0/1/0`, level 11): frame max 762 to 259 Minsn. The pictures at five points (arrival, three along the walk, standing
after it) are byte-identical to the build before, in every run of all three titles (`picture-sha256.txt`).

**Shadows and the player (2026-12-22).** With `real_shadows` on, the blades take shadows and cast them (issue 0270). The
tufts about Spyro are drawn again over him, so he stands in the lawn (issue 0271).

## Proof

On each step-2 level, reached through its warp: frames with the setting on and off showing tufts only on
the marked textures, none on paths, water or at gameplay objects; halfway motion in the in-betweens;
logic state identical with the setting on and off at a fixed frame.

## State (2026-12-09)

Evidence (`scratch/veg/shots/crop-0-0-0-on-off.png`, `crop-0-2-0-on-off.png`, Artisans Home and Dark Hollow, ires 0, fps60, sink 3840x2160): two runs a side give
identical pictures within a side, and guest RAM after 900 steps is sha256-identical on against off (and across the runs). Tomba 2 against a
build of the lane's base commits, two runs each, presents 300 and 500: identical. Tables were read from the placement census and the spawn
shots (`lv-sheet.png`); levels 33, 42-44 and 64 were not looked at away from their spawn.

GPU ground cover (`scratch/veg2/`: `0-1-0-offon.jpg`, `0-2-0-offon.jpg`, Stone Hill and Dark Hollow, off left, on right,
ires 0, fps60, sink 3840x2160, 900 steps): two runs a side give identical pictures within a side; guest RAM is
sha256-identical on against off and across runs (`ram-sha256.txt`). Tomba 2 against a build of the lane's base commits,
two runs each, presents 300 and 500: identical (`tomba/lane-small.jpg`).

Steps 3 and 4 are drawn; step 4's blades are GPU ground cover (cost in step 4). Step 5, Spyro 1: levels 10 (Artisans
Home), 11, 12, 13, 30, 32, 33, 34, 42, 43, 44, 50, 61 and 64 have tables. Reviewed with no grass to grow: Peace Keepers'
20-25 (desert, ice), Beast Makers' 40, 41 and 45 (cyan stone, and 45's textures read with a wrong palette in the listing),
Dream Weavers' 51-55 (mint-green cloud ground that could not be told from lawn on the crops: unreviewed), Gnasty's 60,
62 and 63 (metal; 63's olive texture 21 unreviewed). Not reached by `warp` in 800 steps, so not censused: 14 (Toasty),
16, 26, 36, 46, 56, 65 (boss and flight slots). Level 31's olive earth (texture 43) is not judged lawn. Spyro 2 and 3
have one level each and no further tables yet.

## State (2026-11-17, superseded)

Steps 3 and 4 are drawn and batched; step 4's remaining cost is in the framework's record planner and
place weld. Step 5: Spyro 1 has Stone Hill, Town Square, Magic Crafters and Dream Weavers (its near
lawn uses a vertex-tinted white texture also used off the lawn, so only the far lawn grows); Peace
Keepers' home is desert, Alpine Ridge and Beast Makers' census runs did not reach the level in time, and Tree Tops has
one plain grass texture (21) not yet seen in a frame. Spyro 2 and 3 have one level each. The setting
is the menu row "More vegetation" (`Runtime::titleIntSettings`).
