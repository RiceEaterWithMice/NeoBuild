# Project memory and developer handoff

> This file preserves long-term architecture decisions and contributor preferences. It is not a live parity or CI status report. Use [ENGINE_PARITY.md](ENGINE_PARITY.md) for shared runtime status and [GAME_MODULE_PARITY.md](GAME_MODULE_PARITY.md) for game-module status, and refresh GitHub for current branches and workflow results.

This document preserves project-related working memory through the 2026-12-03 NeoBuild session. It is intended to prevent repeated discovery and to help future work preserve established architectural and coding decisions.

## 1. NeoBuild / Build Engine goals

### Host and game-module architecture

The intended architecture is a Build Engine host plus loadable game modules:
- The host owns the native window, input events, rendering/presentation lifecycle, timing, and platform integration.
- The host loads a game DLL/shared library through a stable entry point and versioned API.
- Game modules implement game behavior using a restricted import/export interface.
- Game-specific behavior should not leak into host/platform code.
- The design is conceptually similar to the modular game-DLL arrangement used by Quake 2.
- KenBuild is the reference example game module for the modular host architecture.

### Object-oriented and modular source organization

The user wants legacy BUILD code reorganized into real modules and compilation units according to responsibilities rather than preserved as one giant source file. Prefer:
- cohesive classes with explicit ownership and lifecycle;
- interfaces between engine layers;
- standard C++ library facilities where they make code clearer and safer;
- small source files grouped by responsibility;
- no unnecessary compatibility shims that recreate global legacy state.

The user has repeatedly requested complete file rewrites when a change crosses the full file's architecture. When that is requested, provide complete replacement contents rather than only isolated excerpts.

### Rendering backend separation

The user previously worked on a Doom 3 BFG rendering refactor and emphasized an API-independent backend architecture: the rendering layer should consume backend interfaces and should not contain API-specific hacks. The same principle applies to NeoBuild: host/game boundaries and renderer/backend boundaries should stay explicit and avoid hidden coupling.

## 2. Coding and formatting preferences

These preferences were explicitly corrected by the user:
- Use same-line else style: closing brace followed by else and opening brace on the same line. Do not put else on a separate line.
- Write pointer and reference declarators with a space before the symbol: char *location and char &location, not char* location or char& location.
- The user's Uncrustify preferences include four-space indentation, indent_with_tabs=2, spaces inside parentheses, no space before function-call parentheses, and no space in empty parentheses.
- Preserve original comments and surrounding source style when rewriting legacy files.
- The user often asks to omit license headers from generated replacement files, while retaining meaningful original comments.
- Avoid changing third-party source when a build-system integration can solve the issue externally.
- Prefer modern standard-library equivalents when appropriate, but do not substitute them if doing so changes important legacy semantics.

## 3. Build-system and tooling preferences

- The user works with MSVC, clang-cl, Clang, GCC, CMake, SCons, and Bazel.
- Cross-platform concerns matter: Windows, Linux, macOS, x86 and x64 are recurring targets.
- Preserve Visual Studio solution organization and source filters when modernizing CMake projects.
- For SCons build output, the user prefers a simple progress-oriented interface with clear Compiling / Linking status and a footer progress indicator while retaining full Clang diagnostics.
- Do not modify downloaded third-party dependencies to solve consumer-project integration problems when CMake/FetchContent or external target configuration can solve the issue.
- The user has requested Bazel migration away from CMake for another engine repository, using Bzlmod and external dependencies.

## 4. NeoBuild specific facts and decisions

- The current work separates an engine host from the game module and uses SDL2 for host window/input integration.
- The engine runtime, game SDK, resources, asset management, map management, geometry, view, audio, input, console, renderer, and voxel handling are separate subsystems.
- The OpenGL renderer is an optional OpenGL 3.3 core backend. `BuildGLCore` emulates the small immediate-mode subset the renderer uses (current color/texcoord, matrix stack, alpha test, one clip plane) and batches vertices into one draw per state change.
- The developer overlay uses Dear ImGui with the OpenGL3 backend.
- Duke3D is loaded as a game module. Its game data is user-supplied; original copyrighted game assets are not bundled by this work.
- The current renderer uses ART tile pixels and palette data, sector/wall/sprite world data, portal visibility, and a separate masked-wall pass.
- BUILD map loading handles version 7 files field-by-field and validates sector/wall topology before replacing the active world.
- The map loader's sprite record includes a padding byte after clip distance; dropping it shifts later sprite fields and breaks maps containing sprites.
- ART pixel data is column-major (x * height + y); the renderer expands this into row-major RGBA upload data for OpenGL.
- Palette index 255 is treated as transparent by the renderer.
- The renderer currently uses nearest texture filtering and repeat wrapping for ART textures.

