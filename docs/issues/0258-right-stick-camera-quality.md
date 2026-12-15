---
id: 0258
title: Right-stick camera quality
status: open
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
