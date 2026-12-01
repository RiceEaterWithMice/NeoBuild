# Conversation archive

## Scope

This is a chronological project record assembled from conversation excerpts and saved context available on 2026-12-01. It keeps intent, technical decisions, and important outcomes. It is not a byte-for-byte transcript: some earlier sessions were available only as summaries, so those entries are marked as summaries.

The focus is NeoBuild and the Build Engine / Duke3D work. Cross-project memory that may matter to future coding sessions is kept separately in PROJECT_MEMORY.md.

## 1. Build Engine architecture and modularization

### 2026-11-27 — Reworking the legacy BUILD.CPP

The user asked for a full rewrite of the legacy BUILD.CPP into submodules or compilation units organized around each function's responsibility. The goal was to turn a large monolithic source file into a real C++ engine architecture, use object-oriented design, and replace suitable old code with standard-library functionality.

The user supplied BUILD.H and a CMakeLists file as source context. The expected working style was full-file or full-module updates, preserving useful original comments and coding style rather than returning only abstract suggestions.

### 2026-11-29 — Build Engine as a host that loads game DLLs

The user proposed changing the model in which Build Engine games are standalone executables. The intended direction was a central Build Engine host/launcher responsible for platform-level work such as input, window management, drawing, and related services, while the engine loads a game DLL through a defined entry point, following the broad modular pattern of Quake 2.

The user pointed to Ken Silverman's BUILD source and asked whether the example game being discussed was the Ken Build game example. After confirming the desired direction, the user asked to proceed.

The design goal to retain:
- the host owns windowing, input delivery, presentation, and platform integration;
- game implementations live in independently loadable modules;
- the host talks to modules through a stable and versioned API;
- the engine should not hard-code game-specific input or rendering behavior;
- the KenBuild example is a useful reference game module.

## 2. NeoBuild milestone and Duke3D implementation history

### 2026-12-01 — Expanding the Duke3D implementation plan

The recent conversation record shows the user iteratively expanded the implementation plan:
- first: continue with two milestones and add an ImGui overlay;
- then: use four milestones;
- then: use ten milestones;
- finally: carry out all recommended actions, keep working against the GitHub repository, and provide a ZIP for testing.

The user provided repository access to:
https://github.com/RiceEaterWithMice/NeoBuild

The important intent was to finish a coherent implementation rather than stop after a proposal, then let the user perform runtime testing.

### Earlier archive retrieval requests

The user asked whether a GitHub ZIP could be downloaded and unzipped, tried the repository raw ZIP, asked about retrieving it from GitHub Releases, and supplied the v1.0.0 release page. These requests were part of the source-package handoff and repository workflow.

### PR #5 — Duke3D menu, gameplay, HUD, input and port documentation

PR #5 was created on branch fix/duke3d-menu-and-gameplay. It was later merged into main on 2026-12-01.

The work included:
- host Escape forwarding so Escape reaches the game and opens its pause behavior instead of globally quitting the host;
- SDL relative mouse capture, with release in menus, the developer console, and on focus loss;
- focus gained/lost events forwarded to game modules and ImGui, plus clearing held movement/fire state when focus is lost;
- console grave/tilde key support and desktop ImGui overlay configuration;
- Duke3D main menu, pause menu, episode and skill selection, save/load slots, options, help, credits, and a quit confirmation that defaults to No;
- deferring map loading until New Game or a save is selected, and clearing the map when returning to the main menu;
- a tile-backed HUD using original ART tile identifiers where available, including status bar, numeric readouts, health/ammo/inventory areas, keycards, weapon-view tiles, and crosshair;
- initial common enemy and boss tile mappings, including sharks, recon units, tanks, and rotating guns;
- corrected pickup tile mappings for health, consumables, ammunition, inventory items, and palette-dependent keycards;
- regression coverage for input/focus, menu behavior, pickups, and gameplay state;
- port status, data, and licensing documentation.

The PR also corrected an RPG ammo assertion after the new default rocket-ammo pickup behavior changed the test's expected remaining balance. The last recorded PR #5 CI passed all four Windows variants: x86 Debug, x86 Release, x64 Debug, and x64 Release.

PR #5 was reviewed and then merged. The merge commit recorded by GitHub was 0fc1f40871fd3fee26b77449f681cd54822d22a2.

