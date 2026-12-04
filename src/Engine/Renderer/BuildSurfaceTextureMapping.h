#pragma once

#include <Core/BuildWorld.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

struct BuildSurfaceTextureCoordinate
{
    double u = 0.0;
    double v = 0.0;
};

// Converts BUILD sector surface settings into the texture coordinates used by
// the renderer. The flags affect texture orientation, not the sector geometry.
class BuildSurfaceTextureMapping final
{
public:
    static BuildSurfaceTextureCoordinate Map(
        const BuildWorld &world, const BuildSector &sector, bool ceiling,
        double worldX, double worldY, double textureWidth, double textureHeight) noexcept
    {
        const std::uint16_t originalFlags = ceiling ? sector.ceilingFlags : sector.floorFlags;
        std::uint16_t flags = originalFlags;
        const std::int16_t slope = ceiling ? sector.ceilingSlope : sector.floorSlope;
        const std::uint8_t xPanning = ceiling ? sector.ceilingXPan : sector.floorXPan;
        const std::uint8_t yPanning = ceiling ? sector.ceilingYPan : sector.floorYPan;
        double u = worldX;
        double v = worldY;
        bool relativeAligned = false;

        if ((flags & 64u) != 0 && sector.firstWall < world.walls.size())
        {
            const BuildWall &firstWall = world.walls[sector.firstWall];
            if (firstWall.point2 < world.walls.size())
            {
                const BuildWall &secondWall = world.walls[firstWall.point2];
                const double dx = static_cast<double>(secondWall.x) - firstWall.x;
                const double dy = static_cast<double>(secondWall.y) - firstWall.y;
                const double length = std::hypot(dx, dy);
                if (length > 1.0e-9)
                {
                    const double axisX = dx / length;
                    const double axisY = dy / length;
                    const double relativeX = worldX - firstWall.x;
                    const double relativeY = worldY - firstWall.y;
                    u = relativeX * axisX + relativeY * axisY;
                    v = relativeY * axisX - relativeX * axisY;
                    flags ^= (originalFlags & 4u) != 0 ? 16u : 32u;
                    relativeAligned = true;
                }
            }
        }

        if ((flags & 4u) != 0)
            std::swap(u, v);
        if ((flags & 16u) != 0)
            u = -u;
        if ((flags & 32u) != 0)
            v = -v;
        if (relativeAligned && (originalFlags & 2u) != 0)
        {
            const double slopeFactor = static_cast<double>(slope) / 4096.0;
            const double alignedScale = std::sqrt(slopeFactor * slopeFactor + 1.0);
            if ((originalFlags & 4u) != 0)
                u *= alignedScale;
            else
                v *= alignedScale;
        }

        double panU = static_cast<double>(xPanning) / 256.0;
        double panV = static_cast<double>(yPanning) / 256.0;
        if ((originalFlags & (2u | 64u)) == (2u | 64u))
        {
            const double slopeFactor = static_cast<double>(slope) / 4096.0;
            const double alignmentFactor =
                1.0 / std::sqrt(slopeFactor * slopeFactor + 1.0);
            if ((originalFlags & 4u) != 0)
                panU *= alignmentFactor;
            else
                panV *= alignmentFactor;
        }

        const double textureScale = (originalFlags & 8u) != 0 ? 8.0 : 16.0;
        textureWidth = std::max(1.0, textureWidth);
        textureHeight = std::max(1.0, textureHeight);
        return {
            u / (textureScale * textureWidth) + panU,
            v / (textureScale * textureHeight) + panV
        };
    }
};
