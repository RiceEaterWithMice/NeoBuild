#include "BuildEngine.h"
#include "../Systems/BuildReliableUdpNetwork.h"

#if defined(BUILD_ENGINE_HAS_OPENGL_RENDERER)
#include "../Renderer/BuildOpenGLRenderer.h"
#endif

BuildEngine::BuildEngine(std::unique_ptr<BuildCompression> compression,
                         std::unique_ptr<BuildRenderer> renderer,
                         std::unique_ptr<BuildNetwork> network,
                         std::unique_ptr<BuildAudioBackend> audioBackend)
    : compression_(compression ? std::move(compression) : std::make_unique<BuildLzwCompression>()),
#if defined(BUILD_ENGINE_HAS_OPENGL_RENDERER)
      renderer_(renderer ? std::move(renderer) : std::make_unique<BuildOpenGLRenderer>()),
#else
      renderer_(std::move(renderer)),
#endif
      network_(network ? std::move(network) : std::make_unique<BuildReliableUdpNetwork>())
{
    audio_.ConfigureBackend(std::move(audioBackend));
    PopulateInterfaces();
}

BuildEngine::~BuildEngine()
{
    Shutdown();
}

/*! Populate interfaces.
 */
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

/*! Clears interfaces.
 */
void BuildEngine::ClearInterfaces() noexcept
{
    imports_ = {};
    exports_ = {};
}

/*! Sets up module.
 *  \param module module.
 *  \return True on success, false if something went wrong.
 */
bool BuildEngine::InitializeModule(BuildModule &module)
{
    if (!module.Initialize(imports_))
    {
        module.Shutdown();
        return false;
    }
    initializedModules_.push_back(&module);
    return true;
}

/*! Configure renderer.
 *  \param renderer renderer.
 *  \return True when it applies, false when it does not.
 */
bool BuildEngine::ConfigureRenderer(std::unique_ptr<BuildRenderer> renderer)
{
    if (IsInitialized()) return false;
    renderer_ = std::move(renderer);
    PopulateInterfaces();
    return true;
}

/*! Configure audio backend.
 *  \param backend backend.
 *  \return True when it applies, false when it does not.
 */
bool BuildEngine::ConfigureAudioBackend(std::unique_ptr<BuildAudioBackend> backend)
{
    if (IsInitialized()) return false;
    return audio_.ConfigureBackend(std::move(backend));
}

/*! Sets up .
 *  \return True on success, false if something went wrong.
 */
bool BuildEngine::Initialize()
{
    if (IsInitialized()) return true;
    PopulateInterfaces();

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
        InitializeModule(cache_) &&
        InitializeModule(timer_) &&
        InitializeModule(input_) &&
        InitializeModule(console_) &&
        InitializeModule(audio_) &&
        (!renderer_ || InitializeModule(*renderer_)) &&
        InitializeModule(view_) &&
        InitializeModule(animations_) &&
        (!network_ || InitializeModule(*network_)) &&
        InitializeModule(debugOverlay_);

    if (!success)
    {
        Shutdown();
        return false;
    }
    return true;
}

/*! Shuts down .
 */
void BuildEngine::Shutdown() noexcept
{
    for (auto module = initializedModules_.rbegin(); module != initializedModules_.rend(); ++module)
        (*module)->Shutdown();
    initializedModules_.clear();
    cache_.Clear();
    mirrors_.Clear();
    voxels_.Clear();
    world_.Reset();
    ClearInterfaces();
}

/*! Reports whether initialized.
 */
bool BuildEngine::IsInitialized() const noexcept
{
    return !initializedModules_.empty();
}

/*! Returns imports.
 *  \return The engine imports this call hands back.
 */
const BuildEngineImports &BuildEngine::GetImports() const noexcept
{
    return imports_;
}

/*! Returns exports.
 *  \return The engine exports this call hands back.
 */
const BuildEngineExports &BuildEngine::GetExports() const noexcept
{
    return exports_;
}

BuildWorld &BuildEngine::GetWorld() noexcept { return world_; }
const BuildWorld &BuildEngine::GetWorld() const noexcept { return world_; }

