# ANM format decoding and engine playback

## Ownership

The engine owns reusable ANM support in two layers:

- BuildAnmAnimation in src/Engine/Resources parses the LPF/ANIM container
  and decodes RunSkipDump frame deltas into an 8-bit indexed image.
- BuildAnmPlayer in src/Engine/Systems loads a named resource through
  BuildFileSystem, owns the current decoded frame and playback clock, and
  submits indexed frames through BuildViewSystem.

BuildEngine owns and initializes the player. The decoder's 64-KiB work buffer
is allocated on demand after a valid animation is loaded, rather than being
embedded in every BuildEngine instance. The buffer is reused between loads.
 It is available to the host
through BuildEngineImports / BuildEngineExports and to game DLLs as
BuildGameImports::animations. Game code chooses which animation to play
and owns game-specific sound cues and transitions. BuildApplication
advances the player once per host frame and renders it after the game callback.

This keeps ANM decoding and presentation in the engine without moving Duke3D
menu, sound or startup policy into the host.

## Supported file profile

The decoder accepts the LPF/ANIM profile used by the Duke3D logo path:

- LPF signature and ANIM content type.
- 320x200, 8-bit indexed pixels, a 256-entry BGR palette and sixteen 8-byte
  palette-cycle metadata records.
- RunSkipDump compression and one bitmap record per frame.
- A little-endian large-page descriptor table. The first page begins after
  the declared table capacity; subsequent large pages are 64 KiB apart.
- Exactly 256 descriptor slots, at most 256 pages and 65,535 logical records, with a 64 MiB input limit.

The descriptor table defines each page's logical first record, record count,
and payload byte count. Each physical page repeats that six-byte descriptor
before its two-byte pad; the engine checks that copy against the table before
reading the payload. Pages can be stored out of logical frame order. The
continuation flags identify a record split across adjacent pages; the engine
joins those fragments before interpreting the record header.

## Delta and playback rules

Each non-empty frame record contains a four-byte record header followed by a
RunSkipDump stream. The decoder handles short and long dump, run and skip
operations. Every input read and every image write is bounds checked. The
destination is the actual 320x200 (64,000-pixel) image, not the larger
64-KiB scratch-buffer allocation.

A zero-length record holds the previous image. A long RunSkipDump operation with an actual 16-bit zero word ends the record.
Zero-count short/long run values preserve the original 65,536-pixel sentinel
semantics, and a zero-count long dump reads exactly 65,536 bytes. Synthetic
tests split that long-dump record across two large pages. The final animation record is a loop delta, not a displayed
frame, only when both hasLastDelta and lastDeltaValid are set.

The 128-byte cycle block is decoded into sixteen metadata records
(first word, rate, flags, low index and high index). It is not applied to the
displayed palette. This is intentional Duke3D compatibility: original
ANIMLIB skips this block, MENUES.C installs the 768-byte palette once before
the frame loop, and does not update it while playing. Duke3D's animation
documentation also describes the ANM palette as constant for every frame.
Synthetic tests use active forward/reverse cycle flags and verify the
metadata survives loading while the displayed palette remains byte-for-byte
unchanged across playback.

The player uses the header's declared frame rate. It does not invent a
fallback rate for a malformed header. The player has explicit Stopped,
Playing, Finished, Skipped and Failed states. A missing resource, invalid
container, malformed frame or unavailable view reports failure to the caller.
The indexed image is aspect-preserved and centered; palette index 0 is drawn
behind it across the viewport so any pillarboxing uses the animation palette.

## Game-module integration

Duke3D uses imports.animations->PlayResource("LOGO.ANM") for registered
and Atomic startup. Shareware continues to use its ART-card sequence. The
game module plays the Duke-specific first-frame fly-by and frame-19 bomb
sounds, forwards a key/mouse skip to the player and returns to its existing
DREALMS/title sequence when playback finishes or fails.

No animation bytes or frames are committed. Both engine and Duke3D tests
construct their ANM and GRP fixtures from synthetic bytes at test time.

## Test coverage

TestAnmAnimation checks:

- Valid header, descriptor bounds and palette conversion.
- Matching page-header copies and rejection of mismatched copies.
- Zero-length held frames and valid loop-delta handling.
- Short/long RunSkipDump operations, including long skip/dump/run and zero-count
  65,536-byte run/dump sentinels.
- Backward frame seeking, truncated files and invalid page byte counts.
- A record split across two physical pages and reassembled in logical order.
- The final loop-delta record is applied to the previous decoded image; the fixture checks the exact pixels it rewrites rather than assuming a partial delta reconstructs the whole first frame. The playback frame count excludes this record.

TestAnmPlayer mounts a synthetic GRP containing LOGO.ANM, checks
resource lookup, frame timing, indexed background/frame overlay submission,
completion, skipping, missing-resource failure and stop/reset behavior.
Duke3D registered/Atomic module smoke tests exercise the startup path with
synthetic files only.

## Recording-based visual validation

Use [the video evidence analysis workflow](VIDEO_ANALYSIS_WORKFLOW.md) primarily
to showcase the recorded startup progression: Nuke logo -> 3D Realms ->
title-card intro. Its annotated replay and timestamped storyboard make the
handoffs and any blank, corrupted or repeated frames easy to review. The
secondary technical output can help locate suspicious timestamps or audio
events. Extracted PNGs are decoded video frames, not the original ANM
image/palette data. Exact parity still requires testing with user-owned
registered/Atomic game data and comparing the engine output with the original
executable under matched conditions.

## Known limits

The repository does not contain the commercial Duke3D LOGO.ANM file.
Real-asset visual, palette and timing comparison remains outstanding.
Palette-cycle metadata is preserved and exposed for tools, but intentionally
not animated to match original Duke3D. DeluxePaint-style color rotation would
be a separate, non-parity playback option. The implementation is restricted to the 320x200 256-colour RunSkipDump profile described above;
other ANM variants and external golden-file compatibility are not claimed.

Build and CTest must pass on the exact PR head across the repository's
supported CI platform matrix before this work is considered validated.
