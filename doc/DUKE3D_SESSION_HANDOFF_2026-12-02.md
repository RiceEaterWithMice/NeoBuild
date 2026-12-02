# Duke3D session handoff — 2026-12-02

## Purpose and scope

This handoff captures the latest NeoBuild work and the decisions needed to continue without repeating repository discovery. It complements:

- [PROJECT_MEMORY.md](PROJECT_MEMORY.md) for durable architecture, coding and workflow preferences;
- [CONVERSATION_ARCHIVE.md](CONVERSATION_ARCHIVE.md) for the chronological request/decision history;
- [PROGRESS.md](PROGRESS.md) for the running PR and validation ledger;
- [CI_INVESTIGATION.md](CI_INVESTIGATION.md) for the earlier required-assets/weapon-initialization regression;
- [SHAREWARE-TEST-REPORT.md](../SHAREWARE-TEST-REPORT.md) for the Linux headless validation against the committed shareware GRP.

The user asked to retain the conversation, engineering knowledge, notes and progress in `doc/`. This file is a reconstructed engineering handoff, not a verbatim transcript of messages that are no longer available.

## Repository and branch snapshot

Repository: https://github.com/RiceEaterWithMice/NeoBuild

Snapshot observed on 2026-12-02:

| Item | State |
| --- | --- |
| Default branch | `main` |
| Main head observed | `8364765eec6a44882a47d68237eaf92cbe27b8e7` |
| PR #7 documentation archive | Merged; merge commit `2c59371d3d0a472e8db8059772aac11691d03ccb` |
| PR #10 shareware compatibility | Merged; merge commit `fe787fc3bd7480737a37071384401b77cb01dd4f` |
| PR #11 edition-specific weapon audio | Open; head `d02879c6f824ab95b343f3515258b8df15f77709` |
| PR #11 branch | `fix/duke3d-edition-weapon-audio` |
| PR #11 CI | Failing; see below |

Main head `8364765e...` is a GitHub Actions log/digest publication commit whose parent is PR #10's merge commit `fe787fc3...`. This is expected workflow bookkeeping, not a separate gameplay implementation change.

PR #11 targets `main` at base SHA `8364765eec6a44882a47d68237eaf92cbe27b8e7`. Do not assume the PR head or main SHA remains current; refresh GitHub state before further changes.

## Build Engine and game-module architecture

The project direction remains a host/launcher plus separately loadable game modules:

- The host owns the native window, input collection/dispatch, presentation, timing and platform lifecycle.
- A versioned game-module interface is used to load game-specific code from a DLL/shared library.
- Game-specific behavior belongs in the game module, not in generic host or platform code.
- KenBuild is the reference example module for the modular Build Engine design.
- Keep rendering interfaces backend/API-independent. A game or render API should supply its own configuration rather than adding game-specific/API-specific branches to unrelated layers.

The user wants legacy monolithic BUILD source split into cohesive modules and compilation units, with explicit object ownership/lifecycle and standard C++ facilities where they preserve semantics.

### Coding preferences to preserve

- Same-line `} else {` formatting; do not place `else` on its own line.
- Pointer/reference declarators use a space: `char *location`, `char &location`.
- Four-space indentation; preserve established source formatting and meaningful original comments.
- Avoid unrelated format churn. When a full-file rewrite is requested, provide a complete replacement.
- Keep third-party dependencies unmodified when project-side integration can solve the issue.
- Do not add original commercial Duke3D game assets to the repository. The checked-in reference data is the user-provided shareware package; keep licensing statements precise and consult `src/Games/Duke3D/LICENSING.md`.

## Shareware compatibility already merged — PR #10

