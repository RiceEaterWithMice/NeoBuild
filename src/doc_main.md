The main page for the NeoBuild API documentation. {#mainpage}
=============================================================

NeoBuild is a cross-platform C++17 engine built around the BUILD engine data
formats (maps, ART tiles, sounds and music) that powered Duke Nukem 3D and its
siblings. The repository splits into three parts:

- **Engine** (`src/Engine`) - the runtime itself: world model, asset loading,
  geometry and portal visibility, an OpenGL renderer, audio, input, filesystem
  and the host executable that loads game modules.
- **Games** (`src/Games`) - game modules (Duke3D, KenBuild, SampleGame) that
  plug into the engine through the SDK interfaces in `Engine/SDK`.
- **Editor** (`src/Editor`) - a Dear ImGui map editor that reuses the engine.

Where to start reading
----------------------

- BuildEngine - the top-level object that wires every subsystem together.
- BuildWorld / BuildTypes - the map data model (sectors, walls, sprites, tiles).
- BuildApplication - the host loop: window, timing, input and frame update.
- BuildGameSDK / BuildGameInterfaces - what a game module sees and provides.
- BuildFileSystem, BuildAssetManager, BuildArtManager - loading GAME.GRP and
  ART data from user-owned game files.

Conventions
-----------

Everything lives in plain C++17 with no exceptions crossing module boundaries.
Classes prefixed with `Build` belong to the engine; classes prefixed with
`Duke3D` or `KenBuild` belong to those game modules. Coordinates use the BUILD
engine's fixed-point conventions unless a comment says otherwise.
