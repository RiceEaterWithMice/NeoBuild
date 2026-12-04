/**
 * @file BuildGeometry.h
 * @brief Defines map intersection, sector lookup, hitscan and movement collision queries.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>

/**
 * @brief Stores the result of a hitscan, including hit type, position, sector, wall or sprite.
 */

struct BuildRayHit
{
    bool hit = false;
    double distance = 0.0;
    BuildVector3 position{};
    std::int32_t sector = -1;
    std::int32_t wall = -1;
    std::int32_t sprite = -1;
    enum class Type : std::uint8_t { None, Wall, Ceiling, Floor, Sprite } type = Type::None;
};

/**
 * @brief Stores the floor and ceiling heights and the wall or sprite that limited each side.
 */

struct BuildVerticalRange
{
    double ceilingZ = 0.0;
    double floorZ = 0.0;
    std::int32_t ceilingHit = -1;
    std::int32_t floorHit = -1;
};

/**
 * @brief Stores the position, sector and collision flags returned by a player movement query.
 */

struct BuildMoveResult
{
    BuildVector3 position{};
    std::int32_t sector = -1;
    bool collided = false;
    std::int32_t hitWall = -1;
};

/**
 * @brief Identifies the tagged wall, sector or sprite nearest to the supplied point.
 */

struct BuildNearTagResult
{
    bool found = false;
    std::int32_t sector = -1;
    std::int32_t wall = -1;
    std::int32_t sprite = -1;
    double distance = 0.0;
    std::int16_t lotag = 0;
    std::int16_t hitag = 0;
};

/**
 * @brief Stores the reflected camera position and viewing direction used to draw a mirror.
 */

struct BuildMirrorCamera
{
    BuildCamera camera{};
    std::int32_t mirrorWall = -1;
};

/**
 * @brief Provides line and segment intersection tests for BUILD map geometry.
 */

class BUILD_ENGINE_API BuildIntersection : public virtual BuildModule
{
public:
    /**
     * @brief Finds the intersection point between two 2D line segments.
     * @return true when the operation succeeds; otherwise false.
     */

    bool IntersectSegments(const BuildVector2 &a0, const BuildVector2 &a1,
                           const BuildVector2 &b0, const BuildVector2 &b1,
                           BuildVector2 &intersection) const noexcept;
};

/**
 * @brief Provides sector visibility, hitscan and movement collision queries for BUILD maps.
 */

class BUILD_ENGINE_API BuildCollision : public virtual BuildModule
{
public:
    /**
     * @brief Checks whether the supplied 2D point lies inside a BUILD sector.
     * @return true when the condition is met; otherwise false.
     */

    bool IsInsideSector(std::int32_t sectorIndex, const BuildVector2 &point) const noexcept;
    /**
     * @brief Finds the sector containing a point, using the hint sector as the first place to check.
     */

    std::int32_t FindSector(const BuildVector2 &point, std::int32_t hint = -1) const noexcept;
    /**
     * @brief Checks whether a clear line of sight connects two positions through the map.
     * @return true when the condition is met; otherwise false.
     */

    bool CanSee(const BuildVector3 &from, std::int32_t fromSector,
                const BuildVector3 &to, std::int32_t toSector) const noexcept;
    /**
     * @brief Traces a ray through connected sectors and returns the first wall, plane or sprite hit.
     */

    BuildRayHit HitScan(const BuildVector3 &origin, std::int32_t startSector,
                        const BuildVector3 &direction, double maximumDistance,
                        bool testSprites = true,
                        std::uint32_t clipType = 0xffffffffu) const noexcept;
    /**
     * @brief Moves an object while stopping it at walls and other blocking geometry.
     */

    BuildMoveResult ClipMove(const BuildVector3 &position, std::int32_t sector,
                             const BuildVector2 &delta, double radius,
                             double ceilingClearance, double floorClearance,
                             std::uint32_t clipType = 0x00010001u) const noexcept;
    /**
     * @brief Pushes an object out of nearby walls and blocking sprites when it overlaps them.
     */

