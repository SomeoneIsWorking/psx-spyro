# Project state

Factual capability coverage for the Spyro trilogy's native/Lightrec execution and presentation.
Goal G001 is three products, so Spyro 2 and Spyro 3 carry their own rows here even though neither is
being implemented yet; a capability nobody has started is `missing`, not absent from the inventory.
Atomic work lives in
`docs/issues/`, ownership and placement in `docs/codemap.md`, and the ordered binary-evidence chain
in `docs/re-frontier.md`.

## Comparison baseline

The comparison baseline is the original USA PSX releases as run in a faithful emulator. The
repository also has a retired intermediate baseline: native-enhanced executables whose remaining
guest code was emitted offline as C. Evidence from that path remains valid only for the exact binary
behavior or native owner it observed; it does not prove that the native/Lightrec product exists.

The host picture differs from it on purpose: it is not dithered (issue 0200), and at 16:9 a screen fade covers the margins (issue 0199).

| ID | Capability / observable outcome | State | Dependencies | Goals |
|---|---|---|---|---|
| S001 | The verified Spyro 1 executable reaches stage 13's title overlay under the recorded native owners | partial | — | G001 |
| S002 | Stage-13 title modes 0 and 1 are presented | verified — on Record the guest's title overlay draws modes 0 and 1; fps60 replays the title screen (TSM_Demo's card runs a logic frame a field, S020); every title element is centred by its layout (open-spyro `spyro1.title-layout`), so 16:9 keeps them where 4:3 has them, unstretched, with the 3D scene in both margins (`scratch/title16/s002_crops.png`, 2026-11-14) | S001 | G003 |
| S003 | Stage-13 title mode 2 presents the three-slot save screen | partial — on Record the guest's overlay draws it; the 900-field mode-2 route has not been rerun on Record (it was verified on the deleted native owner) | S002 | G003 |
| S004 | Spyro 1 boot and gameplay advance under a title-owned frame/field scheduler | partial — `spyro1::FrameDriver` runs update `0x8003385C` and GamestateDraw `0x8001ED5C`, and `spyro1::FrameDraw` runs the draw to its return, fields following the guest clock and each `VSync(0)` taking the next, so the draw's own wait loop sets the cadence (issue 0217, closed); the boot logos run on `spyro1::BootSequence` | S001 | G002, G003 |
| S005 | Spyro 1 presents on the Record path | partial — `spyro1::Runtime` presents on Record: the device draws the guest's own ordering table in retail order, built by the retail routines and their native overrides with widened culls (terrain, actor lists and emitters, sprite queue, sky, portals, glows, particles, shadows; `titles/spyro1/render/`); there are no producers (removed 9041d072); `PSXPORT_DEBUG=recordcheck` compares each record with the device | S002, S004 | G003 |
| S006 | Spyro 2 has identity-derived executable facts and a title-local native boot owner through the pre-display boundary | verified — the retail boot prefix `0x80011E9C` runs through Lightrec into the title and gameplay; the 2026-11-12 runs (`scratch/unreached23`: warps to Glimmer, Gulp's Overlook and Ripto's Arena, the credits) exit 0 | — | G001 **MEASURED 2026-10-01 (commits a8781a3, 02a9514, 3bbaf41, 9a7bb73; issues 0159-0162): the title screen is PRESENTED.** Captures at steps 300..2400 (`PSXPORT_PRESENT_SHOT_AT`, headless): logo sign at 300 (555,363 of 691,200 pixels non-black), Spyro flies in at 600 (621,978), the "Spyro Ripto's Rage" logo with "press start" from step 900 (621,534; 621,363 at 2400). Blockers cleared: the frame driver ran one call per step (0162), negative VSync answered the HBlank timer instead of `[0x80066618]` (0160), retail CdControlF `0x80058994` waited out a 0x3C0-vblank deadline before each XA Setmode (0161), native CdInit removed (0159). Not compared pixel-for-pixel against the full-console oracle; fields-per-step is an assumption (2). |
| S007 | Spyro 1 accepts held digital input and moves the player after the New Game field handoff | partial | S004 | G001, G003 |
| S008 | psxport executes remaining Spyro guest code through a per-Core Lightrec runtime with bounded, accounted fallback | partial | — | G002, G004 |
| S009 | Spyro 1 reaches both stage-13 800/900 discriminators through Lightrec and native frame ownership | verified | S004, S008 | G001, G002 |
| S010 | The generated world-body include is replaced by resumable runtime guest execution | partial | S008, S009 | G002 |
| S011 | Representative Spyro 1 gameplay conforms on each released host through native/Lightrec execution | missing | S005, S007, S010 | G001, G002, G003, G004 |
| S012 | The frozen launcher builds and runs the native/Lightrec product without offline guest translation | partial | S008, S011 | G004 |
| S013 | Windows CI produces an installable release with matching-host runtime checks | missing | S008, S018 | G004 |
| S014 | macOS CI produces a runnable `.app` release with matching-architecture runtime checks | missing | S008, S018 | G004 |
| S015 | Linux CI produces a runnable AppImage release with package-install and runtime checks | missing | S008, S018 | G004 |
| S016 | Android CI produces an APK with ARM64 dynarec execution and authored touch controls | missing | S008, S018 | G004 |
| S017 | A WASM gameplay build is released through CI and deployed on GitHub Pages | missing | S008, S018 | G004 |
| S018 | Packaged first launch selects, validates and persists user-supplied game files without a terminal | missing | S001 | G004 |
| S019 | Widescreen renders additional horizontal scene coverage without stretching the original image: every horizontal cull or screen-rect limit the title owns is overridden natively so the margins show what the view would, with guest memory untouched | partial — on Record (2026-10-15) the canvas widens (`spyro::Runtime::guestWidescreenProjection`, 684x240 at 16:9); S1's terrain, moby list planes, moby emitters, sprite queue, sky, glows and particles cull on the widened window, leaving the seen and fade bytes, moby drawn byte +0x51, sector marks and sector animation as retail's 4:3 view writes them; its portal fill and the near sky's window span the presented width (issue 0211) | S005 | G003 |
| S030 | Spyro 1 widescreen anchors the UI: edge HUD elements sit at the widened edges, centred elements stay centred, nothing stretches | partial — the HUD icon and text records and the life-orb and egg quads take their edge class through `spyro::ui_anchor` (`spyro1::hud_anchor`); 16:9 captures show gems at the left edge, dragons centred, lives at the right edge. 2026-10-21 (B4, `warp 10` level entry, 684 vs 512 columns): gem digit 80..102 at both, dragon +86, lives 539..619 vs 367..447 (+172). A flight's clock and target icons too (issue 0281, 2026-12-23). The life orbs were not on screen in the capture; the transition fade covers the margins (issue 0199) | S019 | G003 |
| S020 | Spyro 1 presents interpolated 60fps | partial — every in-between of every GamestateDraw state replays GamestateDraw (`titles/spyro1/core/frame/draw_section.*`, tracks `draw_motion.*`): GS_Playing, the menus, GS_Dragon, the fairy, the balloonist, the cutscenes, the credits after their first stage, the title screen, the level transition and arrival camera (LevelTransition_Draw `0x8001A050` to its DrawSync `0x8001A334`; tally phase, tally gems and sky tilt tracked) and the exit glide (MenuTransition_Draw `0x8001C694` to `0x8001C96C`, its PutDrawEnv, LoadImage and DrawSync stepped over, the fog progress blended by `exit_fade.*` and the fog pass's DR_ENV clear fill rebuilt from it and relinked); TSM_Demo's card (StoryIntro_Draw `0x8001E6B8`) and the respawn and game-over draws (RespawnOrGameOver_Draw `0x8001CA38`, by RE, not measured) wait one VSync, so each field is a logic frame and they need no in-between (open-spyro `spyro1.story-intro-cadence`, `spyro1.held-draws`). SnapCameraToTarget `0x80034C84` no longer declares a cut: it seats a spring-stepped eye every GS_LevelTransition tick, which held the whole portal flight; the camera's cut is the reset `0x80034358`. Shown 2026-11-14 (`ires=0`, `fps60=1`, 3840x2160, hidden window; `scratch/s020held/`, routes `warp 0/1/2` (exit: pause, EXIT LEVEL, then the tally flight home) and `warp 0/1/0` from the hub (portal flight, arrival camera)): unpaced crops `s020_held_crops.png`, `u1t_banner.png` show Spyro's glide and wings, the clouds and the banner's rocking halfway in each in-between; the arrival camera's scene shift splits each tick into near-equal halves (`u9`); guest RAM and scratchpad identical with fps60 on and off at ticks in GS_ExitLevel, the tally flight, the arrival camera and after (`ram_*`, deleted after comparison); paced, load 1.5, a simulated 60.00 Hz display steps the moment 0.5 per vblank 408 of 409 times over the portal flight (one 59.82 Hz repeat), 117 of 120 over the exit glide (three at its load hold), 58 of 58 over the arrival camera, presents p50 16.72 ms (`display.txt`). Left: the exit glide's backdrop darkening steps a tick (issue 0253); the tally gems track is unexercised (the route collects no gems). Earlier paced judgement 2026-11-13: Stone Hill turning left after `warp 0/1/0`, 0.5 per vblank 180 of 181 times (`scratch/pace60/`) | S004, S005 | G003 |
| S021 | Touch-enabled releases provide an authored SVG control interface | missing | S018 | G004 |
| S022 | Spyro 1 streams its XA music through the shared CD/XA owner | partial — **MEASURED 2026-10-13 (issue 0182, psxport 0153-0155), player build in a mapped window with the user's pad:** the title stream decodes 238 of 238 sectors at -0.01% pitch (was 97, ~40% of the time audible), and the level music resumes at LBA 60000/60099 after the flyby skip (was LBA 0, silent). Still `partial`: not compared against the console, and the host queue holds ~200-290 ms of audio latency | S008 | G002 |
| S023 | Spyro 3 has identity-derived executable facts and a title-local native boot owner through the pre-display boundary | verified — the retail boot prefix `0x8002AB38` runs through Lightrec into the title and gameplay; the 2026-11-12 runs (warps to Sunrise Spring, Sunny Villa, Buzz's Dungeon and Sorceress' Lair, the credits) exit 0 | S008 | G001 **MEASURED 2026-10-01 (issues 0159, 0160, 0162): the title screen is PRESENTED.** Insomniac logo at step 300 (128,277 of 691,200 non-black), sign/egg/ninja at 600-900 (595,485-601,554), "Spyro Year of the Dragon" with "PRESS START" at 1200-1800 (621,849-622,011), then the attract demo "Entering Demo Mode" at 2400 (509,760). 0 `intr timeout`, 0 faults in 4500 fields after the native CdInit was removed so retail `CD_init` registers libcd's interrupt handler (0159). One "CD timeout ... CdlReset" from boot-time `CD_init` remains: the controller emulation does not answer the init reset. |
| S024 | Spyro 2 reaches representative gameplay through native/Lightrec execution | partial — `warp` reaches every level's start and portal arrival from the title or from gameplay (`titles/spyro2/core/warp.*`); levels, bosses and the credits run to their end and exit 0. No reference comparison of gameplay | S006, S008 | G001, G002 **MEASURED 2026-10-01 (commits a8781a3, 02a9514, 3bbaf41, 9a7bb73; issues 0159-0162): the title screen is PRESENTED.** Captures at steps 300..2400 (`PSXPORT_PRESENT_SHOT_AT`, headless): logo sign at 300 (555,363 of 691,200 pixels non-black), Spyro flies in at 600 (621,978), the "Spyro Ripto's Rage" logo with "press start" from step 900 (621,534; 621,363 at 2400). Blockers cleared: the frame driver ran one call per step (0162), negative VSync answered the HBlank timer instead of `[0x80066618]` (0160), retail CdControlF `0x80058994` waited out a 0x3C0-vblank deadline before each XA Setmode (0161), native CdInit removed (0159). Not compared pixel-for-pixel against the full-console oracle; fields-per-step is an assumption (2). |
| S025 | Spyro 3 reaches representative gameplay through native/Lightrec execution | partial — `warp` reaches every level's start from the title or from gameplay (`titles/spyro3/core/warp.*`); levels, bosses and the credits run to their end and exit 0. No reference comparison of gameplay | S008, S023 | G001, G002 **MEASURED 2026-10-01 (issues 0159, 0160, 0162): the title screen is PRESENTED.** Insomniac logo at step 300 (128,277 of 691,200 non-black), sign/egg/ninja at 600-900 (595,485-601,554), "Spyro Year of the Dragon" with "PRESS START" at 1200-1800 (621,849-622,011), then the attract demo "Entering Demo Mode" at 2400 (509,760). 0 `intr timeout`, 0 faults in 4500 fields after the native CdInit was removed so retail `CD_init` registers libcd's interrupt handler (0159). One "CD timeout ... CdlReset" from boot-time `CD_init` remains: the controller emulation does not answer the init reset. |
| S026 | Spyro 2 widescreen renders additional horizontal scene coverage without stretching: margin objects drawn from object memory past every title-owned horizontal cull, margin-only objects animated port-side, guest memory untouched | partial — psxport widens the guest-widened clip on BOTH ends (guestClipLeft/guestClipRight) and the full-display FillRect backdrop clear, so 16:9 shows 684x240 with the 4:3 picture centred and real scene in BOTH margins (right 90.0 %/143 colours, was 49.8 %/142 black; left 248 colours, was a 2-colour stale band). 4:3 byte-identical. `FUN_80043858` (the moby visibility walk) is native (`game/render/field/guest_moby_*`, 4074/4074 calls byte-identical to retail at 4:3) and widens its horizontal plane tests to the plan's projection width. The right 512..683 columns that were black on ~half of presented fields are fixed in psxport (the present-time margin base now covers only rows the guest did not draw in the displayed buffer; 24/24 consecutive 16:9 pshots full width). The terrain drawer `FUN_80023BB4` is native in full (`game/render/terrain/guest_terrain_*`, every pass, no guest hand-off; override differential 0 mismatches at 4:3 over the Glimmer routes and 60000 attract-demo fields, 12886 calls) with its per-vertex X outcodes on [-margin, 512+margin) at 16:9: the ground staircase at both edges is gone and terrain fills both margins in presented 16:9 Glimmer captures. `FUN_80046fd8`'s OFX/OFY 256/120 restore at `LAB_80047ea8` changes nothing visible (patched live to 342 and to 0: frames unchanged). The sky drawer `0x80029170` is native (`game/render/field/guest_sky_drawer.*`, override differential 34/34 at 4:3 on `warp 12`) and outcodes on the presented window, so the sky fills both margins (it left them the clear colour before, issue 0218). The sector classifier (`game/render/terrain/guest_terrain_classify.cpp:SectorClassifier::classify`) lists sectors on the presented slope; a margin-only sector keeps a zero visibility byte and its animation as retail's 4:3 view leaves them (the sector bytes come from the camera-cell table `FUN_80048D18`, which has no frustum). Measured 2026-11-12 (`scratch/sectorcull/`): 4:3 guest RAM byte-identical with and without the change on `warp 0/1/0` in both titles; at 16:9 and 21:9 every A/B byte is in the packet pools; over the 21:9 attract demos 20 of 47 shots gain margin terrain (holes and missing buildings filled) and 0 pixels change inside the 4:3 window. Margin mobys (2026-11-12, `scratch/marginmoby/`): after the guest's own moby draw in the field object pass, `game/render/field/guest_moby_drawer.cpp` runs a margin pass inside a nested `GuestRedraw` run: the walk lists only mobys in margin-only sectors (`margin_sectors.h`, listed whole, retail draws them nowhere) or wholly past the 4:3 window, the original drawer draws them and the native shadow drawer (`guest_moby_shadows.*`, override differential 922/922 S2 and 1285/1285 S3 sampled calls matching at 4:3) their shadows into the idle draw buffer's pool, and the run keeps only those packets, the OT bins and tails they link, and the far mark; cursor, class bytes and lists go back. Measured: 4:3 47/47 attract shots byte-identical to HEAD; 21:9 pass off vs on 0 pixels differ inside the 4:3 window over 47 shots and 22 shots gain margin objects (`sheet_margin_top6.png`: bubbles and fish in Spyro 2, the bat and birds in Spyro 3); guest RAM after `warp 0/1/0` differs by aspect outside the pools only in the pool cursor, flatten tail, pool-free statistic and a stack copy (HEAD also differed in class bytes); at 60 fps the Spyro 3 title bat's margin in-betweens sit at 0.36-0.58 of the way during flight and hold across its 2471 teleport. Shadows: 4:3 47/47 shots still byte-identical; at 21:9 margin mobys gain their shadows (`sheet_shadows_crops.png`) and one shot (`spyro3_3400`) changes 15 pixels inside the window, the 4-column tip of a margin shadow whose corners 1-3 lie left of x 0, which retail's reject drops whole at any aspect. Spyro 3's pause (`pause/sparx_crop.png`): with the chained pass Sparx is drawn in the right margin where the pass off leaves none, 0 pixels inside the window changed. Deferred mobys: the deferred drawer `0x80046FD8` is native (`guest_moby_deferred.*`, override differential at 4:3 6559/6559 S2 (1 incomparable) and 6173/6173 S3 calls matching); the guest's call keeps retail's selection with its inside flag and outcodes on the presented window, and the margin pass calls it again over the margin walk's deferred buffer for only the entries the presented half-angle adds. Measured: 4:3 47/47 attract shots byte-identical to HEAD; 21:9 margin call off vs on 0 pixels differ inside the 4:3 window and 10 of 47 shots gain far objects in the margins (`sheet_deferred_crops.png`: barrels, gems, vases); fps60 at 21:9 0 in-betweens refused. Not covered: a non-resident moby in a margin-only sector whose sphere touches the 4:3 cone is drawn by neither call; no straddling margin-only moby was found in 58 level starts and 47 attract shots, so that rule is unshown; margin mobys lose reach hysteresis (the retail walk resets their class); issue 0221's edge-moby class-2 promotion stays; margin terrain and the retail-listed shadows the widened reject now keeps still allocate from the guest pool, so the pool-room statistic can still differ by aspect near a full pool; the idle pool is dead only because psxport walks the DMA2 chain at DMA start. Remaining: margin-only objects animated port-side is unmeasured, and the terrain re-split pass (`80028504`) is not shown to have run on the measured routes. On the Record path (2026-10-08) the guest's centre and draw rectangle stay retail's and the canvas holds the margins: 684x240 with both margins filled. The walked position differed by aspect (2026-10-10: the widened moby walk's class byte and the widened terrain packets reached the guest's own drawers); the margin moby pass removed the class-byte half, and the margin terrain packets still allocate from the guest pool.. 2026-12-26: terrain and sky go to the emptier packet pool (issue 0284); every level scanned at 16:9 | S024 | G003 |
| S031 | Spyro 2 widescreen anchors the UI: edge HUD elements at the widened edges or safe area, centred elements centred, nothing stretches | verified — the drawer is `FUN_80053E78` emitting 2D quads/sprites through `FUN_800520CC` (gem counter `FUN_8005251C` x 0x28 left, orb counter x 0x198 right, meter `FUN_80052D84` right, lives `FUN_80052B88` centre); guest 2D is presented centred (+margin), so `titles/spyro2/render/hud_anchor.*` applies `ui_anchor::correction` (-86/0/+86 at 684) to the producers' x argument. Glimmer with Select (HUD on): 16:9 gem/digit at the left inset and orb/digit at the right inset matching 4:3, lives centred, unstretched, unclipped; 4:3 unchanged; override differential at 4:3 0 mismatches (counter 59/59, emitter 108/108). A level's own HUD (counters, map, speedway clock and targets, boss health) moves to its side too (issue 0281, 2026-12-23). Gap: the meter path was not shown on the measured route | S026 | G003 |
| S027 | Spyro 3 widescreen renders additional horizontal scene coverage without stretching: margin objects drawn from object memory past every title-owned horizontal cull, margin-only objects animated port-side, guest memory untouched | partial — the widening itself is measured and rendered: the shared owner latches Spyro 3's OWN measured sites (`SetGeomOffset` leaf `0x8005D35C`; sole CR26 publication `0x8005955C` writes the projection distance H and is deliberately not intercepted; four inline CR24/CR25 restatements at `0x80033EF8/0x80033EFC/0x80034B30/0x80034B38` carried by the per-field re-assertion), authored window 512x240 OFX 256 OFY 120 H `0x155`, and presents 684x240 at 16:9 with 86px of real scene in both margins and the player unchanged in size. Both horizontal culls are native and widen: moby walk `0x80030478` (811 insns) and terrain drawer `0x80022378` (5487 insns) with its sector-visibility leaf `0x8002D0D8`, outcodes on [-margin, 512+margin). Override differential at 4:3 over `tools/title_route.py --title spyro3`: 26/26 moby-walk calls and 26/26 terrain-drawer calls match retail, 0 mismatches, 0 incomparable; the projection leaf's single sampled call is INCOMPARABLE ("original path performed platform-service @0x8005D35C"). 4:3 unchanged. The sky drawer `0x8001C368`, the same instructions as Spyro 2's, is the same native owner (differential 29/29 at 4:3 on `warp 42`), so the sky fills both margins (issue 0218). The sector classifier (`game/render/terrain/guest_terrain_classify.cpp:SectorClassifier::classify`) lists sectors on the presented slope; a margin-only sector keeps a zero visibility byte and its animation as retail's 4:3 view leaves them (the sector bytes come from the camera-cell table `FUN_80048D18`, which has no frustum). Measured 2026-11-12 (`scratch/sectorcull/`): 4:3 guest RAM byte-identical with and without the change on `warp 0/1/0` in both titles; at 16:9 and 21:9 every A/B byte is in the packet pools; over the 21:9 attract demos 20 of 47 shots gain margin terrain (holes and missing buildings filled) and 0 pixels change inside the 4:3 window. Margin mobys (2026-11-12, `scratch/marginmoby/`): after the guest's own moby draw in the field object pass, `game/render/field/guest_moby_drawer.cpp` runs (Spyro 3's object pass `8001EC5C`, then its chained Sparx pass `8001E638` after the field pass's packets, `margin_packets.h`) a margin pass inside a nested `GuestRedraw` run: the walk lists only mobys in margin-only sectors (`margin_sectors.h`, listed whole, retail draws them nowhere) or wholly past the 4:3 window, the original drawer draws them and the native shadow drawer (`guest_moby_shadows.*`, override differential 922/922 S2 and 1285/1285 S3 sampled calls matching at 4:3) their shadows into the idle draw buffer's pool, and the run keeps only those packets, the OT bins and tails they link, and the far mark; cursor, class bytes and lists go back. Measured: 4:3 47/47 attract shots byte-identical to HEAD; 21:9 pass off vs on 0 pixels differ inside the 4:3 window over 47 shots and 22 shots gain margin objects (`sheet_margin_top6.png`: bubbles and fish in Spyro 2, the bat and birds in Spyro 3); guest RAM after `warp 0/1/0` differs by aspect outside the pools only in the pool cursor, flatten tail, pool-free statistic and a stack copy (HEAD also differed in class bytes); at 60 fps the Spyro 3 title bat's margin in-betweens sit at 0.36-0.58 of the way during flight and hold across its 2471 teleport. Shadows: 4:3 47/47 shots still byte-identical; at 21:9 margin mobys gain their shadows (`sheet_shadows_crops.png`) and one shot (`spyro3_3400`) changes 15 pixels inside the window, the 4-column tip of a margin shadow whose corners 1-3 lie left of x 0, which retail's reject drops whole at any aspect. Spyro 3's pause (`pause/sparx_crop.png`): with the chained pass Sparx is drawn in the right margin where the pass off leaves none, 0 pixels inside the window changed. Deferred mobys: the deferred drawer `0x80033C5C` is native (`guest_moby_deferred.*`, override differential at 4:3 6559/6559 S2 (1 incomparable) and 6173/6173 S3 calls matching); the guest's call keeps retail's selection with its inside flag and outcodes on the presented window, and the margin pass calls it again over the margin walk's deferred buffer for only the entries the presented half-angle adds. Measured: 4:3 47/47 attract shots byte-identical to HEAD; 21:9 margin call off vs on 0 pixels differ inside the 4:3 window and 10 of 47 shots gain far objects in the margins (`sheet_deferred_crops.png`: barrels, gems, vases); fps60 at 21:9 0 in-betweens refused. Not covered: a non-resident moby in a margin-only sector whose sphere touches the 4:3 cone is drawn by neither call; no straddling margin-only moby was found in 58 level starts and 47 attract shots, so that rule is unshown; margin mobys lose reach hysteresis (the retail walk resets their class); issue 0221's edge-moby class-2 promotion stays; margin terrain and the retail-listed shadows the widened reject now keeps still allocate from the guest pool, so the pool-room statistic can still differ by aspect near a full pool; the idle pool is dead only because psxport walks the DMA2 chain at DMA start. Remaining: margin-only objects animated port-side is unmeasured, and the terrain re-split pass is not shown to have run.. 2026-12-26: terrain and sky go to the emptier packet pool (issue 0284), and leaving a minigame area no longer ends the program (issue 0283); every level scanned at 16:9 | S025 | G003 |
| S032 | Spyro 3 widescreen anchors the UI: edge HUD elements at the widened edges or safe area, centred elements centred, nothing stretched | partial — pass `0x80029E48` (from `0x8001E460`, bit `0x20`) draws eight widget slots of 0x54 bytes from `0x80067248`, each through its own drawer at the slot's x; `spyro3::hud_anchor::drawPass` runs it with every slot's x moved to the side its placement byte (`+0x18`: 4 left, 8 right) names, so resident and level drawers and their slides move alike (issue 0281). 2026-12-23 at 16:9 and 4:3: the three counters, two speedway races, Buzz's and Sparx's health bars, same inset in both. Gap: the levels' other widgets and a speedway's icons in flight were not seen | S027 | G003 |
| S028 | Spyro 2 presents interpolated 60fps | partial — every in-between replays the draw body 0x800156FC (`game/core/draw_section.*`, `titles/spyro2/core/draw_section.*`, tracks `game/core/draw_motion.*`): gameplay, the conversations, the story, the boss arenas and the credits (letter track) move halfway, fps60 on and off reach identical logic state (`docs/plans/spyro23-replay.md`). The loading screen (state 5) is held. Paced judgement 2026-11-13 (`scratch/pace60/`): Glimmer turning left, 0.5 per vblank 180 of 181, one repeat, presents p50 16.75 ms p99 18.50 ms; a first run's single skip after a 24.8 ms present did not repeat (host load 6-10 from other agents); the diamond sign moves 31-44 px a present at 1080p, in-betweens about half of each frame (`u2_crops.png`) | S024 | G003 |
| S029 | Spyro 3 presents interpolated 60fps | partial — every in-between replays the draw body 0x8001E638 (`titles/spyro3/core/draw_section.*`, with the state 4 / 0xD second pass): gameplay, the story, the boss conversations with the letterbox slide and the credits (letter track) move halfway, fps60 on and off reach identical logic state (`docs/plans/spyro23-replay.md`). The loading screen (state 5) and state 3's buffer clears are held. Paced judgement 2026-11-13 (`scratch/pace60/`): Sunny Villa turning left, 0.5 per vblank 180 of 181, one repeat, presents p50 16.75 ms p99 18.75 ms, 5 missed in the run (host load 6-7); scene shift 7.1-9.7 px a present at 480 wide, in-betweens and real frames alike (`u3_crops.png`) | S025 | G003 |
| S036 | The zero-argument product opens on an in-window title selector whose panels run each game's own title screen, all there from the first frame after the first opening (psxport 0253); entries are enabled only for provisioned, authenticated executables; a title can return to the selector and another can start in the same process | partial — each panel is the title screen running, the selected one in colour (2026-12-23, first and later openings looked at on the Ally); before its first picture a panel shows the wordmark from its WAD.WAD. Verified headless on 2026-11-25 (`scratch/picker/s`, `sb`): `select left|right` changes widths and colour only, `pick spyro2` boots it to its title screen, `session return` comes back to the selector, and two runs give identical selector frames. Not run in a real window by an agent; a pad-driven pick of every title is unrecorded | — | G001 |
| S037 | Spyro 1/2/3 crop widescreen: the world fills the wide display as the 4:3 band, the HUD, text and menus stay whole at their 4:3 place, guest memory untouched | partial — psxport plan 0203 draws the band and the UI at their own scales; every title names its UI through the overlay pair's link and text layouts (`game/render/overlay_pair.*`, `game/render/packet_layers.*`), less each image's RE'd whole-screen draws; Spyro 1 also its screen-space sprite-queue chains, Spyro 2 its pause screen (state 4) whole. 2026-11-13 at 16:9 ires 8: guest RAM equal to the 4:3 run in all three; HUD and pause whole and steady across in-betweens. Not yet seen: a Spyro 2/3 conversation box | S019, S030 | G003 |
| S038 | Spyro 2/3 text and button prompts drawn from outline fonts at the internal resolution, in the bitmap font's place, colours and shadow; button cells in the glyphs of the pad in hand | partial — the two text layouts name their glyph packets (`game/render/packet_layers.*`) and `game/render/text_font.h` names the page's cells (Fredoka for letters, PromptFont for buttons and the star); psxport plan 0207 draws them. 2026-11-13 at ires 0, 3840x2160: Spyro 2 Summer Forest pause, Spyro 3 Sunrise Spring pause and Help sharp, shaded and shadowed, consecutive presents of the sliding pause panel both outlined. Not covered: the title screen's memory-card text, Spyro 3's Atlas book font and the HUD counters (other drawers). Button faces follow the pad: Xbox A green, B red, X blue, Y yellow; PlayStation the game's colours (Spyro 3 Help, 2026-11-13) | S037 | G003 |
| S033 | Spyro 1: load operations complete without loading-only waits or presentation; logos cancel through the recovered route | partial — M1 and M2 measured against the full-console reference (28/28 payload digests identical; 0 hand-off field differences at 4 terminals) and R6 decided; M4 measured: a level change from play shows the loading picture 19 logic frames (38 fields), all guest-owned: 8 in stage 3's music-fade gate and 11 at one `LoadLevel` stage per frame, no read waiting; the stages after the gate now run in one update while each call moves the load on (`level_transition_update.cpp`), 19 -> 10 frames, change to gameplay 40 -> 22 fields; a Start/Cross press ends the fade at its own target (issue 0249); a press ends the opening flyby before the guest's own tick-300 window (issue 0261) and walks the dragon rescue's fade-in, walk-up, release and crystal fade to their ends before the speech (issue 0262) | S008, S011 | G005 |
| S034 | Spyro 2: load operations complete without loading-only waits or presentation; logos cancel through the recovered route | partial — the loading screen's read poll no longer waits out drive time (stock read completions `ReadTiming::AtOnce`): Glimmer from state 5 to gameplay 522 -> 106 fields; Start/Cross ends each boot logo hold through its own test (`spyro::LogoHoldSkip`): paced boot 9.62 s -> 2.80 s, 576 -> 168 fields; its loading picture waits on no data: the count runs before the load, which is one synchronous update (issue 0248); its level pictures (kinds 0, 3, 5, 9, 13, 16, and 10, 14, 17 when their branch enters the level) end without a press and are never drawn, the autosave at 0xB kept: Glimmer from the title 1002 -> 977 fields, Gulp's Overlook after cutscene 8 2498 -> 2473, Ripto's Arena after cutscene 0xB 2271 -> 2246, the attract demo 1975 -> 1950, same landings (issue 0248); a Start/Cross press ends a story card's count, Glimmer arrival 4 frames sooner; it ends the level fade-in and load hold too, Glimmer arrival 10 frames sooner, the fade-out loop before a load (12 frames), the Exit Level fade (8), the portal flight (18) and the two skies after it (178) (issue 0250) | S008, S024 | G005 |
| S039 | Spyro 1/2/3 added grass on the terrain faces a level's table marks (G006) | partial — `game/render/terrain/terrain_vegetation.*`, `vegetation_ground.*`: the `more_vegetation` settings row; Spyro 1 tables for 14 levels (Artisans Home, Stone Hill, Dark Hollow, Town Square, Magic Crafters 30/32/33/34, Beast Makers 42/43/44, Dream Weavers 50, Gnasty's 61/64) and one each for Spyro 2 Summer Forest and Spyro 3 Sunny Villa; tufts drawn host-native in the terrain bins, moving with the in-betweens, guest RAM identical on and off; dropped where no collision lies under them, on water, special surfaces, steep collision, beside paths and where a blade could reach an object's cull sphere (debug channel `vegetationmap`). Blades are static ground cover on the GPU (psxport `GroundCover`, `cover.vert`), built once per level and projected there with each draw's camera, each still drawn in its own depth bin as an `Object`: Stone Hill present phase +1.7% on against off (+19% placing blades on the CPU, +60% before that), render thread +13% (+21% drawing each run alone, +47% before that), GPU draws p99 855 against 535 off (plan more-vegetation step 4); Spyro 1 levels not warpable or unreviewed are listed in the plan's State; the Spyro 2/3 levels and Spyro 2/3 beyond the first are missing | S005 | G006 |
| S035 | Spyro 3: load operations complete without loading-only waits or presentation; logos cancel through the recovered route | partial — stock reads are due at once and the loader's code checksum, which ran in drive time, is completed by `spyro3::installLoaderChecksum` (issue 0247): state 5 entry to gameplay 663 -> 131 fields; Start/Cross ends each boot logo hold through its own test: paced boot 11.31 s -> 4.43 s, 677 -> 265 fields; the loading screen's loader runs on in the same update while each call moves the load (`loader_checksum.cpp`), state 5 entry to gameplay 130 -> 104 fields (issue 0248); its level pictures (kinds 0-4) end without a press and are never drawn: Sunny Villa from the title 1072 -> 1046 fields (issue 0248); a Start/Cross press ends a story card's count, the new-game card 6-8 frames sooner (issue 0248); it ends the level fade-in too, 8 frames sooner, and the picture's fade-out loop, 8 more, the Exit Level fade (8), the portal flight (18) and the two skies after it (180) (issue 0250) | S008, S025 | G005 |
| S040 | Spyro 1/2/3 right-stick and mouse camera (G007) | verified — the stick's x drives each title's own L2/R2 input and its y the target elevation (plan 0252, `game/core/stick_camera.*`, `follow_camera.*`, `titles/spyro1/core/camera/camera_input.*`); where a wall stops Spyro 1's orbit the view pans (issue 0265); released, the camera holds until Spyro moves with the stick at rest for `right_stick_camera_hold_ms`, then the game's follow eases it back, and L2/R2, refusals and scripted cameras take over (issue 0258: holds shown in all three, two runs identical, setting off matches main, 2026-12-15). the mouse moves the same angles by its distance (injected motion in all three, 2026-12-23). Right looks right and up looks up for both, each axis with an invert setting, shown in all three (2026-12-23, psxport plan 0271). Not shown: a `.pad` recording does not carry the stick; a real mouse in a shown window | — | G007 |
| S041 | Spyro 1/2/3 title menu leads with a selected Continue that loads the newest save (G008) | verified 2026-12-16 in all three: the New Game / Load Game menu gets a selected Continue row under its options that loads the newest slot through the menu's own load (Spyro 1 and 2 stamp the slot each card write names in the file header; Spyro 3 reads the newest slot its saves record), and each verified save (Spyro 1/2 save menus, Spyro 2/3 loading-screen autosaves, Spyro 3 New Game) is kept as the newest of four CardAutosave copies (issue 0267). Spyro 3's options-overlay save (0x80077C94) is not kept: what loads that overlay is unknown | — | G008 |
| S042 | Spyro 1/2/3 speak of saves, not memory cards: no card check, card choice or create question from PRESS START to play, New Game takes an unused save, failures in words about the save (plan fewer-memory-card-screens) | verified 2026-12-23 in all three on a fresh card, a used one and one with every save taken; the failure screens shown by setting their screen | — | — |
| S043 | Spyro 1/2/3: the game's own Options (title and pause menu) opens one menu with the PC options and the game's settings, in the look of the game that runs (plan 0282) | verified 2026-12-24 in all three: opens and closes from both places, a changed volume reaches the guest and stays through a restart and a loaded save; not checked by ear, by touch or on Windows and macOS | — | — |
| S044 | Spyro 1/2/3 have controls of their own for keyboard and mouse, controller and touch, named by what the player does (plan 0283, docs/controls.md) | verified 2026-12-24 in all three: keys, mouse camera, triggers, the Controls page, and the touch layout with its stick, jump, latched charge and camera drag, all with injected input; not tried with a real mouse, on a phone or on Windows and macOS | — | — |
| S045 | Quick save and quick load, and a speed-up key, in Spyro 1/2/3 (psxport plan 0288) | verified 2026-12-24 in all three: a state saved in play loads after moving, from another level and after a fresh start, and goes on playing; title screens too, and Spyro 2 and 3's pause screens; on Spyro 1's pause, inventory and dragon screens saving is refused, since the sides of their grey picture are in no state (`spyro1::Runtime::quickSaveReady`); Speed Up runs 270 frames in the time of 90 | — | — |
| S046 | One way into the menus: Esc pauses, closes the pause menu and goes back a page; scenes and boot cards are skipped with Esc, Enter or Space; the port's menu opens from OPTIONS, with Game speed under Gameplay | verified: seen in all three games (psxport plan 0310, 2026-12-26) | — | G001 |
| S047 | Presets in the options of Spyro 1/2/3: Vanilla, Modern, Reimagined (More grass and Real shadows on), and Custom when options are mixed (psxport plan 0311) | partial: seen in Spyro 1 (2026-12-30), all three at one spot in Artisans; Spyro 2 and 3 not looked at; the user has not seen it yet | — | — |

