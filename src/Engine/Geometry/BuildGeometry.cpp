/**
 * @file BuildGeometry.cpp
 * @brief Builds map geometry and provides movement and collision queries.
 */
#include "BuildGeometry.h"
#include "../Core/BuildWorld.h"

#include <algorithm>
#include <cmath>
#include <limits>

static constexpr double BuildGeometryPi = 3.1415926535897932384626433832795;
static constexpr double BuildGeometryEpsilon = 1.0e-9;

/**
 * @brief Handles build cross for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The build cross value.
 */
static double BuildCross(const BuildVector2 &a, const BuildVector2 &b) noexcept
{
    return a.x * b.y - a.y * b.x;
}

/**
 * @brief Handles build subtract for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The build subtract value.
 */
static BuildVector2 BuildSubtract(const BuildVector2 &a, const BuildVector2 &b) noexcept
{
    return { a.x - b.x, a.y - b.y };
}

/**
 * @brief Handles build dot for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The build dot value.
 */
static double BuildDot(const BuildVector2 &a, const BuildVector2 &b) noexcept
{
    return a.x * b.x + a.y * b.y;
}

/**
 * @brief Handles build clamp for this part of NeoBuild.
 * @param value Value to set or check.
 * @param low The low value used by this operation.
 * @param high The high value used by this operation.
 * @return The build clamp value.
 */
static double BuildClamp(double value, double low, double high) noexcept
{
    return std::max(low, std::min(value, high));
}

/**
 * @brief Handles build point segment distance squared for this part of NeoBuild.
 * @param point The point value used by this operation.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param outT The out t value used by this operation.
 * @return The build point segment distance squared value.
 */
static double BuildPointSegmentDistanceSquared(const BuildVector2 &point,
                                               const BuildVector2 &a,
                                               const BuildVector2 &b,
                                               double *outT = nullptr) noexcept
{
    const BuildVector2 segment = BuildSubtract(b, a);
    const double lengthSquared = BuildDot(segment, segment);
    const double t = lengthSquared > BuildGeometryEpsilon
        /**
         * @brief Handles build clamp for this part of NeoBuild.
         * @param lengthSquared The length squared value used by this operation.
         * @return The build clamp value.
         */
        ? BuildClamp(BuildDot(BuildSubtract(point, a), segment) / lengthSquared, 0.0, 1.0)
        : 0.0;
    if (outT) *outT = t;
    const BuildVector2 closest{ a.x + segment.x * t, a.y + segment.y * t };
    const BuildVector2 difference = BuildSubtract(point, closest);
    return BuildDot(difference, difference);
}

/**
 * @brief Handles build ray segment for this part of NeoBuild.
 * @param origin The origin value used by this operation.
 * @param direction The direction value used by this operation.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param rayT The ray t value used by this operation.
 * @param segmentT The segment t value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildRaySegment(const BuildVector2 &origin, const BuildVector2 &direction,
                            const BuildVector2 &a, const BuildVector2 &b,
                            double &rayT, double &segmentT) noexcept
{
    const BuildVector2 segment = BuildSubtract(b, a);
    const double denominator = BuildCross(direction, segment);
    if (std::abs(denominator) <= BuildGeometryEpsilon) return false;
    const BuildVector2 relative = BuildSubtract(a, origin);
    rayT = BuildCross(relative, segment) / denominator;
    segmentT = BuildCross(relative, direction) / denominator;
    return rayT > BuildGeometryEpsilon && segmentT >= -BuildGeometryEpsilon && segmentT <= 1.0 + BuildGeometryEpsilon;
}

/**
 * @brief Handles build sector winding for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param sector Map sector used by this query.
 * @return The build sector winding value.
 */
static double BuildSectorWinding(const BuildWorld &world, const BuildSector &sector) noexcept
{
    const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    if (sector.wallCount < 3 || end > world.walls.size()) return 1.0;

    double area = 0.0;
    for (std::uint64_t index = sector.firstWall; index < end; ++index)
    {
        const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
        if (wall.point2 >= world.walls.size()) continue;
        const BuildWall &next = world.walls[wall.point2];
        area += static_cast<double>(wall.x) * next.y - static_cast<double>(next.x) * wall.y;
    }
    return area < 0.0 ? -1.0 : 1.0;
}

/**
 * @brief Handles build wall inward normal for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param sector Map sector used by this query.
 * @param wall The wall value used by this operation.
 * @param next The next value used by this operation.
 * @return The build wall inward normal value.
 */
static BuildVector2 BuildWallInwardNormal(const BuildWorld &world, const BuildSector &sector,
                                          const BuildWall &wall, const BuildWall &next) noexcept
{
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double length = std::hypot(dx, dy);
    if (length <= BuildGeometryEpsilon) return {};
    const double orientation = BuildSectorWinding(world, sector);
    return orientation > 0.0 ? BuildVector2{ -dy / length, dx / length }
                             : BuildVector2{ dy / length, -dx / length };
}

/**
 * @brief Handles build portal allows actor for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param currentSector The current sector value used by this operation.
 * @param wall The wall value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param z The z value used by this operation.
 * @param ceilingClearance The ceiling clearance value used by this operation.
 * @param floorClearance The floor clearance value used by this operation.
 * @param wallClipMask The wall clip mask value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildPortalAllowsActor(const BuildEngineImports *imports, std::int32_t currentSector,
                                   const BuildWall &wall, double x, double y, double z,
                                   double ceilingClearance, double floorClearance,
                                   std::uint32_t wallClipMask) noexcept
{
    if (!imports || !imports->world || !imports->geometry ||
        (wall.flags & wallClipMask) != 0 || wall.nextSector < 0 ||
        static_cast<std::size_t>(wall.nextSector) >= imports->world->sectors.size())
        return false;

    const double ceiling = std::max(imports->geometry->GetCeilingZ(currentSector, x, y),
                                    /**
                                     * @brief Returns the current ceiling z.
                                     * @param nextSector The next sector value used by this operation.
                                     * @param x The x value used by this operation.
                                     * @param y The y value used by this operation.
                                     * @return The get ceiling z value.
                                     */
                                    imports->geometry->GetCeilingZ(wall.nextSector, x, y));
    const double floor = std::min(imports->geometry->GetFloorZ(currentSector, x, y),
                                  /**
                                   * @brief Returns the current floor z.
                                   * @param nextSector The next sector value used by this operation.
                                   * @param x The x value used by this operation.
                                   * @param y The y value used by this operation.
                                   * @return The get floor z value.
                                   */
                                  imports->geometry->GetFloorZ(wall.nextSector, x, y));
    return z >= ceiling + std::max(0.0, ceilingClearance) &&
           z <= floor - std::max(0.0, floorClearance);
}

