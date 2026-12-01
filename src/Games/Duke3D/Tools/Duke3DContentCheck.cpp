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
}

int main(int argc, char **argv)
{
    if (argc == 2 && std::string(argv[1]) == "--help")
    {
        std::cout << "Usage: duke3d_content_check <data-directory> <map-file>\n";
        return 0;
    }
    if (argc != 3)
    {
        std::cerr << "Usage: duke3d_content_check <data-directory> <map-file>\n";
        return 2;
    }

    std::error_code pathError;
    const std::filesystem::path dataDirectory =
        std::filesystem::absolute(argv[1], pathError);
    if (pathError || !std::filesystem::is_directory(dataDirectory))
    {
        std::cerr << "Content directory does not exist: " << argv[1] << '\n';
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
            world.tiles.begin(), world.tiles.end(),
            [](const BuildTile &tile) { return tile.width > 0 && tile.height > 0; }));
        std::cout << "Decoded tiles: " << tileCount << '\n';
    }

    const bool tablesLoaded = imports.assets->LoadTables("TABLES.DAT");
    const bool paletteLoaded = imports.palette->LoadPaletteData("PALETTE.DAT");
    const bool lookupsLoaded = imports.palette->LoadLookupPalettes("LOOKUP.DAT");
    std::cout << "TABLES.DAT: " << (tablesLoaded ? "loaded" : "not found; engine defaults used") << '\n';
    std::cout << "PALETTE.DAT: " << (paletteLoaded ? "loaded" : "not found; engine fallback used") << '\n';
    std::cout << "LOOKUP.DAT: " << (lookupsLoaded ? "loaded" : "not found; alternate palettes unavailable") << '\n';

    const std::string mapName = argv[2];
    const bool mapLoaded = imports.maps->Load(mapName);
    if (!mapLoaded)
    {
        std::cerr << "Map could not be loaded: " << mapName << '\n';
        engine.Shutdown();
        return 4;
    }

    const BuildWorld &world = *imports.world;
    std::cout << "Map: " << world.mapName << " (version " << world.mapVersion << ")\n";
    std::cout << "Sectors: " << world.sectors.size()
              << " | Walls: " << world.walls.size()
              << " | Sprites: " << world.sprites.size() << '\n';

    std::size_t invalidSpriteSectors = 0;
    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.sector < 0 || static_cast<std::size_t>(sprite.sector) >= world.sectors.size())
            ++invalidSpriteSectors;
    }
    std::cout << "Sprites with invalid sectors: " << invalidSpriteSectors << '\n';

    std::cout << "Optional Duke3D configuration files:\n";
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.ACTORS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.PICKUPS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WEAPONS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.SOUNDS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.TRAVERSAL");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.WORLD");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.OBJECTS");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.EPISODE");
    PrintOptionalFile(*imports.fileSystem, "DUKE3D.SCRIPT");

    const bool valid = artLoaded && !world.sectors.empty() &&
        !world.walls.empty() && invalidSpriteSectors == 0;
    std::cout << (valid ? "Content check passed.\n" : "Content check found required data problems.\n");
    engine.Shutdown();
    return valid ? 0 : 5;
}
