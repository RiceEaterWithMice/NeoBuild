# NeoBuild

NeoBuild is a cross-platform C++20 engine project built around a modernized BUILD-style world, renderer and game-module architecture. The standalone `BuildEngine` host loads game modules at runtime through the versioned BuildGame SDK. The host owns the process, platform window, graphics context, event loop and presentation; each game module owns its game-specific rules.

**Project status:** the engine and module framework are under active development. Duke3D and KenBuild are incomplete ports. In particular, the Duke3D module is not yet 1:1 with any original edition. Build success, module startup and a playable map are not proof of full game compatibility.

## What is in the repository

| Component | Role | Current status |
|---|---|---|
| `BuildEngineRuntime` | Shared engine library: world, resources, geometry, systems, view, renderer interfaces and audio | Active engine foundation |
| `BuildEngine` | Standalone host executable; loads one game module through a manifest or module path | Implemented host/module lifecycle |
| `BuildGameSDK` | Restricted C++ SDK for independently built game modules | Version 9 (engine import API version 6) |
| `BuildEditor` | BUILD map editor with a separate editor UI and SDL2/OpenGL host | Active development |
| Duke3D module | Independently implemented Duke Nukem 3D game module | Partial gameplay/presentation port; major parity gaps remain |
| KenBuild module | Separately loaded KenBuild example/port | Partial gameplay port |
| Sample game and module template | Minimal loader regression target and SDK starting point | Examples, not complete games |

## Architecture

- **Host/runtime separation:** `BuildEngine.exe` owns the application loop, native window/context, input event pump, timing and presentation. `BuildEngineRuntime` owns the shared engine objects and services.
- **Game modules:** game DLLs implement the inherited `BuildGame` interface and expose the versioned `BuildGame_GetAPI` entry point. The host loads a `game.json` manifest and creates/destroys the module through its exported factory functions.
- **Typed service access:** engine and game imports/exports are object-pointer interfaces. Game modules do not own the host window or renderer backend.
- **No legacy BUILD global shim:** the implementation does not preserve the old `BUILD.H` global API or add a compatibility wrapper layer.

Read [ENGINE_ARCHITECTURE.md](doc/ENGINE_ARCHITECTURE.md) for ownership and module boundaries. The engine and game compatibility assessments are kept separately in ENGINE_PARITY.md and GAME_MODULE_PARITY.md.

## Engine capabilities

The engine foundation includes:

- Loose-file and GRP archive access, BUILD LZW block/record handling, ART v1 tiles, BUILD v7 maps, palettes, lookup tables and game resource tables.
- Sector geometry, slopes, visibility queries, hitscan, movement/collision helpers and sprite ownership.
- A headless-capable host and an optional SDL2/OpenGL 3.3 core windowed renderer.
- View/viewport handling, automap and queued 2D overlays.
- Engine-owned input, timing, audio, console/debug overlay and native single-player DMO service interfaces.
- A map editor and a separate game-module SDK. The graphical editor uses one host-owned ImGui context and a single imslug OpenGL renderer for editor UI and the embedded Game tab. Dear ImGui is statically compiled into the editor and engine runtime; both copies use the same host context and allocator callbacks copied from the runtime through `BuildEngineExports`, so no separate ImGui DLL is needed. imslug is built from `src/ThirdParty/imslug`, and Roboto-Medium is loaded through the engine filesystem.

This list describes available engine facilities, not original-BUILD compatibility. See ENGINE_PARITY.md for renderer, collision, voxel, audio and networking limits.

## Parity status

Parity is tracked in two separate documents. [Engine parity](doc/ENGINE_PARITY.md) covers the shared BuildEngine runtime and host services against BUILD. [Game-module parity](doc/GAME_MODULE_PARITY.md) covers Duke3D, KenBuild and the sample module against their original games.

Build success, module startup, a playable map and synthetic tests are engineering checks, not proof of original-engine or original-game compatibility.

## Build requirements

- CMake 3.23 or newer.
- Ninja for the checked-in CMake presets and helper scripts.
- A C++20-capable MSVC, GCC or Clang toolchain.
- FluidSynth development files for native builds. FluidSynth is the required MIDI synthesizer; there is no alternate synthesizer fallback.
- SDL2 and OpenGL 3.3 development/runtime support for windowed execution and the graphical editor. Headless configurations can disable those optional components.

