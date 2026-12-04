/**
 * @file BuildWorld.h
 * @brief Defines the shared map, palette, asset metadata, camera and viewport state.
 */
#pragma once

#include "BuildExport.h"

#include "BuildTypes.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Owns the current BUILD map and the palette, resource, camera and viewport data shared by engine systems.
 */

class BUILD_ENGINE_API BuildWorld final
{
public:
    /**
     * @brief Clears the map and restores the shared world data to its initial state.
     */

    void Reset();
    /**
     * @brief Checks that the world has consistent map data and a usable camera sector.
     * @return true when the condition is met; otherwise false.
     */

    bool IsValid() const noexcept;

    std::vector<BuildSector> sectors;
    std::vector<BuildWall> walls;
    std::vector<BuildSprite> sprites;
    std::vector<BuildTile> tiles;
    std::vector<BuildArtTileInfo> artTiles;

    std::array<std::int16_t, 2048> sineTable{};
    std::array<std::int16_t, 256> parallaxTileOffsets{};
    std::uint8_t parallaxTileBits = 0;
    std::int32_t parallaxYScale = 65536;
    std::int32_t parallaxYOffset = 0;
    std::array<std::uint8_t, 16 * 64> brightnessTable{};
    std::array<std::uint8_t, 1280> radarAngles{};
    std::array<std::uint8_t, 1024> textFont{};
    std::array<std::uint8_t, 1024> smallTextFont{};
    std::array<std::uint8_t, 65536> translucencyTable{};
    std::vector<std::uint8_t> shadeLookup;
    std::uint16_t paletteShadeCount = 0;
    bool shadeLookupValid = false;
    std::uint8_t brightnessLevel = 15;
    bool detailHigh = true;
    bool shadowsEnabled = true;
    std::uint8_t screenSize = 64;
    std::array<std::uint8_t, 768> basePalette{};
    bool basePaletteValid = false;
    std::int32_t mapVersion = 7;
    std::int32_t artVersion = 1;
    std::uint64_t artDataSize = 0;
    std::uint64_t animationClock = 0;
    std::uint64_t resourceRevision = 1;

    std::array<std::uint8_t, 768> palette{};
    std::array<std::array<std::uint8_t, 768>, BuildMaxPalettes> paletteLookup{};
    std::array<std::array<std::uint8_t, 768>, BuildMaxPalettes> paletteLookupBase{};
    std::array<bool, BuildMaxPalettes> paletteLookupValid{};
    std::vector<std::array<std::uint8_t, 768>> alternatePalettes;

    BuildCamera camera;
    BuildViewport viewport;
    std::vector<std::uint8_t> automapWallVisibility;
    std::vector<std::uint8_t> automapSpriteVisibility;

    std::string mapName;
    std::uint64_t frameNumber = 0;
    std::uint64_t tickNumber = 0;
};
