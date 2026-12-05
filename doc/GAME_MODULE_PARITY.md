# Game module parity

Last updated: 2026-12-04

## Scope

This document scores game-specific behavior implemented by modules loaded through BuildGameSDK. Shared renderer, geometry, audio, resource and host service fidelity is scored separately in ENGINE_PARITY.md.

**Overall status: the game modules are incomplete ports. No module is currently 1:1 with its original game.**

## Status meanings

- **Implemented slice:** the code path exists and is covered by project tests. It is not automatically a match for the original.
- **Partial:** some original responsibilities are present, but known behavior or coverage is missing.
- **Unverified:** synthetic tests or source review exist, but matching original assets or original-executable comparison has not established the result.
- **Not compatible:** a NeoBuild-specific replacement exists instead of the original language, format or behavior.
- **Missing:** the feature is not implemented.
- **Reference-verified:** only the exact behavior, edition, input and conditions that were compared with original output. This label must not be generalized to a whole subsystem.

## Duke Nukem 3D

Duke3DGame is an independently implemented module using engine services. It does not compile or translate the original Duke3D game source files. Original game assets are supplied by the user and are not bundled.

**Overall status: substantial playable development foundation; not 1:1 with shareware 1.1, registered 1.3D or Atomic 1.5.**

### Edition and data coverage

| Edition | Evidence currently available | Assessment |
|---|---|---|
| Shareware 1.1 | The supplied shareware GRP has passed content checks and the real module startup/integration path for E1L1–E1L6, including resource loading and gameplay-system initialization. | **Verified startup/content slice only.** It does not prove every map, event or gameplay behavior matches the original. The three stock shareware demos remain unsupported by the current DMO reader. |
| Registered 1.3D | Edition selection and synthetic module fixtures exist. Matching full registered assets have not been used for complete acceptance. | **Unverified.** |
| Atomic 1.5 | Edition selection, synthetic registered/Atomic startup fixtures and source-referenced behavior exist. Real commercial data and executable comparisons have not completed. | **Unverified.** |

Keep edition data separate. Never claim that shareware testing validates registered or Atomic content.

### Duke3D subsystem status

| Original area | Current implementation | Game-level assessment |
|---|---|---|
| Original CON runtime (GAMEDEF.C) | New bounded DUKE3D.SCRIPT event format for map start, use, actor death, pickup and timed events | **Not compatible.** It is not the original CON parser/runtime, preprocessor, instruction set or game-rule system. It has no general expressions, functions, loops or script-created actors. |
| Player (PLAYER.C) | Physics Parts 1A–1E are merged: horizontal momentum; normal jump/fall; movement/collision/traversal; underwater, scuba, oxygen/drowning, jetpack and crouch; fall reactions, knockback, death movement lock and respawn cleanup | **Partial.** Uses floating-point collision, not bit-exact BUILD fixed-point. Wall-aligned sprite collision and full moving-sector carry/pushers remain open. Fall damage uses a player-local random seed, not original shared RNG call order. Toilet-specific transporter behavior, full landing/death sound/palette/animation, matched camera/eye-height traces and DMO timing remain incomplete. Ladder traversal is a NeoBuild extension, not confirmed Atomic v1.5 behavior. |
| Actors and bosses (ACTORS.C) | Configurable starter actor definitions and basic AI/state, projectiles, damage and effects | **Major gap.** Full enemy/boss/friendly behavior, attack timing, animation, reactions, knockback and physics are not reproduced. |
| Weapons and inventory | Weapon ownership/ammo, hitscan and projectile framework, idle/fire view frames, selected pickup/inventory items | **Partial.** Damage, timing, spread, projectile physics and weapon balance are starter values. Reload/equip animations, complete weapon visuals and full original inventory behavior are missing. |
| Map/world (PREMAP.C, SECTOR.C) | Map startup, tagged doors/switches, keys, exits, hazards, moving surfaces and selected object interactions | **Major gap.** Many original tag families, moving sectors, breakables, transporter details and scripted map behaviors are missing or simplified. |
| Menus and title (MENUES.C, PREMAP.C) | Edition-aware main/pause menus, Help/How to Order, ART-backed Help/Credits, ten-row Options, Sounds controls, Parental Lock password flow, Record entry and deferred full-screen LOADSCREEN transition before map/save loading | **Partial.** Navigation and artwork are substantially implemented, including full-window scaling for the original 320x200 background cards. Shareware data omits retail LOADSCREEN tile 3281 and uses the existing metal panel for transition presentation; registered/Atomic uses the original loading tile. Exact palette fades, timing, all transitions and pixel-identical rendering are not established. The 45-second title-attract demo attempt is an intentional addition; original v1.5 initializes automatic attract playback disabled. |
| HUD and weapon presentation | Tile-backed status display, crosshair, numbers, inventory indicators, messages and basic idle/fire weapon views | **Major gap.** Face states, complete weapon-hand sequences, exact status update rules, damage overlays and remaining original HUD effects are incomplete. |
| Sound effects (SOUNDS.C, SOUNDEFS.H) | PR #43 merged: joins DEFS.CON/USER.CON sound numbers and aliases, metadata inheritance/overrides, pitch/priority/flags, source ownership, priority stealing, eight-voice Duke3D mixer cap, positional pan/range/attenuation/occlusion/water pitch, player voice/parental/ambience gates and MUSICANDSFX lotag/hitag activation | **Partial.** Not every original sound, xyzsound, callsound, CON, actor, menu and map event is integrated. Exact pitch/mixer output and full edition-wide sound-ID coverage need matched reference comparisons. |
| Music | Map-to-MIDI manifest and shareware Episode 1 map mapping; Standard MIDI through the engine's required FluidSynth backend | **Partial/unverified.** Map/track coverage, timing and SoundFont timbre/output have not been compared across editions. FluidSynth is separate from sound effects and has no fallback synthesizer. |
| Intro animation (ANIMLIB.C) | Engine-owned bounded LPF/ANIM decoder/player; Duke3D selects registered/Atomic LOGO.ANM; shareware retains its ART-card sequence | **Implemented path; real-asset result unverified.** Tests use synthetic ANM fixtures. No commercial LOGO.ANM is bundled, so real palette, timing and visual output have not been compared. |
| Demo recording/playback | Engine-owned single-player DMO service, Record menu path and console commands; current newer stream uses a 675-byte extended header, 12-byte records, 2,520-record flush batches and bounded LZW blocks | **Partial.** The implementation's v27/v116 paths are tested with generated fixtures. The supplied shareware 1.0/1.1 DEMO1/2/3 files (9-byte header, 10-byte records) now decode completely in the engine service (E1L2, E1L6, E1L1; 2933/1645/4090 tics) and play from the title attract loop (45 s idle on the main menu; the demos must sit as loose files next to the GRP, they are not GRP entries). Legacy tics run one per 30 Hz physics step through the player's momentum model with the original input units (turn doubled, look halved). The decoded runs still diverge from the originals: in DEMO3 the player leaves the E1L1 start roof within seconds and ends wedged in a shaft, so deterministic playback is not achieved and the cause (collision, start state or another rule) is not yet isolated. Playback adapts input into NeoBuild's simulation; it is not deterministic original-Build playback. Multiplayer demos are unsupported. |
| Save/load | Versioned NeoBuild save format, quick save/load, eight numbered slots and transactional restore | **Not original-compatible.** Current save version 9 is project-specific and does not store all transient gameplay/animation/input state. Original Duke3D save compatibility is not implemented. |
| Multiplayer | No original-compatible game sessions or network gameplay | **Missing.** |

