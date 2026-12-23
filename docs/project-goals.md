# Project goals — SpyroEngine

These goals record durable product intent. Factual coverage is independent in
`docs/project-state.md`; atomic work lives in `docs/issues/`.

## G001 — Three authenticated Spyro PC products

Deliver Spyro the Dragon, Spyro 2, and Spyro 3 as distinct native PC products in one lineage
repository.

Why it matters: the titles share architecture, but each executable and runtime image has independent
identity, addresses, behavior, and readiness.

Success conditions:

- A supplied disc selects exactly one title by authenticated serial, PS-X EXE header, size, and hash.
- Each title owns its runtime image, native policy, and image-aware overrides without borrowing
  another title's facts.
- All three titles reach representative interactive gameplay through their own measured boundaries.
- The zero-argument product opens on an in-window title selector over all three titles, enables an entry only when that title's executable is provisioned and authenticates, and can return to the selector and start another title in the same process.

Constraints and non-goals:

- Human-readable names are labels, never selectors.
- Shared lineage behavior is extracted only after measured equivalence.
- The repository distributes no copyrighted executable, disc, BIOS, or game asset.

Related state: S001, S006, S008, S009, S010, S036.

## G002 — Native/Lightrec gameplay architecture

Ship one execution architecture in which native owners replace selected behavior and Lightrec
dynamically executes every remaining guest instruction from the player's authenticated image.

Why it matters: offline-generated guest corpora create title-specific build products and source-level
control-flow workarounds instead of a reusable runtime execution boundary.

Success conditions:

- psxport owns a per-`Core` Lightrec executor, CPU/device synchronization, bounded exits, image-aware
  native overrides, scoped original calls, and executable-memory invalidation.
- Gameplay executables always use Lightrec first and expose no interpreter-only selector; any
  classified fallback after JIT refusal is bounded and accounted by the shared framework.
- Fresh product builds emit no guest C/C++, object corpus, or precompiled title substrate.
- The generator, generated corpora, emission-only seeds, generated dispatch/tests, and obsolete
  provisioning paths are absent after representative-gameplay conformance.

Constraints and non-goals:

- Interpreter-only execution may exist only in a separately built test/diagnostic target.
- Runtime JIT code generation and an optional disposable cache are allowed; a pre-populated cache may
  not be a fresh-install prerequisite.
- Static analysis may produce symbols or non-executable metadata, never guest bodies.

Related state: S008, S009, S010.

## G003 — Widescreen and 60 fps presentation

Present each title wider than 4:3 and at 60 fps without changing what the game simulates.

Why it matters: these are the two enhancements every PSX port in the workspace ships, and both must
leave the console's own frames intact.

Success conditions:

- Real frames are the guest's own: `recordcheck` at t=1 and 1x 4:3 reports `mismatched=0`.
- Widescreen widens the canvas and every title-owned horizontal cull, and anchors edge HUD elements,
  without stretching the image (psxport F-WIDE, `docs/features.md`).
- Every in-between is composed from each producer's render of its saved state at t over the shown
  record, and a cut is declared where the scene jumps (psxport F-FPS60).

Constraints and non-goals:

- A producer render never writes guest memory, and widening never changes guest state.
- Frame duplication or retiming guest output is not interpolation.

Related state: S005, S019, S020, S026-S032.

## G004 — Portable, evidence-backed delivery

Make a fresh clone provision, build, and launch the selected native/Lightrec product through the
default launcher, with honest verification of gameplay and native features.

Why it matters: boot, a menu, a static trace, or a warm maintainer checkout does not establish a
shipping game.

Success conditions:

- `./run.sh` enters one frozen Python environment and launches the selected current product without
  offline guest translation.
- Missing native dependencies produce exact user-run platform package commands.
- Player builds accept supported GCC, Clang, and AppleClang toolchains; maintainer evidence uses
  Clang, `clang-format`, and `clang-tidy`.
- Each released host architecture passes a bounded representative interactive gameplay scenario with
  declared correctness and frame-time budgets.
- Hosted CI builds and releases Windows packages, macOS `.app` bundles, Linux AppImages, Android
  APKs, and a WASM browser build deployed on GitHub Pages. Each target executes synthetic runtime
  checks on its matching platform; desktop evidence does not qualify Android or browser execution.