## 5. NeoBuild milestones from available project context

### PR #5 work already merged

The previous Duke3D implementation PR covered host input behavior, mouse capture/focus handling, ImGui overlay integration, menus, map start/return flow, HUD tiles, enemy/pickup mappings, and port/licensing notes. See PROGRESS.md for a detailed list.

### PR #6 rendering corrections

The renderer corrections are in an open pull request and should not be assumed merged:
- wall UVs no longer get divided by tile width and height a second time;
- floor and ceiling UVs are normalized using actual loaded tile dimensions;
- Duke3D parallax sky uses eight slots rather than 256;
- known sky backdrops apply their original tile offset layouts and vertical scale;
- sky rendering can select another visible sector if the camera sector is not itself parallax.

## 6. Cross-project technical context retained in working memory

These are separate projects and are not claims about code in this repository. They are retained because the user asked to preserve available memory and they may be useful when a later request refers to one of them.

### libqoudot / Godot GDExtension

- Godot 4.5 Windows crash involved libqoudot-core.windows.template_debug.x86_64.dll, access violation 0xc0000005, reported offset 0x6cd60.
- The debugger was attached to the running game instance rather than the editor, PDB was loaded, but Visual Studio did not break despite the access-violation report.
- This context was for crash/debugger diagnosis, not NeoBuild.

### qoudot / QuakeGeneric

- The user was porting QuakeGeneric v1.0.9 from erysdren/quakegeneric, originally C99/gnu99, Release, -m32, with TinyCC conditionals and optional math library linking.
- They wanted a SCons conversion.
- qoudot callbacks discussed included QG_Init, QG_Quit, QG_DrawFrame, QG_SetPalette, QG_GetKey, QG_GetMouseMove, and QG_GetJoyAxes.

### RBDOOM-3-BFG / Doom 3 BFG

- The codebase is SDL2-oriented; the user wanted to avoid assumptions that a Win32 window/render context is the authoritative context.
- A RenderContext abstraction around SDL_Window / SDL_GLContext was discussed, with SDL_GL_MakeCurrent and explicit context disable behavior.
- The user wanted API-agnostic Im3d debug drawing and an ImGui menubar toggle via Shift+F1.
- A separate refactor aimed to remove USE_VULKAN conditionals and make the renderer backend object-oriented and independent of the concrete rendering API.

### Doom 3 / DarklightNG source and build modernization

- Image work included common loader dispatch for TGA/BMP/PNG/JPG, cubemap loading, and format-independent image writing.
- The user wanted a cross-platform CMake build across Windows/Linux/macOS and x86/x64, with MSVC/GCC/Clang support, Visual Studio filters, and sensible target organization.
- A separate migration explored replacing CMake with Bazel, using Bzlmod and external packages.

### Other engine and tooling context

- The user explored Source-style platform/gamedir file lookup fallback without editing every file open callsite.
- Steam integration options discussed included enable/verbose/lobbies/relay-only switches and offline startup.
- Gameplay work included NPC-attached test weapons, separate player/NPC projectile definitions, and a point-blank trace correction using attacker locality.
- The user explored idTech3 / RTCW support for SCP: Containment Breach .3dw procedural map files.
- The user has used FontForge scripts to generate accented Latin glyphs with carefully controlled uppercase/lowercase scaling and accent spacing.

## 7. Working principles for future assistants/contributors

