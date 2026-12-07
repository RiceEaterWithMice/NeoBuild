# Engine parity

Last updated: 2026-12-05

## Scope

This document scores only the shared BuildEngine runtime and host services against the original BUILD engine. It does not score Duke3D, KenBuild or another game's rules. Game-specific behavior belongs in GAME_MODULE_PARITY.md.

**Overall status: substantial BUILD-style engine foundation; not 1:1 BUILD parity.**

NeoBuild deliberately replaces the old global BUILD.H API with owned C++ objects, a host executable and loadable game modules. Some components port BUILD concepts; others are new implementations where the supplied source had stubs or where the project chose a modern interface.

## Engine architecture

- BuildEngineRuntime owns the world and shared systems.
- BuildEngine is the host. It owns the application loop, native window/context, OS event pump, input translation, frame timing and presentation.
- BuildGameSDK exposes a restricted C++ API. Game modules receive engine service objects through typed imports and do not own the host window or GL context.
- BuildGameModule loads a game DLL/shared library through the versioned BuildGame_GetAPI entry point and checks the SDK API version.
- Engine services include filesystem/GRP access, compression, maps, ART/assets, palette, geometry/collision, visibility, renderer interfaces, view commands, sprites, audio/music, timers, cache, networking, ANM and DMO.
- The OpenGL 3.3 core renderer is optional. SDL2 is the window/input integration. Headless configurations are supported for tests and platform builds.

This architecture is intentionally not a drop-in replacement for the original global BUILD API or executable ABI.

## Engine subsystem status

