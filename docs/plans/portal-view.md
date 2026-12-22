---
id: portal-view
title: Portals show the level behind them
status: planned
created: 2026-12-22
updated: 2026-12-22
---
# Portals show the level behind them

User, 2026-12-18 (report `20261218-155543-…`, issue 0272): a later mod in which a portal's opening shows the level it
leads to, in place of the sky the game draws there. Spyro 1, 2 and 3. Not started; planned for after the shadow and
grass reports.

## Design to settle

- **Scene.** The opening needs the target level's terrain, textures and sky while the homeworld is loaded. They come
  from the player's own disc (`WAD.WAD`), decoded host-side and kept out of guest RAM and VRAM.
- **View.** The camera is carried from the portal in the homeworld to the level's arrival point, and the picture is
  clipped to the opening's outline (`Portals::outlineNear`). An in-between uses its own blended camera.
- **Distance.** Beyond the distance the game fades the opening to a flat colour, it keeps doing so.
- **Setting.** Off by default, one row under Mods.