Third-party dependencies and their license notices are kept under `src/ThirdParty/`. A General MIDI SoundFont must be supplied separately; without one, MIDI playback remains silent.

## Build and test

### Windows

Open the repository in VS Code and select a Windows CMake preset, or use a Visual Studio Developer Command Prompt from the repository root:

```bat
cd src
cmake --preset win64-debug
cmake --build --preset win64-debug --parallel 4
ctest --test-dir build/win64-debug --output-on-failure
```

Other presets include `win64-release`, `win86-debug`, `win86-release`, and Windows ARM32/ARM64 Debug/Release. The VS Code tasks and launch configurations use the current preset layout.

### Linux

The repository helper supports GCC, Clang with libstdc++, or Clang with libc++:

```sh
./cmake_linux.sh gcc debug
cmake --build build/gcc/debug --parallel
ctest --test-dir build/gcc/debug --output-on-failure
```

Use `release` or `reldeb` as the second argument for other configurations. Direct presets for Linux x86, x64 and ARM are in `src/CMakePresets.json`.

### macOS

From `src/`, use the preset matching the host architecture:

```sh
cmake --preset macos-arm64-release
cmake --build --preset macos-arm64-release
ctest --test-dir build/macos-arm64-release --output-on-failure
```

For an Intel Mac, use `macos-x64-release`. See `.github/workflows/` for the exact CI matrix and dependency setup used by the BSD targets.

### Output locations

CMake presets place outputs under `src/build/<preset>/`:

- Host executable: `src/build/<preset>/bin/BuildEngine.exe` on Windows, or `BuildEngine` on POSIX.
- Editor executable: `src/build/<preset>/bin/BuildEditor.exe` on Windows, when the editor/windowed dependencies are enabled.
- Game modules and manifests: `src/build/<preset>/Games/<GameName>/`.

### Build Editor

The editor uses the same shared `BuildEngineRuntime` library as the game host. Its 3D viewport reuses the engine renderer and geometry services. Select the game project root (`MyGame/`), not its `Data/` subfolder: the editor discovers `Data/`, `game.json` and the module path relative to that root, then loads the module automatically when the manifest is found. A project can also keep loose assets or a GRP archive directly in its root.

The Map view workspace has real `Map` and `Game` tabs in the same docked pane; the Game tab is not a separate floating ImGui window. It loads a `game.json` manifest into a separate `BuildEngine` instance and a reusable `BuildGameSession`. The game engine borrows the editor's SDL window and OpenGL context without taking ownership of them, and keeps its own world, resources, audio and game-module lifetime. Play from here saves the current editor map to a temporary BUILD v7 map and calls the optional `BuildGame::StartEditorMap` SDK hook; Duke3D implements this hook. A module that does not implement it can still run in the Game tab, but cannot start an arbitrary editor map. View actors has separate tabs for placed map sprites and the complete ART archive, including unused tile entries and intentional blank frames.

Run it with an optional game-resource folder and map:

```bat
src\build\win64-debug\bin\BuildEditor.exe --game "D:\Games\Duke3D" "D:\Maps\E1L1.MAP"
```

When no valid game project is found, the editor offers detected folders and a browser for selecting one manually. The chosen project root is remembered between runs. `--game` accepts the project root; `--module` remains available to override manifest discovery. `BUILD_GAME_DIR` adds a folder to the discovery search. The editor stores `imgui.ini` and `editor.settings` in the selected project folder through the engine filesystem, alongside the project's recent-map list. Editor UI and the embedded Game overlay share one host-owned ImGui context and one imslug OpenGL renderer. Roboto-Medium is loaded from `Fonts/Roboto-Medium.ttf` through `BuildFileSystem`; the build copies that font beside the runtime.