| Area | Current implementation | Status against original BUILD |
|---|---|---|
| Host and module boundary | Standalone host, shared runtime, versioned game SDK, typed imports/exports, explicit module lifetime | **Implemented project architecture.** This is a new modular architecture, not original BUILD ABI compatibility. |
| World and data ownership | Per-engine BuildWorld, fixed-width map records, owned sprites and subsystem objects | **Implemented foundation.** Original global arrays and linked-list index semantics are intentionally not retained. |
| Filesystem and GRP | Loose files, GRP mount/unmount, directory parsing, case-normalized lookup, mount priority and archive reads | **Implemented subset.** Full legacy file-handle/API compatibility is not a goal. |
| Compression | Bounded BUILD LZW decode, 16 KiB record framing and delta-record streams; raw-form block writing | **Partial.** The writer does not generate dictionary-compressed LZW output; corpus-wide edge compatibility is not established. |
| Maps, ART and palettes | BUILD v7 map load/save, ART v1 tiles/metadata/animation, palette/shade/translucency tables, lookup remaps and brightness rebuilding | **Implemented subset; corpus verification remains.** Map loads are validated and transactional. All six supplied KenBuild maps were reported to round-trip byte-identically. |
| Geometry and collision | Sector/wall queries, slopes, cansee, hitscan, clipmove/pushmove-style movement, Z range and sprite collision | **Partial; not bit-exact.** NeoBuild uses floating-point geometry and swept-radius approximations rather than original fixed-point clipping arithmetic. |
| Portal visibility and renderer | OpenGL 3.3 core sector surfaces, wall bands, masked walls, sprites, parallax, portal scissor spans and overlays; floor/ceiling texture swap, flips, smoosh and first-wall relative alignment; wall repeat, pan, flip and sector-anchor mapping | **Partial; not bit-exact.** The visibility scanner is a new per-column interval solver, not the original BUILD VSP/most-buffer/wall-bunch renderer. Wall UV scaling, panning and upper/lower/masked-wall anchors now use the BUILD wall texture coordinate rules. Portal step faces are selected from the camera-facing paired wall and are generated for either floor/ceiling height direction, so the visible side is not lost behind the neighboring sector's portal clip. Remaining cstat/clipping cases and live output still need matched reference comparisons. Portal clipping preserves fractional near-plane heights and rounds aperture bounds outward so shared surface edges are not clipped inward as the camera moves. Each pixel column is clipped over its whole width, not its left edge, so slanted portal edges no longer drop a one-pixel staircase of the neighbouring sector (a strafing capture of the E3L1 plaza went from 391 to 58 background pixels over 70 positions). A sector's scissor rectangles are merged into at most six non-overlapping vertical bands, because the renderer submits the sector once per rectangle; the depth buffer resolves the extra area. Portal wall faces between a sloped and a flat neighbour plane are split where the planes cross instead of drawn as one twisted quad. The per-frame visibility reset and rectangle build skip sectors that were not visible, and each sector's outline and ear-clip triangulation is cached by a wall-position signature instead of rebuilt on every draw (release main-thread CPU in the E3L1 plaza about 10 ms to 7 ms per frame, output pixel-identical). Local software-GL capture only; no real-GPU comparison. Sector surfaces are ear-clipped when the triangles cover the outline exactly; outlines that touch themselves (E1L1 has about a dozen, for example sectors 93, 120 and 315) and sectors with inner contours go to the GLU tessellator. The non-GLU fallback still clips only the largest contour, so self-touching outlines and holes can render with missing or extra area when GLU is unavailable. A live capture comparison of the E1L1 plaza gaps is still outstanding. |
| 2D view and automap | Queued bitmap text, rotated tiles, clipped lines, automap geometry and BMP screenshot readback | **Partial.** Classic scaling, font, clipping and viewport edge behavior still need comparison. |
| Audio service | WAV/VOC decoding and per-voice state; SDL2/null software mixing; OpenAL Soft native source per mono effect voice (paired sources for stereo assets), per-voice gain/pan/pitch/loop/priority and optional EFX reverb; Standard MIDI through required FluidSynth on a separate stream | **Implemented service; original mixer parity unverified.** Native OpenAL sources and EFX are implemented, but source-limit behavior, sample/pan equivalence, reverb response and exact MultiVoc output have not been compared end to end. Devices without EFX play native effects dry. |
| ANM service | Bounded LPF/ANIM decoder and indexed-image playback for the 320x200 Duke3D profile | **Implemented supported profile; real-asset verification outstanding.** Tests use synthetic files; commercial LOGO.ANM is not included. Game-specific decisions remain in the game module. |
| DMO service | Engine-owned single-player DMO recording/playback, bounded records and compression; the custom .D3D replay was removed | **Partial.** The newer single-player layout is implemented for version bytes 117 (retail Atomic, matching the consulted source's BYTEVERSION and the supplied retail DEMO1/2/3) and 28 (VOLUMEONE), with the earlier 116 and 27 values still readable. Its input record is the packed 10-byte layout (i8 turn, i8 look, i16 forward, i16 sideways, u32 bits); the three retail demos decode to exact tic counts (2706, 3936, 3237) in 2,520-record LZW batches. The early 1.0/1.1 layout (9-byte header detected structurally, 10-byte records, `BuildLzwCompression::Format::Early` blocks) is read for playback only; the three supplied demos decode to their exact tic counts. Its record layout (i8 turn, i8 horizon, i16 forward, i16 sideways, u32 bits) is inferred from the samples, and zero/multi-level tic counts and action-bit meanings are unverified. Legacy streams are delivered at 30 tics per second (`TakePlaybackTics`), from the consulted v1.5 source's TICRATE/TICSPERFRAME of 120/4 (not confirmed for the 1.0/1.1 files); the newer-layout path still uses 26 Hz, which disagrees with that constant and should be re-checked. The synthetic test fixture was produced with a port of the compressor from the consulted source archive (behavioral reference, not clean-room). Input playback is not deterministic original-Build simulation. |
| Networking | Reliable UDP header, CRC-16, sequence/ack tracking, batching, retransmission, ordered receive and timeouts | **Partial; interoperability unverified.** Local loopback passes; an original BUILD peer, packet loss, NAT and full multiplayer sessions are not validated. |
| Cache and timer | Owned byte LRU cache; monotonic clock and callback scheduler | **Modern replacements.** They do not preserve the old cache pointer/lock allocator or global timer ABI. |
| Mirrors and voxels | New planar mirror render pass; KVX parser, mesh builder and OpenGL drawing | **New/partial features, not a full port.** The supplied voxel load/draw functions were stubs. KVX face orientation/scaling and real-GPU output need reference assets and hardware validation. |
| Platform support | Windows, Linux, macOS and BSD workflows across selected x86/x64/ARM targets | **Build support, not parity.** Some jobs are headless or emulated; CI does not prove every physical device/driver path. |

## What passing tests proves

The repository's tests cover the implemented service contracts: GRP/filesystem, compression records, ART, palette/tables, map validation/round trips, geometry/collision cases, timer/cache behavior, audio decoding/mixing, networking loopback, mirror/voxel ownership, ANM synthetic fixtures and DMO synthetic fixtures.

Those are useful regression gates. They do not prove pixel-identical rendering, exact fixed-point collision, original sound synthesis, original peer interoperability or every corner case in the original BUILD implementation.

A successful build, CTest run or game-module smoke test is engineering validation, not an original-engine parity result. A game module loading a map does not prove engine or game parity.

## Remaining engine work

1. Add reference fixtures and matched captures for canonical BUILD maps: portals while moving, slopes, floor/ceiling texture orientation, masked walls, sprites, cstat combinations, palette effects, mirrors, voxel assets and sectors with inner contours/holes on both GLU and non-GLU renderer paths.
2. Compare collision traces against the original fixed-point routines; document exact supported behavior and resolve important deviations.
3. Confirm the 1.0/1.1 DMO tic rate, zero/multi-level tic-count behavior and action-bit meanings against original behavior, then compare simulation playback of the three demos. The file reader itself is done.
4. Verify later DMO layouts against known-good original fixtures beyond the three decoded retail demos; the generated tests are not external golden fixtures, and decoded playback has not been compared with original behavior.
5. Compare audio mixer/pitch/output behavior and networking against original references where that compatibility is required.
6. Validate SDL2/OpenGL paths with real supported operating systems, drivers and GPUs; keep headless/emulated CI results labelled as such.

Do not move Duke3D-specific sound IDs, menu rules, actor logic or player rules into the engine to make the game scorecard look better.
