---
id: 0281
title: A level's own HUD stands at its 4:3 place in widescreen
status: resolved
symptom: "At 16:9 a level's own counters, clock, boss health and level map stand a quarter in from the sides, while the gem and orb or egg counters are at the sides"
state_items: S030,S031,S032
tags: spyro1,spyro2,spyro3,widescreen,hud
created: 2026-12-23
updated: 2026-12-23
---

# 0281 — A level's own HUD stands at its 4:3 place in widescreen

Found for psxport plan 0270. The counters every level shows were at the sides already. What a level adds was not.

## Cause

- Spyro 1: a flight queues none of the usual counter records. Its clock and target icons are moby records of the level
  (open-spyro `ACTOR_TYPE_FLIGHT_HUD`), which the sprite queue took for centred ones. The other way round, the flight's
  result table borrows counter records 0..3 for its rows' icons, and those went to the left edge, away from their rows.
- Spyro 2: the HUD pass `0x80053E78` ends by calling the level's own HUD through the pointer at `0x80067158`. That overlay
  code draws the "n/m" counters, the speedway clock and targets, the bosses' health and the level map, and only the gem
  and orb counters and the health meter were moved.
- Spyro 3: the HUD is eight widget slots from `0x80067248`. Only the gem, lives and egg slots were moved; the two at the
  middle and the two in the bottom corners were not, and the speedways' own drawers read their slot's x directly.

## Resolution (2026-12-23)

- Spyro 1, `hud_anchor::flightShift`: the clock to the right, the target icons and their finish slots to the left. The
  four icons' last flight to the centre loses the shift along with its phase, in-betweens included. The result table
  stays whole at the centre.
- Spyro 2, `hud_anchor::drawPass`: while the HUD pass runs, each drawer, box, sprite and self-linked packet of the
  level's HUD moves by the side its x lies at.
- Spyro 3, `hud_anchor::drawPass`: the pass runs with every slot's x moved to its side by the slot's own placement
  flags, and put back after.

Seen at 16:9 and 4:3 (fps60, 1920x1080) with the same distance to the edge in both: Spyro 1 Sunny Flight's clock, row and
slots; Spyro 2's counters, Glimmer's map, a "0/3" counter through its slide, Ocean Speedway, Crush, Gulp and Ripto; Spyro
3's counters, two speedway races, Buzz and a Sparx level's health bar. Elements were switched on over the debug channel
where play had not got there. Not seen: a speedway's target icons in flight (Spyro 2, 3), the other levels' counters.
