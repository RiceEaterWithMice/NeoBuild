# NeoBuild parity status and implementation roadmap

Last updated: 2026-12-04

This is the single authoritative summary of what NeoBuild implements at the **engine level** and what each **game module** implements at the **game level**. Use this document whenever asking whether the project, engine, Duke3D or KenBuild is “at parity”.

## The important distinction

NeoBuild has two separate compatibility targets:

1. **Engine-level compatibility:** Does the shared engine reproduce the behavior and edge cases of the original BUILD engine?
2. **Game-level compatibility:** Does a game module reproduce the original game's rules, data handling, presentation and behavior while using the shared engine?

These are not interchangeable. An engine audio mixer can be implemented while Duke3D sound behavior remains incomplete. A Duke3D menu can use original ART tiles while the shared renderer remains different from the original BUILD renderer. An engine-owned DMO reader does not prove that the game simulation reproduces an original demo deterministically.

A third, separate signal is **build/test health**. Passing CI proves that the configured targets build and their automated tests pass. It does not prove original-engine or original-game parity.

## Overall status

| Target | Current assessment | What that means |
|---|---|---|
| NeoBuild engine | **Build-style engine foundation; not 1:1 BUILD parity** | The host, module SDK, resource, geometry, rendering and system foundations exist, but several shared systems are intentionally new or still differ from original BUILD behavior. |
| Duke3D module | **Partial development port; not 1:1 with any edition** | Many original behaviors have source-referenced implementations, but core gameplay, CON execution, renderer behavior, sound coverage, demos, saves and multiplayer still have gaps. |
| KenBuild module | **Partial gameplay port** | A real module and a documented gameplay slice exist; major game systems remain unimplemented. |
| CI/platform support | **Separate engineering measure** | Build and test results must be read from the exact current commit and workflow matrix. They are not a parity grade. |

There is no meaningful single project-wide parity percentage. The engine and each game module need independent status rows.

## What the status labels mean

- **Implemented:** A code path exists and is used by the project. This does not automatically mean it matches the original.
- **Partial:** Some original responsibilities are implemented, but known behavior or coverage is missing.
- **Unverified:** Implementation and synthetic tests exist, but matching original data or original-executable comparisons have not established compatibility.
- **Not compatible:** A project-specific replacement exists, but it does not implement the original format or behavior.
- **Missing:** The functionality is not implemented.
- **Reference-verified:** The specific behavior has been compared with the matching original edition using reproducible fixtures, traces or captures. Use this label narrowly; it does not certify neighboring features.

A subsystem can be implemented and still be Partial or Unverified for parity.

## 1. Engine-level status

The engine is a modular, C++17, BUILD-style runtime. It is not a complete reproduction of the original BUILD engine.

| Engine area | Current implementation | Engine-level assessment |
|---|---|---|
| Host, lifecycle and game-module SDK | Standalone BuildEngine host, versioned BuildGame SDK (API 6), dynamic game-module loading, typed import/export service objects and separate host/game ownership | **Implemented foundation.** This is NeoBuild's architecture, not an original BUILD executable/API compatibility layer. |
| Filesystem and archives | Loose files, GRP mounting, case-aware lookup and archive entry access | **Implemented subset.** Additional legacy filesystem behavior and corpus-wide compatibility are not claimed. |
| Compression and resource formats | Bounded BUILD LZW decoding, raw-form block encoding, ART v1 tiles, BUILD v7 maps, palettes/lookups/tables and a KVX parser/mesh path | **Partial.** Supported formats and paths are explicit; the raw block encoder does not claim dictionary-compressed output, and full format-edge compatibility is not established. |
| Geometry and collision | Sector/wall queries, slopes, visibility, hitscan, clipmove/pushmove-style movement and sprite collision | **Partial; not bit-exact.** Floating-point geometry and swept-radius approximations differ from original fixed-point clipping on difficult edge cases. |
| Renderer | Optional OpenGL 3.3 core renderer, portal scissors, sector surfaces, masked walls, sprites, parallax, mirrors and voxel meshes | **Partial; not bit-exact.** Its portal scanner is a new per-column interval solver, not the original BUILD VSP/most-buffer/wall-bunch renderer. Wall mapping, clipping, cstat cases, voxel shading and real-GPU output still require comparison. |
| Audio services | Software voice mixer, WAV/VOC decoding, per-voice gain/pan/pitch/loop/priority, 3D panning and Standard MIDI through required FluidSynth | **Implemented service; original audio parity unverified.** This is a reusable engine service, not proof of exact MultiVoc, pitch-table, OPL or General MIDI output. |
| Demo service | Engine-owned single-player DMO recording/playback service; the separate NeoBuild-only .D3D replay format was removed | **Partial.** The current newer stream path does not read the early Duke3D 1.0/1.1 shareware DMO layout. Playback through the current game simulation is not deterministic original-Build simulation. |
| Networking | Reliable UDP transport with sequence/acknowledgement tracking, retransmission and local loopback tests | **Partial; interoperability unverified.** Original BUILD peer compatibility, packet-loss behavior, NAT and full multiplayer sessions are not established. |
| Platform layer and CI | Windows, Linux, macOS and BSD build/test workflows across selected x86/x64/ARM targets | **Build support, not parity.** Cross-compiled or headless CI does not prove graphics drivers, audio devices or input devices work on every target. Windows ARM32 is compile-only; Linux x86/ARM32 and BSD ARM64 use emulation. |
| Developer tools and editor | ImGui overlay/console, platform tools and a separate BUILD map editor | **Project tooling.** These are development capabilities, not original BUILD engine parity criteria. |

