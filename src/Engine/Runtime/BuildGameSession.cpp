#include "BuildGameSession.h"
#include "../Systems/BuildAnmPlayer.h"
#include "../Systems/BuildDebugOverlay.h"
#include "../Systems/BuildInputSystem.h"
#include "../Systems/BuildTimer.h"
#include "../View/BuildViewSystem.h"
#include "../Renderer/BuildRenderer.h"
#include "../Audio/BuildAudio.h"
#include "../Platform/BuildPlatform.h"
#include "../Platform/BuildPath.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <system_error>

BuildGameSession::~BuildGameSession()
{
    Shutdown();
}

bool BuildGameSession::Initialize(BuildEngine &engine,
                                  const std::filesystem::path &modulePath,
                                  const std::filesystem::path &contentDirectory,
                                  std::string *error)
{
    if (initialized_ || gameModule_.IsLoaded())
    {
        if (error) *error = "A game session is already active";
        return false;
    }
    if (!engine.IsInitialized() || modulePath.empty())
    {
        if (error) *error = "The engine must be initialized and a game module must be specified";
        return false;
    }

    engine_ = &engine;
    if (engine_->GetExports().platform)
        engine_->GetExports().platform->SetGameContentDirectory(contentDirectory);

    const std::filesystem::path resolvedModule = std::filesystem::absolute(modulePath).lexically_normal();
    if (!gameModule_.Load(resolvedModule, engine_->GetImports(), error))
    {
        engine_ = nullptr;
        return false;
    }

    const BuildWorld &world = engine_->GetWorld();
    if (gameModule_.GetGame())
        gameModule_.GetGame()->OnResize(world.viewport.width, world.viewport.height);

    accumulator_ = 0.0;
    quitRequested_ = false;
    initialized_ = true;
    return true;
}

void BuildGameSession::Shutdown() noexcept
{
    if (engine_ && engine_->GetExports().platform)
        engine_->GetExports().platform->SetMouseCapture(false);
    gameModule_.Unload();
    engine_ = nullptr;
    accumulator_ = 0.0;
    quitRequested_ = false;
    initialized_ = false;
}

void BuildGameSession::BeginInputFrame() noexcept
{
    if (initialized_ && gameModule_.GetImports().input)
        gameModule_.GetImports().input->ResetFrameState();
}

void BuildGameSession::ClearInputState() noexcept
{
    if (initialized_ && gameModule_.GetImports().input)
        gameModule_.GetImports().input->ClearState();
}

void BuildGameSession::HandleInput(const BuildInputEvent &event, bool overlayConsumed)
{
    if (!initialized_ || !gameModule_.GetGame()) return;

    const BuildGameImports &imports = gameModule_.GetImports();
    if (imports.input && !overlayConsumed)
        imports.input->ProcessEvent(event);

    if (event.type == BuildInputEventType::Quit)
        quitRequested_ = true;
    if (event.type == BuildInputEventType::FocusLost)
    {
        if (imports.input) imports.input->ClearState();
        if (imports.view) imports.view->SetMouseCapture(false);
    }

    const bool focusEvent = event.type == BuildInputEventType::FocusLost ||
        event.type == BuildInputEventType::FocusGained;
    if (!overlayConsumed || focusEvent)
        gameModule_.GetGame()->HandleInput(event);
}

bool BuildGameSession::SetViewport(std::uint32_t x, std::uint32_t y,
                                   std::uint32_t width, std::uint32_t height)
{
    if (!initialized_ || !engine_ || !gameModule_.GetGame()) return false;
    BuildViewSystem *view = engine_->GetExports().view;
    if (!view || !view->SetViewport(x, y, width, height)) return false;
    gameModule_.GetGame()->OnResize(width, height);
    return true;
}