1. Read the current branch, PR, and tests before acting; do not assume a previously reported branch or commit is still current.
2. Preserve the host/game DLL boundary. Do not move game-specific logic into the host.
3. Preserve coding style and comments during source rewrites.
4. Prefer fixes with a source-level explanation and a regression test.
5. Treat successful compilation and CTest as necessary but insufficient for rendering work.
6. Do not claim full Duke3D compatibility until original GRP/ART content has been exercised in a live runtime.
7. Record new decisions, test evidence, unresolved issues, and commit/PR identifiers in this folder after substantial work.


## 8. Duke3D edition compatibility and repository merge workflow

### Edition-specific data behavior

- The user provided the original shareware data set in `screenshots/DUKE3D/DUKE3D.GRP` for compatibility testing. The shareware compatibility implementation is merged through PR #10.
- ART tile 2503 is a retail/Plutonium Pak menu badge and is optional; the base logo remains required.
- Default weapon-view tiles are edition-sensitive. Missing default ART frames disable only that presentation and weapon cycling skips unavailable slots. Explicit invalid `DUKE3D.WEAPONS` overrides remain errors.
- When no `DUKE3D.SOUNDS` is supplied, the module can discover legacy sound aliases through `USER.CON` `definesound` entries and resolve the referenced VOCs. A supplied sound manifest remains authoritative and strict.
- When no `DUKE3D.MUSIC` is supplied, the module uses the documented shareware map-to-MIDI table for E1L1–E1L6 when files exist. Explicit manifests remain strict; unknown maps may run silently.
- The ART animation edge 4894 -> empty tile 4895 is a documented original Duke3D exception; keep the exception narrow. Do not relax validation for unrelated missing animation frames.

### Historical edition-specific weapon audio note (2026-12-02)

The open PR #11 adds these original `USER.CON` mappings:
- `CAT_FIRE` -> Devastator and Freeze Ray fire aliases;
- `EXPANDERSHOOT` -> Expander fire alias;
- `LASERTRIP_ONWALL` -> tripmine placement.

A default weapon without its edition-specific sound should be disabled individually instead of aborting gameplay initialization. A user explicitly configuring a weapon that requires an unavailable sound must still receive a clear error. The latest PR #11 CI run currently fails the shareware integration test on E1L1, so the branch is not validated or merged.

### User-requested PR auto-merge policy

The user requested that PRs be merged automatically as soon as GitHub CI is green. The default workflow is:

1. Verify every expected Windows x86/x64 Debug/Release job and any other required check is successful on the exact current PR head SHA.
2. Treat failed, pending, cancelled, skipped, missing or stale checks as not green.
3. Verify the PR is open, non-draft, mergeable and free of unresolved blocking review changes.
4. Immediately squash-merge without asking for a second confirmation, supplying the validated head SHA as a race guard.
5. Verify the merge result and record the merge commit in `doc/PROGRESS.md` and this archive.
6. If CI fails, fix and push, then restart validation against the new head; never merge on partial success.

On 2026-12-02, `main` had branch protection disabled and no required status-check contexts. Therefore this policy requires manual inspection of the GitHub workflow runs; do not rely on GitHub merge protection to reject a bad merge.


## 9. Cross-platform and ARM porting decisions

- The supported target CPU enum is x86, x86_64, ARM32 and ARM64. Operating-system reporting covers Windows, macOS, Linux, FreeBSD, OpenBSD, NetBSD, DragonFly BSD and generic Unix.
- `BuildPlatform` exposes compile-target OS/architecture names and pointer width. Use compiler target macros, not the machine executing CMake, to report the target.
- macOS binaries use `@loader_path`; ELF binaries use `$ORIGIN`. Do not reuse the ELF loader token in Mach-O install/build RPATHs.
- Linux ARM32 uses the armhf GNU cross compiler and QEMU user mode for CTest.
- Windows ARM32 must use the VS 2022 v143 toolset because VS 2026 removed ARM32 targeting support. Keep the ARM32 CI leg compile-only until a reliable ARM32 Windows execution environment is available.
- Windows ARM64 builds and tests on a native ARM64 hosted runner. Initialize a native ARM64-hosted MSVC environment rather than asking an x64-hosted developer-command helper to target ARM64.
- The repository's vendored SDL2 binary package has x86 and x64 Windows libraries only. Do not link those libraries into ARM targets; ARM Windows CI uses the headless build until SDL2 is built or supplied for ARM.
- There is no ARM32 macOS target. The CI matrix therefore covers macOS Intel x86_64 and Apple silicon ARM64.
- BSD ARM64 targets are validated in QEMU-backed VMs as headless builds. The ARM32 Unix target with full cross-build and test coverage is Linux armhf.


