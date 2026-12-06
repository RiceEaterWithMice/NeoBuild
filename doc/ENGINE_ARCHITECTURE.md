# Engine architecture

> This document explains structure and ownership. The engine compatibility scorecard is in [ENGINE_PARITY.md](ENGINE_PARITY.md); game-specific behavior is in [GAME_MODULE_PARITY.md](GAME_MODULE_PARITY.md).

## Ownership model

`BuildEngine` owns one `BuildWorld`, its built-in modules and optional injected implementations. A host constructs an engine instance, configures optional implementations, calls `Initialize()`, then obtains object pointers through `GetExports()`.

During initialization, a stable `BuildEngineImports` structure is populated with typed C++ object pointers and passed to each module. `BuildEngineExports` publishes the engine-owned modules to the host. These tables are not function-pointer dispatch tables. Their pointers remain valid only while the owning engine is alive and initialized; `Shutdown()` shuts modules down in reverse order and clears the published pointers.

No `BUILD.H` bridge, C ABI forwarding function, singleton or global engine state is provided. A host that needs multiple worlds creates multiple `BuildEngine` instances. `BuildWorld` contains large fixed-size palette tables, so secondary engine instances should use heap ownership (for example, `std::unique_ptr`) instead of additional stack-local `BuildEngine` objects, especially in 32-bit hosts.

## Module relationships

```text
BuildEngine
├── BuildWorld
├── BuildPlatform
├── BuildFileSystem
├── BuildCompression (injected; default BuildLzwCompression)
├── BuildPaletteManager
├── BuildAssetManager
├── BuildArtManager
├── BuildMapManager
├── BuildGeometry
│   ├── BuildIntersection
│   └── BuildCollision
├── BuildPortalVisibility
├── BuildSpriteSystem
├── BuildMirrorSystem
├── BuildVoxelSystem
│   ├── BuildVoxelLoader
│   └── BuildVoxelMeshBuilder
├── BuildRenderer (optional injected implementation)
│   └── BuildOpenGLRenderer (optional OpenGL 3.3 core backend)
├── BuildViewSystem
├── BuildCache
├── BuildTimer
└── BuildNetwork (optional injected implementation)
```

`BuildGeometry` uses inheritance to expose shared geometry/intersection/collision behavior under one module lifetime. `BuildOpenGLRenderer` is a concrete `BuildRenderer`. `BuildMirrorSystem` stores per-map wall mirror registrations; it delegates reflection mathematics to `BuildGeometry` and the render pass to `BuildOpenGLRenderer`. `BuildVoxelSystem` owns parsed voxel assets and generated meshes; `BuildSpriteSystem` stores each sprite's asset identifier and scale. The renderer consumes voxel assets without owning or duplicating them.

## Data ownership

