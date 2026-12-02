# FluidSynth initialization and BSD ARM64 CI fix — 2026-12-02

## Failure evidence

The main-branch commit under test was `bd65a5034bfdf180cb5265ae45284db42bd6329f`, which merged the FluidSynth-only backend.

The Actions logs showed the same Duke3D startup failure across Linux, Windows, macOS, FreeBSD amd64 and NetBSD ARM64:

- `duke3d_shareware_module_smoke` failed while the Duke3D module tried to start the required `GRABBAG.MID` title track and `STALKER.MID` map track.
- The backend reported `FluidSynth rejected the requested sample rate`.
- The game then rejected the map's required MIDI track and aborted startup.
- The Windows, Linux and macOS builds had compiled successfully before CTest failed.
- FreeBSD ARM64 failed during CMake configuration because `PkgConfig` was not installed. The job also lacked the mandatory FluidSynth package.
- FreeBSD amd64 and NetBSD ARM64 reached CTest and had the same shareware smoke failure. The OpenBSD job was still running when this diagnosis was written.

Relevant failed runs:
- Linux: https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46971436879
- Windows: https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46971436937
- macOS: https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46971436796
- BSD: https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46971436894

## Root cause: FluidSynth success return values were inverted

FluidSynth's C API defines `FLUID_OK` as `0` and `FLUID_FAILED` as `-1`. The backend incorrectly used boolean negation for both settings calls:

- `fluid_settings_setnum(settings, "synth.sample-rate", ...)`
- `fluid_settings_setint(settings, "synth.polyphony", ...)`

A successful call returns zero, so `!returnValue` evaluated to true and caused initialization to abort. The resulting error text blamed the sample rate even though the requested rate was valid. The second check had the same defect and would have rejected successful polyphony configuration too.

The wrapper now compares both results explicitly against `FLUID_OK`. References:
- https://www.fluidsynth.org/api/group__settings.html
- https://www.fluidsynth.org/api/group__misc.html
- https://www.fluidsynth.org/api/RecentChanges.html

## Test gap and correction

The audio tests previously treated an unavailable synthesizer as an allowed runtime condition and returned early. That behavior is useful for a Windows ARM build using the optional dynamic loader when the FluidSynth DLL is not deployed, but it also hid initialization regressions in all statically linked targets.

The audio test now fails explicitly when FluidSynth cannot initialize in a statically linked build. The dynamic-loader build mode is exported as a public compile definition so the test can distinguish the two configurations. Existing soundfont/no-soundfont assertions still verify that no alternate synthesizer is used.

The Duke3D shareware module smoke test continues to verify actual game startup, including required title and map MIDI handling.

## BSD ARM64 dependency correction

The FreeBSD ARM64 job installed only CMake and Ninja, even though the engine now requires both pkg-config discovery and FluidSynth. Its package setup now installs:

```sh
pkg install -y cmake ninja pkgconf fluidsynth
```

FreeBSD amd64 already installed these dependencies. NetBSD and OpenBSD job package lists already included their pkg-config and FluidSynth packages.

## Fix branch and validation status

The focused correction is on branch `fix/fluidsynth-init-and-bsd-arm64` and is proposed for `main` through PR #21.

The fix has not been claimed green until all current Linux, Windows, macOS and BSD jobs finish on the exact PR head. No local cross-platform build was run in this session. Follow the PR checks rather than treating earlier main-branch failures as validation of this fix.
