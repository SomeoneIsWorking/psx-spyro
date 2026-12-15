---
id: 0260
title: Skips arrive late
status: resolved
created: 2026-12-02
updated: 2026-12-15
---
# 0260 — Skips arrive late

User, 2026-12-02 (device not named): Spyro's skippable sequences should skip earlier.

Expected: every sequence the port lets the player skip accepts the skip from its first frame, not after a delay.

## Status (2026-12-05)

Spyro 1's opening flyby and dragon approach take a press from their first frame (issues 0261, 0262, d7bbb8ad). The
other skippable sequences of Spyro 1, 2 and 3 have not been checked against this report.

## Transcripts (2026-12-05)

The transcripts show only the Spyro 1 flyby and dragon approach fixes recorded above, and no user word since the report. Stays open.

## Spyro 2 and 3 (2026-12-15)

Every skip the port offers in Spyro 2 and 3 was read for a delay (`game/core/counted_screen_skip.*`, `logo_hold.*`,
both titles' `boot_facts.h`). The logos, loading pictures, level load hold, level fade-in, Exit Level fade and portal
flight take a press on their first update. Two did not: the portal sky and the sky under the level's name (S2
FUN_80071BD4 sub-states 2 and 3, S3's portal overlay sub-states 3 and 4) held a press until their eight-update fade-in
ended, then ran the eight-update fade-out, about half a second after the press.

Cause, from S2 0x80072704 and 0x80072898: after each update's increment the fade word is `(8 - count) * 32` while
the count is under 9 and `(count - 0x84) * 32` (portal sky) or `(count - 0x70) * 32` (level-name sky) at the end,
which leaves at 0x8C or 0x78. The fade-out is the fade-in mirrored before the leaving count.

Fix: a press during the fade-in moves the count to `leaving count - count`, so the next update fades out from the level
the fade-in reached; the updates dropped are even, so the display buffer parity holds. At the end of the fade-in this
is the move the screen already made (8 -> 0x84).

Proof, Spyro 3, `warp "Sunrise Spring Home/Sunny Villa/portal"`, a tap at count 1 (`scratch/reports-1215/skipdrive.py`,
`s3portal`, `s3name2`): "the portal sky fading in: 2 -> 138", the screen leaves two updates later (sub-state 4 one step
after); "the level-name sky fading in: 2 -> 118", gameplay (state 0) at step 1258 against 1374 with no press
(`s3nopress`), and the level's own events follow at the same distance after it. Spyro 2 shares the code and the
fade layout; its portal sky plays only on a revisited level, which a warp from a fresh card does not reach.
