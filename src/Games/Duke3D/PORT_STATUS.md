# Duke3D port status

`Duke3DGame` is a separately loaded module built for the `BuildGameSDK`. Its
implementation is new code written against the engine services. It does not
compile, include or translate the original Duke3D game source files. Original
game data is not included. See `LICENSING.md` before changing the reference
boundary or planning a commercial release.

> This is a detailed implementation inventory, not the repository's overall parity scorecard. Use [PARITY_STATUS.md](../../../doc/PARITY_STATUS.md) for the current distinction between shared engine parity and Duke3D game-level parity.
> The items in this file describe Duke3D behavior built on those services; they do not score the shared engine itself.

## Implemented

### Engine and player foundation

- A separately loaded `Duke3DGame` DLL using the versioned game entry point.
- GRP and loose-file access through the engine file system.
- ART tile archives, palette data, lookup palettes and BUILD map loading.
- Player health, armor, weapon ownership, ammunition and inventory state.
- First-person movement, looking, jumping and engine collision checks.
- Crosshair, configured weapon view tiles, player information and automap.

### Player physics parity work — Parts 1A through 1E

All five staged player-physics increments are merged into `main` through PRs
#32, #33, #34, #37 and #38. PRs #34, #37 and #38 merged in dependency order;
their merge commits are `934bf35ad34c2dcf4fc256a03ec00b74ac992beb`, `7e22b8a65f96caeca9456788f3276e28ac0abf2c` and `116a28b9b7286b9f39f8eae91bd435da0951da49`.

- Part 1A/1B: 30 Hz horizontal momentum and normal jump/fall/landing.
- Part 1C: source-based collision parameters, shallow-water and floor-aligned
  bridge classification, portal/step transitions, wall sliding and slope
  following.
- Part 1D: Atomic lotag-2 underwater movement, scuba/oxygen/drowning timing,
  jetpack startup and crouch displacement.
- Part 1E: source-timed fall damage/quick-kill, hostile floor-sprite knockback,
  dead-player movement lock and respawn cleanup.
- Regression coverage lives in `Duke3DGameplayTests` and
  `BuildEngineTests`; see the physics work log for individual cases.
- Optional ladder traversal remains a NeoBuild `DUKE3D.TRAVERSAL` extension,
  not confirmed Atomic v1.5 player behavior.
- NeoBuild save version 9 reads versions 7 and 8; these remain incompatible
  with original Duke3D save files.

Historical CI snapshot from 2026-12-03: the combined Part 1E merge commit had 17 successful CI checks, 5 in progress
and 3 skipped at that documentation update. PR #34's final head had 20
successes and one OpenBSD ARM64 job still in progress at merge. The updated
#37 branch checks were cancelled during the later stack update, and #38's
updated branch head had three Linux successes with sixteen cancelled checks.
Do not claim the full platform matrix is green until the remaining checks on
the combined mainline commit finish.

Remaining physics gaps include floating-point rather than bit-exact Build
collision, wall-aligned sprite collision, complete moving-sector/elevator/
operator carry, the shared engine random stream, toilet-specific transporter
behavior, landing/death audio and palette/animation response, matched runtime
camera/eye-height comparisons and the 26 Hz DMO bridge. The player physics
baseline is implemented, but it is not complete original PLAYER.C parity.

### Milestone 0.3.0 – gameplay event scripts

- `Duke3DScriptRuntime` loads the optional `DUKE3D.SCRIPT` file.
- Events run at map start, when the player uses a matching tag, after an actor
  is killed, after a pickup is collected or at a repeating time interval.
- Commands can show HUD messages, give health, armor, ammunition, weapons and
  inventory items, set and add integer variables, run simple `if_eq` / `else`
  blocks and activate a configured world interaction.
- The parser limits file size, event count, commands per event, variable count,
  message length and conditional depth. It does not execute native code or
  read files.
- This is a new event format. It does not parse or claim compatibility with
  the original CON language.

### Milestone 0.4.0 – save and map state

- F5 writes a quick save and F9 loads it from `Saves/QUICK.SAV` below the game
  content directory.
- Version 8 save files record the map identity, camera, player state, sector
  heights, moving wall positions, map sprites, actor state, pickup count,
  active sector and wall movement, hazard cooldowns, breakable object state,
  used switches, keycards, lives, score, episode statistics and script variables.
