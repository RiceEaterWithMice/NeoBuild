# BUILD Engine Runtime and Game SDK

This project is a C++17 BUILD-derived engine runtime with a standalone `BuildEngine` host executable and dynamically loaded game modules. The host owns the process, window, graphics context, OS event loop, input translation, timing and presentation. A game is a separate shared library that implements the inherited `BuildGame` interface and is loaded through a versioned `BuildGame_GetAPI` entry point.

The shared `BuildEngineRuntime` owns engine subsystems and is linked by both the host and game module. `BuildGameSDK` gives game developers the restricted service interfaces they need without exposing native window/context ownership or the concrete renderer. The implementation intentionally does **not** preserve the old `BUILD.H` global API or add compatibility wrappers around it.

## Architecture

- `BuildEngine.exe` is the host executable. It owns the application loop, window/context, input event pump, frame timing and presentation. `BuildApplication` loads one game module using a `game.json` manifest or a direct module path.
- `BuildEngineRuntime` is a shared library. It owns the engine instance, `BuildWorld` and built-in subsystems. Optional compression, renderer and network implementations are injected as owned `std::unique_ptr` instances.
- `BuildEngineImports` exposes typed object pointers to runtime modules, and `BuildEngineExports` exposes host-facing engine objects. Game DLLs receive a separate, restricted `BuildGameImports` table. These structures contain object pointers, not function-pointer dispatch tables.
- `BuildGameSDK` is the external game-module development target. Game classes inherit from `BuildGame`, and each DLL exports one versioned `BuildGame_GetAPI` bootstrap symbol.
- Modules share a `BuildModule` lifecycle contract and use class inheritance for related behavior. `BuildGeometry` combines intersection and collision interfaces; `BuildOpenGLRenderer` is a concrete renderer backend.
- There is no singleton, no `BUILD.H` shim, no global BUILD world state, no `extern "C"` forwarding layer and no anonymous namespace blocks. Independent `BuildEngine` instances have independent state.
- Persistent map records and runtime state live in `BuildWorld`; archive handles, cache entries, timers, sockets, mirror render textures and voxel assets live in their owning subsystems.
- Public structures use fixed-width integer types instead of depending on the platform width of `long`.

## Source layout

| Directory | Responsibility |
|---|---|
| `Core` | Engine ownership/lifecycle, typed imports/exports, module contract, mirror registry, world model and shared types |
| `Platform` | Base paths, SDL2 window/context, event translation and presentation |
| `Resources` | Loose files, mounted GRP archives, BUILD LZW block/record streams and KVX parsing/mesh generation |
| `Assets` | ART v1 archives, BUILD v7 maps, palette, lookup and runtime tables |
| `Geometry` | Sector/slope/intersection queries, portal visibility, hitscan, movement and sprite ownership |
| `Renderer` | Renderer contract and optional OpenGL 3.3 core implementation, including planar mirrors and voxel sprites |
| `View` | Camera/viewport orchestration, overlays, automap and screenshot writing |
| `Systems` | Byte-oriented cache, timer scheduler, input state, reliable UDP transport, voxel assets and engine-owned ANM playback |
| `Audio` | Software sound mixer, WAV/VOC decoding, MIDI sequencer and FluidSynth integration, output backends (null, SDL2) |
| `Editor` | Dear ImGui map editor: `EditorDocument` (editing logic), `EditorUi` (ImGui windows), `BuildEditor` (SDL2/OpenGL host) |
| `tests` | Generated binary fixtures and subsystem regression tests |
| `Runtime` / `Host` | Game DLL loader, manifest reader, host lifecycle and executable entry point |
| `SDK` / `Games` | Public game-module SDK, primary KenBuild DLL and generic loader-test DLL |
| `Examples/GameModuleTemplate` | Standalone external game-module CMake project template |

## Build

The default build creates the shared runtime, host executable, the primary KenBuild game DLL, a small generic loader-test DLL and regression tests. It does not require SDL2 or OpenGL and runs headlessly:

```sh
cmake -S . -B build -DBUILD_TESTING=ON \
  -DBUILD_ENGINE_BUILD_HOST=ON \
  -DBUILD_ENGINE_BUILD_SAMPLE_GAME=ON \
  -DBUILD_ENGINE_BUILD_KENBUILD_GAME=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

To enable a real window and OpenGL 3.3 core renderer, install SDL2 and OpenGL development packages and configure:

```sh
cmake -S . -B build-windowed \
  -DBUILD_ENGINE_ENABLE_SDL2=ON \
  -DBUILD_ENGINE_ENABLE_OPENGL_RENDERER=ON
