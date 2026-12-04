/**
 * @file Duke3DSharewareSmokeTests.cpp
 * @brief Checks Duke3D startup and required resources against the shareware game data.
 */
#include <Core/BuildEngine.h>
#include <Core/BuildInputEvent.h>
#include <Runtime/BuildGameModule.h>
#include <SDK/BuildGame.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
constexpr const char *SharewareMaps[] = {
    "E1L1.MAP", "E1L2.MAP", "E1L3.MAP",
    "E1L4.MAP", "E1L5.MAP", "E1L6.MAP"
};

bool WriteEpisodeDefinition(const std::filesystem::path &path, const std::string &mapName)
{

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << "start " << mapName << "\n"
         << "level " << mapName << " \"Shareware integration test\" 0 - -\n";
    return file.good();
}

void PressEnter(BuildGame &game)
{
    BuildInputEvent event;
    event.type = BuildInputEventType::KeyDown;
    event.key = BuildKey::Enter;

    game.HandleInput(event);
}
}

int RunDuke3DSharewareSmokeTests(int argc, char **argv)
{
    if (argc != 3)
    {
        std::cerr << "Usage: duke3d_shareware_smoke_tests <Duke3DGame-module> <DUKE3D.GRP>\n";
        return 2;
    }

    const std::filesystem::path modulePath = std::filesystem::absolute(argv[1]);
    const std::filesystem::path groupPath = std::filesystem::absolute(argv[2]);
    std::error_code fileError;
    if (!std::filesystem::is_regular_file(modulePath, fileError) || fileError ||

        !std::filesystem::is_regular_file(groupPath, fileError) || fileError)
    {
        std::cerr << "The Duke3D module or shareware GRP does not exist\n";
        return 2;
    }

    const std::string suffix = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const std::filesystem::path dataDirectory =
        std::filesystem::temp_directory_path() / ("NeoBuild-Duke3D-Shareware-" + suffix);
    std::filesystem::create_directories(dataDirectory, fileError);
    if (fileError)
    {
        std::cerr << "Could not create the temporary shareware test directory\n";
        return 3;
    }

    const std::filesystem::path copiedGroup = dataDirectory / "DUKE3D.GRP";
    std::filesystem::copy_file(groupPath, copiedGroup,
        std::filesystem::copy_options::overwrite_existing, fileError);
    if (fileError)
    {

        std::cerr << "Could not stage the shareware GRP: " << fileError.message() << '\n';
        std::filesystem::remove_all(dataDirectory, fileError);
        return 3;
    }

    int result = 0;
    for (const char *mapName : SharewareMaps)
    {
        if (!WriteEpisodeDefinition(dataDirectory / "DUKE3D.EPISODE", mapName))
        {
            std::cerr << "Could not write the episode fixture for " << mapName << '\n';
            result = 4;
            break;
        }

        BuildEngine engine;
        if (!engine.ConfigureRenderer(nullptr))
        {
            std::cerr << "Could not disable the renderer for the headless shareware test\n";
            result = 5;
            break;
        }
        if (!engine.Initialize())
        {
            std::cerr << "Headless BuildEngine initialization failed for " << mapName << '\n';
            result = 5;
            break;
        }

        engine.GetImports().platform->SetGameContentDirectory(dataDirectory);

        const bool fluidSynthAvailable = engine.GetImports().audio &&

            engine.GetImports().audio->Music().IsSynthAvailable();
        if (!fluidSynthAvailable)
        {
            // Headless ARM32 runners do not deploy FluidSynth. Disable music
            // through the normal game config while keeping MIDI assets validated.

            std::ofstream settings(dataDirectory / "DUKE3D.CFG",
                                   std::ios::binary | std::ios::trunc);
            if (!settings || !(settings << "music_enabled 0\n") || !settings.good())
            {
                std::cerr << "Could not disable unavailable FluidSynth music for the smoke test\n";

                engine.Shutdown();
                result = 8;
                break;
            }
        }

        BuildGameModule module;
        std::string loadError;
        if (!module.Load(modulePath, engine.GetImports(), &loadError))
        {
            std::cerr << "Duke3D module failed to load for " << mapName << ": "
                      << loadError << '\n';

            engine.Shutdown();
            result = 6;
            break;
        }

        BuildGame *game = module.GetGame();

        const std::uint32_t requiredMenuTiles[] = {
            1141, 2456, 2457, 2492, 2493, 2497, 2498, 2499, 2813,
            2930, 2940, 3007, 3022, 3072, 3104, 3270, 3271, 3272, 3273
        };
        for (const std::uint32_t tileIndex : requiredMenuTiles)
        {
            const BuildTile *tile = engine.GetImports().assets->GetTile(tileIndex);
            if (!tile || tile->width == 0 || tile->height == 0 ||

                tile->pixels.size() != static_cast<std::size_t>(tile->width) * tile->height)
            {
                std::cerr << "Shareware menu asset tile " << tileIndex
                          << " is missing or invalid\n";
                result = 7;
                break;
            }
        }
        if (result == 0 &&
            (!engine.GetImports().palette->GetAlternatePalette(2) ||

             !engine.GetImports().palette->GetAlternatePalette(3)))
        {
            std::cerr << "Shareware title palettes are missing from LOOKUP.DAT\n";
            result = 7;
        }
        if (result == 0 && !engine.GetImports().audio)
        {
            std::cerr << "The audio system is unavailable in the shareware smoke test\n";
            result = 8;
        }
        if (result == 0 && fluidSynthAvailable &&

            !engine.GetImports().audio->Music().IsPlaying())
        {
            std::cerr << "The shareware title MIDI did not start through FluidSynth\n";
            result = 8;
        }
        if (result == 0 && !fluidSynthAvailable)
            std::cout << "FluidSynth runtime is not deployed on this target; verifying the game without MIDI playback\n";
        if (result != 0)
        {

            module.Unload();

            engine.Shutdown();
            break;
        }

        BuildGameFrameContext introFrame;
        introFrame.engine = &module.GetImports();

        game->Render(introFrame); // Draw the first 3D Realms intro frame.
        for (int frame = 0; frame < 61; ++frame)

            game->Update(0.25); // Let the shareware intro reach the main menu.

        game->Render(introFrame); // Draw the Duke logo, font glyphs and menu cursor.


        engine.GetImports().audio->StopAll();
        BuildInputEvent menuDown;
        menuDown.type = BuildInputEventType::KeyDown;
        menuDown.key = BuildKey::Down;

        game->HandleInput(menuDown);
        if (engine.GetImports().audio->GetActiveVoiceCount() == 0)
        {
            std::cerr << "The shareware main menu did not play its navigation sound\n";

            module.Unload();

            engine.Shutdown();
            result = 9;
            break;
        }
        BuildInputEvent menuUp;
        menuUp.type = BuildInputEventType::KeyDown;
        menuUp.key = BuildKey::Up;

        game->HandleInput(menuUp);

        PressEnter(*game); // Main menu: New Game.
        PressEnter(*game); // Episode list: the selected shareware map.
        PressEnter(*game); // Difficulty: start the map and initialize gameplay/audio.

        bool quitRequested = false;
        BuildGameFrameContext frame;
        frame.engine = &module.GetImports();
        frame.deltaSeconds = 1.0 / 60.0;
        frame.fixedDeltaSeconds = 1.0 / 60.0;
        frame.quitRequested = &quitRequested;

        game->FixedUpdate(frame.fixedDeltaSeconds);

        game->Update(frame.deltaSeconds);

        game->Render(frame); // Present the loading screen before the map is loaded.


        game->FixedUpdate(frame.fixedDeltaSeconds);

        game->Update(frame.deltaSeconds);

        game->Render(frame);

        const BuildWorld &world = engine.GetWorld();
        if (quitRequested || world.mapName.empty() || world.mapName != mapName ||

            world.sectors.empty() || world.walls.empty() ||
            (fluidSynthAvailable && !engine.GetImports().audio->Music().IsPlaying()) ||
            (!fluidSynthAvailable && engine.GetImports().audio->Music().IsPlaying()))
        {
            std::cerr << "Shareware module startup failed for " << mapName
                      << " (loaded map='" << world.mapName << "', quit="
                      << (quitRequested ? "true" : "false") << ")\n";

            module.Unload();

            engine.Shutdown();
            result = 7;
            break;
        }


        std::cout << "PASS " << world.mapName << ": " << world.sectors.size()

                  << " sectors, " << world.walls.size() << " walls, "

                  << world.sprites.size() << " sprites; FluidSynth-only MIDI state verified\n";

        module.Unload();

        engine.Shutdown();
    }

    std::filesystem::remove_all(dataDirectory, fileError);
    if (result == 0)
        std::cout << "All six original shareware maps started through the real Duke3D module\n";
    return result;
}
