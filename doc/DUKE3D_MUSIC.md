# Duke3D map music manifest

The Duke3D game module plays Standard MIDI files through the engine's FluidSynth backend. Map music is selected by the text manifest named `DUKE3D.MUSIC`.

Place `DUKE3D.MUSIC` next to the other loose game data files or inside the mounted `DUKE3D.GRP` archive. The manifest is optional for the original shareware Episode 1 data set.

## Format

Each non-comment row contains two whitespace-separated fields:

```text
# Map file       MIDI path, relative to the mounted game data
E1L1.MAP         MUSIC/YOUR_TRACK_FOR_E1L1.MID
E1L2.MAP         MUSIC/YOUR_TRACK_FOR_E1L2.MID
```

The map field is matched case-insensitively by filename stem. The MIDI path must be relative; absolute paths and paths containing a `..` component are rejected. The MIDI file can be a loose file or a file inside the group archive.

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

These map-to-track assignments are documented by the [Duke3D InfoSuite sound reference](https://infosuite.duke4.net/index.php?page=references_sound_list). If no explicit or known shareware track assignment exists, the map can still start without music. The same mapping is provided in `Data/DUKE3D.MUSIC.shareware.example`.

## Notes

- The only built-in mapping is the documented original shareware Episode 1 set. Retail and custom maps should use an explicit `DUKE3D.MUSIC` manifest; no arbitrary track is selected for unknown maps.
- The engine parser supports Standard MIDI Files with PPQN timing (formats 0, 1 and 2). All note, controller, program and pitch-bend events are sent to FluidSynth.
- The module validates every declared MIDI path when it initializes, then validates the selected map entry when a map starts. Missing shareware tracks are skipped rather than causing the module to fail.
- A missing FluidSynth runtime prevents MIDI playback. The engine does not switch to another synthesizer.
- FluidSynth without a loaded SoundFont receives MIDI events but produces silence. This is intentional; there is no substitute sound generator.

## FluidSynth and SoundFonts

FluidSynth is the only MIDI synthesizer used by the engine. The development package is a required dependency on linked platforms:

- Windows x86/x64 use the vendored FluidSynth 2.6.3 shared library, import library and headers in `src/ThirdParty/fluidsynth`. The runtime DLLs are copied next to the engine runtime.
- Linux, macOS and BSD builds require FluidSynth development files and `pkg-config` at configure time. The build links to the platform shared library.
- The vendored directory does not contain Windows ARM binaries. ARM presets compile against the vendored headers and load the ABI-3 `libfluidsynth-3.dll` at runtime. Deploy a matching ARM DLL for MIDI audio on those targets.

A General MIDI SoundFont is a separate asset and is not included in this repository. The engine searches, in order, the `BUILD_SOUNDFONT` environment variable, the supplied game-content directories, then common system locations such as `/usr/share/sounds/sf2`. A specific `.sf2` or `.sf3` file can also be loaded through the music API.

The startup log prints `Music: using sound font <path>` or `Music: silent (<reason>)`. The latter means either the FluidSynth runtime is unavailable or no usable SoundFont was found. SoundFonts have their own licensing terms; check the selected bank's license before redistributing it.

### Missing preset warnings

A message such as `fluidsynth: warning: No preset found on channel 0 [bank=0 prog=34]`
means the loaded SoundFont does not contain that exact bank/program preset. The
MIDI event is being delivered; FluidSynth simply has no matching instrument to
play for that channel. Repeated warnings can occur when a track selects a
missing preset more than once.

Duke3D tracks use several melodic programs in bank 0 and percussion presets in
bank 128 on MIDI channel 10 (channel index 9 in the warning). Use a complete
General MIDI SoundFont that includes the required melodic programs and drum kits. The engine does not remap missing
presets, because doing so would change the instruments written into the MIDI.

Check the `Music: using sound font <path>` startup message to see which file
was selected. Set `BUILD_SOUNDFONT` to the full path of the General MIDI
SoundFont you want to use to override automatic discovery. The environment
variable is checked before game-content and system SoundFont directories.

FluidSynth is licensed under LGPL-2.1. Keep its original third-party license notices and comply with its license when distributing the shared library or a build that uses it. See [the FluidSynth migration notes](FLUIDSYNTH_MIGRATION.md) for build details.
