/**
 * @file Duke3DParentalLockSystem.cpp
 * @brief Applies the parental-lock restrictions to map content before the player can use it.
 */
#include "Duke3DParentalLockSystem.h"

#include <algorithm>

void Duke3DParentalLockSystem::Apply(BuildWorld &world, bool locked) noexcept
{
    constexpr std::int16_t FemalePictureOne = 1280;
    constexpr std::int16_t FemalePictureTwo = 1289;
    constexpr std::int16_t FemalePictureThree = 1298;
    constexpr std::int16_t BlankScreen = 1293;
    constexpr std::int16_t BrokenScreen = 268;

    auto &walls = world.walls;
    if (locked)
    {
        if (originalWallTextures_.size() != walls.size())

            originalWallTextures_.assign(walls.size(), -1);
        for (std::size_t index = 0; index < walls.size(); ++index)
        {
            BuildWall &wall = walls[index];
            if (wall.texture != FemalePictureOne &&
                wall.texture != FemalePictureTwo &&
                wall.texture != FemalePictureThree)
                continue;
            if (originalWallTextures_[index] < 0)
                originalWallTextures_[index] = wall.texture;
            wall.texture = wall.texture == FemalePictureOne ? BlankScreen : BrokenScreen;
        }
        return;
    }

    const std::size_t restoreCount = std::min(walls.size(), originalWallTextures_.size());
    for (std::size_t index = 0; index < restoreCount; ++index)
    {
        if (originalWallTextures_[index] >= 0)
            walls[index].texture = originalWallTextures_[index];
    }

    originalWallTextures_.clear();
}

void Duke3DParentalLockSystem::Reset() noexcept
{

    originalWallTextures_.clear();
}
