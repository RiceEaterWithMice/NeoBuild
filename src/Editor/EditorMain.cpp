// BuildEditor host: SDL2 window + OpenGL 3 context + Dear ImGui.
#include "EditorDataDiscovery.h"
#include "EditorDocument.h"
#include "EditorUi.h"
#include "IconsFontAwesome6.h"
#include "../Engine/Systems/BuildImGuiStyle.h"
#include "../Engine/Runtime/BuildGameSession.h"
#include "../Engine/Runtime/BuildGameManifest.h"
#include "../Engine/Platform/BuildPlatform.h"
#include "../Engine/Systems/BuildDebugOverlay.h"
#include "../Engine/Audio/BuildAudioBackend.h"
#include "../Engine/Audio/BuildAudio.h"
#include "../Engine/Resources/BuildFileSystem.h"

#include <imgui.h>
#if !defined(BUILD_ENGINE_HAS_IMGUI)
    #include <imgui_impl_opengl3.h>
#endif
#include <imgui_impl_sdl2.h>

#include <SDL.h>
#include <SDL_opengl.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <limits>
#include <filesystem>
#include <iostream>
#include <memory>
#include <chrono>
#include <array>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

static void PrintUsage(const char *executable)
{
    std::cout
        << "BuildEditor - Build map editor\n\n"
        << "Usage: " << executable << " [options] [map]\n\n"
        << "Options:\n"
        << "  --game <dir>        Game project folder containing game.json and Data/.\n"
        << "                      Without it the editor reuses the last choice or lets you browse.\n"
        << "                      Set BUILD_GAME_DIR to add a search folder.\n"
        << "  --module <json>     Game module manifest to load in the Game tab.\n"
        << "  --width <pixels>    Window width (default 1440)\n"
        << "  --height <pixels>   Window height (default 900)\n"
        << "  --frames <count>    Exit after a fixed number of frames\n"
        << "  --screenshot <bmp>  Write a BMP of the last frame (use with --frames)\n"
        << "  --help              Show this help\n";
}

