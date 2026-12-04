/**
 * @file EditorMain.cpp
 * @brief Starts the editor host, initializes engine services and runs the editor event loop.
 */
// BuildEditor host: SDL2 window + OpenGL 3 context + Dear ImGui.
#include "EditorDataDiscovery.h"
#include "EditorDocument.h"
#include "EditorUi.h"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl2.h>

#include <SDL.h>
#include <SDL_opengl.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <cmath>
#include <filesystem>
#include <iostream>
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
        << "  --game <dir>        Game folder with tiles000.art or a GRP archive.\n"
        << "                      Without it the editor reuses the last choice or lets you browse.\n"
        << "                      Set BUILD_GAME_DIR to add a search folder.\n"
        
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
    if (const fs::path tables = FindFile(candidate.directory, "tables.dat"); !tables.empty())
        
        exports.assets->LoadTables(tables);
    if (const fs::path palette = FindFile(candidate.directory, "palette.dat"); !palette.empty())
        
        exports.palette->LoadPaletteData(palette);
    const fs::path art = FindFile(candidate.directory, "tiles000.art");
    if (art.empty() || !exports.art->LoadArchives(art))
    {
        if (error) *error = "could not load TILES000.ART from " + candidate.directory.string();
        return false;
    }
    return true;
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

    // The shared runtime initializes its OpenGL renderer from the current host context.
    if (!engine.Initialize())
    {
        std::cerr << "BuildEditor: shared engine runtime initialization failed\n";
        
        engine.Shutdown();
        
        SDL_GL_DeleteContext(context);
        
        SDL_DestroyWindow(window);
        
        SDL_Quit();
        return 1;
    }
    if (!engine.GetExports().renderer || !engine.GetExports().view)
    {
        std::cerr << "BuildEditor: shared OpenGL renderer services are unavailable\n";
        
        engine.Shutdown();
        
        SDL_GL_DeleteContext(context);
        
        SDL_DestroyWindow(window);
        
        SDL_Quit();
        return 1;
    }
    if (engine.GetExports().console &&
        
        !engine.GetExports().console->CaptureStandardStreams())
        
        engine.GetExports().console->AddLog("Warning: standard output could not be captured");

    fs::path preferenceDirectory;
    std::string imguiIniPath;
    if (char *preferences = SDL_GetPrefPath("BuildEngine", "BuildEditor"))
    {
        preferenceDirectory = fs::u8path(preferences);
        imguiIniPath = (preferenceDirectory / "editor.ini").string();
        
        SDL_free(preferences);
    }

    
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = imguiIniPath.empty() ? nullptr : imguiIniPath.c_str();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();
    
    ImGui_ImplSDL2_InitForOpenGL(window, context);
    
    ImGui_ImplOpenGL3_Init("#version 130");

    int exitCode = 0;
    {
        
        EditorDocument document(engine);
        
        EditorUi ui(document);
        
        ui.SetConsole(engine.GetExports().console);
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
        
        ui.SetDataCallbacks(
            [&argv]() { return EditorDataDiscovery::Scan(EditorDataDiscovery::DefaultRoots(argv[0])); },
            [&engine, choiceFile](const EditorDataCandidate &candidate, std::string *error)
            {
                if (!LoadGameData(engine, candidate, error)) return false;
                if (!choiceFile.empty()) EditorDataDiscovery::SaveChoice(choiceFile, candidate.directory);
                return true;
            });

        bool gameLoaded = false;
        const auto tryDirectory = [&](const fs::path &directory, bool report)
        {
            EditorDataCandidate candidate;
            std::string error;
            if (EditorDataDiscovery::Inspect(directory, candidate) &&
                
                LoadGameData(engine, candidate, &error))
            {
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
        std::string lastTitle;
        while (running)
        {
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                
                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) ui.RequestQuit();
                if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window))
                    
                    ui.RequestQuit();
            }
            if (ui.WantsQuit()) break;

            
            ImGui_ImplOpenGL3_NewFrame();
            
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();
            
            ui.Draw();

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
                        if (!view->RenderEditorFrame())
                            renderStatus = "The shared engine renderer failed to draw the 3D world";
                    }
                }

                if (!renderStatus.empty())
                {
                    if (renderStatus != lastThreeDStatus)
                    {
                        
                        ui.Post(renderStatus);
                        if (console)
                            
                            console->AddLog(BuildConsoleSeverity::Error, renderStatus);
                    }
                    lastThreeDStatus = renderStatus;
                
                } else if (!lastThreeDStatus.empty())
                {
                    if (console)
                        
                        console->AddLog("The 3D viewport renderer recovered");
                    
                    lastThreeDStatus.clear();
                }
            }

            ImGui::Render();
            
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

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
        
        ui.ClearTextures();
    }

    
    ImGui_ImplOpenGL3_Shutdown();
    
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    
    engine.Shutdown();
    
    SDL_GL_DeleteContext(context);
    
    SDL_DestroyWindow(window);
    
    SDL_Quit();
    return exitCode;
}