/**
 * @brief Handles build get surface plane for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param sectorIndex The sector index value used by this operation.
 * @param ceiling The ceiling value used by this operation.
 * @param originX The origin x value used by this operation.
 * @param originY The origin y value used by this operation.
 * @param originZ The origin z value used by this operation.
 * @param slopeX The slope x value used by this operation.
 * @param slopeY The slope y value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildGetSurfacePlane(const BuildEngineImports *imports, std::int32_t sectorIndex,
                                 bool ceiling, double &originX, double &originY,
                                 double &originZ, double &slopeX, double &slopeY) noexcept
{
    if (!imports || !imports->world || !imports->geometry || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports->world->sectors.size())
        return false;

    const BuildWorld &world = *imports->world;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    originZ = ceiling ? sector.ceilingZ : sector.floorZ;
    originX = 0.0;
    originY = 0.0;
    slopeX = 0.0;
    slopeY = 0.0;
    const std::uint16_t flags = ceiling ? sector.ceilingFlags : sector.floorFlags;
    const std::int16_t slope = ceiling ? sector.ceilingSlope : sector.floorSlope;
    if ((flags & 2u) == 0 || slope == 0 || sector.firstWall >= world.walls.size())
        return true;

    const BuildWall &wall = world.walls[sector.firstWall];
    if (wall.point2 >= world.walls.size()) return true;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double length = std::hypot(dx, dy) * 32.0;
    if (length <= BuildGeometryEpsilon) return true;

    originX = wall.x;
    originY = wall.y;
    const double factor = static_cast<double>(slope) / (8.0 * length);
    slopeX = -dy * factor;
    slopeY = dx * factor;
    return true;
}

/**
 * @brief Handles build first circle contact for this part of NeoBuild.
 * @param start The start value used by this operation.
 * @param delta The delta value used by this operation.
 * @param center The center value used by this operation.
 * @param radius The radius value used by this operation.
 * @param time The time value used by this operation.
 * @param normal The normal value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildFirstCircleContact(const BuildVector2 &start, const BuildVector2 &delta,
                                    const BuildVector2 &center, double radius,
                                    double &time, BuildVector2 &normal) noexcept
{
    const BuildVector2 relative = BuildSubtract(start, center);
    const double a = BuildDot(delta, delta);
    const double b = 2.0 * BuildDot(relative, delta);
    const double c = BuildDot(relative, relative) - radius * radius;
    if (a <= BuildGeometryEpsilon || c <= 0.0) return false;
    const double discriminant = b * b - 4.0 * a * c;
    if (discriminant < 0.0) return false;
    const double t = (-b - std::sqrt(discriminant)) / (2.0 * a);
    if (t < 0.0 || t > 1.0) return false;
    const BuildVector2 contact{ start.x + delta.x * t, start.y + delta.y * t };
    const BuildVector2 difference = BuildSubtract(contact, center);
    const double length = std::hypot(difference.x, difference.y);
    if (length <= BuildGeometryEpsilon) return false;
    normal = { difference.x / length, difference.y / length };
    if (BuildDot(delta, normal) >= 0.0) return false;
    time = t;
    return true;
}

bool BuildGeometry::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    if (imports.world->sineTable[512] == 0)
    {
        for (std::size_t index = 0; index < imports.world->sineTable.size(); ++index)
        {
            const double angle = static_cast<double>(index) * (2.0 * BuildGeometryPi / 2048.0);
            imports.world->sineTable[index] = static_cast<std::int16_t>(std::lround(std::sin(angle) * 16384.0));
        }
    }
    return true;
}

bool BuildIntersection::IntersectSegments(const BuildVector2 &a0, const BuildVector2 &a1,
                                          const BuildVector2 &b0, const BuildVector2 &b1,
                                          BuildVector2 &intersection) const noexcept
{
    const BuildVector2 a = BuildSubtract(a1, a0);
    const BuildVector2 b = BuildSubtract(b1, b0);
    const double denominator = BuildCross(a, b);
    if (std::abs(denominator) <= BuildGeometryEpsilon) return false;

    const BuildVector2 delta = BuildSubtract(b0, a0);
    const double t = BuildCross(delta, b) / denominator;
    const double u = BuildCross(delta, a) / denominator;
    if (t < -BuildGeometryEpsilon || t > 1.0 + BuildGeometryEpsilon ||
        u < -BuildGeometryEpsilon || u > 1.0 + BuildGeometryEpsilon)
        return false;

    intersection = { a0.x + a.x * t, a0.y + a.y * t };
    return true;
}

bool BuildCollision::IsInsideSector(std::int32_t sectorIndex, const BuildVector2 &point) const noexcept
{
    if (!imports_ || !imports_->world) return false;
    const BuildWorld &world = *imports_->world;
    if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= world.sectors.size()) return false;

    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    if (sector.wallCount < 3 || endWall > world.walls.size()) return false;

    bool inside = false;
    for (std::uint32_t offset = 0; offset < sector.wallCount; ++offset)
    {
        const BuildWall &current = world.walls[sector.firstWall + offset];
        if (current.point2 >= world.walls.size()) return false;
        const BuildWall &next = world.walls[current.point2];
        const bool crosses = ((current.y > point.y) != (next.y > point.y)) &&
            (point.x < ((static_cast<double>(next.x) - current.x) * (point.y - current.y) /
                        (static_cast<double>(next.y) - current.y)) + current.x);
        if (crosses) inside = !inside;
    }
    return inside;
}

std::int32_t BuildCollision::FindSector(const BuildVector2 &point, std::int32_t hint) const noexcept
{
    if (!imports_ || !imports_->world) return -1;
    if (IsInsideSector(hint, point)) return hint;

    const BuildWorld &world = *imports_->world;
    if (hint >= 0 && static_cast<std::size_t>(hint) < world.sectors.size())
    {
        const BuildSector &nearSector = world.sectors[static_cast<std::size_t>(hint)];
        const std::uint64_t end = static_cast<std::uint64_t>(nearSector.firstWall) + nearSector.wallCount;
        for (std::uint64_t index = nearSector.firstWall; index < end && index < world.walls.size(); ++index)
        {
            const std::int32_t nextSector = world.walls[static_cast<std::size_t>(index)].nextSector;
            if (IsInsideSector(nextSector, point)) return nextSector;
        }
    }

    for (std::size_t index = 0; index < world.sectors.size(); ++index)
        if (IsInsideSector(static_cast<std::int32_t>(index), point))
            return static_cast<std::int32_t>(index);
    return -1;
}

double BuildGeometry::GetCeilingZ(std::int32_t sectorIndex, double x, double y) const noexcept
{
    if (!imports_ || !imports_->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return 0.0;
    const BuildWorld &world = *imports_->world;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    if ((sector.ceilingFlags & 2u) == 0 || sector.firstWall >= world.walls.size())
        return sector.ceilingZ;

    const BuildWall &wall = world.walls[sector.firstWall];
    if (wall.point2 >= world.walls.size()) return sector.ceilingZ;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double length = std::sqrt(dx * dx + dy * dy) * 32.0;
    if (length <= BuildGeometryEpsilon) return sector.ceilingZ;
    const double cross = (dx * (y - wall.y) - dy * (x - wall.x)) / 8.0;
    return static_cast<double>(sector.ceilingZ) + (static_cast<double>(sector.ceilingSlope) * cross) / length;
}

double BuildGeometry::GetFloorZ(std::int32_t sectorIndex, double x, double y) const noexcept
{
    if (!imports_ || !imports_->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return 0.0;
    const BuildWorld &world = *imports_->world;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    if ((sector.floorFlags & 2u) == 0 || sector.firstWall >= world.walls.size())
        return sector.floorZ;

    const BuildWall &wall = world.walls[sector.firstWall];
    if (wall.point2 >= world.walls.size()) return sector.floorZ;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double length = std::sqrt(dx * dx + dy * dy) * 32.0;
    if (length <= BuildGeometryEpsilon) return sector.floorZ;
    const double cross = (dx * (y - wall.y) - dy * (x - wall.x)) / 8.0;
    return static_cast<double>(sector.floorZ) + (static_cast<double>(sector.floorSlope) * cross) / length;
}

bool BuildGeometry::GetFloorAndCeiling(std::int32_t sectorIndex, std::int32_t x, std::int32_t y,
                                       std::int32_t &ceilingZ, std::int32_t &floorZ) const noexcept
{
    if (!imports_ || !imports_->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return false;
    ceilingZ = static_cast<std::int32_t>(std::lround(GetCeilingZ(sectorIndex, x, y)));
    floorZ = static_cast<std::int32_t>(std::lround(GetFloorZ(sectorIndex, x, y)));
    return true;
}

std::int32_t BuildGeometry::GetAngle(std::int32_t x, std::int32_t y) const noexcept
{
    if (x == 0 && y == 0) return 0;
    double angle = std::atan2(static_cast<double>(y), static_cast<double>(x));
    if (angle < 0.0) angle += 2.0 * BuildGeometryPi;
    return static_cast<std::int32_t>(std::lround(angle * 2048.0 / (2.0 * BuildGeometryPi))) & 2047;
}

bool BuildCollision::CanSee(const BuildVector3 &from, std::int32_t fromSector,
                            const BuildVector3 &to, std::int32_t toSector) const noexcept
{
    if (!imports_ || !imports_->world || !imports_->geometry) return false;
    const BuildWorld &world = *imports_->world;
    if (fromSector < 0 || toSector < 0 ||
        static_cast<std::size_t>(fromSector) >= world.sectors.size() ||
        static_cast<std::size_t>(toSector) >= world.sectors.size())
        return false;

    const double fromCeiling = imports_->geometry->GetCeilingZ(fromSector, from.x, from.y);
    const double fromFloor = imports_->geometry->GetFloorZ(fromSector, from.x, from.y);
    const double toCeiling = imports_->geometry->GetCeilingZ(toSector, to.x, to.y);
    const double toFloor = imports_->geometry->GetFloorZ(toSector, to.x, to.y);
    if (from.z <= fromCeiling || from.z >= fromFloor ||
        to.z <= toCeiling || to.z >= toFloor)
        return false;

    const BuildVector2 start{ from.x, from.y };
    const BuildVector2 direction{ to.x - from.x, to.y - from.y };
    const double length = std::hypot(direction.x, direction.y);
    if (length <= BuildGeometryEpsilon)
        return fromSector == toSector;

    std::int32_t currentSector = fromSector;
    double currentT = 0.0;
    for (std::size_t step = 0; step <= world.sectors.size(); ++step)
    {
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(currentSector)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        double nearestT = std::numeric_limits<double>::max();
        const BuildWall *crossedWall = nullptr;

        for (std::uint64_t wallIndex = sector.firstWall;
             /**
              * @brief Handles size for this part of NeoBuild.
              * @return The size value.
              */
             wallIndex < endWall && wallIndex < world.walls.size(); ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            double rayT = 0.0;
            double wallT = 0.0;
            if (!BuildRaySegment(start, direction,
                                 { static_cast<double>(wall.x), static_cast<double>(wall.y) },
                                 { static_cast<double>(next.x), static_cast<double>(next.y) },
                                 rayT, wallT) ||
                rayT <= currentT + BuildGeometryEpsilon ||
                rayT >= 1.0 - BuildGeometryEpsilon)
                continue;

            const double sampleOffset = std::min(1.0e-6, 0.25 / length);
            const double beforeT = std::max(currentT, rayT - sampleOffset);
            const double afterT = std::min(1.0, rayT + sampleOffset);
            const BuildVector2 before{ start.x + direction.x * beforeT,
                                       start.y + direction.y * beforeT };
            const BuildVector2 after{ start.x + direction.x * afterT,
                                      start.y + direction.y * afterT };
            if (!IsInsideSector(currentSector, before) || IsInsideSector(currentSector, after))
                continue;

            if (rayT < nearestT)
            {
                nearestT = rayT;
                crossedWall = &wall;
            }
        }

        if (!crossedWall) return currentSector == toSector && IsInsideSector(toSector, { to.x, to.y });
        if (crossedWall->nextSector < 0 ||
            static_cast<std::size_t>(crossedWall->nextSector) >= world.sectors.size() ||
            (crossedWall->flags & 32u) != 0)
            return false;

        const double hitX = start.x + direction.x * nearestT;
        const double hitY = start.y + direction.y * nearestT;
        const double hitZ = from.z + (to.z - from.z) * nearestT;
        const double openingCeiling = std::max(
            /**
             * @brief Returns the current ceiling z.
             * @param currentSector The current sector value used by this operation.
             * @param hitX The hit x value used by this operation.
             * @param hitY The hit y value used by this operation.
             * @return The get ceiling z value.
             */
            imports_->geometry->GetCeilingZ(currentSector, hitX, hitY),
            /**
             * @brief Returns the current ceiling z.
             * @param hitY The hit y value used by this operation.
             * @return The get ceiling z value.
             */
            imports_->geometry->GetCeilingZ(crossedWall->nextSector, hitX, hitY));
        const double openingFloor = std::min(
            /**
             * @brief Returns the current floor z.
             * @param currentSector The current sector value used by this operation.
             * @param hitX The hit x value used by this operation.
             * @param hitY The hit y value used by this operation.
             * @return The get floor z value.
             */
            imports_->geometry->GetFloorZ(currentSector, hitX, hitY),
            /**
             * @brief Returns the current floor z.
             * @param hitY The hit y value used by this operation.
             * @return The get floor z value.
             */
            imports_->geometry->GetFloorZ(crossedWall->nextSector, hitX, hitY));
        if (hitZ <= openingCeiling || hitZ >= openingFloor)
            return false;

        currentSector = crossedWall->nextSector;
        currentT = nearestT;
    }
    return false;
}

