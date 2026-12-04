/**
 * @file Duke3DGame.cpp
 * @brief Connects Duke3D game flow and gameplay systems to the shared engine SDK.
 */
#include "Duke3DGame.h"
#include "Gameplay/Duke3DDataFile.h"
#include "Gameplay/Duke3DSpawnRules.h"

#include <Audio/BuildAudio.h>
#include <Systems/BuildConsole.h>

#include <Assets/BuildArtManager.h>
#include <Assets/BuildAssetManager.h>
#include <Assets/BuildMapManager.h>
#include <Assets/BuildPaletteManager.h>
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <chrono>
#include <array>
#include <initializer_list>
#include <charconv>
#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <string_view>
#include <vector>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr const char *Duke3DGameVersion = "2.2.0";
constexpr const char *QuickSavePath = "Saves/QUICK.SAV";

/**
 * @brief Handles parse safe demo name for this part of NeoBuild.
 * @param name Name of the item to find.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseSafeDemoName(const std::string &name)
{
    if (name.empty() || name.size() > 32) return false;
    for (unsigned char character : name)
        if (!std::isalnum(character) && character != '_' && character != '-')
            return false;
    return true;
}

/**
 * @brief Handles parse positive amount for this part of NeoBuild.
 * @param text The text value used by this operation.
 * @param amount The amount value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParsePositiveAmount(std::string_view text, std::int32_t &amount)
{
    if (text.empty()) return false;
    const char *begin = text.data();
    const char *end = begin + text.size();
    const auto result = std::from_chars(begin, end, amount);
    return result.ec == std::errc{} && result.ptr == end && amount > 0;
}

/**
 * @brief Handles duke3 d edition name for this part of NeoBuild.
 * @param edition The edition value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const char *Duke3DEditionName(Duke3DEdition edition) noexcept
{
    switch (edition)
    {
    case Duke3DEdition::Shareware: return "shareware";
    case Duke3DEdition::Registered: return "registered";
    case Duke3DEdition::Atomic: return "Atomic Edition";
    }
    return "unknown";
}

/**
 * @brief Handles resolve duke3 d edition for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param edition The edition value used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ResolveDuke3DEdition(const BuildGameImports &imports,
                          Duke3DEdition &edition, std::string *error)
{
    if (!imports.fileSystem)
    {
        if (error) *error = "game file service is not available";
        return false;
    }

    std::string configuredEdition;
    if (Duke3DReadTextFile(imports, "DUKE3D.EDITION", configuredEdition))
    {
        /**
         * @brief Handles input for this part of NeoBuild.
         * @param configuredEdition The configured edition value used by this operation.
         * @return The input value.
         */
        std::istringstream input(configuredEdition);
        std::string line;
        std::string value;
        while (std::getline(input, line))
        {
            const std::size_t hashComment = line.find('#');
            const std::size_t slashComment = line.find("//");
            const std::size_t comment = std::min(
                hashComment == std::string::npos ? line.size() : hashComment,
                slashComment == std::string::npos ? line.size() : slashComment);
            /**
             * @brief Handles erase for this part of NeoBuild.
             * @param comment The comment value used by this operation.
             * @return The erase value.
             */
            line.erase(comment);

            /**
             * @brief Handles row for this part of NeoBuild.
             * @param line The line value used by this operation.
             * @return The row value.
             */
            std::istringstream row(line);
            if (!(row >> value)) continue;
            std::transform(value.begin(), value.end(), value.begin(),
                [](unsigned char character)
                {
                    return static_cast<char>(std::tolower(character));
                });
            break;
        }

        if (value == "shareware") edition = Duke3DEdition::Shareware;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param value Value to set or check.
         * @return The if value.
         */
        else if (value == "registered") edition = Duke3DEdition::Registered;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param value Value to set or check.
         * @return The if value.
         */
        else if (value == "atomic") edition = Duke3DEdition::Atomic;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
        else if (!value.empty() && value != "auto")
        {
            if (error) *error = "DUKE3D.EDITION must be auto, shareware, registered or atomic";
            return false;
        }
        if (!value.empty() && value != "auto")
        {
            if (error) error->clear();
            return true;
        }
    }

    const auto hasDataFile = [&imports](const char *name)
    {
        std::vector<std::uint8_t> data;
        return imports.fileSystem->ReadFile(name, data) ||
               /**
                * @brief Handles read group entry for this part of NeoBuild.
                * @param name Name of the item to find.
                * @param data Data buffer used by this operation.
                * @return The read group entry value.
                */
               imports.fileSystem->ReadGroupEntry(name, data);
    };

    // The v1.1 shareware GRP has only Episode 1 and no logo.anm. Registered
    // releases add Episodes 2/3; Atomic adds Episode 4 and the VOLUMEALL movie.
    if (hasDataFile("LOGO.ANM") || hasDataFile("E4L1.MAP"))
        edition = Duke3DEdition::Atomic;
    /**
     * @brief Handles if for this part of NeoBuild.
     * @return The if value.
     */
    else if (hasDataFile("E2L1.MAP") || hasDataFile("E3L1.MAP"))
        edition = Duke3DEdition::Registered;
    else
        edition = Duke3DEdition::Shareware;

    if (error) error->clear();
    return true;
}

/**
 * @brief Handles require duke3 d tile for this part of NeoBuild.
 * @param assets The assets value used by this operation.
 * @param tileIndex The tile index value used by this operation.
 * @param source Source data used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool RequireDuke3DTile(BuildAssetManager *assets, std::int32_t tileIndex,
                       const std::string &source, std::string *error)
{
    if (!assets || tileIndex < 0 ||
        static_cast<std::size_t>(tileIndex) >= BuildMaxTiles)
    {
        if (error) *error = source + " references invalid ART tile " +
            std::to_string(tileIndex);
        return false;
    }

    const BuildTile *tile = assets->GetTile(static_cast<std::size_t>(tileIndex));
    if (!tile || tile->width == 0 || tile->height == 0 ||
        static_cast<std::uint64_t>(tile->width) * tile->height != tile->pixels.size())
    {
        if (error) *error = source + " requires missing or invalid ART tile " +
            std::to_string(tileIndex);
        return false;
    }
    return true;
}

/**
 * @brief Handles require duke3 d palette for this part of NeoBuild.
 * @param paletteManager The palette manager value used by this operation.
 * @param palette The palette value used by this operation.
 * @param source Source data used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool RequireDuke3DPalette(BuildPaletteManager *paletteManager, std::uint32_t palette,
                          const std::string &source, std::string *error)
{
    if (!paletteManager || !paletteManager->GetLookup(palette))
    {
        if (error) *error = source + " requires missing LOOKUP.DAT palette " +
            std::to_string(palette);
        return false;
    }
    return true;
}

/**
 * @brief Handles validate duke3 d animation frames for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ValidateDuke3DAnimationFrames(const BuildWorld &world,
                                         std::string *error)
{
    for (std::size_t tileIndex = 0; tileIndex < world.artTiles.size(); ++tileIndex)
    {
        const BuildArtTileInfo &info = world.artTiles[tileIndex];
        if (!info.valid) continue;

        const std::uint32_t animation = info.animation;
        const std::size_t frameCount = animation & 63u;
        if (frameCount == 0) continue;

        const std::uint32_t animationType = animation & 192u;
        const std::int64_t direction = animationType == 192u ? -1 :
            (animationType == 64u || animationType == 128u ? 1 : 0);
        if (direction == 0) continue;

        for (std::size_t frame = 1; frame <= frameCount; ++frame)
        {
            const std::int64_t animatedIndex = static_cast<std::int64_t>(tileIndex) +
                direction * static_cast<std::int64_t>(frame);
            // Duke3D's storm icon intentionally blinks by alternating
            // between tile 4894 and the nonexistent tile 4895.
            const bool intentionalStormIconBlankFrame =
                tileIndex == 4894 && animatedIndex == 4895;
            if (animatedIndex < 0 ||
                animatedIndex >= static_cast<std::int64_t>(world.artTiles.size()))
            {
                if (intentionalStormIconBlankFrame) continue;
                if (error) *error = "ART tile " + std::to_string(tileIndex) +
                    " animation references out-of-range frame " +
                    std::to_string(animatedIndex);
                return false;
            }

            const std::size_t index = static_cast<std::size_t>(animatedIndex);
            const BuildArtTileInfo &frameInfo = world.artTiles[index];
            const BuildTile &frameTile = world.tiles[index];
            if (!frameInfo.valid || frameTile.width == 0 || frameTile.height == 0 ||
                static_cast<std::uint64_t>(frameTile.width) * frameTile.height !=
                    /**
                     * @brief Handles size for this part of NeoBuild.
                     * @return The size value.
                     */
                    frameTile.pixels.size())
            {
                if (intentionalStormIconBlankFrame) continue;
                if (error) *error = "ART tile " + std::to_string(tileIndex) +
                    " animation references missing or invalid frame " +
                    std::to_string(index);
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Handles validate duke3 d module tiles for this part of NeoBuild.
 * @param assets The assets value used by this operation.
 * @param paletteManager The palette manager value used by this operation.
 * @param sharewareEdition The shareware edition value used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ValidateDuke3DModuleTiles(BuildAssetManager *assets,
                               BuildPaletteManager *paletteManager,
                               bool sharewareEdition, std::string *error)
{
    static constexpr std::array<std::int32_t, 24> RequiredTiles = {
        2456, 2457, 2499,
        2462, 2472, 2473, 2474, 2475, 2476, 2477, 2478, 2479, 2480, 2481,
        30, 31, 33, 2460, 2469, 2467, 2468, 2461, 2463, 2471
    };
    for (const std::int32_t tile : RequiredTiles)
        if (!RequireDuke3DTile(assets, tile, "Duke3D menu/HUD", error)) return false;

    if (sharewareEdition)
    {
        if (!RequireDuke3DTile(assets, 1141, "Duke3D shareware title menu", error))
            return false;
        for (const std::int32_t tile : { 3270, 3271, 3272, 3273 })
            if (!RequireDuke3DTile(assets, tile, "Duke3D How to Order page", error))
                return false;
    }

    if (!RequireDuke3DTile(assets, 2523, "Duke3D crosshair", error)) return false;

    return RequireDuke3DPalette(paletteManager, 0, "Duke3D menu/HUD", error) &&
        /**
         * @brief Handles require duke3 d palette for this part of NeoBuild.
         * @param paletteManager The palette manager value used by this operation.
         * @param error Receives a readable explanation if the operation fails.
         * @return The require duke3 d palette value.
         */
        RequireDuke3DPalette(paletteManager, 21, "Duke3D blue keycard HUD", error) &&
        /**
         * @brief Handles require duke3 d palette for this part of NeoBuild.
         * @param paletteManager The palette manager value used by this operation.
         * @param error Receives a readable explanation if the operation fails.
         * @return The require duke3 d palette value.
         */
        RequireDuke3DPalette(paletteManager, 23, "Duke3D red keycard HUD", error);
}

/**
 * @brief Handles validate duke3 d parallax tiles for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param assets The assets value used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ValidateDuke3DParallaxTiles(const BuildWorld &world, BuildAssetManager *assets,
                                 std::string *error)
{
    const std::size_t tileCount = std::size_t{ 1 } <<
        std::clamp<std::uint8_t>(world.parallaxTileBits, 0, 8);
    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildSector &sector = world.sectors[sectorIndex];
        const bool ceiling = (sector.ceilingFlags & 1u) != 0;
        const bool floor = (sector.floorFlags & 1u) != 0;
        if (!ceiling && !floor) continue;

        const std::int32_t baseTile = ceiling ? sector.ceilingTexture : sector.floorTexture;
        if (baseTile < 0)
        {
            if (error) *error = "parallax sector " + std::to_string(sectorIndex) +
                " has no base ART tile";
            return false;
        }
        for (std::size_t slot = 0; slot < tileCount; ++slot)
        {
            const std::size_t offset = slot & (tileCount - 1);
            const std::int64_t tile = static_cast<std::int64_t>(baseTile) +
                world.parallaxTileOffsets[offset];
            if (tile < 0 || tile >= static_cast<std::int64_t>(BuildMaxTiles) ||
                /**
                 * @brief Handles require duke3 d tile for this part of NeoBuild.
                 * @param assets The assets value used by this operation.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The require duke3 d tile value.
                 */
                !RequireDuke3DTile(assets, static_cast<std::int32_t>(tile),
                                   "Duke3D parallax sky", error))
            {
                if (error && !error->empty())
                    *error += " (sector " + std::to_string(sectorIndex) +
                        ", slot " + std::to_string(slot) + ")";
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Handles validate duke3 d map tiles for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param assets The assets value used by this operation.
 * @param paletteManager The palette manager value used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ValidateDuke3DMapTiles(const BuildWorld &world, BuildAssetManager *assets,
                            BuildPaletteManager *paletteManager,
                            std::string *error)
{
    const auto validate = [&](std::int32_t tile, const char *source)
    {
        return tile < 0 || RequireDuke3DTile(assets, tile, source, error);
    };
    const auto validatePalette = [&](std::uint8_t palette, const char *source)
    {
        return RequireDuke3DPalette(paletteManager, palette, source, error);
    };

    for (std::size_t index = 0; index < world.sectors.size(); ++index)
    {
        const BuildSector &sector = world.sectors[index];
        if (!validate(sector.ceilingTexture, "Map ceiling") ||
            /**
             * @brief Handles validate for this part of NeoBuild.
             * @param floorTexture The floor texture value used by this operation.
             * @return The validate value.
             */
            !validate(sector.floorTexture, "Map floor") ||
            /**
             * @brief Handles validate palette for this part of NeoBuild.
             * @param ceilingPalette The ceiling palette value used by this operation.
             * @return The validate palette value.
             */
            !validatePalette(sector.ceilingPalette, "Map ceiling") ||
            /**
             * @brief Handles validate palette for this part of NeoBuild.
             * @param floorPalette The floor palette value used by this operation.
             * @return The validate palette value.
             */
            !validatePalette(sector.floorPalette, "Map floor"))
        {
            if (error && !error->empty())
                *error += " (sector " + std::to_string(index) + ")";
            return false;
        }
    }
    for (std::size_t index = 0; index < world.walls.size(); ++index)
    {
        const BuildWall &wall = world.walls[index];
        if (!validate(wall.texture, "Map wall") ||
            /**
             * @brief Handles validate for this part of NeoBuild.
             * @param overTexture The over texture value used by this operation.
             * @return The validate value.
             */
            !validate(wall.overTexture, "Map masked wall") ||
            /**
             * @brief Handles validate palette for this part of NeoBuild.
             * @param palette The palette value used by this operation.
             * @return The validate palette value.
             */
            !validatePalette(wall.palette, "Map wall"))
        {
            if (error && !error->empty())
                *error += " (wall " + std::to_string(index) + ")";
            return false;
        }
    }
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        if (!validate(world.sprites[index].texture, "Map sprite") ||
            /**
             * @brief Handles validate palette for this part of NeoBuild.
             * @param palette The palette value used by this operation.
             * @return The validate palette value.
             */
            !validatePalette(world.sprites[index].palette, "Map sprite"))
        {
            if (error && !error->empty())
                *error += " (sprite " + std::to_string(index) + ")";
            return false;
        }
    }
    return true;
}

