/**
 * @file BuildEngineAPI.h
 * @brief Lists the engine service pointers shared between the host and loaded game modules.
 */
#pragma once

#include <cstdint>

class BuildEngine;
class BuildWorld;
class BuildPlatform;
class BuildFileSystem;
class BuildCompression;
class BuildAssetManager;
class BuildArtManager;
class BuildMapManager;
class BuildPaletteManager;
class BuildGeometry;
class BuildPortalVisibility;
class BuildSpriteSystem;
class BuildRenderer;
class BuildViewSystem;
class BuildCache;
class BuildTimer;
class BuildInputSystem;
class BuildAudio;
class BuildNetwork;
class BuildMirrorSystem;
class BuildVoxelSystem;
class BuildConsole;
class BuildDebugOverlay;
class BuildDemoSystem;
class BuildAnmPlayer;

inline constexpr std::uint32_t BuildEngineApiVersion = 6;

// Imports are dependencies made available to a module during initialization.
// They are object pointers, not dispatch tables or C function pointers.
/**
 * @brief Lists the engine service pointers that a loaded game module can use.
 */

struct BuildEngineImports
{
    std::uint32_t version = BuildEngineApiVersion;
    BuildEngine *engine = nullptr;
    BuildWorld *world = nullptr;

    BuildPlatform *platform = nullptr;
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
    BuildRenderer *renderer = nullptr;
    BuildViewSystem *view = nullptr;
    BuildCache *cache = nullptr;
    BuildTimer *timer = nullptr;
    BuildInputSystem *input = nullptr;
    BuildAudio *audio = nullptr;
    BuildNetwork *network = nullptr;
    BuildConsole *console = nullptr;
    BuildDebugOverlay *debugOverlay = nullptr;
    BuildDemoSystem *demos = nullptr;
    BuildAnmPlayer *animations = nullptr;
};

// Exports are the engine-owned objects a host application may retain while the
// BuildEngine instance is alive. The pointers are invalidated by Shutdown().
/**
 * @brief Lists the engine service pointers that the host can access while BuildEngine is running.
 */

struct BuildEngineExports
{
    std::uint32_t version = BuildEngineApiVersion;
    BuildEngine *engine = nullptr;
    BuildWorld *world = nullptr;

    BuildPlatform *platform = nullptr;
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
    BuildRenderer *renderer = nullptr;
    BuildViewSystem *view = nullptr;
    BuildCache *cache = nullptr;
    BuildTimer *timer = nullptr;
    BuildInputSystem *input = nullptr;
    BuildAudio *audio = nullptr;
    BuildNetwork *network = nullptr;
    BuildConsole *console = nullptr;
    BuildDebugOverlay *debugOverlay = nullptr;
    BuildAnmPlayer *animations = nullptr;
};
