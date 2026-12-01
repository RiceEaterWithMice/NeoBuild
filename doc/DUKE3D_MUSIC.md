# Duke3D map music manifest

The Duke3D game module can play Standard MIDI files through the engine's built-in `BuildMusic` software synthesizer. Map music is selected by the required text manifest named `DUKE3D.MUSIC`.

Place `DUKE3D.MUSIC` next to the other loose game data files or inside the mounted `DUKE3D.GRP` archive.

## Format

Each non-comment row contains two whitespace-separated fields:

```text
# Map file       MIDI path, relative to the mounted game data
E1L1.MAP         MUSIC/YOUR_TRACK_FOR_E1L1.MID
E1L2.MAP         MUSIC/YOUR_TRACK_FOR_E1L2.MID
```

The map field is matched case-insensitively by filename stem, so `E1L1`, `E1L1.MAP`, and `e1l1.map` all identify the same map. The MIDI path must be relative; absolute paths and paths containing a `..` component are rejected. The MIDI file can be a loose file or a file inside the mounted group archive.

The game starts the mapped track when a map starts, loops it, pauses/resumes it with the pause menu, and stops it when returning to the main menu. The module fails startup when the manifest is missing, and fails map startup when the selected map has no entry. Every path declared in the manifest is checked at initialization; a missing or invalid MIDI file is fatal.

## Notes

- There is deliberately no hard-coded map-to-track table. The screenshots do not establish which MIDI file belongs to a particular map, and choosing an arbitrary track would be misleading.
- The engine parser supports Standard MIDI Files with PPQN timing (formats 0, 1, and 2); it uses the built-in synth, not the original hardware OPL/General MIDI device emulation.
- The module validates every declared MIDI path when it initializes, then validates the selected map entry when a map starts.
