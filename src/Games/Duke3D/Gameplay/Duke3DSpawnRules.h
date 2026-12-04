/**
 * @file Duke3DSpawnRules.h
 * @brief Chooses how actors and game objects are spawned in the map.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>

// Decides which map sprites exist in a single-player session. Duke3D maps are
// authored for every mode, so a sprite can mean "multiplayer only" (palette
// marks), "starting points for other players" or "higher skill only" (lotag).
// The rules below were derived from the shipped maps and observed behavior,
// not from game source.
namespace Duke3DSpawnRules
{
constexpr std::uint16_t HiddenFlag = 0x8000u;
constexpr std::uint16_t BlockingFlags = 0x0101u;
constexpr std::int16_t PlayerStartTile = 1405;

// Items and weapons that use a non-zero palette to mean "multiplayer only".
// Keycards are left out on purpose: their palette selects the card color.
inline bool IsPaletteGatedPickup(std::int16_t tile) noexcept
{
    switch (tile)
    {
    case 21: case 22: case 23: case 25: case 26: case 27: case 28:
    case 40: case 41: case 44: case 46: case 47: case 48: case 49:
    case 51: case 52: case 53: case 54: case 55: case 56: case 57:
    case 59: case 61: case 100: case 1348:
        return true;
    default:
        return false;
    }
}

// Sound-effect and respawn markers with palette 1 are used by multiplayer only.
inline bool IsMultiplayerOnlyMarker(const BuildSprite &sprite) noexcept
{
    return (sprite.texture == 5 || sprite.texture == 9) && sprite.palette == 1;
}

inline bool IsExcludedFromSinglePlayer(const BuildSprite &sprite) noexcept
{
    if (sprite.texture == PlayerStartTile) return true;
    if (IsMultiplayerOnlyMarker(sprite)) return true;
    return sprite.palette != 0 && IsPaletteGatedPickup(sprite.texture);
}

// A removed sprite stays in the map so sprite indices remain stable, but it is
// invisible, cannot be hit and cannot block movement.
inline void Remove(BuildSprite &sprite) noexcept
{
    sprite.flags = static_cast<std::uint16_t>(
        (sprite.flags & ~BlockingFlags) | HiddenFlag);
    sprite.xRepeat = 0;
    sprite.yRepeat = 0;
}

// Enemies authored for a harder skill carry that skill number in their lotag.
inline bool IsAboveSkill(const BuildSprite &sprite, std::uint8_t skill) noexcept
{
    return sprite.lotag > static_cast<std::int16_t>(skill);
}
}
