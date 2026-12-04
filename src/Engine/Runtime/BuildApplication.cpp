/**
 * @file BuildApplication.cpp
 * @brief Runs the host frame loop and coordinates engine startup, game-module callbacks and shutdown.
 */
#include "BuildApplication.h"
#include "../Systems/BuildConsole.h"
#include "../Systems/BuildDebugOverlay.h"
#include "../Systems/BuildAnmPlayer.h"
#include "../Platform/BuildPlatform.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <iostream>

BuildApplication::~BuildApplication()
{

    Shutdown();
}

bool BuildApplication::Initialize(const BuildApplicationOptions &options, std::string *error)
{
    if (initialized_) return true;
    if (options.gameModule.empty())
    {
        if (error) *error = "No game module was specified";
        return false;
    }
    if (!std::isfinite(options.fixedUpdateSeconds) || options.fixedUpdateSeconds <= 0.0 ||
        options.maximumCatchUpSteps == 0)
    {
        if (error) *error = "Invalid fixed-update configuration";
        return false;
    }

    std::filesystem::path modulePath = options.gameModule;
    std::filesystem::path contentDirectory;
    BuildWindowOptions windowOptions = options.window;

    if (modulePath.extension() == ".json")
    {
        BuildGameManifest manifestLoader;
        BuildGameManifestData manifest;
        if (!manifestLoader.Load(modulePath, manifest, error)) return false;
        if (manifest.apiVersion != BuildGameApiVersion)
        {
            if (error) *error = "Game manifest requests an unsupported game API version";
            return false;
        }
        const std::filesystem::path manifestDirectory = std::filesystem::absolute(modulePath).parent_path();
        modulePath = (manifestDirectory / manifest.module).lexically_normal();
        contentDirectory = (manifestDirectory / manifest.contentDirectory).lexically_normal();
        if (windowOptions.title == "BuildEngine") windowOptions.title = manifest.name;
    } else
    {
        modulePath = std::filesystem::absolute(modulePath);
        const std::filesystem::path moduleDirectory = modulePath.parent_path();
        const std::filesystem::path defaultContent = moduleDirectory / "Data";
        contentDirectory = std::filesystem::exists(defaultContent) ? defaultContent : moduleDirectory;
    }

    BuildPlatform *platform = engine_.GetExports().platform;
    if (!platform || !platform->CreateWindow(windowOptions, error)) return false;

    platform->SetGameContentDirectory(contentDirectory);

    if (windowOptions.headless && !engine_.ConfigureRenderer(nullptr))
    {
        if (error) *error = "Unable to disable rendering for headless execution";

        platform->DestroyWindow();
        return false;
    }

#if defined(BUILD_ENGINE_HAS_SDL2)
    // Headless runs keep the default silent backend.
    if (!windowOptions.headless && options.enableAudio)

        engine_.ConfigureAudioBackend(std::make_unique<BuildSdlAudioBackend>());
#endif

    if (!engine_.Initialize())
    {
        if (error) *error = "Engine subsystem initialization failed";

        engine_.Shutdown();
        return false;
    }

    const BuildEngineExports &exports = engine_.GetExports();

    // Started early so audio, window and module start-up messages are included.
    if (options.captureStandardStreams && !windowOptions.headless && exports.console)

        exports.console->CaptureStandardStreams();

    // Real music needs a sound font; headless runs stay silent and skip the search.
    if (exports.audio && !windowOptions.headless && options.enableAudio)
    {
        std::string soundFontMessage;
        if (exports.audio->Music().EnableDefaultSoundFont({ contentDirectory.string() }, &soundFontMessage))
            std::cout << "Music: " << soundFontMessage << '\n';
        else

            std::cout << "Music: silent (" << soundFontMessage << ")\n";
    }

    if (platform->HasWindow() && !exports.renderer)
    {
        if (error) *error = "Windowed execution requires the SDL2 and OpenGL renderer build options";

        engine_.Shutdown();
        return false;
    }
    if (exports.view)
    {
        if (!exports.view->SetViewport(platform->GetWindowWidth() > 0 ? platform->GetWindowWidth() : 640,

                                       platform->GetWindowHeight() > 0 ? platform->GetWindowHeight() : 480))
        {
            if (error) *error = "Unable to initialize the renderer viewport";

            engine_.Shutdown();
            return false;
        }
    }

    if (exports.console)
    {
        BuildConsole *console = exports.console;

        console->RegisterCommand("help", "List available console commands", [console](const BuildConsole::Arguments &)
        {

            console->AddLog("Available commands:");
            for (const BuildConsoleCommand &command : console->GetCommands())
            {
                const std::string description = command.description.empty()
                    ? std::string{} : " - " + command.description;

                console->AddLog("  " + command.name + description);
            }
        });

        console->RegisterCommand("clear", "Clear the console output", [console](const BuildConsole::Arguments &)
        {

            console->ClearLog();
        });

        console->RegisterCommand("echo", "Print text to the console", [console](const BuildConsole::Arguments &arguments)
        {
            std::string message;
            for (const std::string &argument : arguments)
            {
                if (!message.empty()) message.push_back(' ');
                message += argument;
            }

            console->AddLog(message);
        });

        console->RegisterCommand("version", "Show the engine version", [console](const BuildConsole::Arguments &)
        {

            console->AddLog("NeoBuild BuildEngine - Engine API 5, Game SDK API 7");
        });

        console->RegisterCommand("platform", "Show the target operating system and CPU architecture", [console](const BuildConsole::Arguments &)
        {
            const std::string description =
                std::string(BuildPlatform::GetOperatingSystemName()) + " " +
                BuildPlatform::GetArchitectureName() + " (" +
                std::to_string(BuildPlatform::GetPointerWidth()) + "-bit)";

            console->AddLog(description);
        });

        console->RegisterCommand("quit", "Close the game", [platform](const BuildConsole::Arguments &)
        {

            platform->RequestQuit();
        });
        console->RegisterCommand("fps", "Toggle the FPS counter and frame-time graph", [overlay = exports.debugOverlay, console](const BuildConsole::Arguments &)
        {
            if (!overlay || !overlay->IsAvailable())
            {

                console->AddLog("The ImGui overlay is not available in this build");
                return;
            }

            overlay->TogglePerformance();

            console->AddLog(std::string("Performance overlay ") +
                            (overlay->IsPerformanceVisible() ? "enabled" : "disabled"));
        });

        console->RegisterCommand("toggle_console", "Open or close the developer console", [overlay = exports.debugOverlay](const BuildConsole::Arguments &)
        {
            if (overlay) overlay->ToggleConsole();
        });

        console->AddLog("BuildEngine console ready. Press ~ to open it or type 'help'.");
    }

    if (!gameModule_.Load(modulePath, engine_.GetImports(), error))
    {

        engine_.Shutdown();
        return false;
    }

    if (gameModule_.GetGame() && exports.world)

        gameModule_.GetGame()->OnResize(exports.world->viewport.width, exports.world->viewport.height);
    if (gameModule_.GetName())

        std::cout << "Loaded game module: " << gameModule_.GetName()
                  << " " << (gameModule_.GetVersion() ? gameModule_.GetVersion() : "") << '\n';

    initialized_ = true;
    quitRequested_ = false;
    return true;
}

