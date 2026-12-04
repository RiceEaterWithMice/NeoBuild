/**
 * @file Duke3DParentalLockSystem.h
 * @brief Checks the parental lock setting before restricted content is shown.
 */
#pragma once

#include <Core/BuildWorld.h>

#include <cstdint>
#include <vector>

/**
 * @brief Checks the parental lock setting before restricted content is shown.
 */
class Duke3DParentalLockSystem final
{
public:
    /**
     * @brief Handles apply for this object.
     * @param world Map and world data used by this operation.
     * @param locked The locked value used by this operation.
     */
    void Apply(BuildWorld &world, bool locked) noexcept;
    /**
     * @brief Restores this object to its starting state.
     */
    void Reset() noexcept;

private:
    std::vector<std::int16_t> originalWallTextures_;
};
