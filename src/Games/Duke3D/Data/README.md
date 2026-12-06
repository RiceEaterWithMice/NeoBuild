# Duke3D game data

Place game data that you are legally entitled to use in this folder. The
engine does not include commercial game data, maps, music, sounds or artwork.

The game module can read a GRP archive or loose files through the engine file
system. The GRP itself is only a container; it may be omitted when the same
files are supplied loose.

## Selecting the game edition

The module detects the edition from mounted game data. Episode 2/3 maps
identify registered data; Episode 4 or `LOGO.ANM` identifies Atomic Edition.
When none of those markers exists, auto mode selects shareware. To override
detection, copy `DUKE3D.EDITION.example` to `DUKE3D.EDITION` and choose:

- `auto`: detect from the available files.
- `shareware`: force the shareware menu and How to Order pages.
- `registered`: use the registered menu with Help.
- `atomic`: use the Atomic Edition menu with Help.

The setting changes edition-specific presentation and asset validation; it
does not create missing maps, ART, audio or other game content. A forced
edition still requires all assets used by that edition.

The following assets are required. Missing or invalid assets stop Duke3D
startup or the affected map load; the module does not substitute generated,
default or text-only artwork:

- `TILES000.ART` and the sequential ART archives used by the installed game.
- `TABLES.DAT`, `PALETTE.DAT` and `LOOKUP.DAT`.
- On first import, either `USER.CON` with its referenced core VOC files, or
  `DUKE3D.SOUNDS` with every required WAV/VOC file referenced by its aliases.
  After import, the generated Pluto CON modules retain the sound definitions
  used by the sound bank on subsequent launches.
- The selected map and every non-empty ART image referenced by its sectors,
  walls and sprites.
- The required menu and HUD ART tiles. The Plutonium Pak badge, weapon-view
  frames and edition-specific weapon sounds are optional when absent from an
  edition; unavailable weapon presentations are disabled individually.

When `DUKE3D.SOUNDS` is absent, the module reads core sound definitions from
the loaded CON records. On the first import those records come from
`USER.CON` and `DEFS.CON`; after loose source cleanup, the same records are
restored from generated Pluto modules. The referenced VOC files are resolved
through the engine file system. This also recognizes Atomic Edition's
`CAT_FIRE` and `EXPANDERSHOOT` definitions. The engine
accepts both Creative VOC and uncompressed PCM WAV files. A custom
`DUKE3D.SOUNDS` manifest overrides legacy discovery and must define the core
aliases used by the module. Add `menu_move`, `menu_confirm`, `menu_back`,
`intro_bomb`, `intro_flyby` and `intro_finish` to that manifest to retain the
stock menu and title-intro effects.

When `DUKE3D.MUSIC` is absent, the module automatically uses the original
Episode 1 assignments for `E1L1.MAP` through `E1L6.MAP` when those MIDI files
are present. Maps without an explicit or known fallback track run without
music. A supplied `DUKE3D.MUSIC` manifest makes its entries authoritative and
is validated strictly. See `doc/DUKE3D_MUSIC.md` for the manifest format and
`DUKE3D.MUSIC.shareware.example` for the six shareware mappings. The file
`DUKE3D.SOUNDS.shareware.example` shows the equivalent VOC aliases.

The following optional text files connect map data to the independently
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
- `DUKE3D.OBJECTS`: keycard doors, switches, breakable sprites and explosive barrels.
- `DUKE3D.TRAVERSAL`: water and ladder sector movement rules.
- `DUKE3D.EPISODE`: starting map, level titles, par times and routed exits.
- `DUKE3D.EDITION`: optional `auto`, `shareware`, `registered` or `atomic` selector.
- `DUKE3D.CFG`: saved mouse sensitivity, inverted look and always-run options.
- `Demos/`: input recordings written by the demo console commands.

Original `GAME.CON`, `DEFS.CON` and `USER.CON` files are imported once at
module startup and converted to generated Pluto modules under `Scripts/CON/`.
The importer follows `include` directives. It deletes loose CON source files
only after the complete generated set and manifest have been written. Source
entries inside a mounted GRP archive are left untouched. See the Duke3D module
guide for the current CON command-execution parity status.

`DUKE3D.ACTORS` and `DUKE3D.PICKUPS` can change or add to the built-in
starting rules for common Duke3D tile numbers. A custom entry for a tile
replaces its default rule. The example files show the format; their sample
values are still placeholders. `DUKE3D.WEAPONS` can replace the default
weapon view tiles.

The shareware example files document paths that exist in the shareware GRP;
they do not copy those sounds or tracks into the module. Every path in an
explicit manifest must be present and readable. Only add audio and game data
that you have permission to use. Game data is not installed with the game
module by CMake.

`DUKE3D.OBJECTS.example` documents optional key-locked doors, linked switches, and breakable sprite definitions. Copy it to `DUKE3D.OBJECTS` and assign tile/tag values from your own map data. `DUKE3D.EPISODE.example` shows how to set up map progression and secret exits. `DUKE3D.CFG.example` shows the supported player settings; the game writes the active settings to `DUKE3D.CFG`.


### One intentional empty ART animation frame

The original storm icon at tile 4894 alternates with nonexistent tile 4895.
This is intentional original-game content and does not mean that an ART archive
is missing. The module allows only this specific empty animation frame; other
missing or invalid animation frames still stop startup. See
[doc/DUKE3D_ART_ANIMATIONS.md](../../../../doc/DUKE3D_ART_ANIMATIONS.md).