### KenBuild

KenBuildGame is a real, separately loaded module and the primary gameplay example. It uses the original resource conventions, but it is a partial behavior port rather than a complete KenBuild release.

**Implemented slice**
- Startup from nukeland.map, tiles000.art and optional stuff.dat, palette/tables/lookups and voxel files.
- Player start conventions, input, 280 Hz timing basis, three-tick gameplay step, movement-vector conversion, clip movement and basic vertical movement.
- Sector trigger tags 1/2; door tags 6/7/8; wall/sprite switches; AL-to-Evil-AL interaction.
- Health, ammunition and flight pickups with respawn behavior; water-fountain healing.
- Initial HUD/automap and WAVES.KWV pickup/door/switch sounds.

**Major gaps**
- Weapon selection/firing/projectiles, enemy AI and status-list simulation.
- Complete damage/death/rebirth and remaining movement behavior.
- Remaining sector tags including warp, swing, revolve and subway.
- Remaining sound events and original KDM music sequencing.
- Save/load/replay, multiplayer rules, full HUD/OSD and .def processing.
- The current movement and sound paths still use approximations; generated tests are not a substitute for loading and comparing the original data.

SampleBuildGame is a loader/SDK regression module only. It is not a game port.

## Work order

1. **Shareware DMO playback:** the engine reader is done (see `ENGINE_PARITY.md`). Connect decoded legacy input to the title attract path, confirm the tic rate and action bits, and compare simulation playback of all three stock demos. Keep parsing distinct from deterministic game-simulation compatibility.
2. **Original CON support:** build a real lexer/parser/runtime for the selected edition's CON language. Do not expand DUKE3D.SCRIPT and call it CON compatibility.
3. **Gameplay coverage:** expand player edge cases, actors/bosses, weapon timing/damage, inventory, map interactions and progression against reproducible original-game traces.
4. **Presentation and audio:** complete HUD/menu/intro coverage, sound-event auditing and matched visual/audio comparisons. Keep shared renderer fidelity tracked in ENGINE_PARITY.md.
5. **Save games and multiplayer:** identify original formats and behavior first, then implement only with golden fixtures and end-to-end checks.
6. **Edition acceptance:** validate shareware 1.1, registered 1.3D and Atomic 1.5 independently. A release claim must list unsupported features and edition limitations.

## Rules for a parity claim

A passing compile, CTest run, synthetic smoke fixture, successful map load or source inspection alone is not proof of original-game parity.

To mark a behavior reference-verified, record:
- exact original edition and matching user-owned data/executable;
- map, settings, input sequence, camera and timing where relevant;
- original reference trace, file fixture, audio capture or video;
- matching NeoBuild result and reviewed comparison;
- regression coverage for the fixed behavior.

Reference verification is scoped narrowly. Shareware 1.1 evidence does not certify registered 1.3D or Atomic 1.5.
