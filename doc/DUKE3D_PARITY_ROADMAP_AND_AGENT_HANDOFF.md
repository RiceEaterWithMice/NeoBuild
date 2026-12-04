# Duke3D parity roadmap and agent handoff

Last updated: 2026-12-04 UTC

## Purpose and authority

This file is the detailed Duke3D implementation task list and coding-agent handoff. It is **not** the parity scorecard. The single authoritative assessment of the shared engine, Duke3D and KenBuild is [PARITY_STATUS.md](PARITY_STATUS.md). Read that document first, then use this file for task sequencing, code entry points and implementation constraints.

PR #43 (sound definitions and positional playback) was merged on 2026-12-04 as merge commit ed4022a6c41267f3655c99bb44c82b9dd7dfc1f4. That completed the initial sound-bank implementation, not full sound parity. The original CON runtime, game-event coverage and matched original audio comparisons remain outstanding.

PR #23 (Duke3D source parity follow-up) was merged into `main` on 2026-12-03. Its merge commit was `63d44f646842f8d971a149bff1f09fc284c449cb`. It moved the DMO service into the engine, removed the NeoBuild-only `.D3D` replay path, aligned bundled module manifests to API 6, and completed the documented parental-password state transitions and known wall-picture filter tests. **The merge did not establish full Duke3D parity.** Do not reopen or recreate PR #23 just to continue the remaining work; create focused follow-up branches from the current `main`.

## Read this before coding

1. `doc/PARITY_STATUS.md` — current engine/game scorecards, known gaps and parity acceptance rules.
2. `doc/PROJECT_MEMORY.md` — architecture decisions and contributor preferences; this is not a live status document.
3. `doc/DUKE3D_DEMO_PARITY_2026-12-02.md` — engine-owned demo subsystem and current DMO implementation details.
4. `doc/DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md` — historical PR #23 implementation record; do not trust its old draft/CI status as the current repository state.
5. `doc/DUKE3D_MENU_PARITY_2026-12-02.md`, `doc/DUKE3D_OPTIONS_PARITY_2026-12-02.md`, `doc/RENDERING_INVESTIGATION.md`, and `doc/DUKE3D_MUSIC.md` when working on those systems.

Then inspect the live code and tests. At minimum, refresh the current `main` SHA, examine the current CMake targets and test names, and read the implementation files listed in the relevant phase below. Do not assume paths, APIs, test names, or branch heads are unchanged since this document was written.

## Project constraints agents must preserve

- **No mock or placeholder implementations.** Do not add fake enemy behavior, fake game logic, silent asset substitutions, mocked demo playback, or compatibility wrappers merely to make a test pass. A documented unsupported feature is better than a fabricated implementation.
- **Keep required data strict.** Missing required Duke3D resources must remain a clear fatal error. Do not add fallback paths to another edition, another game, invented assets, or silently skipped content. Edition-specific optional assets must be explicitly documented and gated.
- **Keep the engine and game module separate.** Host/platform services belong in the engine; Duke3D rules belong in the game module. Reuse the engine-owned DMO service rather than creating another game-local codec or format.
- **No new `.D3D` format.** The proprietary NeoBuild-only event replay was removed. Native `.DMO` is the only demo format.
- **Licensing boundary matters.** The project has consulted the original Duke3D source archive, so this work is not clean-room development. Do not describe it as clean-room. Do not copy original game source, CON scripts, maps, art, music or sound assets into the repository or game module. Load user-owned game data at runtime. Original source may be a behavioral reference, but independently author the implementation and preserve the licensing disclosures in `src/Games/Duke3D/LICENSING.md` and the parity audit. Do not imply that dual licensing can override third-party GPL rights; legal review is required before distribution.
- **Keep editions distinct.** At minimum, test shareware 1.1, registered 1.3D, and Atomic 1.5 against their own matching data. Never infer that the v1.5 source and v1.1 shareware GRP contain the same features or data.
- **C++ style:** keep the code object-oriented and responsibility-driven; avoid anonymous-namespace workarounds, compatibility shims and legacy hacks. Prefer the project's existing formatting: four-space indentation, `} else {`, and `char *location` / `char &location` spacing. Write comments in plain everyday English.
- **Work in reviewable increments.** Use focused branches and PRs. Push meaningful progress in batches rather than risking a large unpushed change. Do not wait for CI to finish before continuing independent implementation work; inspect failures and exact-head status afterward. Never claim that a build or test passed unless that exact result was observed.
- **Documentation is part of the change.** Update this roadmap, `doc/PROGRESS.md`, and the relevant subsystem document when behavior, test coverage, limitations or priorities change. Keep historic notes but label them as historical when superseded.
- **A green CI run is necessary, not sufficient.** Automated tests do not prove pixel, timing, audio or deterministic simulation parity. A 1:1 claim requires original-game comparisons and edition-wide runtime evidence.

