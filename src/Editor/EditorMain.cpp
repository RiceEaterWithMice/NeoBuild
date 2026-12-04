/**
 * @file EditorMain.cpp
 * @brief Starts the map editor and connects its user interface to the engine.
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

/**
 * @brief Handles print usage for this part of NeoBuild.
 * @param executable The executable value used by this operation.
 */
static void PrintUsage(const char *executable)
{
    std::cout
        << "BuildEditor - Build map editor\n\n"
        << "Usage: " << executable << " [options] [map]\n\n"
        << "Options:\n"
        << "  --game <dir>        Game folder with tiles000.art or a GRP archive.\n"
        << "                      Without it the editor reuses the last choice or lets you browse.\n"
        << "                      Set BUILD_GAME_DIR to add a search folder.\n"
        /**
         * @brief Handles width for this part of NeoBuild.
         * @return The width value.
         */
        << "  --width <pixels>    Window width (default 1440)\n"
        /**
         * @brief Handles height for this part of NeoBuild.
         * @return The height value.
         */
        << "  --height <pixels>   Window height (default 900)\n"
        << "  --frames <count>    Exit after a fixed number of frames\n"
        /**
         * @brief Handles frame for this part of NeoBuild.
         * @param frames The frames value used by this operation.
         * @return The frame value.
         */
        << "  --screenshot <bmp>  Write a BMP of the last frame (use with --frames)\n"
        << "  --help              Show this help\n";
}

/**
 * @brief Handles parse int for this part of NeoBuild.
 * @param text Text to read or process.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ParseInt(std::string_view text, int &value)
{
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

// Case-insensitive lookup so original upper-case file names work on Linux.
/**
 * @brief Finds file using the supplied value.
 * @param directory Folder to search or use.
 * @param name Name of the item to find.
 * @return The find file value.
 */
static fs::path FindFile(const fs::path &directory, std::string_view name)
{
    std::error_code ec;
    /**
     * @brief Handles it for this part of NeoBuild.
     * @param directory Folder to search or use.
     * @param skip_permission_denied The skip_permission_denied value used by this operation.
     * @param ec The ec value used by this operation.
     * @return The it value.
     */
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
/**
 * @brief Loads game data from the configured game data.
 * @param engine The engine value used by this operation.
 * @param candidate Game data folder selected by the user.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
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
        /**
         * @brief Loads tables from the configured game data.
         * @return The load tables value.
         */
        exports.assets->LoadTables("TABLES.DAT");
        /**
         * @brief Loads palette data from the configured game data.
         * @return The load palette data value.
         */
        exports.palette->LoadPaletteData("PALETTE.DAT");
        if (!exports.art->LoadArchives("TILES000.ART"))
        {
            if (error) *error = "could not load TILES000.ART from " + candidate.archive.string();
            return false;
        }
        return true;
    }
    if (const fs::path tables = FindFile(candidate.directory, "tables.dat"); !tables.empty())
        /**
         * @brief Loads tables from the configured game data.
         * @param tables The tables value used by this operation.
         * @return The load tables value.
         */
        exports.assets->LoadTables(tables);
    if (const fs::path palette = FindFile(candidate.directory, "palette.dat"); !palette.empty())
        /**
         * @brief Loads palette data from the configured game data.
         * @param palette The palette value used by this operation.
         * @return The load palette data value.
         */
        exports.palette->LoadPaletteData(palette);
    const fs::path art = FindFile(candidate.directory, "tiles000.art");
    if (art.empty() || !exports.art->LoadArchives(art))
    {
        if (error) *error = "could not load TILES000.ART from " + candidate.directory.string();
        return false;
    }
    return true;
}

/**
 * @brief Saves screenshot to the supplied destination.
 * @param path File path used by this operation.
 * @param width Width in pixels.
 * @param height Height in pixels.
 * @return true when the operation succeeds; otherwise false.
 */
