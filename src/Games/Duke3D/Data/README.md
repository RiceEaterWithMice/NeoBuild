# Duke3D game data

Place game data that you are legally entitled to use in this folder. The
engine does not include commercial game data, maps, music, sounds or artwork.

The game module can read a GRP archive or loose files through the engine file
system. It currently looks for data such as `DUKE3D.GRP`, `TILES000.ART`,
`TABLES.DAT`, `PALETTE.DAT`, `LOOKUP.DAT` and the map selected by the
main menu.

The following optional text files connect the map data to the independently
written gameplay systems. Copy an example file to its active name and replace
placeholder values with values from data you are allowed to use:

- `DUKE3D.ACTORS`: actor health, movement, attack style and optional enemy
  projectile speed, damage, projectile tile and impact tile.
- `DUKE3D.PICKUPS`: health, armor, ammunition, weapons, inventory and keycard pickups.
- `DUKE3D.INTERACTIONS`: tagged ceiling and floor movement.
- `DUKE3D.WORLD`: moving walls, transporters and damaging sector hazards.
- `DUKE3D.SCRIPT`: map events, player rewards, simple conditions and variables.
- `DUKE3D.WEAPONS`: optional weapon HUD, firing, projectile and impact tile IDs,
  plus an optional firing sound alias.
- `DUKE3D.SOUNDS`: sound alias names and paths to user-supplied WAV files.
- `DUKE3D.OBJECTS`: keycard doors, switches, breakable sprites and explosive barrels.
- `DUKE3D.TRAVERSAL`: water and ladder sector movement rules.
- `DUKE3D.EPISODE`: starting map, level titles, par times and routed exits.
- `DUKE3D.CFG`: saved mouse sensitivity, inverted look and always-run options.
- `Demos/`: input recordings written by the demo console commands.

`DUKE3D.SCRIPT` is a small, new event language for this module. It is not the
original CON language and it does not load or translate original CON files.
See `DUKE3D.SCRIPT.example` for its syntax. Script `activate` commands use
rules from `DUKE3D.INTERACTIONS` and `DUKE3D.WORLD`.

`DUKE3D.ACTORS` and `DUKE3D.PICKUPS` can change or add to the built-in
starting rules for common Duke3D tile numbers. A custom entry for a tile
replaces its default rule. The example files show the format; their sample
values are still placeholders. `DUKE3D.WEAPONS` can replace the default
weapon view tiles.

Sound examples are paths only; no sound files are included. Only add audio and
game data that you have permission to use. The original game assets remain
separate from this new module. No commercial artwork, map data, music or sound
recordings are included here.

`DUKE3D.OBJECTS.example` documents optional key-locked doors, linked switches, and breakable sprite definitions. Copy it to `DUKE3D.OBJECTS` and assign tile/tag values from your own map data. `DUKE3D.EPISODE.example` shows how to set up map progression and secret exits. `DUKE3D.CFG.example` shows the supported player settings; the game writes the active settings to `DUKE3D.CFG`.