/**
 * @brief Handles configure duke3 d parallax sky for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 */
void ConfigureDuke3DParallaxSky(BuildWorld &world) noexcept
{
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    world.parallaxTileOffsets.fill(0);
    world.parallaxTileBits = 3;
    world.parallaxYScale = 32768;

    const auto isBackdropTile = [](std::int16_t tile)
    {
        return tile == 78 || tile == 80 || tile == 84 || tile == 89;
    };
    std::int16_t skyTile = -1;
    for (const BuildSector &sector : world.sectors)
    {
        if ((sector.ceilingFlags & 1u) == 0 || sector.ceilingTexture < 0) continue;
        if (skyTile < 0) skyTile = sector.ceilingTexture;
        if (isBackdropTile(sector.ceilingTexture))
            skyTile = sector.ceilingTexture;
    }
    if (skyTile < 0)
    {
        for (const BuildSector &sector : world.sectors)
        {
            if ((sector.floorFlags & 1u) == 0 || sector.floorTexture < 0) continue;
            if (skyTile < 0) skyTile = sector.floorTexture;
            if (isBackdropTile(sector.floorTexture))
                skyTile = sector.floorTexture;
        }
    }

    switch (skyTile)
    {
    case 78: // CLOUDYOCEAN
        world.parallaxYScale = 65536;
        break;
    case 80: // MOONSKY1
        world.parallaxTileOffsets[6] = 1;
        world.parallaxTileOffsets[1] = 2;
        world.parallaxTileOffsets[4] = 2;
        world.parallaxTileOffsets[2] = 3;
        break;
    case 84: // BIGORBIT1
        world.parallaxTileOffsets[5] = 1;
        world.parallaxTileOffsets[6] = 2;
        world.parallaxTileOffsets[7] = 3;
        world.parallaxTileOffsets[2] = 4;
        break;
    case 89: // LA
        world.parallaxYScale = 17408;
        world.parallaxTileOffsets[0] = 1;
        world.parallaxTileOffsets[1] = 2;
        world.parallaxTileOffsets[2] = 1;
        world.parallaxTileOffsets[3] = 3;
        world.parallaxTileOffsets[4] = 4;
        world.parallaxTileOffsets[5] = 0;
        world.parallaxTileOffsets[6] = 2;
        world.parallaxTileOffsets[7] = 3;
        break;
    default:
        break;
    }
}
}

bool Duke3DGame::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.fileSystem || !imports.assets ||
        !imports.art || !imports.maps || !imports.palette || !imports.view ||
        !imports.geometry || !imports.sprites || !imports.demos)
        return false;

    imports_ = &imports;
    dmo_ = imports.demos;
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    imports.world->Reset();

    std::string resourceError;
    if (!LoadGameResources(&resourceError))
    {
        std::cerr << "Duke3D: " << resourceError << '\n';
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        Shutdown();
        return false;
    }
    if (!LoadGameSounds(&resourceError))
    {
        std::cerr << "Duke3D: " << resourceError << '\n';
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        Shutdown();
        return false;
    }
    std::string settingsError;
    if (!settings_.Load(*imports_, &settingsError))
    {
        std::cerr << "Duke3D: settings were ignored: " << settingsError << '\n';
        settings_ = {};
    }
    /**
     * @brief Applies settings to the current object or world.
     * @return The apply settings value.
     */
    ApplySettings();
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    gameFlow_.Reset();
    sessionStarted_ = false;
    showAutomap_ = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();

    std::vector<std::pair<std::string, std::string>> episodes;
    std::vector<std::string> episodeKeys;
    for (std::size_t index = 0; index < episode_.GetLevelCount(); ++index)
    {
        const Duke3DEpisodeSystem::Level *level = episode_.GetLevelAt(index);
        if (!level) continue;

        std::string mapName = level->mapName;
        std::transform(mapName.begin(), mapName.end(), mapName.begin(),
            [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
        const std::size_t levelSeparator = mapName.find('L');
        if (mapName.size() > 3 && mapName[0] == 'E' &&
            levelSeparator > 1 && levelSeparator != std::string::npos)
        {
            const std::string episodeKey = mapName.substr(0, levelSeparator);
            if (std::find(episodeKeys.begin(), episodeKeys.end(), episodeKey) ==
                /**
                 * @brief Handles end for this part of NeoBuild.
                 * @return The end value.
                 */
                episodeKeys.end())
            {
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param episodeKey The episode key value used by this operation.
                 * @return The push_back value.
                 */
                episodeKeys.push_back(episodeKey);
                /**
                 * @brief Handles emplace_back for this part of NeoBuild.
                 * @param mapName The map name value used by this operation.
                 * @return The emplace_back value.
                 */
                episodes.emplace_back("EPISODE " + episodeKey.substr(1), level->mapName);
            }
        } else
        {
            /**
             * @brief Handles emplace_back for this part of NeoBuild.
             * @param mapName The map name value used by this operation.
             * @return The emplace_back value.
             */
            episodes.emplace_back(level->title, level->mapName);
        }
    }
    if (episodes.empty())
    {
        static constexpr std::pair<const char *, const char *> StockEpisodes[] = {
            { "L.A. MELTDOWN", "E1L1.MAP" },
            { "LUNAR APOCALYPSE", "E2L1.MAP" },
            { "SHRAPNEL CITY", "E3L1.MAP" },
            { "THE BIRTH", "E4L1.MAP" }
        };
        for (std::size_t index = 0;
             /**
              * @brief Handles sizeof for this part of NeoBuild.
              * @param StockEpisodes The stock episodes value used by this operation.
              * @return The sizeof value.
              */
             index < sizeof(StockEpisodes) / sizeof(StockEpisodes[0]); ++index)
        {
            if (edition_ == Duke3DEdition::Shareware && index > 0) continue;
            if (edition_ == Duke3DEdition::Registered && index > 2) continue;

            const auto &episode = StockEpisodes[index];
            std::vector<std::uint8_t> mapData;
            if (imports_->fileSystem->ReadFile(episode.second, mapData) ||
                /**
                 * @brief Handles read group entry for this part of NeoBuild.
                 * @param second The second value used by this operation.
                 * @param mapData The map data value used by this operation.
                 * @return The read group entry value.
                 */
                imports_->fileSystem->ReadGroupEntry(episode.second, mapData))
                /**
                 * @brief Handles emplace_back for this part of NeoBuild.
                 * @param first The first value used by this operation.
                 * @param second The second value used by this operation.
                 * @return The emplace_back value.
                 */
                episodes.emplace_back(episode.first, episode.second);
        }
    }
    if (episodes.empty())
        /**
         * @brief Handles emplace_back for this part of NeoBuild.
         * @param startingMap_ The starting map_ value used by this operation.
         * @return The emplace_back value.
         */
        episodes.emplace_back("EPISODE 1", startingMap_);
    /**
     * @brief Sets the shareware edition to the value supplied by the caller.
     * @param edition_ The edition_ value used by this operation.
     * @return The set shareware edition value.
     */
    menu_.SetSharewareEdition(edition_ == Duke3DEdition::Shareware);
    /**
     * @brief Sets the episodes to the value supplied by the caller.
     * @return The set episodes value.
     */
    menu_.SetEpisodes(std::move(episodes));
    /**
     * @brief Handles open main for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu_.OpenMain(false);
    if (edition_ == Duke3DEdition::Shareware || !LoadLogoAnimation())
        /**
         * @brief Handles start title intro for this part of NeoBuild.
         * @return The start title intro value.
         */
        StartTitleIntro();
    /**
     * @brief Handles play menu sounds for this part of NeoBuild.
     * @return The play menu sounds value.
     */
    PlayMenuSounds();
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set mouse capture value.
     */
    imports_->view->SetMouseCapture(false);

    observedKillCount_ = 0;
    observedPickupCount_ = 0;
    initialized_ = true;
    /**
     * @brief Handles register console commands for this part of NeoBuild.
     * @return The register console commands value.
     */
    RegisterConsoleCommands();

    std::cout << "Duke3D " << Duke3DGameVersion << " ready. First map: "
              << startingMap_ << ". Select NEW GAME to start.\n";
    return true;
}

void Duke3DGame::RegisterConsoleCommands()
{
    if (!imports_ || !imports_->console) return;
    BuildConsole *console = imports_->console;

    console->RegisterCommand("duke_status", "Show player health, armor and current ammo",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        if (!arguments.empty())
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_status");
            return;
        }

        const Duke3DPlayerState &state = player_.GetState();
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @return The add log value.
         */
        console->AddLog("Health " + std::to_string(state.GetHealth()) +
            " | Armor " + std::to_string(state.GetArmor()) +
            " | Ammo " + std::to_string(state.GetCurrentAmmo()));
    });

    console->RegisterCommand("duke_save_slot", "Save to slot 1-8: duke_save_slot <slot>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        std::int32_t slot = 0;
        std::string path;
        if (arguments.size() != 1 || !ParsePositiveAmount(arguments[0], slot) ||
            /**
             * @brief Returns the current path.
             * @param path File path used by this operation.
             * @return The get path value.
             */
            !Duke3DSaveSlots::GetPath(static_cast<std::uint32_t>(slot), path))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_save_slot <1-8>");
            return;
        }
        std::string error;
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param error Receives a readable explanation if the operation fails.
         * @return The add log value.
         */
        console->AddLog(SaveGame(path, &error) ? "Saved slot " + std::to_string(slot) :
            "Save failed: " + error);
    });

    console->RegisterCommand("duke_load_slot", "Load slot 1-8: duke_load_slot <slot>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        std::int32_t slot = 0;
        std::string path;
        if (arguments.size() != 1 || !ParsePositiveAmount(arguments[0], slot) ||
            /**
             * @brief Returns the current path.
             * @param path File path used by this operation.
             * @return The get path value.
             */
            !Duke3DSaveSlots::GetPath(static_cast<std::uint32_t>(slot), path))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_load_slot <1-8>");
            return;
        }
        std::string error;
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param error Receives a readable explanation if the operation fails.
         * @return The add log value.
         */
        console->AddLog(LoadGame(path, &error) ? "Loaded slot " + std::to_string(slot) :
            "Load failed: " + error);
    });

    console->RegisterCommand("duke_dmo_stop", "Stop native DMO recording or playback",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        if (!arguments.empty())
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_dmo_stop");
            return;
        }
        if (dmo_->GetMode() == BuildDemoSystem::Mode::Recording)
        {
            const std::string recordingName = pendingDmoName_.empty()
                ? "menu_recording" : pendingDmoName_;
            std::string error;
            if (EndDmoRecording(&error))
                /**
                 * @brief Handles add log for this part of NeoBuild.
                 * @return The add log value.
                 */
                console->AddLog("Original DMO saved: Demos/" + recordingName + ".DMO");
            else
                /**
                 * @brief Handles add log for this part of NeoBuild.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The add log value.
                 */
                console->AddLog("Could not save DMO: " + error);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
        } else if (dmo_->GetMode() == BuildDemoSystem::Mode::Playback)
        {
            /**
             * @brief Handles stop dmo playback for this part of NeoBuild.
             * @return The stop dmo playback value.
             */
            StopDmoPlayback();
            /**
             * @brief Handles open main menu for this part of NeoBuild.
             * @return The open main menu value.
             */
            OpenMainMenu();
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("DMO playback stopped");
        } else
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("No DMO is recording or playing");
    });

    console->RegisterCommand("duke_dmo_record",
        "Record an original Atomic DMO file: duke_dmo_record <name>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        std::string error;
        if (arguments.size() != 1 || !ParseSafeDemoName(arguments[0]) ||
            /**
             * @brief Starts dmo recording.
             * @param arguments Text passed to the console command.
             * @param error Receives a readable explanation if the operation fails.
             * @return The begin dmo recording value.
             */
            !BeginDmoRecording(arguments[0], &error))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_dmo_record <name> (letters, numbers, _ and - only)");
            if (!error.empty()) console->AddLog(error);
            return;
        }
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @return The add log value.
         */
        console->AddLog("Recording original DMO " + arguments[0] +
            "; use duke_dmo_stop to finish");
    });

    console->RegisterCommand("duke_dmo_play",
        "Play an original Atomic DMO file: duke_dmo_play <name>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        if (arguments.size() != 1 || !ParseSafeDemoName(arguments[0]))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_dmo_play <name>");
            return;
        }
        std::string error;
        if (BeginDmoPlayback("Demos/" + arguments[0] + ".DMO", &error))
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @param arguments Text passed to the console command.
             * @return The add log value.
             */
            console->AddLog("Playing original DMO " + arguments[0]);
        else
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @param error Receives a readable explanation if the operation fails.
             * @return The add log value.
             */
            console->AddLog("Could not play DMO: " + error);
    });

    console->RegisterCommand("duke_give_health", "Restore player health: duke_give_health <amount>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        std::int32_t amount = 0;
        if (arguments.size() != 1 || !ParsePositiveAmount(arguments[0], amount))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_give_health <positive amount>");
            return;
        }

        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().AddHealth(amount);
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @return The add log value.
         */
        console->AddLog("Health is now " +
            std::to_string(player_.GetState().GetHealth()));
    });

    console->RegisterCommand("duke_give_ammo",
        "Add ammunition: duke_give_ammo <type> <amount>",
        [this, console](const BuildConsole::Arguments &arguments)
    {
        if (arguments.size() != 2)
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Usage: duke_give_ammo <bullets|shells|rockets|pipebombs|shrinker|devastator|tripmines|freezer|expander> <amount>");
            return;
        }

        static const std::pair<std::string_view, Duke3DAmmo> ammoTypes[] = {
            { "bullets", Duke3DAmmo::Bullets },
            { "shells", Duke3DAmmo::Shells },
            { "rockets", Duke3DAmmo::Rockets },
            { "pipebombs", Duke3DAmmo::PipeBombs },
            { "shrinker", Duke3DAmmo::ShrinkerCells },
            { "devastator", Duke3DAmmo::DevastatorRounds },
            { "tripmines", Duke3DAmmo::TripMines },
            { "freezer", Duke3DAmmo::FreezerCells },
            { "expander", Duke3DAmmo::ExpanderCells }
        };

        const auto found = std::find_if(std::begin(ammoTypes), std::end(ammoTypes),
            [&arguments](const auto &entry) { return entry.first == arguments[0]; });
        std::int32_t amount = 0;
        if (found == std::end(ammoTypes) || !ParsePositiveAmount(arguments[1], amount))
        {
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @return The add log value.
             */
            console->AddLog("Invalid ammunition type or amount");
            return;
        }

        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().AddAmmo(found->second, amount);
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @return The add log value.
         */
        console->AddLog("Ammunition updated");
    });
}

