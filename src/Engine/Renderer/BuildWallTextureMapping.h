/**
 * @file BuildWallTextureMapping.h
 * @brief Calculates texture coordinates for map walls.
 */
#pragma once

#include "../Core/BuildWorld.h"

/**
 * @brief Stores the build wall texture coordinates data used by this part of NeoBuild.
 */
struct BuildWallTextureCoordinates
{
    double u0 = 0.0;
    double u1 = 0.0;
    double vTop1 = 0.0;
    double vTop2 = 0.0;
    double vBottom1 = 0.0;
    double vBottom2 = 0.0;
};

/**
 * @brief Calculates texture coordinates for map walls.
 */
class BuildWallTextureMapping final
{
public:
    /**
     * @brief Handles map for this object.
     * @param wall The wall value used by this operation.
     * @param top1 The top1 value used by this operation.
     * @param top2 The top2 value used by this operation.
     * @param bottom1 The bottom1 value used by this operation.
     * @param bottom2 The bottom2 value used by this operation.
     * @param referenceTop1 The reference top1 value used by this operation.
     * @param referenceTop2 The reference top2 value used by this operation.
     * @param referenceBottom1 The reference bottom1 value used by this operation.
     * @param referenceBottom2 The reference bottom2 value used by this operation.
     * @param tileWidth The tile width value used by this operation.
     * @param tileHeight The tile height value used by this operation.
     * @return The map value.
     */
    static BuildWallTextureCoordinates Map(
        const BuildWall &wall,
        double top1, double top2, double bottom1, double bottom2,
        double referenceTop1, double referenceTop2,
        double referenceBottom1, double referenceBottom2,
        double tileWidth, double tileHeight) noexcept
    {
        BuildWallTextureCoordinates coordinates;
        if (wall.xRepeat == 0 || wall.yRepeat == 0 ||
            tileWidth <= 0.0 || tileHeight <= 0.0)
            return coordinates;

        const double xRepeat = static_cast<double>(wall.xRepeat);
        const double yRepeat = static_cast<double>(wall.yRepeat);
        const double uPan = static_cast<double>(wall.xPan) / tileWidth;
        const double vPan = static_cast<double>(wall.yPan) / 256.0;
        const double uSpan = xRepeat * 8.0 / tileWidth;
        const double vScale = yRepeat / (2048.0 * tileHeight);
        const bool alignOnBottom = (wall.flags & 4u) != 0;
        const bool flipX = (wall.flags & 8u) != 0;
        const bool flipY = (wall.flags & 256u) != 0;

        coordinates.u0 = flipX ? uPan + uSpan : uPan;
        coordinates.u1 = flipX ? uPan : uPan + uSpan;

        const double anchor1 = alignOnBottom ? referenceBottom1 : referenceTop1;
        const double anchor2 = alignOnBottom ? referenceBottom2 : referenceTop2;
        const double direction = flipY ? -1.0 : 1.0;
        coordinates.vTop1 = (vPan + (top1 - anchor1) * vScale) * direction;
        coordinates.vTop2 = (vPan + (top2 - anchor2) * vScale) * direction;
        coordinates.vBottom1 = (vPan + (bottom1 - anchor1) * vScale) * direction;
        coordinates.vBottom2 = (vPan + (bottom2 - anchor2) * vScale) * direction;
        return coordinates;
    }
};