cmake --build build-windowed --config Release
```

The SDL2 platform creates the window and requests an OpenGL 3.3 core context before engine subsystem initialization. GLU is used when available for tessellation of multiple sector contours (including holes). Without GLU, the fallback ear-clips one simple contour; holes/multiple contours are not preserved by that fallback.

### Windows / Visual Studio

A headless-capable MSVC build can be generated with:

```powershell
cmake -S . -B build/msvc2022-x64 -G "Visual Studio 17 2022" -A x64
cmake --build build/msvc2022-x64 --config Release
ctest --test-dir build/msvc2022-x64 -C Release --output-on-failure
cmake --install build/msvc2022-x64 --config Release --prefix install
```

For a windowed build, provide SDL2 through vcpkg or another CMake package provider and add `-DBUILD_ENGINE_ENABLE_SDL2=ON -DBUILD_ENGINE_ENABLE_OPENGL_RENDERER=ON` to the configure command. Use the same architecture, MSVC toolset and CRT setting for the host, shared runtime and all game DLLs.

In the standalone runtime configuration, the `BuildEngine` executable (built by the CMake target `BuildEngineHost`) and `BuildPlatform` own window creation, GL context creation/currentness, event handling and buffer swapping. When embedding `BuildEngine` in a different host, that external host must create and make its GL context current before calling `BuildEngine::Initialize()`, and keep it current while rendering and shutting down the renderer.

## Implemented functionality

### Resources and assets

- **Filesystem/GRP:** loose-file read/write (reads fall back to a case-insensitive match on case-sensitive file systems), GRP mount/unmount, directory parsing, reverse mount priority, case-normalized names and archive entry reads. File access uses C++ object ownership rather than numeric legacy handles.
- **Compression:** bounded BUILD LZW decoder, raw-form block encoder, 16 KB framing and delta-coded record-stream encode/decode. The supplied `compress` routine emits raw-form blocks, so the port does not claim to generate dictionary-compressed output.
- **ART:** ART v1 header/directory parsing, column-major tile pixels, dimensions, animation metadata, tile replacement/clear/region operations, tile rotation and animation stepping. Sequential `tiles000.art`-style loading is supported.
- **Maps:** BUILD v7 field-by-field little-endian load/save for sector, wall, sprite and camera/player records. Input is validated before commit; map replacement does not erase palette, tables or loaded tiles. Mirror surface registrations are cleared on a successful map replacement because they refer to wall indices in the previous map.
- **Palette/tables:** base palette, shade ramps, translucency table, `lookup.dat` remaps, `tables.dat` sine/radar/font/brightness data, fallback initialization, nearest-color query and brightness rebuilding from unmodified source colors.
- **KVX voxels:** independent parser for the KVX mip records, fixed-point pivots, X/XY offset tables, column slab runs and embedded 6-bit RGB palette. Parsing is transactional and validates dimensions, table bounds, slab lengths and mip boundaries. Each mip level is converted into a surface mesh; meshes retain per-voxel color indices and face categories. `BuildVoxelSystem` owns loaded assets and generated meshes.

### Geometry and world

- Point-in-sector and sector search, wall/sector relationships, ceiling/floor slope evaluation, angle calculation, wall-side tests, point rotation/dragging, slope alignment, clip-box/clip-line tests, and near-tag-style ray selection.
- Portal visibility uses screen-space projection and per-column vertical intervals. Multiple disjoint intervals are retained and converted into scissor rectangles for sector rendering and sprite clipping.
- `cansee` traverses portals in ray order. `hitscan` handles wall, ceiling/floor plane, face sprite, wall-aligned sprite and floor-aligned sprite intersections, including principal alignment/flip/offset/repeat/animation properties.
- `clipmove` and `pushmove` implement swept-radius wall/endpoint and sprite collision; `getzrange` and neighboring-sector Z queries use sloped surfaces.
- Sprites are owned by `BuildWorld` and managed through `BuildSpriteSystem`; old intrusive global index-list semantics are not retained. `SetVoxelAsset()` attaches a loaded KVX asset to a sprite and sets its voxel-sprite alignment bits; `ClearVoxelAsset()` removes that attachment.

### Rendering and view

- Optional OpenGL 3.3 core backend draws textured sector ceiling/floor surfaces, upper/lower/masked wall bands, animated/palette-remapped tiles, billboard/wall/floor-aligned sprites, KVX voxel sprites and parallax sky.
- Masked walls are rendered in a separate pass. Wall/sprite mapping handles principal BUILD repeat, pan, alignment, centering, translucency and flip flags.
- Portal scissor spans restrict sector geometry and sprite drawing to visible screen openings.
- **Planar mirrors:** `BuildMirrorSystem::AddSurface()` registers a wall as a mirror. For each visible mirror, the renderer reflects the camera across the wall, clips the reflected scene against the mirror plane, renders one non-recursive reflection pass to the host framebuffer, copies that pass into a per-mirror texture, and composites the texture onto the wall. Portal upper/lower wall bands remain intact; only the mirror opening is replaced. Reflectivity is an attenuation/tint control, and resolution scale controls the reflection pass size. Other mirrors render as ordinary wall geometry during a reflection pass, so only the current target mirror is excluded and recursive reflections are avoided.
- **Voxel sprites:** `BuildVoxelSystem::Load()` loads `.kvx` through the asset filesystem. `BuildSpriteSystem::SetVoxelAsset()` attaches the result to a sprite. The OpenGL backend renders its generated mesh with the file palette, active brightness, sprite shade and a simple face-lighting model; it selects an available KVX mip level by camera distance.
- `BuildViewSystem` queues clipped 2D lines, bitmap-font text, rotated tiles and automap geometry. Automap supports grid, camera rotation, sprite markers, player direction and visibility masks.
- Screenshot capture reads RGBA from the active renderer and writes a 32-bit BMP. It requires a renderer implementation that supports frame readback.

### Systems

- `BuildCache` is a byte-oriented LRU cache with explicit insert/find/erase and memory accounting; it is not the old pointer/lock based `cache1d` allocator.
- `BuildTimer` uses `std::chrono::steady_clock`, delta/elapsed queries, one-shot and repeating callback scheduling, cancellation and bounded callback pumping.
- `BuildReliableUdpNetwork` owns its UDP socket and per-peer reliability state. It implements the BUILD-style `BN` transport marker, CRC-16, sequence/acknowledgement tracking, two-packet batching, retransmission, ordered delivery and peer timeouts. Peers must be configured explicitly with `SetPeer()` before packets from them are accepted.
- `BuildDemoSystem` owns the current native single-player Duke3D DMO recording and playback implementation. Game modules receive the service through `BuildGameImports`; the engine owns its lifecycle and filesystem/compression dependencies. The obsolete NeoBuild-only `.D3D` input-event replay format has been removed; `.DMO` is the only demo format. The current codec does not yet read the early Duke3D 1.0/1.1 shareware demo layout used by the supplied `DEMO1/2/3.DMO`, and playback through the current gameplay simulation is not a claim of deterministic original-Build replay. See `doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md` for the compatibility task.

## Usage

The engine exposes typed subsystem objects through `BuildEngineExports`. The following assumes `engine.Initialize()` has succeeded, the map is already loaded, and the OpenGL context is current when rendering is enabled:

```cpp
const BuildEngineExports &api = engine.GetExports();