void Duke3DGame::UnregisterConsoleCommands() noexcept
{
    if (!imports_ || !imports_->console) return;
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_dmo_record");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_dmo_play");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_dmo_stop");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_save_slot");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_load_slot");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_status");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_give_health");
    /**
     * @brief Handles unregister command for this part of NeoBuild.
     * @return The unregister command value.
     */
    imports_->console->UnregisterCommand("duke_give_ammo");
}

bool Duke3DGame::LoadGameResources(std::string *error)
{
    if (!imports_)
    {
        if (error) *error = "game imports are not available";
        return false;
    }

    // A GRP is only a container choice; the same required files may be loose.
    /**
     * @brief Handles mount group archive for this part of NeoBuild.
     * @return The mount group archive value.
     */
    imports_->fileSystem->MountGroupArchive("DUKE3D.GRP");

    if (!ResolveDuke3DEdition(*imports_, edition_, error))
        return false;
    /**
     * @brief Handles duke3 d edition name for this part of NeoBuild.
     * @param edition_ The edition_ value used by this operation.
     * @return The duke3 d edition name value.
     */
    std::cout << "Duke3D: detected " << Duke3DEditionName(edition_)
              /**
               * @brief Handles data for this part of NeoBuild.
               * @param EDITION The edition value used by this operation.
               * @return The data value.
               */
              << " data (override with DUKE3D.EDITION)\n";

    std::string episodeError;
    if (!episode_.Initialize(*imports_, &episodeError))
    {
        if (error) *error = "invalid DUKE3D.EPISODE: " + episodeError;
        return false;
    }
    if (!episode_.GetStartMap().empty()) startingMap_ = episode_.GetStartMap();

    if (!imports_->assets->LoadTables("TABLES.DAT"))
    {
        if (error) *error = "required asset TABLES.DAT is missing or invalid";
        return false;
    }
    if (!imports_->palette->LoadPaletteData("PALETTE.DAT"))
    {
        if (error) *error = "required asset PALETTE.DAT is missing or invalid";
        return false;
    }
    if (!imports_->palette->LoadLookupPalettes("LOOKUP.DAT"))
    {
        if (error) *error = "required asset LOOKUP.DAT is missing or invalid";
        return false;
    }
    /**
     * @brief Sets the brightness to the value supplied by the caller.
     * @return The set brightness value.
     */
    imports_->palette->SetBrightness(15);

    if (!imports_->art->LoadArchives("TILES000.ART"))
    {
        if (error) *error = "required ART archive TILES000.ART is missing or invalid";
        return false;
    }
    if (!ValidateDuke3DAnimationFrames(*imports_->world, error))
        return false;
    if (!ValidateDuke3DModuleTiles(imports_->assets, imports_->palette,
                                  edition_ == Duke3DEdition::Shareware, error))
        return false;

    // Keep the title screen clear. The first map is loaded only when the
    // player chooses New Game or opens a save from the menu.
    BuildWorld &world = *imports_->world;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.sectors.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.walls.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.sprites.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.mapName.clear();
    world.camera = {};
    world.camera.position = { 0.0, 0.0, 0.0 };
    world.camera.horizon = 100;
    world.camera.fieldOfView = 90.0;
    world.camera.sector = -1;
    world.parallaxTileBits = 0;
    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     * @return The set camera value.
     */
    imports_->view->SetCamera(world.camera);
    if (error) error->clear();
    return true;
}

bool Duke3DGame::LoadGameSounds(std::string *error)
{
    return imports_ && sounds_.Initialize(*imports_, error);
}

void Duke3DGame::ApplySettings() noexcept
{
    /**
     * @brief Sets the sound enabled to the value supplied by the caller.
     * @param soundEnabled The sound enabled value used by this operation.
     * @return The set sound enabled value.
     */
    sounds_.SetSoundEnabled(settings_.soundEnabled);
    /**
     * @brief Sets the music enabled to the value supplied by the caller.
     * @param musicEnabled The music enabled value used by this operation.
     * @return The set music enabled value.
     */
    sounds_.SetMusicEnabled(settings_.musicEnabled);
    /**
     * @brief Sets the voices enabled to the value supplied by the caller.
     * @param dukeTalkEnabled The duke talk enabled value used by this operation.
     * @return The set voices enabled value.
     */
    sounds_.SetVoicesEnabled(settings_.dukeTalkEnabled);
    /**
     * @brief Sets the ambience enabled to the value supplied by the caller.
     * @param ambienceEnabled The ambience enabled value used by this operation.
     * @return The set ambience enabled value.
     */
    sounds_.SetAmbienceEnabled(settings_.ambienceEnabled);
    /**
     * @brief Sets the parental lock to the value supplied by the caller.
     * @param parentalLock The parental lock value used by this operation.
     * @return The set parental lock value.
     */
    sounds_.SetParentalLock(settings_.parentalLock);

    if (!imports_) return;
    if (imports_->palette)
        /**
         * @brief Sets the brightness to the value supplied by the caller.
         * @return The set brightness value.
         */
        imports_->palette->SetBrightness(static_cast<std::uint8_t>(settings_.brightness >> 2));
    if (imports_->world)
    {
        imports_->world->detailHigh = settings_.detailHigh;
        imports_->world->shadowsEnabled = settings_.shadowsEnabled;
        imports_->world->screenSize = settings_.screenSize;
        imports_->world->brightnessLevel = static_cast<std::uint8_t>(settings_.brightness >> 2);
    }
    if (imports_->audio)
    {
        /**
         * @brief Sets the master volume to the value supplied by the caller.
         * @return The set master volume value.
         */
        imports_->audio->SetMasterVolume(settings_.soundEnabled ? settings_.soundVolume : 0);
        /**
         * @brief Sets the reverse stereo to the value supplied by the caller.
         * @param reverseStereo The reverse stereo value used by this operation.
         * @return The set reverse stereo value.
         */
        imports_->audio->SetReverseStereo(settings_.reverseStereo);
        /**
         * @brief Handles music for this part of NeoBuild.
         * @return The music value.
         */
        imports_->audio->Music().SetVolume(settings_.musicVolume);
    }
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param alwaysRun The always run value used by this operation.
     * @param mouseSensitivity The mouse sensitivity value used by this operation.
     * @param invertMouse The invert mouse value used by this operation.
     * @param screenTilting The screen tilting value used by this operation.
     * @return The set movement options value.
     */
    player_.SetMovementOptions(settings_.alwaysRun, settings_.mouseSensitivity,
                               settings_.invertMouse, settings_.screenTilting);
}

void Duke3DGame::ApplyParentalLockToWorld() noexcept
{
    if (!imports_ || !imports_->world) return;
    parentalLockSystem_.Apply(*imports_->world, settings_.parentalLock);
}

void Duke3DGame::SaveMenuSettings() noexcept
{
    /**
     * @brief Applies settings to the current object or world.
     * @return The apply settings value.
     */
    ApplySettings();
    if (!imports_) return;
    std::string error;
    menuMessage_ = settings_.Save(*imports_, &error)
        ? "Settings saved." : "Could not save settings: " + error;
}

bool Duke3DGame::LoadStartingMap(const std::string &mapName, std::string *error)
{
    if (!imports_ || !imports_->maps || !imports_->maps->Load(mapName))
    {
        if (error) *error = "required map asset '" + mapName + "' is missing or invalid";
        return false;
    }

    BuildWorld &world = *imports_->world;
    if (!ValidateDuke3DMapTiles(world, imports_->assets, imports_->palette, error))
        return false;
    world.camera.horizon = 100;
    world.camera.fieldOfView = 90.0;
    /**
     * @brief Handles configure duke3 d parallax sky for this part of NeoBuild.
     * @param world Map and world data used by this operation.
     * @return The configure duke3 d parallax sky value.
     */
    ConfigureDuke3DParallaxSky(world);
    if (!ValidateDuke3DParallaxTiles(world, imports_->assets, error))
        return false;
    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     * @return The set camera value.
     */
    imports_->view->SetCamera(world.camera);
    /**
     * @brief Handles prepare map sprites for rendering for this part of NeoBuild.
     * @return The prepare map sprites for rendering value.
     */
    PrepareMapSpritesForRendering();
    /**
     * @brief Applies settings to the current object or world.
     * @return The apply settings value.
     */
    ApplySettings();
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    parentalLockSystem_.Reset();
    /**
     * @brief Applies parental lock to world to the current object or world.
     * @return The apply parental lock to world value.
     */
    ApplyParentalLockToWorld();
    if (error) error->clear();
    return true;
}

void Duke3DGame::PrepareMapSpritesForRendering() noexcept
{
    if (!imports_ || !imports_->world) return;

    for (BuildSprite &sprite : imports_->world->sprites)
    {
        // These map markers tell the game where things happen. They are not
        // visible objects, so keep them in the map but leave them out of view.
        switch (sprite.texture)
        {
        case 1: case 2: case 3: case 4: case 5:
        case 6: case 7: case 8: case 9: case 10: case 13:
        case 2442: case 2443: case 2444: case 2445:
            sprite.flags = static_cast<std::uint16_t>(sprite.flags | 0x8000u);
            break;
        default:
            break;
        }

        if (Duke3DSpawnRules::IsExcludedFromSinglePlayer(sprite))
            Duke3DSpawnRules::Remove(sprite);
    }
}

