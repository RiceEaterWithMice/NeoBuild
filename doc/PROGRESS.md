## Duke3D sound definitions and playback — implementation in progress — 2026-12-03

- Branch: `feat/duke3d-sound-effects-parity`
- The repository's earlier parity row overstated the gap in the engine layer:
  `BuildAudio` already decodes PCM WAV and Creative VOC, mixes software voices,
  supports priority-based voice stealing and 3D panning; map MIDI already uses
  the required FluidSynth backend.
- Added legacy sound metadata ingestion from direct `define` records in
  `DEFS.CON` and `definesound` records in `USER.CON`. Numbered sound playback
  and the alias path now preserve pitch ranges, priority, flag bits and signed
  distance adjustment. A custom `DUKE3D.SOUNDS` row can also specify those
  optional fields; explicit manifest metadata wins over inherited legacy data.
- Added shared sound-bank voice management for positional aliases/numbered
  sounds, source ownership, loop and MUSICANDSFX marker handling, player voice gating,
  parental lock, 2D/global-distance flags, underwater pitch changes and dynamic
  panning updates. Positional `xyzsound` calls use the Atomic four-instance
  per-sound cap and owner replacement; direct `sound()` calls use the shared
  mixer limit, and only positioned player-voice calls occupy the single voice
  channel.
- Routed actor pain/death, enemy projectile fire/impact, hitscan impacts,
  projectile explosions and `MUSICANDSFX` map emitters through positioned
  playback. Ambient range loops
  update their panning as their source/listener positions change.
- Added parser and engine integration tests for metadata inheritance/override,
  positional handles, owner replacement, the four-instance positional cap on
  the `MUSICANDSFX` path, separation from direct `sound()` voices, player
  voice/parental/ambience gates, duplicate loops, ambient voice limits and
  priority stealing with a full 32-voice mixer.
- MIDI playback was not replaced: Standard MIDI remains on the engine's
  mandatory FluidSynth service. No SoundFont or original sound asset is added.
- Exact-head CI and real shareware/registered/Atomic runtime validation are
  still pending. This is a substantial source-behavior implementation, not a
  claim of complete audio parity; full CON-driven trigger coverage and matched
  original-executable audio captures remain open.
- See [DUKE3D_SOUND_EFFECTS.md](DUKE3D_SOUND_EFFECTS.md) for the format,
  behavior, flags, tests and remaining gaps.

# Development progress and current handoff

## Duke3D sound effects and voice management — 2026-12-03

- The sound bank scopes the original eight-effects-voice mixer budget to the Duke3D module lifetime and restores the engine's previous limit on shutdown. Regression checks cover both the applied value and restoration.
- Sprite-owned positional voices now share a central per-frame pan update, matching the original `pan3dsound()` pass. A moving source updates its pan/distance; sources that leave valid world space or exceed the audible range are stopped. `StopNumberedFromOwner()` implements the `stopenvsound()` source-specific stop operation.

- PR #43 is implementing the sound-definition and voice-management layer using the engine-owned PCM/VOC/WAV mixer and the existing FluidSynth MIDI backend. The parity audit remains **Partial** until original-game sound captures have been compared.
- The sound bank joins `DEFS.CON` sound numbers to `USER.CON` sample paths and metadata, and tracks active sound handles, owners, pitch, priority, loop, player-voice, parental-lock and global-distance flags. Sound number 0–449 is the valid numbered sample range.
- `MUSICANDSFX` no longer uses a fabricated proximity/radius loop or eight-second random timer. It now holds per-marker activation state and reproduces the original `T1` / `lotag` / `hitag` start/stop sequence when the associated sector is successfully activated by world tag interaction.
- World tag activation routes through `Duke3DWorldSimulation` to the map-event system. The map-event system resolves sectors from matching sector, wall and sprite tags, then updates the markers in those sectors.
- Added regression coverage for the marker's first lotag sound, the alternate hitag sound on the next activation, and the correct stop of the previous loop or alternate voice. Existing sound tests cover metadata, per-sound voice limits, ownership, direct-vs-positional calls, ambience settings and priority stealing.
- Remaining audio validation: capture matched sound events in shareware 1.1, registered 1.3D and Atomic 1.5; verify every marker pattern and `callsound()` edge case; compare actual output, source panning, mixer attenuation and pitch-table quantization. The cents unit matches MultiVoc pitch data (100 units per semitone), but exact sample/mix parity is not yet demonstrated.

## PR #42 video showcase CI syntax regression — 2026-12-03

- PR: https://github.com/RiceEaterWithMice/NeoBuild/pull/42
- The first focused showcase workflow run failed in the synthetic-video validation step before analysis started.
- The Python log identified a literal escaped newline (`\\n`) in the final `analyze(...)` call in `.github/scripts/analyze_video.py`, producing `SyntaxError: unexpected character after line continuation character`.
- Replaced the literal escape with a real source line break. This is a syntax-only correction; showcase generation and analysis behavior are unchanged.
- The corrected exact-head CI run must confirm Python compilation, synthetic replay/storyboard generation, and the real intro recording showcase before this workflow change is considered complete.

Last updated: 2026-12-03

## Video evidence showcase workflow

- Added `.github/workflows/analyze-video-evidence.yml` and `.github/scripts/analyze_video.py` to turn runtime recordings into a reviewer-friendly visual exhibit.
- The primary deliverables are an annotated, downscaled replay (`sequence_preview.mp4`) and a timestamped chronological storyboard (`sequence_storyboard.jpg`).
- The Atomic intro showcase is explicitly labeled **Nuke logo -> 3D Realms -> title card intro**. The dense storyboard makes the progression and the exact handoff frames easy to inspect.
- FFprobe metadata, scene-change captures, luminance/color measurements and audio-level timelines remain available as supporting evidence, but are secondary to the visual sequence.
- GitHub Actions validates the full showcase pipeline against synthetic video/audio, automatically handles added/modified videos under `screenshots/`, and runs the existing `screenshots/intro anm.mp4` showcase whenever the analyzer/workflow itself changes.
- The workflow is not yet a validation of the actual Atomic `LOGO.ANM` output; it packages and presents the supplied runtime recording for review.
- See [VIDEO_ANALYSIS_WORKFLOW.md](VIDEO_ANALYSIS_WORKFLOW.md) for use and output details.

## PR #41 CI regression triage — 2026-12-03

- PR: https://github.com/RiceEaterWithMice/NeoBuild/pull/41
- Failing exact-head run set for `64c8c25e37d1e4dae249a2d236b1077a051affa6` showed the same `TestAnmAnimation` assertion failure across Linux, macOS, Windows and FreeBSD.
- The failing assertion incorrectly expected a synthetic final loop-delta record to restore every pixel to the first frame. The fixture's loop delta only skips pixel 0 and rewrites pixel 1; unchanged pixels modified by the previous delta must remain unchanged. The engine player correctly excludes this final record from displayed playback frames.
- Corrected the test to assert the actual partial-delta result and documented the loop-delta coverage. No decoder or playback behavior was weakened or changed.
- The corrective commit fixed the incorrect loop-delta assertion. Its macOS matrix completed successfully; Windows then exposed a separate `duke3d_module_smoke` segmentation fault on all Windows architectures.
- Source review points to excessive nested stack use in that test: both its fixture writer and application held large BuildEngine objects on the stack, while BuildWorld carries large fixed lookup tables and BuildAnmPlayer had added a 64-KiB inline work buffer. The fix below removes that extra inline storage and heap-allocates the fixture engine/application. This is a source-layout diagnosis; the new Windows matrix is the verification gate.



## PR #41 Windows smoke-test stack footprint — 2026-12-03

- Moved the ANM decoder's 64-KiB image work buffer out of the inline BuildAnmAnimation object. It is now allocated after successful input validation, reducing the permanent size of every BuildAnmPlayer and BuildEngine instance.
- Changed the Duke3D module smoke fixture to heap-allocate the temporary BuildEngine and BuildApplication. The test no longer nests two large engine objects on the Windows test thread's stack.
- This change preserves ANM decoding behavior and all existing bounds checks. The new full Windows/Linux/macOS/BSD CI matrix must verify the fix before PR #41 can be merged.

## Current Duke3D handoff — 2026-12-03

**Start with [DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md](DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md).** It is the authoritative priority order and contains a ready-to-execute task card for the next coding agent. The older sections below preserve chronological implementation history; branch, PR and CI statements inside those historical entries may have been superseded.

