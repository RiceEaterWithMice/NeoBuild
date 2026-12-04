/**
 * @file BuildEngine.cpp
 * @brief Coordinates startup and shutdown for the shared engine services.
 */
#include "BuildEngine.h"
#include "../Systems/BuildReliableUdpNetwork.h"

#if defined(BUILD_ENGINE_HAS_OPENGL_RENDERER)
#include "../Renderer/BuildOpenGLRenderer.h"
#endif

BuildEngine::BuildEngine(std::unique_ptr<BuildCompression> compression,
                         std::unique_ptr<BuildRenderer> renderer,
                         std::unique_ptr<BuildNetwork> network,
                         std::unique_ptr<BuildAudioBackend> audioBackend)
    /**
     * @brief Handles compression_ for this part of NeoBuild.
     * @return The compression_ value.
     */
    : compression_(compression ? std::move(compression) : std::make_unique<BuildLzwCompression>()),
#if defined(BUILD_ENGINE_HAS_OPENGL_RENDERER)
      /**
       * @brief Handles renderer_ for this part of NeoBuild.
       * @return The renderer_ value.
       */
      renderer_(renderer ? std::move(renderer) : std::make_unique<BuildOpenGLRenderer>()),
#else
      /**
       * @brief Handles renderer_ for this part of NeoBuild.
       * @return The renderer_ value.
       */
      renderer_(std::move(renderer)),
#endif
      /**
       * @brief Handles network_ for this part of NeoBuild.
       * @return The network_ value.
       */
      network_(network ? std::move(network) : std::make_unique<BuildReliableUdpNetwork>())
{
    /**
     * @brief Handles configure backend for this part of NeoBuild.
     * @return The configure backend value.
     */
    audio_.ConfigureBackend(std::move(audioBackend));
    /**
     * @brief Handles populate interfaces for this part of NeoBuild.
     * @return The populate interfaces value.
     */
    PopulateInterfaces();
}

/**
 * @brief Handles ~build engine for this part of NeoBuild.
 * @return The ~build engine value.
 */
BuildEngine::~BuildEngine()
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    Shutdown();
}

void BuildEngine::PopulateInterfaces() noexcept
{
    imports_.engine = this;
    imports_.world = &world_;
    imports_.platform = &platform_;
    imports_.fileSystem = &fileSystem_;
    imports_.compression = compression_.get();
    imports_.assets = &assets_;
    imports_.art = &art_;
    imports_.maps = &maps_;
    imports_.palette = &palette_;
    imports_.geometry = &geometry_;
    imports_.portalVisibility = &portalVisibility_;
    imports_.sprites = &sprites_;
    imports_.mirrors = &mirrors_;
    imports_.voxels = &voxels_;
    imports_.renderer = renderer_.get();
    imports_.view = &view_;
    imports_.cache = &cache_;
    imports_.timer = &timer_;
    imports_.input = &input_;
    imports_.audio = &audio_;
    imports_.network = network_.get();
    imports_.console = &console_;
    imports_.debugOverlay = &debugOverlay_;
    imports_.demos = &demos_;
    imports_.animations = &animations_;

    exports_.engine = this;
    exports_.world = &world_;
    exports_.platform = &platform_;
    exports_.fileSystem = &fileSystem_;
    exports_.compression = compression_.get();
    exports_.assets = &assets_;
    exports_.art = &art_;
    exports_.maps = &maps_;
    exports_.palette = &palette_;
    exports_.geometry = &geometry_;
    exports_.portalVisibility = &portalVisibility_;
    exports_.sprites = &sprites_;
    exports_.mirrors = &mirrors_;
    exports_.voxels = &voxels_;
    exports_.renderer = renderer_.get();
    exports_.view = &view_;
    exports_.cache = &cache_;
    exports_.timer = &timer_;
    exports_.input = &input_;
    exports_.audio = &audio_;
    exports_.network = network_.get();
    exports_.console = &console_;
    exports_.debugOverlay = &debugOverlay_;
    exports_.animations = &animations_;
    exports_.audio = &audio_;
}

