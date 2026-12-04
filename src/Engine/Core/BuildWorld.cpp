/**
 * @file BuildWorld.cpp
 * @brief Stores the map and the shared state used to draw and update it.
 */
#include "BuildWorld.h"

void BuildWorld::Reset()
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    sectors.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    walls.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    sprites.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    tiles.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    artTiles.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    shadeLookup.clear();
    paletteShadeCount = 0;
    shadeLookupValid = false;
    brightnessLevel = 15;
    detailHigh = true;
    shadowsEnabled = true;
    screenSize = 64;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    basePalette.fill(0);
    basePaletteValid = false;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    sineTable.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    parallaxTileOffsets.fill(0);
    parallaxTileBits = 0;
    parallaxYScale = 65536;
    parallaxYOffset = 0;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    brightnessTable.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    radarAngles.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    textFont.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    smallTextFont.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    translucencyTable.fill(0);
    mapVersion = 7;
    artVersion = 1;
    artDataSize = 0;
    animationClock = 0;
    resourceRevision = 1;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    palette.fill(0);
    for (auto &lookup : paletteLookup)
        /**
         * @brief Handles fill for this part of NeoBuild.
         * @return The fill value.
         */
        lookup.fill(0);
    for (auto &lookup : paletteLookupBase)
        /**
         * @brief Handles fill for this part of NeoBuild.
         * @return The fill value.
         */
        lookup.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    paletteLookupValid.fill(false);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    alternatePalettes.clear();
    camera = {};
    // The viewport belongs to the host window, not to the loaded map, so it survives Reset().
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    automapWallVisibility.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    automapSpriteVisibility.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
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
