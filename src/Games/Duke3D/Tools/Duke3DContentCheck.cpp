/**
 * @file Duke3DContentCheck.cpp
 * @brief Checks a supplied Duke3D data folder for the files required by the selected edition.
 */
#include <Core/BuildEngine.h>
#include <Core/BuildWorld.h>
#include <Resources/BuildFileSystem.h>
#include <Assets/BuildArtManager.h>
#include <Assets/BuildAssetManager.h>
#include <Assets/BuildMapManager.h>
#include <Assets/BuildPaletteManager.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
/**
 * @brief Handles has asset for this part of the game.
 * @param fileSystem The file system value used by this operation.
 * @param name The name value used by this operation.
 * @return true when the condition is met; otherwise false.
 */
bool HasAsset(BuildFileSystem &fileSystem, const std::string &name)
{
    std::vector<std::uint8_t> bytes;
    return fileSystem.ReadFile(name, bytes) || fileSystem.ReadGroupEntry(name, bytes);
}

/**
 * @brief Handles print required file for this part of the game.
 * @param fileSystem The file system value used by this operation.
 * @param name The name value used by this operation.
 * @param loaded The loaded value used by this operation.
 */
void PrintRequiredFile(BuildFileSystem &fileSystem, const char *name, bool &loaded)
{
    loaded = HasAsset(fileSystem, name);
    std::cout << "  " << name << ": " << (loaded ? "found" : "MISSING") << '\n';
}

/**
 * @brief Handles print optional file for this part of the game.
 * @param fileSystem The file system value used by this operation.
 * @param name The name value used by this operation.
 */
void PrintOptionalFile(BuildFileSystem &fileSystem, const char *name)
{
    std::cout << "  " << name << ": "
              << (HasAsset(fileSystem, name) ? "found" : "not found (optional)") << '\n';
}

/**
 * @brief Handles has shareware music for this part of the game.
 * @param fileSystem The file system value used by this operation.
 * @return true when the condition is met; otherwise false.
 */
bool HasSharewareMusic(BuildFileSystem &fileSystem)
{
    static constexpr const char *Tracks[] = {
        "STALKER.MID", "DETHTOLL.MID", "STREETS.MID",
        "WATRWLD1.MID", "SNAKE1.MID", "THECALL.MID"
    };
    return std::all_of(std::begin(Tracks), std::end(Tracks),
        [&fileSystem](const char *track) { return HasAsset(fileSystem, track); });
}

/**
 * @brief Stores or manages the texture check data used by this part of the project.
 */
struct TextureCheck
{
    std::size_t references = 0;
    std::set<std::int32_t> missingTiles;
};

/**
 * @brief Handles check texture for this part of the game.
 * @param check The check value used by this operation.
 * @param world Map and world data used by this operation.
 * @param tile ART tile index to draw or inspect.
 */
void CheckTexture(TextureCheck &check, const BuildWorld &world, std::int32_t tile)
{
    if (tile < 0) return;
    ++check.references;

    const std::size_t index = static_cast<std::size_t>(tile);
    if (index >= BuildMaxTiles || index >= world.tiles.size() ||
        index >= world.artTiles.size() || !world.artTiles[index].valid)
    {
        /**
         * @brief Handles insert for this part of the game.
         * @param tile ART tile index to draw or inspect.
         * @return The insert value.
         */
        check.missingTiles.insert(tile);
        return;
    }

    const BuildTile &image = world.tiles[index];
    if (image.width == 0 || image.height == 0 ||
        static_cast<std::uint64_t>(image.width) * image.height != image.pixels.size())
        /**
         * @brief Handles insert for this part of the game.
         * @param tile ART tile index to draw or inspect.
         * @return The insert value.
         */
        check.missingTiles.insert(tile);
}

/**
 * @brief Handles check map textures for this part of the game.
 * @param world Map and world data used by this operation.
 * @return The check map textures value.
 */
