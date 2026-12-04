/**
 * @file BuildGeometry.h
 * @brief Handles build geometry for the shared engine.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>

/**
 * @brief Stores the build ray hit data used by this part of NeoBuild.
 */
struct BuildRayHit
{
    bool hit = false;
    double distance = 0.0;
    BuildVector3 position{};
    std::int32_t sector = -1;
    std::int32_t wall = -1;
    std::int32_t sprite = -1;
    /**
     * @brief Lists the values used for type.
     */
    enum class Type : std::uint8_t { None, Wall, Ceiling, Floor, Sprite } type = Type::None;
};

/**
 * @brief Stores the build vertical range data used by this part of NeoBuild.
 */
struct BuildVerticalRange
{
    double ceilingZ = 0.0;
    double floorZ = 0.0;
    std::int32_t ceilingHit = -1;
    std::int32_t floorHit = -1;
};

/**
 * @brief Stores the build move result data used by this part of NeoBuild.
 */
struct BuildMoveResult
{
    BuildVector3 position{};
    std::int32_t sector = -1;
    bool collided = false;
    std::int32_t hitWall = -1;
};

/**
 * @brief Stores the build near tag result data used by this part of NeoBuild.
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
 * @brief Stores the build mirror camera data used by this part of NeoBuild.
 */
struct BuildMirrorCamera
{
    BuildCamera camera{};
    std::int32_t mirrorWall = -1;
};

/**
 * @brief Provides the build intersection operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildIntersection : public virtual BuildModule
{
public:
    /**
     * @brief Handles intersect segments for this object.
     * @param a0 The a0 value used by this operation.
     * @param a1 The a1 value used by this operation.
     * @param b0 The b0 value used by this operation.
     * @param b1 The b1 value used by this operation.
     * @param intersection The intersection value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool IntersectSegments(const BuildVector2 &a0, const BuildVector2 &a1,
                           const BuildVector2 &b0, const BuildVector2 &b1,
                           BuildVector2 &intersection) const noexcept;
};

/**
 * @brief Provides the build collision operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildCollision : public virtual BuildModule
{
public:
    /**
     * @brief Checks whether inside sector is true.
     * @param sectorIndex The sector index value used by this operation.
     * @param point The point value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsInsideSector(std::int32_t sectorIndex, const BuildVector2 &point) const noexcept;
    /**
     * @brief Finds sector using the supplied value.
     * @param point The point value used by this operation.
     * @param hint The hint value used by this operation.
     * @return The find sector value.
     */
    std::int32_t FindSector(const BuildVector2 &point, std::int32_t hint = -1) const noexcept;
    /**
     * @brief Handles can see for this object.
     * @param from The from value used by this operation.
     * @param fromSector The from sector value used by this operation.
     * @param to The to value used by this operation.
     * @param toSector The to sector value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool CanSee(const BuildVector3 &from, std::int32_t fromSector,
                const BuildVector3 &to, std::int32_t toSector) const noexcept;
    /**
     * @brief Handles hit scan for this object.
     * @param origin The origin value used by this operation.
     * @param startSector The start sector value used by this operation.
     * @param direction The direction value used by this operation.
     * @param maximumDistance The maximum distance value used by this operation.
     * @param testSprites The test sprites value used by this operation.
     * @param clipType The clip type value used by this operation.
     * @return The hit scan value.
     */
    BuildRayHit HitScan(const BuildVector3 &origin, std::int32_t startSector,
                        const BuildVector3 &direction, double maximumDistance,
                        bool testSprites = true,
                        std::uint32_t clipType = 0xffffffffu) const noexcept;
    /**
     * @brief Handles clip move for this object.
     * @param position The position value used by this operation.
     * @param sector The sector value used by this operation.
     * @param delta The delta value used by this operation.
     * @param radius The radius value used by this operation.
     * @param ceilingClearance The ceiling clearance value used by this operation.
     * @param floorClearance The floor clearance value used by this operation.
     * @param clipType The clip type value used by this operation.
     * @return The clip move value.
     */
    BuildMoveResult ClipMove(const BuildVector3 &position, std::int32_t sector,
                             const BuildVector2 &delta, double radius,
                             double ceilingClearance, double floorClearance,
                             std::uint32_t clipType = 0x00010001u) const noexcept;
    /**
     * @brief Handles push move for this object.
     * @param position The position value used by this operation.
     * @param sector The sector value used by this operation.
     * @param radius The radius value used by this operation.
     * @param ceilingClearance The ceiling clearance value used by this operation.
     * @param floorClearance The floor clearance value used by this operation.
     * @param clipType The clip type value used by this operation.
     * @return The push move value.
     */
    BuildMoveResult PushMove(const BuildVector3 &position, std::int32_t sector,
                             double radius, double ceilingClearance,
                             double floorClearance,
                             std::uint32_t clipType = 0x00010001u) const noexcept;
    /**
     * @brief Returns the current z range.
     * @param position The position value used by this operation.
     * @param sector The sector value used by this operation.
     * @param wallDistance The wall distance value used by this operation.
     * @param clipType The clip type value used by this operation.
     * @return The z range value.
     */
    BuildVerticalRange GetZRange(const BuildVector3 &position, std::int32_t sector,
                                 double wallDistance = 0.0,
                                 std::uint32_t clipType = 0xffffffffu) const noexcept;
    /**
     * @brief Handles next sector neighbor z for this object.
     * @param sector The sector value used by this operation.
     * @param z The z value used by this operation.
     * @param useFloor The use floor value used by this operation.
     * @param searchAbove The search above value used by this operation.
     * @return The next sector neighbor z value.
     */
    std::int32_t NextSectorNeighborZ(std::int32_t sector, double z,
                                     bool useFloor, bool searchAbove) const noexcept;
    /**
     * @brief Handles wall front for this object.
     * @param firstWall The first wall value used by this operation.
     * @param secondWall The second wall value used by this operation.
     * @return The wall front value.
     */
    int WallFront(std::int32_t firstWall, std::int32_t secondWall) const noexcept;
    /**
     * @brief Handles sprite wall front for this object.
     * @param spriteIndex The sprite index value used by this operation.
     * @param wallIndex The wall index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SpriteWallFront(std::size_t spriteIndex, std::int32_t wallIndex) const noexcept;
    /**
     * @brief Finds near tag using the supplied value.
     * @param origin The origin value used by this operation.
     * @param sector The sector value used by this operation.
     * @param angle The angle value used by this operation.
     * @param range The range value used by this operation.
     * @param searchMask The search mask value used by this operation.
     * @return The find near tag value.
     */
    BuildNearTagResult FindNearTag(const BuildVector3 &origin, std::int32_t sector,
                                   std::int32_t angle, double range,
                                   std::uint8_t searchMask = 0x07u) const noexcept;

