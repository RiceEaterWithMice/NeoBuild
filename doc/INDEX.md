# Documentation index

**Start with [PARITY_STATUS.md](PARITY_STATUS.md) for all current parity questions.** It separates shared engine parity from each game's parity, defines status labels, summarizes known gaps and records the next implementation priorities.

There is one parity scorecard for the repository. Other documents below are technical references, subsystem work logs or chronological history; they are not alternate overall status ledgers.

## Start here

- [Parity status and implementation roadmap](PARITY_STATUS.md) — authoritative engine-level and game-level status.
- [Project README](../README.md) — project overview, architecture, build and run instructions.
- [Engine architecture](../src/ARCHITECTURE.md) — ownership, lifecycle and module boundaries.
- [Engine developer guide](../src/ENGINE_GUIDE.md) — implemented engine facilities and technical limitations.
- [Duke3D module guide](../src/Games/Duke3D/README.md) — module setup and runtime data.
- [KenBuild module guide](../src/Games/KenBuild/README.md) — KenBuild setup and current gameplay slice.

## Subsystem implementation references

These documents explain how a subsystem works and how it is tested. Use PARITY_STATUS.md for its current overall parity assessment.

- [Duke3D module implementation details](../src/Games/Duke3D/PORT_STATUS.md)
- [Duke3D sound effects and voice management](DUKE3D_SOUND_EFFECTS.md)
- [Duke3D music and FluidSynth](DUKE3D_MUSIC.md)
- [Duke3D native DMO format](DUKE3D_DEMO_PARITY_2026-12-02.md)
- [Duke3D player physics work log](DUKE3D_PLAYER_PHYSICS_2026-12-03.md)
- [ANM format and engine playback](ANM_FORMAT_AND_PLAYBACK.md)
- [ART animations](DUKE3D_ART_ANIMATIONS.md)
- [Menu and title implementation](DUKE3D_MENU_IMPLEMENTATION.md)
- [Options and Sounds menu notes](DUKE3D_OPTIONS_PARITY_2026-12-02.md)
- [Video evidence analysis workflow](VIDEO_ANALYSIS_WORKFLOW.md)
- [Rendering investigation](RENDERING_INVESTIGATION.md)
- [Platform and CPU support](PLATFORM_SUPPORT.md)
- [Build performance](BUILD_PERFORMANCE.md)
- [FluidSynth migration](FLUIDSYNTH_MIGRATION.md)

## Project memory and history

- [Project memory](PROJECT_MEMORY.md) — architecture decisions, engineering preferences and persistent contributor context. It is not a live parity ledger.
- [Project progress](PROGRESS.md) — chronological implementation and CI history. Historical entries may be stale; use PARITY_STATUS.md for current status.
- [Duke3D session handoff](DUKE3D_SESSION_HANDOFF_2026-12-02.md) — historical source/data investigation.
- [Duke3D source-parity checkpoint](DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md) — historical PR #23 implementation checkpoint.
- [Conversation archive](CONVERSATION_ARCHIVE.md) — chronological reconstruction of project decisions.

## Repository and merge history

Repository: [RiceEaterWithMice/NeoBuild](https://github.com/RiceEaterWithMice/NeoBuild)

Default branch: main

Recent merged work:

| PR | Scope | Merge commit |
|---:|---|---|
| #23 | Engine-owned native DMO service, removal of the custom .D3D replay system and API 6 manifest alignment | 63d44f646842f8d971a149bff1f09fc284c449cb |
| #27 | Duke3D menu coverage, Atomic intro, submenu panels and transactional save loading | 4681ec551014e17f296612d732ef311588ac8888 |
| #29 | Parity roadmap and agent handoff | f90b6804f886b443fc1bb410d4d611e02abe4053 |
| #30 | VS Code workspace, CMake helpers and project/agent guidance | bba4e5ac64f05436d35205936e9e368d30ca61dc |
| #32–#38 | Duke3D player physics Parts 1A–1E | See the player-physics work log |
| #43 | Duke3D sound definitions, positional playback and voice management | ed4022a6c41267f3655c99bb44c82b9dd7dfc1f4 |

Older implementation PR and CI details remain in PROGRESS.md and the conversation archive. Always refresh live GitHub state before relying on branch names, PR status, mergeability or workflow results.

## Maintenance rule

When a feature or limitation changes, update PARITY_STATUS.md and the relevant subsystem reference in the same change. Update PROGRESS.md for chronological implementation history. Do not recreate a separate top-level parity matrix or claim overall parity from CI alone.