## FluidSynth is the only MIDI synthesizer — 2026-12-02

Project requirement: use FluidSynth for every MIDI synthesis path. Do not reintroduce the old built-in oscillator, synthetic drum generator or a fallback synthesizer. MIDI parsing and scheduling can remain in the engine, but note/controller/program/bend events and sample generation go through FluidSynth only.

SoundFonts are separate assets and are not bundled. When FluidSynth is present without a SoundFont, MIDI output is silent; when FluidSynth itself is unavailable, playback reports that condition rather than switching to another synth.

Vendor package boundary: `src/ThirdParty/fluidsynth` contains headers and Windows x86/x64 import/runtime libraries, but no Windows ARM binaries and no POSIX libraries. Windows ARM therefore requires a deployment-provided FluidSynth 3 DLL; POSIX build environments must install a development package. Document this limitation instead of implying the vendor package covers ARM or every operating system.


## 10. Historical Duke3D player physics checkpoint — 2026-12-03

The status in this section is a historical snapshot from before PR #32 completed. Section 11 below records the current merge, validation and Part 1B branch state.

The user directed that new Duke3D parity work start with player physics and be
split into small increments. This overrides the older roadmap order while the
physics workstream is active; the shareware 1.0/1.1 DMO decoder remains an
unresolved, deferred task.

- PR #32: https://github.com/RiceEaterWithMice/NeoBuild/pull/32
- Branch: `parity/duke3d-player-physics-01-horizontal-momentum`
- Base: main `fbcb78b8b08bcfc10263ea69d5f2256684ef00a9`
- Source head at this memory checkpoint: `f472e686848b2905fa052b46abb35167db1618b5` (the documentation checkpoint follows separately)
- Scope: Part 1A horizontal acceleration/momentum, 30 Hz update clock,
  walking/running thrust, fixed-point friction, crouch and underwater damping,
  native underwater sector lotag 2, and Run/always-run OR behavior.
- Tests cover unnormalized diagonal movement, coasting, normal/crouch/water
  friction, focus loss, running, 30/60 FPS consistency and native underwater
  tag detection.
- The Atomic v1.5 `USER.CON` `RUNNINGSPEED 53200` value is currently used as
  the pinned baseline; it must become edition/config driven when original CON
  behavior is implemented.
- Vertical/jump/gravity, exact Build collision, step-up/slopes, ladders,
  special movement locks, damage/knockback/death, and DMO movement integration
  remain open. Do not call the port 1:1.
- Build/CI validation was still running at this update. No test pass is claimed.

The detailed source notes and next-agent instructions are in
`doc/GAME_MODULE_PARITY.md`; the live handoff is in
`doc/PROGRESS.md` and `doc/GAME_MODULE_PARITY.md`.


### Part 1A CI correction — 2026-12-03

The first complete matrix run showed the controller and test target compiled,
but a pre-existing player settings test failed because it teleported (resetting
the 30 Hz accumulator) and advanced only one 60 Hz frame. The test was corrected
to advance a full 1/30-second interval. The correction is in source commit
`2148f13e7ab1120f855d1075249ab240869e7a56`. On the fresh run, Linux x64
Release and Linux ARM64 Debug passed; remaining Windows/Linux/macOS/BSD jobs
were pending or in progress. The current draft PR is #32; no full CI pass is
claimed yet.


### Historical Part 1A collision-parameter note — superseded by Part 1C

A further pass through the v1.5 `PLAYER.C` source confirmed the exact
movement and final push-out parameters. The controller now uses ClipMove
radius 164 and ceiling clearance `4 << 8`, with floor clearance `4 << 8`
for lotag 1 shallow water and `20 << 8` otherwise. This earlier note described
`PushMove` as radius 128, ceiling `4 << 8` and floor `20 << 8`; Part 1C source
review later corrected that for the normal movement path to radius 164 with
both clearances `4 << 8`. The radius-128 call belongs to a separate early-return
branch. Native lotag 2 remains the
underwater-friction tag; native lotag 1 is explicitly not treated as underwater.

