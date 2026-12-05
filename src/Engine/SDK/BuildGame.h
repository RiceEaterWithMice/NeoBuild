#pragma once

#include "../Core/BuildGameInterfaces.h"
#include "../Core/BuildInputEvent.h"

#include <cstdint>
#include <string_view>

class BuildWorld;
class BuildFileSystem;
class BuildCompression;
class BuildAssetManager;
class BuildArtManager;
class BuildMapManager;
class BuildPaletteManager;
class BuildGeometry;
class BuildPortalVisibility;
class BuildSpriteSystem;
class BuildMirrorSystem;
class BuildVoxelSystem;
class BuildCache;
class BuildTimer;
class BuildInputSystem;
class BuildAudio;
class BuildNetwork;
class BuildConsole;
class BuildDemoSystem;
class BuildAnmPlayer;

inline constexpr std::uint32_t BuildGameApiVersion = 9;

// Restricted game-facing imports. Native platform handles, window creation and
// the renderer backend are intentionally not exposed to game modules.
struct BuildGameImports
{
    std::uint32_t version = BuildGameApiVersion;
    BuildWorld *world = nullptr;
    BuildFileSystem *fileSystem = nullptr;
    BuildCompression *compression = nullptr;
    BuildAssetManager *assets = nullptr;
    BuildArtManager *art = nullptr;
    BuildMapManager *maps = nullptr;
    BuildPaletteManager *palette = nullptr;
    BuildGeometry *geometry = nullptr;
    BuildPortalVisibility *portalVisibility = nullptr;
    BuildSpriteSystem *sprites = nullptr;
    BuildMirrorSystem *mirrors = nullptr;
    BuildVoxelSystem *voxels = nullptr;
    BuildGameView *view = nullptr;
    BuildCache *cache = nullptr;
    BuildTimer *timer = nullptr;
    BuildInputSystem *input = nullptr;
    BuildAudio *audio = nullptr;
    BuildNetwork *network = nullptr;
    BuildConsole *console = nullptr;
    BuildDemoSystem *demos = nullptr;
    BuildAnmPlayer *animations = nullptr;
};

struct BuildGameFrameContext
{
    const BuildGameImports *engine = nullptr;
    double deltaSeconds = 0.0;
    double fixedDeltaSeconds = 0.0;
    double interpolation = 0.0;
    std::uint64_t frameNumber = 0;
    bool *quitRequested = nullptr;

    void RequestQuit() const noexcept
    {
        if (quitRequested) *quitRequested = true;
    }
};

// Game modules derive from this class. The host owns the instance and always
// calls Shutdown() and the module's DestroyGame function before unloading the
// DLL. This is a C++ ABI: host and module must use a compatible compiler,
// architecture, standard library and runtime-library configuration.
class BuildGame
{
public:
    virtual ~BuildGame() = default;

    virtual bool Initialize(const BuildGameImports &imports) = 0;
    virtual void Shutdown() noexcept = 0;

    virtual void HandleInput(const BuildInputEvent &event)
    {
        (void)event;
    }

    virtual void FixedUpdate(double deltaSeconds)
    {
        (void)deltaSeconds;
    }

    virtual void Update(double deltaSeconds)
    {
        (void)deltaSeconds;
    }

    // The game configures world state, the camera and overlays here. The host
    // performs the actual renderer Begin/World/Overlay/End sequence afterwards.
    virtual void Render(const BuildGameFrameContext &context)
    {
        (void)context;
    }

    virtual void OnResize(std::uint32_t width, std::uint32_t height)
    {
        (void)width;
        (void)height;
    }

    // Games that can start an arbitrary editor map may override this. The path
    // is absolute and points to a temporary BUILD v7 map saved by the editor.
    virtual bool StartEditorMap(std::string_view mapPath)
    {
        (void)mapPath;
        return false;
    }
};

#if defined(_WIN32)
    #define BUILD_GAME_EXPORT extern "C" __declspec(dllexport)
    #define BUILD_GAME_CALL __cdecl
#else
    #define BUILD_GAME_EXPORT extern "C" __attribute__((visibility("default")))
    #define BUILD_GAME_CALL
#endif

using BuildGameCreateFunction = BuildGame *(BUILD_GAME_CALL *)();
using BuildGameDestroyFunction = void (BUILD_GAME_CALL *)(BuildGame *game);

struct BuildGameExports
{
    std::uint32_t apiVersion = BuildGameApiVersion;
    std::uint32_t structSize = 0;
    const char *name = nullptr;
    const char *version = nullptr;
    BuildGameCreateFunction CreateGame = nullptr;
    BuildGameDestroyFunction DestroyGame = nullptr;
};

using BuildGameEntryPoint = const BuildGameExports *(BUILD_GAME_CALL *)(std::uint32_t engineApiVersion);

// Every game DLL exports exactly one bootstrap symbol. Game behavior is
// accessed through the BuildGame C++ interface, not a table of C wrappers.
#define BUILD_GAME_ENTRY_POINT \
    BUILD_GAME_EXPORT const BuildGameExports *BUILD_GAME_CALL BuildGame_GetAPI(std::uint32_t engineApiVersion)