## Current focus

Loading pictures (S033-S035), 2026-11-14: Spyro 2's and Spyro 3's level pictures end without a press and are never
drawn: the count-0 update runs (it waits out the music's stop the load needs), then the leaving update runs before a
draw. Warp to gameplay: Spyro 3 1072 -> 1046 fields, Spyro 2 1002 -> 977, same landings; Spyro 2's autosave at 0xB
kept. Spyro 1's arrival camera has no count to end on (issue 0250). A stock read's completion behind a `CdlPause`'s
responses is delivered since psxport issue 0204 (issue 0248).

All three titles present on the Record path, with 60 fps as psxport F-FPS60's replay of each title's
draw (`docs/features.md`; S020, S028, S029).

## Hosted verification and host gaps

Hosted CI is asset-free: one Linux Clang job builds `spyro_port`. It downloads no disc, executable or BIOS and claims no gameplay
evidence. macOS arm64, Windows x86_64 and Android arm64 runtime jobs are missing until platform
packaging provides real target builds and execution evidence.

## Capability details

### S001 — Spyro 1 boot to title

Evidence: the identity-verified `SCUS_942.28` shipping runtime reaches stage 13 and the resident
OV_5B800 title overlay on both reference and native render legs at framework pin `99a42aa3`. The
serialized reference record `scratch/logs/title-menu-reference-99a42aa3.log` contains 35
`[titleoracle] PASS` results, no `DIVERGES`, `REFUSED`, `STUCK`, or `FATAL`, and a clean
3,000-present cap. Supplemental native captures `present_50.ppm`, `present_150.ppm`, and
`present_250.ppm` show a coherent Universal logo, Insomniac mountain scene, and Spyro title scene,
with measured non-black coverage of 4.08%, 93.26%, and 93.33%. Issue 0085's retained exact command,
denominators, and result are the durable record; the gitignored run artifacts are supporting evidence,
not the sole verification basis.

Gap: the historical retained-renderer comparison above has not been repeated against the current
independent full-console oracle. Current native/Lightrec title and gameplay observations are recorded
in S009 and S011; complete boot/state parity remains unqualified.

### S002 — Title modes 0 and 1

On Record the guest's title overlay draws modes 0 and 1 itself; recordcheck at t=1 on the boot
route through the title screen to the attract demo reports `mismatched=0` (S005). The native title
owner (`0x8007CD38` sprite emitter recipes) was deleted on 2026-10-15.

Widescreen (2026-11-14, `scratch/title16/`): Titlescreen_Draw `0x8007CEE4` places every element through
Titlescreen_EmitSpriteQuad `0x8007CD38`, and each one (logo, PRESS START, the menu frame's halves, message and
option strips, save slots) is symmetric about x 256 or inside the frame (open-spyro `spyro1.title-layout`), so
each is centred and `ui_anchor` gives none a correction; guest 2D is presented centred. The scene behind is the
play drawers with widened culls. Hidden-window `pshot`s at 3840x2160, ires 0, 4:3 against 16:9 on the same steps
(flyby 450-1020, logo at rest 1050/1500, logo slide-out and frame slide-in 1524-1548 after Start at 1520, the card
menu 1560-1800): the 2D elements sit at the same place and size, the margins hold terrain, sky and mobys (no black
column beyond the guest's own border rows), and inside the 4:3 window only edges differ (3-4 %, the 684-column
picture's 0.2 % narrower scale). `s002_crops.png`: logo and PRESS START, logo slide-out, frame slide-in, Select
Memory Card.

### S003 — Title mode 2

On Record the guest draws the three-slot save screen. The 900-field forced-input mode-2 route was
verified on the deleted native owner and has not been rerun on Record. `[0x80078D7C] == 2` means a
paired actor only in title mode 3 and also names save-picker state 2.

Gap: rerun the mode-2 route on Record with recordcheck.

### S004 — Native frame and field ownership

Evidence: `spyro1::Runtime` creates one title-local `spyro1::FrameDriver`; `psx::host::TitleSession::boot`
returns and the framework shell calls one finite `stepFrame`. The driver owns the measured input-latch/update/frame-
step/render order; `spyro::FieldOwner` delivers a field each time the guest clock crosses one. Boot
`0x800127C0`/`0x8001286C` is recovered as a resumable sequence of its four eight-field fades, two
210-field holds, CD/state pump, and final display initialization. The adapter config declares
libetc VSync `0x8005DBC4` as the mandatory fatal trap; helper `0x8005DD0C` has no success override.
The retired product kept emitted boot bodies as A/B references. The native/Lightrec product must use
an independent emulator or separately built test oracle instead.

The real `SCUS_942.28` product path now supplies the runtime proof. Clang build
`scratch/build/agent-spyro` built, then
`scratch/logs/agent-spyro-wide-capture-600.stdout.log` exited 0 at an 800-field cap after the 436-field
boot and 182 native logic frames. The framework reported its frame-loop contract satisfied, all
three stage-13 native producer rows were exercised, and neither the guest-VSync trap nor the
one-presentation-fence assertion fired. Issue 0087 and C225 hold the exact causal sequence and
falsifier. The retained reference renderer `0x8001ED5C` still contains guest VSync and deliberately
fails fast until its diagnostic display tail is split; that separate diagnostic gap does not regain
product timing ownership.

The forced-input mode-2 path separately reached a guest render-suppressed update. The old cadence
predicate accepted that iteration without a field, contradicting the framework's exact one-fence
contract. The scheduler now delivers one visible host field with the previous picture; the ensuing
900-field native/wide/interpolated run reached 415 logic frames and satisfied the same contract.

Gap: independent oracle timing/device comparison and representative interactive gameplay cadence
remain unqualified beyond these bounded native frame observations.

### S005 — Spyro 1 presentation on the Record path

`spyro1::Runtime` presents on the Record path (`docs/features.md`, F-RENDER and F-FPS60):
`spyro1::FrameDriver` runs the retail update, `spyro1::FrameDraw` runs GamestateDraw `0x8001ED5C`
to its return with each `VSync(0)` of its tail delivered as a field, and the guest's own
PutDispEnv/PutDrawEnv/DrawOTag draw the frame on the device. `guestPictureIsNativeWidth` is true
until the boot logos are done.

Evidence: `PSXPORT_DEBUG=recordcheck` at 1x 4:3 over 3000 steps to the attract demo's gameplay: 2566
of 2566 checked records `mismatched=0`; the 24bpp boot logos are not record presents.

The guest facts recovered by the deleted native renderer are in
`docs/findings/spyro1-field-draw-families.md`.

### S006 — Spyro 2 measured boot boundary

Binary analysis of the exact manifest-matched `SCUS_944.25` executable identified 683 resident
function entries with no foreign-title or overlay assumptions. The retired dedicated `spyro2_port`
kept its emitted guest bodies separate from Spyro 1, proving the images cannot share address-derived
dispatch. `spyro2::Runtime` has no Spyro 1 compatibility state or hooks. The retired title-owned finite boot driver reproduced
the binary's persistent game-main and boot-prefix stack frames, calls constructors `0x80054834`
and first leaf `0x800548A4`, then enters a title-owned display-bootstrap state machine instead of
dispatching either the non-returning guest main or the retained bootstrap. That owner preserves the
exact nested stack/register state and non-timing effects around three measured field waits: two
direct calls from `0x80011BBC` and a third inside clear helper `0x8004C484`. DrawSync `0x800557E4`
and GPU timeout arm/check `0x80057880`/`0x800578B4` are title-owned synchronous overrides; none
spends a display field.
The Clang product and focused runtime, launcher, structure, provisioning, and executable-help gates
pass. An isolated real-executable run passed shared boot initialization, audited crt0 10/10, and
reached the title-owned `0x80011BBC` boundary with fatal VSync registration intact.

Live PID `3564943` presented all three finite fields, each captured and visually verified as the
expected uniform black clear picture. It completed display bootstrap, selected NTSC (59.817 Hz),
returned to `0x80011EB4`, and deliberately stopped at later binary-owned boot-prefix leaf
`0x80011B1C`; no guest VSync violation occurred.

Gap: The loader's module at
`0x80077374` is outside resident text; its source (LBA 570, 37 sectors), destination (`0x8006D264`) and
identity (SHA-256 of the landed bytes) are established and it is published as an image (issue 0156), so
the boot prefix returns and the retail per-frame loop runs into gameplay on the Record path;
widescreen and 60 fps are S026 and S028.

### S007 — Spyro 1 gameplay input

The retail movement routine already consumes held digital input. The authenticated `SCUS_942.28`
loads `[activePad + 4]` at `0x8003D4A0` and `0x8003D4BC`; this is the buffered held word.
The reference decomp declares `g_ActivePad` as the outer `Gamepad*`, where the same `+4` offset is
named `m_Released`. Treating that mistaken type name as buffered release-edge semantics introduced
a redundant native movement override. The guest selector at `0x80043FE4` instead selects the
24-byte buffered record at `0x800773BC + 24 * substep`. The override and its shift-only test are
removed; movement remains owned by the unchanged retail body through Lightrec.

`test_digital_input` is a local, asset-dependent production-boundary discriminator: it
authenticates the supplied executable, runs press/hold/release/idle states through the retail
function, and checks target speed/rotation, turn momentum, preserved ABI and nonzero JIT execution
with zero fallback. The operator's focused run passed all 4/4 cases: press and hold each executed 3 JIT
blocks / 40 instructions and produced speed 1536, rotation 992; release and idle each executed
3 blocks / 33 instructions and produced speed 0, rotation 592. Total execution was 12 JIT blocks
/ 146 instructions with zero interpreter fallback. This proves the isolated retail input-consumer
contract and preserved ABI, not representative gameplay conformance.

Historical idle-versus-Left replays changed player position after the New Game handoff, and jump,
charge, and flame reached the guest update. Those observations do not establish the false
release-edge explanation or complete current gameplay parity.

Gap: current interactive jump, charge, flame, and controller parity still need representative
gameplay comparison against the independent console oracle.

Live host input now reaches the pad: `Pad` takes its key state from KEY_DOWN/KEY_UP events instead
of SDL's keyboard-focus-gated state array, and every drain of the host queue feeds it (psxport
`d7a9fdfd`), so a real press ends Spyro 1's logo holds and reaches the guest pad packet.

### S008 — Runtime Lightrec execution

Implemented subset: the product enters authenticated crt0 through psxport's per-`Core`
`dispatchGuest` boundary. Image-aware native dispatch, scoped `callOriginal`, invalidation, and typed
exit contracts are present, the frozen PSXport/Lightrec backend is linked, and the synthetic framework
contract passes. The old generator/dispatcher/selector/product are absent.

Real-media evidence (2026-09-05, Linux x86_64, Clang, framework `eb5f23a8`): the authenticated
`SCUS_942.28` initially stopped at `0x80064F0C` after one cycle budget, with 43,550 executed JIT
blocks and zero fallback. The root entry point incorrectly treated a normal budget yield as fatal.
`GuestExecution::step` now preserves the initial return address and committed continuation across
budgets; it propagates every other exit without silently resuming it. Four synthetic production-path
scenarios cover an uninterrupted nested call, the same call over 125 yields, an unknown-image fault,
and a native frame exit. Both nested-call variants execute 1,002 JIT blocks / 4,008 instructions and
produce the same result with zero fallback; repeated terminal steps execute nothing.

A debugger observation at the next entry after 100 completed executor calls measured
844 translations, 3,090,158 executed blocks, 21,759,844 executed instructions, 258 host dispatches,
3,089,314 cache hits / 844 misses, zero executor faults, and zero fallback blocks/instructions.
The continuation was `0x8001647C`. The real disc opened; the 15-second headless/no-audio observation
reported CD synchronization timeouts and was externally bounded. This establishes continuation and
real-image JIT execution, not successful boot or CD correctness.

Current integration (2026-09-08): Spyro now composes its native boot, display-field, and scene
owners around bounded guest calls. The framework exposes stock CD command success separately from
blocking-control success and supplies the title disc key. The title WAD owner stages complete reads
before publication, refuses truncated input with a typed fault, derives image identity from SHA-256,
and relies on canonical guest writes for invalidation. Synthetic production tests cover short reads,
per-Core completion, changed-code execution, and missing-disc faults. These changes pass the recorded
stage-13 routes below; the prior CD timeout no longer describes the current frontier.

Gap: representative gameplay, independent-oracle state, and real-game WAD replacement/override
coverage remain unqualified. Synthetic changed-image tests do not prove every gameplay overlay.

Atomic work: issue 0101.

### S009 — Stage-13 dynamic discriminators

Evidence: the Linux x86_64 Clang product, using framework `f7d4baf5`, completes the 800-field idle title
route and the 900-field Start-input save-picker route through native field/scene owners. Guest VSync
remains the framework's mandatory fatal trap. Run caps now return from the complete product step
before ending, so the final presentation fence is checked and the Core is destroyed normally.

The idle run ended at 800 fields / 600 checked steps and fences, with 3,144,960 executed JIT
blocks / 20,096,897 instructions and zero faults/fallback.

The 16:9 save-picker observation ended at 900 delivered fields, 474 completed product steps and 474
presentation fences, with 1,485 translated blocks, 3,116,634 executed blocks / 20,245,455 instructions,
zero executor faults, and zero fallback blocks/instructions. It reached stage 13/mode 2/state 4.
The inspected presented image contains all three slots, menu/footer text, Spyro, and expanded
backdrop; native render width is 684 versus the 512-wide baseline. Interpolation was enabled;
this still image and menu run do not qualify smooth gameplay or all renderer arms.

Reproduce using `build/bin/spyro_port` with `PSXPORT_NOAUDIO=1`, `PSXPORT_SHOW_WINDOW=0`,
`PSXPORT_ASSET_DIR=external/psxport`, `PSXPORT_NATIVE_FRAMES=474` (fence steps; the 900-field run above), and
`PSXPORT_FORCE_BUTTONS=FFF7`. Use `PSXPORT_SETTINGS` pointing to an isolated file containing
`aspect=1`, `ires=1`, and `fps60=1`; `PSXPORT_ASPECT` is not a supported option.
`PSXPORT_PRESENT_SHOT_AT=450` captures the inspected menu. The idle discriminator uses
`PSXPORT_NATIVE_FRAMES=600` (fence steps; the 800-field run above) and no forced input. These observations establish wiring, not representative gameplay.

### S010 — Resumable world execution

Implemented subset: `game/core/world_body.inc`, its native transcription, and emitted-body calls are
gone. `WorldGuestExecution` resumes unchanged retail `RenderWorldChunks` at `0x800258F0` through the
scoped-original runtime boundary.

Gap: the Lightrec backend must execute that boundary and prove bounded host-service exits resume the
same guest CPU state. No body transcription or interpreter fallback may replace it.

### S011 — Representative gameplay conformance

Evidence: Spyro 1 reaches Artisans gameplay through native/Lightrec execution, accepts held input and
moves Spyro, with zero faults and no interpreter fallback; Spyro 2/3 reach moving, jumpable gameplay.
`VSync(-1)` reads `0x800749E0` (`psyq.s:2646-2649`). Guest facts recovered on the deleted native
renderer are in `docs/findings/spyro1-field-draw-families.md`.

Missing capability: a bounded interactive Spyro 1 route must reach at least the current gameplay
frontier with native and scoped-original dispatch, positive and controlled-negative WAD invalidation,
independent-oracle timing/memory/interrupt/device comparison, and the declared correctness/frame-time
budget on every released host architecture.

### S012 — Native/Lightrec launcher

Implemented subset: the frozen launcher authenticates the user's disc, provisions only the selected
PS-X EXE, builds the sole `spyro_port` native/Lightrec target under `build/player`, and launches Spyro
1 by default without offline guest translation or a pre-populated runtime cache. The native target
links the frozen PSXport/Lightrec backend, and its asset-free synthetic framework contract passes.

Gap: cold-path provisioning and packaged first-run setup remain unqualified. The native boot/title
routes are recorded in S009; representative gameplay and host qualification remain open.

### S013 — Windows release

Missing capability: a Windows build/package CI job, installable asset-free release, first-run file
selection, and synthetic execution/package checks on the supported Windows architecture. The
current hosted workflow performs Linux source-policy checks only. Real-title gameplay and
performance remain local qualification requirements.

### S014 — macOS application release

Missing capability: a macOS `.app` bundle and release CI, matching-architecture dynarec/ABI/cache
checks, first-run file selection, persistent user data, and local gameplay qualification. Apple
Silicon support requires an actual AArch64 backend and executable-memory/instruction-cache
qualification; interpreter fallback does not satisfy it.

### S015 — Linux AppImage release

Missing capability: an AppImage builder/release job and cold package-launch/install tests. The local
Clang executable and interactive observations are useful inputs, but do not qualify a relocatable
AppImage, its runtime dependencies, or no-terminal first-run selection.

### S016 — Android APK release

Missing capability: APK packaging/release CI, ARM64 runtime qualification, game-file selection,
authored multi-touch controls, and measured performance on named device classes. Build and emulator
mechanics belong in `shared/android-port`; Activity/SAF/lifecycle mechanics belong in Lucent. The
title owns identity, complete-install policy, touch meaning/layout, and composition. Desktop
measurements and compile-only CI do not establish Android gameplay support.

### S017 — WASM release and GitHub Pages deployment

Missing capability: a browser build using the same runtime guest-discovery/execution contract,
browser package tests, and a CI deployment to GitHub Pages. Browser dynamic execution must preserve
JIT-first semantics with bounded accounted fallback; a missing web backend cannot silently select
an interpreter product. Acceptance includes user-selected local game files, persistent browser
saves, controllable gameplay, audio/input correctness, and measured browser performance. No game
files may be embedded in the deployment.

### S018 — Packaged game-file setup

Missing capability: desktop/mobile native file pickers and browser file selection that authenticate
the complete supplied install, persist it in the OS/browser user-data location, support reselection,
and preserve a prior valid selection on every failure. The existing launcher authenticates and
provisions the disc through maintainer inputs; it does not provide packaged first-run UI. Shared
archive/SAF mechanisms must be consumed from their canonical owners rather than copied into Spyro.

### S019 — Additional widescreen scene coverage

Spyro 1 widens its canvas through `spyro::Runtime::guestWidescreenProjection`, with its projection leaves
`0x80062618`/`0x80062638` (684x240 at 16:9); the guest's centre and draw rectangle stay retail's.

The terrain's sector plane and face clip draw the widened window (native RenderWorldChunks), and
so do the moby list planes (BuildActorDrawList `0x8001F158`, `0x800208FC`) and the sprite queue
`0x80022A2C`, each a byte-exact native port.

The sky `0x8004EBA8`, glows `0x800580F4`/`0x800584C4`, particles `0x800573C8` and the moby
emitters `0x8001F798`/`0x80020F34` test x on the widened window too; a moby straddling the 16:9
edge keeps its polygons between the 4:3 and 16:9 edges. Widening must not write guest state: the particle seen byte and the sparkle
fade are written from retail's 4:3 window (`spyro1::kRetailBounds`), whatever the widened window
drew; a moby's drawn byte +0x51 and the sector marks
`0x800771C8` and sector animation follow retail's plane and sphere, since level code reads them.

The portal fill (screen triangles `0x8006CB8C`, corners moved onto the presented edges) and the near sky's outline
window use the presented bounds (`spyro::presentedBounds`), so a portal reaching into a margin fills it (issue 0211).

The flyby card ("THE ADVENTURE BEGINS/CONTINUES...", "IN THE WORLD OF DRAGONS...", "ENTERING DEMO MODE...":
GS_TitleScreen in TSM_Demo, drawn by `0x8001E6B8`) is a 4:3 composition: GamestateCutsceneTransition parks Spyro
just past the 4:3 edges between passes (ticks 80-120 at x `0x1400`, 200-240 at `0x2880`), so the widened view
showed him frozen in the margins. While the card draws Spyro on a widened canvas, `spyro1::FlybyCardPlacement`
scales his x offset from the card's camera (yaw `0x400`: world x is screen x) by the projection's widening for that
one GamestateDraw and restores retail's place after, so the 4:3 path spans the canvas: every place past a 4:3 edge
lands past the widened edge and the passes enter and leave at it (`scratch/advcont/before_after.png`).

### S020 — Spyro 1 60 fps

`spyro1::Runtime::interpolates()` is true; in-betweens are psxport F-FPS60's replay of GamestateDraw
`0x8001ED5C` (`titles/spyro1/core/frame/draw_section.*`). The section replays GS_Playing's drawers in
order (QueueMobys to the HUD) or the state's own draw to its device tail, then the bin flatten DrawOTag
submits. Tracks (`draw_motion.*`, `docs/plans/spyro1-motion-tracks.md`) carry the camera, mobys and their poses,
particles by the allocator's life, sparkles, the flame and the HUD rectangles; the dragon shrink, screen
fade and texture scroll have their own owners beside it, and cuts come from `draw_cuts.*`. `DrawSection::replays` names the replayed states.

TSM_Demo's card, StoryIntro_Draw `0x8001E6B8`, ends `DrawSync(0); VSync(0)` and DrawOTag with no
`VSync(-1) - last < 2` wait, and StoryIntro_Update `0x80032B08` moves its timer one a call (open-spyro
`spyro1.story-intro-cadence`), so it runs a logic frame a field and there is nothing between two to replay;
`replays` leaves it out for that reason. Measured 2026-11-14 (`scratch/title16/`, unpaced, ires 0, fps60, 3840x2160
sink, 16:9, hidden window): over fences 1992-2377 every present is `fields=1/1` with the logic count one higher
than the last, between the title's and the demo's `fields=2/2` with halfway in-betweens; 12 consecutive dumped
presents at 2200 and 2300 each move Spyro's flight and the glyphs' rock on, no present repeated
(`s020_card_crops.png`).

Gap: the states `replays` does not name are held.

### S021 — SVG touch-control interface

**Status: missing.** Touch-enabled releases require an authored SVG overlay, reachable multi-touch
layout, safe-area handling, input cancellation, and controller-aware hiding or configuration. Touch
controls must use the same title action policy as physical controllers. No integrated or qualified
Spyro touch overlay exists yet; Android runtime mechanics belong to Lucent and build/device mechanics
to shared/android-port.

Related goal: G004.

### S022 — Spyro 1 music (XA streaming)

**Status: partial.** Music now streams. Spyro's sound driver sets mode `0xC8` plus a file 1/channel 4
filter and issues `ReadS` **without** a `Setloc` — it scans forward and polls `GetlocL` — and the
shared XA streamer treated a foreign (other file/channel) EOF as the end of that open-ended stream,
which happened seventeen sectors in: `xa_sectors=0`, `xa_wr=0`, `xa_pulls=1` for 3,500 fields while
the sink received a slowly-varying constant on both channels. psxport `379eafea` skips a foreign EOF
instead (a bounded clip still ends at `end_lba`, and only our own channel's EOF ends an open-ended
stream). The same windowless 3,500-field capture now decodes 959 XA sectors with a real waveform
(zero crossings 900–2400/s, RMS 1750–4134). Still open: the sink carries a ≈+1430 DC bias even while
the SPU is disabled (the CD-audio source is ruled out — `CDC_GetCDAudioSample` writes zeros when
nothing is streaming — so it enters in the SPU mix or the sink conversion; it is inaudible on a
device but it is why "non-silent PCM" cannot be used as an audio test); the intro cutscene's music
has not been compared against the console's own PCM;
nothing has been verified through a real audio device (headless `PSXPORT_WAV` captures only).

**What that scan actually costs, measured 2026-09-19.** "Scans forward" is not a figure of speech and
it is not free. The port keeps a SECOND disc cursor: the data path tracks the head in `cd.sec_lba`
while the XA stream keeps its own `s_lba`, which starts at 0. On the `tools/drive.py gameplay` route
the stream started at LBA 0 and the scan reached LBA 53,874 — about 122 MB and 7,400 CHD hunk
decompressions — **inside a single 1/44100 s output sample**, because the pull loop re-enters
`xa_decode_next_sector` as soon as its 64-sector guard expires. That was the three-second stall
recorded as [issue 0115](issues/0115-the-first-gameplay-frame-stalls-three-seconds-in-cd-audio.md).

**Resolved 2026-09-19.** The open RE question — "no `Setloc` is logged before the read at all, so
where does the driver believe the head is?" — had a third answer neither hypothesis covered: libcd's
`CdControl` (`0x80063EAC`) consults a per-command table (`0x80074DAC`) and sends the Setloc ITSELF
for `0x03`, `ReadN`, `SeekL`, `SeekP` and `ReadS`. Spyro's sound driver at `0x800568D0` does
`CdIntToPos(lba, &loc); CdControl(CdlReadS, &loc, 0)` and needs no Setloc of its own. The framework
override that replaced `CdControl` read only the command byte, so the position was thrown away.
Fixed in psxport `892e9550`, which applies the position through one owner shared by the explicit and
implicit Setloc; the stream now starts at the traced LBA 113,448 and the scan is gone. The
second-cursor observation stands as a design note — pacing head advance at the guest's declared
drive speed is still worth doing — but it is no longer needed to end the stall.

Related goal: G002.

### S023-S029 — Spyro 2 and Spyro 3

Both titles run their retail boot prefix through Lightrec, reach gameplay from their own title
screens, widen to 16:9 and present on the Record path (rows S023-S029, S031, S032). Their 60 fps is
psxport F-FPS60's replay of the per-field draw body (`docs/features.md` F-FPS60 hop 2).

| | identity | entry | game main | libetc VSync | measured boundary |
|---|---|---|---|---|---|
| Spyro 2 | `SCUS_944.25` | `0x8005478C` | `0x80011ADC` | `0x80058EDC` | boot prefix returns after 43 steps / 133 fields, then the retail update/draw run 784 steps with 0 faults (issue 0156, S006/S024) |
| Spyro 3 | `SCUS_944.67` | `0x80059444` | `0x8001200C` | `0x8005956C` | boot prefix `0x8002AB38` returns after 336 steps / 546 fields (issue 0156); the main-loop draw's fault at `0x8001C4EC` is fixed (issue 0158) and gameplay is reached (S025) |

**A note on the `libetc VSync` column, because it is the one fact that is easy to state wrongly.**
The function-reach report lists `0x8005956C` among the addresses reached, and that is **not**
evidence the guest VSync body ran: `lightrec_executor.cpp`'s `blockBoundary` calls
`reach->observe(guestPc)` *before* it asks `classifyGuestHostDispatch`, so the recorder sees every
address the executor examined, including the ones it then handed to a native owner and refused to
translate. A reach entry is evidence of **dispatch**, not execution.

The measurement that does settle it is a store observer armed on all six store instructions inside
the VSync body, plus `0x80050620` as a control that is provably on this boot path: **6 of 6 VSync
stores recorded zero executions across 135,585,657 JIT instructions, while the control executed.**
One run, one instrument, both classes.

Related goals: G001, G002, G003.

### S030 — Spyro 1 widescreen UI anchoring

Gap: on Record the HUD is the guest's own and sits at its 4:3 columns. RasterizeSpritePrimQueue
`0x80022A2C` sets the GTE offset per HUD moby inline (`0x80022D2C`, `0x8002395C`), so there is no
leaf to override; anchoring needs the shaded-queue producer. The anchoring rule is
`spyro::ui_anchor`, as Spyro 2/3 use it; the HUD layout and classes are in
`docs/findings/spyro1-field-draw-families.md`.

### S033 — Spyro 1 loading removal

Missing, and now MEASURED rather than asserted. Censused statically in `docs/issues/0155`: 31 CD read
issuer sites (11 blocking, 20 streaming), no loading screen exists, and the port's CD overrides
already remove storage latency.

**M3 is done (2026-10-01, `docs/issues/0155` "M3 measured", instrument I058).** The `LoadLedger`
(a measurement tap fed by `cd_queue.cpp`; it was never
committed) records one entry per CD operation: issuer
site, guest PC, LBA, length, destination, the SHA-256 the image identity already computed, blocking
or streaming, `g_LoadStage` at issue and completion, the XA bit, and the field at issue and
completion. `tools/drive.py gameplay` to `GS_Playing`: **26 operations (7 blocking, 19 streaming),
0 pending, worst measured latency 2 fields, nothing over 2.** Per stage, `LoadLevel` issues one
read per stage and three stages in the same field; stage 12 issues no read, which is the census's
walk-in gate and the positive control that the tap is on CD reads. The 2 fields are the guest's own
per-field call cadence, not a host cost: the column is not ordered by byte size (524,288 bytes cost
0 fields once and 2 another time), which a byte-proportional host cost would be. The XA readiness
bit `[0x800774B4] & 0x40` was SET in 26 of 26 operations, so every load took the music-aware path
and it still cost at most 2 fields — but a constant reading cannot separate "always set" from "wrong
address", so R6 stays open with the named next step (a silent-music run must show it clear on some
operations). **(R6 is decided below, 2026-10-01: the bit IS clear in thousands of observations on
both cores, the instruction that clears it executed on the reference, and no read on this route was
issued while it was clear.)** Coverage is **20 of the 31 census sites, 11 unreached, 6 of the 20 unattributed by
site**: `$ra - 8` names a `jal` site only when the CALLER was guest code, and the port's native
`BootSequence::loadAssets` performs S02-S05 by dispatching the loader directly. The ledger reports an unfinished operation's latency as no latency at all rather than 0.