## User-directed player physics execution order — 2026-12-03

The user requested that Duke3D parity work start with player physics and be
divided into small, reviewable parts. That implementation sequence is now
complete at the merge level: Parts 1A–1E are present on `main`. The older
DMO-first task was deferred during that work; it is now the next implementation
priority, not a resolved compatibility item.

The implementation record is
[`DUKE3D_PLAYER_PHYSICS_2026-12-03.md`](DUKE3D_PLAYER_PHYSICS_2026-12-03.md).

| Part | Scope | Current status |
|---|---|---|
| 1A | Horizontal input, momentum, run/walk thrust, friction, water modifiers and 30 Hz simulation | Merged by PR #32; merge commit `f05dc8c4bf551a803957eafb6e0564782c5cdf03` |
| 1B | Jump/fall/gravity, landing, ceiling/floor contact and player eye height | Merged by PR #33; merge commit `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67` |
| 1C | Player collision classification, shallow-water/bridge handling, portals, steps, slopes and wall sliding | Merged by PR #34; merge commit `934bf35ad34c2dcf4fc256a03ec00b74ac992beb` |
| 1D | Native swimming, scuba/oxygen/drowning, jetpack and crouch; keep custom ladder extension distinct | Merged by PR #37; merge commit `7e22b8a65f96caeca9456788f3276e28ac0abf2c`; save format 8 was extended in the stacked branch |
| 1E | Source-timed fall damage/quick-kill, hostile floor-sprite knockback, movement locks, death and respawn | Merged by PR #38; merge commit `116a28b9b7286b9f39f8eae91bd435da0951da49`; current NeoBuild save format is version 9 and reads versions 7 and 8 |
| Follow-up | Native DMO input must use the same verified movement semantics | Not implemented; the demo bridge still has a separate 26 Hz step |

PR #34, #37 and #38 are closed as merged. The final Part 1E integration
matrix is running on merge commit `116a28b9b7286b9f39f8eae91bd435da0951da49`; at this update it has 17
successful checks, 5 in progress and 3 skipped. The previous individual
child-head runs were cancelled as the stacked branches advanced, so do not
turn those partial runs into a claim of full platform success.

The merged baseline is not full original Build/Duke3D parity. Floating-point
collision, missing wall-aligned sprite collision, incomplete moving-sector
carry/pusher behavior, a player-local fall-damage random seed, the absent
toilet-specific transporter interaction, incomplete landing/death
audio/palette/animation, unmatched camera/eye-height traces and DMO cadence
remain follow-up gaps. The ladder profile is a NeoBuild extension.

## Dependency order at a glance

```text
Reference harness and baseline
          |
          v
File formats, editions, native DMO
          |
          v
Original CON parser and runtime
          |
          v
Gameplay simulation
  |        |          |
  |        |          +-- actors, weapons, progression
  |        +------------- world interactions
  +---------------------- player physics
          |
          +------------------------------+
          |                              |
          v                              v
Build renderer parity              HUD, menus and audio
          |                              |
          +---------------+--------------+
                          v
              Save/load and multiplayer
                          |
                          v
              Edition-wide parity gate
```

