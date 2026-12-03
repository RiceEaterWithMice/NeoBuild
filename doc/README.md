# Project conversation and development archive

This folder preserves the available project conversation history, working memory, engineering decisions, and implementation progress for NeoBuild.

## Documents

- CONVERSATION_ARCHIVE.md — chronological reconstruction of relevant conversations, decisions, questions, and actions.
- PROJECT_MEMORY.md — retained project context, architecture goals, coding preferences, edition compatibility decisions, and cross-project continuity notes.
- DUKE3D_SESSION_HANDOFF_2026-12-02.md — current PR #10/#11 status, shareware/retail/Atomic audio behavior, CI regression evidence, next actions, and the automatic-merge guideline.
- DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md — current PR #23 handoff, engine-owned DMO consolidation, complete `.D3D` removal, API 6 correction, Adult Mode/password work, ANM findings and exact CI state.
- PROGRESS.md — repository milestones, completed work, pull requests, CI results, current branch state, and next actions.
- RENDERING_INVESTIGATION.md — screenshot observations, source-level findings, renderer fixes, performance work, and remaining visual limitations.
- DUKE3D_MUSIC.md — map-to-MIDI manifest format and FluidSynth-only playback behavior.
- FLUIDSYNTH_MIGRATION.md — mandatory MIDI backend, vendored package layout, platform linking and SoundFont policy.
- DUKE3D_PARITY_AUDIT.md — source/menu/gameplay parity matrix, screenshot findings and remaining work.
- DUKE3D_DEMO_PARITY_2026-12-02.md — engine-owned single-player DMO v27/v116 codec, stream layout, game integration and external-fixture limitations.
- DUKE3D_MENU_PARITY_2026-12-02.md — current source-referenced main menu, intro, Options, Sounds, Parental Lock and recording status.
- DUKE3D_OPTIONS_PARITY_2026-12-02.md — ten-row Options/Sounds behavior, password and wall-filter tests, DMO recording path and remaining renderer gaps.
- DUKE3D_ART_ANIMATIONS.md — ART animation metadata and the intentional 4894 -> 4895 empty-frame exception.
- PLATFORM_SUPPORT.md — current Windows/Linux/macOS/BSD architecture matrix, ARM32/ARM64 toolchains, CMake presets, loader paths, and CI limitations.
- BUILD_PERFORMANCE.md — CI timing baseline, shared Duke3D gameplay objects, precompiled headers, compiler caches, and validation status.

## Archive coverage and provenance

Updated on 2026-12-03 UTC from repository state, GitHub PR/CI evidence, messages visible in the active conversation, and project memory/context available in this session.

This is a faithful reconstruction and engineering handoff, not a verbatim export of every historical ChatGPT message. Earlier conversations represented only by summaries are recorded as summaries. Exact user requests are quoted only where their wording was available. Unavailable historical messages have not been fabricated.

The notes distinguish changes confirmed in the repository or GitHub, findings inferred from source inspection, and items that still require runtime testing with original game data.

The current source-parity checkpoint supersedes earlier notes that said native DMO was unavailable or that the custom `.D3D` format should remain. PR #23 now contains engine-owned single-player DMO v27/v116 support through `BuildGameImports::demos`, and the NeoBuild-only `.D3D` replay system has been removed. External stock-demo interoperability, deterministic original-Build simulation and multiplayer remain unverified/unsupported. See DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md for the implementation history and current follow-up branch.

## Current repository snapshot

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Default branch: main
- Main SHA observed on 2026-12-02: 10c39a31141af9fec49db0333e2ee83602709be6.
- PR #7 — documentation archive — merged; merge commit: 2c59371d3d0a472e8db8059772aac11691d03ccb.
- PR #10 — Duke3D shareware edition compatibility — merged; merge commit: fe787fc3bd7480737a37071384401b77cb01dd4f.
- PR #11 — edition-specific weapon audio — merged; merge commit: 876c632f23097815edb72b07872b0e30fc0c97f5.
- PR #12 — session handoff archive and automatic PR merge guideline — merged; merge commit: f1ed2313cd9cc293c3a1401d8d3d2244f0c15cb8.
- PR #23 — Duke3D source parity follow-up — open draft on `fix/duke3d-source-parity-followup`, stacked on PR #22's menu-parity branch. See the live PR for the exact head and Actions status. The follow-up moved DMO into the engine, removed `.D3D`, aligned all manifests to API 6, and corrected the pause-menu save-slot test expectation. Keep the PR draft until exact-head CI and outstanding external DMO/ANM and renderer validation are resolved.
- Platform/ARM CI implementation is being prepared on branch `platform/arm-cross-platform-ci`; see PLATFORM_SUPPORT.md for the intended matrix. CI is not yet validated at this point in the archive.

The archive was originally introduced by PR #7 and is already merged. Later documentation updates extend the history and technical handoff.

For future work, update the relevant document whenever a significant decision, implementation, regression, test result, or remaining limitation changes.

- FLUIDESYNTH_CI_FIX_2026-12-02.md — diagnosis of the FluidSynth settings return-code regression, the regression-test correction, and BSD ARM64 package requirements.
