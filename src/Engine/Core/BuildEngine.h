/**
 * @file BuildEngine.h
 * @brief Coordinates startup and shutdown for the shared engine services.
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
 * @brief Coordinates the shared services used by the host and game modules.
 */
class BUILD_ENGINE_API BuildEngine final
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     * @param compression Compression service used to read game resources.
     * @param renderer Renderer that draws the game world.
     * @param network Network service used by the engine.
     * @param audioBackend Audio backend used for playback.
     */
    BuildEngine(std::unique_ptr<BuildCompression> compression = {},
                std::unique_ptr<BuildRenderer> renderer = {},
                std::unique_ptr<BuildNetwork> network = {},
                std::unique_ptr<BuildAudioBackend> audioBackend = {});
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildEngine();

    /**
     * @brief Disables copying because the engine owns shared service objects.
     */
    BuildEngine(const BuildEngine &) = delete;
    BuildEngine &operator=(const BuildEngine &) = delete;
    /**
     * @brief Disables moving because other systems may hold pointers to its services.
     */
    BuildEngine(BuildEngine &&) = delete;
    BuildEngine &operator=(BuildEngine &&) = delete;

    /**
     * @brief Sets the renderer used to draw the world.
     * @param renderer The renderer value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConfigureRenderer(std::unique_ptr<BuildRenderer> renderer);
    /**
     * @brief Sets the audio backend used for sound and music.
     * @param backend The backend value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConfigureAudioBackend(std::unique_ptr<BuildAudioBackend> backend);
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize();
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Checks whether initialized is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsInitialized() const noexcept;

    /**
     * @brief Returns the services made available to a game module.
     * @return Reference to the current imports.
     */
    const BuildEngineImports &GetImports() const noexcept;
    /**
     * @brief Returns the engine services available to the host application.
     * @return Reference to the current exports.
     */
    const BuildEngineExports &GetExports() const noexcept;
    /**
     * @brief Returns the world data managed by the engine.
     * @return Reference to the current world.
     */
    BuildWorld &GetWorld() noexcept;
    /**
     * @brief Returns the world data managed by the engine.
     * @return Reference to the current world.
     */
    const BuildWorld &GetWorld() const noexcept;

private:
    /**
     * @brief Handles initialize module for this object.
     * @param module The module value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool InitializeModule(BuildModule &module);
    /**
     * @brief Handles populate interfaces for this object.
     */
    void PopulateInterfaces() noexcept;
    /**
     * @brief Clears interfaces and removes its previous state.
     */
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
