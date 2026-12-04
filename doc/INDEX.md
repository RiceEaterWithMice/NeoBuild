# Documentation index

## Parity status

These are the only authoritative compatibility assessments:

- [Engine parity](ENGINE_PARITY.md) — shared BuildEngine runtime and host services compared with original BUILD.
- [Game-module parity](GAME_MODULE_PARITY.md) — Duke3D, KenBuild and sample-module status compared with their original games.

Do not create another parity matrix, source audit, port-status report or competing roadmap. Update the relevant parity document when implementation or verification changes.

## Architecture and getting started

- [Project README](../README.md) — overview, build, test and run instructions.
- [Engine architecture](ENGINE_ARCHITECTURE.md) — object ownership, module relationships, lifecycle and engine/game boundary.
- [Project memory](PROJECT_MEMORY.md) — durable architecture decisions, coding preferences and contributor workflow.
- [Duke3D module guide](../src/Games/Duke3D/README.md) — module build, data setup, controls and configuration.
- [KenBuild module guide](../src/Games/KenBuild/README.md) — module build, data setup and controls.
- [Game module template](../src/Examples/GameModuleTemplate/README.md) — starting point for another game module.

## Technical references

These documents explain formats, tools, implementation details or validation workflows. They are not separate parity scorecards.

- [ANM format and engine playback](ANM_FORMAT_AND_PLAYBACK.md)
- [Duke3D ART animations](DUKE3D_ART_ANIMATIONS.md)
- [Duke3D sound effects](DUKE3D_SOUND_EFFECTS.md)
- [Duke3D music and FluidSynth](DUKE3D_MUSIC.md)
- [FluidSynth migration](FLUIDSYNTH_MIGRATION.md)
- [Platform support](PLATFORM_SUPPORT.md)
- [Build performance](BUILD_PERFORMANCE.md)
- [Video evidence analysis workflow](VIDEO_ANALYSIS_WORKFLOW.md)

- [Doxygen API documentation](DOXYGEN.md) — source comments, generated API reference and the HTML theme.

## Licensing

- [Duke3D source and licensing notes](../src/Games/Duke3D/LICENSING.md)
- [KenBuild attribution](../src/Games/KenBuild/ATTRIBUTION.md)
- [Engine license](../.github/LICENSE.md)
