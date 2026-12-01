# Port status from the supplied BUILD(1).CPP / BUILD(1).H

The old global API is intentionally not retained. This table tracks migration of implemented behavior into owned C++ subsystem objects, not compatibility wrappers.

| Original area | New owner | Status |
|---|---|---|
| BUILD sector/wall/sprite records and renderer globals | `BuildWorld` and owning modules | Data is represented with fixed-width types and per-engine ownership. No old global arrays or global renderer state. |
| `initgroupfile`, GRP directory parsing, `kopen4load` / `kread` behavior | `BuildFileSystem` | Loose-file access, GRP mount/unmount, directory parsing, reverse mount priority, normalized names and archive entry reads implemented. Numeric legacy file handles removed. |
| `compress`, `uncompress`, `kdfread`, `dfread`, `dfwrite` | `BuildLzwCompression` | Bounded LZW decoder, raw-form block encoding, 16 KB framing and delta-coded record streams implemented. Dictionary-compressed output is not generated because the supplied `compress` routine writes raw-form records. |
| `loadpics`, `loadtile`, ART v1 parsing | `BuildArtManager` / `BuildAssetManager` | ART header/directory parsing, column-major pixels, tile metadata/animation, single and sequential archive loading, transactional commit, region/rotation operations and animation stepping implemented. |
| `loadboard`, `saveboard` | `BuildMapManager` | BUILD v7 field-by-field little-endian load/save with validation and transactional map replacement. Sprite records are 44 bytes including the padding byte after `clipdist`; earlier code omitted it, so no original map with sprites could load. All six original KenBuild maps now load and re-save byte-identically. Other world assets and tables are preserved. Mirror surface registrations are reset after a successful map replacement. |
| `loadtables`, `loadpalette`, `LOOKUP.DAT` remaps | `BuildAssetManager` / `BuildPaletteManager` | Tables, fallback tables, base palette, shade ramps, translucency, lookup remaps, brightness rebuilding and nearest-color lookup implemented. Runtime tint-generation parity and rare palette behavior still need game-data comparison. |
| `inside`, `updatesector`, slope queries, `getangle` | `BuildGeometry` | Point-in-sector, sector search, sector-of-wall, slope surface queries, angle and wall geometry helpers implemented. |
| `wallfront`, `spritewallfront`, rotate/drag point, align slopes, clip box, mirror camera transform | `BuildGeometry` | Typed geometry methods implemented and unit tested. |
| `cansee`, `hitscan`, `clipmove`, `pushmove`, `getzrange`, `nextsectorneighborz` | `BuildGeometry` / `BuildCollision` | Portal ray visibility; wall/plane/face/wall/floor sprite hitscan; swept-radius clip/push movement; vertical range and neighboring-sector Z implemented. Floating point approximations remain; not bit-exact fixed-point parity. |
| `scansector`, `drawrooms`, `drawalls`, `drawmasks` | `BuildPortalVisibility` / `BuildOpenGLRenderer` | Per-column multiple-interval portal visibility, scissor rectangles, visible sector rendering, sky, wall bands, separate masked-wall pass and sprites implemented. This is not the original VSP/most-buffer/wall-bunch renderer. |
| Sprite intrusive sector/status lists | `BuildSpriteSystem` / `BuildWorld` | Owned sprite storage with create/get/destroy/update methods. Original linked-list index semantics intentionally removed. |
| `rotatesprite`, `printext`, 2D lines, automap, screenshot readback | `BuildViewSystem` / `BuildOpenGLRenderer` | Overlay command queue, clipped lines, bitmap-font text, rotated tile draws, grid/map geometry, sprite/player markers and 32-bit BMP capture implemented. Exact classic 2D scaling/font/clip semantics still need comparison. |
| `preparemirror`, `completemirror` | `BuildGeometry` | Camera reflection across a wall implemented. The supplied `completemirror` only resets a flag; there was no complete recursive mirror renderer to port. |
| Planar mirror surfaces/rendering | `BuildMirrorSystem` / `BuildOpenGLRenderer` | New native mirror feature implemented: per-wall registration, reflected camera, mirror-plane clip, per-mirror render texture, non-recursive reflection pass and wall composite. Only the target mirror is skipped in its own reflection pass; other mirrors render as ordinary wall geometry. Uses `glCopyTexSubImage2D`, not FBOs. Requires real Windows/GPU visual validation. |
| `qloadkvx`, `drawvox`, voxel helpers | `BuildVoxelLoader`, `BuildVoxelMeshBuilder`, `BuildVoxelSystem`, `BuildOpenGLRenderer` | The supplied function bodies are stubs, so this is new functionality rather than a port. KVX mip/pivot/offset/slab/palette parsing, transactional asset loading, per-mip surface mesh generation, sprite attachment and OpenGL voxel drawing implemented. The format documentation does not specify directional names for the six visibility bits; current face ordering is provisional pending reference-asset visual validation. Exact classic x/y repeat scaling and software column renderer are not reproduced. |
| `cache1d`, `allocache`, lock pointers | `BuildCache` | Modern byte-oriented LRU cache and memory accounting implemented. Original pointer/lock/cache1d allocator ABI intentionally removed. |
| Timer handler/callbacks | `BuildTimer` | Monotonic elapsed/delta clock, one-shot/repeating scheduler, cancellation and callback pumping implemented. This uses a modern scheduler rather than preserving old global timer callbacks. |
| CRC and UDP reliable multiplayer | `BuildReliableUdpNetwork` | CRC-16, BUILD-style packet header, sequence/ack tracking, two-packet batching, retransmission, ordered receive and timeout tracking implemented. Loopback tested; original peer interoperability, simulated packet loss and internet/NAT sessions not yet verified. Explicit `SetPeer()` configuration is required. |
| `sendlogon`, `callcommit` | None | Both are empty in the supplied source; no behavior was fabricated. `sendlogoff` in the original sends its packet but higher-level lobby/session logic remains host/game-specific. |
| WGL/window/video mode/input pump/buffer swap | Host application + `BuildPlatform` | Host-owned. Renderer requires an active current GL context and does not create a window or swap buffers. |