std::string error;
const std::int32_t voxelAsset = api.voxels->Load("models/duke.kvx", &error);
if (voxelAsset < 0) {
    // Handle the KVX parse/load error.
}

BuildSprite sprite;
sprite.position = { 2048.0, 1024.0, 0.0 };
sprite.sector = 0;
const std::int32_t spriteIndex = api.sprites->Create(sprite);
if (spriteIndex >= 0 &&
    !api.sprites->SetVoxelAsset(static_cast<std::size_t>(spriteIndex), voxelAsset, 24.0)) {
    api.sprites->Destroy(static_cast<std::size_t>(spriteIndex));
}

std::uint64_t mirrorId = 0;
if (!api.mirrors->AddSurface(12, mirrorId, 0.9f, 0.75f)) {
    // Wall 12 could not be registered as a mirror in the loaded map.
}
```

The host can adjust a mirror after registration with `SetEnabled`, `SetReflectivity` and `SetResolutionScale`. A voxel asset cannot be removed while a live sprite refers to it; clear or destroy those sprite attachments first. `BuildVoxelSystem::Clear()` clears all remaining sprite attachments before releasing its assets.

## Remaining limitations — do not assume bit-exact BUILD parity

The repository-wide engine/game distinction and current parity assessment are maintained in [../doc/PARITY_STATUS.md](../doc/PARITY_STATUS.md). This guide describes engine implementation details; it does not grade Duke3D or KenBuild game behavior.
The limitation rows below apply to shared engine services only. They do not certify any individual game module.


This is a substantial functional migration, not a claim that every pixel and fixed-point edge case matches the original game engine.

- **Renderer parity:** the backend is an OpenGL 3.3 core implementation (shader based, batched draws). Its portal scanner is a new per-column interval solver, not the original BUILD VSP/most-buffer/wall-bunch algorithm. Wall/surface texture mapping, clipping and cstat edge cases still need comparative validation against reference maps and screenshots. Real Windows OpenGL context/GPU execution has not been tested in this environment.
- **Mirror constraints:** mirrors use a per-mirror reflected scene pass and `glCopyTexSubImage2D`, not FBOs. Only one reflection level is rendered; recursive mirror-in-mirror reflections are intentionally disabled. A current double-buffered GL context is expected. The backend syntax-checks against local GL declaration stubs, but a real GPU frame has not been validated. Mirrors are registered by the host per loaded map; successful map replacement clears those registrations.
- **KVX face flags:** the public KVX format description identifies the low six bits as the six exposed faces, but does not document a named bit-to-axis ordering. The current `BuildVoxelFace` ordering is an engine-side convention and must be checked against representative game KVX assets or the original BUILD voxel renderer before claiming exact face-culling/shading parity.
- **KVX rendering parity:** the parser and generated mesh path are new because the supplied `qloadkvx` and `drawvox` functions are empty stubs. The renderer uses generated OpenGL quads, a basic face shade model and distance-based mip selection. It is not the original BUILD column/slab software renderer. Native KVX model corpus testing and screenshot comparison are still required. `voxelScale` is an explicit world-units-per-voxel property rather than an exact recreation of all legacy `xrepeat`/`yrepeat` scaling semantics.
- **Tessellation fallback:** nested sector contours/holes require GLU. The no-GLU fallback renders the largest contour only.
- **Collision precision:** the implementation uses floating-point geometry and swept-radius approximations. It is not bit-exact with the original fixed-point clipping implementation, especially on complex wall endpoints, sprite cstat combinations and degenerate map geometry.
- **Network interoperability:** local two-engine UDP loopback and ordered/multi-packet acknowledgement tests pass. Interoperability against an original BUILD game peer, packet-loss simulation, NAT behavior and multi-host sessions remain unverified. The supplied source's `sendlogon` and `callcommit` are empty stubs; no invented behavior is substituted for them.
- **Host video integration:** the new SDL2-backed `BuildPlatform` owns window/context creation, event translation and buffer swapping. The SDL2 branch still needs a real Windows/GPU validation run; the local environment used for this package did not have SDL2 installed.

See [PARITY_STATUS.md](../doc/PARITY_STATUS.md) for the authoritative engine-level scorecard, [PORT_STATUS.md](Games/Duke3D/PORT_STATUS.md) for Duke3D module implementation details, and [ARCHITECTURE.md](ARCHITECTURE.md) for ownership and lifecycle details.

## Host executable and dynamically loaded games

The project now builds as a reusable runtime plus a host executable and game modules:

- `BuildEngineRuntime` is a shared library. The host and game DLL link to the same runtime so they operate on the same engine objects, vtables and module state.
- `BuildEngine.exe` owns the application loop, window, OpenGL context, event polling, input translation, frame timing, presentation and game-module lifetime.
- `BuildGameSDK` is the public C++ SDK target for game developers. A game derives from `BuildGame`, exports one `BuildGame_GetAPI` bootstrap symbol and supplies factory/destructor functions in `BuildGameExports`.
- `Games/KenBuild/KenBuildGame` is the primary separately built game module. `Games/SampleGame/SampleBuildGame` remains a minimal loader/SDK test and is not presented as a real game port.

The module boundary deliberately has one C-linkage bootstrap symbol only. Game behavior uses the inherited C++ `BuildGame` interface and the restricted `BuildGameImports` object-pointer table. Game imports include world/assets/geometry/input/view-command services, but deliberately omit the native platform and renderer backend: games cannot create their own windows or own the GL context. The game is destroyed through its own exported destroy function before the host unloads the DLL, avoiding cross-module `new`/`delete` ownership mistakes.

### Build the host, KenBuild module and loader-test module

Headless-capable build (no SDL2 or OpenGL development packages required):

```sh
cmake -S . -B build -DBUILD_TESTING=ON \
  -DBUILD_ENGINE_BUILD_HOST=ON \
  -DBUILD_ENGINE_BUILD_SAMPLE_GAME=ON \
  -DBUILD_ENGINE_BUILD_KENBUILD_GAME=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Run the KenBuild module using the original game data:

```sh
./build/bin/BuildEngine \
  --game ./build/Games/KenBuild/game.json \
  --headless --frames 120
```

This requires the original KenBuild assets in `Games/KenBuild/Data`. For CI and module-startup validation, use the generated non-commercial fixtures instead:

```sh
./build/bin/BuildEngine \
  --game ./build/Games/KenBuild/game-test.json \
  --headless --frames 120
```

### Build windowed SDL2/OpenGL support

Install SDL2 and OpenGL development packages, then configure:

```sh
cmake -S . -B build-windowed \
  -DBUILD_ENGINE_ENABLE_SDL2=ON \
  -DBUILD_ENGINE_ENABLE_OPENGL_RENDERER=ON \
  -DBUILD_ENGINE_BUILD_HOST=ON \
  -DBUILD_ENGINE_BUILD_SAMPLE_GAME=ON \
  -DBUILD_ENGINE_BUILD_KENBUILD_GAME=ON
cmake --build build-windowed --config Release
```

Launch KenBuild without `--headless` (after installing its original data files):

```sh
./build-windowed/bin/BuildEngine \
  --game ./build-windowed/Games/KenBuild/game.json
```

On Windows, configure SDL2 through your package manager/toolchain (for example, vcpkg) so CMake can find `SDL2::SDL2`. The runtime and `BuildEngine.exe` are placed together in `bin`; game modules are placed below `Games/<GameName>`. The install step also exports the `BuildEngine::BuildGameSDK` CMake target for external game-module projects.