BuildRayHit BuildCollision::HitScan(const BuildVector3 &origin, std::int32_t startSector,
                                    const BuildVector3 &direction, double maximumDistance,
                                    bool testSprites, std::uint32_t clipType) const noexcept
{
    BuildRayHit result;
    if (!imports_ || !imports_->world || maximumDistance <= 0.0) return result;
    const BuildWorld &world = *imports_->world;
    const BuildVector2 rayOrigin{ origin.x, origin.y };
    const BuildVector2 rayDirection{ direction.x, direction.y };
    const double directionLength = std::sqrt(direction.x * direction.x +
        direction.y * direction.y + direction.z * direction.z);
    if (directionLength <= BuildGeometryEpsilon) return result;

    double bestT = maximumDistance;
    std::int32_t currentSector = startSector;
    double traversalT = 0.0;
    /**
     * @brief Handles traversed sectors for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> traversedSectors(world.sectors.size(), false);
    for (std::size_t step = 0; step <= world.sectors.size(); ++step)
    {
        if (currentSector < 0 || static_cast<std::size_t>(currentSector) >= world.sectors.size()) break;
        traversedSectors[static_cast<std::size_t>(currentSector)] = true;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(currentSector)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        double nearestPortalT = std::numeric_limits<double>::max();
        std::int32_t portalSector = -1;

        for (std::uint64_t index = sector.firstWall; index < endWall && index < world.walls.size(); ++index)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            double rayT = 0.0, segmentT = 0.0;
            if (!BuildRaySegment(rayOrigin, rayDirection,
                                 { static_cast<double>(wall.x), static_cast<double>(wall.y) },
                                 { static_cast<double>(next.x), static_cast<double>(next.y) }, rayT, segmentT))
                continue;
            const double distance = rayT * directionLength;
            if (distance <= traversalT + BuildGeometryEpsilon || distance > bestT) continue;
            const double hitZ = origin.z + direction.z * rayT;
            const double hitX = origin.x + direction.x * rayT;
            const double hitY = origin.y + direction.y * rayT;
            const std::uint32_t wallClipMask = clipType & 0xffffu;
            const bool portal = wall.nextSector >= 0 &&
                static_cast<std::size_t>(wall.nextSector) < world.sectors.size() &&
                (wall.flags & wallClipMask) == 0;
            if (portal)
            {
                const double openCeiling = std::max(
                    /**
                     * @brief Returns the current ceiling z.
                     * @param currentSector The current sector value used by this operation.
                     * @param hitX The hit x value used by this operation.
                     * @param hitY The hit y value used by this operation.
                     * @return The get ceiling z value.
                     */
                    imports_->geometry->GetCeilingZ(currentSector, hitX, hitY),
                    /**
                     * @brief Returns the current ceiling z.
                     * @param nextSector The next sector value used by this operation.
                     * @param hitX The hit x value used by this operation.
                     * @param hitY The hit y value used by this operation.
                     * @return The get ceiling z value.
                     */
                    imports_->geometry->GetCeilingZ(wall.nextSector, hitX, hitY));
                const double openFloor = std::min(
                    /**
                     * @brief Returns the current floor z.
                     * @param currentSector The current sector value used by this operation.
                     * @param hitX The hit x value used by this operation.
                     * @param hitY The hit y value used by this operation.
                     * @return The get floor z value.
                     */
                    imports_->geometry->GetFloorZ(currentSector, hitX, hitY),
                    /**
                     * @brief Returns the current floor z.
                     * @param nextSector The next sector value used by this operation.
                     * @param hitX The hit x value used by this operation.
                     * @param hitY The hit y value used by this operation.
                     * @return The get floor z value.
                     */
                    imports_->geometry->GetFloorZ(wall.nextSector, hitX, hitY));
                if (hitZ >= openCeiling && hitZ <= openFloor)
                {
                    if (distance < nearestPortalT)
                    {
                        nearestPortalT = distance;
                        portalSector = wall.nextSector;
                    }
                    continue;
                }
            }

            result.hit = true;
            result.distance = distance;
            result.position = { hitX, hitY, hitZ };
            result.sector = currentSector;
            result.wall = static_cast<std::int32_t>(index);
            result.sprite = -1;
            result.type = BuildRayHit::Type::Wall;
            bestT = distance;
        }

        const std::array<std::pair<bool, BuildRayHit::Type>, 2> planes = {{
            { true, BuildRayHit::Type::Ceiling },
            { false, BuildRayHit::Type::Floor }
        }};
        for (const auto &plane : planes)
        {
            double planeOriginX = 0.0;
            double planeOriginY = 0.0;
            double planeOriginZ = 0.0;
            double slopeX = 0.0;
            double slopeY = 0.0;
            if (!BuildGetSurfacePlane(imports_, currentSector, plane.first,
                                      planeOriginX, planeOriginY, planeOriginZ,
                                      slopeX, slopeY))
                continue;

            const double denominator = direction.z - slopeX * direction.x - slopeY * direction.y;
            if (std::abs(denominator) <= BuildGeometryEpsilon) continue;
            const double surfaceAtOrigin = planeOriginZ +
                slopeX * (origin.x - planeOriginX) + slopeY * (origin.y - planeOriginY);
            const double rayT = (surfaceAtOrigin - origin.z) / denominator;
            const double distance = rayT * directionLength;
            if (rayT <= 0.0 || distance >= bestT) continue;
            const double hitX = origin.x + direction.x * rayT;
            const double hitY = origin.y + direction.y * rayT;
            if (!IsInsideSector(currentSector, { hitX, hitY })) continue;
            result.hit = true;
            result.distance = distance;
            result.position = { hitX, hitY, origin.z + direction.z * rayT };
            result.sector = currentSector;
            result.wall = -1;
            result.sprite = -1;
            result.type = plane.second;
            bestT = distance;
        }

        if (portalSector < 0 || nearestPortalT >= bestT) break;
        currentSector = portalSector;
        traversalT = nearestPortalT;
    }

    if (testSprites)
    {
        const double xyDirectionLengthSquared = direction.x * direction.x + direction.y * direction.y;
        const std::uint32_t spriteClipMask = clipType >> 16;
        for (std::size_t index = 0; index < world.sprites.size(); ++index)
        {
            const BuildSprite &sprite = world.sprites[index];
            if (sprite.sector < 0 || static_cast<std::size_t>(sprite.sector) >= traversedSectors.size() ||
                !traversedSectors[static_cast<std::size_t>(sprite.sector)] || sprite.texture < 0 ||
                (sprite.flags & spriteClipMask) == 0 || (sprite.flags & 0x8000u) != 0 ||
                sprite.xRepeat == 0 || sprite.yRepeat == 0 ||
                static_cast<std::size_t>(sprite.texture) >= world.tiles.size())
                continue;

            const BuildTile &tile = world.tiles[static_cast<std::size_t>(sprite.texture)];
            if (tile.width == 0 || tile.height == 0) continue;

            const std::uint32_t alignment = sprite.flags & 48u;
            double rayT = -1.0;
            double hitX = 0.0;
            double hitY = 0.0;
            double hitZ = 0.0;
            const std::int8_t animationXOffset = static_cast<std::int8_t>((tile.animation >> 8u) & 255u);
            const std::int8_t animationYOffset = static_cast<std::int8_t>((tile.animation >> 16u) & 255u);
            const double spriteHeight = static_cast<double>(tile.height) * sprite.yRepeat * 4.0;
            double spriteTop = sprite.position.z - spriteHeight;
            if ((sprite.flags & 128u) != 0) spriteTop += spriteHeight * 0.5;
            spriteTop -= static_cast<double>(animationYOffset + sprite.yOffset) * sprite.yRepeat * 4.0;

            if (alignment == 0u)
            {
                if (xyDirectionLengthSquared <= BuildGeometryEpsilon) continue;
                const double relativeX = sprite.position.x - origin.x;
                const double relativeY = sprite.position.y - origin.y;
                const double projection = (relativeX * direction.x + relativeY * direction.y) /
                    xyDirectionLengthSquared;
                if (projection <= BuildGeometryEpsilon) continue;

                const double topU = direction.x * relativeY - direction.y * relativeX;
                const double offsetX = direction.x * topU / xyDirectionLengthSquared;
                const double offsetY = direction.y * topU / xyDirectionLengthSquared;
                const double width = static_cast<double>(tile.width) * sprite.xRepeat;
                const double radiusSquared = (width * width) / 128.0;
                if (offsetX * offsetX + offsetY * offsetY > radiusSquared) continue;

                rayT = projection;
                hitX = origin.x + direction.x * rayT;
                hitY = origin.y + direction.y * rayT;
                hitZ = origin.z + direction.z * rayT;
                if (hitZ < spriteTop || hitZ > spriteTop + spriteHeight) continue;
            }
            /**
             * @brief Handles if for this part of NeoBuild.
             * @param alignment The alignment value used by this operation.
             * @return The if value.
             */
            else if (alignment == 16u)
            {
                if (xyDirectionLengthSquared <= BuildGeometryEpsilon) continue;
                std::int32_t xOffset = static_cast<std::int32_t>(animationXOffset) + sprite.xOffset;
                if ((sprite.flags & 4u) != 0) xOffset = -xOffset;

                const std::size_t angle = static_cast<std::size_t>(sprite.angle) & 2047u;
                const double sine = world.sineTable[angle];
                const double sideSine = world.sineTable[(angle + 1536u) & 2047u];
                const double repeat = sprite.xRepeat;
                const double halfOffset = static_cast<double>(tile.width >> 1u) + xOffset;
                const BuildVector2 wallStart{
                    sprite.position.x - (sine * repeat * halfOffset) / 65536.0,
                    sprite.position.y - (sideSine * repeat * halfOffset) / 65536.0
                };
                const BuildVector2 wallEnd{
                    wallStart.x + (sine * repeat * tile.width) / 65536.0,
                    wallStart.y + (sideSine * repeat * tile.width) / 65536.0
                };

                if ((sprite.flags & 64u) != 0)
                {
                    const double side = (wallStart.x - origin.x) * (wallEnd.y - origin.y) -
                        (wallEnd.x - origin.x) * (wallStart.y - origin.y);
                    if (side < 0.0) continue;
                }

                double segmentT = 0.0;
                if (!BuildRaySegment(rayOrigin, rayDirection, wallStart, wallEnd, rayT, segmentT))
                    continue;
                hitX = origin.x + direction.x * rayT;
                hitY = origin.y + direction.y * rayT;
                hitZ = origin.z + direction.z * rayT;
                if (hitZ < spriteTop || hitZ > spriteTop + spriteHeight) continue;
            }
            /**
             * @brief Handles if for this part of NeoBuild.
             * @param alignment The alignment value used by this operation.
             * @return The if value.
             */
            else if (alignment == 32u)
            {
                if (std::abs(direction.z) <= BuildGeometryEpsilon) continue;
                const double planeZ = sprite.position.z;
                if (((planeZ - origin.z) * direction.z) < 0.0) continue;
                rayT = (planeZ - origin.z) / direction.z;
                if (rayT <= BuildGeometryEpsilon) continue;
                hitX = origin.x + direction.x * rayT;
                hitY = origin.y + direction.y * rayT;
                hitZ = planeZ;

                if ((sprite.flags & 64u) != 0)
                {
                    const bool fromAbove = origin.z > planeZ;
                    const bool yFlipped = (sprite.flags & 8u) != 0;
                    if (fromAbove == !yFlipped) continue;
                }

                std::int32_t xOffset = static_cast<std::int32_t>(animationXOffset) + sprite.xOffset;
                std::int32_t yOffset = static_cast<std::int32_t>(animationYOffset) + sprite.yOffset;
                if ((sprite.flags & 4u) != 0) xOffset = -xOffset;
                if ((sprite.flags & 8u) != 0) yOffset = -yOffset;

                const std::size_t angle = static_cast<std::size_t>(sprite.angle) & 2047u;
                const double sine = world.sineTable[angle];
                const double cosine = world.sineTable[(angle + 512u) & 2047u];
                const double halfWidthOffset =
                    (static_cast<double>(tile.width >> 1u) + xOffset) * sprite.xRepeat;
                const double halfHeightOffset =
                    (static_cast<double>(tile.height >> 1u) + yOffset) * sprite.yRepeat;
                const BuildVector2 corner{
                    sprite.position.x + (sine * halfWidthOffset + cosine * halfHeightOffset) / 65536.0,
                    sprite.position.y + (sine * halfHeightOffset - cosine * halfWidthOffset) / 65536.0
                };
                const BuildVector2 widthAxis{
                    -sine * tile.width * sprite.xRepeat / 65536.0,
                    cosine * tile.width * sprite.xRepeat / 65536.0
                };
                const BuildVector2 heightAxis{
                    -cosine * tile.height * sprite.yRepeat / 65536.0,
                    -sine * tile.height * sprite.yRepeat / 65536.0
                };
                const BuildVector2 relativeHit{ hitX - corner.x, hitY - corner.y };
                const double determinant = BuildCross(widthAxis, heightAxis);
                if (std::abs(determinant) <= BuildGeometryEpsilon) continue;
                const double widthFraction = BuildCross(relativeHit, heightAxis) / determinant;
                const double heightFraction = BuildCross(widthAxis, relativeHit) / determinant;
                if (widthFraction < -BuildGeometryEpsilon || widthFraction > 1.0 + BuildGeometryEpsilon ||
                    heightFraction < -BuildGeometryEpsilon || heightFraction > 1.0 + BuildGeometryEpsilon)
                    continue;
            }
            else
            {
                continue;
            }

            const double distance = rayT * directionLength;
            if (distance <= 0.0 || distance >= bestT) continue;
            result.hit = true;
            result.distance = distance;
            result.position = { hitX, hitY, hitZ };
            result.sector = sprite.sector;
            result.wall = -1;
            result.sprite = static_cast<std::int32_t>(index);
            result.type = BuildRayHit::Type::Sprite;
            bestT = distance;
        }
    }
    return result;
}

