---
id: "0295"
title: "The mouse does not move the look view or Agent 9's sniper view"
status: resolved
symptom: "with Look held, or in Agent 9's sniper view, only the direction keys move the view; the mouse does nothing"
state_items: []
tags: [input,mouse,camera,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Wish of 2026-12-30: wherever a game aims, the mouse moves the aim by its own counts, not as an imitated stick.

Cause: the mouse reached only the follow camera, by name of its modes. The views held with Triangle and Agent 9's own turned by the directions alone.

Fix (2026-12-30): each view's own two angles take the mouse's steps, one count one 12-bit step at 100% sensitivity, within the game's own limits,
and the camera's angles move with them in the same tick. The right stick turns the same views at the left stick's speed.

- Spyro 1's free look (camera mode 0x80000009): `g_anCameraScriptStickIntegrator` 0x80076EAC, `turnFreeLook` in `camera_input.cpp`.
- Spyro 2 and 3's look and aim (camera mode 7, the aim its substates 3 and 4): camera+0x148 and +0x14C, `game/core/look_view.*`.
- Agent 9 (`titles/spyro3/core/agent9_aim.*`): the sniper view (mode 0x1F) by the same two words, all the way round; his body while L1 or R1
  strafes and in Fireworks Factory's walk from his eyes (mode 0x28). Without strafe he shoots where he runs, and the mouse turns the follow camera as before.

Seen, injected mouse: 100 to 300 counts turn each view by as many steps, right looks right, the mouse up looks up, 80 single counts at 25%
sensitivity turn it 20 (not tried in the Spyro 2 aim), and past a limit the first count back moves it. After the view the follow camera is where the game puts it and
takes the mouse as before. The Spyro 2 aim was entered by writing its substate. Agent 9's walk in Fireworks
Factory was only written as a camera mode in his Lab, where 100 counts turned his body 100; it was not played. Rev 1 of Spyro 3 turns the
same in the sniper view. Not tried: a real mouse.

Left: the cannons (Spyro 2 levels 33 and 34, Spyro 3 levels 21, 32 and 47) aim by the pad alone. Their yaw is an 8-bit angle at the
moby's +0x46, 16 times coarser than a count, and their elevation a word of 0 to 0x78, both added to from the pad helper (S2 0x8002B694, S3 0x800410F8).
In Dino Mines the game drives the sniper view's turn itself while the byte 0x80071A04 is set; the mouse leaves that as it is.
