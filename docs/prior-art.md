Moved to each title's decomp fork: `external/open-spyro/docs/prior-art.md` (Spyro 1), `external/spyro-2/docs/prior-art.md` (Spyro 2), `external/spyro-3/docs/prior-art.md` (Spyro 3).

## OpenPete

`tyscorp/openpete` (MIT, opened 2026-11-20, v0.5.1 on 2026-12-15) is a native PC port of Spyro
1/2/3: the MIPS code statically recompiled to C at build time, with a Vulkan renderer that draws
from gameplay state. Not the route here (the original binary runs on psxport's executor), but its
renderer, presentation and menus are MIT prior art for this repository, copyable with attribution.