Renderer groundwork and matched capture tooling can proceed in parallel with CON/gameplay work once the map/world-state interfaces are understood. Do not postpone collecting original reference captures until the end.

## Priority 0 — Create a repeatable parity harness

**Why first:** without a repeatable baseline, visual similarity and gameplay behavior are judged by memory and intuition. Every later phase needs a way to prove whether a change improved or regressed compatibility.

### Required work

- Inventory the available original data sets and identify exact versions: shareware 1.1, registered 1.3D and Atomic 1.5.
- Record the executable/data provenance for each reference setup. Keep the v1.5 source archive separate from the v1.1 shareware data.
- Define a set of canonical maps and test scenes: simple room, adjacent sectors/portals, sloped floor/ceiling, masked wall, parallax sky, sprite-heavy scene, moving sector, water, doors, switch, representative enemy encounter and boss encounter.
- For each capture, record edition, map, resolution, palette, player position, angle, horizon, screen size, detail/shadow/tilt settings, input sequence and relevant game settings.
- Capture the original game and NeoBuild at matched conditions. Store only allowed screenshots/video/reference metadata; do not commit copyrighted game assets or source.
- Add deterministic input traces for repeatable player, weapon, interaction and enemy tests. Record seeds and random-state assumptions where available.
- Keep one parity matrix in [PARITY_STATUS.md](PARITY_STATUS.md), with explicit states: **missing**, **implemented but unverified**, **tested against original**, and **known mismatch**. Do not create competing subsystem or project-wide parity scorecards.

### Exit criteria

- Another developer can reproduce each canonical capture and test.
- Each known discrepancy has a reference, reproduction steps and a named subsystem.
- The parity audit links to the test/capture proving any item marked as tested.

## Priority 1 — Fix DMO generation compatibility and edition/resource correctness (resumed after player physics)

**This is the next implementation task now that Parts 1A–1E are merged.**

The supplied shareware data **does include** `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO`. The current engine codec does not yet demonstrate compatibility with these early shareware demos. This is a genuine compatibility gap, not a missing-asset issue.

### Important correction to the old DMO notes

The supplied early shareware demos use the Duke3D 1.0/1.1 DMO layout. In that layout, the header is 9 bytes:

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 4 | Tic count (little-endian 32-bit value) |
| 4 | 1 | Episode index; zero represents Episode 1 |
| 5 | 1 | Level/map |
| 6 | 1 | Skill |
| 7 | 2 | Player number/value |

Therefore **byte 4 is not a DMO version byte** in this layout. The previous statement that the supplied samples have “version byte zero” and are merely unknown v27/v116 fixtures is incorrect. Do not reject the files by treating the episode field as a version field.

The legacy per-player input record is 10 bytes in the documented early format: signed 16-bit movement X, signed 16-bit movement Y, signed 16-bit turn value and a 32-bit action mask. This is not the same representation as the current engine's 12-byte v27/v116 record. Build an explicit legacy decoder and adapt the data deliberately; do not reinterpret the old records as the newer structure.

### Required investigation before implementation

1. Inspect `src/Engine/Systems/BuildDemoSystem.h/.cpp`, its tests and the `BuildDmoInput` bridge used by Duke3D.
2. Inspect the three actual shareware demo files from the supplied data set. Preserve them as external test inputs or legally distributable fixtures only if their redistribution rights are clear; otherwise test against the user's local data directory.
3. Verify the exact old header and record fields against the available source/reference material and sample bytes.
4. Verify the compression and delta-record rules, block boundaries, player ordering and end-of-demo behavior. Do not assume a stream is a flat array of records.
5. Resolve the tic rate from the correct 1.0/1.1 source behavior or a controlled playback measurement. Public DMO descriptions disagree on timing; do not hardcode 26 or 30 Hz from an unverified secondary description.
6. Check whether early multi-level demos use special tic-count/header behavior, including a zero count, and implement it only with source or fixture evidence.
7. Audit later DMO generations separately. Public format descriptions distinguish a 1.3D header from the later extended header and differ on the exact version mapping/size. The current implementation's v27/v116 and 675-byte-header assumptions must be checked against the actual target source before changing labels or claiming 1.5 compatibility. In particular, independently verify the v116/v117 mapping rather than changing it based only on an online format table.

