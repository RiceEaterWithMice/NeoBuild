# BuildGameSDK

`BuildGameSDK` is the supported include/link target for game DLL projects. It exposes the inherited `BuildGame` interface, the versioned `BuildGame_GetAPI` module handshake, and the restricted game-facing subsystem interfaces.

## Use from a game project

After installing BuildEngine, use its exported CMake package:

```cmake
find_package(BuildEngine CONFIG REQUIRED)

add_library(MyBuildGame SHARED MyBuildGame.cpp)
target_link_libraries(MyBuildGame PRIVATE BuildEngine::BuildGameSDK)
target_compile_features(MyBuildGame PRIVATE cxx_std_17)
set_target_properties(MyBuildGame PROPERTIES PREFIX "")
```

The source includes the SDK convenience header:

```cpp
#include <SDK/BuildGameSDK.h>
```

Derive a concrete class from `BuildGame`, implement its lifecycle and callbacks, and return a `BuildGameExports` table from the single `BUILD_GAME_ENTRY_POINT` symbol. See `Games/SampleGame/SampleGame.cpp` for a complete working example.

## Runtime and ABI rules

- Game modules link to the shared `BuildEngineRuntime`; do not compile engine implementation files into the game DLL.
- The host and game module must use a compatible architecture, compiler/toolset, standard library, C++ ABI and runtime-library configuration.
- Keep allocations and STL-owned memory on the side that created them. The host calls the game module's `DestroyGame` function before unloading the DLL.
- The host passes a restricted `BuildGameImports` table. It does not expose the native platform, native window, graphics context or concrete renderer backend. The current game SDK is API version 7; `BuildAnmPlayer` is available through `imports.animations` for engine-owned ANM resource loading, timed playback and indexed-image presentation.
- `BuildGame_GetAPI` is the only C-linkage symbol. It is a versioned module bootstrap, not a legacy game-function compatibility layer.
- The current SDK supports one active game module per host process. Hot reload and multiple simultaneous modules are not part of the first host milestone.

For a standalone project template with its own CMake file, manifest and sample game class, see `Examples/GameModuleTemplate`.
