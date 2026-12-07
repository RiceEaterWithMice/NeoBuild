# Duke3D sound effects and voice management

> This file describes implementation details and tests. Shared mixer status is in [ENGINE_PARITY.md](ENGINE_PARITY.md); Duke3D sound-trigger parity is in [GAME_MODULE_PARITY.md](GAME_MODULE_PARITY.md). PR #43's sound-bank work is merged.

## Current design

Sound effects and music are separate paths.

- The engine-owned `BuildAudio` service decodes uncompressed PCM WAV and
  Creative VOC assets and owns sound IDs, voice handles, priority, pitch,
  looping, volume and BUILD positional attenuation. Its default pool is 32
  voices. Backends that do not manage voices natively use the deterministic
  software mixer.
- `Duke3DSoundBank` owns Duke3D's sound-number and alias definitions. It loads
  explicit aliases from `DUKE3D.SOUNDS`, joins legacy `DEFS.CON` names to
  `USER.CON` sound records, and gives alias and numbered playback the same
  metadata and voice-management rules.
- Standard MIDI music is handled separately by `BuildMusic` and the required
  FluidSynth backend. This work does not add or substitute a synthesizer.

When OpenAL Soft is the active backend, each active mono effect voice gets
its own OpenAL source. The decoded PCM is uploaded once to a shared OpenAL
buffer and can be used by several voices at the same time. Stereo sound assets
use a pair of mono buffers and sources so their original left and right
channels are retained. Each source has its own gain, pan, pitch, playback
position and loop state. The backend applies BUILD's existing distance and
pan calculations explicitly and disables OpenAL distance rolloff, so the
engine does not accidentally apply two different attenuation curves. Voice
priority, stealing, IDs and callbacks remain owned by `BuildAudio`.

The OpenAL worker thread owns the context and all OpenAL calls. The game thread
submits snapshots of the active voice state; it never makes OpenAL calls or
shares a current context with the audio thread. Natural source completion is
reported back through `BuildAudio::Update()`, which delivers the normal
voice-finished callback.

When the device exposes `ALC_EXT_EFX`, the backend creates an EFX reverb effect
and auxiliary send slot and connects each effect source to it. The existing
0–255 reverb amount controls the wet send level, and the reverb delay setting
controls the early-reflection delay. The music stream is also connected to the
same effect slot. Devices without EFX still use independent OpenAL sources,
but those sources play dry; no alternate software effect implementation is
silently substituted in the native-source path.

FluidSynth remains the only MIDI synthesizer. Its generated PCM is streamed
through a dedicated OpenAL source, separate from the effect sources. OpenAL
Soft is an audio output and voice playback backend, not a replacement for
FluidSynth or the MIDI event system. The SDL2 and null backends continue to
use the engine's software mixer and software reverb for deterministic
offline rendering and headless tests.

On Windows x86/x64, CMake copies the matching `soft_oal.dll` beside the
runtime. Windows ARM builds can load a matching `soft_oal.dll` when one is
deployed beside the host. Linux and BSD builds load the system OpenAL Soft
runtime; macOS builds load the Homebrew OpenAL Soft library. If the runtime or
an output device is unavailable, the existing null backend keeps headless and
device-less execution silent instead of preventing the engine from starting.
Keep the upstream OpenAL Soft notices from `src/ThirdParty/openal-soft/COPYING` and `LICENSE-pffft` when packaging or distributing the bundled Windows runtime.

No original sound recordings, SoundFonts or other commercial game assets are
stored in the repository. Runtime assets remain user-owned game data.

## Definition sources

### Legacy numbered sounds

The sound bank reads direct `define NAME number` records from `DEFS.CON` and
matching `definesound NAME filename pitch_min pitch_max priority flags
volume_adjustment` records from `USER.CON`. Sound numbers in the legacy table
are limited to 0–449. Filenames are resolved relative to the mounted game data
and must be available as loose files or group entries.

The parser removes trailing `//` and `#` comments. It reads the sound
definition records themselves; it is not a replacement for the full CON
preprocessor, include system or gameplay script runtime.

### Explicit alias manifest

Each non-comment row in `DUKE3D.SOUNDS` has this form:

```text
alias relative_asset_path [pitch_min pitch_max priority flags volume_distance_adjustment]
```

For example:

```text
pistol_fire Sounds/pistol.wav -100 100 120 0 -32
enemy_pain Sounds/pain.wav 0 0 80 4 0
```

The metadata columns are optional as a group. When omitted, a recognized alias
inherits its matching legacy `USER.CON` definition when one is available.
Explicit metadata in the manifest takes precedence. An unrecognized custom
alias without metadata uses the default pitch, priority and flag values.

Manifest paths must be relative and cannot contain a `..` component. WAV and
Creative VOC assets are supported by the engine decoder.

## Metadata fields

| Field | Meaning |
| --- | --- |
| `pitch_min`, `pitch_max` | Pitch offset in cents. A random value is selected from the half-open interval `[min, max)`; equal values mean a fixed offset. 1200 cents is one octave. |
| `priority` | Per-voice priority in the range 0–255. Larger values can replace smaller-priority voices when the mixer is full. |
| `flags` | Original sound-definition bit field; see below. |
| `volume_distance_adjustment` | Signed offset applied to the source distance before conversion to the 0–255 positional attenuation scale. It is not a gain or percentage. |

### Sound flag values

| Bit | Behavior |
| ---: | --- |
| `1` | Loop the sound. An active loop cannot be started again as a duplicate. |
| `2` | Reserved in the Atomic 1.5 `SOUNDS.C` playback path. The bit is preserved as metadata, but does not classify a marker or mute ordinary sound playback. The ambience option controls voices started explicitly by map ambience events. |
| `4` | Player voice. Both playback paths respect the Duke Talk/voice setting. Positional `xyzsound` calls share one active player-voice channel, as in Atomic 1.5. |
| `8` | Parental-lock sound. It is blocked while Parental Lock is enabled. |
| `16` | Global-distance behavior: after the positional range test, the final sound distance is set to zero while direction/panning is retained. In `MUSICANDSFX`, it also skips the first `lotag` sample on sector activation. It is not a periodic or sector-random playback flag. |
| `128` | DukeTag/direct `sound()` path. A positioned call carrying this bit plays without positional distance or panning and is not added to `SoundOwner`; its initial `xyzsound` check still sees the existing owner count. |

Flags are tested as bits and may be combined. Bit 1 loops a positioned sound
and prevents a second positional loop of the same number; direct `sound()`
playback can still start additional instances. Bit 2 is retained without
inventing an Atomic playback meaning. Bit 16 changes distance and the first
half of the `MUSICANDSFX` activation sequence.

## Playback behavior

### Positional voices

`PlayAt` and `PlayNumberedAt` take a source position and sector. They calculate
relative bearing against the current listener camera and use
`BuildAudio::ComputePan3D` for stereo position and distance falloff.

The current source-based rules include:

- Build-unit 3D distance, including the original vertical-distance scale;
- minimum audible distance and maximum range rejection;
- the legacy signed distance adjustment;
- a small distance increase when the source and listener cannot see each
  other through the sector geometry;
- the original short-range cap for the known explosion sound numbers;
- underwater pitch handling for positioned non-voice sounds and explosions;
- global-distance sounds that keep directional panning but do not fall off with
  distance.

The implementation uses NeoBuild's floating-point world coordinates and
geometry visibility service. It is source-referenced behavior, not a claim that
the output is already sample-identical to the original mixer.

### Voice management
The bank temporarily sets the engine effects mixer to the original eight-voice
DOS default when Duke3D starts. It remembers the engine's previous limit and
restores it when the game module shuts down, so loading Duke3D does not leave a
global audio setting behind for the next game module.


The Duke3D sound bank tracks live mixer handles, their number/alias, source
owner, metadata and positional state. It subscribes to mixer voice-finished
events and removes the exact voice reported by each event. Numbered sprite
sounds update the ordered SoundOwner count in event-delivery order, even when
voices finish in a different order from the order they were started. The
game session delivers these events before its fixed gameplay updates.
`stopenvsound` waits for the matching voice's completion event to release its
owner slot; `stopsound` keeps its explicit final-slot stop behavior. The bank
also updates the pan of active positional emitters and can stop one
managed voice without stopping unrelated sounds.