### Implementation requirements

- Make format detection structural and version-aware. Do not use one ambiguous offset as a version marker across all generations.
- Keep one engine-owned `BuildDemoSystem`; add generation-specific header/record parsers behind that service.
- Keep bounded reads, file-size limits, overflow checks, malformed-block rejection and clear diagnostics.
- Preserve native `.DMO` only. Do not resurrect `.D3D`.
- Translate old movement, turn and action-mask fields into the current adapter without silently dropping bits. Document any action that the current simulation cannot yet reproduce.
- Keep recording and playback paths separate from the title attract controller.
- Validate both file decoding and simulation playback. A successfully parsed demo is not proof of deterministic original-Build playback.

### Tests and acceptance criteria

- Parse all three supplied shareware demos with the correct early-format header interpretation.
- Test exact header fields and bounds; reject truncated, malformed and impossible values.
- Test old 10-byte record decoding, signed values, action masks and player indexing.
- Test compression/delta block boundaries, empty/zero-tic behavior if valid, and end-of-stream handling.
- Test the engine service and game input bridge, including unhandled action bits.
- Test the title attract path using the actual shareware demo files. Keep the current 45-second attract behavior documented as an intentional menu feature unless original-source evidence establishes it as original behavior; the consulted v1.5 source path currently has automatic demo playback disabled.
- Add later-generation golden fixtures only when their exact source version/provenance is known.
- Update `doc/DUKE3D_DEMO_PARITY_2026-12-02.md` and this roadmap with the precise formats that have actually passed.

### Suggested PR boundary

A focused PR should implement legacy 1.0/1.1 DMO parsing and test it against the three included shareware demos. Do not combine it with a broad rewrite of the renderer or actor system.

## Priority 2 — Implement original CON language compatibility

**This is the largest architectural priority after the immediate DMO compatibility fix.**

The current `DUKE3D.SCRIPT` format is a NeoBuild-specific mini-language. It is not compatible with original `GAME.CON`, `USER.CON`, actor definitions or the original CON event model. As long as this remains the game-rules interface, manually adding C++ approximations will continue to diverge from Duke3D.

### Required components

- Lexer/tokenizer with correct comments, strings, numeric literals and line diagnostics.
- Parser for the original CON syntax, including the required directives, definitions, actor blocks, state blocks, events and control flow.
- Runtime representation for game variables, per-player variables, per-actor variables, tile/actor metadata and user-defined states.
- Execution engine with the correct ordering and context for game events, actor events, map startup, ticks, use, pickup, damage, death and other relevant events.
- Original instruction/operator coverage required by the target `GAME.CON` and `USER.CON` files, with explicit reporting for unsupported syntax.
- Correct actor state/action dispatch, sound/quote/weapon/spawn/kill/activate operations and map-specific CON behavior.
- Loading from the mounted game data at runtime. Do not copy or vendor copyrighted CON scripts into the repository.

### Implementation approach

1. Inventory every command, directive and event used by each target edition's original CON files.
2. Build a compatibility matrix from actual scripts, not from a guessed language subset.
3. Implement parsing independently of execution so syntax coverage can be tested.
4. Add focused parser tests for tokens, expressions, nested blocks, labels/states and invalid input.
5. Add runtime tests for variables, event order, control flow, actor context and state changes.
6. Execute the real user-supplied CON files in integration tests, and report unsupported commands with file/line context.
7. Only then migrate existing custom `DUKE3D.SCRIPT` behavior into the compatible runtime or remove the custom format. Do not maintain two competing sources of game rules indefinitely.