**Engine-level conclusion:** NeoBuild has a working modular engine foundation with many useful BUILD concepts and formats. It is not currently at 1:1 parity with the original BUILD engine.

Detailed engine implementation and limitations are documented in [ENGINE_GUIDE.md](../src/ENGINE_GUIDE.md) and [ARCHITECTURE.md](../src/ARCHITECTURE.md).

## 2. Game-level status

### Duke Nukem 3D

The Duke3D module is an independently implemented game module built on the engine services. Its status must be judged against a specific original edition and its matching data.

| Original game area | Current implementation | Game-level assessment |
|---|---|---|
| Edition and resources | Edition selection, strict resource checks and shareware GRP integration. The supplied shareware data has been exercised across E1L1–E1L6 for content loading and module startup. | **Partial.** That evidence covers the supplied shareware data and tested startup paths; it does not certify all registered 1.3D or Atomic 1.5 maps and behavior. |
| Original CON runtime (GAMEDEF.C) | NeoBuild-specific DUKE3D.SCRIPT event format | **Not compatible.** This is not the original CON language or complete GAME.CON/USER.CON runtime. |
| Player (PLAYER.C) | Physics Parts 1A–1E are merged: horizontal momentum, jump/fall, collision/traversal, swimming/scuba/jetpack/crouch, fall reactions, knockback and death/respawn locks | **Partial.** Floating-point collision, wall-aligned sprite collision, full moving-sector carry, shared RNG order, toilet transporter behavior, full landing/death presentation and DMO cadence remain gaps. Ladder traversal is a NeoBuild extension. |
| Actors and bosses (ACTORS.C) | Configurable starter actors, simple state behavior and projectiles | **Major gap.** Full enemy/boss AI, animations, attack patterns and damage/reaction behavior are not reproduced. |
| Weapons and inventory | Weapon state, hitscan/projectile framework and a set of pickups/inventory items | **Partial.** Damage, timing, spread, projectile physics, complete weapon animations and original inventory coverage are not measured/reproduced. |
| World setup and interactions (PREMAP.C/SECTOR.C) | Tag-driven doors, switches, movement, exits, hazards and map-event handling | **Major gap.** Many original sector, moving geometry, map-specific and scripted interactions remain absent or simplified. |
| Menus and title presentation (MENUES.C) | Main/pause menus, edition-aware Help/How to Order, ART-backed pages, ten-row Options, Sounds controls and password flow | **Partial.** Content filtering, exact timing/navigation, full content and pixel-identical presentation are not established. |
| HUD and weapon presentation | Tile-backed status display and basic idle/fire weapon views | **Major gap.** Original face states, hand animations, full status updates, messages, damage overlays and remaining view effects are incomplete. |
| Sound effects (SOUNDS.C/SOUNDEFS.H) | PR #43 merged: legacy sound definitions/metadata, aliases, owned voices, priority stealing, eight-voice Duke3D mixer cap, positional panning/range/occlusion/water pitch and event-driven MUSICANDSFX lotag/hitag handling | **Partial.** Full original CON/actor/menu trigger coverage, exact pitch/mixer behavior and matched sound comparisons across editions remain outstanding. |
| Music | Map-to-MIDI selection and Standard MIDI playback through the engine's required FluidSynth backend | **Partial/unverified.** SoundFont-dependent timbre, map coverage, timing and original output comparisons remain open. FluidSynth is not a sound-effects fallback. |
| ANM intro playback (ANIMLIB.C) | Engine-owned bounded LPF/ANIM decoder and indexed-palette player integrated with registered/Atomic startup | **Implemented path; real-asset parity unverified.** Current regression fixtures are synthetic; genuine registered/Atomic LOGO.ANM output, palette and timing need matched runtime comparison. |
| Demos and save games | Engine-owned newer single-player DMO stream path; NeoBuild-specific save system | **Partial / not original-save compatible.** Early shareware 1.0/1.1 DMO files are unsupported; deterministic original simulation, multiplayer demos and original save compatibility are not established. |
| Multiplayer | No original-compatible session/gameplay implementation | **Missing.** |