TextureCheck CheckMapTextures(const BuildWorld &world)
{
    TextureCheck result;
    for (const BuildSector &sector : world.sectors)
    {
        /**
         * @brief Handles check texture for this part of the game.
         * @param result The result value used by this operation.
         * @param world Map and world data used by this operation.
         * @param ceilingTexture The ceiling texture value used by this operation.
         * @return The check texture value.
         */
        CheckTexture(result, world, sector.ceilingTexture);
        /**
         * @brief Handles check texture for this part of the game.
         * @param result The result value used by this operation.
         * @param world Map and world data used by this operation.
         * @param floorTexture The floor texture value used by this operation.
         * @return The check texture value.
         */
        CheckTexture(result, world, sector.floorTexture);
    }
    for (const BuildWall &wall : world.walls)
    {
        /**
         * @brief Handles check texture for this part of the game.
         * @param result The result value used by this operation.
         * @param world Map and world data used by this operation.
         * @param texture The texture value used by this operation.
         * @return The check texture value.
         */
        CheckTexture(result, world, wall.texture);
        /**
         * @brief Handles check texture for this part of the game.
         * @param result The result value used by this operation.
         * @param world Map and world data used by this operation.
         * @param overTexture The over texture value used by this operation.
         * @return The check texture value.
         */
        CheckTexture(result, world, wall.overTexture);
    }
    for (const BuildSprite &sprite : world.sprites)
        /**
         * @brief Handles check texture for this part of the game.
         * @param result The result value used by this operation.
         * @param world Map and world data used by this operation.
         * @param texture The texture value used by this operation.
         * @return The check texture value.
         */
        CheckTexture(result, world, sprite.texture);
    return result;
}

/**
 * @brief Handles print missing tiles for this part of the game.
 * @param missingTiles The missing tiles value used by this operation.
 */
void PrintMissingTiles(const std::set<std::int32_t> &missingTiles)
{
    if (missingTiles.empty()) return;

    std::cerr << "Missing ART tiles referenced by this map:";
    std::size_t printed = 0;
    for (const std::int32_t tile : missingTiles)
    {
        std::cerr << (printed == 0 ? " " : ", ") << tile;
        ++printed;
        if (printed == 32 && missingTiles.size() > printed)
        {
            std::cerr << ", ... (" << (missingTiles.size() - printed) << " more)";
            break;
        }
    }
    std::cerr << '\n';
}

/**
 * @brief Handles print usage for this part of the game.
 * @param executable The executable value used by this operation.
 */
void PrintUsage(const char *executable)
{
    std::cout
        << "Duke3D content checker\n\n"
        << "Usage: " << executable << " <data-directory> <map-file>\n\n"
        << "Checks all required Duke3D assets, the selected BUILD map, and every\n"
        << "ART tile referenced by the map and the game module. Missing assets\n"
        << "are always reported as failures.\n\n"
        << "Options:\n"
        << "  --help      Show this help\n";
}
}

/**
 * @brief Starts the program and passes control to the selected application.
 * @param argc The argc value used by this operation.
 * @param argv The argv value used by this operation.
 */