PR [#10 — Add Duke3D shareware edition compatibility](https://github.com/RiceEaterWithMice/NeoBuild/pull/10) is merged.

Branch: `fix/duke3d-shareware-compatibility`

Validated branch head: `420ba842cc0ef6b85c62524c93141d9e40d1d603`

Merge commit: `fe787fc3bd7480737a37071384401b77cb01dd4f`

The shareware compatibility work includes:

1. The Plutonium Pak menu badge, ART tile 2503, is optional. The base Duke logo remains required.
2. Built-in weapon idle/fire presentation is checked against decoded ART pixels. An unavailable default presentation is disabled individually; invalid explicit `DUKE3D.WEAPONS` overrides remain errors.
3. When `DUKE3D.SOUNDS` is absent, stock aliases are discovered from `USER.CON` `definesound` lines and the original VOC assets are loaded. An explicit manifest remains authoritative and strict.
4. When `DUKE3D.MUSIC` is absent, the built-in shareware Episode 1 mapping is used for E1L1–E1L6 when the MIDI files exist. An explicit manifest remains strict; a map without a known fallback may start without music.
5. `duke3d_content_check` validates decoded tile dimensions and pixel payload size, not only ART metadata.
6. A real-data integration test stages `screenshots/DUKE3D/DUKE3D.GRP` and drives E1L1–E1L6 through the actual Duke3D module.

### Shareware data and test evidence

The shareware GRP is 10,442,980 bytes. The engine mounted it and decoded 3,328 ART tiles; `TABLES.DAT`, `PALETTE.DAT` and `LOOKUP.DAT` loaded, with five alternate palettes.

| Map | Sectors | Walls |
| --- | ---: | ---: |
| E1L1.MAP | 317 | 1,937 |
| E1L2.MAP | 278 | 1,757 |
| E1L3.MAP | 478 | 3,050 |
| E1L4.MAP | 557 | 3,437 |
| E1L5.MAP | 479 | 3,198 |
| E1L6.MAP | 339 | 1,915 |

The earlier Linux headless test passed 7/7 CTest tests, the content checker passed the six maps, and the headless host loaded `Duke3DGame.so`. This is not desktop OpenGL visual validation, live audio-device validation or a performance benchmark. See [SHAREWARE-TEST-REPORT.md](../SHAREWARE-TEST-REPORT.md).

## Latest runtime startup report and PR #11

The user subsequently reported this startup sequence while using a non-shareware edition:

```text
Duke3D 2.2.0 ready. First map: E1L1.MAP. Select NEW GAME to start.
Loaded game module: Duke3D 2.2.0
Duke3D: disabling freeze_fire weapon presentation; this ART frame is not present in this edition
Duke3D: missing required weapon sound alias 'expander_fire'
Duke3D: gameplay systems could not be initialized
```

### Source-level diagnosis

- The absent Freeze Ray ART presentation is an edition difference. Its default presentation can be unavailable without aborting module startup.
- The Expander's default visual mapping reused the Shrinker tile pair (idle/fire 2556/2557). That made the Expander look visually available even in editions without the Atomic Edition weapon.
- The legacy `USER.CON` sound alias map did not include the Atomic Edition weapon sounds, so `expander_fire` was missing and the old weapon initialization treated that as fatal.
- The absence of a default edition-specific sound should disable that default weapon presentation, not block all gameplay.
- Explicit user configuration must stay strict: if `DUKE3D.WEAPONS` explicitly requests a missing sound alias, keep a clear initialization error rather than silently disabling a user-defined weapon.

### PR #11 changes

PR [#11 — Fix Duke3D weapon audio across game editions](https://github.com/RiceEaterWithMice/NeoBuild/pull/11)

Branch: `fix/duke3d-edition-weapon-audio`

Current PR head when this handoff was prepared:
`d02879c6f824ab95b343f3515258b8df15f77709`

Two commits are on the branch:

- `f8cb2c12d0b397f9db4604c08fbe0d45081d214b`
- `d02879c6f824ab95b343f3515258b8df15f77709`

Files changed:

- `src/Games/Duke3D/CHANGELOG.md`
- `src/Games/Duke3D/CMakeLists.txt`
- `src/Games/Duke3D/Data/README.md`
- `src/Games/Duke3D/Gameplay/Duke3DSoundBank.h`
- `src/Games/Duke3D/Gameplay/Duke3DWeaponSystem.cpp`
- `src/Games/Duke3D/Tests/Duke3DModuleSmokeTests.cpp`

Implemented behavior:

- Map `CAT_FIRE` to the Devastator and Freeze Ray aliases.
- Map `EXPANDERSHOOT` to the Expander alias.
- Map tripmine placement to `LASERTRIP_ONWALL`.
- Rename the generic legacy loader from `LoadLegacySharewareSounds` to `LoadLegacyUserSounds`.
- If a default weapon sound is missing from the active edition, disable that default weapon presentation rather than failing gameplay initialization.
- Keep explicit `DUKE3D.WEAPONS` definitions strict when they name a missing sound alias.

The smoke tests are intended to exercise two distinct editions/configurations:

- `duke3d_module_smoke`: a synthetic explicit `DUKE3D.SOUNDS` manifest without Atomic-only Freeze Ray and Expander aliases, representing a retail 1.3D-style sound set.
- `duke3d_legacy_user_con_smoke`: a legacy `USER.CON` fixture including `CAT_FIRE` and `EXPANDERSHOOT`, representing Atomic Edition sound discovery.

The original Duke3D sound-name references checked during the work:
- Duke3D InfoSuite sound reference: https://infosuite.duke4.net/index.php?page=references_sound_list
- `CAT_FIRE` is the shared Freeze/Devastator fire sound.
- `EXPANDERSHOOT` is the Expander shoot sound.

### PR #11 CI status — do not merge yet

PR workflow run: [46800097691](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46800097691)

Observed result for head `d02879c6...`:

- Windows x86 Debug: configure/build succeeded; CTest failed.
- Windows x86 Release: configure/build succeeded; CTest failed.
- Windows x64 Debug: configure/build succeeded; CTest failed.
- Windows x64 Release: configure/build succeeded; CTest failed.
- The new explicit-manifest module smoke test passed.
- The new legacy `USER.CON` module smoke test passed.
- The real-data `duke3d_shareware_module_smoke` test failed on E1L1 with `BuildEngine initialization failed for E1L1.MAP`.
- The workflow uses `ctest --stop-on-failure`, so later tests were not run in the failing jobs.
- The source packaging steps were skipped because the test step failed.

The CI logs do not yet identify the underlying reason for the E1L1 initialization failure. Do not guess at its root cause. Reproduce and instrument the failure, preferably exposing the detailed map/game-system initialization error rather than only the generic wrapper message. Then run the complete matrix again against the exact updated PR head.

**PR #11 is open and must not be merged until this failure is fixed and every Windows x86/x64 Debug/Release CI job is green on the exact latest PR head.** The earlier Linux 7/7 shareware result is useful evidence for the merged PR #10 baseline, but does not validate the newer PR #11 code.

## Prior relevant milestones

The existing docs contain the detailed implementation and test ledgers. These points are retained here for fast orientation:

- PR #5 merged the Duke3D menu/gameplay, host input/focus behavior, HUD, pickups and initial enemy/boss mappings.
- PR #6 contains texture UV and Duke3D parallax sky corrections; later rendering follow-up code was carried into subsequent mainline changes. See `RENDERING_INVESTIGATION.md`.
- PR #8 fixed required-asset initialization and the missing built-in weapon visual initialization/configuration issue; all Windows x86/x64 Debug/Release jobs passed before merge. See `CI_INVESTIGATION.md`.
- PR #9 narrowly allows the intentional Duke3D ART animation edge 4894 -> empty frame 4895; other missing animation references remain errors. See `DUKE3D_ART_ANIMATIONS.md`.
- PR #10 added the real shareware-data compatibility described above.

Do not rely on stale PR state in the older archive sections. Verify the current GitHub PR state before taking action.

## New PR merge guideline — user-requested

The user explicitly requested that pull requests be merged automatically as soon as GitHub CI is green. Apply this as the default repository workflow for future work:

1. Work on a focused feature branch and open a PR into `main`.
2. Watch the PR workflow for the **exact current head SHA**. After any new commit, discard the old run as merge evidence and validate the new head.
3. Wait until every expected Windows CI matrix job (x86 Debug, x86 Release, x64 Debug, x64 Release) has completed successfully. Do not count pending, failed, cancelled, skipped, missing or stale jobs as green. Also inspect any additional required checks that GitHub reports for that PR.
4. Confirm the PR is open, not a draft, mergeable, and has no unresolved blocking review thread or outstanding requested changes.
5. **As soon as those conditions are satisfied, squash-merge the PR without asking the user for another merge confirmation.** Use the exact validated head SHA as the merge precondition so the merge is rejected if the branch changes between verification and merge.
6. Verify GitHub reports `merged: true`, record the merge commit SHA, and update `doc/PROGRESS.md`, the relevant investigation/handoff, and the chronological archive.
7. If any check fails, do not merge. Diagnose, fix, push a new commit and repeat the process from step 2.

Repository configuration caveat observed on 2026-12-02: the `main` branch was not protected and exposed no required status-check contexts. Therefore, do not assume GitHub's merge endpoint will enforce CI for you. Manually inspect the PR's current workflow runs and all four matrix jobs before merging. Do not enable server-side auto-merge in a way that could merge immediately without these checks.

This is an instruction to merge once CI is green, not permission to merge a failing or partially tested PR. PR #11 is the current example of a PR that must remain open because the shareware integration test is failing.

## Next actions

1. Diagnose why `duke3d_shareware_module_smoke` can no longer initialize E1L1 on PR #11, despite the prior PR #10 Linux headless success.
2. Improve failure reporting so `BuildEngine initialization failed` exposes the underlying map/game-system error.
3. Add or adjust a regression test for the actual cause; do not weaken the shareware smoke test.
4. Re-run the complete Windows x86/x64 Debug/Release matrix on the new head SHA.
5. Once every check is green, follow the auto-merge guideline above and update the PR/merge ledger.
6. After the code is merged, test the non-shareware/retail and Atomic Edition paths with representative user data. Do not claim live visual/audio parity based only on headless CI.

## Validation limitations

- The shareware integration test is headless; it does not prove OpenGL texture fidelity, sky/portal appearance, actual audio-device output, or FPS.
- The CI suite tests the synthetic audio fixtures and shareware GRP integration; it does not establish full gameplay parity for every Duke3D edition.
- No new desktop runtime capture or performance measurement is claimed by PR #10 or PR #11.


## FluidSynth-only MIDI update — 2026-12-02

The earlier audio notes in this handoff describe the state before the FluidSynth-only follow-up. PR [#20 — Use vendored FluidSynth without a fallback](https://github.com/RiceEaterWithMice/NeoBuild/pull/20) supersedes that behavior: FluidSynth is now the only MIDI synthesizer. The built-in waveform/drum fallback was removed; without a SoundFont MIDI is silent, and if FluidSynth itself cannot initialize, MIDI playback is rejected. See [FLUIDSYNTH_MIGRATION.md](FLUIDSYNTH_MIGRATION.md) and [DUKE3D_MUSIC.md](DUKE3D_MUSIC.md).

PR #20 is open on branch `fix/fluidsynth-no-fallback`. Its CI was not awaited, as requested, and no passing CI result is claimed here. The branch still requires build/test verification.


## PR #20 Windows CI failure — 2026-12-02

The first Windows run had four x86/x64 configure failures because the vendored FluidSynth imported target pointed to nonexistent architecture-local `include` folders; the actual headers live in the shared `src/ThirdParty/fluidsynth/include`. The ARM64 configure/build stages passed, but the Duke3D shareware smoke test required title MIDI even though that runner did not have the external ABI-3 FluidSynth DLL.

Both issues are fixed on `fix/fluidsynth-no-fallback`:
- `835101e1343410a8ee7c0f30884efaec449ec551`: override imported target include path.
- `52bb52f3197937a9afd9caaec9fc06c37f384e58`: require MIDI activity only when FluidSynth is present; when unavailable, smoke-test game startup and no-fallback silence/state.

A new CI run should be triggered by these branch updates. It was not awaited.
