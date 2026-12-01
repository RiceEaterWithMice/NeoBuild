# Project memory and developer handoff

This document preserves the project-related working memory available during the 2026-12-01 NeoBuild session. It is intended to prevent repeated discovery and to help future work preserve established architectural and coding decisions.

## 1. NeoBuild / Build Engine goals

### Host and game-module architecture

The intended architecture is a Build Engine host plus loadable game modules:
- The host owns the native window, input events, rendering/presentation lifecycle, timing, and platform integration.
- The host loads a game DLL/shared library through a stable entry point and versioned API.
- Game modules implement game behavior using a restricted import/export interface.
- Game-specific behavior should not leak into host/platform code.
- The design is conceptually similar to the modular game-DLL arrangement used by Quake 2.
- KenBuild is the reference example game module for the modular host architecture.

### Object-oriented and modular source organization

The user wants legacy BUILD code reorganized into real modules and compilation units according to responsibilities rather than preserved as one giant source file. Prefer:
- cohesive classes with explicit ownership and lifecycle;
- interfaces between engine layers;
- standard C++ library facilities where they make code clearer and safer;
- small source files grouped by responsibility;
- no unnecessary compatibility shims that recreate global legacy state.

The user has repeatedly requested complete file rewrites when a change crosses the full file's architecture. When that is requested, provide complete replacement contents rather than only isolated excerpts.

### Rendering backend separation

The user previously worked on a Doom 3 BFG rendering refactor and emphasized an API-independent backend architecture: the rendering layer should consume backend interfaces and should not contain API-specific hacks. The same principle applies to NeoBuild: host/game boundaries and renderer/backend boundaries should stay explicit and avoid hidden coupling.

## 2. Coding and formatting preferences

These preferences were explicitly corrected by the user:
- Use same-line else style: closing brace followed by else and opening brace on the same line. Do not put else on a separate line.
- Write pointer and reference declarators with a space before the symbol: char *location and char &location, not char* location or char& location.
- The user's Uncrustify preferences include four-space indentation, indent_with_tabs=2, spaces inside parentheses, no space before function-call parentheses, and no space in empty parentheses.
- Preserve original comments and surrounding source style when rewriting legacy files.
- The user often asks to omit license headers from generated replacement files, while retaining meaningful original comments.
- Avoid changing third-party source when a build-system integration can solve the issue externally.
- Prefer modern standard-library equivalents when appropriate, but do not substitute them if doing so changes important legacy semantics.

## 3. Build-system and tooling preferences

- The user works with MSVC, clang-cl, Clang, GCC, CMake, SCons, and Bazel.
- Cross-platform concerns matter: Windows, Linux, macOS, x86 and x64 are recurring targets.
- Preserve Visual Studio solution organization and source filters when modernizing CMake projects.
- For SCons build output, the user prefers a simple progress-oriented interface with clear Compiling / Linking status and a footer progress indicator while retaining full Clang diagnostics.
- Do not modify downloaded third-party dependencies to solve consumer-project integration problems when CMake/FetchContent or external target configuration can solve the issue.
- The user has requested Bazel migration away from CMake for another engine repository, using Bzlmod and external dependencies.

## 4. NeoBuild specific facts and decisions

- The current work separates an engine host from the game module and uses SDL2 for host window/input integration.
- The engine runtime, game SDK, resources, asset management, map management, geometry, view, audio, input, console, renderer, and voxel handling are separate subsystems.
- The OpenGL renderer is an optional fixed-function backend.
- The developer overlay uses Dear ImGui with the OpenGL2 backend.
- Duke3D is loaded as a game module. Its game data is user-supplied; original copyrighted game assets are not bundled by this work.
- The current renderer uses ART tile pixels and palette data, sector/wall/sprite world data, portal visibility, and a separate masked-wall pass.
- BUILD map loading handles version 7 files field-by-field and validates sector/wall topology before replacing the active world.
- The map loader's sprite record includes a padding byte after clip distance; dropping it shifts later sprite fields and breaks maps containing sprites.
- ART pixel data is column-major (x * height + y); the renderer expands this into row-major RGBA upload data for OpenGL.
- Palette index 255 is treated as transparent by the renderer.
- The renderer currently uses nearest texture filtering and repeat wrapping for ART textures.

