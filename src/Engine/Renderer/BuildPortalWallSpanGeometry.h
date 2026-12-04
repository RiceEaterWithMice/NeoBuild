/**
 * @file BuildPortalWallSpanGeometry.h
 * @brief Builds the visible wall spans left around a portal opening.
 */
#pragma once

#include "../Core/BuildWorld.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

/**
 * @brief Stores the projected wall span and open vertical range left after clipping a portal.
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
 * @brief Calculates the wall spans visible beside a portal opening from the camera position.
 */

class BuildPortalWallSpanGeometry final
{
public:
    /**
     * @brief Calculates the wall spans that remain visible around a portal from the supplied wall and camera.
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
     * @brief Checks which side of the wall contains the camera.
     * @param wall Wall being checked or updated.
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
