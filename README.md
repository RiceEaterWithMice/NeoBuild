# NeoBuild

NeoBuild is a cross-platform C++17 BUILD-derived engine runtime with a
standalone `BuildEngine` host and separately loaded game modules. The host
owns the application loop, platform services and presentation; game modules
implement game-specific behavior through the versioned BuildGame SDK.

The repository includes the BuildEngine runtime, a host executable, a map
editor, KenBuild, a sample game module and an independently implemented
Duke3D module. Duke3D is still under development and is not yet 1:1 with the
original game. Its implemented features and known gaps are tracked in
[the port status](src/Games/Duke3D/PORT_STATUS.md) and
[the parity audit](doc/DUKE3D_PARITY_AUDIT.md).

## Project documentation

- [Engine architecture](src/ARCHITECTURE.md)
- [Duke3D parity roadmap and agent handoff](doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md)
- [Duke3D parity audit](doc/DUKE3D_PARITY_AUDIT.md)
- [Duke3D port status](src/Games/Duke3D/PORT_STATUS.md)
- [Duke3D licensing record](src/Games/Duke3D/LICENSING.md)
- [Example Duke3D data configuration](src/Games/Duke3D/Data/README.md)
- [Build and CI performance notes](doc/BUILD_PERFORMANCE.md)

## Requirements

- CMake 3.23 or newer and Ninja.
- A C++17 toolchain: MSVC, GCC or Clang.
- FluidSynth development files for the target platform. FluidSynth is the
  only MIDI synthesizer; there is no alternate synthesizer fallback.
- SDL2 and OpenGL 3.3 support for the windowed host and graphical editor.
  Headless builds can disable those optional components.

Supported CI targets are broader than the local examples: Windows x86/x64
and ARM32/ARM64, Linux x86/x64/ARM32/ARM64, macOS x64/ARM64 and BSD
amd64/ARM64. Consult `.github/workflows/` for the current exact runner and
test matrix.

Third-party dependencies and their license notices are kept under
`src/ThirdParty`. A General MIDI SoundFont must be supplied separately;
without one, MIDI playback remains silent. See
[DUKE3D_MUSIC.md](doc/DUKE3D_MUSIC.md) and
[FLUIDESYNTH_MIGRATION.md](doc/FLUIDESYNTH_MIGRATION.md).

## Build on Windows

Open the repository in VS Code and select a `win64-debug` or other Windows
CMake preset, or open a Visual Studio Developer Command Prompt from the
repository root and run:

```bat
cd src
cmake --preset win64-debug
cmake --build --preset win64-debug --parallel 4
ctest --test-dir build/win64-debug --output-on-failure
```

Other presets include `win64-release`, `win86-debug`,
`win86-release`, and Windows ARM32/ARM64 debug/release configurations.

The host executable is written to
`src/build/<preset>/bin/BuildEngine.exe`. The Duke3D module and manifest are
written to `src/build/<preset>/Games/Duke3D/`.

To launch Duke3D from a built Windows preset:

```bat
src\build\win64-debug\bin\BuildEngine.exe --game src\build\win64-debug\Games\Duke3D\game.json
```

The checked-in VS Code launch configurations use these current paths and
build tasks.

## Build on Linux

The helper script supports GCC, Clang with libstdc++, or Clang with libc++:

```sh
./cmake_linux.sh gcc debug
cmake --build build/gcc/debug --parallel
ctest --test-dir build/gcc/debug --output-on-failure
```

It also accepts `release` and `reldeb`. The helper uses Ninja and writes
its native build tree to the repository-level `build/<compiler>/<config>/`
directory. Direct CMake presets for Linux x86, x64 and ARM are in
`src/CMakePresets.json`.

## Build on macOS and BSD

Use CMake/Ninja with the development packages supplied by the platform
package manager. FluidSynth is required. SDL2/OpenGL can be enabled for the
windowed renderer when those packages are available; CI also verifies
headless configurations. The CI workflows contain reproducible dependency
installation and build commands for macOS, FreeBSD, NetBSD and OpenBSD.

## Game data

The Duke3D module requires game data that is not included in this repository.
Use only game data you are legally entitled to use. The content checker can
test whether an archive, ART data and a selected map can be loaded:

```sh
duke3d_content_check <data-directory> <map-file>
duke3d_content_check --strict <data-directory> <map-file>
```

This is a loading and structure check, not a full gameplay compatibility test.
The module reads user-supplied game content from its configured data directory.

## Licensing

The repository stores its project license at `.github/LICENSE.md`, while
third-party components keep their own notices. The Duke3D implementation's
source boundary and remaining licensing questions are recorded in
[src/Games/Duke3D/LICENSING.md](src/Games/Duke3D/LICENSING.md).

The original Duke3D source archive has been consulted as a behavioral
reference. This project does not claim formal clean-room certification or
grant a separate commercial license through this README. Copyright
ownership, contributor permissions, the scope of the repository license and
the relationship between the engine and the game module require review
before offering a dual license.

## Automated tests

The Windows, Linux, macOS and BSD CI workflows configure, build and run CTest
for their respective target architectures. Run CTest after building:

```sh
ctest --test-dir <build-directory> --output-on-failure
```

Duke3D module smoke tests generate temporary synthetic data where needed.
They verify module startup and shutdown paths, not complete original-game
compatibility. A green build/test matrix is necessary but is not evidence of
pixel-identical rendering or full gameplay parity.