**Duke3D conclusion:** The module is a substantial but incomplete development port. It is not 1:1 with shareware 1.1, registered 1.3D or Atomic 1.5. Passing the current gameplay tests or loading a map does not change that assessment.

### KenBuild

KenBuild is a real, separately loaded module with a limited gameplay slice, including movement, selected sector triggers/doors, switches, AL interaction, pickups/respawning, water fountains and a basic HUD.

**Assessment: Partial.** Weapons/projectiles, enemy AI and status simulation, remaining sector-tag families, original .KDM music, save/load, complete HUD/OSD and .def processing remain outstanding. The SampleGame module is only a loader/SDK regression target.

## 3. Why engine and game statuses differ

Use these examples to classify future work correctly:

| Feature | Engine-level question | Game-level question |
|---|---|---|
| Sound effects | Can BuildAudio decode and mix sounds, control voices and provide spatial audio? | Does Duke3D trigger the correct sound ID with original source, priority, pitch, flags and timing in every relevant game event? |
| Rendering | Can the shared renderer draw BUILD-style sectors, walls, sprites and portals? | Does Duke3D reproduce its original maps, HUD, menus, effects and visual timing? |
| Demo playback | Can BuildDemoSystem parse and record a supported DMO stream? | Does the selected Duke3D edition use the correct header/record layout and does the game simulation reproduce the recorded original behavior? |
| Collision | Does the engine provide geometry and movement queries? | Does Duke3D apply the correct player/actor dimensions, movement rules and source timing? |

A game module must not duplicate engine-owned infrastructure merely to close a game-level gap. Conversely, implementing an engine service does not close the game's behavior gap automatically.

## 4. Recommended implementation order

The next implementation target after the merged player-physics work is the **early Duke3D 1.0/1.1 shareware DMO reader** in the engine-owned BuildDemoSystem. The supplied shareware DEMO1/2/3 files use a distinct nine-byte header; byte 4 is the episode index, not a version byte. Keep this decoder separate from the newer stream parser and verify its records, compression and timing against the actual files.

After that, continue in this order:

1. Establish repeatable original-versus-NeoBuild capture fixtures for each supported edition. Keep shareware 1.1, registered 1.3D and Atomic 1.5 data separate.
2. Implement the original CON parser and runtime required by the target edition. Do not present DUKE3D.SCRIPT as CON compatibility.
3. Expand game simulation: actors, bosses, weapons, inventory, sector interactions and map-specific behavior, with source-backed tests.
4. Advance shared engine renderer and collision fidelity using matched reference scenes and traces. This work can proceed alongside CON/gameplay work when dependencies are clear.
5. Complete HUD, menus and sound-event coverage; compare real audio/visual output with the original executable.
6. Establish original save/demo compatibility and multiplayer only when their formats and behavior have fixtures and end-to-end evidence.
7. Run the full edition acceptance matrix and keep unsupported features explicit.

## 5. Rules for claiming parity

Do not mark a system Reference-verified based only on source reading, synthetic tests, a successful build, a smoke test or a successful map load.

A reference-verified claim needs:
- the exact original edition and matching user-owned data/executable identified;
- reproducible input, map, settings, camera and timing conditions where relevant;
- a reference capture, trace or known-good file fixture;
- a corresponding NeoBuild result and a reviewed comparison;
- regression coverage for the observed behavior;
- clear scope: the verified behavior must not imply that its entire source module is complete.

The final 1:1 claim is edition-specific. Shareware 1.1 evidence does not certify registered 1.3D or Atomic 1.5. A subsystem can be marked complete only within a clearly stated scope, with unsupported edge cases and platforms listed.

## 6. Detailed technical references

These documents contain implementation details and evidence for their subsystem. They are not competing overall parity scorecards:

- [Engine architecture](../src/ARCHITECTURE.md)
- [Engine developer guide](../src/ENGINE_GUIDE.md)
- [Duke3D module implementation details](../src/Games/Duke3D/PORT_STATUS.md)
- [Duke3D sound effects and voice management](DUKE3D_SOUND_EFFECTS.md)
- [Duke3D native DMO format notes](DUKE3D_DEMO_PARITY_2026-12-02.md)
- [ANM format and engine playback](ANM_FORMAT_AND_PLAYBACK.md)
- [Player physics work log](DUKE3D_PLAYER_PHYSICS_2026-12-03.md)
- [Platform and CPU support](PLATFORM_SUPPORT.md)
- [Chronological implementation history](PROGRESS.md)
- [Project architecture and contributor preferences](PROJECT_MEMORY.md)

When these detailed documents disagree with the engine/game assessment in this file, update this file and the subsystem notes in the same change.