Positioned `xyzsound` calls check the existing owner count before playback and
reject a call when four instances of one sound number are already active.
DukeTag-flagged calls take the direct `sound()` branch after that check and do
not add an owner entry or consume a slot themselves. For ordinary positioned
calls outside map emitters, a repeated call checks the first recorded owner;
when that owner matches, or when more than one instance already exists, the
most recently started voice is stopped before the new one is created. This
replacement rule normally keeps non-ambient positioned sounds below the
four-instance ceiling. Map-driven `MUSICANDSFX` playback skips that replacement
rule but still uses the four-instance limit, allowing four marker-radius
instances to overlap. Direct non-positional `sound()` calls use the engine-wide
voice pool instead of the positional per-sound count. The player-voice bit mutes both paths when Duke
Talk is disabled; positioned player-voice calls also share the original single
active voice channel.

### Gameplay integration

The current integration routes the following through the managed sound bank:

- actor pain and death from the actor sprite position;
- enemy projectile fire from its owning actor and projectile impacts from their resolved hit position;
- hitscan impacts from the geometry hit position;
- projectile explosions from the projectile position;
- map `MUSICANDSFX` sounds from the marker position and sector, using the
  original activation state: first play the `lotag` sample (unless bit 16 is
  set), then play the `hitag` sample on the next sector activation and stop
  the appropriate previous voice; sector lotag 22 retains its special
  one-way behavior;
- successful world tag operations notify the map-event system, which finds
  affected sectors and advances their `MUSICANDSFX` markers;
- active marker-owned voices continue to follow their source sprite and apply
  the marker's `hitag + 1` attenuation rule when the sector tag permits it.

Menu and local player cues continue to use direct alias playback. The existing
CON/script, actor and world-interaction systems are still incomplete, so this
does not yet mean every original `xyzsound`, `sound`, scripted sound event or
map-specific sound has been reproduced.

## MIDI music remains separate

`BuildMusic` already parses Standard MIDI Files and sends note, controller,
program and pitch-bend events to FluidSynth. `DUKE3D.MUSIC` selects tracks by
map; the shareware Episode 1 mapping is available when the manifest is absent.
FluidSynth remains the only synthesizer. A missing runtime or SoundFont does
not trigger another synthesis implementation. See
[`DUKE3D_MUSIC.md`](DUKE3D_MUSIC.md) and
[`FLUIDSYNTH_MIGRATION.md`](FLUIDSYNTH_MIGRATION.md).

## Validation

The new Duke3D gameplay tests use a synthetic PCM WAV and temporary
`DUKE3D.SOUNDS`, `DEFS.CON` and `USER.CON` data. They cover:

- parsing and rejecting malformed metadata and preserving all six flag values;
- joining a numbered definition to an alias and inheriting its metadata;
- overriding inherited metadata from the explicit alias manifest;
- creating and updating a positioned alias voice, replacing the previous voice
  for the same source owner, and enforcing the four-positioned-instance limit
  per sound number without counting direct `sound()` voices;
- player-voice channel, parental-lock and ambience gating;
- ambient overlap limits and duplicate loop suppression;
- the three-step `MUSICANDSFX` lotag/hitag activation sequence, including the loop-sound stop rule;
- replacing a lower-priority voice when all eight Duke3D mixer voices are occupied;
- applying the eight-voice limit on startup and restoring the engine's previous limit on shutdown.

Existing engine audio tests continue to cover WAV/VOC decoding, software mixing,
pitch, looping, pan and voice-priority behavior. These tests do not replace
runtime validation with real shareware, registered and Atomic data sets or
matched captures from the original executable.

## Remaining work

- Validate the alias mapping and every numbered sound across shareware 1.1,
  registered 1.3D and Atomic 1.5 data.
- Compare positional range, bearing, occlusion, underwater pitch and volume
  against recordings from the reference executable.
- Audit all actor, CON, map, weapon, menu and title events as the CON runtime
  and actor behavior become more complete.
- Compare the `MUSICANDSFX` `T1`/lotag/hitag transitions against original maps in shareware 1.1, registered 1.3D and Atomic 1.5, including sector lotag 22, zero-sound IDs, bit-16 starts and out-of-range hitag values.
- Compare MIDI track selection, timing and timbre with the intended original
  music setup and an appropriately licensed General MIDI SoundFont.

Source consultation boundaries are documented in GAME_MODULE_PARITY.md and LICENSING.md. Original Duke3D source,
CON scripts and commercial game assets are not copied into this implementation.