- `BuildWorld`: map records, sprites, camera/viewport, tile/ART metadata, palette lookups, shade/translucency tables, tables and automap visibility data.
- `BuildFileSystem`: mounted GRP metadata, archive streams and file operations.
- `BuildAssetManager`: tile storage and shared table loading.
- `BuildArtManager` / `BuildMapManager`: ART/map decoding and serialization. A successful map replacement clears mirror registrations because those point to wall indices from the previous world.
- `BuildPaletteManager`: source palette/lookup derivation, brightness and nearest-color queries.
- `BuildGeometry` / `BuildPortalVisibility`: spatial queries, movement/hitscan and per-column visible portal intervals.
- `BuildMirrorSystem`: mirror wall registrations, reflectivity, resolution scale, enabled state and sidedness.
- `BuildVoxelSystem`: KVX decoded mip/slab data, embedded voxel palettes and generated surface meshes. It prevents removal of assets still referenced by live sprites; `Clear()` resets sprite attachments before releasing assets.
- `BuildOpenGLRenderer`: GL texture objects, per-mirror reflection textures, active mirror-pass state and draw passes. The host owns the GL context, window and buffer swap.
- `BuildViewSystem`: camera/viewport orchestration and queued overlay commands. A viewport carries its framebuffer origin and size, so embedded tools such as the editor can render into a docked panel without drawing over neighbouring UI. Screenshot encoding uses renderer readback. The editor owns one ImGui context and SDL2 input backend for its UI and embedded Game tab. The editor and `BuildEngineRuntime` each compile the same vendored Dear ImGui core statically; the host passes its context to the runtime, each copy selects that same context before using it, and the editor copies the runtime core's allocator callbacks and user data through `BuildEngineExports` using Dear ImGui's `GetAllocatorFunctions`/`SetAllocatorFunctions` API. This avoids a separate ImGui DLL while keeping allocation and freeing on one heap. The primary engine debug overlay initializes the OpenGL/imslug renderer once and exposes the host frame boundaries; the embedded game overlay borrows that context and only adds widgets, without starting a nested frame or forwarding duplicate input. The editor disables both floating engine-console windows and routes `~` to its docked Output/Console tab, which combines the editor and embedded-game `BuildConsole` logs and commands. Standard stdout/stderr output is copied into the active `BuildConsole` and still forwarded to the original terminal; Windows and POSIX capture C runtime descriptors so native libraries such as FluidSynth are included. The editor's docked console fields keep the active ImGui theme colors. The embedded game's floating debug console uses its window background for the output area and command input so both blend into the console panel; standalone BuildEngine hosts use the same console appearance. The editor merges Font Awesome glyphs using IconFontCppHeaders into the Roboto font in its ImGui atlas and places the embedded game's Play, Stop and Resume controls as centered buttons over the Game viewport. The icon font is loaded after the engine has registered Roboto so the glyphs merge into the font the editor actually uses. The C++ icon names come from [IconFontCppHeaders](https://github.com/juliettef/IconFontCppHeaders); the Font Awesome Free font and its SIL Open Font License are included under `ThirdParty/FontAwesome`. A standalone BuildEngine host still lets its debug overlay own the ImGui context and renderer when no host context exists. imslug is built from `ThirdParty/imslug` and uses the same ImGui version and configuration. CMake generates a compatibility copy of imslug's ImGui adapter in the build directory for Dear ImGui 1.93's glyph-index callbacks; the vendored imslug source remains unchanged. Roboto's TTF bytes are copied into an ImGui-managed allocation before registration because the font atlas owns that buffer through context teardown.
- `BuildAudio`: decoded sound assets, voice lifetime and priority, BUILD positional attenuation and backend-independent music control. SDL2/null backends use the software mixer; `BuildOpenALAudioBackend` gives each mono effect voice its own OpenAL source, preserves stereo assets with paired sources, and uses EFX reverb when supported. `BuildMusic` keeps FluidSynth output on a separate OpenAL stream source.
- `BuildCache`, `BuildTimer`, `BuildReliableUdpNetwork`: their own cache entries, scheduled events, socket/peer/reliability state.

`BuildWorld::resourceRevision` advances when tile/palette resources change. The GL renderer invalidates its cached tile textures on the next frame while the host context is current. Mirror textures are allocated per active registered surface and released when the surface is removed or the mirror list becomes empty on the next render.

## Mirror render flow

1. `BuildMirrorSystem` registers a wall index after validating it against the current world.
2. `BuildOpenGLRenderer` scans visibility from the real camera and selects registered mirrors in visible sectors.
3. For each selected mirror, `BuildGeometry::ReflectCameraAcrossWall()` computes the virtual camera. The renderer configures a clip plane at the mirror wall, skips only that target mirror wall, and renders the scene from the reflected camera.
4. The renderer copies the reflected back-buffer image to a texture sized according to the surface's resolution scale.
5. The real camera matrices are restored to project the mirror quad into the main view. The main world is rendered, then the saved reflection texture is composited onto the mirror opening.
6. Recursive reflections are not rendered. Other registered mirrors are rendered as ordinary wall geometry during the active mirror pass.

The implementation uses the `glCopyTexSubImage2D` path instead of framebuffer objects. This requires the host's current double-buffered rendering context and costs an extra world render per visible mirror.

## Voxel asset flow

1. The host asks `BuildVoxelSystem::Load()` to read a `.kvx` file through the asset manager/filesystem or calls `LoadData()` with bytes.
2. `BuildVoxelLoader` validates each mip header, fixed-point pivot, X/XY column offset table, slab run and final palette block. It only commits a fully valid asset.
3. `BuildVoxelMeshBuilder` converts each mip's slab colors and exposed-face flags into a renderable surface mesh.
4. The host creates a `BuildSprite` and calls `BuildSpriteSystem::SetVoxelAsset()` to associate the loaded asset and set the voxel sprite alignment flags.
5. `BuildOpenGLRenderer` selects a mip by distance, rotates/translates mesh vertices using the sprite transform and applies the embedded palette, active brightness, optional game palette lookup, sprite shade and face shade.