- PR #23, the engine-owned DMO / `.D3D` removal / parental-lock follow-up, was merged on 2026-12-03. Merge commit: `63d44f646842f8d971a149bff1f09fc284c449cb`.
- PR #23 did not make Duke3D 1:1. The CON runtime is still a NeoBuild-specific approximation; player physics, world interactions, actors, renderer, HUD, audio, original saves and multiplayer still have significant parity gaps.
- Player physics Parts 1A–1E are now implemented and merged into `main` through PRs #32, #33, #34, #37 and #38. The dependency order was #34 → #37 → #38; all three later PRs are closed as merged. The implementation covers horizontal momentum, normal vertical movement/jump/fall, collision and traversal, and fall/death reactions. The remaining limits are summarized in `DUKE3D_PLAYER_PHYSICS_2026-12-03.md`; do not describe the player or Build physics as 1:1.
- The merged physics baseline includes Atomic lotag-2 swimming, scuba/oxygen/drowning cadence, the 11-tic jetpack ramp, original crouch displacement, source-timed fall damage/quick-kill, hostile floor-sprite knockback, dead-player movement lock and respawn cleanup. Save format version 9 reads NeoBuild versions 7 and 8; it is not the original Duke3D save format. The work log records regression coverage and known gaps.
- The shareware 1.0/1.1 DMO decoder remains unresolved and is deferred while the requested player-physics slices are implemented. The supplied `DEMO1.DMO`, `DEMO2.DMO` and `DEMO3.DMO` use an early 9-byte header; offset 4 is the episode index, not a version byte. Do not claim those files are supported.
- The recommended dependency order is: parity harness → DMO/resource/edition compatibility → original CON parser/runtime → player/world/weapon/actor simulation → Build renderer parity → HUD/menu/audio completion → save/load and multiplayer → edition-wide acceptance.
- Renderer reference capture/test work can proceed alongside CON/gameplay work after the canonical test scenes and world-state interfaces are stable.
- Do not copy original Duke3D source, CON scripts or game assets into the module. This repository's source consultation is not clean-room development; preserve the licensing disclosure and do not overstate dual-licensing rights.

See `DUKE3D_PARITY_AUDIT.md` for the subsystem gap matrix and `DUKE3D_DEMO_PARITY_2026-12-02.md` for engine codec details plus the corrected legacy-format gap.


## Duke3D edition-aware parity follow-up — 2026-12-02

PR #17 compares the v1.5 Atomic Edition source reference with the separate
shareware v1.1 GRP. The original main menu has six entries in both editions;
the fourth item is Help for registered/Atomic and How to Order for shareware.
The module now detects edition markers or accepts a `DUKE3D.EDITION` override,
and validates/draws shareware-only background and How to Order tiles only in
shareware mode. Synthetic smoke coverage includes both explicit registered
and shareware configurations, and gameplay tests cover both menu paths.

The screenshot and source parity checklist is in
[`DUKE3D_PARITY_AUDIT.md`](DUKE3D_PARITY_AUDIT.md). The audit parses the
4,020,909-byte source ZIP (426 entries) and verifies archive CRC32 identity
against 12 key source/licensing files. It records menu, credits, Help, options,
intro and gameplay discrepancies plus major remaining gaps in CON
compatibility, actor/player behavior, HUD, renderer, audio, Atomic ANM
playback, save/demo compatibility and multiplayer. No 1:1 parity claim is made.
Original game assets remain separate; the licensing boundary is documented in
`src/Games/Duke3D/LICENSING.md`.

## Current repository state

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Main branch SHA observed during the archive task: 7aafcbfcd8c988b396557eff090242149f019c0a
- Main branch SHA observed during the 2026-12-01 gameplay follow-up: 627c0934d955da0886535989f3572b471e33929a
- Follow-up branch: fix/duke3d-runtime-rendering
- PR #5 — merged: https://github.com/RiceEaterWithMice/NeoBuild/pull/5
- PR #6 — open, not merged: https://github.com/RiceEaterWithMice/NeoBuild/pull/6
- PR #6 branch: fix/duke3d-renderer-textures-and-sky
- PR #6 head SHA: ea25f088a65aaa3e285d41cb87f2439d68846331

The documentation archive itself is being added through a separate docs-only branch and PR so the renderer-fix PR remains focused.

## Completed work: PR #5

PR #5 merged the Duke3D menu/gameplay work. Main areas changed:

### Host input and window behavior
- Escape handling forwards the key to the current game module rather than forcing a host shutdown.
- SDL relative mouse capture is available to game views.
- Mouse capture is released in menus, when the console/overlay takes control, and on focus loss.
- Focus gained/lost is represented in the input event model and forwarded to the game/ImGui.
- Duke3D clears held movement/fire keys on focus loss so input does not stick after alt-tab.
- Grave/tilde console key handling was improved.
- Desktop ImGui developer overlay support is enabled when supported by the configuration.

### Duke3D menu and game flow
- Main menu, pause menu, episode selection, skill selection, save/load slots, options, help, credits, and safe quit confirmation.
- Quit confirmation defaults to No.
- The first map is deferred until New Game or loading a save.
- Returning to the main menu clears active map state.

### HUD and tile mapping
- The HUD moved from a placeholder toward a tile-backed implementation using ART identifiers.
- Status bar, readouts, health/ammo/inventory boxes, inventory and weapon visuals, keycards, and crosshair have initial mapping.
- Common enemy/boss mappings were added, including shark, recon, tank, and rotating gun.
- Pickup definitions were corrected for health, armor, consumables, ammo, inventory, and color-coded access cards.
- Original ART files are not included in the repository/package.

### Tests and documentation
- Menu, Help, quit confirmation, focus/input, pickup, ammo, and map behavior tests were added or updated.
- An RPG ammo assertion was changed to reflect the new default rocket-ammo balance after pickup initialization.
- Duke3D README, data README, port status, and licensing notes were updated.

### PR #5 verification and handoff
- All Windows x86/x64 Debug/Release CI configurations passed.
- The source packaging step succeeded in the x64 Release job.
- A 35 MB source ZIP, Duke3DX-PR5-source.zip, was delivered in the earlier conversation and passed ZIP integrity testing.
- PR #5 was merged on 2026-12-01. GitHub reported merge commit 0fc1f40871fd3fee26b77449f681cd54822d22a2.

## Completed work: PR #6 rendering fixes

PR #6 was created after inspecting the repository's newly added screenshots.

### Files changed

- src/Engine/Renderer/BuildOpenGLRenderer.cpp
- src/Games/Duke3D/Duke3DGame.cpp

### Fix 1 — wall UV coordinates

Before:
- DrawWallSpan computed texture coordinates such as u0, u1, vTop1, and vBottom1 in normalized texture-coordinate units.
- The final glTexCoord2d calls divided those already normalized values by tile width and height again.

After:
- The final calls submit the computed normalized values directly.

Expected effect:
- Remove the excessive compression of wall texture sampling and the severe streaked appearance visible in the screenshots.

### Fix 2 — floor and ceiling UV coordinates

Before:
- Surface UVs used point.x / 16.0 and point.y / 16.0, plus panning.
- Those values were not normalized using the loaded tile's actual dimensions.

After:
- DrawSectorSurface obtains the animated tile and its width/height.
- It calculates U and V scales as 1 / (16 * tileWidth) and 1 / (16 * tileHeight).
- The normalized values are used both in the GLU tessellation path and the fallback ear-clipping path.

Expected effect:
- Correct the floor and ceiling texture scale for non-square ART tiles as well as common square tiles.

### Fix 3 — Duke3D parallax sky

Before:
- The game set parallaxTileBits = 8, corresponding to 256 sky slots.
- The world offsets were left at zero, so the special sky backdrops did not get their original segment offsets.

After:
- The Duke3D map setup clears sky offsets and sets parallaxTileBits = 3 for eight slots.
- It identifies known backdrop tile IDs and sets the corresponding offsets and vertical scale:
  - 78 — CLOUDYOCEAN, vertical scale 65536;
  - 80 — MOONSKY1, offsets for the moon/landscape panels;
  - 84 — BIGORBIT1, offsets for the orbital panels;
  - 89 — LA, offsets for the city sky and vertical scale 17408 (16384 + 1024).
- Default sky scale is 32768, matching the default backdrop setup behavior recorded from Duke3D source.
- Sky sector selection now falls back when the camera's own sector has no parallax surface.

The tile IDs and offset layouts were checked against the available Duke3D source references during the session.

### PR #6 commits

- f0143bba5bdbe3dc0525f186aca960a8263427fe
- 230ca5a46acd24854443079067bf978da94f0b26
- ea25f088a65aaa3e285d41cb87f2439d68846331

