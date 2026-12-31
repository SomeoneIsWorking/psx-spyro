---
id: 0298
title: With real shadows on, breakable objects and gems show through walls and the ground
status: resolved
created: 2026-12-31
updated: 2026-12-31
---
# 0298 - With real shadows on, breakable objects and gems show through walls and the ground

RecompLauncher report 248215 (v0.5.0, Spyro 2, Windows 11, RTX 4080 SUPER). To look at in Spyro 1 and 3 as well.

## Cause

Not the shadows but the added grass, which the Reimagined preset turns on with them. What the game draws over a blade kept the blade's depth, and
the ground drawn after it then failed to cover it there (psxport issue 0340). So gems, breakable objects and parts of Spyro behind a hill or
a bank showed in the shape of the blades. Pairs with only the shadows switched showed no such thing in any of the three games.

## Fix

psxport 0340. Seen at the same saved moments with the old and the new build. The tip of Spyro's tail still shows through a bank with every
setting, Vanilla included: the original does the same.
