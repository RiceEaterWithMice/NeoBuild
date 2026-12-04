/**
 * @file KenBuildTiles.h
 * @brief Lists the tile numbers used by the KenBuild module.
 */
#pragma once

#include <cstdint>

// KenBuild's authored ART tile identities, taken from the game's names.h.
// These are game content identifiers, not engine-reserved tile values.
/**
 * @brief Stores the ken build tiles data used by this part of NeoBuild.
 */
struct KenBuildTiles final
{
    static constexpr std::uint16_t Switch1On = 15;
    static constexpr std::uint16_t Slime = 34;
    static constexpr std::uint16_t KenPicture = 48;
    static constexpr std::uint16_t Coin = 76;
    static constexpr std::uint16_t CoinStack = 77;
    static constexpr std::uint16_t GiftBox = 78;
    static constexpr std::uint16_t Diamonds = 79;
    static constexpr std::uint16_t StatusBar = 87;
    static constexpr std::uint16_t WaterFountain = 90;
    static constexpr std::uint16_t UseWaterFountain = 91;
    static constexpr std::uint16_t Bullet = 98;
    static constexpr std::uint16_t Launcher = 171;
    static constexpr std::uint16_t GrabCannon = 168;
    static constexpr std::uint16_t Airplane = 148;
    static constexpr std::uint16_t Bomb = 100;
    static constexpr std::uint16_t Cannon = 101;
    static constexpr std::uint16_t Explosion = 105;
    static constexpr std::uint16_t BrownMonster = 110;
    static constexpr std::uint16_t Skeleton = 113;
    static constexpr std::uint16_t Al = 114;
    static constexpr std::uint16_t EvilAl = 115;
    static constexpr std::uint16_t Player = 120;
    static constexpr std::uint16_t Switch3Off = 146;
    static constexpr std::uint16_t Switch3On = 147;
    static constexpr std::uint16_t Switch2On = 66;
    static constexpr std::uint16_t Switch2Off = 69;
    static constexpr std::uint16_t Mirror = 165;
    static constexpr std::uint16_t FloorMirror = 166;
};

/**
 * @brief Stores the ken build player status data used by this part of NeoBuild.
 */
struct KenBuildPlayerStatus final
{
    static constexpr std::int16_t Player = 8;
    static constexpr std::int16_t ActiveMonster = 10;
};

/**
 * @brief Stores the ken build sector tags data used by this part of NeoBuild.
 */
struct KenBuildSectorTags final
{
    static constexpr std::int16_t Slime = 4;
    static constexpr std::int16_t Door = 6;
    static constexpr std::int16_t FloorDoor = 7;
    static constexpr std::int16_t CeilingAndFloorDoor = 8;
    static constexpr std::int16_t OneShotTrigger = 1;
    static constexpr std::int16_t RepeatableTrigger = 2;
};

/**
 * @brief Stores the ken build wall tags data used by this part of NeoBuild.
 */
struct KenBuildWallTags final
{
    static constexpr std::int16_t Switch = 2;
    static constexpr std::int16_t WaterFountain = 7;
};
