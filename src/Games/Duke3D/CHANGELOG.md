# Duke3D changelog

## Unreleased

- Add the original surface-water HEAVYHBOMB offset and one-entry splash
  effect. WATERSPLASH2 advances through five frames, plays ITEM_SPLASH on its
  first actor tic, and is excluded from persistent save data. The splash
  repeat size is fixed rather than driven by Atomic's random range.
- Initialize map-placed HEAVYHBOMB sprites as native status-two actors and
  advance their movement on the 26 Hz actor clock. The movement slice applies
  Atomic's vertical scale, bounded floor bounces, bounce sound, horizontal
  friction and wall-hit angle reflection. It does not yet reproduce the
  original water-surface behavior or detonation lifecycle.
- Match the native HEAVYHBOMB map-owned pickup and item-respawn slice:
  preserve self ownership, the ninth-update age gate, the 788-unit range,
  player-owner detection through the APLAYER tile, DUKE_GET feedback, and the
  original map-item green flash and weapon-selection rules.
- Restore map-owned HEAVYHBOMB items after RESPAWNITEMTIME. The respawn plays
  TELEPORTER and creates the original TRANSPORTERSTAR sprite so its existing
  TRANSFOWARD/TRANSBACK CON actor controls the visual lifetime. Thrown bombs
  are still removed rather than respawned.
- Store remaining map-bomb respawn countdowns in save format version 12.
  Save versions 7 through 11 remain readable; temporary transporter-star
  sprites are excluded from persistent actor state.
- Add regressions for the 768-tic item-respawn countdown, transporter-star
  creation, thrown-bomb removal, and save/load restoration of a hidden bomb's
  remaining timer. These changes have not been built or run in this workspace.

- Extend the executable Pluto CON slice with a context-aware integer expression
  evaluator, global/per-actor gamevars and gamearrays, variable conditions,
  array get/set/resize/sequence/copy operations and symbolic useractor types.
  The expression/array language is a modern importer extension, not an Atomic
  1.5 keyword-set change.
- Run actor scripts on the original 26 Hz game-logic clock. Advance the
  five-field action record by four TICSPERFRAME sub-ticks before executing the
  actor's script, keep actor-local counters, and retain symbolic useractor
  enemy/stay-put/rotation flags. addkills releases the enemystayput home-sector
  restriction rather than changing the actor type.
- Match additional Atomic conditions and timing: ifstrength is inclusive,
  ifonwater checks the floor-distance threshold, ifinspace/ifinouterspace
  check the original sky texture, palette and sector flags, and sizeto changes
  each repeat by one on each actor tic.
- Add the four-band hitradius damage path, Quick Kick activation, a
  horizon-based wackplayer response, and native player-state handling for
  addphealth, addammo, addweapon and addinventory. Timed addinventory items
  are stored in the timed-effect fields that ifpinventory reads. Unsupported
  debris/reward/toss commands no longer share a generic sprite-copy
  implementation; only spawn uses that basic sprite creation path.
- Add CON integration fixtures for integer expressions, global/per-actor
  variable state, arrays, copy/sequence operations, variable conditions,
  symbolic enemystayput registration, both sides of the ifpinventory less-than
  comparison, palfrom's raw RGB/opacity values and one-tic countdown, and the
  ifwasweapon owner-tile, distinct ifcanseetarget and wall/sprite-collision
  ifnotmoving conditions. These fixtures are added but have not been built or
  run in this workspace.
- Implement the Atomic respawnhitag marker scan: status-11 RESPAWN markers
  with the actor's matching respawn tag create a TRANSPORTERSTAR at the original
  vertical offset and set the marker removal flag. The current settings API
  does not expose monsters_off, so that filter remains incomplete.
- Implement palfrom as an integer player-tic timer and raw RGB tint, rendered
  through an alpha-blended full-screen color overlay. The opacity follows the
  original (pals_time | 128) / 256 fade amount, with countdown at the original
  26 Hz player update rate. ifpinventory compares represented inventory values
  with the original strict less-than threshold. Pixel-level palette rounding
  still needs reference comparison.