The published KVX format description specifies that the low six bits of each slab visibility byte represent exposed faces, but does not name the bit-to-axis order. The renderer's present face ordering is an engine convention pending verification against representative assets and reference output.

## Lifecycle and dependency rules

1. The host creates and makes its rendering context current before engine initialization when an OpenGL renderer is injected.
2. `BuildEngine` populates import/export pointers before module initialization.
3. Modules initialize in dependency order. Modules must not retain pointers after engine shutdown.
4. The renderer requires a current GL context for initialization, rendering, texture invalidation and shutdown.
5. `BuildReliableUdpNetwork` requires an explicit configured player count/local slot and explicit `SetPeer()` addresses before receiving data from peers.
6. Shutdown runs in reverse initialization order, closes network resources, releases renderer resources while the host context is current, clears the world and invalidates imports/exports.

## ABI and dependencies

The public engine API is C++17 and uses fixed-width integer types for serialized map records. The game-facing SDK uses `BuildGameImports`, not the complete host `BuildEngineImports` table. The legacy `BUILD.H` global arrays and C function surface are intentionally not part of this project. C++ sources contain no anonymous namespace blocks and no `extern "C"` compatibility exports.

The current shared engine import API is version 6 and the game-module SDK is version 9. The versions were advanced when `BuildCamera` gained near/far clip-plane settings, because the camera is stored inside the public world data shared with game modules. Modules must be rebuilt against the matching headers and manifests.

The editor renderer uses the complete sector list, with editor-specific surface triangulation and flat materials when ART textures are unavailable. The BuildGL polygon triangulator removes duplicate and collinear boundary points and does not reject ears solely because another boundary vertex lies on an ear edge. Failed triangulation still emits the sector contour outline, and the first render of each map reports sector, surface, contour, mesh-vertex and wall-span submission counts to the engine console.

The core target does not depend on OpenGL. `BUILD_ENGINE_ENABLE_OPENGL_RENDERER=ON` adds the optional OpenGL 3.3 core backend, which loads its entry points through the vendored glad loader (`BuildEngineGlad`) and links `OpenGL::GL` for headers; `OpenGL::GLU` is linked when available for multi-contour tessellation. Without GLU, nested holes are not supported by the fallback triangulator.


## Standalone host and game modules

The distributable application is split into three build products:

- `BuildEngineRuntime` is a shared C++ runtime that owns the engine implementation and is linked by both the host executable and game modules. Keeping one shared runtime is important: game DLL calls must operate on the host's actual engine objects and vtables rather than a private static copy.
- `BuildEngine.exe` owns the process-level loop, native window/context, event polling, platform-to-engine input translation, frame timing, render invocation and presentation. SDL2 is an optional window backend; without SDL2 the host runs headless. The OpenGL renderer is enabled separately and requires the SDL2 context backend.

A host may also attach a borrowed SDL window and OpenGL context to `BuildPlatform` after engine initialization. The attaching engine can render into viewports of that host window, but its platform shutdown never destroys the borrowed window or context. The editor uses this path for an isolated game engine that shares the editor's current GL context while retaining a separate `BuildWorld` and resource lifetime.
- `BuildGameSDK` supplies the public headers and shared-runtime link dependency. It is installed as the CMake target `BuildEngine::BuildGameSDK`. A game is a shared library that implements `BuildGame` and exports the single `BuildGame_GetAPI` bootstrap symbol. `Examples/GameModuleTemplate` is a standalone CMake project showing this workflow.

`BuildGameModule` loads the game library, validates its API version and export-table size, creates the game object, and calls `Initialize()` with typed engine imports. `BuildGameSession` owns that module lifetime and exposes reusable input, update, viewport and render steps; `BuildApplication` and the editor viewport both use the same session class. During shutdown it calls the game's `Shutdown()`, invokes the module-owned destroy function, and only then unloads the library. This keeps allocation/deallocation on the same side of the module boundary. The session does not own the host's window, event pump or presentation; a host forwards its input and calls the session steps while rendering into its selected viewport.