## 5. NeoBuild milestones from available project context

### PR #5 work already merged

The previous Duke3D implementation PR covered host input behavior, mouse capture/focus handling, ImGui overlay integration, menus, map start/return flow, HUD tiles, enemy/pickup mappings, and port/licensing notes. See PROGRESS.md for a detailed list.

### PR #6 rendering corrections

The renderer corrections are in an open pull request and should not be assumed merged:
- wall UVs no longer get divided by tile width and height a second time;
- floor and ceiling UVs are normalized using actual loaded tile dimensions;
- Duke3D parallax sky uses eight slots rather than 256;
- known sky backdrops apply their original tile offset layouts and vertical scale;
- sky rendering can select another visible sector if the camera sector is not itself parallax.

## 6. Cross-project technical context retained in working memory

These are separate projects and are not claims about code in this repository. They are retained because the user asked to preserve available memory and they may be useful when a later request refers to one of them.

### libqoudot / Godot GDExtension

- Godot 4.5 Windows crash involved libqoudot-core.windows.template_debug.x86_64.dll, access violation 0xc0000005, reported offset 0x6cd60.
- The debugger was attached to the running game instance rather than the editor, PDB was loaded, but Visual Studio did not break despite the access-violation report.
- This context was for crash/debugger diagnosis, not NeoBuild.

### qoudot / QuakeGeneric

- The user was porting QuakeGeneric v1.0.9 from erysdren/quakegeneric, originally C99/gnu99, Release, -m32, with TinyCC conditionals and optional math library linking.
- They wanted a SCons conversion.
- qoudot callbacks discussed included QG_Init, QG_Quit, QG_DrawFrame, QG_SetPalette, QG_GetKey, QG_GetMouseMove, and QG_GetJoyAxes.

### RBDOOM-3-BFG / Doom 3 BFG

- The codebase is SDL2-oriented; the user wanted to avoid assumptions that a Win32 window/render context is the authoritative context.
- A RenderContext abstraction around SDL_Window / SDL_GLContext was discussed, with SDL_GL_MakeCurrent and explicit context disable behavior.
- The user wanted API-agnostic Im3d debug drawing and an ImGui menubar toggle via Shift+F1.
- A separate refactor aimed to remove USE_VULKAN conditionals and make the renderer backend object-oriented and independent of the concrete rendering API.

### Doom 3 / DarklightNG source and build modernization

- Image work included common loader dispatch for TGA/BMP/PNG/JPG, cubemap loading, and format-independent image writing.
- The user wanted a cross-platform CMake build across Windows/Linux/macOS and x86/x64, with MSVC/GCC/Clang support, Visual Studio filters, and sensible target organization.
- A separate migration explored replacing CMake with Bazel, using Bzlmod and external packages.

### Other engine and tooling context

- The user explored Source-style platform/gamedir file lookup fallback without editing every file open callsite.
- Steam integration options discussed included enable/verbose/lobbies/relay-only switches and offline startup.
- Gameplay work included NPC-attached test weapons, separate player/NPC projectile definitions, and a point-blank trace correction using attacker locality.
- The user explored idTech3 / RTCW support for SCP: Containment Breach .3dw procedural map files.
- The user has used FontForge scripts to generate accented Latin glyphs with carefully controlled uppercase/lowercase scaling and accent spacing.

## 7. Working principles for future assistants/contributors

1. Read the current branch, PR, and tests before acting; do not assume a previously reported branch or commit is still current.
2. Preserve the host/game DLL boundary. Do not move game-specific logic into the host.
3. Preserve coding style and comments during source rewrites.
4. Prefer fixes with a source-level explanation and a regression test.
5. Treat successful compilation and CTest as necessary but insufficient for rendering work.
6. Do not claim full Duke3D compatibility until original GRP/ART content has been exercised in a live runtime.
7. Record new decisions, test evidence, unresolved issues, and commit/PR identifiers in this folder after substantial work.