**M1 and M2 are measured against retail (2026-10-01, `docs/issues/0155` "M1 and M2 measured, R6
decided", `tools/load_compare.py`).** Both cores were driven over the
same route in one run (`tools/oracle_spyro1.py`'s policy: save picker → `GS_Playing` → settled play
→ the twelve gameplay segments; native 7,738 frames, console 8,778 fields, 15 checkpoints, every
decisive range MATCH), the port through its REPL with `PSXPORT_LOAD_LEDGER`, the reference through
the pinned full-console core with its bounded PC observer on the two CD loaders (2,546,226,609
instructions scanned, 30 matches, 0 dropped, 0 pairing errors).

**M1: 28 of 28 payload operations identical, every SHA-256 included.** The reference's leg is not
read from the port: its loader arguments come from the observer's registers and its payload digest
is computed from `WAD.WAD` (110,260,224 B, sha256 `7ba8961c3626bcec`). Six rows differ in the
tuple's **issuer-site column alone** with byte-identical payloads, and every one is the known `$ra-8`
case: four reads the port dispatches from its own boot owner (site `0xDEACFFF8`) are the reference's
**S02-S05**, and the PETE read the port attributes to `0x8002D4A4` is **S06 `0x8005B83C`** — which
independently confirms §2.1's size-based identification of those five host-dispatched reads.
Coverage: **23 of the census's 31 issuer sites exercised on at least one core** (the port alone
reaches 18 named sites plus 6 unattributed operations), **8 unreached and named** — S07, S08, S09,
S10, S11, A17, A18, A19, every one a route this comparison does not take. M1's negative is measured,
not asserted: with the archive truncated so four reads lose their sectors, those four are reported
UNEQUAL with the byte range named and the tool exits 1 (`--truncate-bytes`; the exactly-one-sector
form is in the selftest).

