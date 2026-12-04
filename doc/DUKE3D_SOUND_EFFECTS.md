# Duke3D sound effects and voice management

## Current design

Sound effects and music are separate paths.

- The engine-owned `BuildAudio` service decodes uncompressed PCM WAV and
  Creative VOC assets, mixes software voices, supports per-voice volume/pan,
  pitch, looping and priority, and can steal a lower-priority voice when its
  configured voice pool is full. Its default pool is 32 voices. It also provides
  3D stereo panning and reverb.
- `Duke3DSoundBank` owns Duke3D's sound-number and alias definitions. It loads
  explicit aliases from `DUKE3D.SOUNDS`, joins legacy `DEFS.CON` names to
  `USER.CON` sound records, and gives alias and numbered playback the same
  metadata and voice-management rules.
- Standard MIDI music is handled separately by `BuildMusic` and the required
  FluidSynth backend. This work does not add or substitute a synthesizer.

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
| `2` | `MUSICANDSFX` radius-emitter eligibility. The map-event system uses it to play the sound while the player is inside the marker radius; it does not mute ordinary alias or direct playback. |
| `4` | Player voice. Both playback paths respect the Duke Talk/voice setting. Positional `xyzsound` calls share one active player-voice channel, as in Atomic 1.5. |
| `8` | Parental-lock sound. It is blocked while Parental Lock is enabled. |
| `16` | Global-distance behavior: after the normal positional range test, the final sound distance is set to zero while direction/panning is retained. For `MUSICANDSFX`, this also skips marker-radius scaling and selects sector-random playback. |
| `128` | DukeTag/direct `sound()` path. A positioned call carrying this bit bypasses positional distance, panning and per-sound positional voice limits. |

Flags are tested as bits and may be combined. Bit 1 loops a positioned sound
and prevents a second positional loop of the same number; direct `sound()`
playback can still start additional instances. Bit 2 enables marker-radius
playback; bit 16 enables independent sector-random playback. A marker may use
both bit 2 and bit 16, so both MUSICANDSFX behaviors can run at the same time.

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

The Duke3D sound bank tracks live mixer handles, their number/alias, source
owner, metadata and positional state. It prunes handles stolen or completed by
the engine, updates the pan of active positional emitters, and can stop one
managed voice without stopping unrelated sounds.

Positioned `xyzsound` calls accept at most four active instances of one sound
number. Outside map emitters, a repeated call checks the first recorded owner;
when that owner matches, or when more than one instance already exists, the
most recently started voice is stopped before the new one is created. This
ordinary replacement rule normally keeps non-ambient positioned sounds below
the four-instance ceiling. Map-driven
`MUSICANDSFX` playback skips that replacement rule but still uses the
four-instance limit, allowing four marker-radius instances to overlap. Direct
non-positional `sound()` calls use the engine-wide voice pool instead of the
positional per-sound count. The player-voice bit mutes both paths when Duke
Talk is disabled; positioned player-voice calls also share the original single
active voice channel.

### Gameplay integration

The current integration routes the following through the managed sound bank:

- actor pain and death from the actor sprite position;
- enemy projectile fire from its owning actor and projectile impacts from their resolved hit position;
- hitscan impacts from the geometry hit position;
- projectile explosions from the projectile position;
- map `MUSICANDSFX` radius-triggered sounds from marker position and sector
  (the sound's loop bit decides loop versus one-shot playback), plus independent
  sector-random sounds played through direct centered playback;
- moving range-loop emitters update their pan as the listener or source moves.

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
- replacing a lower-priority voice when all 32 engine voices are occupied.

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
- Verify exact loop/ambient lifecycle and voice-channel replacement behavior
  in maps that use dense `MUSICANDSFX` markers.
- Compare MIDI track selection, timing and timbre with the intended original
  music setup and an appropriately licensed General MIDI SoundFont.

Source consultation is documented in
[`DUKE3D_PARITY_AUDIT.md`](DUKE3D_PARITY_AUDIT.md). Original Duke3D source,
CON scripts and commercial game assets are not copied into this implementation.
