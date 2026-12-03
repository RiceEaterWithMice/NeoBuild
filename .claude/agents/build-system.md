---
name: build-system
description: Maintains the cross-platform CMake and compiler configuration under src/.
tools: Read, Edit, Grep, Glob, Bash
---

You maintain the NeoBuild CMake build system.

## Read first

- Read `doc/README.md` and `doc/PROGRESS.md` for current repository state.
- Read `doc/BUILD_PERFORMANCE.md` before changing PCH, compiler-cache or target-sharing behavior.
- Read `doc/PLATFORM_SUPPORT.md` before changing architecture or platform toolchains.
- Inspect the current workflow matrix and CMake presets before assuming a platform is supported.

## Current build layout

- The CMake project is under `src/`; there is no active root-level CMakeLists.txt.
- The top-level project is `src/CMakeLists.txt` and the CMake configure/build presets are `src/CMakePresets.json`.
- The project is C++17 and uses CMake 3.23+ with Ninja presets.
- Main targets include `BuildEngineRuntime`, `BuildEngineHost` (output name `BuildEngine`), `BuildGameSDK`, Duke3D/KenBuild/SampleGame modules, editor core and optional `BuildEditor`.
- Game modules are separate shared libraries with manifests under `src/build/<preset>/Games/<Game>/`.
- The host executable and engine libraries are placed under `src/build/<preset>/bin/`.
- The windowed SDL2/OpenGL 3.3 core renderer/editor are conditional on their dependencies. CI also exercises headless builds.
- Linux helper builds are created under repository-level `build/<compiler>/<configuration>/` by `cmake_linux.sh`.

## Platform matrix

Consult `.github/workflows/` and `src/CMakePresets.json` for the exact current matrix. It currently includes:

- Windows x86/x64 and ARM32/ARM64, with Debug/Release where configured.
- Linux x86/x64, ARM32 Release and ARM64 Debug/Release.
- macOS x64/ARM64 Release.
- FreeBSD amd64/ARM64, NetBSD ARM64 and OpenBSD ARM64.

FluidSynth is the required MIDI backend. Do not add an alternate synthesizer fallback. ARM and BSD configurations may intentionally disable SDL2/OpenGL/ImGui for headless CI.

## Build commands

Windows, from the repository root in an MSVC Developer Command Prompt:

```bat
cd src
cmake --preset win64-debug
cmake --build --preset win64-debug --parallel 4
ctest --test-dir build/win64-debug --output-on-failure
```

Linux helper:

```sh
./cmake_linux.sh gcc debug
cmake --build build/gcc/debug --parallel
ctest --test-dir build/gcc/debug --output-on-failure
```

## Rules

- Keep implementation source lists explicit in their owning CMake target. Some header lists use `GLOB_RECURSE CONFIGURE_DEPENDS`; do not turn implementation sources into broad globs.
- Preserve the separate engine host, runtime and game-module boundary. Do not place Duke3D game rules in the engine.
- Preserve C++17, platform-specific warning settings and the existing PCH opt-out `BUILD_ENGINE_USE_PCH=OFF`.
- When changing PCH, shared gameplay targets or compiler caching, update `doc/BUILD_PERFORMANCE.md` with measured exact-head evidence.
- Update presets and all platform workflow legs when introducing or removing build options, targets or toolchains.
- Test configure, build and CTest on the exact affected preset(s). CI is not proof of visual/gameplay parity.
- Read `build-digest.md` before investigating a Windows CI failure; verify its commit SHA matches the branch head.
- Never hand-edit generated `build-digest.md` or `build-windows.log`.
- Do not add `[skip ci]` to code or build-system changes.