private:
    /**
     * @brief Handles clip move step for this object.
     * @param position The position value used by this operation.
     * @param sector The sector value used by this operation.
     * @param delta The delta value used by this operation.
     * @param radius The radius value used by this operation.
     * @param ceilingClearance The ceiling clearance value used by this operation.
     * @param floorClearance The floor clearance value used by this operation.
     * @param clipType The clip type value used by this operation.
     * @return The clip move step value.
     */
    BuildMoveResult ClipMoveStep(const BuildVector3 &position, std::int32_t sector,
                                 const BuildVector2 &delta, double radius,
                                 double ceilingClearance, double floorClearance,
                                 std::uint32_t clipType) const noexcept;
};

/**
 * @brief Provides the build geometry operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildGeometry final : public BuildIntersection, public BuildCollision
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Returns the current floor and ceiling.
     * @param sectorIndex The sector index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param ceilingZ The ceiling z value used by this operation.
     * @param floorZ The floor z value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool GetFloorAndCeiling(std::int32_t sectorIndex, std::int32_t x, std::int32_t y,
                            std::int32_t &ceilingZ, std::int32_t &floorZ) const noexcept;
    /**
     * @brief Returns the current ceiling z.
     * @param sectorIndex The sector index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return The ceiling z value.
     */
    double GetCeilingZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    /**
     * @brief Returns the current floor z.
     * @param sectorIndex The sector index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return The floor z value.
     */
    double GetFloorZ(std::int32_t sectorIndex, double x, double y) const noexcept;
    /**
     * @brief Returns the current angle.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return The angle value.
     */
    std::int32_t GetAngle(std::int32_t x, std::int32_t y) const noexcept;
    /**
     * @brief Handles rotate point for this object.
     * @param pivot The pivot value used by this operation.
     * @param point The point value used by this operation.
     * @param angle The angle value used by this operation.
     * @return The rotate point value.
     */
    BuildVector2 RotatePoint(const BuildVector2 &pivot, const BuildVector2 &point,
                             std::int32_t angle) const noexcept;
    /**
     * @brief Finds last wall using the supplied value.
     * @param wallIndex The wall index value used by this operation.
     * @return The find last wall value.
     */
    std::int32_t FindLastWall(std::int32_t wallIndex) const noexcept;
    /**
     * @brief Handles move wall point for this object.
     * @param wallIndex The wall index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @return true when the operation succeeds; otherwise false.
     */
    bool MoveWallPoint(std::int32_t wallIndex, std::int32_t x, std::int32_t y) noexcept;
    /**
     * @brief Finds sector of wall using the supplied value.
     * @param wallIndex The wall index value used by this operation.
     * @return The find sector of wall value.
     */
    std::int32_t FindSectorOfWall(std::int32_t wallIndex) const noexcept;
    /**
     * @brief Handles align ceiling slope for this object.
     * @param sectorIndex The sector index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param z The z value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool AlignCeilingSlope(std::int32_t sectorIndex, std::int32_t x,
                           std::int32_t y, std::int32_t z) noexcept;
    /**
     * @brief Handles align floor slope for this object.
     * @param sectorIndex The sector index value used by this operation.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param z The z value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool AlignFloorSlope(std::int32_t sectorIndex, std::int32_t x,
                         std::int32_t y, std::int32_t z) noexcept;
    /**
     * @brief Handles clip inside box for this object.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param wallIndex The wall index value used by this operation.
     * @param wallDistance The wall distance value used by this operation.
     * @return The clip inside box value.
     */
    int ClipInsideBox(std::int32_t x, std::int32_t y, std::int32_t wallIndex,
                      std::int32_t wallDistance) const noexcept;
    /**
     * @brief Handles clip inside box line for this object.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param a The a value used by this operation.
     * @param b The b value used by this operation.
     * @param wallDistance The wall distance value used by this operation.
     * @return The clip inside box line value.
     */
    int ClipInsideBoxLine(std::int32_t x, std::int32_t y,
                          const BuildVector2 &a, const BuildVector2 &b,
                          std::int32_t wallDistance) const noexcept;
    /**
     * @brief Handles reflect camera across wall for this object.
     * @param camera Camera state to read or update.
     * @param wallIndex The wall index value used by this operation.
     * @param mirror The mirror value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ReflectCameraAcrossWall(const BuildCamera &camera, std::int32_t wallIndex,
                                 BuildMirrorCamera &mirror) const noexcept;
};
