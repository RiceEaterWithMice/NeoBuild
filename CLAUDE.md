# Duke3DX — agent instructions

Duke3DX is a C++17 BUILD-compatible engine runtime with a separately loaded
Duke3D game module. The engine, host, editor and game modules are maintained
under `src/`. The Duke3D module uses the BuildGameSDK and is described in
`src/Games/Duke3D/PORT_STATUS.md`.

The Duke3D module's licensing record says its implementation files are new
code and do not include or translate original Duke3D game source. Do not copy
or mechanically translate the original game implementation into this module.
Do not claim the project has formal clean-room certification; see
`src/Games/Duke3D/LICENSING.md` before making licensing statements. Original
commercial game data must not be added to the repository without permission.

## Build

The CMake project and presets are under `src/`. From the repository root,
activate the matching Visual Studio Developer environment, then run:

    cd src
    cmake --preset win64-debug
    cmake --build --preset win64-debug --parallel 4
    ctest --test-dir build/win64-debug --output-on-failure

Other presets are `win64-release`, `win86-debug` and `win86-release`.
The presets enable the test targets. Output goes under
`src/build/<preset>/`.

The Linux helper is run from the repository root:

    ./cmake_linux.sh gcc debug
    cmake --build build/gcc/debug --parallel

## Layout

- `.github/workflows/ci-windows.yml` — Windows x86/x64 build and test matrix.
- `.github/scripts/digest.py` — collects build errors and warnings.
- `src/CMakeLists.txt` — project targets and feature options.
- `src/CMakePresets.json` — Windows Ninja configure/build presets.
- `src/Engine/` — engine runtime, host, services and SDK.
- `src/Editor/` — map editor.
- `src/Games/Duke3D/` — independently implemented Duke3D module.
- `src/Games/KenBuild/` — KenBuild module.
- `src/Tests/` — engine and editor tests.

## CI

The Windows workflow runs its CMake commands from `src/` because that is
where the presets and top-level project file live. It writes the build log to
the repository root so the digest script can collect it.

Read `build-digest.md` first. Confirm that the commit recorded at the top of
the digest matches the branch head before using it to diagnose a failure.
Open `build-windows.log` only when the digest omits the required context.

Never hand-edit `build-digest.md` or `build-windows.log`; the publish
workflow regenerates them. Do not add `[skip ci]` to code changes.

## Code style

- Use the surrounding C++17 style.
- Keep comments in plain English and add them where they explain intent or a
  non-obvious decision. Avoid line-by-line comments and commented-out code.
- Make focused changes. Avoid broad formatting or unrelated refactors.
- Keep game behavior in the game module. Engine code should expose reusable
  services and should not contain Duke3D-specific rules.
- Keep new gameplay configuration and save formats bounded and validate
  external data before applying it.
- Preserve third-party license notices and update port/licensing documentation
  when code boundaries or dependencies change.

## Workflow

Work on a feature branch, open a pull request into `main`, and merge only
after the Windows CI build and tests are green. Use a squash merge for a
completed feature. Keep each commit focused on one logical change.