// A single step only tests the walls of the sector it starts in, so a long step can cross a
// portal and end inside the far sector's walls. Steps are kept shorter than half the radius so
// every portal crossing is followed by a clip against the sector that was entered.
BuildMoveResult BuildCollision::ClipMove(const BuildVector3 &position, std::int32_t sectorIndex,
                                        const BuildVector2 &delta, double radius,
                                        double ceilingClearance, double floorClearance,
                                        std::uint32_t clipType) const noexcept
{
    BuildMoveResult result{ position, sectorIndex, false, -1 };
    if (!imports_ || !imports_->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return result;

    const double length = std::hypot(delta.x, delta.y);
    const double maximumStep = std::max(1.0, std::max(0.0, radius) * 0.5);
    const int steps = static_cast<int>(std::min(256.0, std::ceil(length / maximumStep)));
    if (steps <= 1) return ClipMoveStep(position, sectorIndex, delta, radius,
                                        ceilingClearance, floorClearance, clipType);

    const BuildVector2 stepDelta{ delta.x / steps, delta.y / steps };
    for (int step = 0; step < steps; ++step)
    {
        const BuildMoveResult next = ClipMoveStep(result.position, result.sector, stepDelta, radius,
                                                  ceilingClearance, floorClearance, clipType);
        result.position = next.position;
        result.sector = next.sector;
        if (next.collided)
        {
            result.collided = true;
            result.hitWall = next.hitWall;
        }
    }
    return result;
}

BuildMoveResult BuildCollision::ClipMoveStep(const BuildVector3 &position, std::int32_t sectorIndex,
                                            const BuildVector2 &delta, double radius,
                                            double ceilingClearance, double floorClearance,
                                            std::uint32_t clipType) const noexcept
{
    BuildMoveResult result{ position, sectorIndex, false, -1 };
    if (!imports_ || !imports_->world || !imports_->geometry || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return result;

    const BuildWorld &world = *imports_->world;
    const double actorRadius = std::max(0.0, radius);
    const std::uint32_t wallClipMask = clipType & 0xffffu;
    const std::uint32_t spriteClipMask = clipType >> 16;
    BuildVector2 current{ position.x, position.y };
    BuildVector2 remaining = delta;

    for (int iteration = 0; iteration < 6; ++iteration)
    {
        const double remainingLength = std::hypot(remaining.x, remaining.y);
        if (remainingLength <= BuildGeometryEpsilon) break;

        const BuildVector2 target{ current.x + remaining.x, current.y + remaining.y };
        double earliest = 1.0;
        BuildVector2 collisionNormal{};
        std::int32_t collisionWall = -1;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(result.sector)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;

        for (std::uint64_t wallIndex = sector.firstWall;
             /**
              * @brief Handles size for this part of NeoBuild.
              * @return The size value.
              */
             wallIndex < endWall && wallIndex < world.walls.size(); ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            const BuildVector2 a{ static_cast<double>(wall.x), static_cast<double>(wall.y) };
            const BuildVector2 b{ static_cast<double>(next.x), static_cast<double>(next.y) };
            const BuildVector2 segment = BuildSubtract(b, a);
            const double segmentLengthSquared = BuildDot(segment, segment);
            if (segmentLengthSquared <= BuildGeometryEpsilon) continue;

            const BuildVector2 inward = BuildWallInwardNormal(world, sector, wall, next);
            const bool wallHasPortal = wall.nextSector >= 0 &&
                static_cast<std::size_t>(wall.nextSector) < world.sectors.size();
            const bool wallMasked = (wall.flags & wallClipMask) != 0;
            bool blocks = !wallHasPortal || wallMasked;
            if (!blocks)
            {
                double wallT = 0.0;
                const BuildVector2 movement = BuildSubtract(target, current);
                const BuildVector2 wallStart = a;
                const BuildVector2 wallEnd = b;
                double crossingT = 1.0;
                double crossingWallT = 0.0;
                if (BuildRaySegment(current, movement, wallStart, wallEnd, crossingT, crossingWallT))
                {
                    const double hitX = current.x + movement.x * crossingT;
                    const double hitY = current.y + movement.y * crossingT;
                    blocks = !BuildPortalAllowsActor(imports_, result.sector, wall, hitX, hitY,
                                                     position.z, ceilingClearance, floorClearance,
                                                     wallClipMask);
                }
                (void)wallT;
            }

            if (!blocks) continue;

            const double startDistance = BuildDot(BuildSubtract(current, a), inward);
            const double endDistance = BuildDot(BuildSubtract(target, a), inward);
            if (startDistance < actorRadius && endDistance < startDistance)
            {
                // Already inside the clearance band and still approaching the wall.
                const double wallT = BuildClamp(BuildDot(BuildSubtract(current, a), segment) /
                                                segmentLengthSquared, 0.0, 1.0);
                if (wallT > 0.0 && wallT < 1.0 && earliest > 0.0)
                {
                    earliest = 0.0;
                    collisionNormal = inward;
                    collisionWall = static_cast<std::int32_t>(wallIndex);
                }
            }
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            else if (startDistance >= actorRadius && endDistance < actorRadius)
            {
                const double denominator = startDistance - endDistance;
                const double t = (startDistance - actorRadius) / denominator;
                if (t >= 0.0 && t < earliest)
                {
                    const BuildVector2 contact{ current.x + remaining.x * t,
                                                current.y + remaining.y * t };
                    const double wallT = BuildClamp(BuildDot(BuildSubtract(contact, a), segment) /
                                                    segmentLengthSquared, 0.0, 1.0);
                    const double nearestX = a.x + segment.x * wallT;
                    const double nearestY = a.y + segment.y * wallT;
                    const double dx = contact.x - nearestX;
                    const double dy = contact.y - nearestY;
                    if (dx * dx + dy * dy <= actorRadius * actorRadius + 1.0e-4)
                    {
                        earliest = t;
                        collisionNormal = inward;
                        collisionWall = static_cast<std::int32_t>(wallIndex);
                    }
                }
            }

            for (const BuildVector2 &endpoint : { a, b })
            {
                double endpointT = 0.0;
                BuildVector2 endpointNormal{};
                if (BuildFirstCircleContact(current, remaining, endpoint, actorRadius,
                                            endpointT, endpointNormal) && endpointT < earliest)
                {
                    earliest = endpointT;
                    collisionNormal = endpointNormal;
                    collisionWall = static_cast<std::int32_t>(wallIndex);
                }
            }
        }

        // BUILD clipmove also clips against sprite cstat masks. The classic face- and
        // wall-aligned sprite shapes are represented here by their collision radii.
        if (spriteClipMask != 0)
        {
            for (std::size_t spriteIndex = 0; spriteIndex < world.sprites.size(); ++spriteIndex)
            {
                const BuildSprite &sprite = world.sprites[spriteIndex];
                if (sprite.sector != result.sector || (sprite.flags & spriteClipMask) == 0 ||
                    (sprite.flags & 32u) != 0 ||
                    sprite.xRepeat == 0 || sprite.yRepeat == 0 || sprite.texture < 0)
                    continue;
                const double spriteHeight = static_cast<std::size_t>(sprite.texture) < world.tiles.size()
                    ? world.tiles[static_cast<std::size_t>(sprite.texture)].height * sprite.yRepeat * 4.0
                    : sprite.yRepeat * 4.0;
                const double spriteTop = sprite.position.z - spriteHeight;
                if (position.z + floorClearance < spriteTop || position.z - ceilingClearance > sprite.position.z)
                    continue;

                double spriteT = 0.0;
                BuildVector2 spriteNormal{};
                const double spriteRadius = actorRadius + std::max(4.0, sprite.clipDistance * 4.0);
                if (BuildFirstCircleContact(current, remaining,
                                            { sprite.position.x, sprite.position.y },
                                            spriteRadius, spriteT, spriteNormal) && spriteT < earliest)
                {
                    earliest = spriteT;
                    collisionNormal = spriteNormal;
                    collisionWall = -1;
                }
            }
        }

        if (earliest >= 1.0 || (collisionWall < 0 &&
            std::abs(collisionNormal.x) <= BuildGeometryEpsilon &&
            std::abs(collisionNormal.y) <= BuildGeometryEpsilon))
        {
            current = target;
            remaining = {};
            const std::int32_t found = FindSector(current, result.sector);
            if (found >= 0) result.sector = found;
            break;
        }

        result.collided = true;
        if (collisionWall >= 0) result.hitWall = collisionWall;
        const double safeT = std::max(0.0, earliest - 0.5 / remainingLength);
        current.x += remaining.x * safeT;
        current.y += remaining.y * safeT;

        BuildVector2 slide{ remaining.x * (1.0 - earliest),
                            remaining.y * (1.0 - earliest) };
        const double intoWall = BuildDot(slide, collisionNormal);
        if (intoWall < 0.0)
        {
            slide.x -= collisionNormal.x * intoWall;
            slide.y -= collisionNormal.y * intoWall;
        }
        remaining = slide;
        const std::int32_t found = FindSector(current, result.sector);
        if (found >= 0) result.sector = found;
    }

    const std::int32_t found = FindSector(current, result.sector);
    if (found < 0)
    {
        // The step ended outside every sector: keep the last position known to be inside one.
        result.position = position;
        result.sector = sectorIndex;
        result.collided = true;
        return result;
    }
    result.position.x = current.x;
    result.position.y = current.y;
    result.sector = found;
    return result;
}

BuildMoveResult BuildCollision::PushMove(const BuildVector3 &position, std::int32_t sectorIndex,
                                         double radius, double ceilingClearance,
                                         double floorClearance, std::uint32_t clipType) const noexcept
{
    BuildMoveResult result{ position, sectorIndex, false, -1 };
    if (!imports_ || !imports_->world || !imports_->geometry || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return result;

    const BuildWorld &world = *imports_->world;
    const double actorRadius = std::max(0.0, radius);
    const std::uint32_t wallClipMask = clipType & 0xffffu;
    const std::uint32_t spriteClipMask = clipType >> 16;
    BuildVector2 point{ position.x, position.y };

    for (int iteration = 0; iteration < 16; ++iteration)
    {
        bool pushed = false;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(result.sector)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        for (std::uint64_t wallIndex = sector.firstWall;
             /**
              * @brief Handles size for this part of NeoBuild.
              * @return The size value.
              */
             wallIndex < endWall && wallIndex < world.walls.size(); ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            const BuildVector2 a{ static_cast<double>(wall.x), static_cast<double>(wall.y) };
            const BuildVector2 b{ static_cast<double>(next.x), static_cast<double>(next.y) };
            double wallT = 0.0;
            const double distanceSquared = BuildPointSegmentDistanceSquared(point, a, b, &wallT);
            if (distanceSquared >= actorRadius * actorRadius) continue;

            const double hitX = a.x + (b.x - a.x) * wallT;
            const double hitY = a.y + (b.y - a.y) * wallT;
            const bool passable = BuildPortalAllowsActor(imports_, result.sector, wall, hitX, hitY,
                                                         position.z, ceilingClearance, floorClearance,
                                                         wallClipMask);
            if (passable) continue;

            const double distance = std::sqrt(std::max(0.0, distanceSquared));
            const BuildVector2 inward = BuildWallInwardNormal(world, sector, wall, next);
            BuildVector2 normal{};
            if (distance > BuildGeometryEpsilon)
            {
                normal = { (point.x - hitX) / distance, (point.y - hitY) / distance };
            }
            else
            {
                normal = inward;
            }
            const double pushDistance = actorRadius - distance + 1.0e-3;
            point.x += normal.x * pushDistance;
            point.y += normal.y * pushDistance;
            result.collided = true;
            result.hitWall = static_cast<std::int32_t>(wallIndex);
            pushed = true;
        }

        if (spriteClipMask != 0)
        {
            for (const BuildSprite &sprite : world.sprites)
            {
                if (sprite.sector != result.sector || (sprite.flags & spriteClipMask) == 0 ||
                    (sprite.flags & 32u) != 0 ||
                    sprite.texture < 0 || sprite.xRepeat == 0 || sprite.yRepeat == 0)
                    continue;
                const double spriteHeight = static_cast<std::size_t>(sprite.texture) < world.tiles.size()
                    ? world.tiles[static_cast<std::size_t>(sprite.texture)].height * sprite.yRepeat * 4.0
                    : sprite.yRepeat * 4.0;
                if (position.z + floorClearance < sprite.position.z - spriteHeight ||
                    position.z - ceilingClearance > sprite.position.z)
                    continue;

                const double dx = point.x - sprite.position.x;
                const double dy = point.y - sprite.position.y;
                const double distance = std::hypot(dx, dy);
                const double minimumDistance = actorRadius + std::max(4.0, sprite.clipDistance * 4.0);
                if (distance >= minimumDistance) continue;
                const double nx = distance > BuildGeometryEpsilon ? dx / distance : 1.0;
                const double ny = distance > BuildGeometryEpsilon ? dy / distance : 0.0;
                point.x += nx * (minimumDistance - distance + 1.0e-3);
                point.y += ny * (minimumDistance - distance + 1.0e-3);
                result.collided = true;
                pushed = true;
            }
        }

        if (!pushed) break;
        const std::int32_t found = FindSector(point, result.sector);
        if (found >= 0) result.sector = found;
    }

    result.position.x = point.x;
    result.position.y = point.y;
    return result;
}

BuildVerticalRange BuildCollision::GetZRange(const BuildVector3 &position, std::int32_t sectorIndex,
                                             double wallDistance, std::uint32_t clipType) const noexcept
{
    BuildVerticalRange range;
    if (!imports_ || !imports_->world || !imports_->geometry || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return range;

    const BuildWorld &world = *imports_->world;
    range.ceilingZ = imports_->geometry->GetCeilingZ(sectorIndex, position.x, position.y);
    range.floorZ = imports_->geometry->GetFloorZ(sectorIndex, position.x, position.y);
    range.ceilingHit = sectorIndex + 16384;
    range.floorHit = sectorIndex + 16384;

    constexpr double maximumClipDistance = 1024.0;
    const double distance = std::max(0.0, wallDistance);
    const double searchDistance = distance + maximumClipDistance + 1.0;
    const double searchDistanceSquared = searchDistance * searchDistance;
    const std::uint32_t wallClipMask = clipType & 0xffffu;
    const std::uint32_t spriteClipMask = clipType >> 16;

    /**
     * @brief Handles visited for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> visited(world.sectors.size(), false);
    std::vector<std::int32_t> pending{ sectorIndex };
    visited[static_cast<std::size_t>(sectorIndex)] = true;

    for (std::size_t cursor = 0; cursor < pending.size(); ++cursor)
    {
        const std::int32_t currentIndex = pending[cursor];
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(currentIndex)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        for (std::uint64_t wallIndex = sector.firstWall;
             /**
              * @brief Handles size for this part of NeoBuild.
              * @return The size value.
              */
             wallIndex < endWall && wallIndex < world.walls.size(); ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.nextSector < 0 || static_cast<std::size_t>(wall.nextSector) >= world.sectors.size() ||
                wall.point2 >= world.walls.size() || (wall.flags & wallClipMask) != 0)
                continue;

            const BuildWall &next = world.walls[wall.point2];
            const BuildVector2 a{ static_cast<double>(wall.x), static_cast<double>(wall.y) };
            const BuildVector2 b{ static_cast<double>(next.x), static_cast<double>(next.y) };
            if (BuildPointSegmentDistanceSquared({ position.x, position.y }, a, b) > searchDistanceSquared)
                continue;

            const std::int32_t nextIndex = wall.nextSector;
            const BuildSector &adjacent = world.sectors[static_cast<std::size_t>(nextIndex)];
            if ((adjacent.ceilingFlags & 1u) == 0 &&
                position.z <= imports_->geometry->GetCeilingZ(nextIndex, position.x, position.y) + 768.0)
                continue;
            if ((adjacent.floorFlags & 1u) == 0 &&
                position.z >= imports_->geometry->GetFloorZ(nextIndex, position.x, position.y) - 768.0)
                continue;

            if (!visited[static_cast<std::size_t>(nextIndex)])
            {
                visited[static_cast<std::size_t>(nextIndex)] = true;
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param nextIndex The next index value used by this operation.
                 * @return The push_back value.
                 */
                pending.push_back(nextIndex);
            }

            const double nearLimit = distance + maximumClipDistance;
            if (BuildPointSegmentDistanceSquared({ position.x, position.y }, a, b) > nearLimit * nearLimit)
                continue;

            const double ceiling = imports_->geometry->GetCeilingZ(nextIndex, position.x, position.y);
            const double floor = imports_->geometry->GetFloorZ(nextIndex, position.x, position.y);
            if (ceiling > range.ceilingZ)
            {
                range.ceilingZ = ceiling;
                range.ceilingHit = nextIndex + 16384;
            }
            if (floor < range.floorZ)
            {
                range.floorZ = floor;
                range.floorHit = nextIndex + 16384;
            }
        }
    }

    if (spriteClipMask != 0)
    {
        for (const BuildSprite &sprite : world.sprites)
        {
            if (sprite.sector < 0 || static_cast<std::size_t>(sprite.sector) >= visited.size() ||
                !visited[static_cast<std::size_t>(sprite.sector)] ||
                (sprite.flags & spriteClipMask) == 0 || sprite.texture < 0 ||
                sprite.xRepeat == 0 || sprite.yRepeat == 0)
                continue;

            const double spriteRadius = distance + static_cast<double>(sprite.clipDistance) * 4.0 + 1.0;
            const double dx = sprite.position.x - position.x;
            const double dy = sprite.position.y - position.y;
            if (std::abs(dx) > spriteRadius || std::abs(dy) > spriteRadius)
                continue;

            const std::size_t tileIndex = static_cast<std::size_t>(sprite.texture);
            const double tileHeight = tileIndex < world.tiles.size() ? world.tiles[tileIndex].height : 1.0;
            double spriteBottom = sprite.position.z;
            const double halfHeight = tileHeight * sprite.yRepeat * 2.0;
            if ((sprite.flags & 128u) != 0) spriteBottom += halfHeight;
            const double spriteTop = spriteBottom - halfHeight * 2.0;
            const std::int32_t spriteHit = static_cast<std::int32_t>(&sprite - world.sprites.data()) + 49152;

            if (position.z > spriteTop && spriteTop > range.ceilingZ)
            {
                range.ceilingZ = spriteTop;
                range.ceilingHit = spriteHit;
            }
            if (position.z < spriteBottom && spriteBottom < range.floorZ)
            {
                range.floorZ = spriteBottom;
                range.floorHit = spriteHit;
            }
        }
    }

    return range;
}

std::int32_t BuildCollision::NextSectorNeighborZ(std::int32_t sectorIndex, double z,
                                                 bool useFloor, bool searchAbove) const noexcept
{
    if (!imports_ || !imports_->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return -1;

    const BuildWorld &world = *imports_->world;
    double best = searchAbove ? std::numeric_limits<double>::max()
                              /**
                               * @brief Handles max for this part of NeoBuild.
                               * @return The max value.
                               */
                              : -std::numeric_limits<double>::max();
    std::int32_t bestSector = -1;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    for (std::uint64_t wallIndex = sector.firstWall;
         /**
          * @brief Handles size for this part of NeoBuild.
          * @return The size value.
          */
         wallIndex < endWall && wallIndex < world.walls.size(); ++wallIndex)
    {
        const std::int32_t nextSector = world.walls[static_cast<std::size_t>(wallIndex)].nextSector;
        if (nextSector < 0 || static_cast<std::size_t>(nextSector) >= world.sectors.size()) continue;
        const BuildSector &neighbor = world.sectors[static_cast<std::size_t>(nextSector)];
        const double candidate = useFloor ? neighbor.floorZ : neighbor.ceilingZ;
        if (searchAbove ? (candidate > z && candidate < best) : (candidate < z && candidate > best))
        {
            best = candidate;
            bestSector = nextSector;
        }
    }
    return bestSector;
}

BuildVector2 BuildGeometry::RotatePoint(const BuildVector2 &pivot, const BuildVector2 &point,
                                        std::int32_t angle) const noexcept
{
    if (!imports_ || !imports_->world) return point;
    const auto &sine = imports_->world->sineTable;
    const std::size_t index = static_cast<std::size_t>(angle) & 2047u;
    const double cosine = static_cast<double>(sine[(index + 512u) & 2047u]) / 16384.0;
    const double sin = static_cast<double>(sine[index]) / 16384.0;
    const double x = point.x - pivot.x;
    const double y = point.y - pivot.y;
    return { pivot.x + x * cosine - y * sin,
             pivot.y + y * cosine + x * sin };
}

std::int32_t BuildGeometry::FindLastWall(std::int32_t wallIndex) const noexcept
{
    if (!imports_ || !imports_->world) return -1;
    const BuildWorld &world = *imports_->world;
    if (wallIndex < 0 || static_cast<std::size_t>(wallIndex) >= world.walls.size()) return -1;
    const std::size_t start = static_cast<std::size_t>(wallIndex);
    if (start > 0 && world.walls[start - 1].point2 == start)
        return wallIndex - 1;

    std::size_t current = start;
    for (std::size_t count = 0; count < world.walls.size(); ++count)
    {
        const std::uint32_t next = world.walls[current].point2;
        if (next >= world.walls.size()) return -1;
        if (next == start) return static_cast<std::int32_t>(current);
        if (next == current || count + 1 >= world.walls.size()) return -1;
        current = next;
    }
    return -1;
}

bool BuildGeometry::MoveWallPoint(std::int32_t wallIndex, std::int32_t x,
                                  std::int32_t y) noexcept
{
    if (!imports_ || !imports_->world || wallIndex < 0 ||
        static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size())
        return false;

    BuildWorld &world = *imports_->world;
    /**
     * @brief Handles visited for this part of NeoBuild.
     * @return The visited value.
     */
    std::vector<std::uint8_t> visited(world.walls.size(), 0);
    std::int32_t current = wallIndex;
    for (std::size_t count = 0; count < world.walls.size(); ++count)
    {
        if (current < 0 || static_cast<std::size_t>(current) >= world.walls.size()) return false;
        const std::size_t index = static_cast<std::size_t>(current);
        if (visited[index] != 0) break;
        visited[index] = 1;
        BuildWall &wall = world.walls[index];
        wall.x = x;
        wall.y = y;
        if (wall.nextWall < 0) break;
        if (static_cast<std::size_t>(wall.nextWall) >= world.walls.size()) return false;
        const std::uint32_t nextPoint = world.walls[static_cast<std::size_t>(wall.nextWall)].point2;
        if (nextPoint >= world.walls.size()) return false;
        if (nextPoint == static_cast<std::uint32_t>(wallIndex)) break;
        current = static_cast<std::int32_t>(nextPoint);
    }
    return true;
}

std::int32_t BuildGeometry::FindSectorOfWall(std::int32_t wallIndex) const noexcept
{
    if (!imports_ || !imports_->world || wallIndex < 0 ||
        static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size())
        return -1;
    const BuildWorld &world = *imports_->world;
    const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
    if (wall.nextWall >= 0 && static_cast<std::size_t>(wall.nextWall) < world.walls.size())
        return world.walls[static_cast<std::size_t>(wall.nextWall)].nextSector;

    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (static_cast<std::uint64_t>(wallIndex) >= sector.firstWall &&
            static_cast<std::uint64_t>(wallIndex) < end)
            return static_cast<std::int32_t>(sectorIndex);
    }
    return -1;
}

/**
 * @brief Handles build align slope for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param sectorIndex The sector index value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param z The z value used by this operation.
 * @param ceiling The ceiling value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildAlignSlope(const BuildEngineImports *imports, std::int32_t sectorIndex,
                            std::int32_t x, std::int32_t y, std::int32_t z,
                            bool ceiling) noexcept
{
    if (!imports || !imports->world || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports->world->sectors.size())
        return false;
    BuildWorld &world = *imports->world;
    BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    if (sector.wallCount == 0 || sector.firstWall >= world.walls.size()) return false;
    const BuildWall &wall = world.walls[sector.firstWall];
    if (wall.point2 >= world.walls.size()) return false;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double cross = (static_cast<double>(y) - wall.y) * dx -
        (static_cast<double>(x) - wall.x) * dy;
    if (std::abs(cross) <= BuildGeometryEpsilon) return false;

    const double length = std::hypot(dx, dy);
    const double baseZ = ceiling ? sector.ceilingZ : sector.floorZ;
    const double slopeValue = (static_cast<double>(z) - baseZ) * 256.0 * length / cross;
    const auto slope = static_cast<std::int16_t>(std::clamp(
        std::llround(slopeValue),
        static_cast<long long>(std::numeric_limits<std::int16_t>::min()),
        static_cast<long long>(std::numeric_limits<std::int16_t>::max())));
    if (ceiling)
    {
        sector.ceilingSlope = slope;
        if (slope == 0) sector.ceilingFlags = static_cast<std::uint16_t>(sector.ceilingFlags & ~2u);
        else sector.ceilingFlags = static_cast<std::uint16_t>(sector.ceilingFlags | 2u);
    }
    else
    {
        sector.floorSlope = slope;
        if (slope == 0) sector.floorFlags = static_cast<std::uint16_t>(sector.floorFlags & ~2u);
        else sector.floorFlags = static_cast<std::uint16_t>(sector.floorFlags | 2u);
    }
    return true;
}

bool BuildGeometry::AlignCeilingSlope(std::int32_t sectorIndex, std::int32_t x,
                                      std::int32_t y, std::int32_t z) noexcept
{
    return BuildAlignSlope(imports_, sectorIndex, x, y, z, true);
}

bool BuildGeometry::AlignFloorSlope(std::int32_t sectorIndex, std::int32_t x,
                                    std::int32_t y, std::int32_t z) noexcept
{
    return BuildAlignSlope(imports_, sectorIndex, x, y, z, false);
}

/**
 * @brief Handles build clip inside box test for this part of NeoBuild.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param x2 The x2 value used by this operation.
 * @param y2 The y2 value used by this operation.
 * @param distance The distance value used by this operation.
 * @return The build clip inside box test value.
 */
static int BuildClipInsideBoxTest(double x, double y, double x1, double y1,
                                  double x2, double y2, double distance) noexcept
{
    if (distance <= 0.0) return 0;
    const double radius = distance * 2.0;
    x1 += distance - x;
    x2 += distance - x;
    y1 += distance - y;
    y2 += distance - y;
    if ((x1 < 0.0 && x2 < 0.0) || (x1 >= radius && x2 >= radius) ||
        (y1 < 0.0 && y2 < 0.0) || (y1 >= radius && y2 >= radius))
        return 0;

    const double dx = x2 - x1;
    const double dy = y2 - y1;
    if (dx * (distance - y1) >= dy * (distance - x1))
    {
        const double scaledX = dx > 0.0 ? dx * -y1 : dx * (radius - y1);
        const double scaledY = dy > 0.0 ? dy * (radius - x1) : dy * -x1;
        return scaledX < scaledY ? 1 : 0;
    }
    const double scaledX = dx > 0.0 ? dx * (radius - y1) : dx * -y1;
    const double scaledY = dy > 0.0 ? dy * -x1 : dy * (radius - x1);
    return scaledX >= scaledY ? 2 : 0;
}

int BuildGeometry::ClipInsideBox(std::int32_t x, std::int32_t y,
                                 std::int32_t wallIndex,
                                 std::int32_t wallDistance) const noexcept
{
    if (!imports_ || !imports_->world || wallIndex < 0 ||
        static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size() || wallDistance <= 0)
        return 0;
    const BuildWall &wall = imports_->world->walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= imports_->world->walls.size()) return 0;
    const BuildWall &next = imports_->world->walls[wall.point2];
    return BuildClipInsideBoxTest(x, y, wall.x, wall.y, next.x, next.y, wallDistance);
}