bool Duke3DGame::StartGameplaySystems()
{
    if (!imports_ || !player_.Initialize(*imports_)) return false;
    /**
     * @brief Sets the spawn skill to the value supplied by the caller.
     * @param difficulty_ The difficulty_ value used by this operation.
     * @return The set spawn skill value.
     */
    actors_.SetSpawnSkill(difficulty_);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param alwaysRun The always run value used by this operation.
     * @param mouseSensitivity The mouse sensitivity value used by this operation.
     * @param invertMouse The invert mouse value used by this operation.
     * @param screenTilting The screen tilting value used by this operation.
     * @return The set movement options value.
     */
    player_.SetMovementOptions(settings_.alwaysRun, settings_.mouseSensitivity,
                               settings_.invertMouse, settings_.screenTilting);
    if (!traversal_.Initialize(*imports_, player_) ||
        !actors_.Initialize(*imports_, &sounds_) ||
        !pickups_.Initialize(*imports_) ||
        !interactions_.Initialize(*imports_) ||
        !worldSimulation_.Initialize(*imports_, player_, interactions_, &sounds_) ||
        !worldObjects_.Initialize(*imports_, player_, worldSimulation_, actors_) ||
        !weapons_.Initialize(*imports_, player_, actors_, &worldObjects_, &sounds_) ||
        !scripts_.Initialize(*imports_, player_, interactions_) ||
        !mapEvents_.Initialize(*imports_, &sounds_))
    {
        /**
         * @brief Handles shutdown gameplay systems for this part of NeoBuild.
         * @return The shutdown gameplay systems value.
         */
        ShutdownGameplaySystems();
        return false;
    }
    /**
     * @brief Sets the map event system to the value supplied by the caller.
     * @param mapEvents_ The map events_ value used by this operation.
     * @return The set map event system value.
     */
    worldSimulation_.SetMapEventSystem(&mapEvents_);
    /**
     * @brief Sets the actor system to the value supplied by the caller.
     * @param actors_ The actors_ value used by this operation.
     * @return The set actor system value.
     */
    player_.SetActorSystem(&actors_);
    /**
     * @brief Sets the difficulty to the value supplied by the caller.
     * @param difficulty_ The difficulty_ value used by this operation.
     * @return The set difficulty value.
     */
    actors_.SetDifficulty(difficulty_);
    observedKillCount_ = actors_.GetKillCount();
    observedPickupCount_ = pickups_.GetCollectedCount();
    return true;
}

void Duke3DGame::ShutdownGameplaySystems() noexcept
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    mapEvents_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    weapons_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    traversal_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    scripts_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    worldObjects_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    worldSimulation_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    pickups_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player_.Shutdown();
}

bool Duke3DGame::StartMap(const std::string &mapName)
{
    if (!imports_ || !imports_->maps) return false;
    const std::string requestedMap = mapName;
    /**
     * @brief Handles shutdown gameplay systems for this part of NeoBuild.
     * @return The shutdown gameplay systems value.
     */
    ShutdownGameplaySystems();
    sessionStarted_ = false;
    std::string error;
    if (!LoadStartingMap(requestedMap, &error))
    {
        std::cerr << "Duke3D: " << error << '\n';
        requestQuit_ = true;
        return false;
    }
    if (!StartGameplaySystems())
    {
        std::cerr << "Duke3D: gameplay systems could not be initialized\n";
        requestQuit_ = true;
        return false;
    }
    if (!sounds_.PlayMusic(imports_->world->mapName, &error))
    {
        std::cerr << "Duke3D: " << error << '\n';
        /**
         * @brief Handles shutdown gameplay systems for this part of NeoBuild.
         * @return The shutdown gameplay systems value.
         */
        ShutdownGameplaySystems();
        requestQuit_ = true;
        return false;
    }
    /**
     * @brief Starts level.
     * @param mapName The map name value used by this operation.
     * @return The begin level value.
     */
    episode_.BeginLevel(imports_->world->mapName);
    /**
     * @brief Handles trigger map start for this part of NeoBuild.
     * @return The trigger map start value.
     */
    scripts_.TriggerMapStart();
    showAutomap_ = false;
    sessionStarted_ = true;
    if (settings_.recordingDemo && dmo_->GetMode() == BuildDemoSystem::Mode::Idle)
    {
        std::string demoError;
        if (BeginDmoRecording("menu_recording", &demoError))
            menuMessage_ = "Original DMO recording enabled.";
        else
        {
            settings_.recordingDemo = false;
            menuMessage_ = "Could not start DMO recording: " + demoError;
        }
    }
    return true;
}

void Duke3DGame::QueueMapStart(const std::string &mapName,
                              bool resetGameFlow, bool completeRespawn)
{
    if (!imports_ || !imports_->view) return;

    pendingMenuOperation_ = PendingMenuOperation::StartMap;
    pendingMenuTarget_ = mapName;
    pendingMenuNeedsPresentation_ = true;
    pendingMenuResetGameFlow_ = resetGameFlow;
    pendingMenuCompleteRespawn_ = completeRespawn;

    std::string title = mapName;
    for (std::size_t index = 0; index < episode_.GetLevelCount(); ++index)
    {
        const Duke3DEpisodeSystem::Level *level = episode_.GetLevelAt(index);
        if (level && level->mapName == mapName)
        {
            title = level->title;
            break;
        }
    }

    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();
    /**
     * @brief Handles open loading for this part of NeoBuild.
     * @return The open loading value.
     */
    menu_.OpenLoading(std::move(title));
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set mouse capture value.
     */
    imports_->view->SetMouseCapture(false);
}

void Duke3DGame::QueueGameLoad(const std::string &path)
{
    if (!imports_ || !imports_->view) return;

    pendingMenuOperation_ = PendingMenuOperation::LoadGame;
    pendingMenuTarget_ = path;
    pendingMenuNeedsPresentation_ = true;
    pendingMenuResetGameFlow_ = true;
    pendingMenuCompleteRespawn_ = false;

    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();
    /**
     * @brief Handles open loading for this part of NeoBuild.
     * @param true The true value used by this operation.
     * @return The open loading value.
     */
    menu_.OpenLoading("LOADING...", true);
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set mouse capture value.
     */
    imports_->view->SetMouseCapture(false);
}

bool Duke3DGame::CompletePendingMenuOperation()
{
    if (pendingMenuOperation_ == PendingMenuOperation::None)
        return false;

    if (pendingMenuNeedsPresentation_)
    {
        pendingMenuNeedsPresentation_ = false;
        return true;
    }

    const PendingMenuOperation operation = pendingMenuOperation_;
    const std::string target = std::move(pendingMenuTarget_);
    const bool resetGameFlow = pendingMenuResetGameFlow_;
    const bool completeRespawn = pendingMenuCompleteRespawn_;
    pendingMenuOperation_ = PendingMenuOperation::None;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pendingMenuTarget_.clear();
    pendingMenuResetGameFlow_ = false;
    pendingMenuCompleteRespawn_ = false;

    bool succeeded = false;
    std::string error;
    if (operation == PendingMenuOperation::StartMap)
        succeeded = StartMap(target);
    else
        succeeded = LoadGame(target, &error);

    if (!succeeded)
    {
        if (operation == PendingMenuOperation::LoadGame)
        {
            menuMessage_ = "Load failed: " + error;
            if (sessionStarted_)
                /**
                 * @brief Handles open pause for this part of NeoBuild.
                 * @return The open pause value.
                 */
                menu_.OpenPause();
            else
                /**
                 * @brief Handles open main for this part of NeoBuild.
                 * @param false The false value used by this operation.
                 * @return The open main value.
                 */
                menu_.OpenMain(false);
        } else
        {
            if (completeRespawn)
                /**
                 * @brief Returns the current mutable state.
                 * @return The get mutable state value.
                 */
                player_.GetMutableState().SetLives(0);
            menuMessage_ = "Could not load " + target;
            if (sessionStarted_)
                /**
                 * @brief Handles open pause for this part of NeoBuild.
                 * @return The open pause value.
                 */
                menu_.OpenPause();
            else
                /**
                 * @brief Handles open main for this part of NeoBuild.
                 * @param false The false value used by this operation.
                 * @return The open main value.
                 */
                menu_.OpenMain(false);
        }
        return true;
    }

    if (resetGameFlow)
        /**
         * @brief Restores this object to its starting state.
         * @return The reset value.
         */
        gameFlow_.Reset();
    if (completeRespawn)
    {
        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().PrepareRespawn();
        /**
         * @brief Handles complete respawn for this part of NeoBuild.
         * @return The complete respawn value.
         */
        gameFlow_.CompleteRespawn();
    }
    if (operation == PendingMenuOperation::LoadGame)
        /**
         * @brief Sets the message to the value supplied by the caller.
         * @return The set message value.
         */
        scripts_.SetMessage("Game loaded.");

    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    menu_.Close();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set mouse capture value.
     */
    imports_->view->SetMouseCapture(true);
    return true;
}

bool Duke3DGame::BeginDmoRecording(const std::string &name, std::string *error)
{
    if (!imports_ || !imports_->world || !sessionStarted_ ||
        /**
         * @brief Returns the current mode.
         * @return The get mode value.
         */
        dmo_->GetMode() != BuildDemoSystem::Mode::Idle ||
        /**
         * @brief Handles parse safe demo name for this part of NeoBuild.
         * @param name Name of the item to find.
         * @return The parse safe demo name value.
         */
        !ParseSafeDemoName(name))
    {
        if (error) *error = "gameplay is not ready or another replay operation is active";
        return false;
    }

    BuildDmoHeader header;
    if (!BuildDemoSystem::MakeHeaderForMap(
            imports_->world->mapName, difficulty_, header))
    {
        if (error) *error = "current map cannot be represented by the Atomic DMO header";
        return false;
    }
    header.version = edition_ == Duke3DEdition::Shareware
        ? BuildDemoSystem::SharewareVersion : BuildDemoSystem::AtomicVersion;
    header.autoRun = settings_.alwaysRun ? 1 : 0;
    if (!dmo_->BeginRecording(header, error)) return false;
    pendingDmoName_ = name;
    dmoFireHeld_ = false;
    dmoPreviousActionBits_ = 0;
    return true;
}

bool Duke3DGame::EndDmoRecording(std::string *error)
{
    if (dmo_->GetMode() != BuildDemoSystem::Mode::Recording)
    {
        if (error) *error = "no native DMO recording is active";
        return false;
    }

    const std::string name = pendingDmoName_.empty() ? "menu_recording" : pendingDmoName_;
    const std::string path = "Demos/" + name + ".DMO";
    if (!dmo_->EndRecording(path, error)) return false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pendingDmoName_.clear();
    settings_.recordingDemo = false;
    dmoFireHeld_ = false;
    dmoPreviousActionBits_ = 0;
    return true;
}

bool Duke3DGame::BeginDmoPlayback(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->world ||
        /**
         * @brief Returns the current mode.
         * @return The get mode value.
         */
        dmo_->GetMode() != BuildDemoSystem::Mode::Idle || path.empty())
    {
        if (error) *error = "game is not ready or another replay operation is active";
        return false;
    }
    if (!dmo_->BeginPlayback(path, error)) return false;

    dmoPreviousDifficulty_ = difficulty_;
    dmoPreviousAlwaysRun_ = settings_.alwaysRun;
    dmoPreviousRecordingDemo_ = settings_.recordingDemo;
    dmoPlaybackActive_ = true;
    difficulty_ = dmo_->GetHeader().playerSkill;
    settings_.alwaysRun = dmo_->GetHeader().autoRun != 0;
    settings_.recordingDemo = false;
    dmoFireHeld_ = false;
    dmoPreviousActionBits_ = 0;
    attractIdleSeconds_ = 0.0;

    const std::string mapName = dmo_->GetStartingMap();
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    menu_.Close();
    if (!StartMap(mapName))
    {
        /**
         * @brief Handles stop dmo playback for this part of NeoBuild.
         * @return The stop dmo playback value.
         */
        StopDmoPlayback();
        if (error) *error = "could not load DMO starting map '" + mapName + "'";
        return false;
    }
    /**
     * @brief Applies settings to the current object or world.
     * @return The apply settings value.
     */
    ApplySettings();
    if (error) error->clear();
    return true;
}

void Duke3DGame::StopDmoPlayback() noexcept
{
    if (dmoFireHeld_)
    {
        BuildInputEvent fireRelease;
        fireRelease.type = BuildInputEventType::MouseButtonUp;
        fireRelease.mouseButton = 1;
        /**
         * @brief Handles the supplied input event.
         * @param fireRelease The fire release value used by this operation.
         * @return The handle input value.
         */
        weapons_.HandleInput(fireRelease);
    }
    dmoFireHeld_ = false;
    dmoPreviousActionBits_ = 0;
    /**
     * @brief Handles stop for this part of NeoBuild.
     * @return The stop value.
     */
    dmo_->Stop();
    if (dmoPlaybackActive_)
    {
        difficulty_ = dmoPreviousDifficulty_;
        settings_.alwaysRun = dmoPreviousAlwaysRun_;
        settings_.recordingDemo = dmoPreviousRecordingDemo_;
        dmoPlaybackActive_ = false;
        /**
         * @brief Applies settings to the current object or world.
         * @return The apply settings value.
         */
        ApplySettings();
    }
    /**
     * @brief Clears input state and removes its previous state.
     * @return The clear input state value.
     */
    player_.ClearInputState();
    /**
     * @brief Clears fire input and removes its previous state.
     * @return The clear fire input value.
     */
    weapons_.ClearFireInput();
}

void Duke3DGame::StartTitleIntro()
{
    /**
     * @brief Handles start intro for this part of NeoBuild.
     * @return The start intro value.
     */
    menu_.StartIntro();
    std::string titleMusicError;
    if (!sounds_.PlayTitleMusic(&titleMusicError) && !titleMusicError.empty())
        std::cerr << "Duke3D: title music is unavailable: " << titleMusicError << '\n';
}