- A checksum detects damaged files. Loads are rejected when the map identity,
  layout, sector count, persistent sprite count or actor order does not match.
- Save data is validated before it is applied. Short-lived projectiles and
  impact sprites are excluded from saved map sprites and are cleared on load.

### Milestone 0.5.0 – actor and enemy framework

- Actors use dormant, alert, chase, attack, pain and dead states.
- Definitions can set health, movement speed, contact damage, attack range,
  collision radius, detection range, attack interval, attack type and pain
  recovery time.
- Melee, ranged and passive actor types are supported. Ranged actors can now
  launch moving projectiles when `projectile_speed` is set in their definition.
- Built-in starter rules recognize common Duke3D enemy tile numbers. Optional
  projectile and impact ART tile IDs let custom definitions show enemy shots
  and short impact effects.
- Damage triggers a pain state. Defeated actors are hidden while their sprite
  slots remain stable for other systems.
- Frozen actors stop moving until the effect ends. Shrunk actors move more
  slowly. Expanded actors take extra damage while the effect lasts.
- Actor health, state timers and temporary effects are included in save data.

### Milestone 0.6.0 – weapons and inventory

- Firing behavior is defined for all eleven weapon entries: kick, pistol,
  shotgun, chaingun, RPG, pipe bomb, shrinker, devastator, trip mine, freeze
  ray and expander.
- Pistol, shotgun and chaingun use hitscan attacks. RPG, pipe bombs and
  devastator rounds use moving projectiles. Trip mines are stationary
  proximity charges.
- Shrinker, freeze ray and expander apply actor effects through hitscan.
- Medkits, steroids, a jetpack, scuba gear, night vision and protective boots are available as player inventory items. The last three have timed effects and save their remaining duration.
- `B` cycles carried items and `V` uses the selected item. `1` through `0`
  select the first ten weapon entries and `-` selects the expander.
- Inventory amounts and remaining timed effects are saved. Active projectiles
  and deployed mines are transient.

### Milestone 0.7.0 – world simulation

- `Duke3DWorldSimulation` reads optional rules from `DUKE3D.WORLD`.
- Tagged moving-wall rules move a wall and its connected endpoint pair over
  time. Moving wall positions and progress are saved.
- Tagged transporters move the player to a configured position and sector,
  and can set the player's viewing angle.
- Tagged hazard sectors apply configurable damage at a chosen interval.
- Existing tagged ceiling and floor movement remains available through
  `DUKE3D.INTERACTIONS` and can be activated by the script system or the use
  key. A tag can now activate more than one matching surface rule.

### Milestone 0.8.0 – combat presentation and sound

- The weapon system has default view tile numbers for the standard Duke3D
  weapons. `DUKE3D.WEAPONS` can replace those numbers or add projectile and
  impact tile IDs. The view still uses a simple idle/firing tile and recoil;
  it does not animate every original hand, reload and weapon frame.
- Weapon projectiles, deployed mines, enemy projectiles and brief impact
  effects can use configured map sprite visuals. Runtime-only sprite slots are
  marked separately and do not alter the map sprite layout saved to disk.
- `BuildAudio` is an engine-owned software sound mixer. It decodes uncompressed
  PCM WAV and Creative VOC data, supports multiple voices, per-voice priority,
  pitch and looping, steals lower-priority voices when the configured voice
  pool is full, and provides stereo 3D panning. SDL2 is an output backend; the
  null backend remains available for headless tests and offline mixing.
- `DUKE3D.SOUNDS` maps aliases to user-owned WAV or VOC files. Optional columns
  carry pitch range, priority, flags and distance adjustment. When available,
  the bank also joins those aliases to `DEFS.CON` / `USER.CON` definitions and
  uses the same metadata path for numbered map sounds.
- Actor reactions, weapon impacts/explosions and `MUSICANDSFX` marker
  sounds now request managed voices with source ownership. The sound bank
  applies the original repeat, player-voice, parental-lock and global-distance
  flags, and the map-event system advances marker `T1` state from successful
  world tag activations. Sound flag bit 2 is retained but is not given an
  unsupported Atomic playback meaning. No game sound recordings are bundled.
