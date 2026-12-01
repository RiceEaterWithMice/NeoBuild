# Duke3D game module

`Duke3DGame` is a separately loaded game module for the BuildEngine runtime.
It uses the restricted `BuildGameSDK` interface and does not create windows,
manage graphics contexts or own the engine renderer.

## Build

Enable the module from the source root:

```bash
cmake -S . -B build -DBUILD_ENGINE_BUILD_DUKE3D_GAME=ON
cmake --build build --target Duke3DGame
```

The module and `game.json` are written to `build/Games/Duke3D`. Place game data
that you are legally entitled to use in `build/Games/Duke3D/Data`, then launch
the host with:

```bash
build/bin/BuildEngine --game build/Games/Duke3D/game.json
```

On Windows, use the matching Visual Studio build directory and executable.
The current loader expects `DUKE3D.GRP` or loose game files, a readable
`TILES000.ART` archive set and the starting map `E1L1.MAP`.

## Controls

- `W`, `A`, `S`, `D` or arrow keys: move and turn
- Mouse: look around
- `Shift`: move faster
- `Ctrl`: move slower
- `Space`: jump, or rise while the jetpack is active
- `Ctrl`: slow down on the ground, or descend while the jetpack is active
- `Left mouse button`: fire
- `1` through `0`: select kick, pistol, shotgun, chaingun, RPG, pipe bomb, shrinker, devastator, trip mine or freeze ray
- `-`: select the expander
- Mouse wheel: cycle owned and supported weapons
- `B`: cycle inventory items that you have
- `V`: use the selected inventory item
- `E`: use a nearby configured map object
- `Tab`: toggle the automap
- `F5`: write the quick save to `Saves/QUICK.SAV`
- `F9`: load the quick save from `Saves/QUICK.SAV`
- `F12`: stop demo playback
- `Escape` or `P`: open/close the pause menu
- Pause menu: arrows select; Enter activates; Escape resumes
- `~`: open or close the engine developer console (when the ImGui overlay is enabled)

A script message appears below the status line. Save and load messages use the
same display. Scuba gear, night vision and protective boots are timed items.

## Gameplay event scripts

Copy `Data/DUKE3D.SCRIPT.example` to `Data/DUKE3D.SCRIPT` and edit it for your
map. The script runtime supports these event types:

- `map_start`: once after the map and gameplay systems are ready
- `use lotag [hitag]`: when the player uses a nearby tagged object
- `actor_killed`: once for each actor death
- `pickup_collected`: once for each collected item
- `tick seconds`: repeated at the chosen time interval

Commands include `message`, `give health`, `give armor`, `give ammo`, `give
weapon`, `give inventory`, `set`, `add`, `if_eq`, `else`, `endif` and `activate`.
Inventory rewards accept `medkit`, `steroids` or `jetpack`, for example
`give inventory medkit 1`. Variables are
integer values that start at zero. A script can activate a matching rule from
`DUKE3D.INTERACTIONS` by using `activate lotag hitag`.

The script loader checks input size, event count, command count, variable count
and conditional depth. A delayed timer catches up by at most four runs per
update. Scripts have no file access, native calls, loops or general code
execution. This is a new format and does not provide CON compatibility.

## Save files

The quick save is stored below the game's content directory in
`Saves/QUICK.SAV`. The save includes player health, armor, ammunition, weapons and carried
inventory; the camera; sector floor and ceiling positions; map sprite state;
actor health, AI state and temporary status effects; collected item count;
moving sector state; active steroid and jetpack time; and script variables.
The format has a version number and a data check value, and it refuses saves
made for a different map or a different map layout.

Active projectiles and proximity mines, short-term firing input, player jump
momentum, selected inventory slot, script timer remainders and the engine
animation clock are not saved yet.

## Connecting map content to gameplay

The module does not guess which tile IDs represent enemies or pickups. Add your
own definitions to `DUKE3D.ACTORS`, `DUKE3D.PICKUPS` and
`DUKE3D.INTERACTIONS` using the formats in the matching `.example` files under
`Data/`. This keeps game rules out of engine code and avoids shipping an
unverified mapping.

This is an early, independently written gameplay foundation, not a complete
or compatibility-tested Duke3D port. Read [`PORT_STATUS.md`](PORT_STATUS.md)
for implemented systems and missing work. No original game source, scripts or
content are included. See [`Data/README.md`](Data/README.md) and
[`LICENSING.md`](LICENSING.md) before distributing builds.

## Developer console commands

The engine console is available when built with SDL2, OpenGL and Dear ImGui.
Press `~` to open it. Type `help` to list engine and game commands. The
console supports quoted text, command history with Up/Down, and Tab completion.

Duke3D adds these commands while its module is loaded:

- `duke_status`: show current health, armor and ammunition for the selected weapon.
- `duke_give_health <amount>`: add a positive amount of health, up to the normal limit.
- `duke_give_ammo <type> <amount>`: add ammunition. Types are `bullets`,
  `shells`, `rockets`, `pipebombs`, `shrinker`, `devastator`, `tripmines`,
  `freezer` and `expander`.
- `duke_save_slot <1-8>` / `duke_load_slot <1-8>`: save or load a numbered slot.
- `duke_demo_record <name>`: start an input recording.
- `duke_demo_stop`: save a recording or stop playback.
- `duke_demo_play <name>`: play a recording from the `Demos/` folder.

The console is an engine service. Game modules register and remove their own
commands during their lifetime; they do not create a separate console or
access the window and renderer directly. Demo recordings contain keyboard and
mouse input events, not game snapshots, and may differ if timing or content
changes. The `duke3d_content_check` executable checks a data directory and map
before a game session is started.


## Build and run automated checks

Configure with tests enabled (the Windows presets already do this):

```sh
cmake -S src -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The `duke3d_module_smoke` test creates temporary synthetic ART and BUILD map
files, loads the built Duke3D DLL through a manifest, runs four headless frames
and removes its fixture. It does not need original Duke3D data and does not
measure original-game compatibility.

## Validate a user-provided data directory

Run the content tool against the selected map:

```sh
duke3d_content_check <data-directory> <map-file>
duke3d_content_check --strict <data-directory> <map-file>
```

The default mode reports missing map-referenced ART tiles and optional
configuration files. Strict mode returns a failing exit code if referenced
tiles are missing or standard TABLES.DAT, PALETTE.DAT or LOOKUP.DAT files
cannot be loaded. This is a structural preflight, not a substitute for
launching the game and checking the map in the renderer.