A game manifest (`game.json`) contains its identifier, display name, module filename, SDK API version and content directory. The module path and content root are resolved relative to the manifest. `BuildGameImports` is a restricted subset of engine services: it exposes world/assets/geometry/input/view-command services but not `BuildPlatform`, native window handles, the GL context or the concrete renderer. `BuildGameView` is a narrow interface implemented by `BuildViewSystem`; it lets games set a camera and queue view commands without calling the host's `RenderFrame()` or owning presentation. The host currently runs one active game module per process; module hot reload and an interactive game browser are not part of this first host milestone.

The ABI is intentionally a C++ ABI after the single C-linkage bootstrap symbol. The host and game module must be built for the same architecture and compatible compiler, standard library and CRT configuration. For MSVC, use the same toolset and runtime-library setting for `BuildEngineRuntime`, `BuildEngineHost` and all game DLLs.

### Audio module

`BuildAudio` is owned by `BuildEngine` like every other module and is initialized with the engine. It splits into `BuildSound` (decoded, immutable sample data and decoders), `BuildAudioBackend` (device output; null and SDL2 implementations), `BuildAudio` (voices, mixer, pan/pitch/reverb, `Render()`) and `BuildMusic` (MIDI sequencer and FluidSynth-backed MIDI sequencer). The backend thread calls `Render()`; one mutex guards the voice list; completion callbacks are queued and run from `Update()` on the game thread. Games reach it only through `BuildGameImports::audio`.

### Editor

`Editor/` holds `EditorDocument` (editing logic on `BuildWorld`), `EditorUi` (ImGui front end) and `EditorMain.cpp` (SDL2/OpenGL host). The editor links the shared `BuildEngineRuntime` library rather than compiling a private copy of engine services. It creates the OpenGL context before initializing the engine so the editor can use the same renderer and geometry services as the game host. The dockspace keeps the map view, tile browser and inspector independently dockable; a bottom Output panel groups Messages with a Console tab backed by the engine's `BuildConsole`. Console output is selectable in a read-only text field, supports Ctrl+A/Ctrl+C, and has a Copy all button beside the command input. Both fields retain the active ImGui theme colors for idle, hovered and active states. Game resources can be selected from the missing-resource prompt or passed with `--game <folder>`. The editor remembers the selected game project root between runs. Selecting `MyGame/` discovers loose assets or a GRP archive in `MyGame/` or `MyGame/Data/`, finds `MyGame/game.json`, resolves its module relative to the manifest, and loads that module in the Game tab. Project-specific `imgui.ini` and `editor.settings` are read and written through `BuildFileSystem` under the selected project root. The recent-map list is stored beside them, while the global last-project choice remains in the platform preference directory.

The central editor workspace docks `Map view` and `Game` as separate ImGui windows in the same dock node, so they appear as sibling tabs in the same pane. `Map view` is docked first and remains selected on startup even when a game manifest is configured. `View > Game` selects the sibling Game tab; it is not a separate floating window. Its Play, Pause and Restart controls manage the embedded session without a separate module-name row. It hosts a `BuildGameSession` on a separate heap-owned `BuildEngine` that borrows the editor's SDL window and OpenGL context while keeping its own world and game-module lifetime. The host forwards input and renders the game into the active Game tab's viewport. The Map tab uses the optional `BuildEditorRenderer` capability and a dedicated whole-map visibility scan, so every loaded sector is rendered without changing gameplay portal visibility. The parallax sky is rendered behind the map; parallax surfaces are not drawn again as ordinary sector planes. Wall spans without valid ART tiles receive a solid material, and sector contours are outlined for readability. The initial camera frames the complete map from its measured X/Y and sloped Z bounds using a closer editor distance. Loading a map while 3D mode is active refreshes that camera immediately, before the host renders the next frame. The editor grid is fixed to map-space bounds and remains at its world position as the camera moves; its screen projection matches the renderer's asymmetric horizon frustum. The dockspace central background and Map view window background are made transparent while the 3D Map view or embedded Game tab is active, so their OpenGL framebuffers remain visible beneath ImGui. The 2D Map view retains its normal window background and draws its own canvas background.

