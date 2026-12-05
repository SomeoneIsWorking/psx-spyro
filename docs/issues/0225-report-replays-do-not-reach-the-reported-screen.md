---
id: 0225
title: Bug report replays do not reach the reported screen
status: wontfix
created: 2026-11-03
updated: 2026-12-05
---
# 0225 — Bug report replays do not reach the reported screen

Status: fixed for new reports (2026-11-03), except the pillarboxed first presents after a load (Remaining); the three 2026-10-31 reports stay unreproducible. Owner: the bug report capture and pad replay (psxport `docs/presentation.md` Bug report capture,
`pad_recording`).

## Observed
The three 2026-10-31 Spyro 1 reports (0222, 0223, 0224) were recorded on `089b610-dirty+psxport-bfc524e3-dirty`.
Replaying each `repro.pad` on a copy of its card, hidden, unpaced or at real speed, is deterministic (two runs give the
same shot) but does not reach the reported screen: `20261031-174318` ends near the Artisans fountain at 3009, not at the
Toasty portal; `20261031-174434` shows the fountain from the other side at 6413; `20261031-174745` stalls at segment 8.
Each report's `psx.png` is also a later frame than its `screen.png` (the camera differs), so the mark cannot be compared.
The C-12 report `20261031-180552` replays to its screen (psx-c12 issue 0010).

## Cause
Pad replay is deterministic on one build but not across builds: the owner-journal timeline of `20261031-174318`
matches the recording through field 2370 (end of the Nestor rescue), then Spyro's route diverges in gameplay. The
recording build (`089b610-dirty+bfc524e3-dirty`) cannot be rebuilt, so a pad recording alone cannot carry a report
to its screen (`psxport runtime/psx/debug/bug_report_session.cpp:BugReportSession::attachCaptures`).

## Fix
A report also saves the machine state at the reported field (`state.bin`) and its reproduction loads it
(`PSXPORT_LOAD_STATE`, shot at frame 30). Spyro 1's frame driver saves its native state (`spyro1.frame-driver`), and a
state carries the active code images (`images` section), so a fresh process dispatches the loaded WAD overlays.
Shown: replay to 3009, B report, load of its `state.bin` in a new process: the frame-30 shot matches the report's
`screen.png` (`scratch/depth/runs/state-r1c-load/sheet.png`).

## Remaining
- The first two presents after a load are pillarboxed: the wide canvas holds only the 4:3 device picture and
  black margins (`r0224` state, `scratch/depth3/runs/load43b` with `PSXPORT_DEBUG=recordcheck`, sheet
  `scratch/depth3/load43.png`). They are two different pictures: present 1 shows the buffer at 0,240 and present 2
  the one at 0,0, both drawn before the save; seq 2 is the first record drawn after the load (into 0,240) and present
  3 shows it at 16:9. Cause: no record of the pre-save frames survives the load, and
  `gp0_record_tap.cpp:Gp0RecordTap::onStateReplaced` marks the first record incomplete, so
  `record_rasterizer.cpp:RecordRasterizer::advance` resyncs from VRAM and `seedCanvas` clears every canvas's margins;
  only a record replayed after the load draws them. Proper fix (not done, 2026-11-10): the state carries the picture
  the presenter holds: VRAM before the oldest record in `FramePresenter`'s history, those records (raw
  `RecordEntry` arrays are trivially copyable; owner handles written as `kNoOwner`, since the ledger is run-local),
  and the tap's unsealed record with its sequence. The save is taken at an idle tap framing; the load restores the tap
  complete at that sequence, refills the presenter's history and has `RenderState::presentRecord` replay them over the
  saved VRAM before its first present. It spans the state file, the GPU tap, the presenter, the record present and
  the bug report capture, which arms the VRAM copy (a copy every frame would be wasted work). Holding presents until
  a record drawn after the load is shown is not a fix: the rasterizer advances only on presents, so the held records
  would still resync and clear the margins. Seq 3's recordcheck also reports 83,196 pixels where record and device
  differ, which is not traced.

## Fixed since
- `psx.png` and `screen.png` are one frame: `BugReportSession::presented` shoots the first whole present of the sequence
  `frameSealed` captured (from `DisplayPresenter::showScheduled`), and a report with none in 4 fields says so instead of
  attaching a mismatched `psx.png` (`scratch/depth3/r0224-sheet.png`).
- `spyro-at x y z heading` sets Spyro's heading (target and current words at +0xCC and +0x11C), and `where` prints the
  position and heading. The +0x0C bytes it printed before are his body rotation, which the camera does not follow.

## Transcripts (2026-12-05)

On 2026-11-12 the user said of the old issue list: the old issues were stale and probably already fixed, so the list was to be cleared and new bugs would arrive through the bug report tool; that pass deleted the open issues created before 2026-11-11 (951a269d) but missed this one, whose status line then read "fixed for new reports". Report states load (the fix above); what is left, the two pillarboxed presents after a load, was found by an agent run and no user report names it. Closed under that instruction.
