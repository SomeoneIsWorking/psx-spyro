---
id: 0258
title: Right-stick camera quality
status: resolved
created: 2026-12-02
updated: 2026-12-15
---
# 0258 — Right-stick camera quality

User, 2026-12-02 (device not named): Spyro's stick camera is not good.

Expected: the right-stick camera (G007) handles well in play. The user gave no detail yet; reproduce it in play and
name what is wrong.

## Transcripts (2026-12-05)

The transcripts hold only the user's 2026-12-02 report and the plan to work it after Tomba 2; no camera change for it has landed. Stays open.

## Looked at in play (2026-12-15)

Spyro 1, HEAD, Artisans (`scratch/reports-1215/wall2`, `wall4`): full right stick turns the orbit 32 angle units a step
(the shoulder's rate, about 84 degrees a second) both ways in open ground; stick y raises and lowers the eye. The one
concrete failure the user named since, the camera stopping dead at walls (0265), is fixed (ad2883dd: the view pans
where the wall stops the orbit). Released, the camera swings back behind Spyro: that is the game's Active camera, which
does the same after L2/R2; its Passive option holds the camera. Without more from the user, nothing else here reads as
a defect; stays open for the user to say what still handles badly.

## Decided and fixed (2026-12-15)

The user asked for the behaviour a modern 3D platformer has. Released, the stick camera now holds where it was
left: no swing back while Spyro stands, however long. Once Spyro moves and the stick has rested for the
`right_stick_camera_hold_ms` grace (1500 ms, through the config owner), the game's own follow eases it back behind
him at its own rate. L2/R2, the game's refusals (S1 lock-on and stuck camera, S2/S3 lock-on poll refusal and the
line-of-sight escape at camera+0x134) and its scripted cameras drop the hold at once. The wall pan from 0265 stays.

The hold is one owner, `spyro::StickHold` (`game/core/stick_camera.*`, on the `Session`), gated where each title's
follow computes its pull:

- Spyro 1: AdvanceCameraSpringStep's yaw error is `TargetYaw - SpringYaw`. The target load 0x80034198 sets the
  target yaw to the spring's while the hold is on. Active's MOVE FollowBehind also re-seats the spring every tick
  on last tick's eye seen from Spyro's new place, which trails the camera behind him; with the stick at rest the
  hold keeps the yaw the eye ended on (read after the walk 0x80034480). Moving is a camera mode other than stand
  and the Passive option's hold and settle.
- Spyro 2 and 3: the shoulder poll's release (rotating state 1 to 3) already sends a standing Spyro into the
  game's own hold, mode 6, but a moving one (mode 1) pulls back at once, and so does mode 0 after mode 6 times out.
  The error computation (S2 0x8001DB58, S3 0x8001241C) leaves a zero azimuth error (camera+0xB8) while the hold is
  on. Moving is camera mode 1, the mode Spyro's moving states pick.

Shown on HEAD, `ires=0`, `fps60=1`, sink 3840x2160, unpaced (`scratch/rscam-hold/`; Artisans start, Glimmer and
Sunny Villa via `warp`, the stick and left stick through `gamepad axis`; numbers are camera yaw words per logic
frame):

- Release and stand 160 frames: Spyro 1 Active 0x106 throughout (main swings 0x131 to 0x400 behind Spyro), Spyro 2
  0x11D, Spyro 3 0xFECD.
- Release while walking: the yaw holds 36 logic frames, then eases back as the follow's target leads it: Spyro 1
  0x8DF over frames 378-414, Spyro 2 0xFD60 over 380-416 (then 3 units a frame), Spyro 3 0xFBF8 over 250-286.
- L2 turns the camera at once after a hold in all three. After L2, each title's own camera behaviour returns (Spyro 1
  Active swings behind Spyro, Spyro 2/3 mode 6).
- Two runs of the build give identical logs per title, and with `right_stick_camera=0` the logs match main's.