int BuildGeometry::ClipInsideBoxLine(std::int32_t x, std::int32_t y,
                                     const BuildVector2 &a, const BuildVector2 &b,
                                     std::int32_t wallDistance) const noexcept
{
    return BuildClipInsideBoxTest(x, y, a.x, a.y, b.x, b.y, wallDistance);
}

int BuildCollision::WallFront(std::int32_t firstWall, std::int32_t secondWall) const noexcept
{
    if (!imports_ || !imports_->world || firstWall < 0 || secondWall < 0 ||
        static_cast<std::size_t>(firstWall) >= imports_->world->walls.size() ||
        static_cast<std::size_t>(secondWall) >= imports_->world->walls.size())
        return -1;
    const BuildWorld &world = *imports_->world;
    const BuildWall &first = world.walls[static_cast<std::size_t>(firstWall)];
    const BuildWall &second = world.walls[static_cast<std::size_t>(secondWall)];
    if (first.point2 >= world.walls.size() || second.point2 >= world.walls.size()) return -1;
    const BuildWall &firstEnd = world.walls[first.point2];
    const BuildWall &secondEnd = world.walls[second.point2];
    const long double dx = static_cast<long double>(firstEnd.x) - first.x;
    const long double dy = static_cast<long double>(firstEnd.y) - first.y;
    const auto side = [&](long double x, long double y)
    {
        return (x - first.x) * dy - dx * (y - first.y);
    };
    long double side0 = side(second.x, second.y);
    long double side1 = side(secondEnd.x, secondEnd.y);
    if (side0 == 0.0L) side0 = side1;
    if (side1 == 0.0L) side1 = side0;
    if ((side0 < 0.0L) != (side1 < 0.0L)) return -2;
    const long double cameraSide = side(world.camera.position.x, world.camera.position.y);
    return ((cameraSide < 0.0L) == (side0 < 0.0L)) ? 1 : 0;
}

