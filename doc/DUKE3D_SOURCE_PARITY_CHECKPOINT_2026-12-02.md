# Duke3D source parity follow-up checkpoint — 2026-12-02

## Why this checkpoint exists

The user asked to implement the remaining source-level gaps against the Duke3D v1.5 Atomic Edition source archive, and then explicitly requested that the current branch be pushed and all working knowledge be saved in `doc/` before continuing. This file is the handoff for that work. It records repository state, evidence, changes already pushed, issues still present in those changes, and the next concrete tasks.

This is an engineering checkpoint, not a claim that the parity work is complete or that the branch builds.

## Repository and branch state

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Source reference archive: `screenshots/dukenukem3d-master.zip`
- Shareware/reference data: `screenshots/DUKE3D/` (includes `DUKE3D.GRP` and three `.DMO` samples).
- Existing menu parity PR: [PR #22](https://github.com/RiceEaterWithMice/NeoBuild/pull/22), branch `fix/duke3d-menu-parity`.
- PR #22 head used as the starting point: `04f778e3c11f8eeb7359a95ae6929c67cee12db5`.
- New follow-up branch: `fix/duke3d-source-parity-followup`.
- Latest pushed code head before documentation reconciliation: `5c89dea2d9be30b43c41c15d7f62b49e5bc03fd3`.
- PR #23 was opened at head `7cb15bcf95ae9c661fcc2ec07f125f7649916e7b`; subsequent checkpoint-document updates are part of the same PR. Use PR #23 for the live head SHA.
- New follow-up branch is a stack on PR #22's head; the intended PR base is `fix/duke3d-menu-parity`, not `main`, so PR #22's menu work is not duplicated in the follow-up diff.
- The follow-up has been pushed to GitHub and is tracked by [draft PR #23](https://github.com/RiceEaterWithMice/NeoBuild/pull/23), based on branch `fix/duke3d-menu-parity`. PR #23 is intentionally a draft; do not merge while implementation and validation remain incomplete.

### Commits added after the PR #22 head

The branch currently contains these pushed commits (oldest to newest):

- `1ab708fdb38c572968ac617020e67739551b82c4` — fix bundled game manifest API versions
- `42cf2b3c15aea6c47487a1580ae881069ff8b413` — fix bundled game manifest API versions
- `a2b87c504279f2b4e748f5fbcb8c255c68898863` — fix bundled game manifest API versions
- `5cd96a16ce61ea3b86dfeb661c7f40193ac7cc3c` — fix bundled game manifest API versions
- `1c9863283839086ab737c2567c67b87a783b6d43` — fix bundled game manifest API versions
- `ae4081389f172bd9b6df3502132e987624e38e30` — add persistent parental password state
- `329310d224f2c07cfd2084cfc8e974383a18c592` — persist original-style parental password in DUKE3D.CFG
- `a48ea6700b01df326c09ad7c50b835228717b434` — add original Adult Mode password-entry menu state
- `a483dd65cee67e4258b7a9f4cf99691d8c350954` — implement original Duke3D parental lock password menu
- `bfc99767eac8bce073d3aecbe84c1fe3b8e5e2c8` — track parental lock wall texture restoration
- `8690bec2ed64d12a8a0b1c03febe426f95cb98d2` — restore Duke3D Adult Mode wall-screen filtering and password handling
- `1916ee7cac6d1e7b28fb166b28641c63650dd102` — persist parental password to Duke3D settings
- `7a8d5a6940a44d8712cb12f0b739bb090e996090` — complete menu screen rendering switch
- `4ec310436fa1bcdd24ea48eb091512561056d467` — make dynamic FluidSynth available for non-Windows build targets
- `c6a2ea2416ac165ac63ad2ecb4b0c24732bb0315` — load FluidSynth at runtime on Windows, macOS and POSIX
- `dc950ba7ee25d75e8fd5fc22232683d7eb278c75` — align portable FluidSynth option with loader compile definition
- `9b9e85dc20098a55dd17cd1ff61f80312a821a8f` — use portable FluidSynth runtime loading in macOS CI
- `5c89dea2d9be30b43c41c15d7f62b49e5bc03fd3` — remove broken ARMHF FluidSynth dev dependency and use runtime loading

The five manifest commits change these templates from API version 5 back to API version 4, matching the checked-in SDK/loader contract observed in this branch:
- `src/Examples/GameModuleTemplate/game.json.in`
- `src/Games/Duke3D/game.json.in`
- `src/Games/KenBuild/game-test.json.in`
- `src/Games/KenBuild/game.json.in`
- `src/Games/SampleGame/game.json.in`

Do not squash or discard these commits before validating whether API version 5 is supported throughout the host, SDK and every module. The current branch takes the conservative route of restoring the version-4 contract.

## User's requested source-level gaps

The work is explicitly intended to address:

1. Parental Lock is currently only a USER.CON lockout-sound filter; original password-entry and unlock challenge are missing.
2. Record writes the module's custom `.D3D` input-event format; it must write original Duke3D `.DMO` files for compatibility.
3. Detail, floor shadows, viewport sizing and camera roll are functional renderer approximations, not pixel-identical ports of original Build.
4. Native original `.DMO` attract playback and registered/Atomic `LOGO.ANM` decoding remain gaps.

The source ZIP was checked against the public v1.5 source mirror by the existing parity audit. Relevant source files:
- `source/MENUES.C` — Adult Mode / parental password menu and lock behavior.
- `source/GAME.C` — demo record/playback header, record buffers, attract sequence, menu and animation integration.
- `source/DUKE3D.H` — Atomic input record layout and constants.
- `source/ANIMLIB.C` / `source/ANIMLIB.H` — original ANM large-page format and run/skip/dump decoder.
- `source/NAMES.H` — ART tile identifiers for female pictures, blank screen and screen-break artwork.

The earlier audit document `doc/DUKE3D_PARITY_AUDIT.md` identifies the source release as Duke3D 1.5 Atomic Edition and warns that the supplied shareware GRP is a different edition.

## What is currently implemented on the follow-up branch

### Parental password flow — partial and needs correction/tests

Touched files:
- `src/Games/Duke3D/Gameplay/Duke3DSettings.h`
- `src/Games/Duke3D/Gameplay/Duke3DSettings.cpp`
- `src/Games/Duke3D/Gameplay/Duke3DMenuSystem.h`
- `src/Games/Duke3D/Gameplay/Duke3DMenuSystem.cpp`
- `src/Games/Duke3D/Duke3DGame.h`
- `src/Games/Duke3D/Duke3DGame.cpp`

Current branch changes:
- Add `Duke3DSettings::parentalPassword`.
- Parse a `parental_password` key from `DUKE3D.CFG`, with a maximum of 19 printable non-space ASCII characters.
- Add a `ParentalPassword` menu state, text-input handling, Backspace, Enter and Escape handling, and masked asterisk rendering.
- Show Adult Mode and Enter Password choices on the Parental Lock page.
- Add an action for submitting the entered password.
- Add an engine/game-module hook that attempts to replace the original female-picture wall textures while Adult Mode is locked, and restore the saved wall textures when unlocked:
  - FEMPIC1 = 1280 becomes BLANKSCREEN = 1293.
  - FEMPIC2 = 1289 and FEMPIC3 = 1298 become SCREENBREAK6 = 268.
- Clear the saved wall texture vector when the map/world is cleared or the game shuts down.

Important unfinished issues discovered during checkpoint review:
- The password serializer newline and text-input NUL terminator defects have been fixed in the follow-up batch. Regression coverage now checks settings round-trip, maximum password length, first-time password entry, password challenge entry and Escape cancellation. These changes are pushed but not yet compiled or executed.
- The current password action accepts and overwrites a configured password when Adult Mode is off. The original password-change semantics need to be checked against `MENUES.C`; do not allow password replacement without the appropriate challenge.
- The code path for first-time password setup, enabling Adult Mode, entering a password to unlock, and changing an existing password needs a deliberate transition table matching the original source. The current state machine is only a first pass.
- The original lock affects graphics and game content as well as sounds. The current wall substitution only covers three wall tile IDs. Check sprite pictures, animated walls, user content and any other original lockout cases in `MENUES.C` / `GAME.C`.
- Add unit tests for: setting a first password; persisting/loading it; length and allowed-character validation; masked display; wrong password; correct unlock; re-lock; existing-password change; Escape cancellation; and wall texture restore after map reload.
- Add a regression test for `Duke3DSettings::ToText()` containing exactly one newline after the password value.
- No build or tests have been executed after these changes. Treat them as unvalidated.

The current test `TestGameFlowAndMenu()` still covers only the old direct toggle behavior. It has not yet been expanded for the new password state. It must be updated without weakening existing menu tests.

## Demo-format status: important source/code discrepancy to resolve

`src/Games/Duke3D/Gameplay/Duke3DReplaySystem.cpp` is the implementation inspected in the current code path. It writes a custom file with magic `D3RP`, a replay version, map-name string, a count of generic `BuildInputEvent` records and a checksum. It is not the original Atomic `.DMO` format.

The branch tree does not contain a file or class named `BuildDemoSystem`, despite older text in `doc/DUKE3D_DEMO_PARITY_2026-12-02.md` claiming an engine-owned `BuildDemoSystem` already implements DMO. A GitHub code search for `BuildDemoSystem` in this repository returned no result. Treat that old document's DMO implementation claims as **unverified/stale** until the actual code is located and checked. Do not rely on a documentation claim in place of source implementation.

The supplied sample files:
- `screenshots/DUKE3D/DEMO1.DMO` — 8,370 bytes, first four bytes decode to 2,933 tics, byte at offset 4 is 0.
- `screenshots/DUKE3D/DEMO2.DMO` — 5,385 bytes, first four bytes decode to 1,645 tics, byte at offset 4 is 0.
- `screenshots/DUKE3D/DEMO3.DMO` — 13,940 bytes (header not yet fully analyzed).
  
The v1.5 Atomic source uses `BYTEVERSION == 116` outside `VOLUMEONE`; `VOLUMEONE` uses 27. The sample version byte observed at offset 4 is 0, so identify which original game/demo version generated these samples before treating them as v1.5 golden fixtures. Preserve them as external interoperability fixtures; do not overwrite them.

Original v1.5 `GAME.C` behavior inspected:
- The header starts with a 32-bit tic count, then version and game/session fields.
- It writes volume, level, skill, co-op/friendly fire, player count, monster/respawn settings, player names, autorun, board filename and one aim-mode byte per player.
- Input is recorded from `sync[]` into a `recsync[]` buffer sized by `RECSYNCBUFSIZ == 2520`.
- Full and final partial buffers are flushed with `dfwrite`; playback reads batches through `kdfread`.
- `record()` writes one input record per connected player per tic.
- Original input `input` contains signed angular/horizon bytes, signed forward/strafe shorts and a 32-bit action mask. In 32-bit Watcom layout the record is 12 bytes with padding before the action mask.
- `BYTEVERSION` is 116 for Atomic v1.5 and 27 for VOLUMEONE/shareware.
- The consulted source initializes `which_demo = 0`, with a comment about demo playback crash behavior. The requested native attract playback still needs to be implemented and its intended compatibility behavior documented; do not accidentally claim the original source automatically plays demos by default.

Next implementation should live in an engine-owned native demo service, with a clear API for game modules to start/stop/play demos. Keep `.D3D` for NeoBuild input traces and implement `.DMO` as a distinct format. Do not just rename the extension. Validate exact header sizes, byte order, per-record packing, batch delta rules and LZW blocks against the v1.5 source and supplied sample files. Add external golden-file read tests and writer interoperability tests.

## ANM / LOGO.ANM decoder research already completed

Original `ANIMLIB.H` describes:
- A 128-byte `lpfileheader` with `LPF ` ID, `ANIM` content type, width/height, compression type, frame count, frame rate and other metadata.
- Large-page descriptors with base record, record count and byte count.
- Palette data after the 128-byte header plus a 128-byte reserved region. Each of the 256 palette entries consumes four bytes in the original decoder; the red/green/blue bytes are reordered into the module palette.
- Large-page descriptors follow the palette.
- Large pages begin at offset `0xB00` and are addressed at 64 KiB page intervals.
- Each frame record has an offset entry and compressed payload; the original decompressor supports run, short skip, short dump, long skip, long dump, long run and stop operations.
- Frame delta decoding applies to the 320x200 (65,536-byte buffer) image; frame ordering and continuation flags must be respected across large-page boundaries.

Original `ANIMLIB.C` calls `findpage`, `loadpage`, `renderframe` and `CPlayRunSkipDump`; the decoder keeps the previous frame so a delta sequence can be played forward efficiently. A correct new implementation must validate all offsets, descriptor bounds, record lengths, frame dimensions, palette data and decompressed output bounds rather than directly porting the original unchecked pointer arithmetic.

No LOGO.ANM decoder has been implemented on this branch yet. Locate the registered/Atomic `LOGO.ANM` from permitted user data or a representative sample, implement a bounds-checked decoder in the engine, expose decoded indexed frames/palette to the game module, and reproduce the original frame rate, palette transitions, fades, audio cues and skip behavior.

## CI failures investigated and current fixes pushed

The parent PR #22 workflow logs exposed two concrete failures:

### macOS ARM64

Workflow job ID: `143877149172`.

The job compiled source files but failed during the final dylib link because the macOS build directly referenced FluidSynth symbols such as `new_fluid_settings`, `fluid_settings_setnum`, `new_fluid_synth`, `fluid_synth_write_float` and the matching cleanup/event functions. The log ended with `Undefined symbols for architecture arm64`. The macOS link line did not resolve FluidSynth symbols even though Homebrew packages had been installed.

Pushed attempt:
- Add portable runtime loading of FluidSynth in `BuildFluidSynth.cpp` using `dlopen` / `dlsym` on POSIX and the existing `LoadLibraryA` / `GetProcAddress` path on Windows.
- Add common macOS Homebrew candidates and support an explicit `FLUIDSYNTH_LIBRARY` override.
- Enable `BUILD_ENGINE_FLUIDSYNTH_DYNAMIC=ON` in macOS CI and export the Homebrew `libfluidsynth.3.dylib` path.
- Retain the vendored public header for compile-time API types.

### Linux ARM32

Workflow job ID: `143877151864`.

The job failed during apt package installation. Pulling `libfluidsynth-dev:armhf` also selected `libasound2-dev:armhf`, `libfluidsynth3:armhf`, SDL audio/runtime dependencies and other armhf dependencies, but Ubuntu Noble could not satisfy the requested `libasound2t64:armhf` dependency set. The job failed before CMake configuration/build.

Pushed attempt:
- Stop installing the armhf FluidSynth development package in the cross-compile job.
- Use the project's vendored FluidSynth headers and the POSIX dynamic loader for ARM32, enabling `BUILD_ENGINE_FLUIDSYNTH_DYNAMIC=ON`.
- Keep `PKG_CONFIG_LIBDIR` and target FluidSynth development metadata out of this cross-only job; native Linux targets still use packaged FluidSynth.

### CI validation status

These changes have been pushed, but **no post-fix workflow run has been inspected and no CI pass is claimed**. The dynamic-loader code, CMake option propagation and Homebrew dylib name must be confirmed by actual CI. The Linux ARM32 cross-build should be checked for all remaining non-FluidSynth library dependencies after the removed package is no longer pulled in.

## Rendering parity status

The renderer differences listed by the user are not solved by this checkpoint. Detail, floor shadows, screen-size/viewport scaling and camera roll remain functional approximations. The target is the original Build renderer's actual behavior, not merely matching current UI controls. Compare original `engine.c` / renderer behavior and relevant Duke3D calls, then port semantics into the API-independent engine renderer. Avoid game-specific special cases in the generic renderer unless the interface is explicitly designed for them.

Pixel identity needs original executable captures at matched map, coordinates, angle, horizon, palette, screen resolution and frame. The screenshots currently in the repository reveal issues but are not reference-executable expected output.

## Immediate continuation checklist

1. Fix the malformed password newline literal in `Duke3DSettings::ToText()`.
2. Re-open original `MENUES.C` at the parental lock code and draw a behavior/state transition table; repair password setup, change, lock and unlock semantics to match.
3. Add focused parental-lock/menu/settings tests, including persistence and wrong/correct passwords.
4. Reconcile the stale DMO documentation with code. Implement or locate an actual engine-owned native DMO service; keep `.D3D` distinct.
5. Analyze all three supplied DMO header versions, compare the source reader/writer and LZW implementation, and add genuine external fixtures.
6. Implement a bounds-checked ANM decoder and connect registered/Atomic `LOGO.ANM` intro playback to the title/menu timeline.
7. Correct the CI fixes if necessary, push, then inspect the exact new head's macOS ARM64, Linux ARM32 and full platform matrix.
8. Port the remaining renderer approximations against original source behavior and add deterministic/rendering regressions.
9. Update this checkpoint, `DUKE3D_PARITY_AUDIT.md`, `DUKE3D_DEMO_PARITY_2026-12-02.md`, `PROGRESS.md` and `CONVERSATION_ARCHIVE.md` as implementation and test evidence changes.

## Validation policy

At checkpoint time, no local build, CTest run, visual comparison or post-fix CI run has been performed for this follow-up branch. The changes are pushed but remain unvalidated. Do not mark the PR ready or merge it. After each fix, validate on the exact current head and record evidence here. Follow the repository's existing rule to merge only once every required CI job is green on the exact PR head and the PR is mergeable.


## Continuation progress — first 5-commit batch

Commits pushed after the previous checkpoint:

- `8e29f6060a2d42b4ae7d219da5b77105941bf1f2` — fix parental password settings newline serialization.
- `0ca8cfa788b9af4b2b74e577798e01a7266d3cc2` — fix null termination in parental password text input.
- `2174d5bebc02da357a886745aa84475553b264f5` — test parental password settings persistence and validation.
- `cbf55a3d3f8a48c7da08a2879cacfaf094d0e188` — test Adult Mode password setup challenge and cancellation.
- This documentation commit records the batch and its validation status.

The source-level transition sequence was rechecked against original `MENUES.C` lines 1354–1435:
- selecting Adult Mode enables lockout immediately if it was previously off;
- selecting Adult Mode while locked and a password exists opens the password challenge;
- selecting Adult Mode while locked but without a password turns lockout off immediately;
- Enter Password stores a new password if no password exists or lockout is off;
- Enter Password with an existing password and active lockout only unlocks on an exact match;
- unlocking restores the saved animated-wall texture IDs, except screen-break frames.

The current module's menu/game action sequence follows those broad transitions. Full content filtering still needs to handle original animated-wall state and any additional content paths. The new tests cover menu state and submitted candidates; game-side correct-vs-incorrect verification still needs a focused seam/test, and the full test executable has not been run.

## Continuation progress — second 7-commit batch: Atomic DMO codec

The following commits implement a separate native Atomic DMO codec and its tests:

- `c6d571d19c79080585d23e6a568ff449d15f8286` — add Atomic DMO stream interface.
- `ad6ef4d4d9910b771a8b76fb0b541f1815107514` — implement Atomic DMO header and input stream codec.
- `5223f9b74f56470d489e17c801f3a3e478b2f272` — expose safe Atomic DMO header validation.
- `dad7287b51cb648c937c2e5d57fae7b67b7702d7` — harden Atomic DMO filenames and stock map parsing.
- `2974c30b1b6d27a5fea50cd5e163dde8b01f11ea` — build Atomic DMO codec in Duke3D module and tests.
- `19014a5a3b883692a6d3e67aaee69b2fc8afd864` — fix DMO filename separator character validation.
- `105316a98253475e4cea48af3ef3ce9db4689eb9` — test Atomic v1.5 DMO header, record batches and round-trip.

New files:
- `src/Games/Duke3D/Gameplay/Duke3DDmoSystem.h`
- `src/Games/Duke3D/Gameplay/Duke3DDmoSystem.cpp`

The codec:
- writes Atomic v1.5 `BYTEVERSION == 116`;
- emits the 675-byte single-player header (including the per-player aim-mode byte);
- serializes the 12-byte Watcom input layout explicitly, including zeroed padding bytes;
- uses `BuildLzwCompression::CompressRecords` / `DecompressRecords` and resets record delta state at each 2,520-record `dfwrite` batch boundary;
- supports only single-player streams and rejects multiplayer/co-op headers;
- bounds file size, frame count, header strings, batch framing, block output sizes and trailing data;
- derives stock episode/level map names from the original volume/level bytes, while keeping custom board filenames separate.

The new regression test writes and reads 2,521 frames to cross the original 2,520-tic flush boundary, checks the native header fields and record data, and rejects version-zero and truncated inputs. The existing supplied `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` have version byte zero and therefore are **not** accepted as Atomic v1.5 test fixtures. Their precise source version/header variant remains unidentified.

**Integration still outstanding:** the current Duke3D Record menu, `duke_demo_record`, `duke_demo_play` and attract sequence still use or omit the old `.D3D` event replay pathway. The newly added `Duke3DDmoSystem` has not yet been wired into the game loop or exposed through commands, and the native codec test has not yet been compiled or run. Do not claim that recording in the game now emits .DMO until that integration is complete.

## Continuation progress — third 8-commit batch: DMO timing and game-input bridge

Commits pushed after the codec milestone:

- `7f375249c385b7fb93a4e092ecf7c217f42d9496` — add 26 Hz DMO time sampler API.
- `c38473a76ac588420fecff9c9549ed6819f2b4c8` — sample Atomic DMO input streams at original 26 Hz.
- `e9bbca799623e67d1bb2002b38a811c55390d9e9` — test 26 Hz DMO sampling and playback clocks.
- `b5d5cc28ce4bc8a79f56829c73a508239543ca66` — add player controller DMO input bridge declarations.
- `80aac3940c3a9aeacc090c708a23a9f373fe6475` — capture and apply Atomic DMO player inputs.
- `5ae71bd0ea053066199bd4066986e7f9e0a8ba6f` — expose DMO weapon selection entry point.
- `e6486cdc1afba88c58ed25d72789a10e77466fa7` — route Atomic DMO weapon selection through weapon system.
- `605231173f154d06047dbea86519cb18e4962814` — add native DMO game lifecycle and attract state declarations.

The DMO system now provides `RecordTimeStep` and `AdvancePlaybackTime`, resampling host updates into 26 Hz records using a fractional tic clock. The test generates one second at 60 Hz and verifies that exactly 26 native DMO tics are recorded and consumed at 60 Hz playback.

The player-controller bridge can capture original action-mask bits (Jump, Crouch, Fire, Run, weapon selection and selected inventory/view actions) and apply DMO world-space movement at 26 tics per second using the engine geometry collision methods. The weapon system exposes a selection request entry point for the DMO weapon-selection nibble.

**Integration is still in progress:** `Duke3DGame.h` now declares the DMO service, helper methods, recording name, fire state, saved playback settings and attract-mode timer. The game initialization/shutdown, Record menu, console commands and fixed-update loop have not yet been connected to these declarations. No local build or test has run, and no CI result is claimed.

## Continuation progress — native DMO game integration and CI findings

### Implementation commits after the 26 Hz/player bridge checkpoint

- c316a8c9b1542f2229f5999ff0db1de023262cb2 — track DMO playback settings and action edges.
- f2778ba3fcee86ba1bc0d886eb14ca80608e36c4 — initialize native DMO system.
- e448c85ce29566c81968c331ac54ea7eabd2dfc4 — start native DMO recording on menu-recording startup.
- 1f80e52e3c4f997b25d874c78ca18e43c3e814ac — add DMO record/playback/attract helpers.
- 165c37572dbb38262fe24d1abb19542a6d6e4405 — add native DMO console commands while preserving D3D commands.
- d060b5c17a3406b4f49367ba931d8c019155759e — flush DMO recording and stop playback on lifecycle transitions.
- 968b4e71eee0e98add0911bdbf73430541f5e3ed — switch Options Record row to native DMO.
- 8a432922b0ec026117ef4171027d28c19191c1cd — integrate DMO playback/record capture into FixedUpdate.
- 887724115d67f7e610a5b5e747fb6c50a6039734 — invoke idle title-screen attract attempts.
- d3894adc728be9fc3b81562d7c763e3116c6d6c7 — add shareware DMO version 27.
- d919994df082988d231c7361d63f27e82d11d418 — support version 27 and 116 in codec.
- 967bfadc039a0ede504d3668399b3ddafe3fe5f0 — allow zero-frame output and select DMO version per edition.
- b714490fb0541d76cb6d2e3d45e5bde79989c8c7 — allow shareware attract lookup.
- b4ef3d7f317b0c864fe89b85d039b08270dcef47 — allow single-player co-op flag values.
- 415f7aa5e07ee228cb6c66e9932c8616522c21f2 — test shareware version-27 DMO and map headers.
- acfbfa8d2d6c918e1673befba5552d54bffecf0b — support two-digit secret map names such as E4L11.MAP.
- 0a2571b37ddcd4fc20a644d12770308cd9b54737 — test two-digit secret-map encoding.
- cd232ada673568611b77c749769c3885ded2c508 — fix DMO stop-command filename reporting.
- f8ca26c36e773df7873f3d8b86e87dc6a07a3850 — include cmath for DMO sampling math.
- f3c68d317cf0027fe36182ec62da766c21498823 — preserve the caller of nested Options menus.
- fb7708002f35213b5bb1519f3adc688bb89a7212 — restore Options/submenu return navigation.
- a4f8c0a92ca813205a69d8d6b6a7e7048eaad68f — keep DMO playback alive on zero-delta engine updates.

Refresh PR #23 for the live head SHA before using this list as the latest revision.

### DMO game integration now present

- The Options Record row writes Demos/menu_recording.DMO; pre-level recording is deferred until the level starts.
- Console commands duke_dmo_record and duke_dmo_play operate on original DMO files under Demos/.
- Existing duke_demo_record and duke_demo_play remain custom D3D regression traces. duke_demo_stop stops either active format.
- Recording captures world-position, angle and horizon deltas plus adapted Atomic action bits, then resamples the samples into 26 Hz tics.
- Playback consumes 26 Hz tics and applies world-space movement through engine collision/clip APIs. Firing, weapon selection and several inventory actions are adapted to current gameplay systems.
- Menu and module lifecycle stop playback and flush active recordings. F12 stops DMO playback.
- The title menu waits 45 seconds of idle time and tries DEMO1.DMO, DEMO2.DMO and DEMO3.DMO from mounted game data. This is the user-requested attract behavior; the consulted v1.5 source itself sets which_demo=0 (automatic demo cycling disabled). Current code plays only version 27 or 116 files. The repository's three supplied version-0 samples are therefore rejected and are not usable attract fixtures.

### DMO interoperability limits

- Codec supports original Atomic/registered BYTEVERSION 116 and VOLUMEONE/shareware BYTEVERSION 27.
- Single-player only. It accepts the co-op setting field but rejects multi-player player counts.
- fvel/svel are recorded and replayed as world-space movement vectors, not local forward/strafe keys.
- The module adapts the original action bits to its current gameplay systems. It does not reproduce original Build physics, weapon timing, actor AI, random state or exact tics.
- The writer uses the existing bounded BuildLzwCompression delta-block service. Round-trip tests exercise 2,521 frames and both versions, but no known-good externally generated version-27/116 demo fixture has yet been decoded.
- The version-zero DEMO1.DMO / DEMO2.DMO / DEMO3.DMO provenance remains unknown.
- Attract playback has a 45-second title idle timeout and tries conventional filenames. It needs validation with a genuine version-27/116 data pack.

### CI validation evidence and fixes

The first workflow run on the DMO-integrated head showed:
- Linux x64 Debug and Release failed compiling Duke3DDmoSystem.cpp: std::isfinite and std::lround were not found because cmath was missing. The include was added in f8ca26c36e773df7873f3d8b86e87dc6a07a3850.
- Windows x64 Debug built and ran tests, but duke3d_gameplay_tests failed at “Escape exits the original Options page without an extra Back row”. Root cause: parentScreen_ was reused for both Options' caller (Main/Pause) and its nested Sounds/Parental Lock submenu. The nested screen overwrote the Options caller, so Escape from Options returned to Options again. A dedicated optionsParentScreen_ now preserves the original caller, and GoBack restores it after returning from Sounds/Parental Lock. Fixes: f3c68d317cf0027fe36182ec62da766c21498823 and fb7708002f35213b5bb1519f3adc688bb89a7212.
- Review also found that zero-delta updates made AdvancePlaybackTime return false and incorrectly stopped DMO playback. a4f8c0a92ca813205a69d8d6b6a7e7048eaad68f stops only when the DMO system has actually reached Idle.

These failures were observed on an earlier head before the fixes above. Post-fix CI must finish on the exact current PR #23 head. No green status is claimed from earlier runs. The Windows log showed the six shareware map smoke tests passing, but the gameplay test had the menu-parent issue described above.

### Remaining DMO/gameplay tasks

- Add native DMO handling for Open bit 29, center-view bit 18, turn-around bit 28, holster bit 19, Quick Kick bit 22 and the other relevant original action bits. Current bridge covers movement, Jump/Crouch/Run/Fire, weapon selection and several inventory bits, but not the full original action mask.
- Open must use the same near-tag flow as regular E input, including exit triggers, CON event hooks and world-object activation.
- Verify recording around pause/menu transitions, weapon fire and short recordings (including zero tics).
- Run native DMO round-trip tests on the actual test executable.
- Add an external v1.5/shareware DMO fixture once a known-good file and version are identified; do not mislabel version-zero files.

## Continuation progress — indexed-image overlay and ANM decoder batch

Commits pushed after the prior DMO action-mask checkpoint:

- `6d2248c98d7dc0caaa3a8798c07d6914ebe8bae3` — add indexed-image overlay payload to engine render commands.
- `a7ac12a5708136f39c16ace79400ec94f09e4082` — expose a default indexed-image draw method on the game view interface.
- `b3ee9c67c6bee1f850391f5e0e2f4c18417a1c33` — implement indexed-image queueing in BuildViewSystem.
- `876452b43f947e143e7fe1d76a6c23b65545e0eb` — render palette-indexed image overlays in OpenGL.
- `1ba197957f128f820c2cdb4b488a4d7f9f37acf7` — indexed-image overlay regression test.
- `de591cde49ad330d61f4fab148f592538613e39e` — initial ANM decoder interface file (created on default branch in error; see repository hygiene note below).
- `736ead4f810370dd451ca367f6a740be31700d5e` — initial ANM decoder implementation file (created on default branch in error; see repository hygiene note below).
- `6be855d704f26f63c68d2df0688874f2706df323` — add ANM decoder interface to the PR branch.
- `9777c82dbb75e627d7f7c2911fbfeb60f2bc9e28` — add bounds-checked ANM decoder implementation to the PR branch.
- `ee4f0982494b269063fb6b6b4b20e8fa886f26db` — include ANM decoder in the engine runtime CMake target.
- `12dba63663a4b373a2175a187bce1a4b48e39eb5` — include ANM decoder in engine tests.
- `ac3a3ba20a8732bf778e0557fdf54e2c5c0daeb1` — align zero-count long operations and frame-count behavior with ANIMLIB.
- `0075fd6e0ed53e600554301e43143d5b2010356c` — synthetic ANM page/palette/RunSkipDump/delta/backwards-seek tests.

The engine now has a new indexed-image overlay API:
- `BuildGameView::DrawIndexedImage` is a default virtual method appended to the interface, keeping existing implementations source-compatible.
- `BuildViewSystem` validates and copies a bounded 8-bit indexed image and 768-byte RGB palette into an overlay command.
- `BuildOpenGLRenderer` uploads an RGBA texture for that command and draws it in the overlay pass.
- Engine tests exercise the new overlay queue.

New decoder files on the PR branch:
- `src/Engine/Resources/BuildAnmAnimation.h`
- `src/Engine/Resources/BuildAnmAnimation.cpp`

The decoder currently:
- validates LPF and ANIM signatures, dimensions, variant, version, pixel type, compression type and palette layout;
- reads the 256 large-page descriptor table and page headers, checks bounds and record coverage, and locates frame records by per-page relative lengths;
- extracts the indexed 320x200 palette (reordering file BGR to output RGB);
- supports the original RunSkipDump short/long dump, run and skip operations, including the legacy zero-count long operations;
- keeps the previous decoded image for forward delta frames and resets/replays when seeking backwards;
- rejects malformed/truncated page records, out-of-range offsets, oversized operations and unsupported animation variants.

Synthetic test builds a two-frame ANM:
- frame 0 is a full-frame long run;
- frame 1 is a one-pixel short dump delta;
- tests palette channel order, exact frame pixels, backwards seeking and truncation rejection.
No original commercial LOGO.ANM file or frame data has been added to the repository.

### Repository hygiene note

The initial calls that created the two ANM files omitted the `branch` parameter, so GitHub placed those temporary commits on the default `main` branch. This was detected immediately. The same file contents were then created on the intended PR branch using commits `6be855d...` and `9777c82...`, and the two accidental files were deleted from main using commits `69725997efa00ef7acbf9a501edcae4fd0ebe167` and `55ad4eb0f5bb0ae3a9af894e2e79629fce431d67`. Main therefore has only the add/delete history and no remaining ANM file additions; the implementation lives on PR #23.

### Validation state

PR #23 is still a draft. A fresh full CI matrix has been started for head `0075fd6e0ed53e600554301e43143d5b2010356c`:
- Linux run `47005497473`
- BSD run `47005497461`
- Windows run `47005497469`
- macOS run `47005497466`
There are duplicate runs for the same head as well. They were queued/pending at checkpoint time; no pass is claimed.

The prior common MSVC compile issue (literal backslash-n in the DMO recording condition) was corrected in `8fe8a99e6729d681108910b982b104970f8303e0`; the later DMO action and ANM commits have not yet completed validation on a green exact-head matrix.

### Remaining ANM and logo integration

The ANM decoder is implemented and synthetic tests are present, but it is not yet connected to the Duke3D title/intro. Next work:
1. Connect the file service to load `LOGO.ANM` only for registered/Atomic editions when present; do not require it in shareware.
2. Add an ANM playback timer that advances at the header frames-per-second value and allows key input to skip.
3. Draw the current indexed frame through `BuildGameView::DrawIndexedImage` and switch to the existing DREALMS/BETASCREEN sequence after completion or skip.
4. Add game-level tests for missing optional LOGO.ANM, supported edition gating, skip behavior and exact frame count/sequence.
5. Validate with a user-provided registered/Atomic data set that contains LOGO.ANM; this repository does not contain the commercial file.
6. Validate the synthetic decoder tests and all CI matrix jobs on the exact current PR head.

The decoder currently implements standard 0xB00 page placement and assumes the offset-table entries are lengths for records in that page. Verify with an actual registered/Atomic LOGO.ANM file, especially if continuation descriptors are encountered. The decoder honors continuation flags and the original record-level continuation size header, but multi-page continuation interoperability has not been confirmed with a genuine file.

## Continuation progress — LOGO.ANM integration and explicit game API 5 update

The following work was added after the indexed-image / ANM decoder checkpoint:

### Registered/Atomic logo playback

- The game module now tries `LOGO.ANM` only for registered/Atomic editions; shareware continues to use its original ART title sequence.
- The loader tries loose files first and then the mounted group file system.
- The decoder supplies indexed frames and palette to the new `BuildGameView::DrawIndexedImage` entry point.
- The animation advances using its declared frames-per-second value. Any key-down or mouse-button-down skips it; completion, decode failure or view failure starts the existing DREALMS/title sequence.
- Title music starts after the ANM completes or is skipped, not underneath the ANM, matching the ordering in the original `GAME.C` startup path.
- A synthetic `LOGO.ANM` fixture is now supported by the Duke3D module smoke test. The registered fixture and an Atomic-edition fixture are separate CTest cases; the existing registered smoke test without an ANM covers the optional missing-file fallback.
- No commercial `LOGO.ANM` binary or frames have been copied into the repository. Real-file visual timing/fade/audio validation is still required.

### Explicit game-module API 5

The indexed-image virtual method extends the game-view vtable, so this is an ABI change. It is now represented as an explicit game API bump rather than silently using API 4:

- `BuildGameApiVersion` is 5.
- `BuildGameManifestData::apiVersion` defaults to the SDK constant.
- All bundled module templates (example template, Duke3D, KenBuild, KenBuild test, SampleGame) declare API 5.
- Duke3D smoke manifests are generated from `BuildGameApiVersion`.
- The runtime version string and `src/ENGINE_GUIDE.md` document API 5.
- Engine manifest tests assert the default version and verify that an API-4 manifest parses as API 4; the module loader's strict compatibility check remains the execution gate and must reject loading an API-4 module into the API-5 host.

This corrects the earlier API-5 mismatch diagnosis: the initial PR #22 attempt changed manifests without bumping the SDK/runtime. This follow-up bumps both sides consistently and must rebuild every bundled game module.

### Additional decoder / smoke test hardening

- ANM source files are limited to 16 MiB.
- Each 64 KiB large-page payload is checked not to cross into the next page.
- The synthetic decoder test now covers a short skip followed by a one-pixel dump in a delta frame as well as full-frame long-run expansion and backwards seeking.
- The registered/Atomic smoke harness writes a synthetic two-frame ANM and exercises the module startup path, while not distributing the real commercial asset.
- The smoke argument parser accepts all supported flags together and rejects incompatible shareware+Atomic selection or shareware+logo fixture combinations.
- The post-logo startup sequence funnels through one `StartTitleIntro` method so the title music and ART/DREALMS intro start at the same point for natural completion, skip and fallback paths.

### Renderer parity remaining

The indexed image overlay is now available for actual cinematic frames, but this does not finish the original Build renderer work:
- Detail remains a rendering-quality approximation.
- Floor shadows remain a functional approximation.
- Screen size changes the viewport, but the original Build status-bar and view-window composition has not been proven pixel-identical.
- Camera roll remains a simple movement-based approximation, not a verified port of the original screen-tilting path.
- No matched captures from the original executable have been recorded for exact pixel comparison.

These renderer differences need a separate source-to-source port against original Build/Duke call sites and screenshots at matched resolution, map, camera, palette and input; do not claim 1:1 renderer parity yet.

### Validation status

All current changes are pushed to the same stacked draft PR #23 branch. The latest branch head and current workflow run IDs should be refreshed from GitHub before any merge/readiness decision. CI must be evaluated on the exact latest head, and no successful matrix result is claimed until all expected Linux, Windows, macOS and BSD jobs complete successfully.

## Native DMO ownership, .D3D removal and parental-lock completion — 2026-12-03 UTC

This section supersedes the earlier continuation notes in this file that say
the DMO codec is game-owned, that `.D3D` should remain as a separate format,
or that registered/Atomic `LOGO.ANM` playback is not integrated.

### Implementation pushed to PR #23

The PR branch now contains these follow-up commits:

- `bab55fb` — remove the invalid `exports_.demos` assignment that failed the
  Windows/Linux/macOS/BSD builds; connect Duke3D to the engine-owned demo service
  through `BuildGameImports::demos`; delete the duplicate game-local DMO codec.
- `d9eabce` — update the player controller to use engine `BuildDmoInput`
  instead of the removed game-local DMO type.
- `3b8eb02`, `51eb925` — centralize parental password setup, validation,
  unlock and replacement in `Duke3DSettings::SubmitParentalPassword`; wire
  the game handler to those transitions; add tests for empty/invalid input,
  first setup, wrong/correct password, re-locking, password changes and
  settings persistence.
- `70230d8`, `2205fe9` — extract wall-picture censoring/restoration into
  `Duke3DParentalLockSystem`; test the three known interactive picture tiles,
  idempotent filtering, unlock restoration and map reset.
- `9a47ee2`, `3a7247b` — remove the old NeoBuild-only `.D3D` input-event
  replay path from Duke3D: remove members, commands, input hooks, fixed-update
  event injection, tests and CMake entries; delete `Duke3DReplaySystem.h/.cpp`.
  Native `.DMO` is now the only demo format.
- `c7fd6b3`, `8a7b8de`, `9c0c2c0` — correct the engine README, DMO/menu/
  options parity notes and source-parity audit to reflect the current code.

The full native codec now lives in `src/Engine/Systems/BuildDemoSystem.*`.
`BuildEngine` initializes and shuts it down with the engine modules; the
service is passed into Duke3D via `BuildGameImports::demos`. The game does not
own its lifecycle. DMO supports single-player version 27 (shareware) and 116
(registered/Atomic v1.5), explicit little-endian header/record serialization,
12-byte input records, 2,520-record batches and bounded LZW block handling.
The old custom replay class and `.D3D` extension are fully removed.

The Record menu and console commands now use native `.DMO`:
`duke_dmo_record <name>`, `duke_dmo_play <name>` and `duke_dmo_stop`.
The title menu attempts DEMO1/2/3.DMO after 45 seconds idle. This is an
intentional animated-menu behavior; the original v1.5 source initializes
`which_demo` to zero and disables automatic attract playback.

### Current verified-by-source state and remaining limits

- Parental password state transitions and wall restoration have dedicated
  regression tests, but the test suite still needs a successful exact-head
  execution before runtime correctness is claimed.
- Native DMO unit tests cover v27/v116, batch-boundary round trips, header/map
  values, tic accumulation and malformed data. The supplied sample DMO files
  have version byte zero and are not known-good v27/v116 fixtures; external
  stock-demo interoperability has not been demonstrated.
- Registered/Atomic LOGO.ANM decoding and indexed playback are integrated.
  Synthetic registered/Atomic smoke fixtures exercise startup; no commercial
  LOGO.ANM asset is in the repository, so real-file timing/palette verification
  remains outstanding.
- Adult Mode filters the three known interactive picture wall tiles and the
  USER.CON sound definitions marked for lockout. It does not censor every
  adult image, animation or scripted effect.
- Detail, floor shadows, screen-size/status-bar composition and camera roll
  remain renderer approximations. There are no matched original-executable
  captures proving pixel identity. Other major gameplay parity gaps in the
  audit (CON compatibility, actors, world effects, physics and multiplayer)
  remain outside what this follow-up has closed.

### Validation

Exact PR head at this checkpoint:
`9c0c2c046a9a9feb5c7c3c1c3f4f4a9c42b0ec79`.

The four exact-head Actions workflows were created and were still pending at
the last status check:

- Linux: run `47019123029`
- Windows: run `47019123102`
- macOS: run `47019123042`
- BSD: run `47019123056`

The earlier all-platform failure on `c1c9af5` was caused by the invalid
`exports_.demos` member assignment; that assignment has been removed. A
second stale-header issue found during review was also fixed. These new runs
must still be inspected on the same exact head. No local compile/CTest result
is claimed: this session could not obtain a local repository checkout because
the environment could not resolve github.com.

PR #23 remains a draft. Do not mark ready or merge until the exact-head matrix
passes, external DMO/ANM validation is reviewed, and the remaining renderer/
gameplay parity scope is either completed or explicitly split into follow-up
work with the user's agreement.

## Game API 6 correction — 2026-12-03 UTC

A final SDK/manifest audit found that the current `BuildGameApiVersion` is 6,
not 5. API 5 added palette-indexed image drawing to `BuildGameView` for
registered/Atomic LOGO.ANM playback. API 6 adds the engine-owned DMO service
pointer to `BuildGameImports`.

All five bundled module templates still declared API 5 even though the runtime
strictly checks the manifest and module ABI against API 6. That would make
modules built from those templates fail to load. These templates have now been
updated to API 6:

- `src/Games/Duke3D/game.json.in`
- `src/Games/KenBuild/game.json.in`
- `src/Games/KenBuild/game-test.json.in`
- `src/Games/SampleGame/game.json.in`
- `src/Examples/GameModuleTemplate/game.json.in`

The Duke3D smoke manifest already uses `BuildGameApiVersion`, and
`BuildGameManifestData::apiVersion` defaults to that same constant. The
`src/ENGINE_GUIDE.md` API description and manifest example now say API 6. This
correction is pushed; all bundled-module builds and smoke tests must be checked
on the exact new PR head before considering the ABI compatibility fix proven.

## CTest follow-up — pause-menu save flow — 2026-12-03 UTC

The API-6-corrected build compiled on the Linux ARM64 Debug, x64 Debug/Release,
x86 Release and ARM64 Release jobs, but the gameplay test binary stopped at a
stale assertion that expected the Pause menu's Save Game row to return
`Action::SaveSlot` immediately. The actual menu correctly opens the Save Game
slot screen first and only emits `SaveSlot` after a slot is selected.

The test now asserts the two-step original menu flow:
1. Press Enter on Pause's second row and expect `Screen::SaveGame` with
   `Action::None`.
2. Press Enter on the first save slot and expect `Action::SaveSlot`.

The menu implementation was not changed. This was a test expectation fix,
not a gameplay behavior change. The next exact-head Linux/Windows/macOS/BSD
workflow matrix must rerun this test and all module smoke tests; no successful
post-fix matrix is claimed yet.