### PR #6 automated validation

Pull-request run:
https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46753238353

All four build-and-test jobs passed:
- Windows x64 Debug — pass;
- Windows x64 Release — pass;
- Windows x86 Debug — pass;
- Windows x86 Release — pass.

Push run:
https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46753168257

The final successful head for the two runs was:
ea25f088a65aaa3e285d41cb87f2439d68846331.

Automated checks do not prove the screenshots look correct in a real Duke3D session.

## Rendering work still required

### Immediate runtime validation

Run the updated build with the user's original Duke3D data files, then capture the same views as the committed screenshots. Check:
- wall texture scale, direction, panning and repeat;
- floor and ceiling texture scale, orientation and panning;
- sky segmentation and panel order for levels using the Moon, Big Orbit, LA, and Cloudy Ocean skies;
- wall joins and raised platform edges;
- sprites, including their size, alignment, centering, transparency and depth;
- masked walls, windows, grates and forcefields;
- sector portal clipping when looking through doorways and between adjacent sectors.

### Geometry and renderer parity

The map parser was inspected and no record-layout/coordinate bug was confirmed, but these remain potential renderer causes:
- sector polygon triangulation and contour handling;
- nested holes and multiple contours, especially where GLU is unavailable;
- sector surface orientation flags (relative alignment, rotation, flipping and slope-related flags);
- floor/ceiling slope behavior and mapping origin;
- upper/lower/masked wall band heights at portal joins;
- portal visibility intervals and scissor rectangles;
- sprite alignment and vertical anchoring;
- camera transform and coordinate handedness;
- compatibility differences from the original BUILD VSP/most-buffer/wall-bunch drawing algorithm.

The current renderer is an approximation built around OpenGL geometry, portal scissoring, wall bands, and a separate masked-wall/sprite pass. It is not a bit-exact port of the original BUILD renderer.

## Current test limitations

- No live game run against the user's original GRP/ART files was performed during this source investigation.
- CI validates Windows compilation and automated tests, not visual fidelity.
- The repository does not yet have captured before/after runtime screenshots proving the fixes.
- Do not call the renderer or Duke3D implementation fully compatible based only on CI.

## Recommended next steps

1. Pull and build PR #6 or its branch.
2. Run representative maps with the original GRP/ART assets.
3. Capture the same scene positions and viewpoints as the four screenshots already in screenshots/.
4. Compare wall, floor, ceiling, sky, portal, and sprite rendering separately.
5. Report remaining discrepancies with screenshots and map names.
6. Add regression fixtures/tests for any deterministic geometry or UV issue found.
7. Update this progress document and the rendering investigation with actual runtime evidence.


## Session archive delivery

The conversation, project memory, development progress, and rendering investigation were archived in five Markdown files under doc/.

- Documentation branch: docs/session-archive-and-project-memory
- Documentation commit: 5be176ad16dff0efbf42279d510b94d8d6626b68
- Documentation PR: https://github.com/RiceEaterWithMice/NeoBuild/pull/7
- PR #7 was open and not merged at the time of this update.
- The archive is a reconstruction from available session content and saved context, not a verbatim export of unavailable historical messages.


## Gameplay screenshot follow-up — fix/duke3d-runtime-rendering

The latest screenshot directory was rechecked on 2026-12-01. The gameplay captures consistently show 4.0 FPS / 250 ms per frame, while the main menu, options, and help captures show approximately 48–50 FPS. That makes the in-game scene path the clear performance target.

### Source-backed changes on the follow-up branch

- **Portal visibility allocations:** the old scan destroyed and recreated every sector's per-column storage on every frame. The new scan keeps sector/column vectors and scissor-list capacity, clearing their contents without discarding capacity.
- **Portal interval merging:** the old AddInterval copied, appended, sorted, and rebuilt a vector for every screen-column interval insertion. It now inserts/merges into the existing sorted intervals directly and reports whether visible coverage changed.
- **Scissor generation:** replaced the per-column std::map/std::set construction with a sorted two-list merge, reusing the active/next vectors.
- **Sky batches:** the old parallax path opened and closed an OpenGL immediate-mode batch for every screen column. Adjacent columns using the same sky tile are now submitted in one batch.
- **Wall/surface UVs:** brought forward the outstanding PR #6 fixes for double-divided wall UVs, tile-dimension-aware floor/ceiling UVs, eight parallax slots, backdrop offsets, and visible parallax-sector selection.
- **Camera look:** removed the world-X pitch rotation that was applied after yaw and replaced it with an off-axis projection frustum whose horizon follows BuildCamera::horizon. This keeps the horizon shift aligned with the portal visibility and sky projection calculations.
- **HUD assets:** the temporary text-only readout substitute was removed. Required menu/HUD ART tiles are preflighted, and missing artwork is now a fatal error rather than silently omitted.
- **Music integration:** the game already ran its fixed-update systems after starting a map; Duke3DGameFlow::Reset sets the state to Playing. The sound bank now requires DUKE3D.SOUNDS and DUKE3D.MUSIC, loads every declared WAV/MIDI asset, checks required sound aliases, and starts, pauses, resumes, and stops map tracks with the game flow. See DUKE3D_MUSIC.md.

### Validation status and limitations

- Source changes from fix/duke3d-runtime-rendering were merged into main via PR #8 on 2026-12-02. The validated PR head was 97ab83746c2847b40e5cae6d904f54579a621b7e; the squash merge is 8db7eba3edb878c9ad3116122c00c13c9eca1b0b.
- The branch has not been built or run against the user's original GRP/ART/MIDI files in this session. No new FPS number or visual improvement is claimed.
- The screenshots do not identify which MIDI file belongs to each map, so no soundtrack mapping was guessed. The new manifest mechanism needs the user's actual MIDI paths.
- The renderer still is not a complete reproduction of the original BUILD renderer. Sprite projection, slope/rotation/relative-alignment UV rules, portal clipping edge cases, and full ART HUD tile mapping still need runtime comparison.
- PR #6 remains a separate open PR, but its source-level UV/sky corrections were carried into the follow-up and are now present on main through PR #8. PR #6 itself has not been merged.


## Strict Duke3D asset policy follow-up

This section records the initial PR #8 policy. The later shareware compatibility
follow-up below supersedes the manifest and weapon-view requirements for the
original shareware edition while keeping explicitly configured manifests strict.

The Duke3D module no longer treats required game artwork or audio as optional:

- Startup now fails when TABLES.DAT, PALETTE.DAT, LOOKUP.DAT, TILES000.ART, DUKE3D.SOUNDS, or DUKE3D.MUSIC is missing or invalid.
- Every WAV declared by DUKE3D.SOUNDS is loaded at startup. Required actor/player/weapon sound aliases must all exist.
- Every MIDI path declared by DUKE3D.MUSIC is checked at startup. The selected map must also have a music entry; a missing entry or invalid MIDI is fatal.
- Menu and HUD tiles, weapon idle/fire tiles, and configured projectile/impact tiles are checked before play.
- Every ART texture referenced by a loaded map's sectors, walls and sprites is validated before gameplay systems start.
- Missing assets produce an error and stop the module/map rather than silently skipping a draw, using a generic sound, substituting a default palette, or showing text in place of the HUD.
- The GRP file itself remains an optional container because loose files are an explicitly supported way to supply the same required assets.
- Optional gameplay configuration files (actor/pickup/episode/world/script definitions) remain optional. They are not fallback artwork or audio assets; built-in gameplay rules remain the documented starting data for those systems.

The Duke3D content checker is now strict by default. It checks standard palette/table files, audio manifest presence, map texture references, and the module's built-in menu/HUD/weapon ART tile references. The runtime still validates the sound and MIDI contents themselves.


## CI regression triage — 2026-12-01

The strict-asset follow-up exposed a weapon visual initialization regression in PR #8. The detailed investigation, exact failing assertions, corrective change, and validation checklist are recorded in [CI_INVESTIGATION.md](CI_INVESTIGATION.md).

- The Windows Debug jobs built successfully but failed in `duke3d_gameplay_tests` at `idle weapon tile is selected from configuration`.
- `Duke3DWeaponSystem::Initialize` declared the built-in idle/fire ART tile arrays but did not copy them into `visuals_`, and it did not call `LoadVisualDefinitions()`. The runtime therefore kept the default `-1` values and ignored the optional `DUKE3D.WEAPONS` override file.
- Initialization now populates the built-in tile mappings, applies the configuration overrides, and only then validates the resulting tile/sound references.
- The Windows CI matrix now uses `fail-fast: false` so an early failing configuration does not cancel the other architecture/configuration jobs. This improves diagnosis; it does not weaken any test or validation.
- PR #8 was merged into `main` on 2026-12-02 after all four Windows x86/x64 Debug/Release jobs passed on the same head commit. See the final CI results and squash merge SHA below.