**M2: 0 hand-off field differences at all four terminals** (three LoadCutscene stage-10 and LoadLevel
leaving stage 13), with the clock deltas named separately (`g_LevelTicks` 231 vs 435 at the boot
cutscene, 0 vs 1 at the level exit). At the first terminal — the only point where no later read has
re-used any destination — **all 28 payload destination ranges are byte-identical in both cores' RAM**;
at the later terminals the ranges differ because both cores have consumed their own staging buffers
(32 of 33 differing ranges have both cores past the payload; in the one exception the PORT still
holds its payload and the reference has moved on), so that column is reported rather than judged
outside the first terminal, and the tool prints which is which.

**R6 is decided: the XA bit is not permanently set, and the 26/26 was a property of WHEN reads are
issued.** Polled every field, `[0x800774B4] & 0x40` is CLEAR in 2,232 of 7,738 port observations and
3,441 of 8,778 reference ones (values `0x00`, `0x10`, `0x40`, `0x100`, `0x200`); `tools/writers.py`
finds the six immediate-form writers of that word, of which **two store `0x100` — bit 6 CLEAR** —
and the observer caught `0x8002BF2C` executing **2 times** on the reference. Yet at a loader entry
the bit was set in 28 of 28 on the reference too (the observer carries the word in every record, so
that is sampled at the read itself): Spyro issues its reads when the gate is open, which is why the
latency is bounded at 2 fields. R6 therefore stays open only in the narrower form "a read issued
while the bit is clear also costs nothing", needing a route with a music command in flight.

