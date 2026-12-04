/**
 * @file BuildPortalWallSpanGeometry.h
 * @brief Builds the wall spans used when drawing portal openings.
 */
#pragma once

#include "../Core/BuildWorld.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

/**
 * @brief Stores the build portal wall span data used by this part of NeoBuild.
 */
struct BuildPortalWallSpan
{
    bool visible = false;
    double top1 = 0.0;
    double top2 = 0.0;
    double bottom1 = 0.0;
    double bottom2 = 0.0;
};

/**
 * @brief Builds the wall spans used when drawing portal openings.
 */
class BuildPortalWallSpanGeometry final
{
public:
    /**
     * @brief Handles create for this object.
     * @param current1 The current1 value used by this operation.
     * @param current2 The current2 value used by this operation.
     * @param neighbor1 The neighbor1 value used by this operation.
     * @param neighbor2 The neighbor2 value used by this operation.
     * @return The create value.
     */
    static BuildPortalWallSpan Create(
        double current1, double current2,
        double neighbor1, double neighbor2) noexcept
    {
        BuildPortalWallSpan span;
        span.visible = std::abs(current1 - neighbor1) > 1.0e-8 ||
            std::abs(current2 - neighbor2) > 1.0e-8;
        span.top1 = std::min(current1, neighbor1);
        span.top2 = std::min(current2, neighbor2);
        span.bottom1 = std::max(current1, neighbor1);
        span.bottom2 = std::max(current2, neighbor2);
        return span;
    }

    /**
     * @brief Checks whether camera on wall side is true.
     * @param wall Wall being checked or updated.
     * @param endWall The end wall value used by this operation.
     * @param cameraX The camera x value used by this operation.
     * @param cameraY The camera y value used by this operation.
     * @param wallIndex The wall index value used by this operation.
     * @param pairedWallIndex The paired wall index value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    static bool IsCameraOnWallSide(
        const BuildWall &wall, const BuildWall &endWall,
        double cameraX, double cameraY,
        std::size_t wallIndex, std::size_t pairedWallIndex) noexcept
    {
        const double dx = static_cast<double>(endWall.x) - wall.x;
        const double dy = static_cast<double>(endWall.y) - wall.y;
        const double side = dx * (cameraY - wall.y) - dy * (cameraX - wall.x);
        if (std::abs(side) <= 1.0e-8)
            return wallIndex < pairedWallIndex;
        return side > 0.0;
    }
};