## PR #8 completion — 2026-12-02

PR [#8 — Make Duke3D required assets fail fast](https://github.com/RiceEaterWithMice/NeoBuild/pull/8) is merged into `main`.

- Feature branch head validated: `97ab83746c2847b40e5cae6d904f54579a621b7e`.
- Merge strategy: squash.
- Merge commit: `8db7eba3edb878c9ad3116122c00c13c9eca1b0b`.
- Passing PR CI: [run 46779881933](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46779881933).
- Passing push CI: [run 46779874148](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46779874148).
- Windows x86 Debug, x86 Release, x64 Debug and x64 Release all passed configure, build and CTest.
- Windows x64 Release source packaging and artifact upload passed.
- The CI regression was fixed by seeding built-in weapon idle/fire tile IDs and then applying `DUKE3D.WEAPONS` definitions in `Duke3DWeaponSystem::Initialize`.
- CI now has `fail-fast: false` for the Windows matrix, ensuring all configurations report their own outcomes.
- Detailed evidence and the failure-to-fix trace are in [CI_INVESTIGATION.md](CI_INVESTIGATION.md).

No original commercial game data was included in CI, and no in-game visual/performance validation against original GRP/ART/MIDI assets is claimed. Those checks remain a separate runtime-validation task.


## Duke3D ART animation false positive — 2026-12-01

The startup failure `ART tile 4894 animation references missing or invalid frame 4895` was caused by an over-strict assumption in the ART animation validator, not by an incomplete asset installation.

- Original Duke3D tile 4894 is the weather-channel storm icon in `E4L1.MAP`.
- Its original ART metadata intentionally alternates between tile 4894 and nonexistent tile 4895 so the icon blinks.
- Duke3D startup now permits this exact pair only. All other missing/out-of-range animation frames remain fatal.
- The generic ART animation resolver now returns the selected frame index even when that frame has no pixel payload. Existing renderer tile-binding checks skip the absent frame, so the icon actually blinks rather than remaining permanently visible.
- The engine animation test covers resolution of an empty frame index, and the Duke3D module smoke fixture now reproduces the 4894/4895 pair.
- Evidence/reference: [Duke3D InfoSuite — special textures, tile 4894](https://infosuite.duke4.net/index.php?page=references_special_textures).
- Technical notes: [DUKE3D_ART_ANIMATIONS.md](DUKE3D_ART_ANIMATIONS.md).


- The first regression-test CI run identified one stale engine assertion expecting an empty animation frame to freeze on its source tile. The assertion was corrected to expect the empty frame ID, and all four Windows configurations subsequently passed (see the PR #9 completion section below).


## PR #9 completion — 2026-12-02

PR [#9 — Handle Duke3D's intentional empty ART animation frame](https://github.com/RiceEaterWithMice/NeoBuild/pull/9) is merged into `main`.

- Validated PR head: `94491ea9fa9603521efba02a3faf7faa992d1524`.
- Squash merge commit: `059a6faf43c382e45fe7e7b852f2b508d1449564`.
- Passing PR CI: [run 46784177508](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46784177508).
- Passing push CI: [run 46784171648](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46784171648).
- Windows x86 Debug, x86 Release, x64 Debug and x64 Release all passed configure, build and CTest.
- Windows x64 Release source packaging and upload passed.
- The original Duke3D tile 4894 -> nonexistent tile 4895 storm-icon animation is now explicitly documented and handled.
- Every other missing, invalid or out-of-range ART animation frame remains fatal.
- Full details: [CI_INVESTIGATION.md](CI_INVESTIGATION.md) and [DUKE3D_ART_ANIMATIONS.md](DUKE3D_ART_ANIMATIONS.md).

CI used synthetic fixtures and did not run against a user's original game-data installation or validate visual fidelity in a live session.


## Shareware data compatibility follow-up — 2026-12-02

- The Plutonium Pak menu badge (tile 2503) is optional; the base Duke logo remains required.
- Default weapon-view pairs are validated against actual decoded tile pixels. Missing pairs disable the affected weapon presentation instead of aborting the entire module. User-supplied `DUKE3D.WEAPONS` entries still fail on missing explicitly configured frames.
- `Duke3DSoundBank` can discover the core legacy sound aliases from `USER.CON` `definesound` lines and load their VOC files when `DUKE3D.SOUNDS` is absent.
- With no `DUKE3D.MUSIC`, the module recognizes the official shareware assignments for E1L1–E1L6. An explicit manifest remains strict; unknown maps are allowed to run silently when no track is configured.
- `duke3d_content_check` now checks decoded image width, height and pixel count. It also reports missing optional weapon visuals without treating them as fatal.
- Validation against the committed shareware GRP: `duke3d_content_check` passes for E1L1–E1L6; the real host loads `Duke3DGame.so`; and the integration test starts all six maps through `BuildGameModule`, initializes gameplay systems, and exercises the VOC/MIDI fallback path. The six maps contain 317/278/478/557/479/339 sectors respectively, with no missing referenced ART images.
- The content checker now tests decoded width, height and pixel count rather than relying only on ART metadata. The Plutonium badge is optional; unavailable default weapon-view frames are disabled individually, and weapon cycling skips those slots.
- Final Linux headless validation: all 7/7 CTest tests passed, including the new real-data shareware module integration test. `BuildEngine --headless --frames 4` also loaded the actual game DLL.
- This headless test does not validate OpenGL image quality, live audio output through a device, or frame-rate performance.


## PR #10 completion — 2026-12-02

PR [#10 — Add Duke3D shareware edition compatibility](https://github.com/RiceEaterWithMice/NeoBuild/pull/10) is merged into `main`.

- Branch: `fix/duke3d-shareware-compatibility`.
- Validated head: `420ba842cc0ef6b85c62524c93141d9e40d1d603`.
- Merge commit: `fe787fc3bd7480737a37071384401b77cb01dd4f`.
- Linux headless validation passed 7/7 CTest tests.
- The real shareware GRP was mounted and E1L1–E1L6 were exercised through the actual game module.
- The test is headless and does not validate OpenGL visuals, live audio-device output or performance.

The compatibility work makes tile 2503 optional; disables unavailable stock weapon ART presentations individually; discovers legacy VOC sound definitions from `USER.CON`; supplies the known Episode 1 shareware MIDI fallback when `DUKE3D.MUSIC` is absent; and validates decoded ART pixel dimensions. Explicit manifests and invalid explicit weapon overrides remain strict.

Full evidence: [SHAREWARE-TEST-REPORT.md](../SHAREWARE-TEST-REPORT.md).

## PR #11 — edition-specific weapon audio (open; CI failing)

PR [#11 — Fix Duke3D weapon audio across game editions](https://github.com/RiceEaterWithMice/NeoBuild/pull/11) is open on branch `fix/duke3d-edition-weapon-audio`.

- Current head: `d02879c6f824ab95b343f3515258b8df15f77709`.
- Commits: `f8cb2c12d0b397f9db4604c08fbe0d45081d214b`, `d02879c6f824ab95b343f3515258b8df15f77709`.
- CI run: [46800097691](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46800097691).
- Windows x86 Debug/Release and x64 Debug/Release all configured and built, but all four failed at CTest.
- The new manifest-based module smoke test passed.
- The new legacy `USER.CON` module smoke test passed.
- The real-data `duke3d_shareware_module_smoke` failed at E1L1 with `BuildEngine initialization failed for E1L1.MAP`.
- The CI log does not identify the underlying cause. Since `ctest --stop-on-failure` is enabled, later tests and packaging did not run.

The branch must remain unmerged. The next task is to expose the underlying E1L1 initialization error, reproduce it, fix the actual cause without weakening the real-data integration test, and rerun all four Windows jobs on the new head.

See [DUKE3D_SESSION_HANDOFF_2026-12-02.md](DUKE3D_SESSION_HANDOFF_2026-12-02.md) for source findings, PR file list, exact behavior and next actions.

## User-requested PR merge guideline — 2026-12-02

The user requested that PRs be merged automatically once GitHub CI is green. For future work, after every expected Windows x86/x64 Debug/Release job and all other required checks have completed successfully on the exact latest PR head, verify the PR is open, non-draft, mergeable and free of blocking review changes, then squash-merge immediately without asking for a second confirmation. Use the verified head SHA as a merge precondition and record the resulting merge commit.

Pending, failed, cancelled, skipped, missing or stale checks are not green. If CI fails, fix and push, then restart validation. The observed `main` branch was unprotected and had no required status-check contexts, so all workflow jobs must be inspected manually before using the merge operation.

## Duke3D spawn filtering and map events — 2026-12-02

- PR #11 (edition-specific weapon audio) is merged; merge commit `876c632f23097815edb72b07872b0e30fc0c97f5`. The "open; CI failing" section above is historical.
- PR #13 (single-player spawn filtering) merged by squash after all four Windows jobs passed on head `36de1defa779475c30c8ba911876db0fd920bbd4`; merge commit `b8b97e673f38b686a87c23049443cc5207a21a23`.
  - Player-start sprites (tile 1405), palette-marked multiplayer-only pickups and sound/respawn markers are removed in single player.
  - Enemies whose lotag exceeds the selected skill are not spawned.
- Branch `feat/duke3d-map-events` adds:
  - Numbered legacy sounds in `Duke3DSoundBank` (DEFS.CON numbers plus USER.CON `definesound`), loaded on first use.
  - `Duke3DMapEventSystem`: ambient sound markers (range loops, sector random sounds, reverb zones) and the Episode 1 crashing vehicle (tile 2491) with explosions and screen shake.
- Not done yet: sector effectors (SE tiles) and the other map-triggered sequences; the "Damn those alien bastards" voice line was not found in the shipped CON data, shareware sound list or original source, so it is not implemented.
- Known limits: ambient random-sound interval is approximate; the crash is not saved (a restored save skips it); audio and visuals were not checked on a real device.

## Cross-platform ARM support — implementation branch

Branch: `platform/arm-cross-platform-ci` (created from main SHA `d1397d4659d9969d4d1fdbf093586b877d9fd339`).

The implementation adds:
- Windows x86/x64 Debug and Release CI, Windows ARM32 Debug/Release compile jobs using VS 2022 v143, and native Windows ARM64 Debug/Release build/test jobs.
- Linux x86_64 and ARM64 Debug/Release native CI, plus ARM32 hard-float cross-compilation and CTest execution through QEMU.
- macOS Intel x86_64 and Apple-silicon ARM64 native build/test jobs.
- FreeBSD x86_64/ARM64 and OpenBSD/NetBSD ARM64 headless VM build/test jobs.
- CMake presets and a Linux ARM32 toolchain file.
- Compile-target OS/CPU identification in BuildPlatform, a platform diagnostic console command, and a target-architecture test.
- macOS `@loader_path` RPATH handling instead of using the ELF `$ORIGIN` token for Mach-O binaries.

Important boundaries:
- macOS ARM32 is not a supported macOS target.
- Windows ARM32 jobs compile only; they do not execute the produced binaries.
- Linux ARM32 tests run through QEMU user-mode emulation.
- BSD ARM64 tests use QEMU-backed VMs and disable SDL2/OpenGL for a headless system-port check.
- ARM Windows jobs are headless because the bundled SDL2 import libraries currently cover only x86/x64.

The changes have been authored and pushed to the feature branch, but no platform CI result is recorded here yet. Do not merge until every job for the final PR head passes and the results have been checked on that exact SHA.


## Linux 32-bit x86 coverage added to platform PR #15

The first draft of the platform matrix omitted Linux i686 even though Windows x86 and Linux x86_64 were included. PR #15 now adds:
- `linux-x86-debug` and `linux-x86-release` CMake presets.
- GNU `i686-linux-gnu` cross compilation and QEMU `qemu-i386` test execution.
- A headless 32-bit Linux build so the CI target does not accidentally link host x86_64 SDL2/OpenGL development libraries.
- Documentation that distinguishes Linux i686 from Linux x86_64.

This closes the Linux 32-bit x86 architecture gap. The new matrix must pass on the final PR head before merge.

## Status bar, sky and FluidSynth music — 2026-12-02

- PR #14 (map events) merged by squash; merge commit `5dd2d4e` on `main`.
- PR #18 merged by squash after all 21 jobs passed on head `bc5380471231578f010cb585cfb72f5a9e2a6124`; merge commit `f8b6171b529ddb0556ce646819c7b6e871e0712e`. Status bar rebuilt from the bar's own art (no overlapping box tiles, weapon drawn behind the bar); sky row scale derived from column scale plus linear filtering of sky tiles.
- Historical note: the earlier `feat/fluidsynth-music` implementation made FluidSynth optional and retained a built-in synth. That behavior is superseded by the FluidSynth-only follow-up below.
- Verified on Linux with FluidR3_GM and TimGM6mb; the Windows DLL name and macOS paths are untested.


## FluidSynth-only MIDI backend — 2026-12-02

PR [#19 — Audio: optional FluidSynth backend for MIDI music](https://github.com/RiceEaterWithMice/NeoBuild/pull/19) had already merged into `main` before this follow-up began (merge commit `76eaeee35df8aced4b75f670f7a79f82612fd68f`). Its implementation retained the built-in synthesizer as a fallback. Since the merged PR cannot be rewritten in place, this follow-up is open as [PR #20](https://github.com/RiceEaterWithMice/NeoBuild/pull/20) on branch `fix/fluidsynth-no-fallback`, based on main head `10c39a31141af9fec49db0333e2ee83602709be6`.

The follow-up:
- Removes the built-in waveform/voice and synthetic drum implementation from `BuildMusic`. MIDI scheduling and parsing remain, but all MIDI events and audio rendering go through FluidSynth.
- Reworks `BuildFluidSynth` around the public C API. Windows x86/x64 use the vendored CMake package, import library and DLLs; Linux/macOS/BSD builds require the platform FluidSynth development package; Windows ARM uses the vendored headers and a FluidSynth 3 runtime loader because the vendor package has no ARM binaries.
- Copies the Windows FluidSynth runtime DLLs beside the engine runtime and installs them with the engine.
- Keeps SoundFonts external. With no bank, FluidSynth remains the only backend and MIDI audio is silent. If the FluidSynth runtime itself is unavailable on Windows ARM, MIDI playback is rejected rather than falling back.
- Updates audio tests to cover audible FluidSynth rendering when a SoundFont exists and silence when it does not.
- Updates Linux cross/native CI dependencies, macOS and BSD dependencies, Windows ARM CMake presets and project documentation.

The repository does not include a SoundFont because SoundFont banks have independent licensing terms. Windows ARM binary availability remains a packaging limitation: deployment must provide a matching ABI-3 `libfluidsynth-3.dll`.

The pull request is created without waiting for CI, as requested. No CI pass is claimed in this entry.


## FluidSynth CI failure diagnosis and correction — 2026-12-02

The first Windows Actions run for PR #20 exposed two independent issues:

1. Windows x86 Debug/Release and x64 Debug/Release failed during CMake generation. The vendored FluidSynth imported target metadata pointed its include path at `src/ThirdParty/fluidsynth/Win32/include` or `x64/include`, but the repository stores the public headers at the shared `src/ThirdParty/fluidsynth/include`.
2. Windows ARM64 Debug/Release configured and built successfully, but the Duke3D shareware module smoke test failed because the ARM64 runner did not have the deployment-provided `libfluidsynth-3.dll`. The game logged the expected unavailable-FluidSynth error, while the test incorrectly required the title MIDI to be playing.

Correction on `fix/fluidsynth-no-fallback`:
- Commit `835101e1343410a8ee7c0f30884efaec449ec551` overrides `FluidSynth::libfluidsynth`'s imported `INTERFACE_INCLUDE_DIRECTORIES` with the actual shared vendored include directory. The imported Windows x86/x64 libraries and DLL paths remain supplied by the per-architecture package.
- Commit `52bb52f3197937a9afd9caaec9fc06c37f384e58` updates the shareware smoke test: when FluidSynth is available, title and map MIDI must be active; when the ARM runtime DLL is absent, the game smoke test proceeds without MIDI and verifies that music is not reported as playing. The separate engine audio tests already assert that an unavailable synthesizer rejects playback and does not produce fallback audio.

Windows ARM32 Debug/Release passed configure/build/PE verification in the first run. The ARM64 compile/build stage also passed; its test stage had one failure (the unavailable-runtime expectation described above). These notes describe the specific first-run results, not the status of the new commits.

The two corrective commits are now on the PR branch. A new Actions run is expected for the updated head; it is not awaited here. No successful rerun is claimed until GitHub reports it.

## FluidSynth initialization and CI correction — 2026-12-02

The FluidSynth-only merge on main (`bd65a5034bfdf180cb5265ae45284db42bd6329f`) exposed a cross-platform initialization regression. The wrapper interpreted the successful `fluid_settings_setnum` and `fluid_settings_setint` return value (`FLUID_OK == 0`) as failure via boolean negation. As a result, FluidSynth did not open, required Duke3D MIDI tracks were rejected, and `duke3d_shareware_module_smoke` failed across Linux, Windows, macOS, FreeBSD amd64 and NetBSD ARM64.

A separate FreeBSD ARM64 configure failure was caused by missing `pkgconf` and `fluidsynth` packages. The job now installs both.

The focused fixes are proposed on `fix/fluidsynth-init-and-bsd-arm64` in PR #21:
- compare FluidSynth settings results against `FLUID_OK`;
- expose the dynamic-loader build mode to linked test targets;
- fail audio tests when statically linked FluidSynth cannot initialize, instead of silently skipping backend coverage;
- install the missing FreeBSD ARM64 dependencies.

See [FLUIDESYNTH_CI_FIX_2026-12-02.md](FLUIDESYNTH_CI_FIX_2026-12-02.md) for CI run IDs and technical evidence. PR checks must finish on the exact PR head before merge; no green status is claimed here.


## Duke3D source parity follow-up checkpoint — 2026-12-02

The user requested the remaining source-level parity gaps be addressed in a new PR and then asked that current work be pushed and all implementation memory saved before proceeding. A stacked follow-up branch was created from PR #22's head and pushed:

- Branch: fix/duke3d-source-parity-followup
- Starting head: 04f778e3c11f8eeb7359a95ae6929c67cee12db5 (PR #22 menu parity head at branch creation)
- Checkpoint head before docs: 5c89dea2d9be30b43c41c15d7f62b49e5bc03fd3
- Primary checkpoint: doc/DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md

Pushed changes so far:
- Reverted five game manifest templates from API version 5 to 4 to match the observed SDK/loader contract. This remains subject to checking full API-v5 support.
- Began the original Adult Mode/Parental Lock password flow, with persistent settings, masked 19-character input, submission handling and partial wall-texture substitutions.
- Added portable dynamic FluidSynth loading for POSIX alongside Windows loading, using Homebrew candidates and an override path on macOS; changed macOS CI to enable it.
- Removed the armhf FluidSynth development package from Linux ARM32 cross-build CI and configured the dynamic runtime path to avoid the unsatisfied Noble armhf audio package dependency.

CI evidence from PR #22:
- macOS ARM64 job 143877149172 failed at link time due to unresolved FluidSynth symbols.
- Linux ARM32 job 143877151864 failed during apt package installation because of unsatisfied libasound2t64:armhf dependencies pulled by the FluidSynth development package.
- The attempted fixes have been pushed, but no post-fix run or local build/test has been performed. No green status is claimed.

Important defects/unverified work recorded in the checkpoint:
- Duke3DSettings::ToText() currently has an incorrectly escaped newline literal after the password field; fix before relying on settings persistence.
- Password setup/change/unlock transitions need to match the original MENUES.C semantics and have dedicated tests; do not permit unverified password replacement.
- The current module replay system still writes custom D3RP/.D3D, not native .DMO. Older DUKE3D_DEMO_PARITY_2026-12-02.md documentation claims a native engine DMO service, but no BuildDemoSystem exists in the inspected branch tree or search result. Treat those claims as stale until actual code is found.
- Supplied sample DMO files have version byte 0 at offset 4; original v1.5 Atomic uses version 116, so establish which demo version the samples represent before using them as Atomic v1.5 fixtures.
- Original ANMLIB source was inspected, but no LOGO.ANM decoder has been implemented.
- Renderer detail/shadow/viewport/roll behavior remains approximate, not pixel-identical.

Do not mark the follow-up PR ready or merge it. Complete the password state machine/tests, native DMO implementation/fixture validation, ANM decoder and renderer parity work, then validate the exact current head across CI. Full details and source references are in the checkpoint document.
## LOGO.ANM and game API 5 follow-up — 2026-12-03

PR #23 now has a bounds-checked ANM decoder, an indexed-image view/renderer path, registered/Atomic LOGO.ANM loading/playback, synthetic module smoke fixtures and a deliberate game SDK API 5 bump. Shareware continues through the ART intro. The title music/ART sequence begins after the ANM completes, is skipped, or fails.

The new indexed image interface adds a virtual method to BuildGameView, so the game-module API has been explicitly raised to 5, the five bundled module manifest templates were updated, the smoke manifests derive their API version from the SDK constant, and the runtime reports API 5. This replaces the initial temporary decision to revert manifests to API 4; that earlier was incorrect once the vtable extension was chosen.

ANM tests use synthetic indexed frames and test LPF/ANIM header validation, large-page bounds, palette BGR-to-RGB conversion, Run/Skip/Dump full-frame runs and deltas, backwards seeking and malformed/truncated data. No original commercial LOGO.ANM data was copied into the repository.

The renderer details called out by the user are not yet pixel-identical. Detail, floor shadows, viewport/status-bar composition and camera roll are still approximations; these need matched original-executable captures and a focused port of original Build/Duke source semantics. Do not mark renderer 1:1.

PR #23 remains a draft. Recheck exact current head CI for Linux, Windows, macOS and BSD after these commits. Do not claim green or merge until all expected jobs complete successfully on the same head.
## PR #23 follow-up: engine-owned DMO and removal of .D3D — 2026-12-03 UTC

The Duke3D follow-up branch now routes native single-player DMO v27/v116
through engine-owned `BuildDemoSystem`, exposed through
`BuildGameImports::demos`. The duplicate game-local codec and the old
NeoBuild `.D3D` event replay system were removed completely, including
commands, source files, tests and CMake entries. The native commands are
`duke_dmo_record`, `duke_dmo_play` and `duke_dmo_stop`.

Parental password transitions are centralized and covered by tests for
first-time setup, invalid/empty and wrong passwords, correct unlock, re-lock,
password replacement and settings persistence. Wall-picture censoring and
restoration are isolated in `Duke3DParentalLockSystem` with direct tests.

Updated documentation: `DUKE3D_DEMO_PARITY_2026-12-02.md`,
`DUKE3D_OPTIONS_PARITY_2026-12-02.md`, `DUKE3D_MENU_PARITY_2026-12-02.md`,
`DUKE3D_MENU_IMPLEMENTATION.md` and `DUKE3D_PARITY_AUDIT.md`. The source
checkpoint section in that handoff lists the implementation commit sequence
and outstanding validation.

Latest recorded head: `9c0c2c046a9a9feb5c7c3c1c3f4f4a9c42b0ec79`.
The four PR Actions workflows were pending at last inspection: Linux
`47019123029`, Windows `47019123102`, macOS `47019123042`, BSD
`47019123056`. No local build/CTest execution or exact-head CI pass is
claimed. The PR stays draft because renderer parity remains approximate,
commercial LOGO.ANM and known-good DMO fixtures are unavailable for external
verification, and larger gameplay parity gaps remain.

## Game module API 6 manifest alignment — 2026-12-03 UTC

The current `BuildGameApiVersion` is 6: API 5 introduced indexed palette
drawing for LOGO.ANM, and API 6 adds `BuildDemoSystem *demos` to
`BuildGameImports`. A final audit found all five bundled game manifest
templates still declaring API 5, which would cause the strict loader to reject
those modules. Duke3D, KenBuild, KenBuild fixture, SampleGame and the example
template are now API 6. The `src/ENGINE_GUIDE.md` ABI section and sample manifest
were corrected. Rebuild all bundled modules and run the module smoke tests on
the exact latest PR head before treating this compatibility correction as
validated.

## CI-driven correction: Pause menu save slot expectation — 2026-12-03 UTC

The first Linux CI run on the API-6 manifest fix compiled all tested Linux
architectures but failed `duke3d_gameplay_tests` at a stale assertion: the
test expected `SaveSlot` when activating the Save Game pause-menu row. The
implemented/original flow opens the Save Game slot screen first; selecting a
slot produces `SaveSlot`. The test was corrected to assert those two steps.
No menu implementation change was needed. Exact-head post-fix workflows must
finish before validation can be called green.

## OpenGL 3.3 core renderer — 2026-12-03

The OpenGL backend no longer uses fixed-function or immediate-mode calls. `BuildGLCore` (new, `src/Engine/Renderer/BuildGLCore.{h,cpp}`) loads GL 3.3 core entry points through the vendored multi-context glad loader (`BuildEngineGlad`, `gl.c` built as C++), owns one shader program, one VAO/VBO and four sampler objects, and keeps the renderer's existing vocabulary: current color and texture coordinate, a double-precision matrix stack, alpha test, one clip plane (`gl_ClipDistance`), and push/pop of the cached draw state. Vertices are collected in a CPU batch and drawn with one `glDrawArrays` per state change, so consecutive quads that share texture and state become one draw call.

- The host requests a 3.3 core context (forward compatible on macOS). There is no legacy fallback; renderer initialization fails with a console message if the context is older.
- Texture filtering and wrapping moved from per-texture parameters to sampler objects: nearest/linear selection follows `detailHigh`, the sky and mirror textures override it locally.
- Core profile has no wide lines, so overlay lines are drawn as thin quads.
- The Dear ImGui overlay now uses the OpenGL3 backend (`#version 330 core`, `#version 150` on macOS).
- `BuildEditor` called `engine.Initialize()` before any GL context existed, which made the engine renderer fail initialization; the editor now configures no engine renderer, since it draws through its own ImGui context.
- Not done yet: retained per-sector vertex buffers. Geometry is still rebuilt each frame, only the submission path changed.

Local verification: Linux x64 Release build, 15/15 ctest, Duke3D E1L1 rendered under Xvfb with Mesa llvmpipe (sky, walls, sprites, HUD, ImGui overlay). Windows, macOS and real GPU drivers were not exercised locally.

PR [#25 — Renderer: OpenGL 3.3 core backend with batched draws](https://github.com/RiceEaterWithMice/NeoBuild/pull/25) merged into `main` after the full Windows x86/x64 (Debug/Release), Windows ARM, Linux, macOS and BSD matrix passed on head `cb6c6247ffc58c56137396ca86e794da5f698ed7`; merge commit `07d8f4cfdd82a7ee1dbcc92e59ec87b168a6f8c6`. The first run on `afe01cb` failed on Windows and macOS because the GLU callback typedef was dropped; `cb6c624` restored it.



## Player physics completion — Parts 1A–1E (2026-12-03)

All five staged player-physics increments have been merged into `main`:

| Part | Scope | PR | Merge commit |
|---|---|---:|---|
| 1A | Horizontal momentum, run/walk thrust and friction | [#32](https://github.com/RiceEaterWithMice/NeoBuild/pull/32) | `f05dc8c4bf551a803957eafb6e0564782c5cdf03` |
| 1B | Normal vertical movement, jump, gravity, floor/ceiling contact and landing | [#33](https://github.com/RiceEaterWithMice/NeoBuild/pull/33) | `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67` |
| 1C | Collision parameters, shallow-water/bridge classification, portals, steps, slopes and wall sliding | [#34](https://github.com/RiceEaterWithMice/NeoBuild/pull/34) | `934bf35ad34c2dcf4fc256a03ec00b74ac992beb` |
| 1D | Native underwater movement, scuba/oxygen/drowning, jetpack startup and crouch displacement | [#37](https://github.com/RiceEaterWithMice/NeoBuild/pull/37) | `7e22b8a65f96caeca9456788f3276e28ac0abf2c` |
| 1E | Fall damage, quick-kill, hostile floor-sprite knockback, dead-player movement lock and respawn cleanup | [#38](https://github.com/RiceEaterWithMice/NeoBuild/pull/38) | `116a28b9b7286b9f39f8eae91bd435da0951da49` |

PRs #34, #37 and #38 merged in the required dependency order. The resulting movement baseline is on `main`, but this is not complete original Duke3D player or Build physics parity.

**Remaining physics gaps:** collision still uses floating-point distance/circle tests and iterative wall sliding rather than bit-exact Build fixed-point `clipmove`/`pushmove`; wall-aligned sprite collision and complete moving-sector/elevator/operator carry are incomplete; fall damage uses a player-local random seed instead of the original shared engine random stream; the toilet-specific `transporter_hold` interaction is not implemented (do not apply it to every teleporter); landing/death audio and palette/animation presentation remain incomplete; and the DMO input bridge still runs on a separate 26 Hz path that has not been reconciled with live 30 Hz simulation. The optional ladder profile is a NeoBuild extension, not confirmed Atomic v1.5 behavior. Eye-height and full movement timing still need matched original-executable captures.

At this documentation update, the integrated Part 1E merge commit has 17 successful checks, 5 still in progress and 3 skipped. PR #34's final head has 20 successful checks and one OpenBSD ARM64 check still in progress. The updated PR #37 head's ten checks were cancelled during stack advancement. The updated PR #38 head had three Linux successes and sixteen cancelled checks. Keep this status provisional until the remaining integration checks complete.

The current save format is NeoBuild version 9 and reads versions 7 and 8. It is not compatible with original Duke3D save files.

## Compilation-time optimization — 2026-12-03

The current build performance investigation is on branch
`perf/compilation-times`. The baseline Actions history showed native FreeBSD
amd64 completing in about 2m35s, compared with about 30m56s for FreeBSD ARM64,
23m17s for NetBSD ARM64 and 34m54s for OpenBSD ARM64. The FreeBSD ARM64 log
shows roughly 112 Ninja steps and only about seven seconds in CTest; the slow
path is compilation under the BSD ARM64 VM/emulation.

The branch changes:
- Introduces `Duke3DGameplay`, a shared internal static target so 17 gameplay
  implementation files are compiled once and linked into both the Duke3D
  shared module and `duke3d_gameplay_tests`.
- Adds opt-out CMake precompiled headers for `BuildEngineRuntime` and
  `Duke3DGameplay`. `BUILD_ENGINE_USE_PCH=OFF` disables this optimization.
- Adds architecture/configuration-specific ccache storage to Linux, macOS and
  FreeBSD CI jobs, including FreeBSD VM cache transfer through the workspace.
- Limits build-workflow push triggers to `main`; feature branches continue to
  run the pull-request workflows, avoiding a duplicate push + PR matrix for
  the same branch commit.

See [BUILD_PERFORMANCE.md](BUILD_PERFORMANCE.md) for the measured results.
The exact PR #28 head `aa340e33f64350afbd7a60798640d46b874567dd` passed all
four platform workflow families: Linux, Windows, macOS and BSD. The BSD ARM64
compile/link intervals improved by approximately 35% (FreeBSD), 50% (NetBSD)
and 40% (OpenBSD), with 14 fewer Ninja steps per job. Each BSD CTest run passed
15/15 tests. Unity builds and higher parallelism were deliberately not enabled
due to source-collision and VM memory-pressure risks. A warm-cache comparison
is still useful to quantify the additional incremental-build benefit.


## Player physics parity — Parts 1A and 1B (2026-12-03)

The user directed Duke3D parity work to start with player physics and split it
into bounded implementations. Part 1A and Part 1B are merged into `main`; Part
1C is the active collision/geometry increment.

### Part 1A — horizontal movement

Branch: `parity/duke3d-player-physics-01-horizontal-momentum`
PR: [#32](https://github.com/RiceEaterWithMice/NeoBuild/pull/32)
Base: `fbcb78b8b08bcfc10263ea69d5f2256684ef00a9`
Part 1A PR #32 squash merge: `f05dc8c4bf551a803957eafb6e0564782c5cdf03`
Exact tested PR head: `d31207e74345f74bdd1d2d11ed0f988f8ccdf205`

Part 1A implements source-referenced 30 Hz horizontal momentum, run/walk
thrust, 16.16 friction, steroid thrust, lotag 1/2 distinction and the
original ClipMove/PushMove radii and floor clearances. The Atomic v1.5
`RUNNINGSPEED 53200` value is still pinned and must become edition/config
driven when the CON runtime exists.

The first run after the new lotag distinction test failed because the test
left a custom lotag-1 water rule active. The test now clears that rule before
testing native sector behavior. On exact head `d31207e...`, Linux, Windows, BSD and macOS (x64 and ARM64)
all passed. All 21 check runs report success. PR #32 was marked ready and
squash-merged into `main` as `f05dc8c4bf551a803957eafb6e0564782c5cdf03`.

### Part 1B — vertical movement, jump and landing

Branch: `parity/duke3d-player-physics-02-vertical-movement`
PR: [#33](https://github.com/RiceEaterWithMice/NeoBuild/pull/33)
Base: `main` at Part 1A merge `f05dc8c4bf551a803957eafb6e0564782c5cdf03`
Squash merge: `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`
Exact tested head: `13348651292f6c3cdf166a5a6e0d5bad4400e231`

The normal ground/air simulation now runs at 30 Hz with the horizontal
movement step. It uses the Atomic v1.5 `PLAYER.C` vertical rules: +80 BUILD
Z units of gravity per player tic, downward-speed cap 6144, floor smoothing
and 768-unit grounded velocity damping, the 180-step jump counter and sine
acceleration, 1280 jump-counter limit, 56-unit minimum headroom, ceiling
clearance and horizontal-momentum reset on upward ceiling contact. Native
lotag 1 shallow water uses its 34-unit floor offset and water-surface easing.
A fall landing faster than `6144 >> 1` creates the `poszv >> 10` horizontal
movement lock used by the original hard-landing state.

Tests now cover a multi-tic jump after a tap, landing back on the floor,
insufficient ceiling clearance, vertical 30/60 FPS equivalence and a long
normal-sector fall that enters hard-landing state and verifies the horizontal
movement lock, plus a shallow-water fall that confirms the reaction is skipped. The prior one-frame jump assertion was
removed because the original sine-counter arc needs multiple player tics.

The first Part 1B matrix found a test input-state leak in the 30/60 FPS
comparison: Space stayed held during the teleport/setup tic for the second
sample. The test now releases Space before that setup tic; no controller code
changed. The corrected test was included in the final exact-head PR matrix,
which passed on all Windows, Linux, macOS and BSD configurations. Camera/body Z offsets
still need comparison against a matched original executable capture. The
generated sine table is not byte-identical to the original integer table.
Underwater/ladder/jetpack branches and the native DMO input bridge remain on
their previous paths for Parts 1D and the DMO follow-up. Fall damage,
quick-kill, landing sound/visual feedback and other reactions remain for
Part 1E.

### Next physics work

This was the historical handoff before Part 1B merged. Part 1C is now active
on `parity/duke3d-player-physics-03-collision-geometry`; see the current entry
below. Do not move to Part 1D before Part 1C is reviewed and validated.

See `doc/DUKE3D_PLAYER_PHYSICS_2026-12-03.md` and the parity roadmap for the
source review, remaining gaps and per-part acceptance criteria.


## Player physics parity — Part 1C collision and geometry (2026-12-03)

Branch: `parity/duke3d-player-physics-03-collision-geometry`
Base: Part 1B merge `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`
PR: [#34](https://github.com/RiceEaterWithMice/NeoBuild/pull/34)
Current PR head was recorded when the PR opened; check live Actions for its exact head.
Windows, Linux, macOS and BSD validation is running on the previous code head;
a fresh matrix is required after the source-order, same-tic landing, and portal-floor test corrections.

Part 1C compares normal player collision behavior with Atomic v1.5 `PLAYER.C`
and corrects the normal `PushMove` call. The normal path uses `ClipMove`
radius 164, ceiling clearance 4 BUILD units, and a floor clearance of 4 units
for near-surface shallow water or sprite bridges, otherwise 20 units. Its final
`PushMove` uses radius 164 and 4-unit ceiling/floor clearances. The previously
documented radius-128 / 4-unit ceiling / 20-unit floor `PushMove` call belongs
to a separate special early-return branch, not normal movement.

The player now detects shallow water from lotag 1, the floor-hit kind and the
true sloped-floor distance. For a sector floor hit the player must be within
`PHEIGHT + (16 << 8)`; a non-bridge sprite floor hit retains lotag-1 behavior.
A cstat-33 floor-aligned sprite is a bridge, uses the short horizontal floor
clearance, and overrides the sector's shallow-water tag for vertical movement. The shared collision service no longer treats floor-aligned
sprites as circular horizontal blockers in ClipMove/PushMove.

Gameplay regression coverage has been added for a walkable connected portal,
an excessive step-up, a step-down followed by gravity after leaving the broad
neighboring-sector Z-range search, near-surface lotag-1 portal clearance, deep
lotag-1 normal-clearance behavior, a cstat-33 sprite bridge, diagonal wall
contact with tangent sliding, measurable sloped-floor traversal, and a floor
plane moved while the player is standing on it. Engine
tests additionally check that a floor-aligned sprite does not block horizontal
ClipMove or PushMove.

Limitations: BuildGeometry still uses floating-point collision and an
iterative slide solver. This is not bit-exact original Build collision. The
moving-floor test proves floor re-query/ground tracking only; it does not
prove every elevator, sector operator, or moving-sector carry rule. Wall-
aligned sprite collisions, full pusher behavior and exact integer collision
arithmetic remain open.

No local build or CTest was run for this increment. PR #34 remains the parent
draft; Part 1D is stacked in PR #37 and Part 1E is stacked in PR #38. Validate
each exact PR head across Windows, Linux, macOS and BSD after the parent merges;
a green parent does not validate a child.

## Editor game-data discovery — 2026-12-03

`BuildEditor` no longer needs `--data`. `EditorDataDiscovery` (new, in `BuildEditorCore`) recognizes a folder as usable when it holds loose `TILES000.ART` (any case) or a GRP whose directory lists `TILES000.ART`; only the GRP directory is read. Without `--data` the host reuses the folder saved in `data_dir.txt` (SDL preference path) or scans the working directory, the executable's folders, `BUILD_DATA_DIR`, and Steam/GOG install folders (two levels deep, bounded), then shows a lettered A/B/C modal; pressing the letter or clicking loads that folder (tables, palette, tiles; GRPs are mounted through the engine file system) and remembers it. `File > Game data folder...` reopens the prompt. The editor has no per-game profile, so the choice is a single data folder rather than one per game.

Merged as PR #35 (squash) at `2908661cbe4943464a7a15f9626f37b7d2900a6b` after all 21 CI checks passed on head `2bc876e`.

## Drop-down console with captured output — 2026-12-03

- The debug console slides down from the top of the window (ease-out, 0.25 s)
  and slides back up on close. It covers the upper half of the window.
- Standard output and standard error are captured into the console log while a
  windowed application runs and are still forwarded to the original streams.
  POSIX uses a pipe with a reader thread; other platforms use a stream tee.
  Output produced before engine initialization is not captured because the
  console does not exist yet. `BuildApplicationOptions::captureStandardStreams`
  turns capture off.
- Each log entry has a severity (info, warning, error, command). Warnings are
  yellow, errors red and command echoes cyan. Text may also use Quake `^0`-`^9`
  color codes. Plain output is classified by its text.
- Covered by `TestConsole` in `BuildEngineTests.cpp`. The non-POSIX tee path
  and behavior on a real GPU, Windows and macOS are not yet verified at runtime.

## Physics branch synchronization — 2026-12-03

Part 1E has been synchronized with the updated Part 1D parent and the latest mainline changes. The merge preserves the Part 1E gameplay implementation and carries forward the editor game-data discovery, captured-output console, and Part 1C engine-test updates. This is a branch synchronization only: PR #34, PR #37 and PR #38 remain unmerged, and this new head still requires its own exact-head CI.


## Engine-owned ANM decoder and playback — 2026-12-03

Branch: feature/engine-owned-anm-playback

The previous partial Duke3D path decoded LOGO.ANM and advanced/rendered
frames inside Duke3DGame. This increment moves the reusable animation
subsystem into the engine:

- BuildAnmAnimation remains in Engine/Resources as the bounded LPF/ANIM
  decoder. It uses the descriptor table to find pages and validates each repeated
  per-page header, joins explicitly continued records, supports
  zero-byte held frames and decodes short/long RunSkipDump operations within
  the 64,000-pixel image.
- The last record is excluded from normal playback only when both loop-delta
  flags are set. The header frame rate is required and used directly.
- BuildAnmPlayer is an engine-owned module. It loads loose or mounted-GRP
  resources, owns frame decode state and time, fills the display with palette
  index 0 and submits indexed frames through the view system.
- BuildApplication advances the player once per host frame and presents it
  after the game module. Duke3D only selects LOGO.ANM, handles skip input,
  plays the game-specific fly-by/bomb cues, and advances to the title flow.
- Engine API is now 5; Game SDK API is now 7. The five bundled game manifests,
  including the KenBuild test manifest, are aligned to API 7.
- Synthetic tests cover page metadata and repeated-header validation, non-ordered page mapping,
  continuation records, held frames, loop deltas, short/long RunSkipDump operations,
  malformed page lengths, resource loading from GRP, playback, rendering,
  skip, finish and missing-resource failure.

No local build or CTest was run for this increment. It still requires exact
branch-head CI on the full supported platform matrix. No commercial LOGO.ANM is present, so real-file visual/timing comparison
remains outstanding. Palette-cycle compatibility is source-verified: the
engine keeps the original fixed palette. Synthetic tests cover stored cycle
metadata and verify the displayed palette does not change.