- Standard MIDI music remains separate and uses the engine's required
  FluidSynth backend; see `doc/DUKE3D_MUSIC.md` and
  `doc/DUKE3D_SOUND_EFFECTS.md`.

### Engine developer overlay

- The engine includes a Dear ImGui developer overlay using the repository's
  existing vendored ImGui dependency and its OpenGL3 renderer backend.
- The performance panel shows current FPS, frame time and a rolling FPS graph.
- The Quake-style console opens and closes with `~`. It shows engine and game
  command output, accepts commands, keeps command history and supports command
  name completion with Tab. Escape closes the console.
- Built-in commands are `help`, `clear`, `echo`, `version`, `quit`, `fps` and
  `toggle_console`. Duke3D also registers `duke_status`, `duke_give_health` and
  `duke_give_ammo` while its module is active. Game modules can register and
  remove commands through the restricted SDK without owning the window or
  renderer.
- The desktop CMake build enables the ImGui overlay by default when SDL2 and
  the OpenGL renderer are available. Set `BUILD_ENGINE_ENABLE_IMGUI=OFF` to
  turn it off. Headless builds still work without a graphics context.

### Milestone 0.9.0 – keycards and interactive world objects

- Red, blue and yellow keycards can be placed as configurable pickups.
- Key-locked doors check the player's keycards before activating a linked tag.
- One-use and repeatable switches can activate configured world targets.
- Breakable map sprites take weapon damage and can disappear or change to a
  configured broken tile.
- Collected keycards, destroyed breakables and one-use switch state are saved.
- `DUKE3D.OBJECTS` contains world object rules and `DUKE3D.PICKUPS`
  contains keycard pickup mappings. Explosive sprites can damage nearby actors
  and the player, and can trigger other configured explosives in the same sector.

### Milestone 1.0.0 – episode progression and intermission

- `Duke3DEpisodeSystem` reads the optional `DUKE3D.EPISODE` file.
- Episode files select a starting map, give levels display titles and par
  times, and link normal or secret exits to their destination maps. Individual
  exit rules can also name a specific target map for bonus routes and branches.
- Reaching a configured exit shows an intermission summary with elapsed time,
  kills, collected items and secrets.
- Continuing the intermission loads the next normal or secret map. An episode
  with no next map enters its complete screen and can start a new game.
- Save version 7 stores the current map's time and completion statistics, added inventory timers, and explosive sprite health/detonation state. The save system also provides eight numbered slots alongside quick save/load.

### Milestone 1.1.0 – pause, death and respawn

- `Escape` or `P` opens the pause menu. The host now sends Escape to the
  game instead of treating it as a window-close request.
- Player death enters a short death screen. If more than one life remains,
  one life is consumed and the current map is reloaded at its start position.
- Losing the final life enters game over. Enter starts a new game with the
  default player state and the configured episode start map.
- The pause menu can resume, restart, save to one of eight slots, load a slot,
  change player settings, return to the main menu or quit.

### Milestone 1.2.0 – player settings and pause menu

- `DUKE3D.CFG` stores mouse sensitivity, mouse inversion and always-run.
- The pause menu changes each setting and writes it back to the settings file.
- The player controller applies mouse sensitivity, vertical look inversion
  and always-run behavior.
- The HUD now displays player lives and score alongside health, armor, weapon,
  ammunition and inventory information.

### Milestone 1.3.0 – traversal and sector movement

- `Duke3DTraversalSystem` reads water and ladder profiles from
  `DUKE3D.TRAVERSAL`, matched by sector tags.
- Water changes horizontal speed and gravity; the player can swim vertically.
  Ladder profiles provide controlled up/down movement.
- Crouching reduces movement speed and camera height. Scuba gear improves the
  player's water movement profile while its timer is active.

### Milestone 1.4.0 – actor roles and behavior tuning

- Actor definitions support chaser, guard, patrol and boss roles.
- Guards return toward their starting point after the player leaves their
  detection range. Patrol actors move between their start point and a configured
  point. Bosses become more aggressive below half health.
- These roles extend the existing simple actor state machine; they are not a
  recreation of every original enemy's behavior or animation.

### Milestone 1.5.0 – damage types and player feedback

- Player damage distinguishes melee, projectile, explosion, fire, electric,
  drowning and falling damage.
- Armor absorption differs by damage type. Protective boots improve the
  player's resistance to fire damage.
