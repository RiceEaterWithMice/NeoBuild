# Game module parity

Last updated: 2026-12-06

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
| Shareware 1.1 | The supplied shareware GRP has passed content checks and the real module startup/integration path for E1L1–E1L6, including resource loading and gameplay-system initialization. | **Verified startup/content slice only.** It does not prove every map, event or gameplay behavior matches the original. The three stock shareware demos decode and play, but not deterministically (see Demo recording/playback). |
| Registered 1.3D | Edition selection and synthetic module fixtures exist. Matching full registered assets have not been used for complete acceptance. | **Unverified.** |
| Atomic 1.5 | Edition selection, synthetic registered/Atomic startup fixtures and source-referenced behavior exist. Real commercial data and executable comparisons have not completed. | **Unverified.** |

Keep edition data separate. Never claim that shareware testing validates registered or Atomic content.

### Duke3D subsystem status

| Original area | Current implementation | Game-level assessment |
|---|---|---|
| Original CON runtime (GAMEDEF.C) | One-time include resolution and Pluto generation; executable integer expressions (arithmetic, comparison, bitwise/logical operators, parentheses and array indexing); global/per-actor gamevars and gamearrays; variable conditions and supported variable/array operations; actor/useractor type registration; fixed 26 Hz script stepping, actor-local counters, action frame records and sprite lotag timing; selected actor/player/world commands and conditions bridged into gameplay systems; Atomic-style ifcanshoottarget three-ray hitscan, ifcanseetarget randomized actor-origin visibility ray, ifwasweapon owner-tile comparison, ifnotmoving BUILD wall/sprite collision flags, and ifpdistl/ifpdistg findplayer distance | **Larger partial implementation slice; not Atomic-compatible.** The expression/variable/array facilities are a NeoBuild/Pluto extension, not keywords from Atomic 1.5's original 112-word CON table. Named useractor types are preserved, including enemy, enemystayput and rotfixed; stay-put actors retain their home sector until released by addkills. The actor/action clock now uses the original 26 Hz game tick and four action sub-ticks. Selected player commands (addphealth, addammo, addweapon, addinventory, Quick Kick, view-wack and palfrom) and the four-band hitradius path are bridged. Timed addinventory items update the same timer state observed by ifpinventory, which now uses the original strict less-than threshold for represented items. palfrom stores its raw RGB byte values and tic duration, decrements with player time, and renders a full-screen tint using the original (pals_time | 128) / 256 fade amount, with the timer decrementing in whole 26 Hz player tics; pixel-level palette rounding still needs comparison with the reference executable. HoloDuke remains unrepresented; fall physics are still simplified. The original respawnhitag marker scan now creates the matching transporter star and sets the marker removal flag; markers already carrying the removal flag are skipped on later actor tics. The `monsters_off` option is now persisted in `DUKE3D.CFG` and is applied to the Pluto runtime; `respawnhitag` skips its marker scan while monsters are disabled. HoloDuke, debris/guts/money/mail/paper/toss-weapon behavior, complete player inventory/world commands, multiplayer behavior, all remaining conditions and a number of actor movement/AI services are still missing or partial. Unsupported commands are diagnosed rather than silently mapped to unrelated placeholder behavior. The generated modules are not a complete interpreter for Atomic CON, and full gameplay parity remains open. Original sources in loose files are removed only after successful generation; GRP entries are untouched. |
| Player (PLAYER.C) | Physics Parts 1A–1E are merged: horizontal momentum; normal jump/fall; movement/collision/traversal; underwater, scuba, oxygen/drowning, jetpack and crouch; fall reactions, knockback, death movement lock and respawn cleanup | **Partial.** Uses floating-point collision, not bit-exact BUILD fixed-point. Wall-aligned sprite collision and full moving-sector carry/pushers remain open. Fall damage uses a player-local random seed, not original shared RNG call order. Toilet-specific transporter behavior, full landing/death sound/palette/animation, matched camera/eye-height traces and DMO timing remain incomplete. Ladder traversal is a NeoBuild extension, not confirmed Atomic v1.5 behavior. |
| Actors and bosses (ACTORS.C) | Configurable starter actor definitions and basic AI/state, projectiles, damage and effects | **Major gap.** Full enemy/boss/friendly behavior, attack timing, animation, reactions, knockback and physics are not reproduced. |
| Weapons and inventory | Weapon ownership/ammo, hitscan and projectile framework, idle/fire view frames, selected pickup/inventory items | **Partial.** Damage, timing, spread, projectile physics and weapon balance are starter values. Reload/equip animations, complete weapon visuals and full original inventory behavior are missing. |
| Map/world (PREMAP.C, SECTOR.C) | Map startup, tagged doors/switches, keys, exits, hazards, moving surfaces and selected object interactions | **Major gap.** Many original tag families, moving sectors, breakables, transporter details and scripted map behaviors are missing or simplified. |
| Menus and title (MENUES.C, PREMAP.C) | Edition-aware main/pause menus, Help/How to Order, ART-backed Help/Credits, ten-row Options, Sounds controls, Parental Lock password flow, Record entry and deferred full-screen LOADSCREEN transition before map/save loading | **Partial.** Navigation and artwork are substantially implemented, including full-window scaling for the original 320x200 background cards. Shareware data omits retail LOADSCREEN tile 3281 and uses the existing metal panel for transition presentation; registered/Atomic uses the original loading tile. Exact palette fades, timing, all transitions and pixel-identical rendering are not established. The 45-second title-attract demo attempt is an intentional addition; original v1.5 initializes automatic attract playback disabled. **Audit against MENUES.C (matched):** main/pause item order and labels, episode/skill/Options/Sounds rows, menu tile ids, cursor frames, slider ranges and menu sounds. **Open gaps:** the "ABORT this game? (Y/N)", "Quit to Title? (Y/N)" and plain-text "Are you sure you want to quit? (Y/N)" prompts (NeoBuild uses a button-style quit screen and no abort prompt); Y/N/Q keys; right-click back and mouse cursor movement; F1-F4, F6 and F10 hotkeys (NeoBuild binds F5/F9 to quick save/load, F5 is the music toggle in the original); original load/save slot screen (ten named slots, EMPTY label, preview and info lines, overwrite and load confirmations, name entry; NeoBuild has eight numbered slots); left-aligned label/value layout, left-only cursor and greyed-out rows on Options/Sounds; screen-size slider direction; remembered cursor row; Esc behavior on Sounds, Load/Save and the main menu; P as plain pause without the menu; Left/Right/PgUp/PgDn paging in Help/Credits; the shareware episode upsell screen; multiplayer and user-map menus. The main-menu backdrop uses ART tile 1141, which NAMES.H defines as BIGHOLE, not a menu graphic. Controls/keys/mouse/joystick setup are not in the reference menu code (they were in the external setup tool). Screenshots under screenshots/ui predate the current menus and are not parity evidence. |
| HUD and weapon presentation (GAME.C, PLAYER.C) | Tile-backed status bar, crosshair, health/armor/ammo digits, key tiles, a simplified weapon-ammo grid and inventory strip, single-line messages and one idle/fire view tile per weapon | **Major gap.** Matches: bar tile 2462 at y 166-200, digit tile family, weapon grid cell positions, key tiles and palettes, inventory icon tile ids, crosshair tile 2523. **Open gaps (GAME.C coolgaugetext, displayinventory, weapon_amounts, operatefta; PLAYER.C displayweapon):** the weapon grid now uses the original cell positions, slot numbers, current-weapon highlight and not-owned dimming, but still lacks the slash and per-weapon maximum (no per-weapon ammo limits exist in the player model: one shared bullet pool, cap 999, so the original maxima need a data-source decision), the HandRemote substitution and the original 99 clamp; inventory box shows up to three icons instead of the selected item with amount and ON/OFF/AUTO state; no inventory pop-up row; no Holo Duke; access-card positions differ; messages are left-aligned at the top left with no 100-tic timer, fade, de-duplication or stacking; damage uses a border outline instead of full-screen palette tints and pickups have no flash; no "GAME PAUSED" text; screen-size levels (no bar, mini bar, shrunk view with border) are not implemented and the bar keeps aspect instead of stretching; crosshair ignores look offset and the crosshair toggle; weapon hand has no per-weapon position, sway, bob, landing dip, multi-frame animation, raise/lower or knee/fists/tipping sequences, and tile 2556 is used for both Shrinker and Expander. Duke3D has no face display, so the earlier "face states" item does not apply. |
| Automap (GAME.C, ENGINE.C drawmapview) | Engine line overlay via BuildViewSystem::DrawAutomap, player-centered and rotating, opaque grid, Tab toggle | **Major gap.** Matches: rotation with the player, per-level reset. **Open gaps:** only an on/off overlay (the original cycles off, lines over the view, textured map); no zoom keys and no follow/free-scroll mode; discovery now follows the original reveal rule (the player's sector and the open neighbors through unblocked portals, skipping lotag 32767 and collapsed sectors; walls and sprites follow their sector), but the original also marks sprites at spawn time and flood-fills on new maps, which is not reproduced; no show-all-map cheat; wall colors do not follow the original rules (portal vs solid, undiscovered neighbor, cstat marks, equal-height portal skipping); every sprite is drawn as a cross instead of the original cstat filter and wall/floor/face shapes; player marker is two short lines, not the player tile; the grid is a NeoBuild addition; level/episode name text is missing; weapon and crosshair are hidden in every automap state (the original hides them only in the textured mode); Y aspect is not applied; no automated Duke3D automap test (the gameplay test stubs DrawAutomap). |
| Sound effects (SOUNDS.C, SOUNDEFS.H) | PR #43 merged: joins DEFS.CON/USER.CON sound numbers and aliases, metadata inheritance/overrides, pitch/priority/flags, source ownership, priority stealing, eight-voice Duke3D mixer cap, positional pan/range/attenuation/occlusion/water pitch, player voice/parental/ambience gates and MUSICANDSFX lotag/hitag activation | **Partial.** Not every original sound, xyzsound, callsound, CON, actor, menu and map event is integrated. Exact pitch/mixer output and full edition-wide sound-ID coverage need matched reference comparisons. |
| Music | Map-to-MIDI manifest and shareware Episode 1 map mapping; Standard MIDI through the engine's required FluidSynth backend | **Partial/unverified.** Map/track coverage, timing and SoundFont timbre/output have not been compared across editions. FluidSynth is separate from sound effects and has no fallback synthesizer. |
| Intro animation (ANIMLIB.C) | Engine-owned bounded LPF/ANIM decoder/player; Duke3D selects registered/Atomic LOGO.ANM; shareware retains its ART-card sequence | **Implemented path; real-asset result unverified.** Tests use synthetic ANM fixtures. No commercial LOGO.ANM is bundled, so real palette, timing and visual output have not been compared. |
| Demo recording/playback | Engine-owned single-player DMO service, Record menu path and console commands; current newer stream uses a 675-byte extended header, 12-byte records, 2,520-record flush batches and bounded LZW blocks | **Partial.** The implementation's v27/v116 paths are tested with generated fixtures. The supplied shareware 1.0/1.1 DEMO1/2/3 files (9-byte header, 10-byte records) now decode completely in the engine service (E1L2, E1L6, E1L1; 2933/1645/4090 tics) and play from the title attract loop (45 s idle on the main menu; the demos must sit as loose files next to the GRP, they are not GRP entries). Legacy tics run one per 30 Hz physics step through the player's momentum model with the original input units (turn doubled, look halved). The decoded runs still diverge from the originals: in DEMO3 the player leaves the E1L1 start roof within seconds and ends wedged in a shaft, so deterministic playback is not achieved and the cause (collision, start state or another rule) is not yet isolated. Playback adapts input into NeoBuild's simulation; it is not deterministic original-Build playback. Multiplayer demos are unsupported. |
| Save/load | Versioned NeoBuild save format, quick save/load, eight numbered slots and transactional restore | **Not original-compatible.** Current save version 9 is project-specific and does not store all transient gameplay/animation/input state. Original Duke3D save compatibility is not implemented. |
| Multiplayer | No original-compatible game sessions or network gameplay | **Missing.** |

### CON runtime implementation slice

The current Pluto importer supports an executable expression and storage layer. Expressions cover integer arithmetic, comparisons, bitwise and logical operations, parentheses, named constants, global/per-actor variables and zero-based array indexing. Global/per-actor gamevars and gamearrays are bounded; supported operations include variable assignment/arithmetic/bitwise updates, variable conditions, array get/set, resize, sequence transfer and bulk copy. This gamevar/gamearray syntax is a modern importer extension, not part of the original Atomic 1.5 keyword table.

Actor registration preserves symbolic useractor types (notenemy, enemy, enemystayput, rotfixed). Actor script updates use a 26 Hz accumulator; action records retain their original five parameters and advance by four sub-ticks per game tic. enemystayput uses a mutable home-sector restriction, and addkills releases that restriction. Selected Atomic actor/player paths are also implemented: three-ray ifcanshoottarget, randomized source-height ifcanseetarget, owner-tile ifwasweapon, movesprite-flag ifnotmoving, ifpdistl/ifpdistg, four-band hitradius, Quick Kick, a horizon-based wackplayer response, a timed full-screen palfrom tint using raw RGB bytes and the original high-bit fade amount, exact Atomic ceilingspace/floorspace texture checks, floor-proximity ifonwater, strict ifpinventory amount thresholds for represented items, and one-repeat-per-tic sizeto stepping. ifcansee still traces to the player view and does not yet prefer an active HoloDuke target.

This is not a claim of full Atomic 1.5 CON compatibility. The actor movement, AI and fall physics are still approximations; , exact palfrom pixel rounding, HoloDuke, debris/guts/reward/toss-weapon, inventory, level transition, quote/effect and multiplayer services are not all present. Other conditions still require source-backed behavior and original-game fixtures. Keep the overall CON status partial until all 112 original keywords and the full actor update order are covered and compared against the matching edition.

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
2. **Original CON execution:** finish parsing and execution of the selected edition's full CON instruction set in Pluto, including every actor/state/action/move construct, all control flow and conditions, useractor update order, complete player/world command bindings, respawn/effect services and source-matched timing. The importer now has an executable integer expression and variable/array extension and a larger Atomic actor slice, but it is not a complete Atomic 1.5 interpreter. Track each original keyword against a real runtime handler and an executable fixture; do not mark the subsystem complete based on parser recognition alone.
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
