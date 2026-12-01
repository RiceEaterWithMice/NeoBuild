# KenBuild game module

KenBuild is the primary gameplay example for the BuildEngine host. It is a
separately compiled shared library that implements the `BuildGame` SDK, while
`BuildEngine.exe` retains window creation, input polling, renderer ownership,
timing and presentation.

## Build

Enable the game module when configuring the repository:

```sh
cmake -S . -B build -DBUILD_ENGINE_BUILD_KENBUILD_GAME=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

The build places `KenBuildGame` and `game.json` in `build/Games/KenBuild`.
The test suite includes generated map/ART fixtures and direct gameplay tests;
these are non-commercial test fixtures, not the original KenBuild assets.

## Run with original game data

Copy the legally obtained original KenBuild data files into
`Games/KenBuild/Data` (or the installed `Games/KenBuild/Data` directory). At
minimum, the original `nukeland.map` and `tiles000.art` are required:

```sh
BuildEngine --game Games/KenBuild/game.json
```

Headless loader smoke test:

```sh
BuildEngine --game Games/KenBuild/game.json --headless --frames 120
```

The source package does not include original game data. See `Data/README.md`
and `ATTRIBUTION.md` before supplying or redistributing assets.

## Controls in the current port

- Arrow keys: move / turn.
- Right Control + left/right: strafe.
- Comma / period: strafe.
- Left or right Shift: run.
- A / Z: move vertically while flying; otherwise adjust posture.
- Page Down / Page Up: adjust view horizon.
- Space: operate switches, interact with AL, and use water fountains.
- Keypad Enter: toggle automap.
- Escape: quit the host.

## Implemented gameplay slice

- Original board/resource startup conventions (`nukeland.map`, `stuff.dat`,
  `tiles000.art`, optional palette/tables, and optional voxel files).
- Player start sprite conventions: tile 120, status 8, cstat 1+256,
  clip distance 32, repeats 64, owner 4096.
- KenBuild input acceleration, angular velocity, 280 Hz timer cadence,
  3-tick simulation step, BUILD 16.14 movement-vector conversion, 128-unit
  clip radius, and 4<<8 vertical clearances.
- Slime-sector posture, A/Z vertical movement, gravity, flight pickup duration
  and doubled horizontal movement while flight is active.
- Sector trigger tags 1 and 2, and vertical door tags 6, 7 and 8. Door targets
  use neighboring sector heights, animate at the original 6-unit step, and can
  reverse while in motion.
- Wall tag-2 switches (over-texture only), sprite tag-4 switches, one-shot
  switch behavior, and the AL-to-Evil-AL interaction.
- Coin, diamond, coin-stack and gift-box health pickups; cannon, launcher and
  grab-cannon ammunition; airplane flight-time pickups; status-11 respawning
  and status-12 non-respawning pickup behavior.
- Continuous water-fountain healing, status-bar art, HUD text, inventory and
  flight-time readouts, and automap toggle.
- Optional voxel attachment for player and brown-monster sprite tiles.
- Sound effects from the original `WAVES.KWV` bank (inside `stuff.dat`, or a loose `waves.kwv`): pickup, door/sector and switch sounds with pan, distance attenuation and pitch jitter. A missing bank leaves the game silent. Distance attenuation and the pitch random source are approximations, not the original mixer.

This is still a partial KenBuild port, not a complete port of the original
game. In particular, weapon firing/projectiles, enemy AI and status-list
simulation, music (`.KDM`; the bank's instrument samples are loaded but no KDM sequencer exists), remaining sound events (weapons, damage, monsters), save/load/replay, multiplayer game rules, remaining
sector tags (including warp, swing, revolve and subway behavior), all original
HUD effects, and `.def` processing are not yet implemented. See
`ATTRIBUTION.md` for source references and port scope.
