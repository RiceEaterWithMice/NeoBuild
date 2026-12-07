# NeoBuild — agent instructions

NeoBuild is a cross-platform C++20 BUILD-derived engine runtime with a
separately loaded host executable and game modules. Shared engine parity is
recorded in doc/ENGINE_PARITY.md; Duke3D and KenBuild module parity is recorded
in doc/GAME_MODULE_PARITY.md.

The original Duke3D source archive has been consulted as a behavioral
reference. This project is not clean-room development; do not claim formal
clean-room certification. Do not copy original game source, CON scripts, maps,
graphics, music or sounds into the game module or repository. Load user-owned
game data at runtime. Read `src/Games/Duke3D/LICENSING.md` before making
licensing statements. Original commercial game data remains separately
copyrighted.

## Read before working

Read README.md and doc/INDEX.md before editing. Read doc/PROJECT_MEMORY.md
for durable architecture and contributor guidance. Read doc/ENGINE_PARITY.md
for engine work and doc/GAME_MODULE_PARITY.md for game-module work. Then read
the focused technical reference relevant to the task. Refresh GitHub state,
the current source tree, PRs and workflow results before relying on earlier
context. The two parity documents are the only compatibility status ledgers;
do not create a parallel progress report or chronological PR diary.

## Build

The top-level CMake project and presets are under `src/`. From the repository
root, open the matching Visual Studio Developer Command Prompt and run:

    cd src
    cmake --preset win64-debug
    cmake --build --preset win64-debug --parallel 4
    ctest --test-dir build/win64-debug --output-on-failure

Other Windows presets are `win64-release`, `win86-debug`,
`win86-release`, `winarm32-debug/release` and
`winarm64-debug/release`. Presets live in `src/CMakePresets.json`.

The Linux helper is run from the repository root:

    ./cmake_linux.sh gcc debug
    cmake --build build/gcc/debug --parallel
    ctest --test-dir build/gcc/debug --output-on-failure

Native Linux, macOS and BSD builds use CMake/Ninja and the platform
FluidSynth development package. SDL2 and OpenGL enable windowed execution;
CI also exercises headless configurations. Check `.github/workflows/` for
the current platform/architecture matrix.

## Layout

- `src/CMakeLists.txt` and `src/CMakePresets.json` — project and build presets.
- `.github/workflows/` — Windows, Linux, macOS and BSD build/test workflows.
- `.github/scripts/digest.py` — collects Windows build errors and warnings.
- `src/Engine/` — engine runtime, host, platform services and SDK.
- `src/Editor/` — map editor.
- `src/Games/Duke3D/` — independently implemented Duke3D module.
- `src/Games/KenBuild/` — KenBuild module.
- `src/ThirdParty/` — vendored dependencies and their notices.
- `doc/` — architecture decisions, parity assessments, technical references
  and durable contributor guidance.

## CI and diagnostics

Read `build-digest.md` first when investigating a Windows CI failure. Confirm
that the commit recorded at the top of the digest matches the branch head.
Open `build-windows.log` only when the digest omits needed context.

Never hand-edit `build-digest.md` or `build-windows.log`; the publish
workflow regenerates them. Do not add `[skip ci]` to code changes.

## Code style and engineering

- Use the surrounding C++20 style and four-space indentation.
- Keep comments in plain English and add them where they explain intent or a
  non-obvious decision. Avoid line-by-line comments and commented-out code.
- Keep changes focused. Avoid broad formatting or unrelated refactors.
- Keep host/platform services in the engine and game rules in their game
  module.
- Do not add mocks, guessed fallbacks or silent substitutions for required
  gameplay data. Missing required assets must remain explicit errors.
- Preserve third-party license notices and update port/licensing documentation
  when code boundaries or dependencies change.
- Do not claim 1:1 parity unless the edition-wide acceptance criteria in
  `doc/GAME_MODULE_PARITY.md` have been met.

## Pull request workflow

Work on a focused feature branch and open a pull request into `main`.
Push meaningful checkpoints and keep commits focused.

Once every expected job has completed successfully on the exact current PR
head and there are no blocking review requests, squash-merge immediately
without asking the user for a second confirmation. Verify the PR is open,
not a draft, mergeable and free of blocking review changes before merging.
Pass the validated head SHA as the expected-head guard.

Pending, failed, cancelled, skipped, missing or stale checks are not green.
If any check fails, diagnose and fix it, push a new commit, then validate that
exact new head. Never claim success without evidence from the exact commit.

After merging, verify the result. Update the relevant parity assessment when
compatibility status or evidence changes, and update a focused technical
reference when implementation details change. Do not maintain a chronological
per-PR progress log.