The horizon is recalculated when the viewport aspect changes, mouse-wheel zoom moves along the current view direction, and View > Fit map to window restores the 3D framing. The View menu groups grid visibility, snap-to-grid, grid-size editing and fit-to-map controls; grid size is measured in map units and remains persisted in the project-local `editor.settings` file. View > Simulate world controls the editor's shared ART animation clock and parallax sky rendering: when enabled, animated floor/ceiling, wall and sprite tiles advance and skybox surfaces render; when disabled, their current frames remain fixed and parallax sky surfaces are hidden. A compact vertical floating icon toolbar overlays the upper-left of the Map view in a single column, with 2D/3D mode and selection/creation tools stacked above the 3D transform operations, following Blender's toolbar layout without taking a full-screen input layer. Its dark background is rendered at 50% opacity. The File, Edit, Tool, Settings, View and Map menus use Font Awesome icons, and utility windows launched from those menus plus modal dialogs carry the no-docking window flag so they cannot be automatically docked. The Tiles window keeps its tile search, paging buttons and current-page label on one line, while the Editor Settings autosave enable and project-folder controls share a row. The Editor Settings window stores camera near/far clipping, camera movement and zoom speeds, and autosave preferences in the project-local `editor.settings` file. Autosaving is enabled by default, writes a separate map copy at the configured interval (five minutes by default) while the document is dirty, and leaves the working map path and dirty state unchanged. The autosave folder may be absolute or relative to the selected project root; without a project root, relative folders use the current map's folder (or the working directory for an untitled map). Editor ray picking inverts the renderer's off-center projection and BUILD's 16:1 vertical scale, checks every sector, and intersects rendered sprite quads at the pointer instead of approximating them with their centers or relying on gameplay collision flags. The renderer does not draw its generic synthetic floor-shadow pass in editor previews, since the editor has no game-module actor metadata to decide which placed objects should cast or suppress a floor shadow. Selected floor and ceiling faces, walls and sprites are outlined in the 3D viewport. The footer coordinate/camera status is outlined for readability.

The tile browser supports dragging a tile directly into either viewport to create a placed sprite. Its Show empty tiles option controls whether empty ART frames appear; hiding them never renumbers tiles or changes archive metadata. Map > View actors opens a placed-sprite list with a preview of each selected sprite's tile and map properties. ImGuizmo manipulates a selected placed sprite, while ImViewGuizmo controls orbit, pan and dolly. Map topology creation remains available in the 2D view. The engine debug overlay and editor use the shared Dark Pastel ImGui palette; the vendored Dear ImGui fork also includes the selected-window border color/rendering extension from PR #9129.

The primary engine debug overlay owns the editor's ImGui/Slug renderer and host frame lifecycle, but it does not draw diagnostic windows into the Map workspace. The embedded game engine contributes its performance window and console only while the Game tab viewport is active. Game-overlay input is routed through that viewport, so the Map tab stays free of game diagnostics. The host pauses the embedded game's sound effects and music when the Game tab is hidden or simulation is stopped, and resumes them when the tab is visible and simulation is resumed.

The game host continues to use the normal portal renderer. Play from here saves the edited map to a temporary BUILD v7 map and calls the optional `BuildGame::StartEditorMap` SDK hook; Duke3D implements this hook. A module that does not implement it can still run in the Game tab but cannot start an arbitrary editor map. In the 3D Map viewport, the right-click context menu can set the player start at the clicked visible floor or ceiling and immediately invoke Play from here.

### KenBuild game module

`Games/KenBuild/KenBuildGame` is the primary game module, built independently from `BuildEngine.exe`. It uses the original KenBuild resource conventions (`stuff.dat`, `tiles000.art`, `nukeland.map`, `tables.dat`, `palette.dat`, `lookup.dat`, and optional KVX assets) and the original player sprite/tile identities. Its current port includes the player controller, 280 Hz / 3-tick gameplay cadence, BUILD 16.14 movement-vector conversion, sector trigger tags 1/2, door tags 6/7/8, switch interactions, AL-to-Evil-AL interaction, health/ammunition/flight pickups with respawn behavior, water-fountain healing, sound effects from the original `WAVES.KWV` bank (pickups, doors, switches) and an initial HUD.

The module is a partial gameplay port, not a full KenBuild release. Weapon selection/firing, projectiles, enemy AI and status-list simulation, full damage/death/respawn, the remaining sector tag families, music (`.KDM`), save/load, full HUD/OSD behavior and `.def` processing remain outstanding. Original game content is intentionally excluded. `Games/SampleGame` remains as a minimal generic module-loader regression target; it is not the primary game example.