- A brief damage flash uses a different color for selected damage types.

### Milestone 1.6.0 – weapon handling

- Weapon selection now uses a short switching state before the new weapon is
  ready. Firing, cooldown, ready and switching states are exposed to the HUD.
- The weapon system keeps input handling separate from each weapon's damage
  and projectile profile.

### Milestone 1.7.0 – expanded inventory

- Added scuba gear, night vision and protective boots as timed inventory items.
- Pickup definitions and scripts can grant the new items. The HUD displays
  their active state and remaining time.
- Save version 6 first added their timers; later version 7 added explosive
  world state.

### Milestone 1.8.0 – explosive world objects

- `DUKE3D.OBJECTS` supports `explosive <tile> <health> <damage> <radius>`.
- Weapon hits can detonate configured sprites. Blasts damage nearby actors and
  the player in the same sector and chain-trigger other configured explosives.
- Chain reactions use a queue and mark each barrel before processing it, so
  one blast cannot repeatedly detonate the same object.
- Explosive health and detonation state are included in save files.

### Milestone 1.9.0 – numbered save slots

- The engine's save system supports eight fixed slots in addition to quick
  save/load. Console commands are `duke_save_slot <1-8>` and
  `duke_load_slot <1-8>`.
- Slot names are generated from a number; user text is never used as a path.

### Milestone 2.0.0 – episode route overrides

- An `exit` rule can include an optional target map:
  `exit <lotag> <hitag> <normal|secret> <target_map>`.
- The target must exist as a level entry. This supports bonus stages and
  explicit branches while retaining each level's default normal and secret
  destinations.

### Historical milestone 2.1.0 – input demo recording (removed 2026-12-03)

The temporary game-local keyboard/mouse `.D3D` replay system described in the
original milestone was removed. Do not use or restore its commands or file
format. The current demo path is the engine-owned native single-player DMO
service described in the current-state note below.

### Milestone 2.2.0 – content diagnostics

- The `duke3d_content_check` tool accepts a data directory and map filename.
- It attempts to mount `DUKE3D.GRP`, load ART archives and required palette/table
  files, then loads the requested map and reports its version, sectors, walls,
  sprites and sprites with invalid sector links. Missing required assets and
  referenced ART tiles fail the check by default.
- It lists optional gameplay configuration files. This is an asset and map
  loading check, not a full parser or gameplay compatibility certification.

## Current limits

This is a functional development port foundation, not a complete or
compatibility-tested Duke3D release.

- Player physics Parts 1A–1E are implemented and merged into `main`. The
  baseline covers horizontal momentum, normal jump/fall, collision and
  traversal, fall reactions and death/respawn. It is not bit-exact Build:
  collision is floating-point, wall-aligned sprite collision and complete
  moving-sector carry remain open. The fall-damage seed is player-local rather
  than the original shared RNG stream; toilet-specific transporter behavior,
  landing/death audio and palette/animation, matched camera/eye-height traces
  and DMO 26 Hz bridge parity remain incomplete. Ladder traversal is a
  NeoBuild extension, not confirmed Atomic v1.5 behavior. Save version 9 is
  NeoBuild-specific, not original Duke3D save compatibility. See
  `doc/DUKE3D_PLAYER_PHYSICS_2026-12-03.md`.

- The original CON language and its complete game rules are not implemented.
  The new event language has no loops, functions, general expressions,
  script-created actors or full game-state API.
- Actor behavior is configurable but still simplified. It does not reproduce
  every enemy type, boss, friendly actor, attack animation, knockback or full
  damage response. Enemy projectiles use a simple straight path and basic hit
  checks rather than a complete physics model.
- Weapon damage, timing, spread and projectile behavior are starter values,
  not a measured recreation of original weapon balance. The weapon view system
  supports idle and firing tiles plus recoil, not full reload and equip
  animation sequences.
- Common enemy and pickup tile numbers have starter rules, but their health,
  damage and behavior are simplified values, not measured original-game
  values. Special enemies and unusual map sprites may still need custom rules.
- Enemy and weapon projectile visuals still need tile mappings in
  `DUKE3D.ACTORS` and `DUKE3D.WEAPONS`; the built-in weapon view only covers
  basic idle and firing tiles.