## Validation performed

- Core configured and built as C++17 with GCC warning flags.
- CTest regression executable passes tests for independent engine instances, GRP filesystem, LZW raw/dictionary-coded fixtures and record streams, ART, palette/lookup/tables, BUILD v7 map round-trip and preservation of unrelated assets, slope/sector geometry, visibility/collision, face/wall/floor sprite hitscan, geometry utilities, timers, overlay/screenshot path, reliable UDP loopback, multi-packet ordering and acknowledgement, mirror registration/configuration, map-triggered mirror registration reset, KVX parsing, mesh generation, invalid offset rejection, voxel sprite attachment and asset lifetime validation.
- Optional OpenGL translation unit passes syntax-only compilation against local GL declaration stubs with both GLU-disabled and GLU-enabled configurations. `Core/BuildEngine.cpp` also passes syntax checking with the OpenGL renderer enabled. This is not a real SDK link, WGL/GLX context test or GPU runtime test.

## Required validation before production use

1. Run a representative corpus of real KVX files from the target game through the loader; compare pivots, mip geometry, exposed-face orientation, palette colors and sprite scaling against SLAB6/original BUILD screenshots.
2. Run real Windows builds with MSVC and the target OpenGL/GLU SDK; test mirror viewport restoration, clipping, buffer copies, map reload and texture lifecycle on actual hardware.
3. Compare map/ART/palette parsing with a representative corpus from the target game, including malformed and edge-case files.
4. Compare screenshots and collision traces against the original engine on representative maps, including sloped sectors, overlapping portals, masked walls, mirrors and all sprite alignments.
5. Test the reliable UDP implementation against a peer implementing the original protocol and under packet loss, reordering, duplication, timeout and multi-host conditions.
6. Review each empty old-source stub as a product decision. Implement only capabilities that a target game actually needs; design them as new engine behavior, not as migrated legacy functionality. Obsolete platform hooks and software-rasterizer helpers should remain omitted unless a concrete use case justifies them.


## Host/runtime split milestone

- Added the `BuildEngineRuntime` shared-library target, `BuildEngine.exe` executable, `BuildGameSDK` interface target and separately built `SampleBuildGame` loader-test module and `KenBuildGame` primary game module.
- Added versioned `BuildGame_GetAPI` bootstrap, `BuildGameExports`, inherited `BuildGame` callbacks and module-owned create/destroy functions. Game DLLs receive a restricted `BuildGameImports` table and `BuildGameView` interface, not native platform/window/context or concrete renderer pointers.
- Added `BuildGameModule` dynamic loading with API validation and ordered game shutdown/destruction before library unload.
- Added `BuildGameManifest` loading for `game.json`, including module/content paths relative to the manifest.
- Added optional SDL2 window, OpenGL context, native event translation and presentation support. A no-SDL build remains headless-capable.
- Added platform-independent input event types and engine-owned `BuildInputSystem`.
- Added `BuildApplication` fixed-step/update/render loop and host command-line options.
- Added CTest coverage for input state, manifest validation, generic loader-module loading, KenBuild gameplay and KenBuild module startup.
- Added an installed CMake package exporting `BuildEngine::BuildGameSDK` and a standalone `Examples/GameModuleTemplate` project. The external-project workflow was built and its installed DLL was successfully loaded by the installed host.