**M4 measured (2026-11-12, `scratch/s1load/`, issue 0249).** `warp 0/0/0` then `warp 0/1/0` from play:
`GS_LevelTransition` shows the loading picture for 19 logic frames (38 fields). Stage 3 holds 8 of them on
`LoadLevel`'s music gate while stage 0's `KillSoundsAndMusic` fades the CD volume an eighth per update and then
pauses the drive; stages 4-13 take one call each, stage 5 two. `g_CdState.m_IsReading` clears the frame after
each read, so no read waits; each stage waited only for the next update's call. Since 2026-11-13
`func_8002DF9C` is native and calls `LoadLevel` again while its last call moved the load, stopping before
stage 12's camera wait: 19 -> 10 frames (issue 0249). The music fade stays (a press ends it); through the portal it runs inside the
flight and tally, which hold the finished load at stage 11, so it adds nothing (2026-11-14, `scratch/loadpic/s1c.trace`). The item is **partial**: the payload, terminal state and residual latency are
measured against the reference, and the residual picture is the guest's own cadence.

The logo-hold press latch is done (2026-10-01): a Start/Cross press made in any boot fade or in the
stage 3->10 loader is honoured at the next hold through the existing hold-skip route, measured as the
first hold 202 -> 0 fields (first-fade press) and the second hold 198 -> 0 fields (loader press) with
the fade and load-state field counts unchanged (`docs/issues/0155`, "Latch measured"). The flyby card and tally are authored and stay, cancellable. The arrival camera after a portal load (GS 9, 34 updates) leaves on the camera's pitch or preset, not a count, and stays (issue 0250).

