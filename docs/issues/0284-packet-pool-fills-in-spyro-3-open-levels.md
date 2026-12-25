---
id: 0284
title: The packet pool fills in Spyro 3's most open levels
status: resolved
symptom: "In widescreen an open view can lose terrain or objects"
state_items: S026, S027
tags: spyro1,spyro2,spyro3,widescreen,packets
created: 2026-12-25
updated: 2026-12-26
---

# 0284 — The packet pool fills in Spyro 3's most open levels

**Cause.** A draw buffer's packet pool is as large as a 4:3 view needs. The far terrain pass stops 0x3000 bytes before its end and the
near passes have no check. At 16:9, level 22 of Spyro 3 had 0x1734 bytes left and level 21 0x2BFC. No missing terrain was seen in
the pictures, only the lack of room.

**Fix.** The other draw buffer's pool, already drawn by the device, stands nearly empty. In Spyro 2 and 3 the terrain and the sky go to
whichever pool has more room (`RoomiestPool`); in Spyro 1 the terrain goes there. `HostPackets::takeOver` does not fit here: the draw
links into depth bins and only makes one chain of them at its end. The log channel `packetpool` prints what is left.

**Seen.** Every level of the three games at 16:9: at least 0x9168 bytes left in Spyro 1, 0x6A14 in Spyro 2 and 0x96B0 in Spyro 3 (level 22
now 0xDD08); the other pool keeps at least 0x3868. The pictures of levels 21 to 24 are as before.