    BuildMoveResult PushMove(const BuildVector3 &position, std::int32_t sector,
                             double radius, double ceilingClearance,
                             double floorClearance,
                             std::uint32_t clipType = 0x00010001u) const noexcept;
    /**
     * @brief Finds the closest floor and ceiling heights around an object.
     */

    BuildVerticalRange GetZRange(const BuildVector3 &position, std::int32_t sector,
                                 double wallDistance = 0.0,
                                 std::uint32_t clipType = 0xffffffffu) const noexcept;
    std::int32_t NextSectorNeighborZ(std::int32_t sector, double z,
                                     bool useFloor, bool searchAbove) const noexcept;
    int WallFront(std::int32_t firstWall, std::int32_t secondWall) const noexcept;
    bool SpriteWallFront(std::size_t spriteIndex, std::int32_t wallIndex) const noexcept;
    /**
     * @brief Finds a tagged wall, sector or sprite near the supplied position.
     */

    BuildNearTagResult FindNearTag(const BuildVector3 &origin, std::int32_t sector,
                                   std::int32_t angle, double range,
                                   std::uint8_t searchMask = 0x07u) const noexcept;

private:
    BuildMoveResult ClipMoveStep(const BuildVector3 &position, std::int32_t sector,
                                 const BuildVector2 &delta, double radius,
                                 double ceilingClearance, double floorClearance,
                                 std::uint32_t clipType) const noexcept;
};

/**
 * @brief Calculates BUILD map geometry, sector slopes, wall positions and movement collision results.
 */

class BUILD_ENGINE_API BuildGeometry final : public BuildIntersection, public BuildCollision
{
public:
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Calculates the floor and ceiling heights and their slopes at the supplied map position.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return true when the operation succeeds; otherwise false.
     */

    bool GetFloorAndCeiling(std::int32_t sectorIndex, std::int32_t x, std::int32_t y,
                            std::int32_t &ceilingZ, std::int32_t &floorZ) const noexcept;
    /**
     * @brief Calculates the ceiling height at an x/y coordinate inside the supplied sector.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     */

    double GetCeilingZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    /**
     * @brief Calculates the floor height at an x/y coordinate inside the supplied sector.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     */

    double GetFloorZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    std::int32_t GetAngle(std::int32_t x, std::int32_t y) const noexcept;
    BuildVector2 RotatePoint(const BuildVector2 &pivot, const BuildVector2 &point,
                             std::int32_t angle) const noexcept;
    std::int32_t FindLastWall(std::int32_t wallIndex) const noexcept;
    bool MoveWallPoint(std::int32_t wallIndex, std::int32_t x, std::int32_t y) noexcept;
    std::int32_t FindSectorOfWall(std::int32_t wallIndex) const noexcept;
    /**
     * @brief Sets a sector ceiling slope so it passes through the supplied map position and height.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return true when the operation succeeds; otherwise false.
     */

    bool AlignCeilingSlope(std::int32_t sectorIndex, std::int32_t x,
                           std::int32_t y, std::int32_t z) noexcept;
    /**
     * @brief Sets a sector floor slope so it passes through the supplied map position and height.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return true when the operation succeeds; otherwise false.
     */

    bool AlignFloorSlope(std::int32_t sectorIndex, std::int32_t x,
                         std::int32_t y, std::int32_t z) noexcept;
    int ClipInsideBox(std::int32_t x, std::int32_t y, std::int32_t wallIndex,
                      std::int32_t wallDistance) const noexcept;
    int ClipInsideBoxLine(std::int32_t x, std::int32_t y,
                          const BuildVector2 &a, const BuildVector2 &b,
                          std::int32_t wallDistance) const noexcept;
    /**
     * @brief Calculates the camera position and direction after reflecting it across a wall.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ReflectCameraAcrossWall(const BuildCamera &camera, std::int32_t wallIndex,
                                 BuildMirrorCamera &mirror) const noexcept;
};
