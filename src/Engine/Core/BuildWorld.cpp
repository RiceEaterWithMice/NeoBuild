/**
 * @file BuildWorld.cpp
 * @brief Creates, resets and validates the shared BUILD map, camera, palette and resource state.
 */
#include "BuildWorld.h"

void BuildWorld::Reset()
{

    sectors.clear();

    walls.clear();

    sprites.clear();

    tiles.clear();

    artTiles.clear();

    shadeLookup.clear();
    paletteShadeCount = 0;
    shadeLookupValid = false;
    brightnessLevel = 15;
    detailHigh = true;
    shadowsEnabled = true;
    screenSize = 64;

    basePalette.fill(0);
    basePaletteValid = false;

    sineTable.fill(0);

    parallaxTileOffsets.fill(0);
    parallaxTileBits = 0;
    parallaxYScale = 65536;
    parallaxYOffset = 0;

    brightnessTable.fill(0);

    radarAngles.fill(0);

    textFont.fill(0);

    smallTextFont.fill(0);

    translucencyTable.fill(0);
    mapVersion = 7;
    artVersion = 1;
    artDataSize = 0;
    animationClock = 0;
    resourceRevision = 1;

    palette.fill(0);
    for (auto &lookup : paletteLookup)

        lookup.fill(0);
    for (auto &lookup : paletteLookupBase)

        lookup.fill(0);

    paletteLookupValid.fill(false);

    alternatePalettes.clear();
    camera = {};
    // The viewport belongs to the host window, not to the loaded map, so it survives Reset().

    automapWallVisibility.clear();

    automapSpriteVisibility.clear();

    mapName.clear();
    frameNumber = 0;
    tickNumber = 0;
}

bool BuildWorld::IsValid() const noexcept
{
    for (const BuildSector &sector : sectors)
    {
        if (sector.firstWall > walls.size()) return false;
        if (sector.wallCount > walls.size() - sector.firstWall) return false;
    }

    for (const BuildWall &wall : walls)
        if (wall.point2 >= walls.size()) return false;

    for (const BuildSprite &sprite : sprites)
        if (sprite.sector < -1 || sprite.sector >= static_cast<std::int32_t>(sectors.size())) return false;

    return true;
}