### S034 — Spyro 2 loading removal

Partial. The level load is state 5 (update `0x80019364`, draw `0x800151F0`), sub-state `0x800698F0`:
0 counts `0x800698EC` to 14 frames while the loading picture (read by `FUN_80013810`) fades in, 1 loads
(`FUN_8001D658` stages `0x80066EEC`, each read polled through `FUN_80013690` until the ready callback
`0x8001379C` clears `0x800682E8`), 2 fades out through `0x8004D810` (16 frames, one field each) and
hands over to state 3. The poll waited out the framework's drive time for each stock CdRead; Spyro 2's
completions are now due at once (`titles/spyro2/core/runtime.cpp`, `psx::cd::ReadTiming::AtOnce`).
`warp 0/1/0` (`scratch/frameloop/run/s2_trace_drive.log`, `s2_trace2.log`): state 5 entry to the first
state-0 frame 476 steps / 522 fields before (418 of them in sub-state 1), 71 steps / 106 fields after
(sub-state 1 one step, 4 fields). The resident image after arrival matches the drive-time run's apart
from 8 libcd/libetc data words near `0x800663C8`. Pictures: `scratch/frameloop/shots/s2_load_960.png`
(the loading picture), `s2_play_1004.png` (first gameplay). Sub-state 0 leaves only when its count reaches
0xE. For a level picture (`kLevelPictures`: the kinds whose sub-state 2 enters the level through `FUN_800171BC`, 10, 14
and 17 by the level or `0x80067178` its branch reads) the
update after the count-0 one runs before any draw, its count at 0xD, or 0xA when `0x80063278[kind]` asks for the
autosave so the 0xB update still runs it: Glimmer from the title at gameplay 977 instead of 1002, same landing. On a
story card a press brings the count to its end (`spyro::CountedScreenSkip`, issue 0248).