The source package produced from the successful workflow was delivered in the conversation as Duke3DX-PR5-source.zip. The package was 35 MB and passed ZIP integrity validation in that session. It was a conversation artifact, not a file committed to this repository by this archive.

### Known PR #5 testing caveats

The game was not visually run against the user's original Duke3D GRP and ART files during the automated code work. The menu/HUD art placement, tile fidelity, gameplay compatibility, map behavior, and enemy behavior still needed in-game validation. The implementation should be treated as an improving port, not a claim of full original Duke3D compatibility.

## 3. Latest rendering investigation

### User request — 2026-12-01

The user asked:

> check the repo again for freshly new images, it has issues with the rendering, display of textures and i think issues related to the drawing of the map.

The repository was rechecked, including the current screenshots folder. Four PNG files were inspected:
- screenshots/BuildEngine_WTMNETVWEM.png
- screenshots/BuildEngine_cKtwtoiAtQ.png
- screenshots/BuildEngine_ngOfDE6V6I.png
- screenshots/BuildEngine_v2sNf555Oy.png

The screenshots appeared to show repeated sky strips, severe wall texture streaking, floor textures that were too dense or improperly scaled, and questionable sprite size/placement. There were also geometry-looking artifacts around a raised platform and adjoining walls.

The source was investigated across:
- src/Engine/Renderer/BuildOpenGLRenderer.cpp
- src/Engine/Assets/BuildMapManager.cpp
- src/Engine/Assets/BuildAssetManager.cpp
- src/Engine/Geometry/BuildGeometry.cpp
- src/Engine/Geometry/BuildPortalVisibility.cpp
- src/Engine/Core/BuildWorld.h
- src/Games/Duke3D/Duke3DGame.cpp

A source-level wall UV defect was identified: DrawWallSpan had already calculated normalized texture coordinates, but divided them by tile width/height again at the final OpenGL calls. Sector surface UVs also used map coordinates without normalizing against the loaded ART tile dimensions.

A separate Duke3D sky setup issue was found. The game set parallaxTileBits to 8, which represents 256 slots, while the original Duke3D sky layout uses an eight-slot arrangement. The offsets for the Moon, Big Orbit, and LA sky backdrops were not configured.

The BUILD v7 map loader was inspected for record layout, sprite padding, sector wall ownership, closed wall contours, wall point2 indices, and paired portal validation. No map-record or coordinate-decoding defect was confirmed from this inspection. This does not prove that the map drawing is fully correct; the renderer still differs substantially from the original BUILD renderer.

### PR #6 — Rendering fixes

A new branch was created:
fix/duke3d-renderer-textures-and-sky

The changes were committed as:
- f0143bba5bdbe3dc0525f186aca960a8263427fe — wall and surface UV fixes;
- 230ca5a46acd24854443079067bf978da94f0b26 — Duke3D parallax sky configuration;
- ea25f088a65aaa3e285d41cb87f2439d68846331 — prefer known backdrop tile IDs when choosing the sky layout.

PR #6:
https://github.com/RiceEaterWithMice/NeoBuild/pull/6

Title: Fix Duke3D texture UV scaling and parallax sky.

At archive time, PR #6 was open, not merged, and reported mergeable.

### PR #6 automated validation

The pull-request workflow run:
https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46753238353

Run ID: 46753238353.

All four Windows configurations completed successfully, including build and tests:
- Windows x64 Debug — success;
- Windows x64 Release — success;
- Windows x86 Debug — success;
- Windows x86 Release — success.

The branch push workflow run 46753168257 also completed successfully.

### Latest user request — archive the session

The user then asked:

> save the full conversation, memory, notes, and progress you do in a doc/ in the repo

This documentation folder is the response to that request. Its scope and limitations are stated in the index because the full verbatim history of older conversations was not available in the active context.


## Archive delivery record

The archive requested in this conversation was added to the repository in five Markdown files under doc/ on branch docs/session-archive-and-project-memory. The initial documentation commit is 5be176ad16dff0efbf42279d510b94d8d6626b68. The docs-only pull request is PR #7: https://github.com/RiceEaterWithMice/NeoBuild/pull/7. It was open and unmerged at the time of writing. The files were fetched back from the branch and verified after creation.
