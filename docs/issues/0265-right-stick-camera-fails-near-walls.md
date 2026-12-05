---
id: 0265
title: Right-stick camera fails near walls
status: open
created: 2026-12-05
updated: 2026-12-05
---
# 0265 — Right-stick camera fails near walls

User, 2026-12-03, Fedora (feedback report `20261203-201247-rs-camera-not-working-when-too-close-to-walls`, Spyro the Dragon): "RS camera not working when too close to walls"

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-201247-rs-camera-not-working-when-too-close-to-walls` and the others named) hold the screenshot the user marked (`screen.png`),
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
