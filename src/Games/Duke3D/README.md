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
The loader accepts `DUKE3D.GRP` or loose game files and a readable
`TILES000.ART` archive set. It detects shareware, registered and Atomic data
from their map/movie files. Copy `Data/DUKE3D.EDITION.example` to
`Data/DUKE3D.EDITION` to force `auto`, `shareware`, `registered` or
`atomic`. Auto mode treats a data set without registered-only markers as
shareware. The shareware menu uses How to Order; registered/Atomic menus use
Help. Edition-specific weapon views and the Plutonium Pak emblem are enabled
only when their ART frames exist. The default New Game map is `E1L1.MAP`;
a `DUKE3D.EPISODE` file can define a different start map and episode list.

## Menus and controls

The module opens at the Duke3D main menu. Choose **New Game**, select an
episode, then choose a skill level. The episode list groups maps named like
`E1L1.MAP`, `E2L1.MAP` and so on. Maps with custom names appear as their own
entry in the list.

The original six-entry main menu is **New Game**, **Options**, **Load Game**,
**Help** (registered/Atomic data) or **How to Order** (shareware data),
**Credits** and **Quit**. During a level, press `Escape` or `P` to open the
pause menu. It can resume, restart, save, load, change options, return to the
main menu or quit.

- `W`, `A`, `S`, `D` or arrow keys: move and turn
- Mouse: look around; the game captures the mouse while playing and releases it in menus
- `Shift`: move faster
- `Ctrl`: crouch or descend while the jetpack is active
- `Space`: jump or rise while the jetpack is active
- Left mouse button: fire
- `1` through `0`: select kick, pistol, shotgun, chaingun, RPG, pipe bomb, shrinker, devastator, trip mine or freeze ray
- `-`: select the expander
- Mouse wheel: cycle owned and supported weapons
- `B`: cycle carried inventory items
- `V`: use the selected inventory item
- `E`: use a nearby tagged object
- `Tab`: toggle the automap
- `F5` / `F9`: quick save / quick load
- `F12`: stop demo playback
- `~`: open or close the engine developer console (when ImGui is built)

The engine console also releases the mouse while it is open. The game captures
it again when play resumes. The HUD uses the standard Duke3D ART tile numbers
for the status bar, number graphics, inventory icons and weapon view. The
original ART files are not included; place data you are allowed to use in the
game's Data folder.

Player physics Parts 1A–1E are merged. They cover horizontal momentum,
jump/fall, collision and traversal, swimming/scuba/jetpack/crouch, fall
reactions, knockback and death/respawn handling. This is still partial
PLAYER.C parity; see [GAME_MODULE_PARITY.md](../../../doc/GAME_MODULE_PARITY.md)
for the remaining differences.

## Original CON files and Pluto

Duke3D imports its original CON files once when the game module starts. The
loader begins with `GAME.CON`, `DEFS.CON` and `USER.CON`, follows their
`include` statements, and creates one generated `.pluto` file for each source
under `Scripts/CON/`. A generated `manifest.pluto` records the load order.
The vendored Pluto VM loads those generated files; maps do not trigger another
CON read or conversion.

Loose `.con` files are deleted only after every generated file and the
manifest have been written successfully. CON entries inside a mounted GRP
archive remain in the archive: the engine does not rewrite or delete content
from the user's original game archive. The Pluto runtime retains tokenized CON source records in memory. The sound bank
uses those generated records to rebuild the legacy sound-number and alias tables
on later launches, after the original loose CON files have been removed.

Generated modules contain executable Pluto code for the CON statements that
the current compiler recognizes. The runtime registers `actor`/`useractor`
definitions and named states, actions, moves and AI, then runs actor handlers
against live map sprites on fixed updates. Conditions and implemented commands
are bridged to Duke3D's player, actor, sound and map-interaction systems.
Script-controlled actor health and death-state data are included in saves.

This is a substantial execution slice, not complete original CON compatibility.
The entire Atomic 1.5 instruction set is not implemented: complex expressions,
all array/variable forms, every conditional, every command, full useractor
types, actor physics and the original action/movement timing still need
source-backed implementation and comparison. Unsupported commands are reported
instead of silently accepted. Older token-only generated caches are rejected
and rebuilt from the original CON sources when those sources are still
available.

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

Common Duke3D enemies, pickups and weapon view tiles have built-in starting
rules based on the original game's tile numbers. Their health, damage and
behavior are simplified values, not a full recreation of the original game.
Add or replace entries in `DUKE3D.ACTORS`, `DUKE3D.PICKUPS` and
`DUKE3D.WEAPONS` when a map needs different values or extra tile frames.

Use `DUKE3D.INTERACTIONS`, `DUKE3D.WORLD`, `DUKE3D.OBJECTS` and
`DUKE3D.TRAVERSAL` for map-specific tagged behavior. The matching
`.example` files under `Data/` show each format. Original map data and
commercial assets are still supplied separately by the user.

This is an early, independently written gameplay foundation, not a complete
or compatibility-tested Duke3D port. Read [GAME_MODULE_PARITY.md](../../../doc/GAME_MODULE_PARITY.md)
for the current module status and missing work. No original game source, scripts or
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
- `duke_dmo_record <name>`: record a native single-player `.DMO` file.
- `duke_dmo_stop`: stop native demo recording or playback.
- `duke_dmo_play <name>`: play `Demos/<name>.DMO`.

The console is an engine service. Game modules register and remove their own
commands during their lifetime; they do not create a separate console or
access the window and renderer directly. DMO files store player input records,
not game snapshots. Playback is adapted to NeoBuild's current simulation and
is not guaranteed to be deterministic with the original Build engine. The
current engine codec does not yet decode the early 1.0/1.1 shareware DMO layout
used by the supplied `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO`; see
ENGINE_PARITY.md and GAME_MODULE_PARITY.md for the next compatibility
task. The `duke3d_content_check` executable checks a data directory and map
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
```

The tool returns a failing exit code when required palette/table data, legacy
sound definitions, the map, or a referenced non-empty ART image is missing or
invalid. It reports optional configuration files and unavailable default
weapon-view frames separately. This is a structural preflight, not a substitute
for launching the game and checking the map in the renderer.

When the repository shareware GRP is present, CTest also registers
`duke3d_shareware_module_smoke`. It copies the GRP into a temporary directory
and starts all six Episode 1 maps through the actual game module. The GRP is
not copied into the installed game package.