static bool ParseInt(std::string_view text, int &value)
{
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

// Case-insensitive lookup so original upper-case file names work on Linux.
static fs::path FindFile(const fs::path &directory, std::string_view name)
{
    std::error_code ec;
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
    {
        std::string candidate = it->path().filename().string();
        std::transform(candidate.begin(), candidate.end(), candidate.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (candidate == name) return it->path();
    }
    return {};
}

// Loads tables, palette and tile art from a loose folder or from a GRP.
static bool LoadGameData(BuildEngine &engine, const EditorDataCandidate &candidate, std::string *error)
{
    const BuildEngineExports &exports = engine.GetExports();
    if (!exports.assets || !exports.palette || !exports.art)
    {
        if (error) *error = "engine services are not available";
        return false;
    }
    if (!candidate.archive.empty())
    {
        if (!exports.fileSystem || !exports.fileSystem->MountGroupArchive(candidate.archive))
        {
            if (error) *error = "could not open " + candidate.archive.string();
            return false;
        }
        exports.assets->LoadTables("TABLES.DAT");
        exports.palette->LoadPaletteData("PALETTE.DAT");
        if (!exports.art->LoadArchives("TILES000.ART"))
        {
            if (error) *error = "could not load TILES000.ART from " + candidate.archive.string();
            return false;
        }
        return true;
    }
    if (const fs::path tables = FindFile(candidate.dataDirectory, "tables.dat"); !tables.empty())
        exports.assets->LoadTables(tables);
    if (const fs::path palette = FindFile(candidate.dataDirectory, "palette.dat"); !palette.empty())
        exports.palette->LoadPaletteData(palette);
    const fs::path art = FindFile(candidate.dataDirectory, "tiles000.art");
    if (art.empty() || !exports.art->LoadArchives(art))
    {
        if (error) *error = "could not load TILES000.ART from " + candidate.dataDirectory.string();
        return false;
    }
    return true;
}

static void LoadEditorImGuiSettings(BuildFileSystem *fileSystem, const fs::path &projectDirectory)
{
    if (!fileSystem || projectDirectory.empty()) return;
    std::vector<std::uint8_t> settings;
    if (fileSystem->ReadFile(projectDirectory / "imgui.ini", settings) && !settings.empty())
        ImGui::LoadIniSettingsFromMemory(
            reinterpret_cast<const char *>(settings.data()), settings.size());
}

static void SaveEditorImGuiSettings(BuildFileSystem *fileSystem, const fs::path &projectDirectory)
{
    if (!fileSystem || projectDirectory.empty()) return;
    std::size_t size = 0;
    const char *settings = ImGui::SaveIniSettingsToMemory(&size);
    if (!settings || size == 0) return;
    const std::vector<std::uint8_t> bytes(settings, settings + size);
    if (!fileSystem->WriteFile(projectDirectory / "imgui.ini", bytes))
        std::cerr << "BuildEditor: could not save imgui.ini in " << projectDirectory << '\n';
}

static bool SaveScreenshot(const fs::path &path, int width, int height)
{
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return false;
    // OpenGL rows start at the bottom.
    for (int y = 0; y < height; ++y)
    {
        const std::uint8_t *source = &pixels[static_cast<std::size_t>(height - 1 - y) * static_cast<std::size_t>(width) * 4u];
        std::copy(source, source + static_cast<std::size_t>(width) * 4u,
                  static_cast<std::uint8_t *>(surface->pixels) + static_cast<std::size_t>(y) * static_cast<std::size_t>(surface->pitch));
    }
    const int result = SDL_SaveBMP(surface, path.string().c_str());
    SDL_FreeSurface(surface);
    return result == 0;
}

int main(int argc, char **argv)
{
    int width = 1440;
    int height = 900;
    int maximumFrames = 0;
    fs::path gameDirectory;
    fs::path mapPath;
    fs::path screenshotPath;
    fs::path gameManifestPath;

    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument(argv[i]);
        const auto value = [&]() -> const char *
        {
            if (i + 1 >= argc)
            {
                std::cerr << "Missing value for " << argument << '\n';
                return nullptr;
            }
            return argv[++i];
        };
        if (argument == "--help" || argument == "-h")
        {
            PrintUsage(argv[0]);
            return 0;
        } else if (argument == "--game")
        {
            const char *v = value();
            if (!v) return 2;
            gameDirectory = fs::u8path(v);
        } else if (argument == "--module")
        {
            const char *v = value();
            if (!v) return 2;
            gameManifestPath = fs::u8path(v);
        } else if (argument == "--width" || argument == "--height" || argument == "--frames")
        {
            const char *v = value();
            int parsed = 0;
            if (!v || !ParseInt(v, parsed) || parsed <= 0 || parsed > 16384)
            {
                std::cerr << "Invalid value for " << argument << '\n';
                return 2;
            }
            (argument == "--width" ? width : argument == "--height" ? height : maximumFrames) = parsed;
        } else if (argument == "--screenshot")
        {
            const char *v = value();
            if (!v) return 2;
            screenshotPath = fs::u8path(v);
        } else if (!argument.empty() && argument[0] == '-')
        {
            std::cerr << "Unknown option: " << argument << '\n';
            PrintUsage(argv[0]);
            return 2;
        } else mapPath = fs::u8path(std::string(argument));
    }

    BuildEngine engine;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "BuildEditor: SDL_Init failed: " << SDL_GetError() << '\n';
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
#if defined(__APPLE__)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

    SDL_Window *window = SDL_CreateWindow("Build Editor", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window)
    {
        std::cerr << "BuildEditor: SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context)
    {
        std::cerr << "BuildEditor: could not create an OpenGL context: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (SDL_GL_MakeCurrent(window, context) != 0)
    {
        std::cerr << "BuildEditor: could not make the OpenGL context current: " << SDL_GetError() << '\n';
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
    if (!engine.GetExports().platform ||
        !engine.GetExports().platform->AttachExternalWindow(
            window, context,
            static_cast<std::uint32_t>(std::max(1, drawableWidth)),
            static_cast<std::uint32_t>(std::max(1, drawableHeight))))
    {
        std::cerr << "BuildEditor: the engine could not attach to the editor window\n";
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

#if defined(BUILD_ENGINE_HAS_IMGUI)
    const BuildEngineExports &engineExports = engine.GetExports();
    if (engineExports.imguiAllocate && engineExports.imguiFree)
        ImGui::SetAllocatorFunctions(
            engineExports.imguiAllocate,
            engineExports.imguiFree,
            engineExports.imguiAllocatorUserData);
#endif
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &editorIo = ImGui::GetIO();
    editorIo.IniFilename = nullptr;
    editorIo.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    BuildSetDarkPastelImGuiStyle();

    if (!ImGui_ImplSDL2_InitForOpenGL(window, context))
    {
        std::cerr << "BuildEditor: could not initialize the ImGui SDL2 backend\n";
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
#if !defined(BUILD_ENGINE_HAS_IMGUI)
    if (!ImGui_ImplOpenGL3_Init("#version 130"))
    {
        std::cerr << "BuildEditor: could not initialize the ImGui OpenGL3 backend\n";
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
#endif

#if defined(BUILD_ENGINE_HAS_IMGUI)
    // The engine uses this host context through its own static ImGui copy.
    if (engine.GetExports().debugOverlay)
        engine.GetExports().debugOverlay->SetHostContext(ImGui::GetCurrentContext());
#endif
    if (engine.GetExports().debugOverlay)
        engine.GetExports().debugOverlay->SetConsoleEnabled(false);
    if (!engine.Initialize())
    {
        std::cerr << "BuildEditor: shared engine runtime initialization failed\n";
        engine.Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    char *basePath = SDL_GetBasePath();
    const fs::path iconFontPath = basePath
        ? fs::u8path(basePath) / "Fonts" / "fa-solid-900.ttf" : fs::path{};
    if (basePath) SDL_free(basePath);
    std::vector<std::uint8_t> iconFontData;
    if (iconFontPath.empty() || !engine.GetExports().fileSystem ||
        !engine.GetExports().fileSystem->ReadFile(iconFontPath, iconFontData) ||
        iconFontData.empty() ||
        iconFontData.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
        std::cerr << "BuildEditor: could not read Fonts/fa-solid-900.ttf\n";
        engine.Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    void *ownedIconFontData = ImGui::MemAlloc(iconFontData.size());
    if (!ownedIconFontData)
    {
        std::cerr << "BuildEditor: could not allocate the icon font data\n";
        engine.Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::memcpy(ownedIconFontData, iconFontData.data(), iconFontData.size());
    const ImWchar iconRanges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
    ImFontConfig iconFontConfig;
    iconFontConfig.MergeMode = true;
    iconFontConfig.PixelSnapH = true;
    iconFontConfig.GlyphMinAdvanceX = 16.0f;
    if (!ImGui::GetIO().Fonts->AddFontFromMemoryTTF(
            ownedIconFontData, static_cast<int>(iconFontData.size()),
            16.0f, &iconFontConfig, iconRanges))
    {
        ImGui::MemFree(ownedIconFontData);
        std::cerr << "BuildEditor: could not register the Font Awesome icon font\n";
        engine.Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    if (!engine.GetExports().renderer || !engine.GetExports().view ||
        !engine.GetExports().debugOverlay)
    {
        std::cerr << "BuildEditor: shared OpenGL renderer services are unavailable\n";
        engine.Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (engine.GetExports().console &&
        !engine.GetExports().console->CaptureStandardStreams())
        engine.GetExports().console->AddLog("Warning: standard output could not be captured");

    fs::path preferenceDirectory;
    if (char *preferences = SDL_GetPrefPath("BuildEngine", "BuildEditor"))
    {
        preferenceDirectory = fs::u8path(preferences);
        SDL_free(preferences);
    }

    int exitCode = 0;
    {
        auto gameEngine = std::make_unique<BuildEngine>();
        BuildGameSession gameSession;
        EditorDocument document(engine);
        EditorUi ui(document);
        if (!gameManifestPath.empty())
            ui.SetGameManifestPath(gameManifestPath);
        ui.SetConsole(engine.GetExports().console);
        ui.SetAdditionalConsole(gameEngine->GetExports().console);
        if (!preferenceDirectory.empty())
            ui.SetRecentItemsFile(preferenceDirectory / "recent_maps.txt");
        ui.SetTextureCallbacks(
            [](const std::uint8_t *rgba, int w, int h) -> std::uint64_t
            {
                GLuint texture = 0;
                glGenTextures(1, &texture);
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
                return texture;
            },
            [](std::uint64_t handle)
            {
                const GLuint texture = static_cast<GLuint>(handle);
                glDeleteTextures(1, &texture);
            });

        // The chosen game folder is remembered between runs.
        const fs::path choiceFile = preferenceDirectory.empty()
            ? fs::path() : preferenceDirectory / "game_dir.txt";
        fs::path activeGameDataDirectory;
        fs::path projectDirectory;
        const auto findGameManifest = [](const fs::path &directory)
        {
            if (directory.empty()) return fs::path{};
            if (const fs::path manifest = FindFile(directory, "game.json"); !manifest.empty())
                return manifest;
            return FindFile(directory.parent_path(), "game.json");
        };
        ui.SetDataCallbacks(
            [&argv]() { return EditorDataDiscovery::Scan(EditorDataDiscovery::DefaultRoots(argv[0])); },
            [&engine, &ui, &activeGameDataDirectory, &projectDirectory, &gameManifestPath, choiceFile, &findGameManifest](
                const EditorDataCandidate &candidate, std::string *error)
            {
                if (!LoadGameData(engine, candidate, error)) return false;
                if (projectDirectory != candidate.directory)
                {
                    SaveEditorImGuiSettings(engine.GetExports().fileSystem, projectDirectory);
                    if (!projectDirectory.empty() && engine.GetExports().fileSystem)
                    {
                        const std::string previousSettings = ui.SaveSettings();
                        const std::vector<std::uint8_t> previousBytes(previousSettings.begin(), previousSettings.end());
                        engine.GetExports().fileSystem->WriteFile(projectDirectory / "editor.settings", previousBytes);
                    }
                    ui.SetGameManifestPath({});
                }
                activeGameDataDirectory = candidate.dataDirectory;
                projectDirectory = candidate.directory;
                ui.SetProjectDirectory(projectDirectory);
                LoadEditorImGuiSettings(engine.GetExports().fileSystem, projectDirectory);
                std::vector<std::uint8_t> editorSettings;
                if (engine.GetExports().fileSystem && engine.GetExports().fileSystem->ReadFile(projectDirectory / "editor.settings", editorSettings))
                    ui.LoadSettings(std::string(editorSettings.begin(), editorSettings.end()));
                ui.SetRecentItemsFile(projectDirectory / "recent_maps.txt");
                if (gameManifestPath.empty())
                {
                    ui.SetGameManifestPath({});
                    const fs::path manifest = findGameManifest(candidate.directory);
                    if (!manifest.empty()) ui.SetGameManifestPath(manifest);
                } else
                    ui.SetGameManifestPath(gameManifestPath);
                ui.LoadGameModule();
                if (!choiceFile.empty()) EditorDataDiscovery::SaveChoice(choiceFile, candidate.directory);
                return true;
            });

        ui.SetGameCallbacks(
            [&gameEngine, &gameSession, &ui, window, context, &activeGameDataDirectory](
                const fs::path &manifestPath, std::string *error)
            {
                BuildGameManifest manifestLoader;
                BuildGameManifestData manifest;
                if (!manifestLoader.Load(manifestPath, manifest, error)) return false;
                if (manifest.apiVersion != BuildGameApiVersion)
                {
                    if (error) *error = "The selected game manifest uses an unsupported SDK version";
                    return false;
                }

                const fs::path manifestDirectory =
                    fs::absolute(manifestPath).parent_path();
                const fs::path modulePath =
                    (manifestDirectory / manifest.module).lexically_normal();
                const fs::path contentDirectory = activeGameDataDirectory.empty()
                    ? (manifestDirectory / manifest.contentDirectory).lexically_normal()
                    : activeGameDataDirectory;

                if (!gameEngine->IsInitialized())
                {
#if defined(BUILD_ENGINE_HAS_SDL2)
                    if (!gameEngine->ConfigureAudioBackend(std::make_unique<BuildSdlAudioBackend>()))
                    {
                        if (error) *error = "Could not configure game audio";
                        return false;
                    }
#endif
                    int drawableWidth = 0;
                    int drawableHeight = 0;
                    SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
#if defined(BUILD_ENGINE_HAS_IMGUI)
                    if (gameEngine->GetExports().debugOverlay)
                        gameEngine->GetExports().debugOverlay->SetHostContext(ImGui::GetCurrentContext());
#endif
                    if (gameEngine->GetExports().debugOverlay)
                    {
                        gameEngine->GetExports().debugOverlay->SetConsoleEnabled(false);
                        gameEngine->GetExports().debugOverlay->SetPerformanceVisible(false);
                    }

                    if (!gameEngine->GetExports().platform ||
                        !gameEngine->GetExports().platform->AttachExternalWindow(
                            window, context,
                            static_cast<std::uint32_t>(std::max(1, drawableWidth)),
                            static_cast<std::uint32_t>(std::max(1, drawableHeight))))
                    {
                        if (error) *error = "The game engine could not attach to the editor window";
                        gameEngine->Shutdown();
                        return false;
                    }

                    if (!gameEngine->Initialize())
                    {
                        if (error) *error = "The game engine could not initialize";
                        gameEngine->Shutdown();
                        return false;
                    }
                }

                if (gameEngine->GetExports().audio)
                {
                    std::string soundFontMessage;
                    if (gameEngine->GetExports().audio->Music().EnableDefaultSoundFont(
                        { contentDirectory.u8string() }, &soundFontMessage))
                        ui.Post("Music: " + soundFontMessage);
                    else
                        ui.Post("Music: silent (" + soundFontMessage + ")");
                }

                if (gameSession.Initialize(*gameEngine, modulePath, contentDirectory, error))
                    return true;

                gameSession.Shutdown();
                gameEngine->Shutdown();
                return false;
            },
            [&gameEngine, &gameSession]()
            {
                gameSession.Shutdown();
                gameEngine->Shutdown();
            },
            [&gameSession, &engine, &document](std::string *error)
            {
                if (!engine.GetExports().maps)
                {
                    if (error) *error = "The editor map service is unavailable";
                    return false;
                }

                fs::path filename = document.GetPath().filename();
                if (filename.empty() && !document.World().mapName.empty())
                    filename = fs::u8path(document.World().mapName);
                if (filename.empty()) filename = "editor_play.map";
                if (filename.extension().empty()) filename += ".map";

                std::error_code directoryError;
                const fs::path temporaryDirectory = fs::temp_directory_path(directoryError);
                if (directoryError)
                {
                    if (error) *error = "Could not find the temporary folder for Play from here";
                    return false;
                }
                const fs::path playDirectory = temporaryDirectory / "NeoBuildEditorPlay";
                fs::create_directories(playDirectory, directoryError);
                if (directoryError)
                {
                    if (error) *error = "Could not create the temporary Play from here folder";
                    return false;
                }
                const fs::path playMap = playDirectory / filename;
                if (!engine.GetExports().maps->Save(playMap))
                {
                    if (error) *error = "The edited map could not be saved for Play from here";
                    return false;
                }
                return gameSession.PlayFromEditorMap(playMap, error);
            });

        bool gameLoaded = false;
        const auto tryDirectory = [&](const fs::path &directory, bool report)
        {
            EditorDataCandidate candidate;
            std::string error;
            if (EditorDataDiscovery::Inspect(directory, candidate) &&
                LoadGameData(engine, candidate, &error))
            {
                if (projectDirectory != candidate.directory)
                {
                    SaveEditorImGuiSettings(engine.GetExports().fileSystem, projectDirectory);
                    if (!projectDirectory.empty() && engine.GetExports().fileSystem)
                    {
                        const std::string previousSettings = ui.SaveSettings();
                        const std::vector<std::uint8_t> previousBytes(previousSettings.begin(), previousSettings.end());
                        engine.GetExports().fileSystem->WriteFile(projectDirectory / "editor.settings", previousBytes);
                    }
                    ui.SetGameManifestPath({});
                }
                activeGameDataDirectory = candidate.dataDirectory;
                projectDirectory = candidate.directory;
                ui.SetProjectDirectory(projectDirectory);
                LoadEditorImGuiSettings(engine.GetExports().fileSystem, projectDirectory);
                std::vector<std::uint8_t> editorSettings;
                if (engine.GetExports().fileSystem &&
                    engine.GetExports().fileSystem->ReadFile(projectDirectory / "editor.settings", editorSettings))
                    ui.LoadSettings(std::string(editorSettings.begin(), editorSettings.end()));
                ui.SetRecentItemsFile(projectDirectory / "recent_maps.txt");
                if (gameManifestPath.empty())
                {
                    ui.SetGameManifestPath({});
                    const fs::path manifest = findGameManifest(candidate.directory);
                    if (!manifest.empty()) ui.SetGameManifestPath(manifest);
                } else
                    ui.SetGameManifestPath(gameManifestPath);
                ui.LoadGameModule();
                if (!choiceFile.empty())
                    EditorDataDiscovery::SaveChoice(choiceFile, candidate.directory);
                return true;
            }
            if (report)
                std::cerr << "BuildEditor: no usable game in " << directory
                          << (error.empty() ? "" : ": " + error) << '\n';
            return false;
        };
        if (!gameDirectory.empty())
            gameLoaded = tryDirectory(gameDirectory, true);
        else
        {
            fs::path saved;
            if (!choiceFile.empty() && EditorDataDiscovery::LoadChoice(choiceFile, saved))
                gameLoaded = tryDirectory(saved, false);
        }
        if (!gameLoaded)
            ui.PromptForData(EditorDataDiscovery::Scan(EditorDataDiscovery::DefaultRoots(argv[0])));

        if (!mapPath.empty())
        {
            std::string error;
            if (document.Load(mapPath, &error))
            {
                ui.Post("Opened " + mapPath.string());
                ui.RememberRecentItem(mapPath);
                ui.FitView();
            }
            else ui.Post(error);
            std::error_code ec;
            const fs::path parent = fs::absolute(mapPath, ec).parent_path();
            if (!ec) ui.SetStartDirectory(parent);
        }
        else if (!gameDirectory.empty()) ui.SetStartDirectory(gameDirectory);

        int frame = 0;
        bool running = true;
        std::string lastThreeDStatus;
        std::string lastGameStatus;
        std::string lastPostedGameStatus;
        std::string lastTitle;
        std::uint64_t gameFrameNumber = 0;
        std::vector<BuildInputEvent> gameEvents;
        gameEvents.reserve(64);
        auto lastGameFrameTime = std::chrono::steady_clock::now();
        std::array<std::uint32_t, 4> lastGameViewport{};
        bool hasGameViewport = false;
        bool gameHadInputFocus = false;
        bool skipConsoleToggleText = false;
        while (running)
        {
            gameSession.BeginInputFrame();
            gameEvents.clear();
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                const bool graveKey =
                    (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) &&
                    event.key.keysym.scancode == SDL_SCANCODE_GRAVE;
                if (event.type == SDL_KEYDOWN && graveKey && !event.key.repeat &&
                    (!ImGui::GetIO().WantTextInput || ui.IsConsoleOpen()))
                {
                    const bool consoleWasOpen = ui.IsConsoleOpen();
                    ui.ToggleConsole();
                    if (gameSession.IsActive() && consoleWasOpen != ui.IsConsoleOpen())
                    {
                        gameSession.ClearInputState();
                        if (gameEngine->GetExports().platform)
                            gameEngine->GetExports().platform->SetMouseCapture(false);
                    }
                    skipConsoleToggleText = true;
                    continue;
                }
                if (event.type == SDL_KEYUP && graveKey && skipConsoleToggleText)
                {
                    skipConsoleToggleText = false;
                    continue;
                }
                if (event.type == SDL_TEXTINPUT && skipConsoleToggleText)
                {
                    skipConsoleToggleText = false;
                    continue;
                }

                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) ui.RequestQuit();
                if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window))
                    ui.RequestQuit();

                if (gameSession.IsActive())
                {
                    BuildInputEvent gameEvent;
                    if (BuildPlatform::TranslateNativeEvent(&event, gameEvent))
                        gameEvents.push_back(gameEvent);
                }
            }
            if (ui.WantsQuit()) break;

#if defined(BUILD_ENGINE_HAS_IMGUI)
            if (!engine.GetExports().debugOverlay->BeginHostFrame())
            {
                std::cerr << "BuildEditor: the shared imslug renderer could not begin a frame\n";
                exitCode = 1;
                break;
            }
#else
            ImGui_ImplOpenGL3_NewFrame();
#endif
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();
            ui.Draw();
            const bool gameViewportVisible = ui.IsGameViewportVisible();

            if (gameSession.IsActive() && gameEngine->GetExports().audio)
            {
                const bool shouldPauseAudio = EditorUi::ShouldPauseGameAudio(
                    ui.IsGameViewportVisible(), ui.IsGamePaused());
                if (gameEngine->GetExports().audio->IsPaused() != shouldPauseAudio)
                {
                    if (shouldPauseAudio) gameEngine->GetExports().audio->Pause();
                    else gameEngine->GetExports().audio->Resume();
                }
            }

            if (gameSession.IsActive())
            {
                const bool gameHasInputFocus = ui.WantsGameInput();
                if (gameHadInputFocus && !gameHasInputFocus)
                {
                    BuildInputEvent focusLost;
                    focusLost.type = BuildInputEventType::FocusLost;
                    gameSession.HandleInput(focusLost);
                }
                gameHadInputFocus = gameHasInputFocus;
                const auto &bounds = ui.GetGameViewportBounds();
                const bool mouseCaptured = SDL_GetRelativeMouseMode() == SDL_TRUE;
                for (BuildInputEvent gameEvent : gameEvents)
                {
                    const bool focusEvent =
                        gameEvent.type == BuildInputEventType::FocusLost ||
                        gameEvent.type == BuildInputEventType::FocusGained;
                    bool routeEvent = focusEvent ||
                        (ui.WantsGameInput() && !ui.IsConsoleOpen());
                    const bool mouseEvent =
                        gameEvent.type == BuildInputEventType::MouseMoved ||
                        gameEvent.type == BuildInputEventType::MouseButtonDown ||
                        gameEvent.type == BuildInputEventType::MouseButtonUp ||
                        gameEvent.type == BuildInputEventType::MouseWheel;
                    if (mouseEvent && !mouseCaptured && routeEvent)
                    {
                        int mouseX = gameEvent.mouseX;
                        int mouseY = gameEvent.mouseY;
                        if (gameEvent.type == BuildInputEventType::MouseWheel)
                            SDL_GetMouseState(&mouseX, &mouseY);
                        routeEvent = mouseX >= bounds[0] && mouseX < bounds[0] + bounds[2] &&
                            mouseY >= bounds[1] && mouseY < bounds[1] + bounds[3];
                    }
                    if (!routeEvent) continue;

                    if (routeEvent && mouseEvent)
                    {
                        if (mouseCaptured)
                        {
                            gameEvent.mouseX = static_cast<std::int32_t>(std::lround(bounds[2] * 0.5f));
                            gameEvent.mouseY = static_cast<std::int32_t>(std::lround(bounds[3] * 0.5f));
                        } else
                        {
                            gameEvent.mouseX -= static_cast<std::int32_t>(std::lround(bounds[0]));
                            gameEvent.mouseY -= static_cast<std::int32_t>(std::lround(bounds[1]));
                        }
                    }
                    gameSession.HandleInput(gameEvent);
                }
            }

            if (ui.GetTitle() != lastTitle)
            {
                lastTitle = ui.GetTitle();
                SDL_SetWindowTitle(window, lastTitle.c_str());
            }

            int drawableWidth = 0;
            int drawableHeight = 0;
            SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
            glViewport(0, 0, drawableWidth, drawableHeight);
            glDisable(GL_SCISSOR_TEST);
            glClearColor(0.08f, 0.08f, 0.09f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            if (ui.IsThreeDMode())
            {
                std::string renderStatus;
                BuildViewSystem *view = engine.GetExports().view;
                BuildConsole *console = engine.GetExports().console;
                if (!view || !engine.GetExports().renderer)
                    renderStatus = "The shared 3D renderer is unavailable";
                else if (engine.GetWorld().sectors.empty() || engine.GetWorld().walls.empty())
                    renderStatus = "No map geometry is loaded for the 3D viewport";
                else if (ui.GetThreeDViewportBounds()[2] <= 0.0f ||
                         ui.GetThreeDViewportBounds()[3] <= 0.0f)
                    renderStatus.clear();
                else
                {
                    const std::array<float, 4> &bounds = ui.GetThreeDViewportBounds();
                    const ImGuiIO &io = ImGui::GetIO();
                    const double scaleX = io.DisplaySize.x > 0.0f
                        ? static_cast<double>(drawableWidth) / io.DisplaySize.x : 1.0;
                    const double scaleY = io.DisplaySize.y > 0.0f
                        ? static_cast<double>(drawableHeight) / io.DisplaySize.y : 1.0;
                    const int viewportX = std::clamp(
                        static_cast<int>(std::lround(bounds[0] * scaleX)), 0, drawableWidth);
                    const int viewportTop = std::clamp(
                        static_cast<int>(std::lround(bounds[1] * scaleY)), 0, drawableHeight);
                    const int viewportWidth = std::clamp(
                        static_cast<int>(std::lround(bounds[2] * scaleX)),
                        0, drawableWidth - viewportX);
                    const int viewportHeight = std::clamp(
                        static_cast<int>(std::lround(bounds[3] * scaleY)),
                        0, drawableHeight - viewportTop);
                    const int viewportY = drawableHeight - viewportTop - viewportHeight;
                    if (viewportWidth <= 0 || viewportHeight <= 0)
                        renderStatus = "The 3D map viewport has no drawable area";
                    else if (!view->SetViewport(
                        static_cast<std::uint32_t>(viewportX),
                        static_cast<std::uint32_t>(viewportY),
                        static_cast<std::uint32_t>(viewportWidth),
                        static_cast<std::uint32_t>(viewportHeight)))
                        renderStatus = "The engine rejected the 3D viewport size";
                    else
                    {
                        view->SetRenderCamera(ui.GetThreeDCamera());
                        if (!view->RenderEditorFrame(ui.SimulatesWorld()))
                            renderStatus = "The shared engine renderer failed to draw the 3D world";
                    }
                }

                if (!renderStatus.empty())
                {
                    if (renderStatus != lastThreeDStatus)
                        ui.Post(renderStatus);
                    lastThreeDStatus = renderStatus;
                } else if (!lastThreeDStatus.empty())
                {
                    if (console)
                        console->AddLog("The 3D viewport renderer recovered");
                    lastThreeDStatus.clear();
                }
            }

            if (gameSession.IsActive() && ui.IsGameViewportVisible())
            {
                const auto &bounds = ui.GetGameViewportBounds();
                const ImGuiIO &io = ImGui::GetIO();
                const double scaleX = io.DisplaySize.x > 0.0f
                    ? static_cast<double>(drawableWidth) / io.DisplaySize.x : 1.0;
                const double scaleY = io.DisplaySize.y > 0.0f
                    ? static_cast<double>(drawableHeight) / io.DisplaySize.y : 1.0;
                const int viewportX = std::clamp(
                    static_cast<int>(std::lround(bounds[0] * scaleX)), 0, drawableWidth);
                const int viewportTop = std::clamp(
                    static_cast<int>(std::lround(bounds[1] * scaleY)), 0, drawableHeight);
                const int viewportWidth = std::clamp(
                    static_cast<int>(std::lround(bounds[2] * scaleX)),
                    0, drawableWidth - viewportX);
                const int viewportHeight = std::clamp(
                    static_cast<int>(std::lround(bounds[3] * scaleY)),
                    0, drawableHeight - viewportTop);
                const int viewportY = drawableHeight - viewportTop - viewportHeight;
                const std::array<std::uint32_t, 4> viewport = {
                    static_cast<std::uint32_t>(viewportX),
                    static_cast<std::uint32_t>(viewportY),
                    static_cast<std::uint32_t>(viewportWidth),
                    static_cast<std::uint32_t>(viewportHeight)
                };
                if (viewportWidth > 0 && viewportHeight > 0)
                {
                    if (!hasGameViewport || viewport != lastGameViewport)
                    {
                        if (!gameSession.SetViewport(viewport[0], viewport[1],
                                                     viewport[2], viewport[3]))
                            lastGameStatus = "The game viewport could not be resized";
                        else
                        {
                            lastGameViewport = viewport;
                            hasGameViewport = true;
                        }
                    }

                    if (lastGameStatus.empty() || lastGameStatus ==
                        "The game viewport could not be resized")
                    {
                        const auto now = std::chrono::steady_clock::now();
                        const double deltaSeconds =
                            std::chrono::duration<double>(now - lastGameFrameTime).count();
                        lastGameFrameTime = now;
                        if (!ui.IsGamePaused())
                            gameSession.Update(deltaSeconds, 1.0 / 60.0, 8,
                                               gameFrameNumber, ui.IsConsoleOpen());
                        std::string error;
                        if (!gameSession.Render(deltaSeconds, 1.0 / 60.0,
                                                gameFrameNumber, &error))
                            lastGameStatus = error.empty()
                                ? "The game renderer failed" : error;
                        else
                            lastGameStatus.clear();
                        if (gameSession.IsQuitRequested())
                        {
                            gameSession.Shutdown();
                            gameEngine->Shutdown();
                            ui.SetGameState(false, "The game module requested to quit");
                            lastGameStatus.clear();
                            gameHadInputFocus = false;
                            hasGameViewport = false;
                        }
                        ++gameFrameNumber;
                    }
                }
            } else if (gameSession.IsActive())
            {
                if (gameHadInputFocus)
                {
                    BuildInputEvent focusLost;
                    focusLost.type = BuildInputEventType::FocusLost;
                    gameSession.HandleInput(focusLost);
                } else
                    gameSession.ClearInputState();
                gameHadInputFocus = false;
                lastGameFrameTime = std::chrono::steady_clock::now();
            }

            if (gameViewportVisible && gameSession.IsActive())
            {
                BuildDebugOverlay *gameOverlay = gameEngine->GetExports().debugOverlay;
                if (gameOverlay && !gameOverlay->RenderFrame())
                    lastGameStatus = "The game debug overlay could not render";
            }

            if (lastGameStatus != lastPostedGameStatus)
            {
                if (!lastGameStatus.empty()) ui.Post(lastGameStatus);
                lastPostedGameStatus = lastGameStatus;
            }

#if defined(BUILD_ENGINE_HAS_IMGUI)
            if (!engine.GetExports().debugOverlay->RenderHostFrame())
            {
                std::cerr << "BuildEditor: the shared imslug renderer could not finish a frame\n";
                exitCode = 1;
                running = false;
            }
#else
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#endif

            ++frame;
            if (maximumFrames > 0 && frame >= maximumFrames)
            {
                if (!screenshotPath.empty() && !SaveScreenshot(screenshotPath, drawableWidth, drawableHeight))
                {
                    std::cerr << "BuildEditor: could not write " << screenshotPath << '\n';
                    exitCode = 1;
                }
                running = false;
            }
            SDL_GL_SwapWindow(window);
        }
        SaveEditorImGuiSettings(engine.GetExports().fileSystem, projectDirectory);
        if (!projectDirectory.empty() && engine.GetExports().fileSystem)
        {
            const std::string settings = ui.SaveSettings();
            const std::vector<std::uint8_t> bytes(settings.begin(), settings.end());
            if (!engine.GetExports().fileSystem->WriteFile(projectDirectory / "editor.settings", bytes))
                std::cerr << "BuildEditor: could not save editor.settings in " << projectDirectory << '\\n';
        }
        if (!projectDirectory.empty() && engine.GetExports().fileSystem)
        {
            const std::string editorSettings = ui.SaveSettings();
            const std::vector<std::uint8_t> bytes(editorSettings.begin(), editorSettings.end());
            engine.GetExports().fileSystem->WriteFile(projectDirectory / "editor.settings", bytes);
        }
        gameSession.Shutdown();
        gameEngine->Shutdown();
        ui.ClearTextures();
    }

    engine.Shutdown();
#if !defined(BUILD_ENGINE_HAS_IMGUI)
    ImGui_ImplOpenGL3_Shutdown();
#endif
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exitCode;
}
