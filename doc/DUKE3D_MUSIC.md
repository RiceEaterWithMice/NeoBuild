# Duke3D map music manifest

The Duke3D game module can play Standard MIDI files through the engine's built-in `BuildMusic` software synthesizer. Map music is selected by the required text manifest named `DUKE3D.MUSIC`.

Place `DUKE3D.MUSIC` next to the other loose game data files or inside the mounted `DUKE3D.GRP` archive. The manifest is optional for the original shareware Episode 1 data set.

## Format

Each non-comment row contains two whitespace-separated fields:

```text
# Map file       MIDI path, relative to the mounted game data
E1L1.MAP         MUSIC/YOUR_TRACK_FOR_E1L1.MID
E1L2.MAP         MUSIC/YOUR_TRACK_FOR_E1L2.MID
```

The map field is matched case-insensitively by filename stem, so `E1L1`, `E1L1.MAP`, and `e1l1.map` all identify the same map. The MIDI path must be relative; absolute paths and paths containing a `..` component are rejected. The MIDI file can be a loose file or a file inside the mounted group archive.

The game starts the mapped track when a map starts, loops it, pauses/resumes it with the pause menu, and stops it when returning to the main menu. When an explicit manifest is present, every path declared in it is checked at initialization and a missing map entry is fatal.

When the manifest is absent, the module detects the original shareware Episode 1 assignments below, provided the matching MIDI files exist in the GRP or loose data directory:

```text
E1L1.MAP STALKER.MID
E1L2.MAP DETHTOLL.MID
E1L3.MAP STREETS.MID
E1L4.MAP WATRWLD1.MID
E1L5.MAP SNAKE1.MID
E1L6.MAP THECALL.MID
```

These map-to-track assignments are documented by the [Duke3D InfoSuite sound reference](https://infosuite.duke4.net/index.php?page=references_sound_list). If no explicit or known fallback track exists, the map can still start without music. The same mapping is provided in `Data/DUKE3D.MUSIC.shareware.example`.

## Notes

- The only built-in mapping is the documented original shareware Episode 1 set. Retail and custom maps should use an explicit `DUKE3D.MUSIC` manifest; no arbitrary track is selected for unknown maps.
- The engine parser supports Standard MIDI Files with PPQN timing (formats 0, 1, and 2); it uses the built-in synth by default, or FluidSynth when available (see below), not the original hardware OPL/General MIDI device emulation.
- The module validates every declared MIDI path when it initializes, then validates the selected map entry when a map starts. The shareware fallback measures each detected MIDI before registering it; missing tracks are skipped rather than causing the module to fail.

## Sound fonts and FluidSynth

The built-in synth uses simple waveforms and sounds thin. For General MIDI quality the engine can drive [FluidSynth](https://www.fluidsynth.org/) instead:

- Install the FluidSynth shared library (`libfluidsynth.so.3`, `libfluidsynth.3.dylib` or `libfluidsynth-3.dll`). It is loaded at run time; nothing is linked, so builds do not need FluidSynth.
- Provide a General MIDI sound font. The engine picks, in order: the `BUILD_SOUNDFONT` environment variable, the first `.sf2`/`.sf3` file in the game content directory, then system folders such as `/usr/share/sounds/sf2`.
- The startup log prints `Music: using sound font <path>` or `Music: built-in synth (<reason>)`.

If the library or font is missing or fails to load, the built-in synth plays instead. Sound fonts are not included in this repository; each has its own license, so check the terms of the one you use before redistributing it.

FluidSynth is licensed under LGPL-2.1. The engine only calls it through a dynamically loaded shared library, so it can be replaced with another build of the library.