Validation in the current environment: GCC 14.2 Debug and AddressSanitizer/UndefinedBehaviorSanitizer builds pass; all four configured CTest tests pass, including the KenBuild gameplay and module smoke tests. The sample module and a separately configured external game-template DLL were built and loaded by the host. The SDL2 platform source also passes a syntax check against SDL declarations, but SDL2 was not installed here, so a real SDL window, OpenGL context and GPU presentation were not run. Windows/MSVC DLL loading and ABI compatibility still need validation with the same MSVC toolset/CRT used for game modules.

## KenBuild game module

`Games/KenBuild/KenBuildGame` is now the primary game module rather than a renamed generic sample. It is built as an independent shared library against `BuildGameSDK`; `SampleBuildGame` remains a small generic loader/ABI test. The KenBuild module is a behavior port based on KenBuild's game source and `names.h` conventions, not a wholesale copy of the original source.

| KenBuild game behavior | Current implementation | Status / limitation |
|---|---|---|
| Startup/content | Mount optional `stuff.dat`; load `tiles000.art`, `nukeland.map`, optional tables/palette/lookups and optional `voxel000.kvx` / `voxel001.kvx` | Implemented. Original content is not included; generated fixtures validate the loader only. |
| Player setup | Tile 120, status 8, cstat 1+256, clip distance 32, x/y repeat 64, owner 4096 | Implemented. |
| Player movement | Arrow movement/turning, right-control/comma/period strafe, shift run, 280 Hz timer basis, 3-tick update cadence, BUILD 16.14 movement vectors, clip radius 128 and vertical clearances | Implemented as a floating-point runtime adaptation; not bit-exact fixed-point parity. WASD is not bound. Drawing blends the camera between the last two gameplay ticks (`BuildGameView::SetRenderCamera`) because the 1/60 s host step does not divide the 3/280 s tick; scripted jumps snap. `ClipMove` takes steps under half the clip radius, reverts a step that would end outside every sector and blocks approach while inside the wall clearance band. Held keys are released on window focus loss. |
| Vertical movement | Gravity/posture, A/Z vertical input, slime-sector posture and flight timer/horizontal boost | Implemented in the current controller slice. Damage/death/rebirth and every original movement edge case remain incomplete. |
| Sector triggers | One-shot/repeatable trigger tags 1/2 | Implemented for camera-sector entry and hitag activation. |
| Doors | Sector tags 6/7/8 | Neighbor-height targets, 6-unit step, combined ceiling/floor midpoint and mid-animation reversal implemented and regression tested. |
| Switches | Wall tag 2 and sprite tag 4 | Switch texture pairs, over-texture wall behavior, one-shot clearing and hitag activation implemented. |
| AL interaction | Sprite lotag 1 / AL tile to EvilAL tile/status | Basic transformation implemented; full EvilAL AI is not. |
| Pickups | Coin, diamond, coin-stack, gift box, cannon, launcher, grab cannon and airplane | Health/ammo/flight-time quantities, status-11 respawn and status-12 permanent removal implemented. Full inventory/weapon selection and use are not. |
| Water fountain | Wall tag 7 | Use texture state and 2-health-per-120-lock-tick healing implemented. |
| HUD | Health, inventory/flight values and status-bar tile | Laid out from the live viewport (status bar scaled to full width, text positioned on it); the viewport now survives `BuildWorld::Reset()`. Initial HUD implementation; original HUD effects, messages, animations and exact artwork layout remain incomplete. |
| Audio | `KenBuildSound` | `WAVES.KWV` bank parsing and playback for pickup, door and switch events. Music (`.KDM`), weapon/damage/monster sounds not implemented. |
| Game rules | — | Not implemented in the game module. |

### KenBuild validation

- The module is loaded through the same `BuildGame_GetAPI` / `BuildGameSDK` host path as every other game.
- `kenbuild_gameplay_tests` also covers idle/no-turn and focus-loss key release, running into walls in a closed room (position never leaves the sector) and interpolated-camera evenness/snap. `build_engine_tests` covers case-insensitive loose-file lookup and a long `ClipMove` step across a portal into a far wall.
- `kenbuild_gameplay_tests` covers pickup values/respawn, permanent pickups, all three door tag types and reversing a door while it is moving.
- `kenbuild_game_module_smoke` starts the module using generated map/ART fixtures. These fixtures are synthetic and do not prove compatibility with the complete original KenBuild data set.
- Current configured CTest run: 6/6 tests pass (default config; with the OpenGL renderer enabled the tests that construct `BuildEngine` need a current GL context and abort headless). A real window/GPU run and loading the original KenBuild content still need validation.

The original KenBuild source reference used for the port is Jonathon Fowler's maintained copy of Ken Silverman's game source, which identifies its modifications and points to `BUILDLIC.TXT`: https://github.com/jonof/jfbuild/tree/master/kenbuild/src. This project does not copy that game implementation wholesale or distribute its assets. Retain and review the original license when using the source/content.
