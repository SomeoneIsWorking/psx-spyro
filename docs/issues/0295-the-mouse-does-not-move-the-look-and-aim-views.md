---
id: "0295"
title: "The mouse does not move the look view or Agent 9's sniper view"
status: open
symptom: "with Look held, or in Agent 9's sniper view, only the direction keys move the view; the mouse does nothing"
state_items: []
tags: [input,mouse,camera,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Wish of 2026-12-30: wherever a game aims, the mouse moves the aim by its own counts, not as an imitated stick.

Read in the code, not tried in a run: the mouse reaches only the follow camera. In Spyro 2 and 3 `shoulderPoll` (`game/core/follow_camera.cpp`)
runs in camera modes 0, 1 and 6; in Spyro 1 `titles/spyro1/core/camera/camera_input.cpp` leaves out the free look by name. The views held with
Triangle (look around in all three, the aim in Spyro 2, the sniper view of Agent 9 in Spyro 3) still turn by the directions alone.

To do: find the angles each of these views turns by and add the mouse's steps to them within the game's own limits, as Vagrant Story's free look
does (`psx::input::MouseTurn`). Also see Agent 9's running and shooting, and what else in Spyro 3 aims.
