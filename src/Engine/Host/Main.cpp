/**
 * @file Main.cpp
 * @brief Parses host command-line options and starts the selected game through BuildApplication.
 */
#include "../Runtime/BuildApplication.h"

#if defined(BUILD_ENGINE_HAS_SDL2)
    #define SDL_MAIN_HANDLED
    #include <SDL.h>
#endif

#include <charconv>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

static void PrintUsage(const char *executable)
{
    std::cout
        << "BuildEngine - BUILD game runtime\n\n"
        << "Usage: " << executable << " --game <module> [options]\n\n"
        << "Options:\n"
        << "  --game <path>       Game module DLL/shared library\n"
        << "  --headless          Run without creating a window\n"

        << "  --frames <count>    Stop after a fixed number of frames (headless requires it)\n"

        << "  --width <pixels>    Initial window width (default 1280)\n"

        << "  --height <pixels>   Initial window height (default 720)\n"
        << "  --title <text>      Window title\n"
        << "  --help              Show this help\n";
}

static bool ParseUnsigned(std::string_view value, std::uint64_t &result)
{
    if (value.empty()) return false;
    const char *begin = value.data();
    const char *end = begin + value.size();
    const auto parsed = std::from_chars(begin, end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

int main(int argc, char **argv)
{
#if defined(BUILD_ENGINE_HAS_SDL2)

    SDL_SetMainReady();
#endif
    BuildApplicationOptions options;
#if defined(BUILD_ENGINE_HAS_SDL2) && defined(BUILD_ENGINE_HAS_OPENGL_RENDERER)
    options.window.headless = false;
#else
    options.window.headless = true;
#endif

    bool showHelp = false;
    for (int index = 1; index < argc; ++index)
    {

        const std::string_view argument(argv[index]);
        const auto readValue = [&](const char *option) -> const char *
        {
            if (index + 1 >= argc)
            {
                std::cerr << "Missing value for " << option << '\n';
                return nullptr;
            }
            return argv[++index];
        };

        if (argument == "--help" || argument == "-h")
            showHelp = true;

        else if (argument == "--headless")
            options.window.headless = true;

        else if (argument == "--game")
        {
            const char *value = readValue("--game");
            if (!value) return 2;
            options.gameModule = std::filesystem::u8path(value);

        } else if (argument == "--frames")
        {
            const char *value = readValue("--frames");
            std::uint64_t frames = 0;
            if (!value || !ParseUnsigned(value, frames) || frames == 0)
            {
                std::cerr << "Invalid --frames value\n";
                return 2;
            }
            options.maximumFrames = frames;

        } else if (argument == "--width" || argument == "--height")
        {
            const char *value = readValue(argument.data());
            std::uint64_t dimension = 0;
            if (!value || !ParseUnsigned(value, dimension) || dimension == 0 || dimension > 16384)
            {
                std::cerr << "Invalid window dimension\n";
                return 2;
            }
            if (argument == "--width") options.window.width = static_cast<std::uint32_t>(dimension);
            else options.window.height = static_cast<std::uint32_t>(dimension);

        } else if (argument == "--title")
        {
            const char *value = readValue("--title");
            if (!value) return 2;
            options.window.title = value;
        } else
        {
            std::cerr << "Unknown option: " << argument << '\n';

            PrintUsage(argv[0]);
            return 2;
        }
    }

    if (showHelp)
    {

        PrintUsage(argv[0]);
        return 0;
    }
    if (options.gameModule.empty())
    {

        PrintUsage(argv[0]);
        return 2;
    }

    BuildApplication application;
    std::string error;
    if (!application.Run(options, &error))
    {
        std::cerr << "BuildEngine: " << error << '\n';
        return 1;
    }
    return 0;
}
