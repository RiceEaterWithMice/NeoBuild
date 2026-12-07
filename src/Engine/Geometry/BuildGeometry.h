#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>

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

struct BuildVerticalRange
{
    double ceilingZ = 0.0;
    double floorZ = 0.0;
    std::int32_t ceilingHit = -1;
    std::int32_t floorHit = -1;
};

struct BuildMoveResult
{
    BuildVector3 position{};
    std::int32_t sector = -1;
    bool collided = false;
    std::int32_t hitWall = -1;
    std::int32_t hitSprite = -1;
};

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

struct BuildMirrorCamera
{
    BuildCamera camera{};
    std::int32_t mirrorWall = -1;
};

class BUILD_ENGINE_API BuildIntersection : public virtual BuildModule
{
public:
    bool IntersectSegments(const BuildVector2 &a0, const BuildVector2 &a1,
                           const BuildVector2 &b0, const BuildVector2 &b1,
                           BuildVector2 &intersection) const noexcept;
};

class BUILD_ENGINE_API BuildCollision : public virtual BuildModule
{
public:
    bool IsInsideSector(std::int32_t sectorIndex, const BuildVector2 &point) const noexcept;
    std::int32_t FindSector(const BuildVector2 &point, std::int32_t hint = -1) const noexcept;
    bool CanSee(const BuildVector3 &from, std::int32_t fromSector,
                const BuildVector3 &to, std::int32_t toSector) const noexcept;
    BuildRayHit HitScan(const BuildVector3 &origin, std::int32_t startSector,
                        const BuildVector3 &direction, double maximumDistance,
                        bool testSprites = true,
                        std::uint32_t clipType = 0xffffffffu) const noexcept;
    BuildMoveResult ClipMove(const BuildVector3 &position, std::int32_t sector,
                             const BuildVector2 &delta, double radius,
                             double ceilingClearance, double floorClearance,
                             std::uint32_t clipType = 0x00010001u,
                             std::int32_t ignoredSprite = -1) const noexcept;
    BuildMoveResult PushMove(const BuildVector3 &position, std::int32_t sector,
                             double radius, double ceilingClearance,
                             double floorClearance,
                             std::uint32_t clipType = 0x00010001u) const noexcept;
    BuildVerticalRange GetZRange(const BuildVector3 &position, std::int32_t sector,
                                 double wallDistance = 0.0,
                                 std::uint32_t clipType = 0xffffffffu,
                                 std::int32_t ignoredSprite = -1) const noexcept;
    std::int32_t NextSectorNeighborZ(std::int32_t sector, double z,
                                     bool useFloor, bool searchAbove) const noexcept;
    int WallFront(std::int32_t firstWall, std::int32_t secondWall) const noexcept;
    bool SpriteWallFront(std::size_t spriteIndex, std::int32_t wallIndex) const noexcept;
    BuildNearTagResult FindNearTag(const BuildVector3 &origin, std::int32_t sector,
                                   std::int32_t angle, double range,
                                   std::uint8_t searchMask = 0x07u) const noexcept;

private:
    BuildMoveResult ClipMoveStep(const BuildVector3 &position, std::int32_t sector,
                                 const BuildVector2 &delta, double radius,
                                 double ceilingClearance, double floorClearance,
                                 std::uint32_t clipType,
                                 std::int32_t ignoredSprite) const noexcept;
};

class BUILD_ENGINE_API BuildGeometry final : public BuildIntersection, public BuildCollision
{
public:
    bool Initialize(const BuildEngineImports &imports) override;
    bool GetFloorAndCeiling(std::int32_t sectorIndex, std::int32_t x, std::int32_t y,
                            std::int32_t &ceilingZ, std::int32_t &floorZ) const noexcept;
    double GetCeilingZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    double GetFloorZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    std::int32_t GetAngle(std::int32_t x, std::int32_t y) const noexcept;
    BuildVector2 RotatePoint(const BuildVector2 &pivot, const BuildVector2 &point,
                             std::int32_t angle) const noexcept;
    std::int32_t FindLastWall(std::int32_t wallIndex) const noexcept;
    bool MoveWallPoint(std::int32_t wallIndex, std::int32_t x, std::int32_t y) noexcept;
    std::int32_t FindSectorOfWall(std::int32_t wallIndex) const noexcept;
    bool AlignCeilingSlope(std::int32_t sectorIndex, std::int32_t x,
                           std::int32_t y, std::int32_t z) noexcept;
    bool AlignFloorSlope(std::int32_t sectorIndex, std::int32_t x,
                         std::int32_t y, std::int32_t z) noexcept;
    int ClipInsideBox(std::int32_t x, std::int32_t y, std::int32_t wallIndex,
                      std::int32_t wallDistance) const noexcept;
    int ClipInsideBoxLine(std::int32_t x, std::int32_t y,
                          const BuildVector2 &a, const BuildVector2 &b,
                          std::int32_t wallDistance) const noexcept;
    bool ReflectCameraAcrossWall(const BuildCamera &camera, std::int32_t wallIndex,
                                 BuildMirrorCamera &mirror) const noexcept;
};