bool Duke3DGame::LoadLogoAnimation()
{
    logoAnimationActive_ = false;
    logoAnimationFrame_ = 0;

    if (!imports_ || !imports_->animations ||
        edition_ == Duke3DEdition::Shareware || logoAnimationPlayed_)
        return false;

    std::string error;
    if (!imports_->animations->PlayResource("LOGO.ANM", &error))
    {
        if (!error.empty() &&
            /**
             * @brief Handles find for this part of NeoBuild.
             * @return The find value.
             */
            error.find("ANM resource could not be found:") != 0)
            std::cerr << "Duke3D: " << error << '\n';
        logoAnimationPlayed_ = true;
        return false;
    }

    logoAnimationFrame_ = 0;
    logoAnimationActive_ = true;
    logoAnimationPlayed_ = true;
    // MENUES.C plays FLY_BY when the first ANM image is displayed.
    /**
     * @brief Handles play for this part of NeoBuild.
     * @return The play value.
     */
    sounds_.Play("intro_flyby");
    return true;
}

void Duke3DGame::UpdateLogoAnimation()
{
    if (!logoAnimationActive_ || !imports_ || !imports_->animations)
        return;

    const std::size_t previousFrame = logoAnimationFrame_;
    logoAnimationFrame_ = imports_->animations->GetCurrentFrame();

    // MENUES.C calls logoanimsounds(i) after displaying frame i.
    if (previousFrame < 18 && logoAnimationFrame_ >= 18)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_bomb");

    if (imports_->animations->GetState() == BuildAnmPlayer::State::Finished ||
        /**
         * @brief Returns the current state.
         * @return The get state value.
         */
        imports_->animations->GetState() == BuildAnmPlayer::State::Failed ||
        /**
         * @brief Returns the current state.
         * @return The get state value.
         */
        imports_->animations->GetState() == BuildAnmPlayer::State::Skipped)
    {
        logoAnimationActive_ = false;
        /**
         * @brief Handles start title intro for this part of NeoBuild.
         * @return The start title intro value.
         */
        StartTitleIntro();
    }
}

void Duke3DGame::UpdateDmoAttract(double deltaSeconds) noexcept
{
    if (!imports_ || !initialized_ || sessionStarted_ ||
        /**
         * @brief Returns the current screen.
         * @return The get screen value.
         */
        menu_.GetScreen() != Duke3DMenuSystem::Screen::Main ||
        /**
         * @brief Checks whether intro active is true.
         * @return The is intro active value.
         */
        menu_.IsIntroActive() || logoAnimationActive_ ||
        /**
         * @brief Returns the current mode.
         * @return The get mode value.
         */
        dmo_->GetMode() != BuildDemoSystem::Mode::Idle)
    {
        attractIdleSeconds_ = 0.0;
        return;
    }

    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    attractIdleSeconds_ += std::min(deltaSeconds, 0.25);
    if (attractIdleSeconds_ < 45.0) return;
    attractIdleSeconds_ = 0.0;

    static constexpr const char *AttractDemos[] = {
        "DEMO1.DMO", "DEMO2.DMO", "DEMO3.DMO"
    };
    for (std::size_t attempt = 0; attempt < std::size(AttractDemos); ++attempt)
    {
        const std::size_t index = (attractDemoIndex_ + attempt) %
            std::size(AttractDemos);
        std::string error;
        if (BeginDmoPlayback(AttractDemos[index], &error))
        {
            attractDemoIndex_ = static_cast<std::uint8_t>(
                (index + 1) % std::size(AttractDemos));
            return;
        }
    }
    attractDemoIndex_ = static_cast<std::uint8_t>(
        (attractDemoIndex_ + 1) % std::size(AttractDemos));
}

void Duke3DGame::OpenMainMenu() noexcept
{
    if (dmoPlaybackActive_ || dmo_->GetMode() == BuildDemoSystem::Mode::Playback)
        /**
         * @brief Handles stop dmo playback for this part of NeoBuild.
         * @return The stop dmo playback value.
         */
        StopDmoPlayback();
    if (dmo_->GetMode() == BuildDemoSystem::Mode::Recording)
    {
        std::string error;
        if (!EndDmoRecording(&error))
            /**
             * @brief Handles stop for this part of NeoBuild.
             * @return The stop value.
             */
            dmo_->Stop();
    }
    /**
     * @brief Handles stop music for this part of NeoBuild.
     * @return The stop music value.
     */
    sounds_.StopMusic();
    if (sessionStarted_) ShutdownGameplaySystems();
    sessionStarted_ = false;
    pendingMenuOperation_ = PendingMenuOperation::None;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pendingMenuTarget_.clear();
    pendingMenuNeedsPresentation_ = false;
    pendingMenuResetGameFlow_ = false;
    pendingMenuCompleteRespawn_ = false;

    if (imports_ && imports_->world)
    {
        BuildWorld &world = *imports_->world;
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        world.sectors.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        world.walls.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        world.sprites.clear();
        /**
         * @brief Restores this object to its starting state.
         * @return The reset value.
         */
        parentalLockSystem_.Reset();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        world.mapName.clear();
        world.camera = {};
        world.camera.position = { 0.0, 0.0, 0.0 };
        world.camera.horizon = 100;
        world.camera.fieldOfView = 90.0;
        world.camera.sector = -1;
        world.parallaxTileBits = 0;
        if (imports_->view)
            /**
             * @brief Sets the camera to the value supplied by the caller.
             * @param camera Camera state to read or update.
             * @return The set camera value.
             */
            imports_->view->SetCamera(world.camera);
    }

    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    gameFlow_.Reset();
    /**
     * @brief Handles open main for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu_.OpenMain(false);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();
    std::string titleMusicError;
    if (!sounds_.PlayTitleMusic(&titleMusicError) && !titleMusicError.empty())
        std::cerr << "Duke3D: title music is unavailable: " << titleMusicError << '\n';
    if (imports_ && imports_->view)
        /**
         * @brief Sets the mouse capture to the value supplied by the caller.
         * @param false The false value used by this operation.
         * @return The set mouse capture value.
         */
        imports_->view->SetMouseCapture(false);
}

