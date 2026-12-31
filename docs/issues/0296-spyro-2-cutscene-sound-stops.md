---
id: 0296
title: Spyro 2's full cutscenes lose their sound after a short time
status: resolved
created: 2026-12-31
updated: 2026-12-31
---
# 0296 - Spyro 2's full cutscenes lose their sound after a short time

RecompLauncher report 248215 (v0.5.0, Windows 11): the sound of full cutscenes stops after a short time. The scene is not named; the player's
log holds only the end of the session and nothing about the disc's sound.

## Cause

A scene plays from chunks of 120 fields, each with two seconds of sound for one half of a looped buffer of two (SPU 0x1010 and 0x7280, 0x6270 bytes
each). libspu sends 64-byte steps, so an upload carries 16 bytes of the chunk's other data over the first block of the other half. On a console the
drive's reading time kept the upload behind the voice. The port reads at once, so the upload came about 4 fields before the voice passed that block;
in Summer Forest's scene the bytes of the eleventh chunk hold an end flag, the voice stopped, and the game keyed it off for the rest of the scene.

## Fix

`titles/spyro2/core/scene_sound.*`: the scene player's read poll (0x80013690, called from 0x80074734) answers busy until field 20 of a chunk, about
where the drive had it. Shown on 2026-12-31: the scene's sound, silent from second 24 before, lasts to its end at second 103. Spyro 3's scenes have
no such buffer and kept their sound.