- Audible sound playback requires a working audio output backend and user-owned
  audio assets. The engine also has a null backend for tests, so a headless build
  can load and mix audio without producing audible output. Duke3D has source-based
  positional metadata and voice management for the implemented actor, weapon and
  map-emitter events, but the complete original CON/actor/menu sound-trigger set
  and all-edition timing still require validation. MIDI is handled separately by
  FluidSynth; it is not a sound-effects fallback.
- World movement rules are data-driven but do not yet cover every original
  door, lift, switch chain, moving sector, breakable object or transporter
  behavior. Hazards currently apply simple periodic damage.
- Inventory supports medkits, steroids, jetpacks, scuba gear, night vision and
  protective boots. Other original inventory items and complete world effects
  are not implemented.
- Door, switch, keycard and breakable object behavior uses project-owned tag
  and tile definitions. It is not a complete reproduction of all original
  Duke3D map-object rules.
- The main menu groups maps named like `E1L1.MAP` into episode choices and
  lets the player select a skill level. Custom map names appear as their own
  choices. The menu uses the original title/menu ART tile numbers where
  available, but it is a new menu system, not a copy of the original code.
  The title screen attempts `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` after
  45 seconds idle. This is an intentional attract feature; the current codec
  cannot yet decode the supplied early 1.0/1.1 shareware layout, so successful
  playback from those files is not established.
- The pause menu and main menu now share one menu system. Required menu, status-bar,
  number, inventory, keycard and crosshair ART tiles are validated before play.
  The Plutonium Pak badge and weapon-view frames are edition-dependent; a missing
  badge is omitted and missing default weapon views disable only those weapon
  slots. It is still a simplified redraw: key animations, exact status-bar update
  rules and all original HUD details are not reproduced.
- First-person play uses SDL relative mouse capture. The engine releases the
  mouse in menus and while the developer console is open. Map control markers
  are hidden with the existing BUILD invisible flag, so they remain in the map
  without appearing as visible objects.
- Player settings cover mouse sensitivity, inverted vertical look and always
  run. Keyboard remapping, controller settings, video settings and audio
  options are not yet implemented.
- Current NeoBuild save version 9 still does not store active projectiles, deployed mines,
  impact effects, player jump momentum, selected inventory slot, script timer
  remainders, firing input or the engine animation clock.
- The engine owns the current single-player DMO service through
  `BuildGameImports::demos`. The module commands are `duke_dmo_record`,
  `duke_dmo_play` and `duke_dmo_stop`; the NeoBuild-only `.D3D` replay
  system and `Duke3DReplaySystem` were deleted. The current codec's newer
  single-player header/record implementation does not yet support the early
  Duke3D 1.0/1.1 shareware DMO layout used by the supplied `DEMO1/2/3.DMO`.
  Parsing a demo and reproducing original-Build simulation deterministically are
  separate compatibility requirements. Multiplayer demos are unsupported.
- The content checker requires the standard palette/table files and either a
  `DUKE3D.SOUNDS` manifest or legacy `USER.CON` sound definitions. It validates
  non-empty decoded image data for map and required module textures, and reports
  unavailable default weapon views separately. The runtime performs the full
  sound and MIDI loading checks. The tool does not prove that every map behaves
  correctly.
- Full compatibility testing against original maps, tiles, palettes and
  gameplay behavior has not been completed. The current development
  environment did not have SDL2/OpenGL development packages, so the ImGui
  visual branch and actual rendered game session could not be tested here.

## Module layout

Keep game behavior in small game-owned systems. The engine remains responsible
for window and input delivery, map and ART storage, geometry, rendering, audio,
file access and module lifetime.

- `Duke3DPlayerController`: player movement, timed inventory effects and input.
- `Duke3DActorSystem`: actor definitions, states, basic AI, projectile shots,
  effects and damage.
- `Duke3DWeaponSystem`: weapon input, hitscan attacks, visible projectiles,
  impact effects and firing audio requests.
- `Duke3DPickupSystem`: item collection and player inventory updates.
- `Duke3DWorldInteraction`: tagged moving surfaces.
- `Duke3DWorldSimulation`: wall movement, transporters and sector hazards.
- `Duke3DWorldObjectSystem`: keycard doors, switches, breakables and chain-reactive explosives.
- `Duke3DEpisodeSystem`: level links, exits, intermission and episode stats.
- `Duke3DGameFlow`: pause, death, respawn and game-over state changes.
- `Duke3DSettings` / `Duke3DMenuSystem`: saved player options and main/pause menus.
- `Duke3DScriptRuntime`: bounded map events and player rewards.
- `Duke3DSaveSystem` / `Duke3DSaveSlots`: versioned save data, restoration and fixed numbered slots.
- `Duke3DHud`: player information, configured weapon view tiles, messages
  and automap.