### Audio

`BuildAudio` (`Audio/`) is an engine module reachable through `BuildEngineImports::audio` and `BuildGameImports::audio`. All mixing happens in software, so output is identical on every platform; a backend only moves finished float stereo to a device. `BuildApplication` attaches the SDL2 backend when windowed and audio is enabled; headless runs and tests use the null backend (`Render()` can be driven directly).

- Sounds: `LoadSound` (WAV PCM 8/16/24/32-bit and float, VOC), `LoadRawSound` (unsigned 8-bit), or `AddSound` for decoded data. Decoders bound every size field and reject truncated input.
- Voices: `Play()` returns a handle (`> 0`), `0` when every voice is busy with equal or higher priority, `< 0` for a bad sound id. Pan, pitch (cents or Hz), 3D pan, loop points, master volume, reverse stereo and reverb are supported. Finished-voice callbacks are queued and delivered from `Update()`, never from the device thread.
- Music: `Music()` plays Standard MIDI files (format 0/1/2) through FluidSynth. FluidSynth is the only MIDI synthesizer; a SoundFont is required for audible playback, and a missing bank never enables a fallback. Other music formats (for example KenBuild's `.KDM`) are not supported.
- Not verified here: audible output on real hardware. Mixer, decoders, sequencer and the SDL2 backend (dummy driver) are covered by `build_audio_tests`.

API versions: `BuildEngineApiVersion` is 5 and `BuildGameApiVersion` is 7. Engine API 5 adds the engine-owned `BuildAnmPlayer` service to engine imports/exports. Game SDK API 7 exposes that service through `BuildGameImports`; API 6 added the engine-owned native DMO service, and API 5 added indexed-image drawing to `BuildGameView`. All bundled game manifests declare `"apiVersion": 7`, and every game module must be rebuilt against this SDK.

### Map editor

`BuildEditor` is a cross-platform Dear ImGui editor for BUILD v7 maps (SDL2 + OpenGL 3, GLSL 130). Build with `-DBUILD_ENGINE_BUILD_EDITOR=ON` (default) and SDL2/OpenGL available; `BuildEditorCore` (document + UI) has no platform dependency and is what the tests use.

    BuildEditor [--data <dir with tiles000.art or a GRP, palette.dat, tables.dat>] [map.map]

- Game data: with no `--data`, the editor reuses the folder chosen last time (stored in the SDL preference folder as `data_dir.txt`) or scans the working directory, the executable's folders, `BUILD_DATA_DIR` and common Steam/GOG install folders for loose `TILES000.ART` or a GRP that contains it. It lists what it finds as A, B, C... and loads the one you pick; `File > Game data folder...` reopens the prompt.
- Tools: select/move (vertices, sprites; double-click a wall to split it), draw sector, add sprite, player start. Keys: `1`-`4` tools, `G` grid, `[`/`]` grid size, `F` fit map, `Del` delete, `Ctrl+Z`/`Ctrl+Y`, `Ctrl+S`/`Ctrl+O`/`Ctrl+N`.
- Sectors are drawn as one loop; winding is normalized, self-crossing and zero-area outlines are rejected, and coincident walls are joined into portals. Moving a vertex moves every vertex at that point.
- Inspector for sector/wall/sprite fields and flag bits, tile browser with thumbnails, snapshot undo/redo (200 steps), `Check map` structural validation.
- Limits of this editor: 2D view only (no 3D preview), no sectors with holes/nested loops, no sector splitting or joining, one sector or wall selected at a time.

Round trip is byte-identical for the six original KenBuild maps (see the map-format note in `PORT_STATUS.md`).

### Third-party code

- Dear ImGui (`ThirdParty/imgui`): MIT, see its `LICENSE.txt`.
- SDL2 (`ThirdParty/SDL2`): zlib license.
- openal-soft (`ThirdParty/openal-soft`): LGPL; not used by the new audio module, which has no OpenAL dependency.
- glad (`ThirdParty/glad`): generated loader; its header states `(WTFPL OR CC0-1.0) AND Apache-2.0`.
- KenBuild behavior is ported from Ken Silverman's game source under `BUILDLIC.TXT`; see `Games/KenBuild/ATTRIBUTION.md`.

### Primary game example: KenBuild

`Games/KenBuild/KenBuildGame` is a separately compiled game module based on the actual KenBuild game source and its tile/tag conventions. It is not the generic sample renamed: it initializes `nukeland.map`, `tiles000.art` and optional original resources; creates the original player sprite; and implements a documented gameplay slice including movement, sector triggers/doors, switches, AL interaction, pickups/respawning, water fountains and a basic HUD. The generic `SampleBuildGame` remains only as a small ABI/module-loader test.

The KenBuild module is deliberately not described as a complete game port yet. Weapons/projectiles, enemy AI, all remaining sector-tag systems, music (`.KDM`), save/load and other original game systems remain outstanding. Original commercial/game assets are not included; see `Games/KenBuild/Data/README.md` and `Games/KenBuild/ATTRIBUTION.md`. The original `game.c` baseline identifies itself as modified from Ken Silverman's release; preserve the original `BUILDLIC.TXT` terms when using source or content.

### Game module contract

A game manifest looks like this:

```json
{
    "id": "sample-build-game",
    "name": "Sample BUILD Game",
    "version": "1.0.0",
    "apiVersion": 6,
    "module": "SampleBuildGame.dll",
    "contentDirectory": "Data"
}
```

The module exports:

```cpp
BUILD_GAME_ENTRY_POINT
{
    if (engineApiVersion != BuildGameApiVersion) return nullptr;
    return &GameExports;
}
```

`BuildGameExports` provides `CreateGame` and `DestroyGame`. The returned object derives from `BuildGame` and receives the engine object pointers in `Initialize()`. Its `HandleInput`, `FixedUpdate`, `Update` and `Render` methods are called by the host. `Render()` configures the world/camera and queues overlays; the host then invokes the engine's render pipeline and presents the window.

The current API is a C++ ABI. Host and game modules must use a compatible architecture, compiler/toolset, C++ standard library and runtime-library configuration. In particular, MSVC game DLLs must use the same MSVC toolset and CRT linkage as `BuildEngineRuntime`. Keep STL ownership inside the module that created it and release game objects through `DestroyGame` before unloading the library. API versioning is checked before construction.

The first host milestone intentionally supports one active game module per process. A game browser, hot reload, audio device/service and multiple concurrently loaded games are future work. For a standalone project template that consumes the installed SDK, see `Examples/GameModuleTemplate`.