At that checkpoint the near-surface shallow-water condition and sprite-bridge
detection were still missing. Part 1C now adds those checks. Shrink-based
additional friction and the grounded knee-weapon crouch-friction case remain
open, as do exact Build collision and sine-table parity. Source commits for these updates are
`829279c326ca5dd166f64848353810f98fcc3268` and
`f472e686848b2905fa052b46abb35167db1618b5`. CI for the latest source
changes must be checked before declaring Part 1A complete.

## 11. Historical Duke3D player physics — Part 1B vertical movement (2026-12-03)

Part 1B is now merged; this section preserves the implementation history. The current workstream state is in Section 12 below.

Part 1A was merged by PR #32 into `main` as
`f05dc8c4bf551a803957eafb6e0564782c5cdf03` after the exact PR head
`d31207e74345f74bdd1d2d11ed0f988f8ccdf205` passed all Linux, Windows, BSD
and macOS checks (including macOS ARM64). All 21 check runs were successful.

Part 1B was implemented on `parity/duke3d-player-physics-02-vertical-movement`
and merged by PR #33:
https://github.com/RiceEaterWithMice/NeoBuild/pull/33
Merge commit: `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`.
Its exact PR head `13348651292f6c3cdf166a5a6e0d5bad4400e231` passed the
Windows, Linux, macOS and BSD workflows.
The original implementation/test checkpoint before the clean-base rebuild is
`05d710ae3e4dea61cd66d35ec17312da89673798`. The current clean-base branch
has source/test commit `ac707fd99b8c5a119fafcba273a0bdcd209da86a` followed
by docs commit `f4dd9a5f023cb720b3bc32e1885c6308921450d0`; later doc refreshes
follow that. CI must be checked on the current exact PR head, not those
historical checkpoints.

Normal gravity, jump, floor smoothing, ceiling contact and hard-landing
movement locking now run on the same 30 Hz player tic as Part 1A. Source values
include gravity +80 per tic, fall speed cap 6144, ground damping 768,
jump-counter step 180, counter limit 1280, minimum headroom 56 BUILD units,
ceiling clearance 4 BUILD units and hard-landing threshold `6144 >> 1` with
duration `poszv >> 10`. Lotag 1 uses the 34-unit shallow-water floor offset
and source-style surface easing.

Tests cover a multi-tic tap jump, release continuation, landing, minimum
ceiling clearance, vertical 30/60 FPS equivalence and a long-fall hard-landing lock that blocks horizontal input
lock. The prior one-frame jump assertion was incorrect because the original
jump is a multi-tic sine-counter arc.

No local build or CTest run was performed; validation was through the exact-head CI matrix. Remaining limitations: camera/body Z offsets have not been checked
with a matched original executable capture; the engine sine table is rounded
floating-point generated rather than bit-identical; underwater/ladder/jetpack
still use the previous traversal path; ApplyDmoInput still uses a separate
direct-movement bridge; fall damage, quick-kill and landing feedback are
deferred to Part 1E.

Part 1C is the active follow-up: wall collision response, stepping, slopes,
portals and moving-sector floor re-query. Do not move to Part 1D before Part 1C
is reviewed and validated. DMO compatibility remains deferred by
the user's explicit player-physics-first ordering.

### Part 1B CI correction — vertical frame-rate test setup

The first exact-head Part 1B matrix failed the vertical 30/60 FPS comparison
on Linux ARM64. The test left Space held after the 30 Hz sample, teleported
and advanced a setup tic, unintentionally starting the 60 Hz jump before its
measurement. Space KeyUp is now sent before teleport and the setup tic. This
is a test-only correction, not a controller change. Commit:
`5c98ced138a7d1ea25a8261dd1efb206d28ef0a7`. CI must rerun on the new head.

### Part 1B source correction — shallow-water hard landings

