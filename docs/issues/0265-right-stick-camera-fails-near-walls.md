---
id: 0265
title: Right-stick camera fails near walls
status: resolved
created: 2026-12-05
updated: 2026-12-15
---
# 0265 — Right-stick camera fails near walls

User, 2026-12-03, Fedora (feedback report `20261203-201247`, Spyro the Dragon): the right-stick camera fails close to walls

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201247` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Status: open (2026-12-05). Owner: `titles/spyro1/core/camera/native_camera.cpp:resolveCameraCollision`
(UpdateGameplayCamera 0x80034480).

## Reproduced
The report's `repro.pad` from boot on HEAD stops Spyro facing the same Artisans wall by the fountain
(`scratch/fan/rs_wall.py`, `rs2`). Stick held right: the yaw turns 32 a step until 3042, then stays there for 60
steps while `g_nCameraManualYawInput` still holds -0x400 and `g_nCameraStuckFrames` stays 0. Stick left orbits
the other way until the wall on that side (`rs4`). L2/R2 drive the same word and stop at the same place.

## Cause
The stick is accepted. `UpdateGameplayCamera` walks the eye toward the orbit point and slides the probe sphere
(radius 0x100) off the wall, and `UpdateCameraSpringForMode` re-seats the spring angles from where the eye ended,
so the eye can never pass the wall plane through Spyro. With Spyro about 100 units from the wall, less than the
sphere's radius, no distance gets the eye past it.

## Tried, reverted
Pulling the eye target in toward Spyro to the farthest point the sphere fits with line of sight (`rs3`) gained
about 6 degrees and made the distance pump on a 15-step cycle. Reverted.

## Proposed fix
While the stick turns the camera and the orbit is blocked at the wall plane, raise the elevation toward overhead
so the yaw keeps turning over Spyro instead of through the wall, and let the target bring it back down once the
stick is released.

## Transcripts (2026-12-05)

The transcripts show only the reproduction and the reverted attempt above; no fix has landed. Stays open.

## Elevation ruled out (2026-12-15)

The proposed fix above does not hold: at the report's place (`spyro-at 57668 44656 6503 2048` after
`warp ARTISANS/ARTISANS/start`), stick right stops the orbit at yaw 3027 with the eye 166 units past Spyro toward the
wall; holding the stick down as well raised the eye to 2217 units above Spyro (pitch 713) and it still could not cross.
The wall is taller than any seat the camera reaches, and a 0x100 probe sphere has no room between Spyro and it.

## Fix

Orbiting about Spyro and panning the view in place turn the picture the same way (UpdateCameraEulerAngles takes the
spring's yaw bias off the yaw). `UpdateGameplayCamera`'s override now reports, after its walk, the yaw the wall
withheld from the spring's eye (`noteOrbitShortfall`: commanded spring yaw against the re-derived yaw, only when the
walk hit something, line of sight is clear and the stick drives the manual yaw), and the stick input
(`camera_input.cpp`) lays that shortfall on the guest's spring yaw bias, so the view keeps turning at the orbit's rate
with the eye held at the wall. The pan stops where Spyro would leave the guest's own on-screen test (half its 0x200
screen less the 0x20 margin, at the projection distance; leaving it would count the camera stuck and refuse the manual
yaw) and short of the yaw-bias spring's snap threshold (0x180), so the guest's spring keeps it. Let go or turned back,
the pan returns with the yaw-bias row's own drive and damping; L2/R2 and the refusals take it back too.

## Proof

Same place, HEAD, ires 0, fps60, 3840x2160 sink, unpaced (`scratch/reports-1215/wall4`, `wall/pan_sheet.png`):
stick right orbits 32 a step to yaw 3027, then the spring yaw bias goes -96, -352, -378 (the limit) over 24 steps while
the stuck count stays 0; the picture turns from the wall onto the field with Spyro still in frame. Released, the orbit
swings back behind him and the bias returns (-345 ... -136 over 48 steps). In open ground the bias stays 0.
