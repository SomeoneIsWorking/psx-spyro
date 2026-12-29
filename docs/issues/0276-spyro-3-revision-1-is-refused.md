---
id: "0276"
title: Revision 1 of Spyro 3 is refused
status: open
symptom: a player's Spyro - Year of the Dragon (USA) (Rev 1) disc is not accepted
state_items: []
tags: [discs]
created: 2026-12-22
updated: 2026-12-29
---

A player asked for this disc on Quiver (2026-12-22).

Asked for again on Quiver, and the user promised support for the European 1.1 disc to a player on YouTube (2026-12-29). The user has the USA Rev 1 disc
now, and wants it supported. No European disc is at hand.

Compared on 2026-12-29 (USA first release against Rev 1): same serial, same executable size, another SHA-256
(`006363e485559dcd9a203fe71fe4267cb254d476ca59f04ee841048831ad969e`), entry `0x800594DC`. With addresses left out, 5551 of 5587 blocks of 16 words are the same
code, moved by 4 to 0xE0 bytes in about 20 steps; `WAD.WAD` is 133120 bytes larger. So the port's code can stay and needs a second table of
addresses, for the executable and each overlay, made by matching the two images, not by hand.

Next: list every address the port and its declarations use, match them with the Rev 1 images, look at the 36 blocks that changed, and select the
table by the executable's hash at boot.

The refusal gave only a serial and byte counts, which name the same serial for both discs. It now says the disc is another
revision and which one is needed (`disc_name` in `titles/spyro3/executable.json`, psxport 0260), from the next release.