The boot logos: the boot overlay (WAD `0x23000` at `0x8006D264`; decomp manifest `spyro2_boot`) runs
`0x80077374(1)`, whose holds are `while (VSync(-1) - [0x80067E00] < n) VSync(0)`: Sony 0xA4, Universal 0x3C
then 0xB4 from one start, Insomniac 0xB4. `spyro::LogoHoldSkip` takes a Start/Cross press held from any boot
field at the next hold's VSync return and stores `0x80067E00` as the vblank count `0x80066618` less that
hold's n, so the hold's own test exits and the card's own fade-out `0x8004D810` runs at normal speed; a press
ends one hold. `scratch/logos2/` (a tap every 40 steps): four holds end, 576 -> 168 fields, paced boot
9.62 s -> 2.80 s at p50 16.75 ms per present, each card fading out (`s2_tap_sheet.png`). The card before the new-game cutscene is this load's picture (issue 0248).

### S035 — Spyro 3 loading removal

Partial (issue 0247 fixed 2026-11-12: reads due at once, the checksum completed natively, 663 -> 131 fields
from state 5 entry to gameplay). The level load is state 5 (update `0x80058778`, draw `0x80059038`), sub-state
`0x8006FBC8`, loader `0x8002CA50` one stage `0x8006C518` per frame; stage 7 waits for a code checksum that ran only while a
read was in flight, and `titles/spyro3/core/loader_checksum.cpp` now completes it first. Its draw also waits
one more `VSync(0)` per frame at stages 2..7 (`0x80059038` case 1/4). Sub-state 0 leaves only when its count
`0x8006FBC4` reaches 0xD; a press brings the count to its end (`spyro::CountedScreenSkip`, issue 0248).
From the loading screen's call (jal `0x800588A0`) the loader override calls the loader again while its stage, or
stage 4's step `0x8006C5E4`, moves: sub-state 1 23 -> 9 updates, 130 -> 104 fields; the owed read completions are
taken before each call, so stages 1-12 run in one update; stage 0's sprite-table walk (`0x80027934`, 1.96M cycles
from the title) leaves the field's budget and puts them in the next. Since 2026-11-14 a level picture (kind
`0x8006FBCC` below 5) is never drawn: its count-0 update runs (its `CDLoadSync` waits out the music's stop the load
needs) and the leaving update runs before the draw; its fade-out loop keeps two passes: `warp 0/1/0` gameplay at
field 1046 instead of 1072, Spyro (0xF8A4, 0x533D, 0x2F67) either way; story cards keep their count (issue 0248).

The boot logos: the boot overlay (WAD `0x23000` at `0x800742D0`; decomp manifest `spyro3_boot`) runs
`0x80074DEC(1)` with the same four holds against the start field it keeps in `$s5`; `spyro::LogoHoldSkip`
sets that register in the suspended boot call (`ResumableGuestCall::setSuspendedRegister`) from the vblank
count `0x8006B480`. `scratch/logos2/`: four holds end, 677 -> 265 fields, paced boot 11.31 s -> 4.43 s, each
card fading out (`s3_tap_sheet.png`); the Insomniac card stays up about 90 steps after its hold while the boot
loads and checksums its code. The card before the new-game cutscene is this load's picture (issue 0248).