### Exit criteria

- Original edition-matched CON files parse without silently ignored directives.
- Every instruction used by stock scripts is implemented or explicitly identified as a remaining gap.
- Event ordering and representative actor/map behavior match original reference traces.
- No custom script path masks failures in original CON execution.

## Priority 3 — Reproduce gameplay simulation

Build this on top of the CON runtime and a stable world-state model. Avoid expanding overlapping approximations in `Duke3DActorSystem`, `Duke3DWorldSimulation` and `Duke3DPlayerController` without first defining which system owns each rule.

### 3A. Player physics and movement

The initial source-referenced movement baseline is implemented and merged in
Parts 1A–1E. Do not restart this as a broad rewrite. Continue only with narrow,
evidence-driven follow-ups.

Remaining work:
- replace the floating-point wall-distance/circle movement approximation with
  original-compatible fixed-point Build collision behavior where required;
- implement wall-aligned sprite collision and complete moving-sector,
  elevator, operator and pusher carry behavior;
- connect fall damage to the shared engine random stream without changing the
  ordering of other original random consumers;
- add the original toilet interaction before implementing its
  `transporter_hold` timing; do not apply that timing to every teleporter;
- finish landing/death audio, palette and animation feedback;
- reconcile the DMO input bridge with the live 30 Hz movement clock;
- compare player eye-height, camera and movement traces against a matched
  original executable capture. Keep the custom ladder extension clearly
  separate from Atomic v1.5 parity.

Each follow-up must name a source/reference behavior, a reproducible input
trace and a regression assertion. The current player save format is NeoBuild
version 9; it is not an original Duke3D save format.

### 3B. Weapons, projectiles and inventory

Implement exact weapon behavior from the original rule model:
- weapon ownership and selection, ammo consumption and switching;
- firing frames, repeat delays, reload and holster behavior;
- projectile spawn position, velocity, collision, lifetime and impact;
- hitscan, spread, damage, knockback and damage attribution;
- weapon-specific effects, sounds and status changes;
- inventory activation, timing, depletion and visual feedback.

Tests should cover each weapon independently, then weapon changes during movement and damage sequences.

### 3C. World interactions

Implement original sector/wall/tag behaviors rather than a small set of generic rules:
- doors, sliding doors, elevators and lifts;
- switches, access cards and locked doors;
- moving sectors, crushers, rotating sectors and platforms;
- transporters, forcefields, mirrors, water and damage sectors;
- breakable walls/scenery, explosive props and debris;
- secrets, exits, level transitions and map-specific scripted actions.

Keep geometry movement, player effects, actor effects and CON event dispatch in a clearly defined order.

### 3D. Actors, enemies and bosses

Replace generic tile-driven approximations with individually defined actor behavior driven by CON and the runtime:
- per-actor state machines and animation frame/timing;
- detection, movement, pathing and target selection;
- attacks, projectiles, melee, damage response and knockback;
- pain, stun, flee, death, gibs and respawn rules where applicable;
- pickups, props, decorations and interactive objects;
- individual boss behavior, projectiles, phases and encounter completion.

Do not call the actor system complete because each tile has a generic health/damage record. Verify each stock actor family and boss against reference scenarios.

### 3E. Progression and game rules

Cover episode/level progression, skill behavior, score, secrets, keys, inventory, player quotes, game-over, end-of-level and bonus sequences. Validate all stock maps in each edition rather than relying only on E1L1.

### Exit criteria for gameplay

- Original CON scripts drive the gameplay rules.
- Deterministic input traces produce matching player/world/actor state transitions where deterministic comparison is possible.
- Representative movement, weapon, interaction, enemy and boss scenarios match reference recordings.
- No broad C++ fallback rules silently replace unsupported stock script behavior.

## Priority 4 — Build renderer parity