- Keep ifcansee and ifcanseetarget separate: the latter traces from the actor
  using the original randomized vertical offset, while ifwasweapon checks the
  original owner sprite tile. ifcansee still lacks the original HoloDuke-target
  preference.
- Preserve the sprite index returned by BUILD clipmove alongside wall hits.
  Encode wall and sprite collision results with the original high-bit values
  and use those flags for ifnotmoving instead of checking zero velocity.
  Add an actor fixture that approaches a blocking sprite over several tics.
- Skip respawnhitag markers already carrying the original removal flag so the
  actor state does not create duplicate transporter stars on later tics.
- Remaining Atomic 1.5 CON work includes HoloDuke, complete
  debris/guts/reward/toss-weapon behavior, full original movement/AI/fall
  physics, remaining player/world commands and conditions, and edition-matched
  end-to-end comparison. The CON subsystem remains partial.

- Build the vendored Pluto runtime with CMake and replace the custom
  DUKE3D.SCRIPT event interpreter with the embedded Pluto VM.
- Import GAME.CON, DEFS.CON and USER.CON once, resolve nested includes and
  compile recognized CON declarations, conditional blocks and actor statements
  into executable Pluto modules. Register actor/useractor tiles with the
  gameplay actor system and run named state/action/move/AI handlers against
  live sprites. Bridge the implemented command/condition subset into player,
  actor, sound and map-interaction services, and preserve script-controlled
  actor death states in save files. Version the generated manifest so an older
  token-only cache is rebuilt from original sources instead of being treated
  as executable. Loose CON sources are still deleted only after a successful
  generated set; GRP entries remain untouched. Full Atomic 1.5 command,
  expression, useractor, actor-physics and timing parity remains incomplete.

- Implemented the original `ifcanshoottarget` check: the single-player
  `findplayer` proximity gate, three BUILD hitscan directions, enemy-only
  origin offset and large-enemy angle/range rules, integer
  `FindDistance2D` measurements, same-tile rejection, the original no-hit
  endpoint and one-sided-wall sentinel. Regression coverage exercises the
  short-range and normal/large-actor paths, angled blockers, same-tile hits,
  and one-sided walls on both the forward and angled rays. This closes that
  condition's visibility-only approximation; it does not complete the rest of
  Atomic 1.5 CON compatibility.
- Use the same original single-player `findplayer()` distance for the CON
  `ifpdistl` and `ifpdistg` conditions. Their previous Euclidean XY estimate
  no longer disagrees with the value used by the original actor runtime. Added
  Pluto regression cases that distinguish the Manhattan/vertical calculation
  from Euclidean distance.


- Stretch title-screen metal panels, How to Order/Help/Credits pages and the
  original LOADSCREEN tile to the full window. New-game, map-transition and
  save-load paths now present the original ENTERING/LOADING screen before
  beginning synchronous map work. Shareware data without the retail LOADSCREEN
  ART tile uses its existing metal panel during that transition.
- Apply BUILD sector surface texture swap, flip, smoosh and first-wall relative
  alignment flags to floor/ceiling UVs. Keep portal clipping intersections
  fractional when evaluating sloped ceiling and floor heights.

- Fixed episode selection opening the incorrect How to Order artwork instead
  of the four-choice skill selection screen. The skill menu now renders its
  menu panel, heading, difficulty labels and selection cursor.

- Added the original Parental Lock password-entry challenge and password-gated Adult Mode unlock, with masked input and persistent settings.
- Added engine-owned single-player Duke3D DMO recording/playback for VOLUMEONE version 27 and registered/Atomic version 116. The obsolete NeoBuild-only `.D3D` event replay format has been removed; `.DMO` is the only demo format.
- Added the original 26 Hz DMO input clock and a gameplay adapter for world-space movement, firing, weapon selection, Open, inventory, holster, Quick Kick, turn-around and center view.
- Moved registered/Atomic LOGO.ANM playback onto the engine-owned BuildAnmPlayer. The engine owns resource lookup, bounded Run/Skip/Dump decoding, frame timing, palette-indexed presentation, background fill and skip/finish/failure state; Duke3D retains its original animation sound cues and title flow. The 16 ANM palette-cycle records are preserved but not applied, matching original ANIMLIB/MENUES.C fixed-palette playback. Shareware continues to use the ART intro.
- Engine import API is version 6 and game-module SDK API is version 9. Engine API 5 introduced the engine-owned ANM player; Game SDK API 7 exposed it to modules. Game SDK API 5 added indexed-image drawing and API 6 added the engine-owned DMO service. Game SDK API 9 adds the optional `BuildGame::StartEditorMap` hook used by the editor's Play from here command. All bundled module manifests now declare API 9.
- Remaining limitations: DMO multiplayer and exact original simulation replay are unsupported; the bundled version-zero demo files have not been identified; renderer detail, floor-shadow, viewport and camera-roll behavior remains an approximation pending matched original-executable captures.

