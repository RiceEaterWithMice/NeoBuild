# Duke3D native DMO parity — 2026-12-03

## Format and ownership

The engine-owned `BuildDemoSystem` currently accepts version-byte values 27 and 116 under its newer single-player stream assumptions. Treat these as implementation constants until each value/header generation is verified against the exact original game version. This implementation does **not** yet support the early Duke3D 1.0/1.1 shareware DMO format used by the supplied `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` files.

The service is implemented in:

- `src/Engine/Systems/BuildDemoSystem.h`
- `src/Engine/Systems/BuildDemoSystem.cpp`

`BuildEngine` initializes and shuts down the service with the other engine modules. It exposes the service through `BuildEngineImports::demos`, and the game-module loader forwards that pointer as `BuildGameImports::demos`. Duke3D borrows the engine-owned service; it does not initialize or shut it down itself.

The previous game-local `Duke3DDmoSystem` copy has been removed. The separate NeoBuild `.D3D` generic input-event replay implementation has also been removed entirely, including its source/header, commands, tests and CMake entries. There is no second demo format or extension fallback: native `.DMO` is the only demo recording/playback format.

## Native stream implementation

The codec writes fields explicitly in little-endian order and does not serialize compiler structs. The current parser assumes a 675-byte extended header containing the tic count, version, episode/level/skill, game flags, single-player settings, fixed player-name storage, autorun, board name and aim mode. It then reads 12-byte input records. These assumptions describe the current implementation; verify the exact header length, version mapping and record layout against the original target sources before claiming compatibility with a particular registered or Atomic release.

Recording uses the original 2,520-record flush boundary. Records are compressed through the engine LZW module in bounded blocks; the writer emits the original raw-block fallback representation when it cannot use a compressed dictionary block. The reader accepts both raw fallback blocks and dictionary-coded LZW blocks, validates record counts and sizes, and rejects truncated, unsupported or trailing data. The maximum file size and frame count are bounded.

The service currently provides a 26-tic-per-second accumulator for the supported implementation path. Verify whether the legacy 1.0/1.1 demos use the same clock before reusing this timing. The Duke3D module adapts the newer records' angle, horizon, forward/sideways movement and action bits into its current player, weapon, inventory and interaction systems. This is an adapter to NeoBuild's gameplay simulation, not a deterministic reproduction of original Build physics, collision, weapon timing, actors, random state or multiplayer.

## Game integration

- The Options Record row arms recording for the next level or starts/stops recording during a session.
- `duke_dmo_record <name>` records a named native demo.
- `duke_dmo_play <name>` plays `Demos/<name>.DMO`.
- `duke_dmo_stop` stops native recording or playback.
- `F12` exits explicit DMO playback.
- The title screen attempts `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` after 45 seconds of idle time, returning to the menu when playback ends.

The attract sequence is an intentional menu-background feature. The consulted v1.5 source initializes `which_demo` to zero, so automatic title playback was disabled in that original code path; do not describe the 45-second attempt as exact original behavior.

## Tests and external compatibility status

`TestAtomicDmoFiles` covers the engine service through `BuildEngineImports`, recording and reading 2,521 frames across the 2,520-record batch boundary, the implementation's v27/v116 constants, map-derived header values, tic-rate accumulation, truncated headers, unsupported versions and trailing/invalid data.

**Correction — supplied shareware 1.0/1.1 demos:** The user's shareware distribution includes `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO`. These are early-format stock demos, not unknown files whose version byte is zero. In the 1.0/1.1 nine-byte header, offset 4 is the episode index (zero means Episode 1), followed by map at offset 5, skill at offset 6 and a two-byte player value at offset 7. The header begins with a 32-bit tic count. The old per-player input record is 10 bytes: signed 16-bit movement X, signed 16-bit movement Y, signed 16-bit turn value and a 32-bit action mask. Therefore the current parser's interpretation of offset 4 as a version and its 675-byte header/12-byte record assumptions cannot decode these demos. Add a separate legacy reader rather than changing the newer parser to guess based on one byte.

The early codec's compression/delta rules, timing rate, multi-level tic-count behavior and full action mapping still need source- and fixture-backed verification. Later-generation DMO header sizes/version identifiers also need to be checked against the exact target releases; do not infer v1.4/v1.5 from public format summaries alone. No original sample has yet been proven to play deterministically through NeoBuild's simulation.

Only single-player DMO is supported. Multiplayer/co-op streams are rejected. The game action bridge covers movement, view adjustment, fire, weapon selection, inventory, holster, quick kick, jetpack, turn-around and near-tag use; exact original action timing remains limited by the adapted gameplay simulation.

## Validation status

PR #23 was merged into `main` on 2026-12-03 (merge commit `63d44f646842f8d971a149bff1f09fc284c449cb`). That merge records the engine ownership and the newer codec implementation; it does not close the legacy shareware DMO gap described above. Before further changes, refresh CI and test status from the current `main` head. Do not reuse the historical PR run IDs or claim full DMO compatibility from internal round-trip tests.