Atomic `PLAYER.C` sets `hard_landing` only when `psectlotag` is neither 1 nor
2. The normal vertical branch already excludes lotag 2 by taking the
underwater path; the new hard-landing condition now also excludes shallow
water lotag 1. A test performs a long shallow-water fall and asserts that the
hard-landing counter remains zero. Code commit:
`830823ca94a79518c303db41c542cb0d57806454`; regression test commit:
`b07327f32f3c55b0d9089d3de4b34173f09fad31`. Full exact-head CI is still needed.


## 12. Duke3D player physics — Part 1C collision and geometry (2026-12-03)

Active branch: `parity/duke3d-player-physics-03-collision-geometry`
Base commit: Part 1B merge `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`
Part 1A and Part 1B are merged to `main`. Part 1C code and regression tests are committed on draft PR #34:
https://github.com/RiceEaterWithMice/NeoBuild/pull/34. A source-order/test
correction just landed, so the prior partial CI results are stale and the new
exact-head matrix must be checked.

Source comparison fixed the normal player collision call chain. Atomic v1.5
`PLAYER.C` uses `getzrange` at 163 units, then `clipmove` radius 164 with
4-unit ceiling clearance and 4-unit floor clearance for shallow water or
sprite bridges (20 units otherwise), then normal-path `pushmove` radius 164
with 4-unit ceiling and floor clearances. The earlier radius-128 / 4-unit
ceiling / 20-unit floor `pushmove` is only in a separate early-return branch.

Part 1C adds near-surface lotag-1 classification based on the real sloped
floor and floor-hit kind, cstat-33 floor sprite bridge detection, and short
clearance for both water surface and bridge movement. Neighbor-sector floor
smoothing is limited to the available vertical clearance (20 units normally,
30 near shallow water) so a high portal step cannot raise the player before
ClipMove checks it. Player tic order now matches Atomic `PLAYER.C`: vertical
floor/ceiling and landing state resolve before horizontal thrust; this ensures
a hard-landing counter blocks movement on the landing tic. A non-bridge sprite
floor hit retains shallow-water behavior, matching the original sector-tag
filter condition. The generic engine
ClipMove/PushMove routines ignore floor-aligned sprites as horizontal round
blockers. Portal step-up and step-down, wall-slide, measurable slope-follow and grounded
floor-plane re-query tests were added, alongside engine tests for floor sprites.
The step-down room extends beyond GetZRange's broad neighboring-sector search;
the player must move clear of the old sector floor before descending to the
lower destination floor.

Current implementation commits include:
- `c661fc93123621e832964fca692982a9675c07d6` — player geometry queries
- `ff0702ab46c459084fbeabd83e74de09a7df542f` — source collision parameters
- `28e87a1b3a8a94a288c48db0d1bfec55b112ca97` — floor-aligned sprite collision
- `1a5f8b8a566c7cc4be9ff28b312dd8840ebb1a25` — engine regression tests
- `8e89fba2b63ab005444fa612a729b7a567bce9bb` — water/bridge player tests
- `4e03c804fe07973bfe7f1219d7b86ce2b69f3959` — non-bridge sprite floor-hit behavior
- `8c75979f630a626bfc95bf2fc1c93d8b11b7a160` — deep-water and wall-slide tests
- `ed45fb5165abe71bee6ffbb2e777244d80d8a0ac` — clamp vertical floor following to walkable portal step height
- `97fc6d5f53901277f614738bc52dbae2c1d67764` — keep step clearance arithmetic in integer BUILD units
- `0391c36d24bac9e5c0bd9af934c407bf48159be2` — use original 163-unit player Z-range query
- `e7f55bf3a8c68fd54300a3c5a53916ea79e8f684` — vertical-before-horizontal player tic order
- `aa1731595a34e00a64160ba78282c5da143637f4` — same-tic hard-landing test
- `67c998a3ba3cc1beca12a469cb36d16ce701d869` — portal step-down and measurable slope tests
- `b8fddca2ed0aa868ed6fe32d5cccde6d0800af9c` — test floor following after portal crossing on later vertical tics
- `ad3cfde17a20a9d4ca365f75117ac399bf6b7c3f` — extend the step-down room beyond the neighbor floor query range
- `d451917db127314330babb8c58490516aeaa32dc` — diagonal wall-slide test

