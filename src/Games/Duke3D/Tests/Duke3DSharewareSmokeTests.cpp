/**
 * @file Duke3DSharewareSmokeTests.cpp
 * @brief Checks the startup path using the shareware game data.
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

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr const char *SharewareMaps[] = {
    "E1L1.MAP", "E1L2.MAP", "E1L3.MAP",
    "E1L4.MAP", "E1L5.MAP", "E1L6.MAP"
};

/**
 * @brief Handles write episode definition for this part of the game.
 * @param path File path used by this operation.
 * @param mapName Name of the map to load or start.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteEpisodeDefinition(const std::filesystem::path &path, const std::string &mapName)
{
    /**
     * @brief Handles file for this part of the game.
     * @param path File path used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The file value.
     */
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << "start " << mapName << "\n"
         << "level " << mapName << " \"Shareware integration test\" 0 - -\n";
    return file.good();
}

/**
 * @brief Handles press enter for this part of the game.
 * @param game The game value used by this operation.
 */
void PressEnter(BuildGame &game)
{
    BuildInputEvent event;
    event.type = BuildInputEventType::KeyDown;
    event.key = BuildKey::Enter;
    /**
     * @brief Handles the input event received from the host.
     * @param event Input event received from the host.
     * @return The handle input value.
     */
    game.HandleInput(event);
}
}

