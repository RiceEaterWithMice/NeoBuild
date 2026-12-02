# FluidSynth-only MIDI backend

## Decision

FluidSynth is the engine's only MIDI synthesizer. The hand-written polyphonic fallback synthesizer was removed from `BuildMusic`; there is no alternate oscillator, drum generator or runtime fallback. The Standard MIDI File parser, event ordering, tempo handling, looping, pause/resume and position tracking remain in the engine.

When FluidSynth cannot be initialized, `BuildMusic::Play` rejects playback and reports the backend error. When FluidSynth is available but no SoundFont is loaded, MIDI sequencing remains available but the render path is silent. A missing SoundFont never enables another synthesizer.

## Vendored package layout

The repository's `src/ThirdParty/fluidsynth` directory contains FluidSynth 2.6.3 headers and prebuilt Windows packages for x86 and x64:

| Target | Build integration | Runtime requirement |
|---|---|---|
| Windows x86 | CMake config package and `Win32/lib/libfluidsynth-3.lib` | Bundled `libfluidsynth-3.dll` and supporting DLLs from `Win32/bin` |
| Windows x64 | CMake config package and `x64/lib/libfluidsynth-3.lib` | Bundled `libfluidsynth-3.dll` and supporting DLLs from `x64/bin` |
| Windows ARM32/ARM64 | Vendored headers and dynamic C-API loader because this vendor package has no ARM binaries | A matching ABI-3 `libfluidsynth-3.dll` must be deployed; otherwise MIDI playback is unavailable |
| Linux, macOS and BSD | Requires `pkg-config` and a platform FluidSynth development package | Platform FluidSynth shared library |

Windows x86/x64 use the package's `FluidSynth::libfluidsynth` imported target. The post-build step copies the DLLs to the engine runtime output directory, and the install step places them beside the installed runtime. ARM presets enable `BUILD_ENGINE_FLUIDSYNTH_DYNAMIC` because the vendor package does not contain ARM libraries.

POSIX builds use the vendored public headers and link through the platform `fluidsynth` pkg-config module. Configuration fails when the development package is missing; this is not an optional feature.

## SoundFont policy

No SoundFont is stored in the repository. The engine checks `BUILD_SOUNDFONT`, the supplied game data directories and common system soundfont directories for `.sf2` and `.sf3` files.

A SoundFont is required for audible output, but it is not a synthesizer backend. If no bank is found or it cannot be loaded, FluidSynth remains the only synthesis path and produces silence. SoundFont redistribution and licensing remain separate from the engine.

## API boundary and licensing

`BuildFluidSynth` wraps the public FluidSynth C API for settings, synth creation, SoundFont management, MIDI events, reset and float rendering. Windows x86/x64 and POSIX link to the shared library. Windows ARM uses the same ABI through a single runtime DLL entry point; it does not load an alternate synth.

FluidSynth is LGPL-2.1. Keep its original third-party license notices and satisfy the license's requirements when redistributing the shared library or a build that uses it.