The branch remains unbuilt locally. After PR creation, validate the exact
head in all platform workflows. Do not claim bit-exact original Build
collision: current geometry is floating point, and complete moving-sector
pushers/carry, exact fixed-point arithmetic and wall-aligned sprite behavior
remain open. The moving-floor test proves floor re-query/ground following
only.


## 13. Duke3D player physics — Part 1D special traversal (2026-12-03)

Part 1D is implemented on
`parity/duke3d-player-physics-04-special-traversal` and opened as draft PR #37:
https://github.com/RiceEaterWithMice/NeoBuild/pull/37. It is stacked on the
still-open draft PR #34 Part 1C branch. Do not merge #37 ahead of #34. Part 1A
and 1B are merged into `main`.

The implementation follows the pinned Atomic v1.5 `PLAYER.C` reference at
`commercial-game-sources/duke_nukem_3d@e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`:

- Native lotag-2 underwater movement uses the fixed 348-unit vertical impulse,
  six-step cap, 256-unit momentum damping, and original floor/ceiling limits.
  It does not apply normal gravity, and it takes priority over jetpack movement.
- Scuba supply is consumed only while submerged. Air lasts 15×26 player tics;
  after depletion the damage accumulator causes one point of drowning damage
  every eight tics. Leaving water restores the air timer.
- Jetpack startup ramps for 11 player tics at 128 BUILD units per tic, then
  accepts separate upward/downward 2048-unit input steps and source-based
  floor/ceiling constraints.
- Crouching moves the player position down by 11 BUILD units each normal player
  tic. It does not reduce the normal collision radius or the player sprite's
  38-unit height.
- The project-specific ladder profile remains a NeoBuild extension. The
  consulted Atomic v1.5 `PLAYER.C` does not contain an equivalent ladder
  movement implementation.

Player save format advanced from version 7 to 8 for air ticks, partial drowning
damage and jetpack startup state; the version 8 reader continues to accept
version 7 files. This is NeoBuild's save format, not the original Duke3D format.
Regression tests cover swimming impulse/damping/no-gravity, scuba and air
timing, drowning cadence, jetpack ramp and controls, underwater priority,
crouch height and save/load of the new traversal fields.

No local build or CTest was run for Part 1D. Exact-head CI for PR #37 is still
required, and PR #34's earlier CI results do not validate #37. The next slice
is Part 1E: source-timed falling damage and quick-kill, knockback from a hostile
floor sprite, movement-lock behavior and death/respawn validation. Do not
apply the original `transporter_hold` timer to every configured teleporter:
the verified v1.5 assignment is tied to a specific toilet interaction, which
has no equivalent in the current module.


## 14. Duke3D player physics — Part 1E fall reactions (2026-12-03)

Part 1E is implemented on
`parity/duke3d-player-physics-05-fall-reactions` and open as draft PR #38:
https://github.com/RiceEaterWithMice/NeoBuild/pull/38. It is stacked on Part 1D
PR #37, which is stacked on Part 1C PR #34. Required merge order is #34 → #37
→ #38; do not merge a child before its parent.

The implementation is based on the pinned Atomic v1.5 source release
`commercial-game-sources/duke_nukem_3d@e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`:

- The falling counter advances while downward velocity is greater than 2400.
  Part 1B provides the source 80-unit per-tic gravity and 6144 maximum fall
  speed.
- When the predicted landing tic occurs and the falling counter is above 9,
  damage is `counter - (TRAND & 3)`. Fall damage bypasses armor.
- A counter above 62 triggers quick-kill and hides the player sprite.
- A living configured enemy reported as the floor-hit sprite triggers the
  original knockback only when its `xrepeat > 24` and its sprite Z is within
  84 BUILD units of the player sprite. The direction and magnitude use the
  source sine table and the original 2048-angle calculation.
- Dead players are locked against keyboard, fixed-tic and DMO movement.
  Respawn resets fall/hard-landing/movement state and restores player-sprite
  visibility. The main game flow still consumes lives and reloads the map.
- Part 1E save format version 9 persists a fall-damage random seed. Its reader
  continues to accept versions 7 and 8.