- Packaged first launch provides a file picker for the player's game files, authenticates the
  complete install, preserves a previous valid selection on failure, and persists selection and
  saves through the host's user-data APIs. Browser selection imports files into browser storage.
- Touch-enabled releases provide an authored SVG control overlay through the same action policy as
  physical controllers, with multi-touch, safe areas, cancellation and controller-aware visibility.
- Releases and the GitHub Pages deployment contain only redistributable product/runtime inputs;
  players supply their own ROM/disc, with no game assets in CI or release archives.
- Hermetic, runtime, registry, and negative-case checks print their exercised denominators and refuse
  missing corpus.

Constraints and non-goals:

- Ghidra and other maintainer RE tools are not player prerequisites.
- A clean boot or one image does not imply gameplay, audio, timing, or visual conformance.

Related state: S008, S009, S010, S012, S013, S014, S015, S016, S017, S018.

## G005 — Loading removal

Remove storage latency and loading-only waits from every load the game performs, without changing
unrelated scripted timing or faking completion. Loading runs asynchronously and the product goes
straight to the next real presentation.

Success requires each measured load operation to deliver the same payload and terminal state as
retail while omitting its loading-only presentation. Logo screens accept Start/Cross through the
title's recovered cancellation route (or a purpose-built skip establishing the same lifecycle,
resource, and state invariants). Authored transition cutscenes are presentation, not loading, and
remain.

Faster simulation, bypassed lifecycle callbacks, written phase/timer/scene words, and presentation
tricks that hide a wait are not implementations of this goal. Loading removal is suppressed under
oracle comparison.

Contributing state: S033, S034, S035.

## G006 — More vegetation

Add vegetation beyond the original in Spyro 1, 2 and 3: denser grass, plants and flowers on the
terrain where each level already grows them.

Why it matters: levels read sparse at 4K/16:9. Added foliage makes them fuller without changing how
they play.

Success conditions:

- Added vegetation is built from the level's own vegetation models and textures, placed
  deterministically on terrain faces whose material already carries vegetation, and never placed on
  paths, water or gameplay objects.
- It sits in the terrain's own ordering-table slots, interpolates at 60 fps and fills the widescreen
  margins like the rest of the level.
- It is a saved setting, off in the faithful mode and under oracle comparison.

Constraints and non-goals:

- Added vegetation has no collision and changes no guest state, gameplay or timing.
- No new art assets, and nothing that has to ship with the product.

Related state: S039; plan `docs/plans/more-vegetation.md`.

## G007 — Right-stick camera

The right analog stick turns the camera freely around Spyro in Spyro 1, 2 and 3.

Why it matters: the original gives only L2/R2 steps and a hold-to-look button. A modern pad expects
the right stick to move the camera.

Success conditions:

- Right stick left/right orbits the camera around Spyro continuously, at a rate proportional to the
  deflection. Up/down raises and lowers it within the bounds the game's own camera keeps.
- Released, the camera holds where the player put it, however long Spyro stands. Once he moves with the stick
  at rest for a grace (1.5 s, a setting), the game's own follow eases it back behind him at its own rate. L2/R2,
  the game's refusals and its scripted cameras take over at once. The original buttons keep working.
- It drives the game's own camera inputs (its target angle and height), so collision, cuts and
  60 fps interpolation follow on their own, and it works the same at 16:9 and 21:9.
- It is a saved setting, on by default, off under oracle comparison.

Constraints and non-goals:

- The stick is read through the port's pad owner; nothing writes host input into guest pad words.
- No detached debug free-fly camera; cutscenes, flybys and scripted shots stay as authored.

Related state: S040; plan `docs/plans/0252-right-stick-camera.md`.
## G008 — Continue

When a save exists, the title menu's first option is "Continue", selected by default, and it loads the newest
save through the game's own load path; without a save the menu is unchanged. Each title keeps its own retail
saving (Spyro 2 and 3 already autosave). Where a title stops to ask about saving between levels, the prompt is
replaced by an autosave through the game's own save routine with an autosave icon, as the workspace title scope
says.

The menu has room for it: one list with Continue at its head (plan 0277).

Success requires "Continue" in Spyro 1, 2 and 3 restoring the newest save's terminal state as the retail load
would.


