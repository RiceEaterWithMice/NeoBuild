# NeoBuild

NeoBuild is a cross-platform C++17 engine project built around a modernized BUILD-style world, renderer and game-module architecture. The standalone `BuildEngine` host loads game modules at runtime through the versioned BuildGame SDK. The host owns the process, platform window, graphics context, event loop and presentation; each game module owns its game-specific rules.

**Project status:** the engine and module framework are under active development. Duke3D and KenBuild are incomplete ports. In particular, the Duke3D module is not yet 1:1 with any original edition. Build success, module startup and a playable map are not proof of full game compatibility.

## What is in the repository

| Component | Role | Current status |
|---|---|---|
| `BuildEngineRuntime` | Shared engine library: world, resources, geometry, systems, view, renderer interfaces and audio | Active engine foundation |
| `BuildEngine` | Standalone host executable; loads one game module through a manifest or module path | Implemented host/module lifecycle |
| `BuildGameSDK` | Restricted C++ SDK for independently built game modules | Versioned API; current API version is 6 |
| `BuildEditor` | BUILD map editor with a separate editor UI and SDL2/OpenGL host | Active development |
| Duke3D module | Independently implemented Duke Nukem 3D game module | Partial gameplay/presentation port; major parity gaps remain |
| KenBuild module | Separately loaded KenBuild example/port | Partial gameplay port |
| Sample game and module template | Minimal loader regression target and SDK starting point | Examples, not complete games |

## Architecture

- **Host/runtime separation:** `BuildEngine.exe` owns the application loop, native window/context, input event pump, timing and presentation. `BuildEngineRuntime` owns the shared engine objects and services.
- **Game modules:** game DLLs implement the inherited `BuildGame` interface and expose the versioned `BuildGame_GetAPI` entry point. The host loads a `game.json` manifest and creates/destroys the module through its exported factory functions.
- **Typed service access:** engine and game imports/exports are object-pointer interfaces. Game modules do not own the host window or renderer backend.
- **No legacy BUILD global shim:** the implementation does not preserve the old `BUILD.H` global API or add a compatibility wrapper layer.

Read the [engine architecture](src/ARCHITECTURE.md) and the [engine/runtime developer guide](src/ENGINE_GUIDE.md) for the detailed ownership model, subsystem inventory and current implementation limits.

## Engine capabilities

The engine foundation includes:

- Loose-file and GRP archive access, BUILD LZW block/record handling, ART v1 tiles, BUILD v7 maps, palettes, lookup tables and game resource tables.
- Sector geometry, slopes, visibility queries, hitscan, movement/collision helpers and sprite ownership.
- A headless-capable host and an optional SDL2/OpenGL 3.3 core windowed renderer.
- View/viewport handling, automap and queued 2D overlays.
- Engine-owned input, timing, audio, console/debug overlay and native single-player DMO service interfaces.
- A map editor and a separate game-module SDK.

This list describes engine facilities, not a claim that the renderer or every game module reproduces the original BUILD engine's exact behavior. The [engine guide](src/ENGINE_GUIDE.md) records important renderer, collision, voxel, audio and networking limitations.

## Duke3D port status

The Duke3D code is an independently written implementation that uses the engine services and loads user-supplied game data. It is **not complete or 1:1**.

Important current limitations include:

- The `DUKE3D.SCRIPT` runtime is a NeoBuild-specific event language, not the original CON language or full `GAME.CON`/`USER.CON` execution environment.
- Player physics Parts 1A–1E are implemented and merged into `main` through PRs #32, #33, #34, #37 and #38. The work covers 30 Hz horizontal momentum, normal jump/fall and landing, source-based collision/portal/step/slope handling, native underwater/scuba/jetpack/crouch traversal, and fall reactions/knockback/death locks/respawn. This is a substantial movement baseline, not full original-player parity: engine collision is still a floating-point approximation rather than bit-exact Build; complete moving-sector carry and wall-aligned sprite collision, shared engine random ordering, toilet-specific transporter behavior, landing/death audio and palette/animation feedback, and DMO timing parity remain follow-up work. The optional ladder profile is a NeoBuild extension rather than confirmed Atomic v1.5 behavior. Weapons, world interactions, actors, bosses, HUD and audio still contain approximations or missing behavior.
- The OpenGL renderer has not been proven pixel-identical to the original BUILD renderer.
- The engine-owned DMO service has removed the custom `.D3D` replay format, but the supplied shareware 1.0/1.1 `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` use an earlier format that is not yet supported by the current codec.
- Original save-game and multiplayer compatibility are not established.

The [Duke3D port status](src/Games/Duke3D/PORT_STATUS.md), [parity audit](doc/DUKE3D_PARITY_AUDIT.md) and [parity roadmap/agent handoff](doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md) describe implemented behavior, missing work, test evidence and the recommended implementation order.

## Build requirements

- CMake 3.23 or newer.
- Ninja for the checked-in CMake presets and helper scripts.
- A C++17-capable MSVC, GCC or Clang toolchain.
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

- [Documentation index](doc/INDEX.md) — project memory, progress, technical notes and historical records.
- [Engine architecture](src/ARCHITECTURE.md) — module boundaries, ownership and lifecycle.
- [Engine developer guide](src/ENGINE_GUIDE.md) — subsystem implementation, build details and technical limitations.
- [Duke3D parity roadmap and agent handoff](doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md) — the implementation order and next task for coding agents.
- [Duke3D parity audit](doc/DUKE3D_PARITY_AUDIT.md) — current compatibility gaps.
- [Duke3D port status](src/Games/Duke3D/PORT_STATUS.md) — implemented systems and known limits.
- [Duke3D player physics work log](doc/DUKE3D_PLAYER_PHYSICS_2026-12-03.md) — completed Parts 1A–1E, source-backed movement behavior, validation notes and remaining physics gaps.
- [KenBuild module guide](src/Games/KenBuild/README.md) — module-specific build and port notes.
- [Game module template](src/Examples/GameModuleTemplate/README.md) — starting point for an external game DLL.
- [Build performance notes](doc/BUILD_PERFORMANCE.md) — CI timing, precompiled headers and compiler-cache findings.