Renderer work can proceed in parallel with priorities 2–3 once the test harness and map/world-state interface are stable. The current renderer is an OpenGL geometry and portal-scissor approximation; it is not the original BUILD visibility/drawing pipeline and is not bit-exact.

### Required areas

- sector and wall visibility traversal/order and wall-bunch behavior;
- portal visibility intervals and clipping;
- upper/lower/masked wall bands and edge joins;
- slopes and floor/ceiling relative alignment, rotation, flipping and panning;
- parallax sky segmentation, orientation and scale;
- sprite sorting, alignment, anchoring, clipping and transparency;
- translucency, masked textures, mirrors and special walls;
- palette lookup, shade, visibility/fog and color behavior;
- screen-size/view-window and status-bar composition;
- camera roll/screen tilting, floor shadows and detail controls.

### Method

- Use canonical scenes captured in Priority 0.
- Compare original and NeoBuild at identical resolution, palette, camera, map and settings.
- Isolate one renderer rule at a time; add a regression image or numeric test for every correction.
- Use pixel diffs and region-based comparison, while accounting for intentional differences such as host window decorations.
- Verify both software/compatibility paths and target platform GL behavior where supported.
- Do not infer correctness from a scene that has no portals, slopes, masked walls or overlapping sprites.

### Exit criteria

A renderer feature is only “tested against original” when matched captures and the test conditions are stored and reviewed. Do not call the renderer pixel-identical based on source inspection or CI compilation alone.

## Priority 5 — Complete HUD, menus and audio

These systems are visible and important, but finishing them before the simulation and renderer foundations risks repeatedly rewriting presentation code.

### HUD and weapon presentation

- full status bar, face states and reactions;
- correct weapon hand/view model frames and timing for every weapon;
- ammo, health, armor, keys, inventory and consumables;
- crosshair, messages, quotes, pickup/secret notifications;
- damage, drowning, steroids, night vision and other view effects;
- screen-size and status-bar layout behavior.

### Menus and title presentation

The project has substantial menu work already; consult the menu/options documents before changing it. Finish:
- exact main/pause/options/sounds/episode/skill/save/load navigation;
- shareware How to Order versus registered/Atomic Help behavior;
- title/intro/credits/help sequence, fonts, tiles, cursor, sound and timing;
- menu sounds and voice cues, keyboard/mouse navigation and screen transitions;
- shareware DEMO1/2/3 title attract playback through the corrected legacy DMO decoder;
- registered/Atomic `LOGO.ANM` playback using real user-provided data for visual validation. Its absence from the repository is intentional and is not a reason to add a fake commercial asset.

### Audio

The initial `SOUNDS.C` / `SOUNDEFS.H` sound-bank work was merged by PR #43
on 2026-12-04. Read [DUKE3D_SOUND_EFFECTS.md](DUKE3D_SOUND_EFFECTS.md) for
implementation details, and [PARITY_STATUS.md](PARITY_STATUS.md) for its
remaining game-level parity gaps. Do not treat the merged sound bank as full
original audio coverage.

- The engine already decodes PCM WAV and Creative VOC, mixes software voices,
  steals lower-priority voices when required, and provides 3D stereo panning.
- The Duke3D sound bank now applies legacy `DEFS.CON` / `USER.CON` pitch,
  priority, flag and distance-offset fields to numbered sounds and mapped aliases.
- Alias and numbered playback share the same voice manager. Player voice,
  parental lock, ambience, loop, global-distance and direct-2D flags are handled.
- Actor pain/death, enemy projectile fire/impact, weapon impact/explosion and
  map ambience triggers now pass source positions; range-loop emitters update
  their pan as the listener moves.
- The sound bank follows Atomic 1.5's split between positional `xyzsound`
  behavior (four instances per sound number, owner replacement, positional
  player-voice channel) and direct `sound()` playback (engine-wide mixer cap).