/**
 * @brief Handles run duke3 d shareware smoke tests for this part of the game.
 * @param argc The argc value used by this operation.
 * @param argv The argv value used by this operation.
 * @return The run duke3 d shareware smoke tests value.
 */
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
        /**
         * @brief Handles is_regular_file for this part of the game.
         * @param groupPath The group path value used by this operation.
         * @param fileError The file error value used by this operation.
         * @return The is_regular_file value.
         */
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
        /**
         * @brief Handles message for this part of the game.
         * @return The message value.
         */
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
        /**
         * @brief Returns the current imports.
         * @return The get imports value.
         */
        engine.GetImports().platform->SetGameContentDirectory(dataDirectory);

        const bool fluidSynthAvailable = engine.GetImports().audio &&
            /**
             * @brief Returns the current imports.
             * @return The get imports value.
             */
            engine.GetImports().audio->Music().IsSynthAvailable();
        if (!fluidSynthAvailable)
        {
            // Headless ARM32 runners do not deploy FluidSynth. Disable music
            // through the normal game config while keeping MIDI assets validated.
            /**
             * @brief Handles settings for this part of the game.
             * @param trunc The trunc value used by this operation.
             * @return The settings value.
             */
            std::ofstream settings(dataDirectory / "DUKE3D.CFG",
                                   std::ios::binary | std::ios::trunc);
            if (!settings || !(settings << "music_enabled 0\n") || !settings.good())
            {
                std::cerr << "Could not disable unavailable FluidSynth music for the smoke test\n";
                /**
                 * @brief Releases this object's resources and clears its active state.
                 * @return The shutdown value.
                 */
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
            /**
             * @brief Releases this object's resources and clears its active state.
             * @return The shutdown value.
             */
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
                /**
                 * @brief Handles size for this part of the game.
                 * @return The size value.
                 */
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
             /**
              * @brief Returns the current imports.
              * @return The get imports value.
              */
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
            /**
             * @brief Returns the current imports.
             * @return The get imports value.
             */
            !engine.GetImports().audio->Music().IsPlaying())
        {
            std::cerr << "The shareware title MIDI did not start through FluidSynth\n";
            result = 8;
        }
        if (result == 0 && !fluidSynthAvailable)
            std::cout << "FluidSynth runtime is not deployed on this target; verifying the game without MIDI playback\n";
        if (result != 0)
        {
            /**
             * @brief Handles unload for this part of the game.
             * @return The unload value.
             */
            module.Unload();
            /**
             * @brief Releases this object's resources and clears its active state.
             * @return The shutdown value.
             */
            engine.Shutdown();
            break;
        }

        BuildGameFrameContext introFrame;
        introFrame.engine = &module.GetImports();
        /**
         * @brief Draws this object's visible content for the current frame.
         * @param introFrame The intro frame value used by this operation.
         * @return The render value.
         */
        game->Render(introFrame); // Draw the first 3D Realms intro frame.
        for (int frame = 0; frame < 61; ++frame)
            /**
             * @brief Updates this object's state using the elapsed time.
             * @return The update value.
             */
            game->Update(0.25); // Let the shareware intro reach the main menu.
        /**
         * @brief Draws this object's visible content for the current frame.
         * @param introFrame The intro frame value used by this operation.
         * @return The render value.
         */
        game->Render(introFrame); // Draw the Duke logo, font glyphs and menu cursor.

        /**
         * @brief Returns the current imports.
         * @return The get imports value.
         */
        engine.GetImports().audio->StopAll();
        BuildInputEvent menuDown;
        menuDown.type = BuildInputEventType::KeyDown;
        menuDown.key = BuildKey::Down;
        /**
         * @brief Handles the input event received from the host.
         * @param menuDown The menu down value used by this operation.
         * @return The handle input value.
         */
        game->HandleInput(menuDown);
        if (engine.GetImports().audio->GetActiveVoiceCount() == 0)
        {
            std::cerr << "The shareware main menu did not play its navigation sound\n";
            /**
             * @brief Handles unload for this part of the game.
             * @return The unload value.
             */
            module.Unload();
            /**
             * @brief Releases this object's resources and clears its active state.
             * @return The shutdown value.
             */
            engine.Shutdown();
            result = 9;
            break;
        }
        BuildInputEvent menuUp;
        menuUp.type = BuildInputEventType::KeyDown;
        menuUp.key = BuildKey::Up;
        /**
         * @brief Handles the input event received from the host.
         * @param menuUp The menu up value used by this operation.
         * @return The handle input value.
         */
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
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @param fixedDeltaSeconds The fixed delta seconds value used by this operation.
         * @return The fixed update value.
         */
        game->FixedUpdate(frame.fixedDeltaSeconds);
        /**
         * @brief Updates this object's state using the elapsed time.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The update value.
         */
        game->Update(frame.deltaSeconds);
        /**
         * @brief Draws this object's visible content for the current frame.
         * @param frame The frame value used by this operation.
         * @return The render value.
         */
        game->Render(frame); // Present the loading screen before the map is loaded.

        /**
         * @brief Advances game logic by one fixed simulation step.
         * @param fixedDeltaSeconds The fixed delta seconds value used by this operation.
         * @return The fixed update value.
         */
        game->FixedUpdate(frame.fixedDeltaSeconds);
        /**
         * @brief Updates this object's state using the elapsed time.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The update value.
         */
        game->Update(frame.deltaSeconds);
        /**
         * @brief Draws this object's visible content for the current frame.
         * @param frame The frame value used by this operation.
         * @return The render value.
         */
        game->Render(frame);

        const BuildWorld &world = engine.GetWorld();
        if (quitRequested || world.mapName.empty() || world.mapName != mapName ||
            /**
             * @brief Handles empty for this part of the game.
             * @return The empty value.
             */
            world.sectors.empty() || world.walls.empty() ||
            (fluidSynthAvailable && !engine.GetImports().audio->Music().IsPlaying()) ||
            (!fluidSynthAvailable && engine.GetImports().audio->Music().IsPlaying()))
        {
            std::cerr << "Shareware module startup failed for " << mapName
                      << " (loaded map='" << world.mapName << "', quit="
                      << (quitRequested ? "true" : "false") << ")\n";
            /**
             * @brief Handles unload for this part of the game.
             * @return The unload value.
             */
            module.Unload();
            /**
             * @brief Releases this object's resources and clears its active state.
             * @return The shutdown value.
             */
            engine.Shutdown();
            result = 7;
            break;
        }

        /**
         * @brief Handles size for this part of the game.
         * @return The size value.
         */
        std::cout << "PASS " << world.mapName << ": " << world.sectors.size()
                  /**
                   * @brief Handles size for this part of the game.
                   * @return The size value.
                   */
                  << " sectors, " << world.walls.size() << " walls, "
                  /**
                   * @brief Handles size for this part of the game.
                   * @return The size value.
                   */
                  << world.sprites.size() << " sprites; FluidSynth-only MIDI state verified\n";
        /**
         * @brief Handles unload for this part of the game.
         * @return The unload value.
         */
        module.Unload();
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        engine.Shutdown();
    }

    std::filesystem::remove_all(dataDirectory, fileError);
    if (result == 0)
        std::cout << "All six original shareware maps started through the real Duke3D module\n";
    return result;
}
