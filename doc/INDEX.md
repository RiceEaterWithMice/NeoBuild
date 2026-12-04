# Documentation index

This directory contains NeoBuild's project memory, implementation progress, architecture decisions, subsystem investigations and coding-agent handoffs.

**The repository landing page is [../README.md](../README.md).** This file is only the index for material under `doc/`.

## Start here

- [Project README](../README.md) — what NeoBuild is, how to build it, current component status and licensing boundaries.
- [Project progress](PROGRESS.md) — current and historical milestones, merged changes, CI evidence and next actions.
- [Project memory](PROJECT_MEMORY.md) — architecture goals, engineering preferences and persistent project context.
- [Duke3D parity roadmap and agent handoff](DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md) — authoritative implementation order, constraints, acceptance gates and the immediate next task.
- [Duke3D parity audit](DUKE3D_PARITY_AUDIT.md) — source/menu/gameplay parity matrix, evidence and remaining limitations.
- [Platform support](PLATFORM_SUPPORT.md) — supported architecture matrix, toolchains, CMake presets and CI details.

## Duke3D subsystem documents

- [Duke3D source-parity checkpoint](DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md) — historical PR #23 implementation record; not a live CI/status snapshot.
- [Duke3D DMO parity notes](DUKE3D_DEMO_PARITY_2026-12-02.md) — engine-owned DMO service and the unsupported early shareware format.
- [Duke3D menu parity](DUKE3D_MENU_PARITY_2026-12-02.md) — source-referenced main menu, intro, Options, Sounds and presentation work.
- [Duke3D Options parity](DUKE3D_OPTIONS_PARITY_2026-12-02.md) — ten-row Options/Sounds behavior and remaining gaps.
- [Duke3D ART animations](DUKE3D_ART_ANIMATIONS.md) — ART animation metadata and the intentional empty-frame exception.
- [Duke3D sound effects](DUKE3D_SOUND_EFFECTS.md) — legacy sound definitions, alias metadata, priorities, positional playback, voice management and the separate FluidSynth music path.
- [Duke3D music](DUKE3D_MUSIC.md) — map-to-MIDI manifest and FluidSynth-only playback behavior.
- [Duke3D player physics work log](DUKE3D_PLAYER_PHYSICS_2026-12-03.md) — completed Parts 1A–1E, merge/CI evidence, source-backed behavior, regression coverage and remaining physics gaps.
- [FluidSynth migration](FLUIDSYNTH_MIGRATION.md) — required MIDI backend, platform linking and SoundFont policy.
- [FluidSynth CI fix](FLUIDESYNTH_CI_FIX_2026-12-02.md) — settings return-code regression and BSD ARM64 package requirements.

## Engine and development documents

- [ANM format and engine playback](ANM_FORMAT_AND_PLAYBACK.md) — bounded LPF/ANIM decoder, BuildAnmPlayer ownership, playback lifecycle, synthetic validation and remaining real-asset gaps.
- [Video evidence analysis workflow](VIDEO_ANALYSIS_WORKFLOW.md) — repeatable frame extraction, scene-change contact sheets, visual metrics, audio timelines and GitHub Actions usage.
- [Rendering investigation](RENDERING_INVESTIGATION.md) — screenshot observations, renderer findings, performance work and remaining gaps.
- [Build performance](BUILD_PERFORMANCE.md) — CI timing baseline, shared gameplay targets, precompiled headers and compiler caches.
- [Conversation archive](CONVERSATION_ARCHIVE.md) — chronological reconstruction of relevant decisions and user requests.
- [Duke3D session handoff](DUKE3D_SESSION_HANDOFF_2026-12-02.md) — historical shareware/registered/Atomic and audio investigation.
- [PR #23 source checkpoint](DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md) — historical implementation notes; refresh GitHub for current branch and CI state.

## Repository and merge history

Repository: [RiceEaterWithMice/NeoBuild](https://github.com/RiceEaterWithMice/NeoBuild)

Default branch: `main`

Player-physics baseline: `fbcb78b8b08bcfc10263ea69d5f2256684ef00a9`. Parts 1A–1E are all merged into `main` by PRs #32, #33, #34, #37 and #38. The Part 1C, 1D and 1E merge commits are `934bf35ad34c2dcf4fc256a03ec00b74ac992beb`, `7e22b8a65f96caeca9456788f3276e28ac0abf2c` and `116a28b9b7286b9f39f8eae91bd435da0951da49`. The required dependency order (#34 → #37 → #38) has been completed.

Recent merged work:

| PR | Scope | Merge commit |
|---:|---|---|
| #23 | Engine-owned DMO service, removal of the custom `.D3D` replay system, API 6 manifest alignment and parental-lock work | `63d44f646842f8d971a149bff1f09fc284c449cb` |
| #27 | Duke3D menu coverage, Atomic intro, submenu panels and transactional save loading | `4681ec551014e17f296612d732ef311588ac8888` |
| #29 | Duke3D parity roadmap and agent handoff | `f90b6804f886b443fc1bb410d4d611e02abe4053` |
| #30 | VS Code workspace, CMake helpers, project/agent guidance and CI source-artifact path correction | `bba4e5ac64f05436d35205936e9e368d30ca61dc` |
| #32 | Duke3D Part 1A horizontal player momentum, thrust and friction | `f05dc8c4bf551a803957eafb6e0564782c5cdf03` |
| #33 | Duke3D Part 1B vertical movement, jump, gravity and landing | `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67` |
| #34 | Duke3D Part 1C collision and geometry | `934bf35ad34c2dcf4fc256a03ec00b74ac992beb` |
| #37 | Duke3D Part 1D swimming, scuba, jetpack and crouch | `7e22b8a65f96caeca9456788f3276e28ac0abf2c` |
| #38 | Duke3D Part 1E fall reactions, knockback and death movement lock | `116a28b9b7286b9f39f8eae91bd435da0951da49` |

Older PR and CI details are preserved in the historical progress/archive documents. Always refresh live GitHub state before relying on any old branch, head SHA, PR status or workflow result.

## Archive coverage and provenance

The conversation archive is a reconstruction from repository state, GitHub PR/CI evidence, messages visible in the relevant conversations, and project memory/context. It is not a verbatim export of every historical ChatGPT message. Earlier conversations represented only by summaries are recorded as summaries; unavailable messages are not fabricated.

The notes distinguish changes confirmed in the repository or GitHub, source-review findings, and items that still require runtime verification with original game data.

PR #23, #27, #29, #30, #32, #33, #34, #37 and #38 are merged. A merged PR does not imply that Duke3D has reached 1:1 parity. Refer to the parity roadmap and audit for the remaining work.

## Maintenance rule

Update the relevant document whenever a significant architecture decision, implementation, regression, test result or remaining limitation changes. Keep this index and `PROGRESS.md` aligned with the repository. Historical snapshots must be labelled as historical when their branch/CI state is no longer current.