The Atomic `krand` recurrence is implemented as
`seed = seed * 1664525 + 221297`, returning the high 16 bits for
`TRAND & 3`. However, NeoBuild currently has no shared Build engine random
stream. The new seed is player-local, so the call ordering is not the original
global random ordering and exact damage variation is not bit-identical. A
future shared RNG migration must include every random consumer and save state.

The source's `transporter_hold` is assigned by a toilet interaction in
`SECTOR.C`, not by every sector teleport. The current module has no matching
toilet implementation; do not apply that timer to generic configured
teleporters. Landing scream/audio, complete damage/death audio and
palette/animation presentation are not implemented. The original DMO 26 Hz
bridge is still separate from live 30 Hz player movement.

Regression coverage is in `TestPlayerFallReactions` and the existing save/load
test: fall counter and damage interval, armor bypass, quick-kill, hidden sprite,
dead-player keyboard/DMO locks, direct respawn cleanup, enemy floor-sprite size
threshold, and persistence of the fall random seed.

No local build or CTest was run for Part 1E. Exact-head CI on PR #38 is
required; neither PR #37 nor PR #34 CI validates this child branch. The full
stack remains draft until each parent merges and its child is retargeted and
revalidated.


## 15. Current Duke3D player physics state — all staged parts merged (2026-12-03)

The user-directed player-physics-first implementation sequence is complete at the code-merge level. Parts 1A through 1E are all on `main`:

| Part | Pull request | Merge commit |
|---|---:|---|
| 1A — horizontal momentum | #32 | `f05dc8c4bf551a803957eafb6e0564782c5cdf03` |
| 1B — vertical movement/jump/landing | #33 | `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67` |
| 1C — collision/geometry | #34 | `934bf35ad34c2dcf4fc256a03ec00b74ac992beb` |
| 1D — special traversal | #37 | `7e22b8a65f96caeca9456788f3276e28ac0abf2c` |
| 1E — fall reactions/death movement lock | #38 | `116a28b9b7286b9f39f8eae91bd435da0951da49` |

The three stacked PRs were merged in the required order (#34, then #37, then #38). Sections 12–14 above preserve implementation-time branch states; their draft/open/next-task language is historical and superseded by this section and the current physics work log.

The integrated Part 1E merge commit is `116a28b9b7286b9f39f8eae91bd435da0951da49`. At this documentation update its mainline Actions matrix reports 17 successful checks, 5 in progress and 3 skipped. PR #34's final head had 20 successes and one OpenBSD ARM64 job still in progress at merge. The updated PR #37 head's ten check runs were cancelled during subsequent stack movement. PR #38's updated head had three Linux successes and sixteen cancelled checks. Do not call the complete platform matrix green until the remaining mainline jobs have completed successfully.

The merged feature baseline covers 30 Hz horizontal momentum, normal gravity/jump/fall, floor and ceiling contact, player collision classification and portal/step/slope traversal, floor-aligned sprite bridges, native underwater movement, scuba/oxygen/drowning timing, jetpack startup, crouch displacement, fall damage and quick-kill thresholds, hostile floor-sprite knockback, dead-player input locks and respawn cleanup. Regression coverage lives in the engine and Duke3D gameplay test targets.

Remaining limits: the shared geometry solver remains floating-point and is not bit-exact original Build; wall-aligned sprite collision and complete moving-sector/elevator/operator carry are unfinished; the fall-damage random seed remains player-local instead of using the original shared Build RNG call order; the original toilet-specific transporter hold is not implemented; landing/death sound and palette/animation presentation remain incomplete; and the DMO input bridge still needs a timing/parity pass against live 30 Hz player movement. Ladder movement remains a NeoBuild traversal extension, not behavior established in the reviewed Atomic v1.5 player source. Camera/eye-height and complete movement timing still need matched original-runtime verification.

The current save format is NeoBuild version 9 and accepts versions 7 and 8. It does not establish compatibility with original Duke3D save files. Player physics being merged does not mean the entire PLAYER.C subsystem (weapons, inventory, complete effects) is complete, and it does not make Duke3D 1:1.

The next agent should resume the roadmap's deferred-but-unresolved early shareware DMO task, then move to original CON compatibility. Do not begin a broad second physics rewrite; any remaining physics change should be a narrow, reference-backed follow-up with a specific test.