bool BuildCollision::SpriteWallFront(std::size_t spriteIndex,
                                     std::int32_t wallIndex) const noexcept
{
    if (!imports_ || !imports_->world || spriteIndex >= imports_->world->sprites.size() ||
        wallIndex < 0 || static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size())
        return false;
    const BuildWorld &world = *imports_->world;
    const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= world.walls.size()) return false;
    const BuildWall &next = world.walls[wall.point2];
    const BuildSprite &sprite = world.sprites[spriteIndex];
    const long double dx = static_cast<long double>(next.x) - wall.x;
    const long double dy = static_cast<long double>(next.y) - wall.y;
    const long double sx = sprite.position.x - wall.x;
    const long double sy = sprite.position.y - wall.y;
    return dx * sy - sx * dy >= 0.0L;
}

BuildNearTagResult BuildCollision::FindNearTag(const BuildVector3 &origin,
                                               std::int32_t sector,
                                               std::int32_t angle,
                                               double range,
                                               std::uint8_t searchMask) const noexcept
{
    BuildNearTagResult tag;
    if (!imports_ || !imports_->world || !imports_->geometry || range <= 0.0 ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param range The range value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(range))
        return tag;
    const double radians = static_cast<double>(angle & 2047) *
        (2.0 * BuildGeometryPi / 2048.0);
    const BuildVector3 direction{ std::cos(radians), std::sin(radians), 0.0 };
    const BuildRayHit hit = HitScan(origin, sector, direction, range, true, 0xffffffffu);
    if (!hit.hit) return tag;

    const BuildWorld &world = *imports_->world;
    tag.distance = hit.distance;
    tag.sector = hit.sector;
    tag.wall = hit.wall;
    tag.sprite = hit.sprite;
    if (hit.type == BuildRayHit::Type::Wall && hit.wall >= 0 &&
        (searchMask & 0x02u) != 0 && static_cast<std::size_t>(hit.wall) < world.walls.size())
    {
        const BuildWall &wall = world.walls[static_cast<std::size_t>(hit.wall)];
        tag.lotag = wall.lotag;
        tag.hitag = wall.hitag;
        tag.found = wall.lotag != 0 || wall.hitag != 0;
    }
    /**
     * @brief Handles if for this part of NeoBuild.
     * @param type Type of data or event being handled.
     * @return The if value.
     */
    else if ((hit.type == BuildRayHit::Type::Ceiling || hit.type == BuildRayHit::Type::Floor) &&
             hit.sector >= 0 && (searchMask & 0x01u) != 0 &&
             static_cast<std::size_t>(hit.sector) < world.sectors.size())
    {
        const BuildSector &surface = world.sectors[static_cast<std::size_t>(hit.sector)];
        tag.lotag = surface.lotag;
        tag.hitag = surface.hitag;
        tag.found = surface.lotag != 0 || surface.hitag != 0;
        tag.wall = -1;
    }
    /**
     * @brief Handles if for this part of NeoBuild.
     * @return The if value.
     */
    else if (hit.sprite >= 0 && (searchMask & 0x04u) != 0 &&
             static_cast<std::size_t>(hit.sprite) < world.sprites.size())
    {
        const BuildSprite &sprite = world.sprites[static_cast<std::size_t>(hit.sprite)];
        tag.lotag = sprite.lotag;
        tag.hitag = sprite.hitag;
        tag.found = sprite.lotag != 0 || sprite.hitag != 0;
    }
    return tag;
}