- Remaining work: audit all CON/map/actor/menu sound events against the original,
  check exact sound-ID/edition coverage with shareware, registered and Atomic data,
  and compare real runtime attenuation and audio timing. The current tests use
  synthetic WAV data, not bundled commercial recordings.
- MIDI is a separate service: Standard MIDI playback already uses the required
  engine FluidSynth backend. Compare map selection, sequencing, SoundFont timbre
  and timing; never add a fallback synthesizer.

### Adult Mode / Parental Lock boundary

Current tests cover password state transitions and the three known interactive picture-wall substitutions, plus USER.CON sound definitions carrying the legacy lockout flag. This is not complete censorship of all adult artwork, animation or scripted effects. Audit all original content paths before claiming full Parental Lock parity.

## Priority 6 — Save games and multiplayer

Only tackle this after the world, script, actor and player state models are sufficiently stable to serialize and synchronize.

- identify original save-game format and edition differences;
- serialize all required player, world, sector, wall, actor, script and random state;
- support load-time resource and map validation with clear errors;
- compare resumed game state to original reference saves;
- only then implement original-compatible multiplayer session rules, synchronization, prediction/authority, player state, menus and network demo behavior.

The current custom save implementation is not original save compatibility. Original-compatible multiplayer/network play is not currently present. Do not promote either to “supported” without end-to-end evidence.

## Priority 7 — Edition-wide verification and 1:1 acceptance gate

Use separate matching data installations:

| Edition | Required coverage |
|---|---|
| Shareware 1.1 | All supplied maps, original menus/How to Order, shareware resources, DEMO1/2/3, weapons/actors present in this edition |
| Registered 1.3D | Registered maps and resources, correct menu/help, original scripts and DMO format for the version |
| Atomic 1.5 | Atomic maps/content, Atomic-only behavior, LOGO.ANM, actors/weapons/scripts and correct DMO format |

The full acceptance gate requires:
- every original map starts and can be completed at each supported skill where applicable;
- all stock resources are loaded from the matching edition, with no cross-edition fallback;
- stock CON files parse and execute with no silently ignored commands;
- player movement, weapons, interactions, enemies, bosses, inventory and progression have reference tests;
- matched renderer captures cover all major geometry and sprite cases;
- HUD, menus, intro, help, credits, sound and music timing are verified;
- native DMO files parse and playback is validated separately from deterministic simulation;
- save/load compatibility is proven if claimed;
- multiplayer/network compatibility is proven if claimed;
- all supported platform/architecture CI jobs pass on the exact current commit;
- every remaining unsupported feature is explicitly listed.

Only when these gates are met may the project describe the supported edition scope as 1:1. If a subsystem or edition is not verified, state that limitation.

## Suggested PR sequence

Keep each PR narrow enough to review and test independently:

| PR | Scope | Acceptance condition |
|---:|---|---|
| 1 | Parity harness and legacy shareware DMO compatibility | Three supplied 1.1 demos parse; old records and title-attract path are tested |
| 2 | CON lexer/parser foundation | Original edition-matched CON files parse with diagnostics and coverage report |
| 3 | CON runtime and original event execution | Stock script instructions/events used by the selected edition execute correctly |
| 4 | Weapons and inventory simulation | Reference traces for firing, damage, ammo, inventory and weapon state pass |
| 5 | World interactions and progression | Doors, switches, moving sectors, secrets and exits match reference scenarios |
| 6 | Actor and boss behavior | Individual stock actor/boss behaviors and state timing are implemented and tested |
| 7 | Build renderer parity | Canonical matched scenes pass review and regression checks |
| 8 | HUD, menus and audio completion | Full presentation is source-referenced and runtime-compared |
| 9 | Save/load compatibility | Original save fixtures load and resume correctly, if included in the support target |
| 10 | Multiplayer and final edition matrix | End-to-end compatibility is demonstrated or explicitly left unsupported |

The PR numbering is a planning sequence, not a requirement to wait for one entire subsystem to finish before independent renderer capture/test work can begin.

