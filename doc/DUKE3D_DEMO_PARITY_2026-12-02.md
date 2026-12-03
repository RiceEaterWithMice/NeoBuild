# Duke3D native DMO parity — 2026-12-03

## Format and ownership

The engine-owned `BuildDemoSystem` reads and writes the original single-player Duke3D demo stream versions used by VOLUMEONE/shareware (version byte 27) and Atomic/registered v1.5 (version byte 116).

The service is implemented in:

- `src/Engine/Systems/BuildDemoSystem.h`
- `src/Engine/Systems/BuildDemoSystem.cpp`

`BuildEngine` initializes and shuts down the service with the other engine modules. It exposes the service through `BuildEngineImports::demos`, and the game-module loader forwards that pointer as `BuildGameImports::demos`. Duke3D borrows the engine-owned service; it does not initialize or shut it down itself.

The previous game-local `Duke3DDmoSystem` copy has been removed. The separate NeoBuild `.D3D` generic input-event replay implementation has also been removed entirely, including its source/header, commands, tests and CMake entries. There is no second demo format or extension fallback: native `.DMO` is the only demo recording/playback format.

## Native stream implementation

The codec writes fields explicitly in little-endian order and does not serialize compiler structs. The supported single-player v1.5 header is 675 bytes and contains the tic count, version, episode/level/skill, game flags, single-player settings, fixed player-name storage, autorun, board name and aim mode. Each input record is 12 bytes, matching the original 32-bit Watcom record layout, including its padding.

Recording uses the original 2,520-record flush boundary. Records are compressed through the engine LZW module in bounded blocks; the writer emits the original raw-block fallback representation when it cannot use a compressed dictionary block. The reader accepts both raw fallback blocks and dictionary-coded LZW blocks, validates record counts and sizes, and rejects truncated, unsupported or trailing data. The maximum file size and frame count are bounded.

The service provides a 26-tic-per-second accumulator. The Duke3D module adapts recorded angle, horizon, forward/sideways movement and action bits into its current player, weapon, inventory and interaction systems. This is an adapter to NeoBuild's gameplay simulation, not a deterministic reproduction of original Build physics, collision, weapon timing, actors, random state or multiplayer.

## Game integration

- The Options Record row arms recording for the next level or starts/stops recording during a session.
- `duke_dmo_record <name>` records a named native demo.
- `duke_dmo_play <name>` plays `Demos/<name>.DMO`.
- `duke_dmo_stop` stops native recording or playback.
- `F12` exits explicit DMO playback.
- The title screen attempts `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` after 45 seconds of idle time, returning to the menu when playback ends.

The attract sequence is an intentional menu-background feature. The consulted v1.5 source initializes `which_demo` to zero, so automatic title playback was disabled in that original code path; do not describe the 45-second attempt as exact original behavior.

## Tests and external compatibility status

`TestAtomicDmoFiles` covers the engine service through `BuildEngineImports`, recording and reading 2,521 frames across the 2,520-record batch boundary, v27/v116 headers, map-derived header values, tic-rate accumulation, truncated headers, unsupported versions and trailing/invalid data.

The repository's supplied `screenshots/DUKE3D/DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` have version byte zero at offset 4. They have not been identified as v27 or v116 files and are not valid golden fixtures for the supported v1.5 codec. No external known-good v27/v116 stock demo has yet been decoded and compared. The writer/reader therefore has source-layout and internal regression coverage, but external interoperability is not fully proven.

Only single-player DMO is supported. Multiplayer/co-op streams are rejected. The game action bridge covers movement, view adjustment, fire, weapon selection, inventory, holster, quick kick, jetpack, turn-around and near-tag use; exact original action timing remains limited by the adapted gameplay simulation.

## Validation status

The code and tests have been pushed on PR #23. Check the exact current head's Linux, Windows, macOS and BSD CI runs before treating the latest changes as validated. No local build or CTest run is claimed for the current branch because this session could not obtain a working repository checkout for local compilation.