bool BuildGeometry::ReflectCameraAcrossWall(const BuildCamera &camera,
                                            std::int32_t wallIndex,
                                            BuildMirrorCamera &mirror) const noexcept
{
    if (!imports_ || !imports_->world || wallIndex < 0 ||
        static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size())
        return false;
    const BuildWorld &world = *imports_->world;
    const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= world.walls.size()) return false;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared <= BuildGeometryEpsilon) return false;

    const double projection = ((camera.position.x - wall.x) * dx +
        (camera.position.y - wall.y) * dy) / lengthSquared;
    const double closestX = wall.x + projection * dx;
    const double closestY = wall.y + projection * dy;
    mirror.camera = camera;
    mirror.camera.position.x = closestX * 2.0 - camera.position.x;
    mirror.camera.position.y = closestY * 2.0 - camera.position.y;
    const double wallAngle = std::atan2(dy, dx);
    const double cameraAngle = static_cast<double>(camera.angle & 2047) *
        (2.0 * BuildGeometryPi / 2048.0);
    double reflectedAngle = 2.0 * wallAngle - cameraAngle;
    if (reflectedAngle < 0.0) reflectedAngle += 2.0 * BuildGeometryPi;
    mirror.camera.angle = static_cast<std::int32_t>(std::llround(
        reflectedAngle * 2048.0 / (2.0 * BuildGeometryPi))) & 2047;
    mirror.camera.sector = wall.nextSector;
    mirror.mirrorWall = wallIndex;
    return true;
}
