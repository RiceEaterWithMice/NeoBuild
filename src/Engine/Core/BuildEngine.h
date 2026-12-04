/**
 * @file BuildEngine.h
 * @brief Defines startup, shutdown and service configuration for the shared BuildEngine runtime.
 */
#pragma once

#include "BuildEngineAPI.h"
#include "BuildWorld.h"
#include "BuildMirrorSystem.h"
#include "BuildExport.h"
#include "../Systems/BuildInputSystem.h"

#include "../Platform/BuildPlatform.h"
#include "../Resources/BuildFileSystem.h"
#include "../Resources/BuildCompression.h"
#include "../Resources/BuildLzwCompression.h"
#include "../Assets/BuildAssetManager.h"
#include "../Assets/BuildArtManager.h"
#include "../Assets/BuildMapManager.h"
#include "../Assets/BuildPaletteManager.h"
#include "../Geometry/BuildGeometry.h"
#include "../Geometry/BuildPortalVisibility.h"
#include "../Geometry/BuildSpriteSystem.h"
#include "../Renderer/BuildRenderer.h"
#include "../View/BuildViewSystem.h"
#include "../Systems/BuildCache.h"
#include "../Systems/BuildTimer.h"
#include "../Systems/BuildNetwork.h"
#include "../Systems/BuildVoxelSystem.h"
#include "../Audio/BuildAudio.h"
#include "../Systems/BuildConsole.h"
#include "../Systems/BuildDebugOverlay.h"
#include "../Systems/BuildDemoSystem.h"
#include "../Systems/BuildAnmPlayer.h"

#include <memory>
#include <vector>

/**
 * @brief Owns the shared engine services and starts and stops them in dependency order.
 */

class BUILD_ENGINE_API BuildEngine final
{
public:
    BuildEngine(std::unique_ptr<BuildCompression> compression = {},
                std::unique_ptr<BuildRenderer> renderer = {},
                std::unique_ptr<BuildNetwork> network = {},
                std::unique_ptr<BuildAudioBackend> audioBackend = {});
    ~BuildEngine();

    BuildEngine(const BuildEngine &) = delete;
    BuildEngine &operator=(const BuildEngine &) = delete;
    BuildEngine(BuildEngine &&) = delete;
    BuildEngine &operator=(BuildEngine &&) = delete;

    /**
     * @brief Sets the renderer backend that BuildEngine will use to draw the world.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ConfigureRenderer(std::unique_ptr<BuildRenderer> renderer);
    /**
     * @brief Sets the audio output backend that BuildAudio will use for playback.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ConfigureAudioBackend(std::unique_ptr<BuildAudioBackend> backend);
    /**
     * @brief Starts the engine services in dependency order and fills the host and game service interfaces.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize();
    /**
     * @brief Stops initialized engine services in reverse order and clears the exported service pointers.
     */

    void Shutdown() noexcept;
    bool IsInitialized() const noexcept;

    const BuildEngineImports &GetImports() const noexcept;
    const BuildEngineExports &GetExports() const noexcept;
    BuildWorld &GetWorld() noexcept;
    const BuildWorld &GetWorld() const noexcept;

private:
    /**
     * @brief Initializes an engine module with the current imports and tracks it for shutdown.
     * @return true when the operation succeeds; otherwise false.
     */

    bool InitializeModule(BuildModule &module);
    void PopulateInterfaces() noexcept;
    void ClearInterfaces() noexcept;

    BuildWorld world_;
    BuildPlatform platform_;
    BuildFileSystem fileSystem_;
    std::unique_ptr<BuildCompression> compression_;
    BuildPaletteManager palette_;
    BuildAssetManager assets_;
    BuildArtManager art_;
    BuildMapManager maps_;
    BuildGeometry geometry_;
    BuildPortalVisibility portalVisibility_;
    BuildSpriteSystem sprites_;
    BuildMirrorSystem mirrors_;
    BuildVoxelSystem voxels_;
    std::unique_ptr<BuildRenderer> renderer_;
    BuildViewSystem view_;
    BuildCache cache_;
    BuildTimer timer_;
    BuildInputSystem input_;
    BuildConsole console_;
    BuildAudio audio_;
    std::unique_ptr<BuildNetwork> network_;
    BuildDebugOverlay debugOverlay_;
    BuildDemoSystem demos_;
    BuildAnmPlayer animations_;

    BuildEngineImports imports_;
    BuildEngineExports exports_;
    std::vector<BuildModule *> initializedModules_;
};
