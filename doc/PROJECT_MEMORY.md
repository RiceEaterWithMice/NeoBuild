# Project memory and contributor guidance

This document stores durable NeoBuild decisions and working preferences. It is not a live project-status report. Use [ENGINE_PARITY.md](ENGINE_PARITY.md) and [GAME_MODULE_PARITY.md](GAME_MODULE_PARITY.md) for compatibility status, [ENGINE_ARCHITECTURE.md](ENGINE_ARCHITECTURE.md) for ownership and module relationships, and the focused technical references linked from [INDEX.md](INDEX.md) for subsystem details.

## Architecture decisions

- NeoBuild uses a standalone BuildEngine host and separately loaded game modules. The host owns the process, native window/context, OS event pump, input translation, frame timing and presentation.
- BuildEngineRuntime owns reusable engine services. Game modules receive services through the versioned BuildGame SDK and the BuildGame_GetAPI entry point.
- BuildGameSession owns the loaded game module and exposes input, update, viewport and render steps without owning the host loop or presentation. BuildPlatform can attach a borrowed host window/context for embedded rendering; the host remains responsible for its lifetime.
- The editor's main workspace docks `Map view` and `Game` as separate windows in the same dock node, making them sibling tabs in one pane. Map view is docked first and selected by default. Do not create a separate floating Game window or a second nested tab bar.
- Project-local `editor.settings` stores editor viewport, camera, grid and autosave preferences. Autosave writes a separate map copy and must not clear the document's dirty state or replace its working path.
- The editor selects a game project root, not only its `Data/` directory. Discover loose/GRP assets in the root or `Data/`, load `game.json` from the root, and resolve the game module relative to that manifest.
- Project-local editor settings (`imgui.ini`, `editor.settings` and recent maps) belong under the selected game root and should use `BuildFileSystem`; only the last-project preference belongs in the user preference directory.
- Switching away from the Game workspace tab or stopping its simulation pauses the embedded game audio, including music; audio resumes only when the Game tab is visible and simulation is resumed.
- The graphical editor owns one ImGui context and one SDL2 input backend shared by editor UI and the embedded Game tab. The editor and `BuildEngineRuntime` compile separate static copies of the same Dear ImGui core, but share one context pointer and the runtime core's allocator callbacks and user data copied through `BuildEngineExports` with `GetAllocatorFunctions`/`SetAllocatorFunctions`. Each copy selects the shared context before using it; no separate ImGui DLL or multi-context compositor is required. The primary engine debug overlay owns the single OpenGL/imslug renderer attached to that context; additional engine overlays borrow it and only draw widgets. CMake generates a build-directory-only compatibility copy of imslug's font adapter for Dear ImGui 1.93; do not edit the vendored imslug source. Standalone BuildEngine hosts may own their own context and renderer when no host context is active.
- Build imslug from the checked-in `src/ThirdParty/imslug` source tree and link it to the engine-owned Dear ImGui API. Do not FetchContent another imslug or compile a second Dear ImGui core for the editor when the engine ImGui overlay is enabled.
- Roboto-Medium is the required editor and developer-overlay font. Deploy it as `Fonts/Roboto-Medium.ttf` beside the runtime and load it through `BuildFileSystem` into imslug. Do not silently fall back to a different font or renderer.
- Keep engine services and game rules separate. Filesystem, resources, maps, geometry, renderer interfaces, audio, animation and demo facilities belong in the shared engine when they are reusable. Duke3D rules, sound IDs, menus, actors, weapons and map behavior belong in the Duke3D module.
- Prefer explicit object ownership, clear lifecycle rules and typed import/export structures. Do not recreate the old global BUILD.H API with global state, compatibility wrappers or individual C-function forwarding shims.
- Preserve the host/game-module and renderer/backend boundaries. A game module must not own the host window or graphics context, and engine code must not accumulate game-specific policy.
- Use C++17 and standard-library facilities where they improve clarity and safety without changing required legacy behavior.

## C++ style and implementation preferences

- Organize code around cohesive classes and responsibilities, with explicit ownership and lifecycle.
- Avoid anonymous-namespace workarounds where a class or module boundary is the right design.
- Use four-space indentation and the repository's Uncrustify preferences: `indent_with_tabs=2`, spaces inside parentheses, no space before function-call parentheses and no spaces inside empty parentheses.
- Keep `} else {` on one line.
- Put a space before pointer and reference declarators: `char *location` and `char &location`.
- Write comments in plain, everyday English. Explain intent or non-obvious behavior rather than narrating every line.
- Preserve surrounding style and meaningful existing comments when changing legacy code. Avoid unrelated formatting churn.
- Prefer source-backed fixes and regression tests. Cover malformed input and failure paths, not only successful cases.
- Do not edit vendored third-party source to solve consumer-project integration issues when the integration can be fixed in NeoBuild's build configuration.

## Game data and licensing boundaries

- The original Duke3D source archive has been consulted as a behavioral reference. This project is not formally clean-room; do not claim clean-room certification.
- Do not copy original game source, CON scripts, maps, graphics, music or sound recordings into the implementation or repository. Runtime game data is supplied by the user and remains separately copyrighted.
- Do not claim dual-licensing rights or make commercial-distribution claims without reviewing the actual licenses and [Duke3D licensing notes](../src/Games/Duke3D/LICENSING.md).
- Keep game editions separate. Do not silently fall back between shareware, registered and Atomic assets or substitute fabricated resources. Missing required content should produce a useful error.
- Preserve only narrowly documented original-data exceptions. The relevant ART exception and edition-specific asset behavior are described in [DUKE3D_ART_ANIMATIONS.md](DUKE3D_ART_ANIMATIONS.md) and [GAME_MODULE_PARITY.md](GAME_MODULE_PARITY.md).
- FluidSynth is the only MIDI synthesizer. Do not introduce an oscillator, synthetic drum generator or alternate fallback. SoundFonts are separate user/system assets and are not bundled.

## Build and platform guidance

- The CMake project and presets are under `src/`. Check the current presets and workflows before assuming a target is supported.
- Read [PLATFORM_SUPPORT.md](PLATFORM_SUPPORT.md) before changing platform or architecture support.
- Read [BUILD_PERFORMANCE.md](BUILD_PERFORMANCE.md) before changing precompiled headers, shared gameplay targets or compiler caching.
- Treat cross-compilation, emulated tests, headless builds and native windowed runtime tests as different levels of evidence. CI success does not prove graphics-driver behavior or original-game parity.

## Contributor and pull-request workflow

1. Refresh the current branch, source tree, open PRs and workflow results before relying on earlier context.
2. Read `README.md`, [INDEX.md](INDEX.md), this document and the relevant parity assessment before making changes. Read the focused technical reference for the affected subsystem.
3. Keep implementation work focused and reviewable. Push meaningful checkpoints; independent implementation work may continue while CI is running, but inspect failures and exact-head results before merging.
4. A code PR is ready to merge only when every expected check has completed successfully on its exact current head and there are no blocking review changes. Squash-merge and verify the merge result.
5. Documentation-only changes do not need a CI run. Do not add documentation CI jobs merely to validate Markdown edits; check links, references, content and the final diff directly.
6. Update the relevant parity assessment when compatibility status changes, and update a technical reference when implementation details change. Do not recreate a chronological progress log, per-PR diary or duplicate status document.

Always distinguish what is implemented, what is tested, what has been compared with an original executable, and what remains unverified.