void Duke3DGame::PlayMenuSounds() noexcept
{
    if (!imports_) return;
    const std::uint32_t events = menu_.ConsumeEvents();

    const auto applyAlternatePalette = [this](std::size_t index)
    {
        if (!imports_->palette || !imports_->world) return;
        const auto *palette = imports_->palette->GetAlternatePalette(index);
        if (!palette) return;
        if (!introPaletteSaved_)
        {
            normalPalette_ = imports_->world->basePalette;
            introPaletteSaved_ = true;
        }
        imports_->palette->SetBasePalette(*palette);
    };

    if ((events & Duke3DMenuSystem::IntroDrealmsPalette) != 0)
        /**
         * @brief Handles apply alternate palette for this part of NeoBuild.
         * @return The apply alternate palette value.
         */
        applyAlternatePalette(3);
    if ((events & Duke3DMenuSystem::IntroTitlePalette) != 0)
        /**
         * @brief Handles apply alternate palette for this part of NeoBuild.
         * @return The apply alternate palette value.
         */
        applyAlternatePalette(2);
    if ((events & Duke3DMenuSystem::IntroRestorePalette) != 0 && introPaletteSaved_)
    {
        if (imports_->palette)
            /**
             * @brief Sets the base palette to the value supplied by the caller.
             * @param normalPalette_ The normal palette_ value used by this operation.
             * @return The set base palette value.
             */
            imports_->palette->SetBasePalette(normalPalette_);
        introPaletteSaved_ = false;
    }

    if ((events & Duke3DMenuSystem::MenuMoveSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("menu_move");
    if ((events & Duke3DMenuSystem::MenuConfirmSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("menu_confirm");
    if ((events & Duke3DMenuSystem::MenuBackSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("menu_back");
    if ((events & Duke3DMenuSystem::IntroExplosionFirstSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_bomb");
    if ((events & Duke3DMenuSystem::IntroExplosionSecondSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_bomb");
    if ((events & Duke3DMenuSystem::IntroExplosionFinalSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_bomb");
    if ((events & Duke3DMenuSystem::IntroFlyBySound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_flyby");
    if ((events & Duke3DMenuSystem::IntroFinishSound) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("intro_finish");
    if ((events & Duke3DMenuSystem::SkillVoiceEasy) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("skill_easy");
    if ((events & Duke3DMenuSystem::SkillVoiceMedium) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("skill_medium");
    if ((events & Duke3DMenuSystem::SkillVoiceHard) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("skill_hard");
    if ((events & Duke3DMenuSystem::SkillVoiceImpossible) != 0)
        /**
         * @brief Handles play for this part of NeoBuild.
         * @return The play value.
         */
        sounds_.Play("skill_impossible");
}

void Duke3DGame::Shutdown() noexcept
{
    if (!imports_) return;

    if (introPaletteSaved_ && imports_->palette)
        /**
         * @brief Sets the base palette to the value supplied by the caller.
         * @param normalPalette_ The normal palette_ value used by this operation.
         * @return The set base palette value.
         */
        imports_->palette->SetBasePalette(normalPalette_);
    introPaletteSaved_ = false;
    if (imports_->animations) imports_->animations->Stop();
    logoAnimationFrame_ = 0;
    logoAnimationActive_ = false;
    logoAnimationPlayed_ = false;

    /**
     * @brief Handles unregister console commands for this part of NeoBuild.
     * @return The unregister console commands value.
     */
    UnregisterConsoleCommands();
    if (dmo_->GetMode() == BuildDemoSystem::Mode::Recording)
    {
        std::string error;
        if (!EndDmoRecording(&error)) dmo_->Stop();
    /**
     * @brief Handles if for this part of NeoBuild.
     * @param dmoPlaybackActive_ The dmo playback active_ value used by this operation.
     * @return The if value.
     */
    } else if (dmoPlaybackActive_)
        /**
         * @brief Handles stop dmo playback for this part of NeoBuild.
         * @return The stop dmo playback value.
         */
        StopDmoPlayback();
    /**
     * @brief Handles shutdown gameplay systems for this part of NeoBuild.
     * @return The shutdown gameplay systems value.
     */
    ShutdownGameplaySystems();
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    parentalLockSystem_.Reset();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    episode_.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    sounds_.Shutdown();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pendingDmoName_.clear();
    pendingMenuOperation_ = PendingMenuOperation::None;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pendingMenuTarget_.clear();
    pendingMenuNeedsPresentation_ = false;
    pendingMenuResetGameFlow_ = false;
    pendingMenuCompleteRespawn_ = false;

    if (imports_->art) imports_->art->Clear();
    if (imports_->assets) imports_->assets->Clear();
    if (imports_->fileSystem) imports_->fileSystem->UnmountAll();
    if (imports_->world) imports_->world->Reset();

    dmo_ = nullptr;
    imports_ = nullptr;
    showAutomap_ = false;
    requestQuit_ = false;
    sessionStarted_ = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    menuMessage_.clear();
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    gameFlow_.Reset();
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    menu_.Close();
    initialized_ = false;
    observedKillCount_ = 0;
    observedPickupCount_ = 0;
}

void Duke3DGame::HandleInput(const BuildInputEvent &event)
{
    if (!imports_ || !initialized_) return;
    if (menu_.GetScreen() == Duke3DMenuSystem::Screen::Main)
        attractIdleSeconds_ = 0.0;
    if (logoAnimationActive_)
    {
        if ((event.type == BuildInputEventType::KeyDown && !event.repeat) ||
            event.type == BuildInputEventType::MouseButtonDown)
        {
            /**
             * @brief Handles skip for this part of NeoBuild.
             * @return The skip value.
             */
            imports_->animations->Skip();
            logoAnimationActive_ = false;
            /**
             * @brief Handles start title intro for this part of NeoBuild.
             * @return The start title intro value.
             */
            StartTitleIntro();
        }
        return;
    }
    if (dmo_->GetMode() == BuildDemoSystem::Mode::Playback)
    {
        if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
            event.key == BuildKey::F12)
        {
            /**
             * @brief Handles stop dmo playback for this part of NeoBuild.
             * @return The stop dmo playback value.
             */
            StopDmoPlayback();
            /**
             * @brief Handles open main menu for this part of NeoBuild.
             * @return The open main menu value.
             */
            OpenMainMenu();
        }
        return;
    }
    /**
     * @brief Processes input and updates the related state.
     * @param event Input event received from the host.
     * @return The process input value.
     */
    ProcessInput(event);
}

void Duke3DGame::ActivateNearTag()
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;

    const BuildCamera &camera = imports_->world->camera;
    const BuildNearTagResult tag = imports_->geometry->FindNearTag(
        camera.position, camera.sector, camera.angle, 1024.0, 0x07u);
    if (!tag.found) return;

    if (episode_.TryExit(tag.lotag, tag.hitag))
    {
        /**
         * @brief Sets the message to the value supplied by the caller.
         * @return The set message value.
         */
        scripts_.SetMessage("Level complete. Press Enter to continue.");
        return;
    }

    bool handled = scripts_.TriggerUse(tag.lotag, tag.hitag);
    if (!handled)
    {
        std::string message;
        handled = worldObjects_.ActivateByTag(tag.lotag, tag.hitag, &message);
        if (!message.empty()) scripts_.SetMessage(std::move(message));
    }
    if (!handled) worldSimulation_.ActivateByTag(tag.lotag, tag.hitag);
}

void Duke3DGame::ProcessInput(const BuildInputEvent &event)
{
    if (!imports_ || !initialized_) return;

    if (event.type == BuildInputEventType::FocusLost)
    {
        /**
         * @brief Clears input state and removes its previous state.
         * @return The clear input state value.
         */
        player_.ClearInputState();
        /**
         * @brief Clears fire input and removes its previous state.
         * @return The clear fire input value.
         */
        weapons_.ClearFireInput();
        /**
         * @brief Sets the mouse capture to the value supplied by the caller.
         * @param false The false value used by this operation.
         * @return The set mouse capture value.
         */
        imports_->view->SetMouseCapture(false);
        return;
    }

    // The main menu and pause menu use the same input path. The active screen
    // decides what Enter, Escape and the arrow keys do.
    if (menu_.IsOpen())
    {
        /**
         * @brief Sets the parental lock state to the value supplied by the caller.
         * @param parentalLock The parental lock value used by this operation.
         * @return The set parental lock state value.
         */
        menu_.SetParentalLockState(settings_.parentalLock,
                                   /**
                                    * @brief Handles empty for this part of NeoBuild.
                                    * @return The empty value.
                                    */
                                   !settings_.parentalPassword.empty());
        const Duke3DMenuSystem::Action action = menu_.HandleInput(event);
        /**
         * @brief Handles play menu sounds for this part of NeoBuild.
         * @return The play menu sounds value.
         */
        PlayMenuSounds();
        switch (action)
        {
        case Duke3DMenuSystem::Action::Resume:
            /**
             * @brief Handles close for this part of NeoBuild.
             * @return The close value.
             */
            menu_.Close();
            /**
             * @brief Handles resume for this part of NeoBuild.
             * @return The resume value.
             */
            gameFlow_.Resume();
            /**
             * @brief Handles resume music for this part of NeoBuild.
             * @return The resume music value.
             */
            sounds_.ResumeMusic();
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            menuMessage_.clear();
            /**
             * @brief Sets the mouse capture to the value supplied by the caller.
             * @param true The true value used by this operation.
             * @return The set mouse capture value.
             */
            imports_->view->SetMouseCapture(true);
            break;
        case Duke3DMenuSystem::Action::StartNewGame:
        {
            difficulty_ = menu_.GetSelectedDifficulty();
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().StartNewGame();
            /**
             * @brief Handles queue map start for this part of NeoBuild.
             * @param true The true value used by this operation.
             * @return The queue map start value.
             */
            QueueMapStart(menu_.GetSelectedEpisodeMap(), true);
            break;
        }
        case Duke3DMenuSystem::Action::ContinueGame:
        {
            /**
             * @brief Handles queue game load for this part of NeoBuild.
             * @param QuickSavePath The quick save path value used by this operation.
             * @return The queue game load value.
             */
            QueueGameLoad(QuickSavePath);
            break;
        }
        case Duke3DMenuSystem::Action::LoadSlot:
        {
            std::string savePath;
            if (!Duke3DSaveSlots::GetPath(menu_.GetSelectedSlot(), savePath))
            {
                menuMessage_ = "That save slot is not valid.";
                break;
            }
            /**
             * @brief Handles queue game load for this part of NeoBuild.
             * @param savePath The save path value used by this operation.
             * @return The queue game load value.
             */
            QueueGameLoad(savePath);
            break;
        }
        case Duke3DMenuSystem::Action::SaveSlot:
        {
            std::string savePath;
            std::string error;
            if (!sessionStarted_)
            {
                menuMessage_ = "Start a game before saving.";
                break;
            }
            if (!Duke3DSaveSlots::GetPath(menu_.GetSelectedSlot(), savePath))
            {
                menuMessage_ = "That save slot is not valid.";
                break;
            }
            menuMessage_ = SaveGame(savePath, &error)
                ? "Game saved to slot " + std::to_string(menu_.GetSelectedSlot()) + "."
                : "Save failed: " + error;
            break;
        }
        case Duke3DMenuSystem::Action::RestartLevel:
        {
            if (!sessionStarted_) break;
            const std::string currentMap = imports_->world->mapName;
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().PrepareRespawn();
            /**
             * @brief Handles queue map start for this part of NeoBuild.
             * @param currentMap The current map value used by this operation.
             * @param true The true value used by this operation.
             * @return The queue map start value.
             */
            QueueMapStart(currentMap, true);
            break;
        }
        case Duke3DMenuSystem::Action::ReturnToMainMenu:
            /**
             * @brief Handles open main menu for this part of NeoBuild.
             * @return The open main menu value.
             */
            OpenMainMenu();
            break;
        case Duke3DMenuSystem::Action::ToggleAlwaysRun:
            settings_.alwaysRun = !settings_.alwaysRun;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleInvertMouse:
            settings_.invertMouse = !settings_.invertMouse;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleDetail:
            settings_.detailHigh = !settings_.detailHigh;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleShadows:
            settings_.shadowsEnabled = !settings_.shadowsEnabled;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::CycleScreenTilting:
            settings_.screenTilting = static_cast<std::uint8_t>((settings_.screenTilting + 1u) % 3u);
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ScreenSizeDown:
            settings_.screenSize = static_cast<std::uint8_t>(
                std::max<int>(0, settings_.screenSize - 4));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ScreenSizeUp:
            settings_.screenSize = static_cast<std::uint8_t>(
                std::min<int>(64, settings_.screenSize + 4));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::BrightnessDown:
            settings_.brightness = static_cast<std::uint8_t>(
                std::max<int>(0, settings_.brightness - 8));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::BrightnessUp:
            settings_.brightness = static_cast<std::uint8_t>(
                std::min<int>(63, settings_.brightness + 8));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::SensitivityDown:
        case Duke3DMenuSystem::Action::SensitivityUp:
        {
            const int direction = action == Duke3DMenuSystem::Action::SensitivityDown ? -1 : 1;
            const double slider = std::clamp((settings_.mouseSensitivity - 0.1) / 9.9, 0.0, 1.0) * 63.0;
            const int position = std::clamp(static_cast<int>(std::lround(slider)) + direction * 4, 0, 63);
            settings_.mouseSensitivity = 0.1 + 9.9 * static_cast<double>(position) / 63.0;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        }
        case Duke3DMenuSystem::Action::ToggleSound:
            settings_.soundEnabled = !settings_.soundEnabled;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleMusic:
            settings_.musicEnabled = !settings_.musicEnabled;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::SoundVolumeDown:
            settings_.soundVolume = static_cast<std::uint8_t>(
                std::max<int>(0, settings_.soundVolume - 16));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::SoundVolumeUp:
            settings_.soundVolume = static_cast<std::uint8_t>(
                std::min<int>(255, settings_.soundVolume + 16));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::MusicVolumeDown:
            settings_.musicVolume = static_cast<std::uint8_t>(
                std::max<int>(0, settings_.musicVolume - 16));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::MusicVolumeUp:
            settings_.musicVolume = static_cast<std::uint8_t>(
                std::min<int>(255, settings_.musicVolume + 16));
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleDukeTalk:
            settings_.dukeTalkEnabled = !settings_.dukeTalkEnabled;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleAmbience:
            settings_.ambienceEnabled = !settings_.ambienceEnabled;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleReverseStereo:
            settings_.reverseStereo = !settings_.reverseStereo;
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::ToggleParentalLock:
            settings_.parentalLock = !settings_.parentalLock;
            /**
             * @brief Applies parental lock to world to the current object or world.
             * @return The apply parental lock to world value.
             */
            ApplyParentalLockToWorld();
            /**
             * @brief Saves menu settings to the supplied destination.
             * @return The save menu settings value.
             */
            SaveMenuSettings();
            break;
        case Duke3DMenuSystem::Action::SubmitParentalPassword:
        {
            const std::string password = menu_.GetPasswordInput();
            const bool hadPassword = !settings_.parentalPassword.empty();
            const Duke3DSettings::ParentalPasswordResult result =
                /**
                 * @brief Handles submit parental password for this part of NeoBuild.
                 * @param password The password value used by this operation.
                 * @return The submit parental password value.
                 */
                settings_.SubmitParentalPassword(password);
            if (result == Duke3DSettings::ParentalPasswordResult::Empty)
                menuMessage_ = "Enter a password first.";
            /**
             * @brief Handles if for this part of NeoBuild.
             * @param result The result value used by this operation.
             * @return The if value.
             */
            else if (result == Duke3DSettings::ParentalPasswordResult::Invalid)
                menuMessage_ = "Password must be 1-19 printable characters without spaces.";
            /**
             * @brief Handles if for this part of NeoBuild.
             * @param result The result value used by this operation.
             * @return The if value.
             */
            else if (result == Duke3DSettings::ParentalPasswordResult::Incorrect)
                menuMessage_ = "Incorrect password.";
            else
            {
                if (result == Duke3DSettings::ParentalPasswordResult::Unlocked)
                    /**
                     * @brief Applies parental lock to world to the current object or world.
                     * @return The apply parental lock to world value.
                     */
                    ApplyParentalLockToWorld();
                /**
                 * @brief Applies settings to the current object or world.
                 * @return The apply settings value.
                 */
                ApplySettings();
                std::string error;
                if (!settings_.Save(*imports_, &error))
                    menuMessage_ = "Could not save settings: " + error;
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @param result The result value used by this operation.
                 * @return The if value.
                 */
                else if (result == Duke3DSettings::ParentalPasswordResult::Unlocked)
                    menuMessage_ = "Adult Mode disabled.";
                else
                    menuMessage_ = hadPassword ? "Parental password changed." :
                        "Parental password saved.";
            }
            /**
             * @brief Handles finish password entry for this part of NeoBuild.
             * @return The finish password entry value.
             */
            menu_.FinishPasswordEntry();
            break;
        }
        case Duke3DMenuSystem::Action::ToggleRecording:
            if (!sessionStarted_)
            {
                settings_.recordingDemo = !settings_.recordingDemo;
                /**
                 * @brief Saves menu settings to the supplied destination.
                 * @return The save menu settings value.
                 */
                SaveMenuSettings();
                menuMessage_ = settings_.recordingDemo
                    ? "Original DMO recording will start when the next level loads."
                    : "DMO recording for the next level cancelled.";
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (dmo_->GetMode() == BuildDemoSystem::Mode::Recording &&
                       pendingDmoName_ == "menu_recording")
            {
                std::string error;
                if (EndDmoRecording(&error))
                {
                    /**
                     * @brief Saves menu settings to the supplied destination.
                     * @return The save menu settings value.
                     */
                    SaveMenuSettings();
                    menuMessage_ = "Original demo saved: Demos/menu_recording.DMO";
                } else
                    menuMessage_ = "Could not save DMO: " + error;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (dmo_->GetMode() == BuildDemoSystem::Mode::Idle)
            {
                std::string error;
                if (BeginDmoRecording("menu_recording", &error))
                {
                    settings_.recordingDemo = true;
                    /**
                     * @brief Saves menu settings to the supplied destination.
                     * @return The save menu settings value.
                     */
                    SaveMenuSettings();
                    menuMessage_ = "Original DMO recording enabled.";
                } else
                    menuMessage_ = "Could not start DMO recording: " + error;
            } else
                menuMessage_ = "Another demo operation is already active.";
            break;
        case Duke3DMenuSystem::Action::Quit:
            requestQuit_ = true;
            break;
        case Duke3DMenuSystem::Action::None:
        default:
            break;
        }
        return;
    }

    if (!sessionStarted_) return;

    if (episode_.GetStage() == Duke3DEpisodeSystem::Stage::Intermission)
    {
        if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
            (event.key == BuildKey::Enter || event.key == BuildKey::KeypadEnter))
        {
            if (episode_.Continue())
            {
                std::string nextMap;
                if (episode_.ConsumeTransition(nextMap))
                    /**
                     * @brief Handles queue map start for this part of NeoBuild.
                     * @param nextMap The next map value used by this operation.
                     * @return The queue map start value.
                     */
                    QueueMapStart(nextMap);
            } else
                /**
                 * @brief Sets the message to the value supplied by the caller.
                 * @return The set message value.
                 */
                scripts_.SetMessage("Episode complete.");
        }
        return;
    }

    if (episode_.GetStage() == Duke3DEpisodeSystem::Stage::Complete)
    {
        if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
            (event.key == BuildKey::Enter || event.key == BuildKey::KeypadEnter))
        {
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().StartNewGame();
            /**
             * @brief Handles queue map start for this part of NeoBuild.
             * @param startingMap_ The starting map_ value used by this operation.
             * @param true The true value used by this operation.
             * @return The queue map start value.
             */
            QueueMapStart(startingMap_, true);
        }
        return;
    }

    if (gameFlow_.GetState() == Duke3DGameFlow::State::GameOver)
    {
        if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
            (event.key == BuildKey::Enter || event.key == BuildKey::KeypadEnter))
        {
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().StartNewGame();
            /**
             * @brief Handles queue map start for this part of NeoBuild.
             * @param startingMap_ The starting map_ value used by this operation.
             * @param true The true value used by this operation.
             * @return The queue map start value.
             */
            QueueMapStart(startingMap_, true);
        }
        return;
    }

    if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
        (event.key == BuildKey::Escape || event.key == BuildKey::P))
    {
        if (gameFlow_.TogglePause())
        {
            /**
             * @brief Handles stop all sounds for this part of NeoBuild.
             * @return The stop all sounds value.
             */
            sounds_.StopAllSounds();
            /**
             * @brief Handles pause music for this part of NeoBuild.
             * @return The pause music value.
             */
            sounds_.PauseMusic();
            /**
             * @brief Handles open pause for this part of NeoBuild.
             * @return The open pause value.
             */
            menu_.OpenPause();
            /**
             * @brief Clears input state and removes its previous state.
             * @return The clear input state value.
             */
            player_.ClearInputState();
            /**
             * @brief Clears fire input and removes its previous state.
             * @return The clear fire input value.
             */
            weapons_.ClearFireInput();
            /**
             * @brief Sets the mouse capture to the value supplied by the caller.
             * @param false The false value used by this operation.
             * @return The set mouse capture value.
             */
            imports_->view->SetMouseCapture(false);
        }
        return;
    }

    if (gameFlow_.GetState() != Duke3DGameFlow::State::Playing) return;

    /**
     * @brief Handles the supplied input event.
     * @param event Input event received from the host.
     * @return The handle input value.
     */
    player_.HandleInput(event);
    /**
     * @brief Handles the supplied input event.
     * @param event Input event received from the host.
     * @return The handle input value.
     */
    weapons_.HandleInput(event);
    if (event.type == BuildInputEventType::KeyDown && !event.repeat)
    {
        if (event.key == BuildKey::Tab)
            showAutomap_ = !showAutomap_;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        else if (event.key == BuildKey::E)
            /**
             * @brief Handles activate near tag for this part of NeoBuild.
             * @return The activate near tag value.
             */
            ActivateNearTag();
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        else if (event.key == BuildKey::F5)
        {
            std::string error;
            if (SaveGame(QuickSavePath, &error)) scripts_.SetMessage("Game saved.");
            /**
             * @brief Sets the message to the value supplied by the caller.
             * @param error Receives a readable explanation if the operation fails.
             * @return The set message value.
             */
            else scripts_.SetMessage("Save failed: " + error);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        } else if (event.key == BuildKey::F9)
        {
            /**
             * @brief Handles queue game load for this part of NeoBuild.
             * @param QuickSavePath The quick save path value used by this operation.
             * @return The queue game load value.
             */
            QueueGameLoad(QuickSavePath);
        }
    }
}

void Duke3DGame::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !initialized_ || !sessionStarted_ || menu_.IsOpen()) return;
    // Relative mouse input is enabled only while the player is in the level.
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set mouse capture value.
     */
    imports_->view->SetMouseCapture(true);
    const bool wasPlayingDmo = dmo_->GetMode() == BuildDemoSystem::Mode::Playback;
    BuildDmoInput dmoInput;
    const bool hasDmoInput = wasPlayingDmo &&
        /**
         * @brief Handles advance playback time for this part of NeoBuild.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @param dmoInput The dmo input value used by this operation.
         * @return The advance playback time value.
         */
        dmo_->AdvancePlaybackTime(deltaSeconds, dmoInput);
    if (wasPlayingDmo && !hasDmoInput)
    {
        if (dmo_->GetMode() == BuildDemoSystem::Mode::Idle)
        {
            /**
             * @brief Handles stop dmo playback for this part of NeoBuild.
             * @return The stop dmo playback value.
             */
            StopDmoPlayback();
            /**
             * @brief Handles open main menu for this part of NeoBuild.
             * @return The open main menu value.
             */
            OpenMainMenu();
        }
        return;
    }

    if (episode_.GetStage() != Duke3DEpisodeSystem::Stage::Playing) return;

    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    gameFlow_.FixedUpdate(deltaSeconds, player_.GetState().GetHealth(),
                          /**
                           * @brief Returns the current state.
                           * @return The get state value.
                           */
                          player_.GetState().GetLives());
    if (gameFlow_.ConsumeRespawnRequest())
    {
        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().UseLife();
        const std::string currentMap = imports_->world->mapName;
        /**
         * @brief Handles queue map start for this part of NeoBuild.
         * @param currentMap The current map value used by this operation.
         * @param false The false value used by this operation.
         * @param true The true value used by this operation.
         * @return The queue map start value.
         */
        QueueMapStart(currentMap, false, true);
        return;
    }

    if (gameFlow_.GetState() == Duke3DGameFlow::State::GameOver)
    {
        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().SetLives(0);
        return;
    }
    if (gameFlow_.GetState() != Duke3DGameFlow::State::Playing ||
        /**
         * @brief Returns the current stage.
         * @return The get stage value.
         */
        episode_.GetStage() != Duke3DEpisodeSystem::Stage::Playing)
        return;

    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    episode_.FixedUpdate(deltaSeconds);
    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @return The fixed update value.
     */
    traversal_.FixedUpdate();

    const BuildCamera cameraBefore = imports_->world->camera;
    if (hasDmoInput)
    {
        /**
         * @brief Applies dmo input to the current object or world.
         * @param dmoInput The dmo input value used by this operation.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The apply dmo input value.
         */
        player_.ApplyDmoInput(dmoInput, deltaSeconds);

        const bool fireDown = (dmoInput.bits & (1u << 2)) != 0;
        if (fireDown != dmoFireHeld_)
        {
            BuildInputEvent fireEvent;
            fireEvent.type = fireDown ? BuildInputEventType::MouseButtonDown :
                BuildInputEventType::MouseButtonUp;
            fireEvent.mouseButton = 1;
            /**
             * @brief Handles the supplied input event.
             * @param fireEvent The fire event value used by this operation.
             * @return The handle input value.
             */
            weapons_.HandleInput(fireEvent);
            dmoFireHeld_ = fireDown;
        }

        const std::uint32_t newActions = dmoInput.bits & ~dmoPreviousActionBits_;
        const std::uint32_t weaponSelection = (dmoInput.bits >> 8) & 0x0fu;
        if (weaponSelection >= 1u &&
            weaponSelection <= static_cast<std::uint32_t>(Duke3DWeapon::Count) - 1u)
            /**
             * @brief Handles select dmo weapon for this part of NeoBuild.
             * @return The select dmo weapon value.
             */
            weapons_.SelectDmoWeapon(static_cast<Duke3DWeapon>(weaponSelection));
        if ((newActions & (1u << 12)) != 0)
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Steroids);
        if ((newActions & (1u << 15)) != 0)
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().UseInventoryItem(Duke3DInventoryItem::NightVision);
        if ((newActions & (1u << 16)) != 0)
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Medkit);
        if ((newActions & (1u << 18)) != 0)
        {
            imports_->world->camera.horizon = 100;
            imports_->world->camera.rollDegrees = 0.0;
            /**
             * @brief Sets the camera to the value supplied by the caller.
             * @param camera Camera state to read or update.
             * @return The set camera value.
             */
            imports_->view->SetCamera(imports_->world->camera);
        }
        if ((newActions & (1u << 19)) != 0)
            /**
             * @brief Handles toggle holster for this part of NeoBuild.
             * @return The toggle holster value.
             */
            weapons_.ToggleHolster();
        if ((newActions & (1u << 20)) != 0)
            /**
             * @brief Handles cycle inventory item for this part of NeoBuild.
             * @param true The true value used by this operation.
             * @return The cycle inventory item value.
             */
            player_.CycleInventoryItem(true);
        if ((newActions & (1u << 22)) != 0)
            /**
             * @brief Handles quick kick for this part of NeoBuild.
             * @return The quick kick value.
             */
            weapons_.QuickKick();
        if ((newActions & (1u << 25)) != 0)
            /**
             * @brief Returns the current mutable state.
             * @return The get mutable state value.
             */
            player_.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Jetpack);
        if ((newActions & (1u << 27)) != 0)
            /**
             * @brief Handles cycle inventory item for this part of NeoBuild.
             * @param false The false value used by this operation.
             * @return The cycle inventory item value.
             */
            player_.CycleInventoryItem(false);
        if ((newActions & (1u << 28)) != 0)
        {
            imports_->world->camera.angle =
                (imports_->world->camera.angle + 1024) & 2047;
            /**
             * @brief Sets the camera to the value supplied by the caller.
             * @param camera Camera state to read or update.
             * @return The set camera value.
             */
            imports_->view->SetCamera(imports_->world->camera);
        }
        if ((newActions & (1u << 29)) != 0)
            /**
             * @brief Handles activate near tag for this part of NeoBuild.
             * @return The activate near tag value.
             */
            ActivateNearTag();
        if ((newActions & (1u << 30)) != 0)
            /**
             * @brief Handles use selected inventory item for this part of NeoBuild.
             * @return The use selected inventory item value.
             */
            player_.UseSelectedInventoryItem();
        dmoPreviousActionBits_ = dmoInput.bits;
    } else
        /**
         * @brief Handles fixed update for this part of NeoBuild.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The fixed update value.
         */
        player_.FixedUpdate(deltaSeconds);

    if (dmo_->GetMode() == BuildDemoSystem::Mode::Recording)
    {
        const BuildCamera &cameraAfter = imports_->world->camera;
        const double step = std::clamp(deltaSeconds, 0.0, 0.1);
        if (step > 0.0)
        {
            constexpr double DmoTicsPerSecond = 26.0;
            std::int32_t angleDelta = cameraAfter.angle - cameraBefore.angle;
            if (angleDelta > 1023) angleDelta -= 2048;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            else if (angleDelta < -1024) angleDelta += 2048;

            BuildDmoInput sample;
            sample.angle = static_cast<std::int8_t>(std::clamp(
                static_cast<int>(std::lround(
                    static_cast<double>(angleDelta) / (step * DmoTicsPerSecond))),
                -127, 127));
            sample.horizon = static_cast<std::int8_t>(std::clamp(
                static_cast<int>(std::lround(
                    static_cast<double>(cameraAfter.horizon - cameraBefore.horizon) /
                    (step * DmoTicsPerSecond))), -127, 127));
            sample.forward = static_cast<std::int16_t>(std::clamp(
                static_cast<int>(std::lround(
                    (cameraAfter.position.x - cameraBefore.position.x) /
                    (step * DmoTicsPerSecond))),
                static_cast<int>(std::numeric_limits<std::int16_t>::min()),
                static_cast<int>(std::numeric_limits<std::int16_t>::max())));
            sample.sideways = static_cast<std::int16_t>(std::clamp(
                static_cast<int>(std::lround(
                    (cameraAfter.position.y - cameraBefore.position.y) /
                    (step * DmoTicsPerSecond))),
                static_cast<int>(std::numeric_limits<std::int16_t>::min()),
                static_cast<int>(std::numeric_limits<std::int16_t>::max())));
            sample.bits = player_.GetDmoActionBits(weapons_.IsFiring());
            if (!dmo_->RecordTimeStep(step, sample))
            {
                std::string error;
                if (!EndDmoRecording(&error)) dmo_->Stop();
                menuMessage_ = error.empty() ? "DMO recording reached its size limit." :
                    "DMO recording stopped: " + error;
            }
        }
    }

    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    weapons_.FixedUpdate(deltaSeconds);
    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param player_ The player_ value used by this operation.
     * @return The fixed update value.
     */
    actors_.FixedUpdate(deltaSeconds, player_);
    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param player_ The player_ value used by this operation.
     * @return The fixed update value.
     */
    pickups_.FixedUpdate(player_);

    const std::size_t killCount = actors_.GetKillCount();
    while (observedKillCount_ < killCount)
    {
        /**
         * @brief Handles trigger actor killed for this part of NeoBuild.
         * @return The trigger actor killed value.
         */
        scripts_.TriggerActorKilled();
        /**
         * @brief Handles add kill for this part of NeoBuild.
         * @return The add kill value.
         */
        episode_.AddKill();
        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().AddScore(100);
        ++observedKillCount_;
    }

    const std::size_t pickupCount = pickups_.GetCollectedCount();
    while (observedPickupCount_ < pickupCount)
    {
        /**
         * @brief Handles trigger pickup collected for this part of NeoBuild.
         * @return The trigger pickup collected value.
         */
        scripts_.TriggerPickupCollected();
        /**
         * @brief Handles add pickup for this part of NeoBuild.
         * @return The add pickup value.
         */
        episode_.AddPickup();
        /**
         * @brief Returns the current mutable state.
         * @return The get mutable state value.
         */
        player_.GetMutableState().AddScore(25);
        ++observedPickupCount_;
    }

    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    scripts_.FixedUpdate(deltaSeconds);
    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    interactions_.FixedUpdate(deltaSeconds);
    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    worldSimulation_.FixedUpdate(deltaSeconds);

    /**
     * @brief Handles fixed update for this part of NeoBuild.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The fixed update value.
     */
    mapEvents_.FixedUpdate(deltaSeconds);
    if (mapEvents_.GetShakeTicks() > 0)
    {
        /**
         * @brief Applies camera shake to the current object or world.
         * @param camera Camera state to read or update.
         * @return The apply camera shake value.
         */
        mapEvents_.ApplyCameraShake(imports_->world->camera);
        /**
         * @brief Sets the camera to the value supplied by the caller.
         * @param camera Camera state to read or update.
         * @return The set camera value.
         */
        imports_->view->SetCamera(imports_->world->camera);
    }

    if (dmoPlaybackActive_ && dmo_->GetMode() == BuildDemoSystem::Mode::Idle)
    {
        /**
         * @brief Handles stop dmo playback for this part of NeoBuild.
         * @return The stop dmo playback value.
         */
        StopDmoPlayback();
        /**
         * @brief Handles open main menu for this part of NeoBuild.
         * @return The open main menu value.
         */
        OpenMainMenu();
    }
}

void Duke3DGame::Update(double deltaSeconds)
{
    if (!imports_ || !initialized_) return;
    /**
     * @brief Updates owned voices using the elapsed time.
     * @return The update owned voices value.
     */
    sounds_.UpdateOwnedVoices();
    /**
     * @brief Updates logo animation using the elapsed time.
     * @return The update logo animation value.
     */
    UpdateLogoAnimation();
    /**
     * @brief Updates this object's state using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The update value.
     */
    menu_.Update(deltaSeconds);
    /**
     * @brief Handles play menu sounds for this part of NeoBuild.
     * @return The play menu sounds value.
     */
    PlayMenuSounds();
    /**
     * @brief Updates dmo attract using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The update dmo attract value.
     */
    UpdateDmoAttract(deltaSeconds);
    if (CompletePendingMenuOperation()) return;
    if (!sessionStarted_ || menu_.IsOpen() ||
        /**
         * @brief Returns the current state.
         * @return The get state value.
         */
        gameFlow_.GetState() != Duke3DGameFlow::State::Playing ||
        /**
         * @brief Returns the current stage.
         * @return The get stage value.
         */
        episode_.GetStage() != Duke3DEpisodeSystem::Stage::Playing)
        return;
    ++imports_->world->animationClock;
}

void Duke3DGame::Render(const BuildGameFrameContext &context)
{
    if (!imports_ || !initialized_ || !context.engine) return;
    if (requestQuit_)
    {
        /**
         * @brief Handles request quit for this part of NeoBuild.
         * @return The request quit value.
         */
        context.RequestQuit();
        requestQuit_ = false;
    }

    if (sessionStarted_)
        hud_.Render(*imports_, player_.GetState(), showAutomap_, scripts_.GetMessage(),
                    /**
                     * @brief Returns the current damage flash alpha.
                     * @return The get damage flash alpha value.
                     */
                    &weapons_, player_.GetDamageFlashAlpha(), player_.GetDamageFlashColor());

    if (menu_.IsOpen())
    {
        if (logoAnimationActive_)
            return; // BuildApplication presents active engine cinematics after game rendering.
        menu_.Render(*imports_->view, imports_->assets,
                     imports_->world->viewport.width,
                     imports_->world->viewport.height, settings_, menuMessage_);
        return;
    }

    if (!sessionStarted_) return;
    if (gameFlow_.GetState() == Duke3DGameFlow::State::Dying ||
        /**
         * @brief Returns the current state.
         * @return The get state value.
         */
        gameFlow_.GetState() == Duke3DGameFlow::State::GameOver)
    {
        const BuildViewport &viewport = imports_->world->viewport;
        const float centerX = static_cast<float>(viewport.width) * 0.5f;
        const float centerY = static_cast<float>(viewport.height) * 0.5f;
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports_->view->DrawText(centerX - 72.0f, centerY - 12.0f,
            /**
             * @brief Returns the current state.
             * @return The get state value.
             */
            gameFlow_.GetState() == Duke3DGameFlow::State::GameOver
                ? "GAME OVER" : "YOU ARE DEAD", 31, false);
        if (gameFlow_.GetState() == Duke3DGameFlow::State::GameOver)
            /**
             * @brief Draws text using the supplied position and size.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw text value.
             */
            imports_->view->DrawText(centerX - 105.0f, centerY + 18.0f,
                "PRESS ENTER TO RESTART", 31, false);
        return;
    }
    if (episode_.GetStage() == Duke3DEpisodeSystem::Stage::Intermission ||
        /**
         * @brief Returns the current stage.
         * @return The get stage value.
         */
        episode_.GetStage() == Duke3DEpisodeSystem::Stage::Complete)
    {
        const BuildViewport &viewport = imports_->world->viewport;
        const float centerX = static_cast<float>(viewport.width) * 0.5f;
        const float centerY = static_cast<float>(viewport.height) * 0.5f;
        const Duke3DEpisodeSystem::Level *level = episode_.GetCurrentLevel();
        const Duke3DEpisodeSystem::Stats &stats = episode_.GetStats();
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports_->view->DrawText(centerX - 72.0f, centerY - 54.0f,
            /**
             * @brief Returns the current stage.
             * @return The get stage value.
             */
            episode_.GetStage() == Duke3DEpisodeSystem::Stage::Complete
                ? "EPISODE COMPLETE" : "LEVEL COMPLETE", 31, false);
        if (level)
            /**
             * @brief Draws text using the supplied position and size.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw text value.
             */
            imports_->view->DrawText(centerX - 90.0f, centerY - 30.0f,
                level->title, 31, false);
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param centerY The center y value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports_->view->DrawText(centerX - 90.0f, centerY,
            "TIME " + std::to_string(static_cast<int>(stats.elapsedSeconds)) +
            "  KILLS " + std::to_string(stats.kills), 31, false);
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports_->view->DrawText(centerX - 90.0f, centerY + 22.0f,
            "ITEMS " + std::to_string(stats.pickups) +
            "  SECRETS " + std::to_string(stats.secrets), 31, false);
        if (level && level->parSeconds > 0)
            /**
             * @brief Draws text using the supplied position and size.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw text value.
             */
            imports_->view->DrawText(centerX - 90.0f, centerY + 42.0f,
                "PAR " + std::to_string(level->parSeconds) + " SECONDS", 31, false);
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports_->view->DrawText(centerX - 90.0f, centerY + 66.0f,
            /**
             * @brief Returns the current stage.
             * @return The get stage value.
             */
            episode_.GetStage() == Duke3DEpisodeSystem::Stage::Complete
                ? "ENTER TO START A NEW GAME" : "PRESS ENTER TO CONTINUE", 31, false);
    }
}

bool Duke3DGame::SaveGame(const std::string &path, std::string *error) const
{
    if (!imports_ || !initialized_ || !sessionStarted_)
    {
        if (error) *error = "there is no active game to save";
        return false;
    }
    return saveSystem_.Save(*imports_, player_.GetState(), actors_, interactions_,
                            pickups_, scripts_, worldSimulation_, worldObjects_, episode_, path, error);
}

bool Duke3DGame::LoadGame(const std::string &path, std::string *error)
{
    if (!imports_ || !initialized_ || !imports_->world)
    {
        if (error) *error = "game is not initialized";
        return false;
    }

    std::string savedMap;
    if (!saveSystem_.GetMapName(*imports_, path, savedMap, error))
        return false;

    const bool hadActiveSession = sessionStarted_;
    const std::string previousMap = hadActiveSession ? imports_->world->mapName : std::string{};
    std::string rollbackPath;
    if (hadActiveSession)
    {
        const auto uniqueValue = std::chrono::steady_clock::now().time_since_epoch().count();
        rollbackPath = "Saves/ROLLBACK_" + std::to_string(uniqueValue) + ".SAV";
        std::string backupError;
        if (!SaveGame(rollbackPath, &backupError))
        {
            if (error) *error = "could not protect the current game before loading: " + backupError;
            return false;
        }
    }

    const auto removeRollbackFile = [this, &rollbackPath]()
    {
        if (rollbackPath.empty() || !imports_ || !imports_->fileSystem) return;
        /**
         * @brief Handles delete file for this part of NeoBuild.
         * @param rollbackPath The rollback path value used by this operation.
         * @return The delete file value.
         */
        imports_->fileSystem->DeleteFile(rollbackPath);
    };

    const auto restorePreviousState = [this, hadActiveSession, &previousMap,
                                       &rollbackPath, &removeRollbackFile]() -> bool
    {
        requestQuit_ = false;
        bool restored = false;
        if (hadActiveSession)
        {
            if (StartMap(previousMap))
            {
                std::string restoreError;
                restored = saveSystem_.Load(*imports_, player_.GetMutableState(), actors_,
                    interactions_, pickups_, scripts_, worldSimulation_, worldObjects_,
                    episode_, rollbackPath, &restoreError);
                if (restored)
                {
                    /**
                     * @brief Handles reset transient state for this part of NeoBuild.
                     * @return The reset transient state value.
                     */
                    weapons_.ResetTransientState();
                    /**
                     * @brief Handles reset transient state for this part of NeoBuild.
                     * @return The reset transient state value.
                     */
                    actors_.ResetTransientState();
                    /**
                     * @brief Handles finish vehicle sequences for this part of NeoBuild.
                     * @return The finish vehicle sequences value.
                     */
                    mapEvents_.FinishVehicleSequences();
                    observedKillCount_ = actors_.GetKillCount();
                    observedPickupCount_ = pickups_.GetCollectedCount();
                    sessionStarted_ = true;
                }
            }
        } else
        {
            // A failed title-screen load must not leave the attempted map running.
            /**
             * @brief Handles shutdown gameplay systems for this part of NeoBuild.
             * @return The shutdown gameplay systems value.
             */
            ShutdownGameplaySystems();
            sessionStarted_ = false;
            /**
             * @brief Handles stop music for this part of NeoBuild.
             * @return The stop music value.
             */
            sounds_.StopMusic();
            BuildWorld &world = *imports_->world;
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            world.sectors.clear();
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            world.walls.clear();
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            world.sprites.clear();
            /**
             * @brief Restores this object to its starting state.
             * @return The reset value.
             */
            parentalLockSystem_.Reset();
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            world.mapName.clear();
            world.camera = {};
            world.camera.position = { 0.0, 0.0, 0.0 };
            world.camera.horizon = 100;
            world.camera.fieldOfView = 90.0;
            world.camera.sector = -1;
            world.parallaxTileBits = 0;
            if (imports_->view) imports_->view->SetCamera(world.camera);
            std::string ignored;
            /**
             * @brief Handles play title music for this part of NeoBuild.
             * @param ignored The ignored value used by this operation.
             * @return The play title music value.
             */
            sounds_.PlayTitleMusic(&ignored);
            restored = true;
        }

        if (!restored)
        {
            // Never leave a half-loaded map running when even the rollback fails.
            /**
             * @brief Handles open main menu for this part of NeoBuild.
             * @return The open main menu value.
             */
            OpenMainMenu();
        }
        requestQuit_ = false;
        /**
         * @brief Handles remove rollback file for this part of NeoBuild.
         * @return The remove rollback file value.
         */
        removeRollbackFile();
        return restored;
    };

    // The full save is validated only after its target map is available. Keep a
    // temporary snapshot so a bad save cannot replace or partially destroy the
    // game that was already running.
    if (!hadActiveSession || savedMap != imports_->world->mapName)
    {
        if (!StartMap(savedMap))
        {
            const std::string loadError = "could not load the map stored in the save: " + savedMap;
            const bool restored = restorePreviousState();
            if (error)
                *error = restored ? loadError :
                    loadError + "; the previous game could not be restored";
            return false;
        }
    }

    if (!saveSystem_.Load(*imports_, player_.GetMutableState(), actors_,
                          interactions_, pickups_, scripts_, worldSimulation_,
                          worldObjects_, episode_, path, error))
    {
        const std::string loadError = error ? *error : "save data is invalid";
        const bool restored = restorePreviousState();
        if (error)
            *error = restored ? loadError :
                loadError + "; the previous game could not be restored";
        return false;
    }

    /**
     * @brief Handles reset transient state for this part of NeoBuild.
     * @return The reset transient state value.
     */
    weapons_.ResetTransientState();
    /**
     * @brief Handles reset transient state for this part of NeoBuild.
     * @return The reset transient state value.
     */
    actors_.ResetTransientState();
    /**
     * @brief Handles finish vehicle sequences for this part of NeoBuild.
     * @return The finish vehicle sequences value.
     */
    mapEvents_.FinishVehicleSequences();
    observedKillCount_ = actors_.GetKillCount();
    observedPickupCount_ = pickups_.GetCollectedCount();
    sessionStarted_ = true;
    /**
     * @brief Handles remove rollback file for this part of NeoBuild.
     * @return The remove rollback file value.
     */
    removeRollbackFile();
    return true;
}

void Duke3DGame::OnResize(std::uint32_t width, std::uint32_t height)
{
    (void)width;
    (void)height;
}

/**
 * @brief Creates a new duke3 d game and returns it to the caller.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static BuildGame *CreateDuke3DGame()
{
    return new Duke3DGame();
}

/**
 * @brief Handles destroy duke3 d game for this part of NeoBuild.
 * @param game The game value used by this operation.
 */
static void DestroyDuke3DGame(BuildGame *game)
{
    delete game;
}

static const BuildGameExports Duke3DGameExports = {
    BuildGameApiVersion,
    sizeof(BuildGameExports),
    "Duke3D",
    Duke3DGameVersion,
    &CreateDuke3DGame,
    &DestroyDuke3DGame
};

BUILD_GAME_ENTRY_POINT
{
    if (engineApiVersion != BuildGameApiVersion) return nullptr;
    return &Duke3DGameExports;
}