## Immediate task card for the next coding agent

**Current task: implement the Duke3D 1.0/1.1 shareware DMO reader** in the
engine-owned `BuildDemoSystem`. Player physics Parts 1A–1E are merged; do not
start another broad movement rewrite while this file-format compatibility gap
remains unresolved.

1. Refresh `main`, read the DMO notes in this roadmap and
   `DUKE3D_DEMO_PARITY_2026-12-02.md`, then inspect the current
   `BuildDemoSystem`, its tests and the Duke3D input bridge.
2. Inspect the three supplied shareware demos (or the user's local data files).
   Confirm the early 9-byte header: offset 4 is the episode index, not a
   version byte. Confirm the old 10-byte per-player input record.
3. Determine compression/delta blocks, player ordering, tic count semantics,
   end-of-demo behavior and tic rate from source and actual file evidence.
   Do not assume a flat record array or blindly reuse the newer 12-byte codec.
4. Add a separate legacy decoder to the engine-owned demo service. Adapt each
   decoded input field deliberately to the current game bridge and report any
   action bit the simulation cannot yet represent.
5. Test all three shareware demos, malformed/truncated inputs, block and record
   boundaries, zero/empty cases when evidence says they are valid, and
   end-of-stream handling.
6. Validate title-attract playback with the actual shareware samples. Keep
   playback parsing separate from a claim of deterministic original-Build
   simulation; confirm the 26 Hz/30 Hz timing boundary.
7. Inspect later DMO v27/v116 header/version handling against the exact source
   version and a known-good fixture before changing existing codec behavior.
8. Run focused tests and then the relevant platform matrix. Continue independent
   work while CI runs, inspect exact-head failures and do not report a pass
   before the jobs complete.
9. Update the DMO technical note, this roadmap when the task sequence changes,
   `PARITY_STATUS.md`, `PROGRESS.md` and the relevant subsystem reference. Keep
   the one parity scorecard current; do not recreate a second matrix.

**Player-physics boundary:** Parts 1A–1E are merged, but original Build collision
arithmetic, complete moving-sector carry, shared RNG call order, toilet-specific
transporter behavior, complete landing/death presentation and DMO timing remain
unresolved. Preserve these as explicit follow-ups rather than expanding the
scope of the DMO change.

## Current known code entry points

Paths are a starting index; refresh them against the current tree before coding.

| Area | Entry points |
|---|---|
| Engine DMO | `src/Engine/Systems/BuildDemoSystem.h`, `src/Engine/Systems/BuildDemoSystem.cpp` |
| Game DMO bridge | `src/Games/Duke3D/Gameplay/Duke3DPlayerController.h/.cpp` and the Duke3D game integration that consumes `BuildGameImports::demos` |
| CON approximation to replace/transition | `src/Games/Duke3D/Gameplay/Duke3DScriptRuntime.h/.cpp` |
| Actor approximation | `src/Games/Duke3D/Gameplay/Duke3DActorSystem.h/.cpp` |
| Player simulation | `src/Games/Duke3D/Gameplay/Duke3DPlayerController.h/.cpp` |
| World interactions | `src/Games/Duke3D/Gameplay/Duke3DWorldSimulation.h/.cpp` |
| Renderer | `src/Engine/Renderer/BuildOpenGLRenderer.cpp` and associated Build view/visibility systems |
| Parental Lock | `src/Games/Duke3D/Gameplay/Duke3DParentalLockSystem.cpp`, `Duke3DSettings` and sound-bank handling |
| Licensing | `src/Games/Duke3D/LICENSING.md` |
| Authoritative engine/game parity status | `doc/PARITY_STATUS.md` |

## Change log

- 2026-12-03: Created this agent handoff. Corrected the early shareware DMO interpretation: offset 4 is the episode field for the 1.0/1.1 nine-byte header, not a version byte. Established the recommended dependency order and the immediate legacy-DMO task.