void BuildEngine::ClearInterfaces() noexcept
{
    imports_ = {};
    exports_ = {};
}

bool BuildEngine::InitializeModule(BuildModule &module)
{
    if (!module.Initialize(imports_))
    {
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        module.Shutdown();
        return false;
    }
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param module The module value used by this operation.
     * @return The push_back value.
     */
    initializedModules_.push_back(&module);
    return true;
}

bool BuildEngine::ConfigureRenderer(std::unique_ptr<BuildRenderer> renderer)
{
    if (IsInitialized()) return false;
    renderer_ = std::move(renderer);
    /**
     * @brief Handles populate interfaces for this part of NeoBuild.
     * @return The populate interfaces value.
     */
    PopulateInterfaces();
    return true;
}

bool BuildEngine::ConfigureAudioBackend(std::unique_ptr<BuildAudioBackend> backend)
{
    if (IsInitialized()) return false;
    return audio_.ConfigureBackend(std::move(backend));
}

bool BuildEngine::Initialize()
{
    if (IsInitialized()) return true;
    /**
     * @brief Handles populate interfaces for this part of NeoBuild.
     * @return The populate interfaces value.
     */
    PopulateInterfaces();

    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    initializedModules_.clear();
    const bool success =
        InitializeModule(platform_) &&
        InitializeModule(fileSystem_) &&
        InitializeModule(demos_) &&
        (!compression_ || InitializeModule(*compression_)) &&
        InitializeModule(palette_) &&
        InitializeModule(assets_) &&
        InitializeModule(art_) &&
        InitializeModule(maps_) &&
        InitializeModule(geometry_) &&
        InitializeModule(portalVisibility_) &&
        InitializeModule(sprites_) &&
        InitializeModule(mirrors_) &&
        InitializeModule(voxels_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param cache_ The cache_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(cache_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param timer_ The timer_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(timer_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param input_ The input_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(input_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param console_ The console_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(console_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param audio_ The audio_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(audio_) &&
        (!renderer_ || InitializeModule(*renderer_)) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param view_ The view_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(view_) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param animations_ The animations_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(animations_) &&
        (!network_ || InitializeModule(*network_)) &&
        /**
         * @brief Handles initialize module for this part of NeoBuild.
         * @param debugOverlay_ The debug overlay_ value used by this operation.
         * @return The initialize module value.
         */
        InitializeModule(debugOverlay_);

    if (!success)
    {
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        Shutdown();
        return false;
    }
    return true;
}

void BuildEngine::Shutdown() noexcept
{
    for (auto module = initializedModules_.rbegin(); module != initializedModules_.rend(); ++module)
        (*module)->Shutdown();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    initializedModules_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    cache_.Clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    mirrors_.Clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    voxels_.Clear();
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    world_.Reset();
    /**
     * @brief Clears interfaces and removes its previous state.
     * @return The clear interfaces value.
     */
    ClearInterfaces();
}

bool BuildEngine::IsInitialized() const noexcept
{
    return !initializedModules_.empty();
}

/**
 * @brief Returns the services made available to a game module.
 * @return The get imports value.
 */
const BuildEngineImports &BuildEngine::GetImports() const noexcept
{
    return imports_;
}

/**
 * @brief Returns the engine services available to the host application.
 * @return The get exports value.
 */
const BuildEngineExports &BuildEngine::GetExports() const noexcept
{
    return exports_;
}

/**
 * @brief Returns the world data managed by the engine.
 * @return The get world value.
 */
BuildWorld &BuildEngine::GetWorld() noexcept { return world_; }
/**
 * @brief Returns the world data managed by the engine.
 * @return The get world value.
 */
const BuildWorld &BuildEngine::GetWorld() const noexcept { return world_; }
