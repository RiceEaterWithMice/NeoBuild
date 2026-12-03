> **Verification status correction — 2026-12-02:** This document's implementation claims are not confirmed by the current repository source tree. The inspected Duke3DReplaySystem.cpp writes the custom D3RP/.D3D event format; no BuildDemoSystem implementation or native DMO engine service was found in the current branch tree/search. Treat the DMO writer/reader described below as an unverified prior note, not an implemented feature, until actual source code and tests are located. The sample DMO files in screenshots/DUKE3D also report version byte 0 at offset 4; identify their source version before using them as Atomic v1.5 (BYTEVERSION 116) fixtures. See DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md for the current investigation and next steps.

# Duke3D native demo support — 2026-12-02

## Engine ownership

The engine-owned `BuildDemoSystem` manages two distinct formats:

- `.D3D`: NeoBuild's native input-event replay format, retained for engine
  regression traces and deterministic input replay.
- `.DMO`: the original Duke Nukem 3D v1.5 Atomic Edition single-player demo
  stream. This is not a renamed `.D3D` file.

The Options Record row and `duke_demo_record <name>` record both streams.
They are saved under `Demos/`. `duke_demo_stop` flushes both. The Options
row uses `menu_recording`. `duke_demo_play <name>` remains the event-replay
command; `duke_dmo_play <name>` plays a native Atomic DMO file.

BuildEngine keeps the demo service and filesystem alive until game modules
have shut down, so game shutdown can flush an active recording.

## Atomic Edition v1.5 file layout

The writer targets `BYTEVERSION == 116`:

- Four-byte little-endian tic count, then version byte, episode, level,
  skill, co-op/friendly-fire flags and player count.
- Original respawn/AI values, 16 fixed 32-byte player-name slots, autorun,
  128-byte board filename and one aim-mode byte per player.
- For single player, the header is 674 fixed bytes plus one aim-mode byte.

Each input record is 12 bytes in the 32-bit Watcom layout: signed angular and
horizon bytes, signed forward and strafe shorts, two alignment bytes, and a
32-bit action mask at offset eight. The alignment bytes are emitted as zero.

The fields correspond to Atomic's `avel`, `horz`, `fvel` and `svel`.
The latter two are already world-space X/Y movement values, not local forward
and strafe buttons. Recording rotates local movement into the Build world
before writing those fields; playback applies them as world movement vectors.

The `bits` member is the compact 32-bit wire action mask read by `PLAYER.C`,
not the 52-entry `FUNCTION.H` control enumeration. Single-player actions
include Jump (bit 0), Crouch (1), Fire (2), Aim Up/Down (3/4), Run (5),
weapon selection (8–11), Look Up/Down (13/14), Center View (18),
Holster (19), Inventory Left (20), Quick Kick (22), Inventory Right (27),
Turn Around (28), Open (29), Inventory (30), and Escape (31). Multiplayer
uses part of the upper region for synchronization data and is unsupported.

`GAME.C` records through a 2,520-entry `RECSYNCBUFSIZ`. Each full buffer
and the final partial buffer are separate `dfwrite` calls. Each call stores
its first input record verbatim and byte-deltas the later records against
their predecessor in that same call. The 16 KiB LZW work buffer splits a
call into blocks at the 16,380-byte uncompressed limit. The engine writer
follows those batch and block boundaries and emits the original raw-block
fallback form (`dictionaryCount == 0`), which the v1.5 decoder supports.
The engine reader also implements dictionary-coded LZW block decoding.

## Playback integration

The engine reads the header, validates the board filename, loads that board
(or derives episode/level when the name is empty), applies the recorded skill
and autorun during playback, and consumes controls at 26 tics per second.
The game maps Atomic's action bits and world movement vectors into its
current player and weapon systems. Recorded weapon selection, firing, open,
jump, crouch, running and inventory actions are forwarded into those systems.
Previous local difficulty and autorun settings are restored after the final
tic or when playback is stopped.

This is native file-layout support and a control-stream adapter, not a claim
that NeoBuild runs the original Build simulation. The current actor physics,
collision, weapon state, random stream and animation timing are not guaranteed
to reproduce an original demo exactly.

## Explicit limitations

- Only single-player DMO is accepted. Multiplayer/co-op streams are rejected.
- Automatic title-screen attract playback remains disabled. The consulted
  v1.5 source initializes `which_demo` to zero and comments on why automatic
  playback was disabled; playback is explicit with `duke_dmo_play <name>`.
- The writer uses raw fallback LZW blocks for compatibility. The reader
  supports compressed dictionary blocks, but the tests do not include an
  external compressed stock-demo fixture.
- The DMO round-trip regression test crosses the 2,520-tic flush boundary.
  Tests were added but no local compile or execution was performed here, and
  CI has not been awaited.

## Licensing

The engine service independently implements the documented file structure
and stream behavior. It does not copy original game source or binary demo
assets. Refer to the original source archive's GPL terms for that third-party
code; this implementation does not change those terms.


## Native DMO implementation update — 2026-12-03

The earlier verification warning above is superseded for the current PR #23 follow-up branch. A dedicated game-module codec and game-loop integration have now been added:

- New files: src/Games/Duke3D/Gameplay/Duke3DDmoSystem.h and .cpp.
- Atomic/registered v1.5 version 116 and VOLUMEONE/shareware version 27 are supported.
- Single-player headers and 12-byte input records are explicitly serialized/deserialized; byte order and alignment bytes are controlled rather than relying on compiler struct packing.
- 2,520-record recording batches use BuildLzwCompression::CompressRecords / DecompressRecords to preserve delta resets at the original dfwrite batch boundaries.
- Record menu saves Demos/menu_recording.DMO. Commands duke_dmo_record <name> and duke_dmo_play <name> expose native DMO. Custom D3RP/.D3D replay commands remain separate.
- Playback uses a 26 Hz tic accumulator and routes world-space fvel/svel movement through NeoBuild collision, adapting selected action bits to the existing player and weapon systems.
- Title idle attract logic attempts the conventional DEMO1/2/3.DMO files after 45 seconds. This is explicitly requested new behavior; original v1.5 GAME.C has automatic playback disabled by which_demo=0.

Tests added in Duke3DGameplayTests cover a 2,521-frame round-trip across the original batch boundary, header values, version 27 and 116, truncation/version-zero rejection, stock and secret-map header derivation, and 60Hz-to-26Hz sample timing. The repository's supplied sample DMO files have version byte zero and have not yet been identified as v1.5 version-27 or version-116 files. No known-good external stock demo fixture has yet been decoded by this implementation.

Important remaining limitations:
- Only one-player recordings are supported; multiplayer streams are rejected.
- The game module adapts input and movement to its own simulation; exact Build physics, weapon timings, actors, RNG and animation synchronization are not claimed.
- The full original action mask is not yet mapped. Open/Use, Center View, Turn Around, Holster and Quick Kick still need coverage.
- The attract attempt needs testing against genuine version-27/116 data and careful validation of playback exit/title return.
- The new codec and integration have not yet passed a complete CI matrix on the exact current PR head. The latest failures observed on earlier heads (missing cmath and nested menu parent restoration) have been corrected, and new runs must validate those corrections.

See DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md for the commit sequence, CI run IDs and next steps.