static bool SaveScreenshot(const fs::path &path, int width, int height)
{
    /**
     * @brief Handles pixels for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The pixels value.
     */
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
    /**
     * @brief Handles gl pixel storei for this part of NeoBuild.
     * @param GL_PACK_ALIGNMENT The gl_pack_alignment value used by this operation.
     * @return The gl pixel storei value.
     */
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    /**
     * @brief Handles gl read pixels for this part of NeoBuild.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param GL_RGBA The gl_rgba value used by this operation.
     * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
     * @return The gl read pixels value.
     */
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
    /**
     * @brief Handles sdl_free surface for this part of NeoBuild.
     * @param surface The surface value used by this operation.
     * @return The sdl_free surface value.
     */
    SDL_FreeSurface(surface);
    return result == 0;
}

/**
 * @brief Starts the program and passes control to the selected application.
 * @param argc Number of command-line arguments.
 * @param argv Command-line arguments passed to the program.
 */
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
        /**
         * @brief Handles argument for this part of NeoBuild.
         * @param argv Command-line arguments passed to the program.
         * @return The argument value.
         */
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
            /**
             * @brief Handles print usage for this part of NeoBuild.
             * @param argv Command-line arguments passed to the program.
             * @return The print usage value.
             */
            PrintUsage(argv[0]);
            return 0;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param argument The argument value used by this operation.
         * @return The if value.
         */
        } else if (argument == "--game")
        {
            const char *v = value();
            if (!v) return 2;
            gameDirectory = fs::u8path(v);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param argument The argument value used by this operation.
         * @return The if value.
         */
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
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param argument The argument value used by this operation.
         * @return The if value.
         */
        } else if (argument == "--screenshot")
        {
            const char *v = value();
            if (!v) return 2;
            screenshotPath = fs::u8path(v);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param argument The argument value used by this operation.
         * @return The if value.
         */
        } else if (!argument.empty() && argument[0] == '-')
        {
            std::cerr << "Unknown option: " << argument << '\n';
            /**
             * @brief Handles print usage for this part of NeoBuild.
             * @param argv Command-line arguments passed to the program.
             * @return The print usage value.
             */
            PrintUsage(argv[0]);
            return 2;
        } else mapPath = fs::u8path(std::string(argument));
    }

    BuildEngine engine;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        /**
         * @brief Handles sdl_get error for this part of NeoBuild.
         * @return The sdl_get error value.
         */
        std::cerr << "BuildEditor: SDL_Init failed: " << SDL_GetError() << '\n';
        return 1;
    }
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_CONTEXT_FLAGS The sdl_gl_context_flags value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_CONTEXT_PROFILE_MASK The sdl_gl_context_profile_mask value used by this operation.
     * @param SDL_GL_CONTEXT_PROFILE_CORE The sdl_gl_context_profile_core value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_CONTEXT_MAJOR_VERSION The sdl_gl_context_major_version value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_CONTEXT_MINOR_VERSION The sdl_gl_context_minor_version value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_DOUBLEBUFFER The sdl_gl_doublebuffer value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_DEPTH_SIZE The sdl_gl_depth_size value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_STENCIL_SIZE The sdl_gl_stencil_size value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
