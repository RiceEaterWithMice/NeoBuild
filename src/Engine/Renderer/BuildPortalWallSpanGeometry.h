#pragma once

#include "../Core/BuildWorld.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

struct BuildPortalWallSpan
{
    bool visible = false;
    double top1 = 0.0;
    double top2 = 0.0;
    double bottom1 = 0.0;
    double bottom2 = 0.0;
};

// A portion of a portal wall between two fractions of its length. The span
// heights are those at the portion's own ends.
struct BuildPortalWallSpanPiece
{
    double start = 0.0;
    double end = 1.0;
    BuildPortalWallSpan span;
};

class BuildPortalWallSpanGeometry final
{
public:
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

    // Builds the span as one or two pieces. When a sloped plane crosses the
    // neighboring plane along the wall, taking min and max per end would twist
    // the quad so its edges stop following either surface and leave visible
    // gaps. Splitting at the crossing keeps every quad edge on a real edge.
    static std::size_t CreatePieces(
        double current1, double current2,
        double neighbor1, double neighbor2,
        BuildPortalWallSpanPiece (&pieces)[2]) noexcept
    {
        const double difference1 = current1 - neighbor1;
        const double difference2 = current2 - neighbor2;
        constexpr double epsilon = 1.0e-8;
        const bool crosses = (difference1 > epsilon && difference2 < -epsilon) ||
            (difference1 < -epsilon && difference2 > epsilon);
        if (!crosses)
        {
            pieces[0] = { 0.0, 1.0, Create(current1, current2, neighbor1, neighbor2) };
            return 1;
        }

        const double crossing = difference1 / (difference1 - difference2);
        const double height = current1 + (current2 - current1) * crossing;
        pieces[0] = { 0.0, crossing, Create(current1, height, neighbor1, height) };
        pieces[1] = { crossing, 1.0, Create(height, current2, height, neighbor2) };
        return 2;
    }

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