# Changelog

## 2.4.1 – edition-specific weapon audio

- Map the Atomic Edition `CAT_FIRE` and `EXPANDERSHOOT` definitions to the
  Freeze Ray/Devastator and Expander aliases respectively when loading legacy
  `USER.CON` sound definitions.
- Treat a missing default weapon sound as an unavailable weapon for that data
  edition instead of aborting gameplay initialization. Explicit weapon visual
  definitions that require a missing sound still fail with a clear diagnostic.
- Add a module smoke fixture that omits Atomic-only Freeze Ray and Expander
  sound aliases, reproducing the retail-edition initialization path.

## 2.4.0 – shareware data compatibility

- Made the Plutonium Pak menu badge optional so the original shareware ART set
  can render the main menu without retail-only tile 2503.
- Weapon view entries are enabled only when their idle and firing ART frames
  exist. Missing edition-specific weapon visuals disable those slots instead
  of preventing the game module from loading; explicitly configured missing
  tiles remain errors.
- Added legacy sound discovery from `USER.CON` `definesound` entries and
  direct loading of the referenced VOC files when `DUKE3D.SOUNDS` is absent.
- Added automatic Episode 1 shareware map-to-MIDI defaults for E1L1–E1L6.
  Explicit `DUKE3D.MUSIC` manifests remain strict; unknown maps can run silent.
- Fixed `duke3d_content_check` to validate decoded tile dimensions and pixel
  payload sizes, not just ART metadata flags. Empty referenced tiles are now
  reported as missing.
- Updated data documentation and added explicit shareware manifest examples.

## 2.3.0 – map validation and test readiness

- Hardened BUILD v7 map loading with sector contour, wall ownership, reciprocal
  portal and sprite-sector validation. Loads remain transactional and reject
  player starts outside map sectors.
- Hardened ART decoding against inconsistent dimensions, oversized tiles and
  truncated data; missing animation frames fall back to their source tile.
- Validated palette shade/translucency data and retained alternate palette
  blocks from LOOKUP.DAT. The OpenGL indexed-tile path uses available shade
  lookup tables.
- Added strict map texture diagnostics and a real Duke3D DLL smoke test using
  synthetic content, four headless frames and manifest-based module loading.
- Corrected standard CTest enablement and SDL-free headless host compilation.



## 2.2.0 – ten gameplay and tooling milestones

- Added water, ladder and crouch movement profiles through `DUKE3D.TRAVERSAL`.
- Added chaser, guard, patrol and boss actor roles.
- Added damage types, armor handling and player damage feedback.
- Added ready, firing, cooldown and weapon-switching states.
- Added scuba gear, night vision and protective boots.
- Added explosive world objects with radius damage and chain reactions.
- Added eight numbered save slots and console commands.
- Added explicit episode exit targets for bonus routes and branches.
- Added fixed-frame keyboard/mouse demo recording and playback.
- Added `duke3d_content_check` for ART, palette, table and map loading checks.
- Advanced the save format to version 7 and the game module manifest to 2.2.0.

## 0.8.0 - World simulation, combat presentation and engine overlay

- Added tagged wall movement, transporters and timed sector hazards.
- Added configurable enemy projectiles, projectile/impact visuals and sound aliases.
- Added configured weapon idle/firing tiles and recoil display.
- Added an engine-owned Dear ImGui overlay with a live FPS/frame-time graph and a Quake-style command console.
- Added Duke3D console commands for player status, health and ammunition.
- Updated save data to keep moving-wall progress and discard transient projectile sprites.