#if defined(__APPLE__)
    /**
     * @brief Handles sdl_gl_set attribute for this part of NeoBuild.
     * @param SDL_GL_CONTEXT_FLAGS The sdl_gl_context_flags value used by this operation.
     * @param SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG The sdl_gl_context_forward_compatible_flag value used by this operation.
     * @return The sdl_gl_set attribute value.
     */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

    SDL_Window *window = SDL_CreateWindow("Build Editor", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window)
    {
        /**
         * @brief Handles sdl_get error for this part of NeoBuild.
         * @return The sdl_get error value.
         */
        std::cerr << "BuildEditor: SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        /**
         * @brief Handles sdl_quit for this part of NeoBuild.
         * @return The sdl_quit value.
         */
        SDL_Quit();
        return 1;
    }
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context)
    {
        /**
         * @brief Handles sdl_get error for this part of NeoBuild.
         * @return The sdl_get error value.
         */
        std::cerr << "BuildEditor: could not create an OpenGL context: " << SDL_GetError() << '\n';
        /**
         * @brief Handles sdl_destroy window for this part of NeoBuild.
         * @param window The window value used by this operation.
         * @return The sdl_destroy window value.
         */
        SDL_DestroyWindow(window);
        /**
         * @brief Handles sdl_quit for this part of NeoBuild.
         * @return The sdl_quit value.
         */
        SDL_Quit();
        return 1;
    }
    if (SDL_GL_MakeCurrent(window, context) != 0)
    {
        /**
         * @brief Handles sdl_get error for this part of NeoBuild.
         * @return The sdl_get error value.
         */
        std::cerr << "BuildEditor: could not make the OpenGL context current: " << SDL_GetError() << '\n';
        /**
         * @brief Handles sdl_gl_delete context for this part of NeoBuild.
         * @param context The context value used by this operation.
         * @return The sdl_gl_delete context value.
         */
        SDL_GL_DeleteContext(context);
        /**
         * @brief Handles sdl_destroy window for this part of NeoBuild.
         * @param window The window value used by this operation.
         * @return The sdl_destroy window value.
         */
        SDL_DestroyWindow(window);
        /**
         * @brief Handles sdl_quit for this part of NeoBuild.
         * @return The sdl_quit value.
         */
        SDL_Quit();
        return 1;
    }
    /**
     * @brief Handles sdl_gl_set swap interval for this part of NeoBuild.
     * @return The sdl_gl_set swap interval value.
     */
    SDL_GL_SetSwapInterval(1);

    // The shared runtime initializes its OpenGL renderer from the current host context.
    if (!engine.Initialize())
    {
        std::cerr << "BuildEditor: shared engine runtime initialization failed\n";
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        engine.Shutdown();
        /**
         * @brief Handles sdl_gl_delete context for this part of NeoBuild.
         * @param context The context value used by this operation.
         * @return The sdl_gl_delete context value.
         */
        SDL_GL_DeleteContext(context);
        /**
         * @brief Handles sdl_destroy window for this part of NeoBuild.
         * @param window The window value used by this operation.
         * @return The sdl_destroy window value.
         */
        SDL_DestroyWindow(window);
        /**
         * @brief Handles sdl_quit for this part of NeoBuild.
         * @return The sdl_quit value.
         */
        SDL_Quit();
        return 1;
    }
    if (!engine.GetExports().renderer || !engine.GetExports().view)
    {
        std::cerr << "BuildEditor: shared OpenGL renderer services are unavailable\n";
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        engine.Shutdown();
        /**
         * @brief Handles sdl_gl_delete context for this part of NeoBuild.
         * @param context The context value used by this operation.
         * @return The sdl_gl_delete context value.
         */
        SDL_GL_DeleteContext(context);
        /**
         * @brief Handles sdl_destroy window for this part of NeoBuild.
         * @param window The window value used by this operation.
         * @return The sdl_destroy window value.
         */
        SDL_DestroyWindow(window);
        /**
         * @brief Handles sdl_quit for this part of NeoBuild.
         * @return The sdl_quit value.
         */
        SDL_Quit();
        return 1;
    }
    if (engine.GetExports().console &&
        /**
         * @brief Returns the current exports.
         * @return The get exports value.
         */
        !engine.GetExports().console->CaptureStandardStreams())
        /**
         * @brief Returns the current exports.
         * @return The get exports value.
         */
        engine.GetExports().console->AddLog("Warning: standard output could not be captured");

    fs::path preferenceDirectory;
    std::string imguiIniPath;
    if (char *preferences = SDL_GetPrefPath("BuildEngine", "BuildEditor"))
    {
        preferenceDirectory = fs::u8path(preferences);
        imguiIniPath = (preferenceDirectory / "editor.ini").string();
        /**
         * @brief Handles sdl_free for this part of NeoBuild.
         * @param preferences The preferences value used by this operation.
         * @return The sdl_free value.
         */
        SDL_free(preferences);
    }

    /**
     * @brief Handles imgui_checkversion for this part of NeoBuild.
     * @return The imgui_checkversion value.
     */
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = imguiIniPath.empty() ? nullptr : imguiIniPath.c_str();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();
    /**
     * @brief Handles im gui_impl sdl2_init for open gl for this part of NeoBuild.
     * @param window The window value used by this operation.
     * @param context The context value used by this operation.
     * @return The im gui_impl sdl2_init for open gl value.
     */
    ImGui_ImplSDL2_InitForOpenGL(window, context);
    /**
     * @brief Handles im gui_impl open gl3_init for this part of NeoBuild.
     * @return The im gui_impl open gl3_init value.
     */
    ImGui_ImplOpenGL3_Init("#version 130");

    int exitCode = 0;
    {
        /**
         * @brief Handles document for this part of NeoBuild.
         * @param engine The engine value used by this operation.
         * @return The document value.
         */
        EditorDocument document(engine);
        /**
         * @brief Handles ui for this part of NeoBuild.
         * @param document Editor document to update.
         * @return The ui value.
         */
        EditorUi ui(document);
        /**
         * @brief Sets the console to the value supplied by the caller.
         * @param console The console value used by this operation.
         * @return The set console value.
         */
        ui.SetConsole(engine.GetExports().console);
        ui.SetTextureCallbacks(
            [](const std::uint8_t *rgba, int w, int h) -> std::uint64_t
            {
                GLuint texture = 0;
                /**
                 * @brief Handles gl gen textures for this part of NeoBuild.
                 * @param texture The texture value used by this operation.
                 * @return The gl gen textures value.
                 */
                glGenTextures(1, &texture);
                /**
                 * @brief Handles gl bind texture for this part of NeoBuild.
                 * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
                 * @param texture The texture value used by this operation.
                 * @return The gl bind texture value.
                 */
                glBindTexture(GL_TEXTURE_2D, texture);
                /**
                 * @brief Handles gl tex parameteri for this part of NeoBuild.
                 * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
                 * @param GL_TEXTURE_MIN_FILTER The gl_texture_min_filter value used by this operation.
                 * @param GL_NEAREST The gl_nearest value used by this operation.
                 * @return The gl tex parameteri value.
                 */
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                /**
                 * @brief Handles gl tex parameteri for this part of NeoBuild.
                 * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
                 * @param GL_TEXTURE_MAG_FILTER The gl_texture_mag_filter value used by this operation.
                 * @param GL_NEAREST The gl_nearest value used by this operation.
                 * @return The gl tex parameteri value.
                 */
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                /**
                 * @brief Handles gl pixel storei for this part of NeoBuild.
                 * @param GL_UNPACK_ALIGNMENT The gl_unpack_alignment value used by this operation.
                 * @return The gl pixel storei value.
                 */
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                /**
                 * @brief Handles gl tex image2 d for this part of NeoBuild.
                 * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
                 * @param GL_RGBA The gl_rgba value used by this operation.
                 * @param w The w value used by this operation.
                 * @param h The h value used by this operation.
                 * @param GL_RGBA The gl_rgba value used by this operation.
                 * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
                 * @param rgba The rgba value used by this operation.
                 * @return The gl tex image2 d value.
                 */
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
                return texture;
            },
            [](std::uint64_t handle)
            {
                const GLuint texture = static_cast<GLuint>(handle);
                /**
                 * @brief Handles gl delete textures for this part of NeoBuild.
                 * @param texture The texture value used by this operation.
                 * @return The gl delete textures value.
                 */
                glDeleteTextures(1, &texture);
            });

        // The chosen game folder is remembered between runs.
        const fs::path choiceFile = preferenceDirectory.empty()
            ? fs::path() : preferenceDirectory / "game_dir.txt";
        /**
         * @brief Sets the data callbacks to the value supplied by the caller.
         * @return The set data callbacks value.
         */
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
                /**
                 * @brief Loads game data from the configured game data.
                 * @param engine The engine value used by this operation.
                 * @param candidate Game data folder selected by the user.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load game data value.
                 */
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
            /**
             * @brief Handles prompt for data for this part of NeoBuild.
             * @return The prompt for data value.
             */
            ui.PromptForData(EditorDataDiscovery::Scan(EditorDataDiscovery::DefaultRoots(argv[0])));

        if (!mapPath.empty())
        {
            std::string error;
            if (document.Load(mapPath, &error))
            {
                /**
                 * @brief Handles post for this part of NeoBuild.
                 * @return The post value.
                 */
                ui.Post("Opened " + mapPath.string());
                /**
                 * @brief Handles fit view for this part of NeoBuild.
                 * @return The fit view value.
                 */
                ui.FitView();
            }
            /**
             * @brief Handles post for this part of NeoBuild.
             * @param error Receives a readable explanation if the operation fails.
             * @return The post value.
             */
            else ui.Post(error);
            std::error_code ec;
            const fs::path parent = fs::absolute(mapPath, ec).parent_path();
            if (!ec) ui.SetStartDirectory(parent);
        }
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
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
                /**
                 * @brief Handles im gui_impl sdl2_process event for this part of NeoBuild.
                 * @param event Input event received from the host.
                 * @return The im gui_impl sdl2_process event value.
                 */
                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) ui.RequestQuit();
                if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window))
                    /**
                     * @brief Handles request quit for this part of NeoBuild.
                     * @return The request quit value.
                     */
                    ui.RequestQuit();
            }
            if (ui.WantsQuit()) break;

            /**
             * @brief Handles im gui_impl open gl3_new frame for this part of NeoBuild.
             * @return The im gui_impl open gl3_new frame value.
             */
            ImGui_ImplOpenGL3_NewFrame();
            /**
             * @brief Handles im gui_impl sdl2_new frame for this part of NeoBuild.
             * @return The im gui_impl sdl2_new frame value.
             */
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();
            /**
             * @brief Handles draw for this part of NeoBuild.
             * @return The draw value.
             */
            ui.Draw();

            if (ui.GetTitle() != lastTitle)
            {
                lastTitle = ui.GetTitle();
                /**
                 * @brief Handles sdl_set window title for this part of NeoBuild.
                 * @param window The window value used by this operation.
                 * @return The sdl_set window title value.
                 */
                SDL_SetWindowTitle(window, lastTitle.c_str());
            }

            int drawableWidth = 0;
            int drawableHeight = 0;
            /**
             * @brief Handles sdl_gl_get drawable size for this part of NeoBuild.
             * @param window The window value used by this operation.
             * @param drawableWidth The drawable width value used by this operation.
             * @param drawableHeight The drawable height value used by this operation.
             * @return The sdl_gl_get drawable size value.
             */
            SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
            /**
             * @brief Handles gl viewport for this part of NeoBuild.
             * @param drawableWidth The drawable width value used by this operation.
             * @param drawableHeight The drawable height value used by this operation.
             * @return The gl viewport value.
             */
            glViewport(0, 0, drawableWidth, drawableHeight);
            /**
             * @brief Handles gl disable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The gl disable value.
             */
            glDisable(GL_SCISSOR_TEST);
            /**
             * @brief Handles gl clear color for this part of NeoBuild.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @return The gl clear color value.
             */
            glClearColor(0.08f, 0.08f, 0.09f, 1.0f);
            /**
             * @brief Handles gl clear for this part of NeoBuild.
             * @param GL_DEPTH_BUFFER_BIT The gl_depth_buffer_bit value used by this operation.
             * @return The gl clear value.
             */
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            if (ui.IsThreeDMode())
            {
                std::string renderStatus;
                BuildViewSystem *view = engine.GetExports().view;
                BuildConsole *console = engine.GetExports().console;
                if (!view || !engine.GetExports().renderer)
                    renderStatus = "The shared 3D renderer is unavailable";
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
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
                    /**
                     * @brief Handles if for this part of NeoBuild.
                     * @return The if value.
                     */
                    else if (!view->SetViewport(
                        static_cast<std::uint32_t>(viewportX),
                        static_cast<std::uint32_t>(viewportY),
                        static_cast<std::uint32_t>(viewportWidth),
                        static_cast<std::uint32_t>(viewportHeight)))
                        renderStatus = "The engine rejected the 3D viewport size";
                    else
                    {
                        /**
                         * @brief Sets the render camera to the value supplied by the caller.
                         * @return The set render camera value.
                         */
                        view->SetRenderCamera(ui.GetThreeDCamera());
                        if (!view->RenderEditorFrame())
                            renderStatus = "The shared engine renderer failed to draw the 3D world";
                    }
                }

                if (!renderStatus.empty())
                {
                    if (renderStatus != lastThreeDStatus)
                    {
                        /**
                         * @brief Handles post for this part of NeoBuild.
                         * @param renderStatus The render status value used by this operation.
                         * @return The post value.
                         */
                        ui.Post(renderStatus);
                        if (console)
                            /**
                             * @brief Handles add log for this part of NeoBuild.
                             * @param Error The error value used by this operation.
                             * @param renderStatus The render status value used by this operation.
                             * @return The add log value.
                             */
                            console->AddLog(BuildConsoleSeverity::Error, renderStatus);
                    }
                    lastThreeDStatus = renderStatus;
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
                } else if (!lastThreeDStatus.empty())
                {
                    if (console)
                        /**
                         * @brief Handles add log for this part of NeoBuild.
                         * @return The add log value.
                         */
                        console->AddLog("The 3D viewport renderer recovered");
                    /**
                     * @brief Handles clear for this part of NeoBuild.
                     * @return The clear value.
                     */
                    lastThreeDStatus.clear();
                }
            }

            ImGui::Render();
            /**
             * @brief Handles im gui_impl open gl3_render draw data for this part of NeoBuild.
             * @return The im gui_impl open gl3_render draw data value.
             */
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
            /**
             * @brief Handles sdl_gl_swap window for this part of NeoBuild.
             * @param window The window value used by this operation.
             * @return The sdl_gl_swap window value.
             */
            SDL_GL_SwapWindow(window);
        }
        /**
         * @brief Clears textures and removes its previous state.
         * @return The clear textures value.
         */
        ui.ClearTextures();
    }

    /**
     * @brief Handles im gui_impl open gl3_shutdown for this part of NeoBuild.
     * @return The im gui_impl open gl3_shutdown value.
     */
    ImGui_ImplOpenGL3_Shutdown();
    /**
     * @brief Handles im gui_impl sdl2_shutdown for this part of NeoBuild.
     * @return The im gui_impl sdl2_shutdown value.
     */
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
    /**
     * @brief Handles sdl_gl_delete context for this part of NeoBuild.
     * @param context The context value used by this operation.
     * @return The sdl_gl_delete context value.
     */
    SDL_GL_DeleteContext(context);
    /**
     * @brief Handles sdl_destroy window for this part of NeoBuild.
     * @param window The window value used by this operation.
     * @return The sdl_destroy window value.
     */
    SDL_DestroyWindow(window);
    /**
     * @brief Handles sdl_quit for this part of NeoBuild.
     * @return The sdl_quit value.
     */
    SDL_Quit();
    return exitCode;
}