The map view, Tiles and Inspector can be docked or tabbed. Messages and the engine-backed Console share the bottom Output panel. Press `~` to switch to the Console tab; logs and commands from the embedded Game session appear in that same console. In 3D mode the dockspace background is transparent behind the Map view, so the engine's rendered world remains visible beneath the ImGui grid and controls. The Map view uses a whole-map editor pass and displays sector floors, ceilings and wall spans even when their ART texture is missing; parallax planes are shown as map surfaces instead of an infinite sky. Sector outlines remain visible over the surfaces so adjacent and coplanar regions are easier to distinguish. The initial camera frames the map's full 3D bounds with an aspect-correct perspective view and starts close enough for the level to occupy a useful part of the viewport. The editor grid is fixed to the loaded map's world coordinates and does not move with the camera; its colored axes pass through the map bounds center. Use the mouse wheel while the pointer is over the 3D viewport to move toward or away from the map, even when the Console input retains keyboard focus; scrolling over the Console or other panels does not zoom the map. Hold Shift while scrolling for larger steps. Use View > Fit map to window to restore the initial framing. Use WASD to fly, right-drag to look, and Q/E to change height. The view gizmo in the top-right corner supports orbit, pan and dolly. The 3D status line reports sector, wall and sprite counts to help distinguish an empty map from a rendering problem. Click sector floors or ceilings, walls, and placed sprites to select them; sprite picking intersects the actual rendered quad at the cursor, so wall-mounted tiles are selected instead of the sector behind them. The selected face, wall or sprite receives a visible outline in the viewport. Wall-aligned sprites use a small polygon depth offset to prevent z-fighting with the wall behind them. Sprite placement and player-start placement use the same camera-matched ray as selection, while floor placement ignores sprites already in front of the floor. ART tile animations advance while the 3D editor view is rendering; game-specific actor logic is not run because the editor does not load a game module. The Near and Far controls adjust the camera clip range. Tile thumbnails use a transparent image surface with only the selected tile's outline shown. Sector topology editing remains available in 2D mode, and both views edit the same document.

### Run Duke3D

After building the Duke3D module and placing data you are legally entitled to use in its configured data directory:

```bat
src\build\win64-debug\bin\BuildEngine.exe --game src\build\win64-debug\Games\Duke3D\game.json
```

On POSIX, use the executable without the `.exe` suffix. The manifest determines the module path and content directory. See [Duke3D data setup](src/Games/Duke3D/Data/README.md) and the [Duke3D module guide](src/Games/Duke3D/README.md).

### Tests and compatibility

Run CTest from the selected build directory after compiling:

```sh
ctest --test-dir <build-directory> --output-on-failure
```

The CI workflows cover Windows x86/x64/ARM32/ARM64, Linux x86/x64/ARM32/ARM64, macOS x64/ARM64 and BSD targets. Always check the current workflow matrix for the exact configurations.

Synthetic module smoke tests and asset-structure checks validate specific loading/startup paths. They do **not** prove complete gameplay, renderer, audio, demo, save-game or multiplayer compatibility with the original games.

## Licensing and game data

Original commercial game data is not included in this repository. Use only game data you are legally entitled to use. Missing required game assets must remain explicit errors; do not add cross-edition fallback assets or fabricated substitutes.

The original Duke3D source archive has been consulted as a behavioral reference. This project must not be described as formally clean-room. Do not copy original game source, CON scripts, maps, graphics, music or sounds into the implementation or repository. The original game data and third-party source licenses remain separate from the NeoBuild project license.

See [Duke3D licensing notes](src/Games/Duke3D/LICENSING.md), [the engine license](.github/LICENSE.md) and the notices included with third-party components. Copyright ownership, contributor permissions, the scope of the repository license and the relationship between the engine and game modules require review before any dual-licensing or commercial-distribution claim.

## Documentation map

- [Engine parity](doc/ENGINE_PARITY.md) — shared BUILD engine compatibility.
- [Game-module parity](doc/GAME_MODULE_PARITY.md) — Duke3D and KenBuild compatibility.
- [Engine architecture](doc/ENGINE_ARCHITECTURE.md) — ownership, lifecycle and module boundaries.
- [Documentation index](doc/INDEX.md) — focused technical references and project memory.
- [Duke3D module guide](src/Games/Duke3D/README.md) — build, setup, controls and configuration.
- [KenBuild module guide](src/Games/KenBuild/README.md) — build, setup and controls.
- [Game module template](src/Examples/GameModuleTemplate/README.md) — starting point for another game DLL.
- [Build performance](doc/BUILD_PERFORMANCE.md) — CI timing, precompiled headers and compiler-cache findings.
