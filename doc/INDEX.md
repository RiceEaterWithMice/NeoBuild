# Documentation index

## Parity status

There are exactly two authoritative parity documents:

- [Engine parity](ENGINE_PARITY.md) — shared BuildEngine runtime and host services compared with original BUILD.
- [Game-module parity](GAME_MODULE_PARITY.md) — Duke3D, KenBuild and sample-module status compared with their original games.

Do not create another subsystem parity matrix, source audit, port-status report or competing roadmap. Update the relevant one of these two documents when parity changes.

## Architecture and getting started

- [Project README](../README.md) — overview, build, test and run instructions.
- [Engine architecture](ENGINE_ARCHITECTURE.md) — object ownership, module relationships, lifecycle and engine/game boundary.
- [Duke3D module guide](../src/Games/Duke3D/README.md) — module build, data setup, controls and configuration.
- [KenBuild module guide](../src/Games/KenBuild/README.md) — module build, data setup and controls.
- [Game module template](../src/Examples/GameModuleTemplate/README.md) — external module starting point.
- [Project memory](PROJECT_MEMORY.md) — persistent architecture decisions and contributor preferences.
- [Project progress](PROGRESS.md) — concise milestone and handoff notes.
- [Conversation archive](CONVERSATION_ARCHIVE.md) — historical project decisions.

## Technical references

These describe formats, tools or implementation details. They are not separate parity scorecards.

- [ANM format and engine playback](ANM_FORMAT_AND_PLAYBACK.md)
- [Duke3D ART animations](DUKE3D_ART_ANIMATIONS.md)
- [Duke3D sound effects](DUKE3D_SOUND_EFFECTS.md)
- [Duke3D music and FluidSynth](DUKE3D_MUSIC.md)
- [Video evidence analysis workflow](VIDEO_ANALYSIS_WORKFLOW.md)
- [Rendering investigation](RENDERING_INVESTIGATION.md)
- [Platform support](PLATFORM_SUPPORT.md)
- [Build performance](BUILD_PERFORMANCE.md)
- [FluidSynth migration](FLUIDSYNTH_MIGRATION.md)
- [FluidSynth CI fix](FLUIDESYNTH_CI_FIX_2026-12-02.md)

## Licensing

- [Duke3D source and licensing notes](../src/Games/Duke3D/LICENSING.md)
- [KenBuild attribution](../src/Games/KenBuild/ATTRIBUTION.md)
- [Engine license](../.github/LICENSE.md)

