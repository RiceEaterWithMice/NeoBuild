# NeoBuild — Copilot instructions

NeoBuild is a cross-platform C++20 BUILD-derived engine and host. The
`BuildEngine` executable loads separate game modules through the versioned
BuildGame SDK. The repository contains the BuildEngine runtime, optional
SDL2/OpenGL 3.3 core host backend, editor, KenBuild module, sample module and
an independently implemented Duke3D module.

The original Duke3D source archive has been consulted as a behavioral
reference. This project is **not clean-room development** and must not be
described as formally clean-room. Do not copy original game source, CON files,
maps, graphics, music or sounds into the implementation or repository. Load
user-owned data at runtime. Review `src/Games/Duke3D/LICENSING.md` before
making licensing or distribution claims.

## Read before working

1. Read the repository README and `doc/INDEX.md`.
2. Read `doc/PROJECT_MEMORY.md` for durable architecture decisions and
   contributor preferences.
3. Read `doc/ENGINE_PARITY.md` for shared engine work.
4. Read `doc/GAME_MODULE_PARITY.md` for Duke3D/KenBuild module work.
5. Read the focused technical reference for the subsystem being changed.
6. Refresh the live branch, source tree, PR and CI state before relying on
   previous context.

There are exactly two parity status documents. Update the relevant one when
an engine or game-module behavior changes. Do not create a third status
ledger, chronological progress log or per-PR diary.

## Build layout

The top-level CMake project is under `src/`, not the repository root.
CMake configure/build presets are in `src/CMakePresets.json`.

Windows (from the repository root, in a Developer Command Prompt):

```bat
cd src
cmake --preset win64-debug
cmake --build --preset win64-debug --parallel 4
ctest --test-dir build/win64-debug --output-on-failure
```

Other Windows presets include `win64-release`, `win86-debug`,
`win86-release`, plus ARM32/ARM64 debug and release presets.

Linux helper:

```sh
./cmake_linux.sh gcc debug
cmake --build build/gcc/debug --parallel
ctest --test-dir build/gcc/debug --output-on-failure
```

Native Linux, macOS and BSD builds use CMake/Ninja and require the platform
FluidSynth development package. SDL2 and OpenGL enable the windowed renderer;
CI also builds headless configurations. Check `.github/workflows/` for the
current architecture matrix instead of assuming Windows-only support.

## Output and targets

- Host: `src/build/<preset>/bin/BuildEngine.exe` on Windows (no suffix on
  POSIX).
- Editor: `src/build/<preset>/bin/BuildEditor.exe` when SDL2/OpenGL editor
  dependencies are available.
- Duke3D module and manifest:
  `src/build/<preset>/Games/Duke3D/Duke3DGame.dll` and `game.json`
  (platform library suffix varies).
- KenBuild module and manifest:
  `src/build/<preset>/Games/KenBuild/`.

Launch the Duke3D module through its manifest:

```bat
BuildEngine.exe --game Games\Duke3D\game.json
```

The working directory and exact manifest path depend on the selected preset.
Never point VS Code at the old `duke3dx.exe` layout.

## Engineering rules

- Keep the host/platform services in the engine and game-specific behavior in
  the game module. Do not add Duke3D-specific rules to BuildEngineRuntime.
- Keep the implementation object-oriented and responsibility-driven. Avoid
  compatibility wrappers, anonymous namespace workarounds and legacy global
  API shims.
- Do not add mock/fallback game behavior or silently hide missing required
  assets. Missing required data must produce a useful error.
- Preserve native `.DMO` as the only Duke3D demo format; do not reintroduce
  the removed NeoBuild-only `.D3D` replay format.
- Use the surrounding C++20 style: four-space indentation, `} else {`,
  pointer/reference spacing such as `char *location`, and plain-English
  comments that explain intent.
- Add regression tests for behavior, malformed external data and failure
  paths. A successful build is not evidence of runtime or original-game
  parity.
- Update the relevant engine/game parity document and focused technical
  reference with implementation status, exact test evidence and remaining
  limitations. Do not recreate a chronological progress log.

## Licensing and parity

Do not claim the Duke3D module is 1:1 until the edition-specific acceptance
gates in `doc/GAME_MODULE_PARITY.md` are met. Do not claim formal clean-room
status. Original game data remains separately copyrighted; do not add
commercial assets to the repository. The project's repository license cannot
supersede third-party GPL or other license grants.

## Pull requests and CI

- Use a focused branch and open a PR into `main`.
- Push meaningful checkpoints; do not leave large amounts of work unpushed.
- Do not wait for CI before continuing independent implementation work, but
  inspect all exact-head checks before merging.
- Once every expected job has completed successfully on the exact current PR
  head and there are no blocking review requests, squash-merge immediately
  without asking for a second confirmation.
- Pending, failed, cancelled, skipped, missing or stale jobs are not green.
  If checks fail, diagnose and fix them, push a new commit and validate that
  exact head.
- Never claim a build, test, runtime check or visual comparison passed unless
  that exact result was observed.
- Never hand-edit generated CI outputs such as `build-digest.md` or
  `build-windows.log`; the workflow publishes those files.
