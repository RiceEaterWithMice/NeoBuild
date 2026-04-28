# External BUILD game module template

This is a standalone CMake project for creating a game DLL loaded by `BuildEngine.exe`.

## Requirements

BuildEngine must already be installed, including its shared runtime, headers and CMake package.

## Configure and build

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/BuildEngine
cmake --build build --config Release
cmake --install build --prefix /path/to/BuildEngine
```

The install step places `MyBuildGame` and its manifest under:

```text
/path/to/BuildEngine/Games/MyBuildGame/
```

Launch it with:

```sh
/path/to/BuildEngine/BuildEngine \
  --game /path/to/BuildEngine/Games/MyBuildGame/game.json
```

The module links against the installed shared `BuildEngineRuntime` and uses only `BuildEngine::BuildGameSDK`. It must not compile the engine implementation into the game DLL.

## Implementing a game

Edit `MyBuildGame.cpp`, derive from `BuildGame`, and implement `Initialize`, `Shutdown`, `HandleInput`, `FixedUpdate`, `Update`, `Render` and `OnResize` as needed. The game receives the restricted `BuildGameImports` table and may submit view commands through `BuildGameView`; it does not receive the native window, graphics context or concrete renderer.

The module must export exactly one `BUILD_GAME_ENTRY_POINT` and provide a matching `CreateGame` / `DestroyGame` pair. The host calls `DestroyGame` before unloading the library.