The gameplay systems live inside the game DLL. Engine services are exposed
through the restricted SDK; game code does not receive native window or
renderer handles.


### Milestone 2.3.0 – map validation and test readiness

- BUILD v7 map loading validates sector wall ownership, closed contours, edge
  lengths, portal ownership and reciprocal portal links before replacing the
  active world. Map loads remain transactional when malformed input is found.
- The player start must lie inside its declared sector. The loader can resolve
  the containing sector when a saved/declared sector is stale, and rejects
  starts outside every sector. Map saves apply the same geometry/start checks.
- ART decoding rejects inconsistent zero dimensions, oversized tile payloads
  and truncated pixel data before committing an archive. The generic engine
  animation query still returns the base tile for an invalid frame, but the
  Duke3D module prevalidates every declared animation frame and rejects a
  broken animation chain during startup.
- Palette loading validates shade and translucency table sizes and components.
  LOOKUP.DAT parsing retains trailing 768-byte alternate palette blocks.
- The shared renderer retains its generic brightness path for other game
  modules, but Duke3D requires TABLES.DAT, PALETTE.DAT and LOOKUP.DAT before
  startup and verifies its required menu/map palette lookups.
- `duke3d_content_check` validates the standard table/palette files and
  module/map ART references as errors by default.
- `duke3d_module_smoke` generates minimal synthetic ART/map content, loads the
  actual Duke3D shared module through its manifest, runs four headless frames
  and checks clean shutdown.

This milestone makes asset and module loading more diagnosable; it does not
certify original-game map, visual, audio or gameplay compatibility. The
independent gameplay systems remain configuration-driven and do not interpret
the original CON bytecode. Original game assets are not distributed here.

### Milestone 2.4.0 – menus and first-person presentation

- The module now opens at a main menu instead of starting the first map during
  DLL initialization. New Game selects an episode and skill level; Continue
  loads the quick save; Load Game and Save Game use the eight fixed slots.
- The pause menu opens with Escape or P and can resume, restart, save, load,
  change settings, return to the main menu or quit.
- The HUD requires the Duke3D ART status-bar, digital-number, inventory-icon and
  weapon-view tiles. A missing required ART tile fails startup or map loading.
- Standard Duke3D enemy and pickup tile numbers have built-in starter rules,
  including sharks, recon craft, tanks, turrets, first-aid kits, ammunition and
  palette-colored access cards. The optional data files can replace those
  rules for a particular game setup.
- Relative mouse capture is enabled during play and released for menus and the
  ImGui console. Common editor/control markers are hidden with BUILD's existing
  invisible-sprite flag.
- The root CMake file now enables the ImGui overlay by default for desktop
  builds that have SDL2 and OpenGL. It can be disabled with
  `BUILD_ENGINE_ENABLE_IMGUI=OFF`.


### Original Duke3D empty animation frame

- Tile 4894 (the storm icon used in `E4L1.MAP`) intentionally alternates with
  nonexistent tile 4895. The missing frame is part of the original ART content,
  not an incomplete installation.
- Duke3D startup permits only this exact animation link as an intentional empty
  frame. Other out-of-range, absent or malformed animation frames remain fatal.
- The ART animation resolver returns the target tile index even when its pixel
  data is empty; the renderer then skips that frame, preserving the original
  blink behavior.
- See [doc/DUKE3D_ART_ANIMATIONS.md](../../../doc/DUKE3D_ART_ANIMATIONS.md).


## Shareware data compatibility

The original shareware data set no longer fails module initialization because of the absent Plutonium Pak badge. Weapon-view frames are checked per weapon; missing views disable only the affected weapon slot. The module discovers stock VOC sound aliases from `USER.CON` and maps the six Episode 1 levels to their original MIDI tracks when an explicit manifest is not supplied. `doc/PROGRESS.md` records the verified Linux shareware run, including the six-map integration test.