int BuildApplication::RunMainLoop(const BuildApplicationOptions &options, std::string *error)
{
    const BuildEngineImports &engineImports = engine_.GetImports();
    const BuildGameImports &imports = gameModule_.GetImports();
    BuildPlatform &platform = *engineImports.platform;
    BuildGame &game = *gameModule_.GetGame();
    BuildInputSystem *input = imports.input;
    BuildViewSystem *view = engineImports.view;
    BuildRenderer *renderer = engineImports.renderer;
    BuildTimer *timer = imports.timer;
    BuildAudio *audio = imports.audio;
    BuildDebugOverlay *debugOverlay = engineImports.debugOverlay;
    BuildAnmPlayer *animations = engineImports.animations;

    if (platform.IsHeadless() && options.maximumFrames == 0)
    {
        if (error) *error = "Headless mode requires a finite --frames value";
        return 1;
    }

    std::vector<BuildInputEvent> events;

    events.reserve(64);
    double accumulator = 0.0;
    std::uint64_t frameCount = 0;
    const double fixedStep = options.fixedUpdateSeconds;
    const double maximumFrameDelta = 0.25;

    while (!quitRequested_ && platform.IsRunning())
    {
        if (input) input->ResetFrameState();
        if (!platform.PollEvents(events)) break;

        for (const BuildInputEvent &event : events)
        {
            const bool consoleWasOpen = debugOverlay && debugOverlay->IsConsoleOpen();
            const bool overlayConsumed = debugOverlay && debugOverlay->ProcessEvent(event);
            const bool consoleIsOpen = debugOverlay && debugOverlay->IsConsoleOpen();
            if (input && consoleWasOpen != consoleIsOpen) input->ClearState();
            if (consoleWasOpen != consoleIsOpen)

                platform.SetMouseCapture(false);
            if (input && !overlayConsumed) input->ProcessEvent(event);

            if (event.type == BuildInputEventType::Quit)
            {
                quitRequested_ = true;
                break;
            }
            // Escape belongs to the active game. The host only quits for a window-close
            // event or an explicit quit request from the game.
            if (event.type == BuildInputEventType::WindowResized && view &&
                event.width > 0 && event.height > 0)
            {

                view->SetViewport(static_cast<std::uint32_t>(event.width),
                                  static_cast<std::uint32_t>(event.height));

                game.OnResize(static_cast<std::uint32_t>(event.width),
                              static_cast<std::uint32_t>(event.height));
            }
            // Window focus events must reach the game even while the console owns input.
            if (!overlayConsumed || event.type == BuildInputEventType::FocusLost ||
                event.type == BuildInputEventType::FocusGained)

                game.HandleInput(event);
        }
        if (quitRequested_) break;

        double deltaSeconds = timer ? timer->GetDeltaSeconds() : fixedStep;
        if (!std::isfinite(deltaSeconds) || deltaSeconds < 0.0) deltaSeconds = 0.0;
        deltaSeconds = std::min(deltaSeconds, maximumFrameDelta);
        const bool consoleOpen = debugOverlay && debugOverlay->IsConsoleOpen();
        if (debugOverlay) debugOverlay->PrepareFrame(deltaSeconds);

        if (consoleOpen)
        {
            // The console takes keyboard and mouse control while it is open.
            accumulator = 0.0;
        }
        else
        {
            // Active engine cinematics advance before game code observes their frame/state.
            if (animations) animations->Update(deltaSeconds);
            accumulator += deltaSeconds;

            std::uint32_t fixedSteps = 0;
            while (accumulator >= fixedStep && fixedSteps < options.maximumCatchUpSteps)
            {

                game.FixedUpdate(fixedStep);
                accumulator -= fixedStep;
                ++fixedSteps;
            }
            if (fixedSteps == options.maximumCatchUpSteps && accumulator >= fixedStep)
                accumulator = std::fmod(accumulator, fixedStep);


            game.Update(deltaSeconds);
        }
        if (audio) audio->Update();

        BuildGameFrameContext frame;
        frame.engine = &imports;
        frame.deltaSeconds = deltaSeconds;
        frame.fixedDeltaSeconds = fixedStep;
        frame.interpolation = accumulator / fixedStep;
        frame.frameNumber = frameCount;
        frame.quitRequested = &quitRequested_;

        game.Render(frame);
        if (animations && animations->IsPlaying()) animations->Render();

        if (renderer && view)
        {
            if (!view->RenderFrame())
            {
                if (error) *error = "Renderer failed while drawing frame " + std::to_string(frameCount);
                return 2;
            }
        } else
        {
            if (view) view->ClearOverlay();
            if (timer) timer->Pump();
            if (imports.world) ++imports.world->frameNumber;
        }

        if (!platform.Present())
        {
            if (error) *error = "Platform presentation failed";
            return 3;
        }

        ++frameCount;
        if (options.maximumFrames != 0 && frameCount >= options.maximumFrames)
            quitRequested_ = true;
        if (input && input->IsQuitRequested()) quitRequested_ = true;
    }

    return 0;
}

bool BuildApplication::Run(const BuildApplicationOptions &options, std::string *error)
{
    if (!Initialize(options, error))
    {

        Shutdown();
        return false;
    }

    const int result = RunMainLoop(options, error);

    Shutdown();
    return result == 0;
}

void BuildApplication::RequestQuit() noexcept
{
    quitRequested_ = true;
    if (engine_.GetExports().platform) engine_.GetExports().platform->RequestQuit();
}

void BuildApplication::Shutdown() noexcept
{
    if (!initialized_ && !gameModule_.IsLoaded())
    {
        // The platform window may have been created before engine initialization.
        if (engine_.GetExports().platform)

            engine_.GetExports().platform->DestroyWindow();
        return;
    }

    // Keep the graphics context alive while the game and renderer release resources.

    gameModule_.Unload();

    engine_.Shutdown();
    initialized_ = false;
    quitRequested_ = false;
}

BuildEngine &BuildApplication::GetEngine() noexcept { return engine_; }

const BuildEngine &BuildApplication::GetEngine() const noexcept { return engine_; }

BuildGame *BuildApplication::GetGame() noexcept { return gameModule_.GetGame(); }