int main(int argc, char **argv)
{
    std::vector<std::string> positional;
    for (int index = 1; index < argc; ++index)
    {
        /**
         * @brief Handles argument for this part of the game.
         * @param argv The argv value used by this operation.
         * @return The argument value.
         */
        const std::string argument(argv[index]);
        if (argument == "--help" || argument == "-h")
        {
            /**
             * @brief Handles print usage for this part of the game.
             * @param argv The argv value used by this operation.
             * @return The print usage value.
             */
            PrintUsage(argv[0]);
            return 0;
        }
        if (argument.rfind("--", 0) == 0)
        {
            std::cerr << "Unknown option: " << argument << '\n';
            /**
             * @brief Handles print usage for this part of the game.
             * @param argv The argv value used by this operation.
             * @return The print usage value.
             */
            PrintUsage(argv[0]);
            return 2;
        }
        /**
         * @brief Handles push_back for this part of the game.
         * @param argument The argument value used by this operation.
         * @return The push_back value.
         */
        positional.push_back(argument);
    }

    if (positional.size() != 2)
    {
        /**
         * @brief Handles print usage for this part of the game.
         * @param argv The argv value used by this operation.
         * @return The print usage value.
         */
        PrintUsage(argv[0]);
        return 2;
    }

    std::error_code pathError;
    const std::filesystem::path dataDirectory =
        std::filesystem::absolute(positional[0], pathError);
    if (pathError || !std::filesystem::is_directory(dataDirectory))
    {
        std::cerr << "Content directory does not exist: " << positional[0] << '\n';
        return 2;
    }

    std::filesystem::current_path(dataDirectory, pathError);
    if (pathError)
    {
        /**
         * @brief Handles message for this part of the game.
         * @return The message value.
         */
        std::cerr << "Could not open content directory: " << pathError.message() << '\n';
        return 2;
    }

    BuildEngine engine;
    if (!engine.Initialize())
    {
        std::cerr << "BuildEngine could not initialize in headless validation mode\n";
        return 3;
    }

    const BuildEngineImports &imports = engine.GetImports();
    bool groupMounted = false;
    if (std::filesystem::exists("DUKE3D.GRP"))
        groupMounted = imports.fileSystem->MountGroupArchive("DUKE3D.GRP");

    std::cout << "Duke3D content check\n";
    /**
     * @brief Handles string for this part of the game.
     * @return The string value.
     */
    std::cout << "Data directory: " << dataDirectory.string() << '\n';
    std::cout << "GRP archive: " << (groupMounted ? "mounted" : "not mounted; loose files will be checked") << '\n';

    const bool artLoaded = imports.art->LoadArchives("TILES000.ART");
    std::cout << "ART archives: " << (artLoaded ? "loaded" : "MISSING or invalid") << '\n';
    if (artLoaded)
    {
        const BuildWorld &world = *imports.world;
        const std::size_t tileCount = static_cast<std::size_t>(std::count_if(
            /**
             * @brief Handles begin for this part of the game.
             * @return The begin value.
             */
            world.artTiles.begin(), world.artTiles.end(),
            [](const BuildArtTileInfo &tile) { return tile.valid; }));
        std::cout << "Decoded tiles: " << tileCount << '\n';
    }

    const bool tablesLoaded = imports.assets->LoadTables("TABLES.DAT");
    const bool paletteLoaded = imports.palette->LoadPaletteData("PALETTE.DAT");
    const bool lookupsLoaded = imports.palette->LoadLookupPalettes("LOOKUP.DAT");
    std::cout << "TABLES.DAT: " << (tablesLoaded ? "loaded" : "MISSING or invalid") << '\n';
    std::cout << "PALETTE.DAT: " << (paletteLoaded ? "loaded" : "MISSING or invalid") << '\n';
    std::cout << "LOOKUP.DAT: " << (lookupsLoaded ? "loaded" : "MISSING or invalid") << '\n';
    if (lookupsLoaded)
        /**
         * @brief Returns the current alternate palette count.
         * @return The get alternate palette count value.
         */
        std::cout << "Alternate palettes: " << imports.palette->GetAlternatePaletteCount() << '\n';

    std::cout << "Duke3D audio configuration:\n";
    bool soundsManifestLoaded = false;
    bool musicManifestLoaded = false;
    PrintRequiredFile(*imports.fileSystem, "DUKE3D.SOUNDS", soundsManifestLoaded);
    PrintRequiredFile(*imports.fileSystem, "DUKE3D.MUSIC", musicManifestLoaded);
    const bool legacySoundDefinitions = !soundsManifestLoaded && HasAsset(*imports.fileSystem, "USER.CON");
    const bool legacySharewareMusic = !musicManifestLoaded && HasSharewareMusic(*imports.fileSystem);
    if (legacySoundDefinitions)
        /**
         * @brief Handles entries for this part of the game.
         * @param VOC The voc value used by this operation.
         * @return The entries value.
         */
        std::cout << "  Legacy sound fallback: USER.CON definesound entries (VOC): available\n";
    if (legacySharewareMusic)
        std::cout << "  Shareware music fallback: E1L1-E1L6 MIDI tracks: available\n";
    if (!musicManifestLoaded && !legacySharewareMusic)
        std::cout << "  Map music: no manifest or complete shareware track set; gameplay will be silent\n";

    const std::string mapName = positional[1];
    const bool mapLoaded = imports.maps->Load(mapName);
    if (!mapLoaded)
    {
        std::cerr << "Map could not be loaded or failed BUILD v7 geometry validation: "
                  << mapName << '\n';
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        engine.Shutdown();
        return 4;
    }

    const BuildWorld &world = *imports.world;
    std::cout << "Map: " << world.mapName << " (version " << world.mapVersion << ")\n";
    /**
     * @brief Handles size for this part of the game.
     * @return The size value.
     */
    std::cout << "Sectors: " << world.sectors.size()
              /**
               * @brief Handles size for this part of the game.
               * @return The size value.
               */
              << " | Walls: " << world.walls.size()
              /**
               * @brief Handles size for this part of the game.
               * @return The size value.
               */
              << " | Sprites: " << world.sprites.size() << '\n';
    std::cout << "Player start sector: " << world.camera.sector
              << " | Angle: " << world.camera.angle << '\n';

    const std::size_t invalidSpriteSectors = static_cast<std::size_t>(std::count_if(
        /**
         * @brief Handles begin for this part of the game.
         * @return The begin value.
         */
        world.sprites.begin(), world.sprites.end(), [&world](const BuildSprite &sprite)
        {
            return sprite.sector < -1 ||
                sprite.sector >= static_cast<std::int32_t>(world.sectors.size());
        }));
    std::cout << "Sprites with invalid sectors: " << invalidSpriteSectors << '\n';

    TextureCheck textureCheck = CheckMapTextures(world);
    static constexpr std::int32_t RequiredModuleTiles[] = {
        2456, 2457, 2499,
        2462, 2472, 2473, 2474, 2475, 2476, 2477, 2478, 2479, 2480, 2481,
        30, 31, 33, 2460, 2469, 2467, 2468, 2461, 2463, 2471, 2523
    };
    static constexpr std::int32_t OptionalWeaponTiles[] = {
        2521, 2524, 2613, 2536, 2544, 2573, 2556, 2510, 2566, 2548, 2556,
        2521, 2528, 2614, 2537, 2545, 2574, 2557, 2511, 2567, 2549, 2557
    };
    for (const std::int32_t tile : RequiredModuleTiles)
        /**
         * @brief Handles check texture for this part of the game.
         * @param textureCheck The texture check value used by this operation.
         * @param world Map and world data used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The check texture value.
         */
        CheckTexture(textureCheck, world, tile);

    std::cout << "Map/module texture references: " << textureCheck.references
              /**
               * @brief Handles size for this part of the game.
               * @return The size value.
               */
              << " | missing ART tiles: " << textureCheck.missingTiles.size() << '\n';
    /**
     * @brief Handles print missing tiles for this part of the game.
     * @param missingTiles The missing tiles value used by this operation.
     * @return The print missing tiles value.
     */
    PrintMissingTiles(textureCheck.missingTiles);

    std::set<std::int32_t> unavailableWeaponTiles;
    for (const std::int32_t tile : OptionalWeaponTiles)
    {
        TextureCheck optionalCheck;
        /**
         * @brief Handles check texture for this part of the game.
         * @param optionalCheck The optional check value used by this operation.
         * @param world Map and world data used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The check texture value.
         */
        CheckTexture(optionalCheck, world, tile);
        /**
         * @brief Handles insert for this part of the game.
         * @return The insert value.
         */
        unavailableWeaponTiles.insert(optionalCheck.missingTiles.begin(),
                                       /**
                                        * @brief Handles end for this part of the game.
                                        * @return The end value.
                                        */
                                       optionalCheck.missingTiles.end());
    }
    if (!unavailableWeaponTiles.empty())
    {
        std::cout << "Unavailable optional weapon-view ART tiles: ";
        std::size_t printed = 0;
        for (const std::int32_t tile : unavailableWeaponTiles)
        {
            if (printed++) std::cout << ", ";
            std::cout << tile;
        }
        std::cout << " (corresponding weapons are disabled for this data set)\n";
    }

    std::cout << "Optional Duke3D configuration files:\n";
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.CFG");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.ACTORS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.PICKUPS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WEAPONS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.TRAVERSAL");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WORLD");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.OBJECTS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.EPISODE");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.SCRIPT");

    const bool missingRequiredAssets = !artLoaded || !tablesLoaded ||
        !paletteLoaded || !lookupsLoaded ||
        (!soundsManifestLoaded && !legacySoundDefinitions);
    const bool missingMapTiles = !textureCheck.missingTiles.empty();
    const bool valid = !missingRequiredAssets && !missingMapTiles &&
        /**
         * @brief Handles empty for this part of the game.
         * @return The empty value.
         */
        !world.sectors.empty() && !world.walls.empty() &&
        world.camera.sector >= 0 && invalidSpriteSectors == 0;
    std::cout << (valid ? "Content check passed.\n" : "Content check found required data problems.\n");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
    if (!valid && missingMapTiles) return 6;
    return valid ? 0 : 5;
}
