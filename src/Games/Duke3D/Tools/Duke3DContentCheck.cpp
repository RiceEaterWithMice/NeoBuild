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
#include <set>
#include <string>
#include <vector>

namespace
{
bool HasAsset(BuildFileSystem &fileSystem, const std::string &name)
{
    std::vector<std::uint8_t> bytes;
    return fileSystem.ReadFile(name, bytes) || fileSystem.ReadGroupEntry(name, bytes);
}

void PrintOptionalFile(BuildFileSystem &fileSystem, const char *name)
{
    std::cout << "  " << name << ": "
              << (HasAsset(fileSystem, name) ? "found" : "not found (optional)") << '\n';
}

struct TextureCheck
{
    std::size_t references = 0;
    std::set<std::int32_t> missingTiles;
};

void CheckTexture(TextureCheck &check, const BuildWorld &world, std::int32_t tile)
{
    if (tile < 0) return;
    ++check.references;

    const std::size_t index = static_cast<std::size_t>(tile);
    if (index >= BuildMaxTiles || index >= world.tiles.size() ||
        index >= world.artTiles.size() || !world.artTiles[index].valid)
        check.missingTiles.insert(tile);
}

TextureCheck CheckMapTextures(const BuildWorld &world)
{
    TextureCheck result;
    for (const BuildSector &sector : world.sectors)
    {
        CheckTexture(result, world, sector.ceilingTexture);
        CheckTexture(result, world, sector.floorTexture);
    }
    for (const BuildWall &wall : world.walls)
    {
        CheckTexture(result, world, wall.texture);
        CheckTexture(result, world, wall.overTexture);
    }
    for (const BuildSprite &sprite : world.sprites)
        CheckTexture(result, world, sprite.texture);
    return result;
}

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

void PrintUsage(const char *executable)
{
    std::cout
        << "Duke3D content checker\n\n"
        << "Usage: " << executable << " [--strict] <data-directory> <map-file>\n\n"
        << "Checks GRP/loose assets, ART archives, palette files, BUILD map\n"
        << "structure and every tile reference used by the selected map.\n\n"
        << "Options:\n"
        << "  --strict    Fail when the map references missing ART tiles or the\n"
        << "              standard TABLES.DAT, PALETTE.DAT or LOOKUP.DAT files\n"
        << "  --help      Show this help\n";
}
}

int main(int argc, char **argv)
{
    bool strict = false;
    std::vector<std::string> positional;
    for (int index = 1; index < argc; ++index)
    {
        const std::string argument(argv[index]);
        if (argument == "--help" || argument == "-h")
        {
            PrintUsage(argv[0]);
            return 0;
        }
        if (argument == "--strict")
        {
            strict = true;
            continue;
        }
        if (argument.rfind("--", 0) == 0)
        {
            std::cerr << "Unknown option: " << argument << '\n';
            PrintUsage(argv[0]);
            return 2;
        }
        positional.push_back(argument);
    }

    if (positional.size() != 2)
    {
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
    std::cout << "Data directory: " << dataDirectory.string() << '\n';
    std::cout << "GRP archive: " << (groupMounted ? "mounted" : "not mounted; loose files will be checked") << '\n';

    const bool artLoaded = imports.art->LoadArchives("TILES000.ART");
    std::cout << "ART archives: " << (artLoaded ? "loaded" : "MISSING or invalid") << '\n';
    if (artLoaded)
    {
        const BuildWorld &world = *imports.world;
        const std::size_t tileCount = static_cast<std::size_t>(std::count_if(
            world.artTiles.begin(), world.artTiles.end(),
            [](const BuildArtTileInfo &tile) { return tile.valid; }));
        std::cout << "Decoded tiles: " << tileCount << '\n';
    }

    const bool tablesLoaded = imports.assets->LoadTables("TABLES.DAT");
    const bool paletteLoaded = imports.palette->LoadPaletteData("PALETTE.DAT");
    const bool lookupsLoaded = imports.palette->LoadLookupPalettes("LOOKUP.DAT");
    std::cout << "TABLES.DAT: " << (tablesLoaded ? "loaded" : "not found; engine defaults used") << '\n';
    std::cout << "PALETTE.DAT: " << (paletteLoaded ? "loaded" : "not found; engine fallback used") << '\n';
    std::cout << "LOOKUP.DAT: " << (lookupsLoaded ? "loaded" : "not found or invalid; alternate palettes unavailable") << '\n';
    if (lookupsLoaded)
        std::cout << "Alternate palettes: " << imports.palette->GetAlternatePaletteCount() << '\n';

    const std::string mapName = positional[1];
    const bool mapLoaded = imports.maps->Load(mapName);
    if (!mapLoaded)
    {
        std::cerr << "Map could not be loaded or failed BUILD v7 geometry validation: "
                  << mapName << '\n';
        engine.Shutdown();
        return 4;
    }

    const BuildWorld &world = *imports.world;
    std::cout << "Map: " << world.mapName << " (version " << world.mapVersion << ")\n";
    std::cout << "Sectors: " << world.sectors.size()
              << " | Walls: " << world.walls.size()
              << " | Sprites: " << world.sprites.size() << '\n';
    std::cout << "Player start sector: " << world.camera.sector
              << " | Angle: " << world.camera.angle << '\n';

    const std::size_t invalidSpriteSectors = static_cast<std::size_t>(std::count_if(
        world.sprites.begin(), world.sprites.end(), [&world](const BuildSprite &sprite)
        {
            return sprite.sector < -1 ||
                sprite.sector >= static_cast<std::int32_t>(world.sectors.size());
        }));
    std::cout << "Sprites with invalid sectors: " << invalidSpriteSectors << '\n';

    const TextureCheck textureCheck = CheckMapTextures(world);
    std::cout << "Map texture references: " << textureCheck.references
              << " | missing ART tiles: " << textureCheck.missingTiles.size() << '\n';
    PrintMissingTiles(textureCheck.missingTiles);

    std::cout << "Optional Duke3D configuration files:\n";
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.CFG");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.ACTORS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.PICKUPS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WEAPONS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.SOUNDS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.TRAVERSAL");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WORLD");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.OBJECTS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.EPISODE");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.SCRIPT");

    const bool missingRequiredAssets = !artLoaded ||
        (strict && (!tablesLoaded || !paletteLoaded || !lookupsLoaded));
    const bool missingMapTiles = strict && !textureCheck.missingTiles.empty();
    const bool valid = !missingRequiredAssets && !missingMapTiles &&
        !world.sectors.empty() && !world.walls.empty() &&
        world.camera.sector >= 0 && invalidSpriteSectors == 0;
    std::cout << (valid ? "Content check passed.\n" : "Content check found required data problems.\n");
    engine.Shutdown();
    if (!valid && missingMapTiles) return 6;
    return valid ? 0 : 5;
}