void BuildGameSession::Update(double deltaSeconds, double fixedUpdateSeconds,
                              std::uint32_t maximumCatchUpSteps,
                              std::uint64_t frameNumber, bool consoleOpen)
{
    if (!initialized_ || !engine_ || !gameModule_.GetGame() ||
        !std::isfinite(fixedUpdateSeconds) || fixedUpdateSeconds <= 0.0 ||
        maximumCatchUpSteps == 0)
        return;
    if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0) deltaSeconds = 0.0;
    deltaSeconds = std::min(deltaSeconds, 0.25);

    const BuildEngineImports &engineImports = engine_->GetImports();
    const BuildGameImports &imports = gameModule_.GetImports();
    BuildGame &game = *gameModule_.GetGame();

    if (engineImports.debugOverlay)
        engineImports.debugOverlay->PrepareFrame(deltaSeconds);

    if (consoleOpen)
    {
        accumulator_ = 0.0;
    } else
    {
        if (engineImports.animations)
            engineImports.animations->Update(deltaSeconds);
        accumulator_ += deltaSeconds;

        std::uint32_t fixedSteps = 0;
        while (accumulator_ >= fixedUpdateSeconds &&
               fixedSteps < maximumCatchUpSteps)
        {
            game.FixedUpdate(fixedUpdateSeconds);
            accumulator_ -= fixedUpdateSeconds;
            ++fixedSteps;
        }
        if (fixedSteps == maximumCatchUpSteps && accumulator_ >= fixedUpdateSeconds)
            accumulator_ = std::fmod(accumulator_, fixedUpdateSeconds);

        game.Update(deltaSeconds);
    }

    if (imports.audio)
        imports.audio->Update();

    (void)frameNumber;
}

bool BuildGameSession::Render(double deltaSeconds, double fixedUpdateSeconds,
                              std::uint64_t frameNumber, std::string *error)
{
    if (!initialized_ || !engine_ || !gameModule_.GetGame()) return false;
    if (!std::isfinite(fixedUpdateSeconds) || fixedUpdateSeconds <= 0.0)
    {
        if (error) *error = "The game session requires a positive fixed-update interval";
        return false;
    }

    const BuildEngineImports &engineImports = engine_->GetImports();
    const BuildGameImports &imports = gameModule_.GetImports();
    BuildGame &game = *gameModule_.GetGame();

    BuildGameFrameContext frame;
    frame.engine = &imports;
    frame.deltaSeconds = deltaSeconds;
    frame.fixedDeltaSeconds = fixedUpdateSeconds;
    frame.interpolation = accumulator_ / fixedUpdateSeconds;
    frame.frameNumber = frameNumber;
    frame.quitRequested = &quitRequested_;
    game.Render(frame);

    if (engineImports.animations && engineImports.animations->IsPlaying())
        engineImports.animations->Render();

    BuildViewSystem *view = engineImports.view;
    if (engineImports.renderer && view)
    {
        if (!view->RenderFrame())
        {
            if (error) *error = "Renderer failed while drawing game frame " +
                std::to_string(frameNumber);
            return false;
        }
    } else
    {
        if (view) view->ClearOverlay();
        if (imports.timer) imports.timer->Pump();
        if (imports.world) ++imports.world->frameNumber;
    }

    return true;
}

bool BuildGameSession::PlayFromEditorMap(const std::filesystem::path &mapPath,
                                         std::string *error)
{
    if (!initialized_ || !gameModule_.GetGame())
    {
        if (error) *error = "No game module is loaded";
        return false;
    }
    if (mapPath.empty())
    {
        if (error) *error = "No editor map was provided";
        return false;
    }

    std::error_code pathError;
    const std::filesystem::path absolutePath =
        std::filesystem::absolute(mapPath, pathError).lexically_normal();
    if (pathError)
    {
        if (error) *error = "Could not resolve the edited map path";
        return false;
    }
    const std::string path = BuildPathToUtf8(absolutePath);
    if (!gameModule_.GetGame()->StartEditorMap(path))
    {
        if (error) *error = std::string(gameModule_.GetName() ? gameModule_.GetName() : "The game") +
            " does not support Play from here";
        return false;
    }
    if (error) error->clear();
    return true;
}

void BuildGameSession::RequestQuit() noexcept { quitRequested_ = true; }
bool BuildGameSession::IsQuitRequested() const noexcept { return quitRequested_; }
bool BuildGameSession::IsActive() const noexcept { return initialized_ && gameModule_.IsLoaded(); }
BuildEngine *BuildGameSession::GetEngine() noexcept { return engine_; }
BuildGame *BuildGameSession::GetGame() noexcept { return gameModule_.GetGame(); }
const BuildGameImports &BuildGameSession::GetImports() const noexcept { return gameModule_.GetImports(); }
const char *BuildGameSession::GetName() const noexcept { return gameModule_.GetName(); }
const char *BuildGameSession::GetVersion() const noexcept { return gameModule_.GetVersion(); }