# Duke3D module changes

## 0.6.0 – weapon and inventory framework

- Added firing profiles for all declared weapon types, including the shrinker,
  freeze ray, expander, paired devastator rockets and proximity trip mines.
- Added actor effects for frozen, shrunk and expanded states.
- Added medkit, steroids and jetpack inventory items, timed effects and input
  controls for cycling and using inventory.
- Added inventory rewards to map scripts and inventory pickups.
- Updated save data to version 2 for the new inventory and actor state fields.
- Fixed per-configuration module output paths so module smoke tests find the
  built DLLs in their game folders.

## 0.5.0 – actor and enemy framework

- Added actor states for dormant, alert, chase, attack, pain and death.
- Added per-actor detection range, attack interval, attack type and pain timing.
- Added melee, line-of-sight ranged and passive actor behavior.
- Added temporary frozen, shrunk and expanded effects and save-state support.
- Added tests for state changes, attacks, effects and actor damage.

## 0.4.0 – map events and save data

- Added map-use events and connected actor death and pickup events to the script runtime.
- Added F5 quick save and F9 quick load.
- Save files restore player inventory, camera, sector heights, map sprites, actor health, pickup count, active sector movement and script variables.
- Added a version, map layout check and file checksum to save files.
- Added checks that reject damaged saves and saves from a different map layout.

## 0.3.0 – gameplay event scripts

- Added the new `DUKE3D.SCRIPT` event file format.
- Added map-start, use, actor-killed, pickup-collected and timed events.
- Added player rewards, HUD messages, integer variables, simple conditions and tagged interaction commands.
- Added limits to script file size, event count, command count, variable count and conditional depth.
- Added an example script and usage notes.

The scripting system is a new implementation for this module. It does not parse,
translate or claim compatibility with the original CON language.

## 0.8.0 – world simulation, combat presentation and engine tools

- Added tagged moving walls, transporters and periodic sector hazards through
  the new `DUKE3D.WORLD` configuration file.
- Added moving wall positions and world hazard cooldowns to version 3 saves.
- Added configurable enemy projectile and impact tile visuals.
- Added `DUKE3D.WEAPONS` for configurable HUD weapon tiles, firing frames,
  projectile sprites and impact sprites. Added short recoil movement.
- Added `DUKE3D.SOUNDS` and the engine-owned SDL2 WAV audio service for
  user-supplied weapon, impact, explosion and gameplay sounds.
- Added transient projectile sprite markers so short-lived gameplay sprites
  do not become part of saved map layouts.
- Added the optional Dear ImGui OpenGL2 developer overlay, FPS/frame-time
  panel and rolling FPS graph.
- Added the engine-owned Quake-style console with `~` toggle, command history,
  Tab completion, command logging and built-in utility commands.
- Bumped the engine API to version 3 and the game SDK to version 4; updated
  every bundled game manifest together.
- Added tests for weapon tile selection, recoil, projectile visuals, transient
  sprite save handling and the engine audio service export.

## 0.7.0 – world simulation

- Added configurable moving wall rules, transporters and sector hazards.
- Connected tagged world simulation to the player use key and world scripts.
- Added safe save/load handling for moving wall positions and hazard timers.
- Added map configuration examples and tests for transporter, hazard and wall
  movement behavior.


## 1.2.0 – player settings and pause menu

- Added saved mouse sensitivity, inverted vertical look and always-run options.
- Added a pause menu for resume, restart, quick save/load, settings and quit.
- Added lives and score to the player HUD.

## 1.1.0 – pause, death and respawn

- Added pause, dying, respawning and game-over states.
- Added a short death screen, life use, map reload at the spawn point and new-game restart.
- Paused player movement, actors, world simulation and map animation.

## 1.0.0 – episode progression

- Added `DUKE3D.EPISODE` for start maps, level titles, par times and normal/secret exits.
- Added intermission with time, kills, pickups and secrets summary.
- Added map transitions and episode-complete handling.
- Updated save files to version 5 and included episode statistics.

## 0.9.0 – keycards and world objects

- Added red, blue and yellow keycard pickups.
- Added key-locked doors, linked switches and breakable map sprites.
- Added saved keycard, switch and breakable state.
