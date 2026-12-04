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


## 4. Shareware compatibility and edition-specific weapon audio — 2026-12-02

### PR #10 — original shareware data support

The user supplied the original shareware data set in `screenshots/DUKE3D/DUKE3D.GRP` and asked for the engine/module to be tested against actual game data rather than relying only on synthetic fixtures. The shareware compatibility work was completed in PR [#10](https://github.com/RiceEaterWithMice/NeoBuild/pull/10), branch `fix/duke3d-shareware-compatibility`, and merged into `main`.

- Validated branch head: `420ba842cc0ef6b85c62524c93141d9e40d1d603`.
- Merge commit: `fe787fc3bd7480737a37071384401b77cb01dd4f`.
- Linux GCC 14.2/CMake/Ninja headless validation passed 7/7 CTest tests.
- The headless host loaded `Duke3DGame.so`.
- The content checker and integration test exercised E1L1–E1L6 in the committed GRP.
- This did not validate desktop OpenGL visuals, device audio output or performance.

The implementation handles the optional Plutonium badge (tile 2503), edition-dependent default weapon ART, legacy `USER.CON` VOC discovery, shareware Episode 1 MIDI fallback, and decoded tile pixel validation. An explicit `DUKE3D.SOUNDS` or `DUKE3D.MUSIC` manifest remains strict. Full test details and map counts are in [SHAREWARE-TEST-REPORT.md](../SHAREWARE-TEST-REPORT.md).

### User-reported retail/Atomic startup failure

After the shareware work was merged, the user supplied this startup failure while testing non-shareware game data:

```text
Duke3D: disabling freeze_fire weapon presentation; this ART frame is not present in this edition
Duke3D: missing required weapon sound alias 'expander_fire'
Duke3D: gameplay systems could not be initialized
```

The investigation found that:
- The missing Freeze Ray presentation is an edition difference and should not prevent startup.
- The built-in Expander presentation reused the Shrinker tile pair 2556/2557, making it appear available in editions where the Atomic-only weapon is not actually present.
- The legacy `USER.CON` mapping did not include the Atomic Edition weapon sounds.
- Missing default edition-specific sound aliases should disable that default weapon presentation individually. Explicit user-configured weapon definitions should remain strict.

### PR #11 — edition-specific weapon audio

PR [#11 — Fix Duke3D weapon audio across game editions](https://github.com/RiceEaterWithMice/NeoBuild/pull/11) was created on branch `fix/duke3d-edition-weapon-audio`.

Its current head at archive time is `d02879c6f824ab95b343f3515258b8df15f77709` (two commits: `f8cb2c12d0b397f9db4604c08fbe0d45081d214b` and `d02879c6f824ab95b343f3515258b8df15f77709`). The PR changes six files: Duke3D changelog, CMake tests, data README, sound bank, weapon system, and module smoke tests.

The changes map `CAT_FIRE` to Devastator/Freeze Ray, `EXPANDERSHOOT` to Expander and `LASERTRIP_ONWALL` to tripmine placement. Missing default weapon sound disables only the relevant presentation; explicit weapon overrides with missing sound still fail.

Two smoke test paths were added:
- A manifest-based retail 1.3D-style fixture omitting Atomic-only Freeze Ray/Expander aliases.
- A legacy `USER.CON` fixture containing `CAT_FIRE` and `EXPANDERSHOOT`.

### CI result for PR #11 — unresolved

The PR workflow run [46800097691](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46800097691) completed with failure on the exact head `d02879c6...`.

- Windows x86 Debug, x86 Release, x64 Debug and x64 Release all configured and built successfully.
- The manifest module smoke test and the legacy `USER.CON` module smoke test passed.
- The real-data `duke3d_shareware_module_smoke` failed while initializing E1L1, reporting `BuildEngine initialization failed for E1L1.MAP`.
- The test step used `--stop-on-failure`; later tests and source packaging were not reached.
- The CI log does not expose the underlying failure cause, so no root cause is claimed here.

PR #11 remains open and must not be merged until the shareware integration failure is diagnosed, corrected and the complete Windows matrix passes on the updated head. The prior Linux 7/7 result belongs to the PR #10 baseline and is not evidence that the PR #11 branch is green.

## 5. User-requested automatic PR merge policy — 2026-12-02

The user explicitly requested that pull requests be merged automatically once GitHub CI is green. Future contributors/assistants should not stop at reporting a green PR and asking whether it should be merged.

For every PR:
1. Verify all expected CI jobs and required checks have completed successfully on the exact current head commit. Pending, failed, cancelled, skipped, missing or stale checks are not green.
2. Ensure the PR is open, non-draft, mergeable, and has no unresolved blocking review changes.
3. Once those conditions are met, squash-merge immediately without requesting another confirmation. Pass the validated head SHA to the merge operation.
4. Verify the resulting PR state and record its merge commit SHA.
5. If any check fails, do not merge; repair the regression, push a new head and restart validation.

At the time of this request, the `main` branch was not protected and had no required status-check contexts. Therefore, all matrix jobs must be inspected directly; do not assume GitHub will enforce CI at merge time. PR #11 is currently an example of a failing PR that must stay open.


## 6. FluidSynth-only backend follow-up — 2026-12-02

### User request

> read the docs: https://github.com/RiceEaterWithMice/NeoBuild/tree/main/doc  
> can you rewrite this: https://github.com/RiceEaterWithMice/NeoBuild/pull/19  
> to use this: https://github.com/RiceEaterWithMice/NeoBuild/tree/main/src/ThirdParty/fluidsynth without a fallback because its not needed since, we would always use fluidsynth, also when doing a PR dont wait for the CI jobs to finish  
> when done dump all of your conversations in doc/ folder

### PR #19 status and reason for follow-up

PR #19, **Audio: optional FluidSynth backend for MIDI music**, had already merged into `main` before this follow-up began. Its merge commit is `76eaeee35df8aced4b75f670f7a79f82612fd68f`. It cannot be rewritten as an open PR without rewriting repository history. Its description explicitly states that FluidSynth was an optional run-time dependency and that the built-in synth remained the fallback. This follow-up removes that behavior without changing the historical merge.

The follow-up is open as [PR #20](https://github.com/RiceEaterWithMice/NeoBuild/pull/20), on branch `fix/fluidsynth-no-fallback`, based on main head `10c39a31141af9fec49db0333e2ee83602709be6`. Its current head is `8ddd7d06c84e3abeacd4ad98154e9154da83af2e`.

### Repository and dependency findings

- `src/ThirdParty/fluidsynth` contains FluidSynth 2.6.3 public headers, prebuilt Windows x86 and x64 packages, CMake config packages, import libraries and runtime DLLs.
- The Windows packages expose the shared target `FluidSynth::libfluidsynth`; its imported Release library is `libfluidsynth-3.lib` and runtime is `libfluidsynth-3.dll`.
- The vendor directory has no Windows ARM32/ARM64 binaries, no Linux/macOS/BSD library binaries and no SoundFont bank.
- The existing engine maintained a custom oscillator/drum synthesizer and selected FluidSynth only when its optional dynamic library and a SoundFont were available.
- The existing documentation was read before implementation. The earlier archive correctly explains that it is a reconstruction rather than a verbatim transcript of older chats; this entry records the current request and work, not fabricated historical dialogue.

### Implementation completed on the branch

- `BuildMusic` retains the MIDI parser, tempo scheduler, loop, pause/resume and position tracking, but removes the built-in waveform/voice synthesizer, drum generator and fallback dispatch.
- `BuildFluidSynth` wraps the FluidSynth C API for settings, synth construction, SoundFont management, MIDI events, reset and float rendering.
- Windows x86/x64 link to the vendored shared-library import target; DLLs from the matching vendor `bin` directory are copied beside the runtime and installed with it.
- Linux/macOS/BSD configurations require a FluidSynth development package through `pkg-config`.
- Windows ARM presets enable a FluidSynth 3 DLL loader because the vendor archive has no ARM libraries. A matching ARM DLL must be deployed for music; there is no substitute synthesizer when it is absent.
- SoundFonts remain external. If FluidSynth exists but no usable SoundFont is found, the FluidSynth render path produces silence. If the synthesizer itself is unavailable, `Play` rejects MIDI playback with an error.
- Audio tests check SoundFont-present playback, silence without a bank and rejection when FluidSynth cannot initialize.
- Linux, macOS and BSD CI install the required FluidSynth development dependency; Windows ARM CMake presets opt into the dynamic ARM path.
- The user requested that PR creation not wait for CI, so the PR is opened without polling for workflow completion. No CI outcome is claimed in this archive entry.

### Scope and remaining verification

No local configure/build/CTest run was performed in this session. FluidSynth linking and platform package installation remain subject to CI validation. Windows ARM deployment still needs a compatible ABI-3 DLL supplied by its runtime package; the vendor directory itself does not include one.

This archive captures the exact request above and repository/source findings available in this session. It does not claim access to or reproduce older verbatim ChatGPT messages that were not available in the active context.


### Pull request created

- Follow-up: [PR #20 — Use vendored FluidSynth without a fallback](https://github.com/RiceEaterWithMice/NeoBuild/pull/20)
- Branch: `fix/fluidsynth-no-fallback`
- Head commit when this session record was updated: `c827a9545c0d6fdfeda7486811773f1c66da8cf5`
- CI jobs were not awaited, in accordance with the request. No CI result is claimed here.


### Conversation transcript for this follow-up

**User**

> read the docs: [https://github.com/RiceEaterWithMice/NeoBuild/tree/main/doc](https://github.com/RiceEaterWithMice/NeoBuild/tree/main/doc)  
> can you rewrite this: [https://github.com/RiceEaterWithMice/NeoBuild/pull/19](https://github.com/RiceEaterWithMice/NeoBuild/pull/19)  
> to use this: [https://github.com/RiceEaterWithMice/NeoBuild/tree/main/src/ThirdParty/fluidsynth](https://github.com/RiceEaterWithMice/NeoBuild/tree/main/src/ThirdParty/fluidsynth) without a fallback because its not needed since, we would always use fluidsynth, also when doing a PR dont wait for the CI jobs to finish  
> when done dump all of your conversations in doc/ folder

**Assistant messages**

> I’ll review the repository guidance, the current PR diff and discussion, and the vendored FluidSynth layout first. Then I’ll update the PR branch to make FluidSynth the only MIDI synthesizer path, document the change in `doc/`, and record this conversation in the repository without waiting for CI to finish.

> I found one important detail: **PR #19 is already merged** into `main` (merge commit `76eaeee`). GitHub will not let me reopen it as an active PR.  
> I’ll preserve that merged history and prepare a follow-up PR that replaces the optional, dynamically loaded backend with the repository’s vendored FluidSynth implementation. The vendor directory already contains `include`, `Win32`, and `x64` directories. The new implementation will have **no built-in synthesizer fallback**.

> The current implementation confirms why this needs more than a build-file tweak: `BuildMusic` currently owns both the fallback synthesizer and an optional FluidSynth instance, and its tests explicitly expect fallback behavior. I’m tracing the vendored package’s actual headers, import libraries, runtime DLLs, and platform coverage so the replacement links and deploys the bundled backend correctly rather than merely including its headers.

> The package is more limited than the directory name suggests: it contains FluidSynth 2.6.3 headers and prebuilt Windows x86/x64 DLL/import libraries, but no Linux/macOS or Windows ARM binaries, and no SoundFont. I’m accounting for that explicitly: use the vendored import libraries on Windows x86/x64, require a real FluidSynth library on the other platforms, and keep missing SoundFonts as a clear “MIDI silent” condition—not a different synthesizer.

> I’ve confirmed the vendored Windows packages expose a normal CMake imported target (`FluidSynth::libfluidsynth`) with the matching DLL and import library; the old code bypasses all of that with a hand-written symbol loader. I’m replacing that wrapper with the public FluidSynth C API and removing the synthesizer voice generator from `BuildMusic`, while retaining its MIDI-file parser and timing logic.

> One platform edge case is now explicit in the design: the vendored archive has Windows x86/x64 import libraries, but Windows ARM targets do not have matching binaries. I’m keeping the ARM build path FluidSynth-only as well, with a single-version DLL loader for ARM rather than silently switching to another synth; if that DLL is absent, the runtime reports that MIDI synthesis is unavailable.

> The core rewrite is taking shape: the MIDI parser and tempo scheduler stay intact, but all custom waveform/voice-generation code is being deleted. The new tests will explicitly cover both cases: FluidSynth with a SoundFont, and FluidSynth present without a SoundFont (which must produce silence rather than fallback audio).

> PR #19’s own description confirms that the existing backend was optional and kept the built-in synth as a fallback. I’m replacing that behavior at both levels: the engine’s music code will no longer contain a second synthesizer, and the build will require FluidSynth on the supported linked platforms instead of treating it as an optional feature.

> I’ve confirmed the exact source boundaries and current test expectations. I’m now applying the follow-up as a new branch from current `main` because PR #19 is merged; the changes include build dependencies for the existing Linux x86/ARM32 cross jobs as well as native Linux, macOS, BSD, and the special Windows ARM runtime path.

> The follow-up branch is now created from the verified `main` head. I’m splitting the GitHub updates into small commits so the changes and documentation can be applied and checked incrementally; the branch has not been pushed through a PR yet, and no CI is being awaited.

> The core source commit is on the branch: `BuildMusic` no longer contains the fallback voice/drum renderer, and all MIDI dispatch/rendering goes through the FluidSynth wrapper. The platform build commit is also in place, including Linux i686 and ARMHF FluidSynth packages; I’m finishing the repository’s music guide, migration notes, project memory, and session archive before opening the PR.

> PR #20 is now open on `fix/fluidsynth-no-fallback`; I did not wait for CI. It contains the implementation, platform dependency changes, audio-test updates, and the new `doc/FLUIDSYNTH_MIGRATION.md` plus updated conversation/progress/memory records. I’m doing a final diff and repository-state check now, then I’ll add the actual PR number to the archive.

> The final review surfaced a couple of areas worth checking before I call this complete: runtime DLL install location, Windows ARM preset inheritance, and whether the new wrapper source is actually part of the runtime target. The PR is open and I’m not waiting on its CI; I’m checking the branch contents directly so I don’t overstate what has been validated.

> The review checks passed for the three build concerns: `BuildFluidSynth.cpp` is included in the runtime source list, the install rules place both the runtime and its FluidSynth DLLs in the same install directory, and the Windows ARM preset enables the dynamic FluidSynth path. I also found a missing standard `<utility>` include for `std::move`; I’m correcting that and expanding the archive to include the visible conversation transcript and the current PR state.

**Final state**

PR [#20 — Use vendored FluidSynth without a fallback](https://github.com/RiceEaterWithMice/NeoBuild/pull/20) is open on `fix/fluidsynth-no-fallback`. It was not merged and its CI was not awaited. The source review confirmed that the FluidSynth wrapper is included in `RUNTIME_SOURCES`, and the engine runtime and FluidSynth DLLs are installed to the same `.` destination. No local build or CTest run was performed.


## 7. CI failure follow-up — 2026-12-02

**User**

> the CI job failed

**Assistant findings**

The first Windows Actions run for PR #20 showed that x86 Debug/Release and x64 Debug/Release stopped during CMake generation. CMake reported that the imported target `FluidSynth::libfluidsynth` included a nonexistent per-architecture include path (`Win32/include` or `x64/include`). The vendor package's CMake files assume that include location, but this repository actually stores FluidSynth headers in the shared `src/ThirdParty/fluidsynth/include` directory.

The ARM64 jobs configured and compiled. Their CTest run failed only at `duke3d_shareware_module_smoke`: the Windows ARM64 runner did not have the separate `libfluidsynth-3.dll`, so FluidSynth correctly reported unavailable and Duke3D did not start title MIDI. The test had unconditionally required MIDI playback, even on a target where the runtime DLL is not part of the vendored package.

**Corrective changes**

- `835101e1343410a8ee7c0f30884efaec449ec551`: set the imported FluidSynth target's `INTERFACE_INCLUDE_DIRECTORIES` to the actual shared vendored header folder after loading its per-architecture CMake config.
- `52bb52f3197937a9afd9caaec9fc06c37f384e58`: make the Duke3D shareware smoke test conditional on FluidSynth availability. When it is present, title and map MIDI must be active. When the ARM runtime DLL is absent, game startup is still tested and MIDI must remain inactive; the engine audio tests separately enforce that no substitute synthesizer is used.

The ARM32 build jobs succeeded in the first run. ARM64 configure/build succeeded, with only the shareware test failing as described. The new commits were pushed to the PR branch; the subsequent CI run was not awaited and no passing result is claimed.

Current PR: [#20 — Use vendored FluidSynth without a fallback](https://github.com/RiceEaterWithMice/NeoBuild/pull/20). Current branch head at the time of this archive update: `52bb52f3197937a9afd9caaec9fc06c37f384e58`.

## 8. FluidSynth-only backend CI regression — 2026-12-02

After PR #20 was merged into main, the user reported that CI was failing because tests were failing. Inspection of the workflows and logs found that Linux, Windows, macOS, FreeBSD amd64 and NetBSD ARM64 all failed the Duke3D shareware module smoke test while trying to start required MIDI tracks. The backend reported that FluidSynth had rejected the requested sample rate.

The actual problem was a return-code convention bug: FluidSynth uses `FLUID_OK == 0` and `FLUID_FAILED == -1`, but the wrapper used boolean negation when checking `fluid_settings_setnum` and `fluid_settings_setint`. Successful settings writes therefore took the failure path and prevented synth creation. Both checks were changed to compare the result to `FLUID_OK`.

The existing audio test's early return when the synthesizer was unavailable had masked this error on statically linked builds. The test now fails explicitly in those builds; the dynamic-loading build mode is propagated to the test executable so Windows ARM dynamic-runtime handling remains distinct.

FreeBSD ARM64 also lacked `pkgconf` and FluidSynth in its package preparation step. Both dependencies were added.

The work was placed on branch `fix/fluidsynth-init-and-bsd-arm64` for PR #21. The fix is not considered validated until all platform workflow jobs pass on the exact PR head. See [FLUIDESYNTH_CI_FIX_2026-12-02.md](FLUIDESYNTH_CI_FIX_2026-12-02.md) for the detailed failure evidence and workflow run links.


## Duke3D source parity follow-up — 2026-12-02

The user requested a new PR implementing the remaining source-level differences identified against the Duke3D v1.5 Atomic Edition source archive: real Parental Lock password entry/unlock; native .DMO recording instead of only the custom .D3D event format; closing the remaining original Build renderer gaps; and native DMO attract/registered-Atomic LOGO.ANM playback.

The work began on a new branch stacked on the then-current PR #22 head:
- Source branch: fix/duke3d-menu-parity, starting SHA 04f778e3c11f8eeb7359a95ae6929c67cee12db5.
- Follow-up branch: fix/duke3d-source-parity-followup.
- Pushed pre-checkpoint code head: 5c89dea2d9be30b43c41c15d7f62b49e5bc03fd3.

The current branch includes an initial parental password/menu/wall-filter implementation, attempted FluidSynth CI repairs for macOS ARM64 and Linux ARM32, and manifest API-version reversions. It is not validated and must not be merged.

The user then interrupted to explicitly request that the current work be pushed and all memory recorded in doc/ before continuing. The implementation notes, exact commit list, CI job IDs and symptoms, source references, discovered code defects, DMO documentation/code discrepancy, and continuation checklist are preserved in doc/DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md. This file is the primary continuation handoff for the follow-up.

Do not treat the old DMO parity note as proof of implementation. The inspected Duke3DReplaySystem.cpp writes custom D3RP replay data; the current branch tree/search did not reveal the claimed engine-owned BuildDemoSystem. The supplied sample DMO files have version byte 0, while the v1.5 Atomic source uses BYTEVERSION == 116; sample provenance needs to be identified. Original ANIMLIB.C/H was inspected for the bounds-checked ANM decoder design, but registered/Atomic LOGO.ANM decoding remains unimplemented.

Validation must happen after fixes on the exact new branch/PR head. No post-fix CI pass or local build/test has been claimed at this point.
## LOGO.ANM and game API 5 follow-up — 2026-12-03

PR #23 now has a bounds-checked ANM decoder, an indexed-image view/renderer path, registered/Atomic LOGO.ANM loading/playback, synthetic module smoke fixtures and a deliberate game SDK API 5 bump. Shareware continues through the ART intro. The title music/ART sequence begins after the ANM completes, is skipped, or fails.

The new indexed image interface adds a virtual method to BuildGameView, so the game-module API has been explicitly raised to 5, the five bundled module manifest templates were updated, the smoke manifests derive their API version from the SDK constant, and the runtime reports API 5. This replaces the initial temporary decision to revert manifests to API 4; that earlier was incorrect once the vtable extension was chosen.

ANM tests use synthetic indexed frames and test LPF/ANIM header validation, large-page bounds, palette BGR-to-RGB conversion, Run/Skip/Dump full-frame runs and deltas, backwards seeking and malformed/truncated data. No original commercial LOGO.ANM data was copied into the repository.

The renderer details called out by the user are not yet pixel-identical. Detail, floor shadows, viewport/status-bar composition and camera roll are still approximations; these need matched original-executable captures and a focused port of original Build/Duke source semantics. Do not mark renderer 1:1.

PR #23 remains a draft. Recheck exact current head CI for Linux, Windows, macOS and BSD after these commits. Do not claim green or merge until all expected jobs complete successfully on the same head.
## PR #23 continuation — engine DMO consolidation and .D3D removal — 2026-12-03 UTC

**User request**

The user asked to finish PR #23 after reading the complete `doc/` handoff. The ongoing requirements from the preceding PR work include removing the old `.D3D` replay path entirely and moving the native demo implementation into the engine.

**Work completed on `fix/duke3d-source-parity-followup`**

- Fixed the cross-platform compile blocker where `BuildEngine.cpp` assigned `exports_.demos` even though the host-facing export struct has no such member. The engine retains `imports_.demos` and passes it through `BuildGameImports`.
- Removed the duplicate Duke3D-local DMO codec; Duke3D borrows the engine's `BuildDemoSystem`.
- Updated `Duke3DPlayerController` to use engine `BuildDmoInput`.
- Centralized parental password state transitions and added tests for first-time setup, invalid/empty input, wrong/correct password, re-lock, replacement password and persistence.
- Extracted wall art substitution/restoration into `Duke3DParentalLockSystem`; added tests for the three known wall tiles, repeat application, unlock restoration and map reset.
- Deleted `Duke3DReplaySystem.h/.cpp`, all game references/hooks, `duke_demo_*` commands, CMake entries and input-replay tests. There is no `.D3D` implementation left in the Duke3D source/build/tests; native `.DMO` is the sole format.
- Kept the engine DMO service responsible for v27/v116 single-player header/record serialization, 2,520-record block handling, LZW compression/decompression and 26 Hz playback/recording time.
- Updated source README and parity/menu/options/DMO documentation. This corrects stale statements that claimed two formats, a game-local codec, or missing LOGO.ANM integration.

**Important limits**

The DMO stream is adapted into NeoBuild's current gameplay simulation, not deterministic original-Build simulation; only single-player is supported. The supplied repository demos have version byte zero and are not known-good v27/v116 fixtures, so external stock-demo compatibility remains unproven. LOGO.ANM has synthetic registered/Atomic smoke fixtures, but no commercial binary is present for visual validation. Adult Mode covers the original three known interactive wall-picture tiles and flagged sounds, not every adult graphic/animation/script. Renderer detail, floor shadows, status-bar/viewport composition and camera roll remain approximations; broad gameplay parity gaps remain.

**Validation**

The branch head recorded while updating this archive was `83d80d913c0a45997ac2c8f3e588f119f0a9ae3f`. The PR remains a draft. GitHub Actions must be checked on the exact latest pushed head; earlier head workflows were pending at their last inspection. No local compile/CTest result is claimed because the local checkout could not resolve github.com. Do not mark ready or merge until exact-head CI and the remaining external/renderer validation are addressed.

## PR #23 API-6 manifest alignment — 2026-12-03 UTC

The final SDK review found `BuildGameApiVersion == 6`, while the five bundled
module manifest templates still declared API 5. API 5 introduced indexed
palette drawing for LOGO.ANM; API 6 adds `BuildDemoSystem *demos` to
`BuildGameImports`. Since the runtime strictly compares manifest and module
versions with the SDK, stale templates would prevent the bundled modules from
loading. All five templates (Duke3D, KenBuild, KenBuild test fixture,
SampleGame and example template) have been updated to API 6, and the source
README API note and manifest example have been corrected. Exact-head module
builds and smoke tests are still required to validate this change.

## PR #23 CI-discovered pause-menu assertion correction — 2026-12-03 UTC

On the API-6-corrected PR head, Linux builds completed but the gameplay test
failed because it expected the Save Game pause-menu row to return
`Action::SaveSlot` immediately. The correct behavior is a two-step flow:
opening the Save Game screen (no action), then selecting the first slot
(`Action::SaveSlot`). The test was corrected to check both transitions;
the menu implementation was left unchanged. Fresh exact-head CI must verify
the test correction. This note records the cause and does not claim the new
matrix has passed.


## 10. Duke3D parity continuation — player physics

### 2026-12-03 — Start with player physics in staged increments

The user asked to continue Duke3D parity work from the repository README and
documentation, beginning with player physics. The work is intentionally split
into small slices so another coding session can continue without repeating the
source review.

The current slice is **Part 1A — horizontal momentum**. A focused draft PR was
opened:

- PR #32: https://github.com/RiceEaterWithMice/NeoBuild/pull/32
- Branch: `parity/duke3d-player-physics-01-horizontal-momentum`
- Main base: `fbcb78b8b08bcfc10263ea69d5f2256684ef00a9`
- Source code head at this archive checkpoint: `f472e686848b2905fa052b46abb35167db1618b5` (the documentation checkpoint follows in a separate commit)

The reference is the public Atomic Edition v1.5 source release pinned at
`commercial-game-sources/duke_nukem_3d` commit
`e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`. The consulted behavior includes
30 Hz player updates, walking/running inputs of 40/80, independent forward and
sideways input (no diagonal normalization), persistent world-space momentum,
16.16 friction using the Atomic `RUNNINGSPEED 53200` setting, stronger grounded
crouch and underwater damping, steroid thrust, and Run/always-run OR semantics.
No original C source or game assets were copied into the implementation.

The implementation adds fixed-tic horizontal movement state to
`Duke3DPlayerController`, auto-detects native underwater sector lotag 2 in
`Duke3DTraversalSystem`, and extends gameplay tests for movement, friction,
focus loss, diagonal input, Run behavior, native water tags and render-rate
independence. The work log is
`doc/DUKE3D_PLAYER_PHYSICS_2026-12-03.md`.

**Validation was pending** when this entry was written. CI runs had started for
the PR head; no build/test pass or full parity claim should be assumed. The
next implementation slice is Part 1B (vertical movement/jump/gravity) after
Part 1A has passed its exact-head CI and test review. The shareware 1.0/1.1 DMO
decoder remains unresolved and is deferred by the user's requested order.


### 2026-12-03 — Part 1A CI feedback and test-timing fix

The initial full-matrix workflow built the changed code but found that the
existing `TestPlayerSettingsControls` failed on multiple architectures. The
test teleported the player, which resets the newly added 30 Hz movement clock,
then advanced only one 60 Hz frame before measuring run distance. No movement
tic had elapsed, so the test compared zero distance. The test now advances a
full 1/30-second interval after the teleport. No player-controller behavior
was changed to work around the test.

The correction is in source commit
`2148f13e7ab1120f855d1075249ab240869e7a56`. The fresh CI run showed Linux x64
Release and Linux ARM64 Debug passing at the time of this update; the rest of
the Windows/Linux/macOS/BSD matrix was still in progress or queued. No overall
green result is claimed. The PR remains a draft pending exact-head CI.


### 2026-12-03 — Player collision parameters checked against original source

A further pass through Atomic v1.5 `PLAYER.C` showed that the movement clip
and final push-out use different radii and that shallow water is not the same
as underwater:

- The player `clipmove` uses radius 164, ceiling clearance `4 << 8`, and
  floor clearance `4 << 8` for shallow-water lotag 1 or sprite bridges;
  otherwise the floor clearance is `20 << 8`.
- The subsequent `pushmove` uses radius 128, ceiling `4 << 8`, floor
  `20 << 8`.
- Underwater lotag 2 changes horizontal friction, but does not select the
  shallow-water floor clearance.

The controller now reflects those radii and clearances for sectors it can
identify. Sprite bridges and the source's near-surface test for shallow-water
sectors are still unimplemented. The tests also check that native lotag 1 is
not classified as underwater, while lotag 2 is. These changes are on source
heads `829279c326ca5dd166f64848353810f98fcc3268` and
`f472e686848b2905fa052b46abb35167db1618b5`. Exact-head CI is pending; no
full pass is claimed.

### 2026-12-03 — Part 1B vertical physics implementation

Part 1A's lotag test was corrected in commit
`d31207e74345f74bdd1d2d11ed0f988f8ccdf205`: the custom `water 1` test rule
must be removed before checking native sector lotag behavior. On that exact
head Linux, Windows and BSD passed; macOS x64 passed; macOS ARM64 was
cancelled and explicitly rerun.

Part 1B was started on
`parity/duke3d-player-physics-02-vertical-movement`, stacked on the corrected
Part 1A branch. Code checkpoint before docs:
`d531e3676a454e71cf69c6ab641bd6508c3668cd`. Normal jump/fall simulation now
runs with the 30 Hz movement accumulator. The implementation uses the
Atomic v1.5 `PLAYER.C` gravity increment/cap, floor easing, jump counter and
sine-table arc, ceiling stop, minimum jump clearance and hard-landing
movement lock. The tests were expanded to check the multi-tic jump trajectory,
release behavior, landing, insufficient headroom, 30/60 FPS equivalence and
long-fall hard landing.

No local build or CTest run was available. Part 1B awaits CI on its exact PR
head. Runtime comparison is still required for camera/body Z offsets and
sine-table precision. Water/ladder/jetpack traversal, DMO input, fall damage,
quick-kill, landing feedback and remaining reactions are not part of this
slice. Next is Part 1C (collision response, stepping, slopes, portals and
moving-sector collision) only after Part 1B validation.

### 2026-12-03 — Part 1A merged; Part 1B rebased onto main

PR #32 passed all 21 exact-head check runs on `d31207e74345f74bdd1d2d11ed0f988f8ccdf205` and was squash-merged into `main` as
`f05dc8c4bf551a803957eafb6e0564782c5cdf03`.

Part 1B PR #33 was re-based from its original stacked branch onto the updated `main` so the review diff contains only the vertical slice. The clean-base Part 1B branch is `parity/duke3d-player-physics-02-vertical-movement`; its first commit adds code/tests and the second records docs. New exact-head CI runs must be used for validation; earlier runs on the stacked branch are stale.

The current Part 1B acceptance target remains the same: vertical jump/fall, floor/ceiling contact, minimum clearance, render-rate independence and hard-landing lock. Runtime camera/body offset comparison and the listed Part 1D/1E gaps remain open.


### 2026-12-03 — Part 1B merged; Part 1C collision and geometry started

PR #33 (vertical movement/jump/landing) passed the full exact-head Windows,
Linux, macOS and BSD matrix at
`13348651292f6c3cdf166a5a6e0d5bad4400e231` and was squash-merged into `main`
as `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`.

Part 1C was created from that merge on
`parity/duke3d-player-physics-03-collision-geometry`. The source review found
that Atomic v1.5 `PLAYER.C` has two separate `pushmove` call sites. The normal
player movement path uses radius 164 and 4-unit ceiling/floor clearances;
radius 128 with a 20-unit floor clearance belongs to a special early-return
path. The normal controller call is now corrected.

Part 1C also identifies shallow water only when lotag 1 is near the actual
sloped floor and the floor hit is a sector. A floor hit from a cstat-33
sprite is treated as a bridge, uses short horizontal clearance, and does not
act like a round wall blocker. Floor-aligned sprites are therefore skipped
by the generic engine ClipMove/PushMove sprite collision loops.

New gameplay tests exercise walkable and excessive portal steps, near-surface
shallow water, a floor sprite bridge, diagonal wall sliding, slope following
and a grounded player following a changed floor plane. Engine tests verify
floor-aligned sprites do not block horizontal clipping/push-out.

No local build or CTest was available. Part 1C PR/CI is not yet created at
this archive checkpoint. The engine collision solver remains floating point
and is not exact original Build clipmove/pushmove. The moving-floor test only
proves floor re-query/ground following, not complete elevator or moving-sector
pusher/carry parity. The next implementation slice after Part 1C validation
is Part 1D (water transitions, underwater movement, ladders, jetpack and
crouch/standing transitions).

### 2026-12-03 — Part 1C PR opened; portal step height corrected

Part 1C was opened as draft PR #34:
https://github.com/RiceEaterWithMice/NeoBuild/pull/34
Branch: `parity/duke3d-player-physics-03-collision-geometry`, based on the
Part 1B merge to `main`.

A final source/collision review found that the engine's broad `GetZRange`
portal search could include a neighboring sector floor before the player
crossed the portal. If the vertical controller followed that higher floor
unconditionally, it could smooth the camera upward onto a step that
`ClipMove` would later reject. Part 1C now limits this neighbor-floor follow
to the clearance physically available at the portal: 20 BUILD units for
normal floors and 30 for near-surface shallow water (34-unit player floor
offset less 4-unit clearance). Deep lotag-1 water uses the normal 20-unit
limit. This behavior has a high-step and deep-water portal regression test.

The current exact-head platform CI must be checked after these latest code
and doc updates. No local CMake build or CTest has been performed.

### 2026-12-03 — Part 1C player tic order correction

Reviewing the original Atomic `PLAYER.C` confirmed that normal vertical physics
and ceiling contact complete before the player applies horizontal movement
thrust and calls `clipmove`. `Duke3DPlayerController::FixedUpdate` now executes
vertical movement before horizontal movement for each fixed 30 Hz tic.

The long-fall test was changed to stop immediately before the contact tic,
press W, and verify the newly-created hard-landing counter blocks horizontal
movement on that same tic. It also verifies movement remains blocked while
the counter is active. This is a stricter test than pressing W on the frame
after landing. The latest PR #34 head must receive a fresh full platform
matrix; results from the earlier head do not validate this correction.


### 2026-12-03 — Part 1C portal timing regression

With vertical movement executed before horizontal collision, a player crosses
a sector portal during `ClipMove` after that tic's vertical floor resolution.
The player therefore follows the destination sector floor on the next vertical
tic. The portal-step test now waits those subsequent tics before checking the
camera height; it does not change the player update order to make the assertion
pass. The test also covers a step-down and verifies gravity moves the player
toward the lower destination floor.


### 2026-12-03 — Part 1D special traversal implementation

The follow-up to PR #34 was split into a separate stacked branch so
water/jetpack/crouch work remains reviewable independently from the collision
and geometry parent:

- Branch: `parity/duke3d-player-physics-04-special-traversal`
- Draft PR #37: https://github.com/RiceEaterWithMice/NeoBuild/pull/37
- Base: `parity/duke3d-player-physics-03-collision-geometry` (PR #34)
- PR #34 was still open/draft at its original head when this branch was cut.
  PR #37 must not merge before #34.

Part 1D source review pinned Atomic v1.5 `PLAYER.C` at
`e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`. It corrected native lotag-2
swimming to the 348-unit input impulse, six-step cap, 256-unit release damping,
no-gravity behavior and original floor/ceiling handling. Scuba is consumed only
underwater; air supply is 15×26 player tics and drowning applies one point
every eight tics after air runs out. Jetpack startup ramps for 11 tics with
128-unit lift per tic, then supports separate 2048-unit ascend/descend input.
Underwater movement has priority over jetpack movement.

Crouch no longer changes the collision radius or player sprite height. It
moves the player position down by 11 BUILD units each normal movement tic,
including while airborne. Optional ladder movement is left as a distinct
NeoBuild `DUKE3D.TRAVERSAL` extension because the reviewed Atomic player source
does not contain a matching ladder movement path.

Save format advanced from version 7 to 8 for air ticks, drowning progress and
jetpack startup. Version 7 remains readable. New gameplay tests cover the
special traversal behaviors and save/load of this state. No local build or
CTest was run; exact-head CI on PR #37 is required. Part 1E remains a separate
increment for fall damage, quick-kill, hostile floor-sprite knockback,
movement locks and death/respawn. The original `transporter_hold` assignment
found in `SECTOR.C` is associated with a toilet interaction; it must not be
blindly applied to every tag-based teleporter.


### 2026-12-03 — Part 1E fall reactions and death movement lock

Part 1E continues the player-physics work as a third separate stacked change:

- Branch: `parity/duke3d-player-physics-05-fall-reactions`
- Draft PR #38: https://github.com/RiceEaterWithMice/NeoBuild/pull/38
- Parent: Part 1D PR #37
- Earlier parent: Part 1C PR #34
- Required merge order: #34 → #37 → #38

Against the pinned Atomic v1.5 `PLAYER.C` reference, fall counting begins
only above 2400 downward velocity. On the predicted landing tic, a counter
above 9 applies `falling_counter - (TRAND & 3)` damage, bypassing armor.
A counter above 62 triggers quick-kill and hides the player sprite.

The player checks the actual Z-range floor hit for a living configured actor.
Only a sprite with `xrepeat > 24` and player/enemy sprite Z separation below
84 BUILD units applies the original sine-table horizontal impulse. The game
connects its active actor system to the player controller for this test.

After death, keyboard, normal fixed-tic and DMO input cannot move the player.
Respawn clears movement, falling and hard-landing state and restores a
quick-killed player sprite's visibility. Lives and level reload remain managed
by the existing game-flow path.

Save format advanced from Part 1D version 8 to version 9 to persist the
fall-damage random state; the version 9 reader continues to accept versions 7
and 8. Tests now cover the falling counter/damage range, armor bypass,
quick-kill, input locks, respawn, hostile floor-sprite size threshold and
save/load of the random state.

The Atomic `krand` recurrence is implemented but is currently backed by a
player-local seed, not the original shared engine random stream. Exact global
random call ordering and bit-identical fall damage are not claimed.
`transporter_hold` is tied to a specific toilet interaction in `SECTOR.C`;
it is not assigned to generic tag-based teleporters. Landing scream, death
audio and complete palette/animation response remain open. The 26 Hz DMO
bridge is also still separate from the 30 Hz live movement simulation.

No local build or CTest was run for Part 1E. Exact-head CI on PR #38 is
required; the parent PR results do not validate this branch. Keep all three
PRs draft and merge in dependency order after each exact head is validated.


## 11. Duke3D parity continuation — player physics completed

### 2026-12-03 — Parts 1A through 1E merged into main

The staged player-physics work requested by the user was completed in five
reviewable increments. Parts 1A and 1B had already merged as PRs #32 and #33.
The remaining stack then merged in dependency order:

- PR #34 — Part 1C collision/geometry — merge commit `934bf35ad34c2dcf4fc256a03ec00b74ac992beb`.
- PR #37 — Part 1D special traversal — merge commit `7e22b8a65f96caeca9456788f3276e28ac0abf2c`.
- PR #38 — Part 1E fall reactions/death movement lock — merge commit `116a28b9b7286b9f39f8eae91bd435da0951da49`.

The completed baseline covers 30 Hz horizontal momentum and normal vertical
movement; collision classification, portal/step/slope movement and wall
sliding; native underwater motion, scuba/oxygen/drowning, jetpack and crouch;
and fall damage/quick-kill, hostile floor-sprite knockback, dead-player
movement locks and respawn cleanup. The work log,
`doc/DUKE3D_PLAYER_PHYSICS_2026-12-03.md`, is the detailed source and test
record.

The merge order was respected, but CI evidence must not be overstated. PR #34's
final head had 20 successful checks and one OpenBSD ARM64 job still running at
merge. The updated PR #37 head had ten cancelled checks. The updated PR #38
head had three Linux checks pass and sixteen cancelled. The resulting Part 1E
mainline merge commit `116a28b9b7286b9f39f8eae91bd435da0951da49` was the integration CI target; at this
documentation update it had 17 successes, 5 checks in progress and 3 skipped.
No full platform-matrix pass is claimed until the remaining mainline checks
complete.

Known remaining gaps: Build collision is still floating-point rather than
bit-exact original Build; wall-aligned sprite collision and full moving-sector
carry are incomplete; fall-damage randomness uses a player-local seed instead
of the original shared random stream; the toilet-specific transporter
interaction is absent; landing/death audio and palette/animation presentation
are incomplete; and the DMO 26 Hz bridge is not reconciled with live 30 Hz
movement. The optional ladder profile is a NeoBuild extension. Save format
version 9 is NeoBuild-specific, not an original Duke3D save format.

Player-physics implementation is therefore complete for this planned five-part
baseline, but full PLAYER.C behavior and whole-game 1:1 parity are not. The
next roadmap task is the early shareware 1.0/1.1 DMO decoder, followed by
original CON runtime compatibility.
