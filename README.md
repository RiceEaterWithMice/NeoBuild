# Duke3DX

Duke3DX is a C++17 BUILD-compatible engine runtime with a separately loaded,
independently implemented Duke Nukem 3D game module.

The Duke3D module uses the engine's game SDK and reads original-format game
content supplied by the user. Original commercial game data is not included.
The module is a development port: its current feature set and known limits are
listed in [the port status](src/Games/Duke3D/PORT_STATUS.md).

## Project status

The repository contains the BuildEngine runtime, a host executable, a map
editor, the KenBuild module, a sample module and the Duke3D module. The engine
and game modules are under active development. Do not treat the Duke3D module
as a complete or compatibility-tested release yet.

Useful project notes:

- [Engine architecture](src/ARCHITECTURE.md)
- [Duke3D port status](src/Games/Duke3D/PORT_STATUS.md)
- [Duke3D licensing record](src/Games/Duke3D/LICENSING.md)
- [Example Duke3D data configuration](src/Games/Duke3D/Data/README.md)

## Requirements

- Windows 10 or newer
- CMake 3.23 or newer
- Ninja
- Visual Studio with the Desktop C++ workload
- A matching MSVC environment for the selected x86 or x64 preset

Third-party dependencies and their notices are kept under `src/ThirdParty`.

## Build on Windows

Open an x64 or x86 Visual Studio Developer Command Prompt from the repository
root, then run the presets from `src`:

```bat
cd src
cmake --preset win64-debug
cmake --build --preset win64-debug --parallel 4
ctest --test-dir build/win64-debug --output-on-failure
```

Use `win64-release`, `win86-debug` or `win86-release` to select another
configuration. The presets enable the project test targets.

The host executable and runtime libraries are written to
`src/build/<preset>/bin`. Game modules are written below
`src/build/<preset>/Games`.

## Build on Linux

The helper script at the repository root supports GCC and Clang:

```sh
./cmake_linux.sh gcc debug
cmake --build build/gcc/debug --parallel
```

SDL2 and the OpenGL renderer are optional outside the Windows presets. Without
them, the host can still be built for headless testing.

MIDI synthesis uses FluidSynth exclusively (LGPL-2.1); there is no built-in
synthesizer fallback. Windows x86/x64 use the bundled shared library, while
Linux, macOS and BSD builds require the platform FluidSynth development package.
A General MIDI SoundFont must be supplied separately; without one, MIDI is
silent. See `doc/DUKE3D_MUSIC.md` and `doc/FLUIDSYNTH_MIGRATION.md`.

## Game data

The Duke3D module requires game data that is not included in this repository.
Use only game data that you are legally entitled to use. The content checker
can test whether an archive, ART data and a selected map can be loaded:

```sh
duke3d_content_check <data-directory> <map-file>
```

This is a loading and structure check, not a full gameplay compatibility test.

## Licensing

The repository stores a GPL-3.0 license text at `.github/LICENSE.md`, while
third-party components keep their own license notices. The Duke3D module's
source boundary and remaining licensing questions are recorded in
[src/Games/Duke3D/LICENSING.md](src/Games/Duke3D/LICENSING.md).

The project does not claim formal clean-room certification or grant a separate
commercial license through this README. Copyright ownership, contributor
permissions, the scope of the repository license and the relationship between
the game module and the engine must be reviewed before offering a dual license.


## Automated tests

The four Windows presets enable CTest. After building, run:

```bat
cd src
ctest --test-dir build/win64-debug --output-on-failure
```

The Duke3D module smoke test generates temporary, synthetic ART and BUILD map
files and launches the actual Duke3D module headlessly for four frames. It
requires no original commercial assets. It verifies module loading and
shutdown, not original-game compatibility.

## Preparing Duke3D content for testing

Place only game data you are legally entitled to use in the Duke3D content
directory. Before a graphical session, run the content checker:

```sh
duke3d_content_check <data-directory> <map-file>
duke3d_content_check --strict <data-directory> <map-file>
```

The strict mode checks that the selected map's tile references resolve to ART
tiles and that the standard tables, palette and lookup files load. A passing
preflight still needs visual and gameplay testing in a windowed build.
