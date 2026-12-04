/**
 * @file BuildMapManager.cpp
 * @brief Loads and saves BUILD map data in the shared world.
 */
#include "BuildMapManager.h"

#include "BuildAssetManager.h"
#include "../Core/BuildWorld.h"
#include "../Geometry/BuildGeometry.h"
#include "../Core/BuildMirrorSystem.h"
#include "../Resources/BuildFileSystem.h"
#include "../View/BuildViewSystem.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

/**
 * @brief Stores or manages the build map reader data used by this part of the project.
 */
class BuildMapReader final
{
public:
    explicit BuildMapReader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

    bool ReadU8(std::uint8_t &value)
    {
        if (Remaining() < 1) return false;
        value = bytes_[position_++];
        return true;
    }

    bool ReadI8(std::int8_t &value)
    {
        std::uint8_t raw = 0;
        if (!ReadU8(raw)) return false;
        value = static_cast<std::int8_t>(raw);
        return true;
    }

    bool ReadU16(std::uint16_t &value)
    {
        if (Remaining() < 2) return false;
        value = static_cast<std::uint16_t>(bytes_[position_]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes_[position_ + 1]) << 8);
        position_ += 2;
        return true;
    }

    bool ReadI16(std::int16_t &value)
    {
        std::uint16_t raw = 0;
        if (!ReadU16(raw)) return false;
        value = static_cast<std::int16_t>(raw);
        return true;
    }

    bool ReadU32(std::uint32_t &value)
    {
        if (Remaining() < 4) return false;
        value = static_cast<std::uint32_t>(bytes_[position_]) |
            (static_cast<std::uint32_t>(bytes_[position_ + 1]) << 8) |
            (static_cast<std::uint32_t>(bytes_[position_ + 2]) << 16) |
            (static_cast<std::uint32_t>(bytes_[position_ + 3]) << 24);
        position_ += 4;
        return true;
    }

    bool ReadI32(std::int32_t &value)
    {
        std::uint32_t raw = 0;
        if (!ReadU32(raw)) return false;
        value = static_cast<std::int32_t>(raw);
        return true;
    }

    std::size_t Remaining() const noexcept { return bytes_.size() - position_; }

private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t position_ = 0;
};

/**
 * @brief Handles build map write u16 for this part of NeoBuild.
 * @param data Data buffer used by this operation.
 * @param value The value value used by this operation.
 */
static void BuildMapWriteU16(std::vector<std::uint8_t> &data, std::uint16_t value)
{
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>(value & 0xffu));
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

/**
 * @brief Handles build map write u32 for this part of NeoBuild.
 * @param data Data buffer used by this operation.
 * @param value The value value used by this operation.
 */
static void BuildMapWriteU32(std::vector<std::uint8_t> &data, std::uint32_t value)
{
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>(value & 0xffu));
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>((value >> 16) & 0xffu));
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>((value >> 24) & 0xffu));
}

/**
 * @brief Handles build map coordinate for this part of NeoBuild.
 * @param value The value value used by this operation.
 * @param result The result value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildMapCoordinate(double value, std::int32_t &result) noexcept
{
    if (value < static_cast<double>(std::numeric_limits<std::int32_t>::min()) ||
        value > static_cast<double>(std::numeric_limits<std::int32_t>::max()))
        return false;
    result = static_cast<std::int32_t>(value);
    return true;
}

/**
 * @brief Handles build map point in sector for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param sectorIndex The sector index value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildMapPointInSector(const BuildWorld &world, std::size_t sectorIndex,
                                  double x, double y) noexcept
{
    if (sectorIndex >= world.sectors.size()) return false;
    const BuildSector &sector = world.sectors[sectorIndex];
    const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    if (end > world.walls.size()) return false;

    bool inside = false;
    for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
    {
        const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
        if (wall.point2 < sector.firstWall || wall.point2 >= end) return false;
        const BuildWall &next = world.walls[wall.point2];
        const bool crosses = ((static_cast<double>(wall.y) > y) !=
                              (static_cast<double>(next.y) > y)) &&
            (x < (static_cast<double>(next.x - static_cast<std::int64_t>(wall.x)) *
                      (y - wall.y) /
                      (static_cast<double>(next.y) - wall.y) + wall.x));
        if (crosses) inside = !inside;
    }
    return inside;
}

/**
 * @brief Handles build validate map geometry for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildValidateMapGeometry(const BuildWorld &world)
{
    if (world.sectors.empty() || world.walls.empty() ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        world.sectors.size() > BuildMaxSectors || world.walls.size() > BuildMaxWalls ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        world.sprites.size() > BuildMaxSprites || !world.IsValid())
        return false;

    /**
     * @brief Handles wall sectors for this part of NeoBuild.
     * @return The wall sectors value.
     */
    std::vector<std::int32_t> wallSectors(world.walls.size(), -1);
    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t first = sector.firstWall;
        const std::uint64_t end = first + sector.wallCount;
        if (sector.wallCount < 3 || end > world.walls.size()) return false;

        for (std::uint64_t wallIndex = first; wallIndex < end; ++wallIndex)
        {
            std::int32_t &owner = wallSectors[static_cast<std::size_t>(wallIndex)];
            if (owner != -1) return false;
            owner = static_cast<std::int32_t>(sectorIndex);
        }
    }

    if (std::any_of(wallSectors.begin(), wallSectors.end(),
                    [](std::int32_t owner) { return owner < 0; }))
        return false;

    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t first = sector.firstWall;
        const std::uint64_t end = first + sector.wallCount;
        /**
         * @brief Handles visited for this part of NeoBuild.
         * @param wallCount The wall count value used by this operation.
         * @return The visited value.
         */
        std::vector<std::uint8_t> visited(sector.wallCount, 0);

        for (std::uint64_t start = first; start < end; ++start)
        {
            if (visited[static_cast<std::size_t>(start - first)] != 0) continue;

            std::uint64_t current = start;
            std::size_t contourLength = 0;
            for (;;)
            {
                if (current < first || current >= end) return false;
                const std::size_t localIndex = static_cast<std::size_t>(current - first);
                if (visited[localIndex] != 0)
                {
                    if (current != start || contourLength < 3) return false;
                    break;
                }

                visited[localIndex] = 1;
                ++contourLength;
                const BuildWall &wall = world.walls[static_cast<std::size_t>(current)];
                if (wall.point2 < first || wall.point2 >= end || wall.point2 == current)
                    return false;
                const BuildWall &next = world.walls[wall.point2];
                if (wall.x == next.x && wall.y == next.y) return false;
                current = wall.point2;
                if (current == start)
                {
                    if (contourLength < 3) return false;
                    break;
                }
                if (contourLength > sector.wallCount) return false;
            }
        }
    }

    for (std::size_t wallIndex = 0; wallIndex < world.walls.size(); ++wallIndex)
    {
        const BuildWall &wall = world.walls[wallIndex];
        const std::int32_t ownerSector = wallSectors[wallIndex];
        if (wall.nextWall == -1)
        {
            if (wall.nextSector != -1) return false;
            continue;
        }

        if (wall.nextWall < 0 || static_cast<std::size_t>(wall.nextWall) >= world.walls.size() ||
            wall.nextSector < 0 || static_cast<std::size_t>(wall.nextSector) >= world.sectors.size() ||
            wall.nextWall == static_cast<std::int32_t>(wallIndex) ||
            wallSectors[static_cast<std::size_t>(wall.nextWall)] != wall.nextSector ||
            wall.nextSector == ownerSector)
            return false;

        const BuildWall &paired = world.walls[static_cast<std::size_t>(wall.nextWall)];
        if (paired.nextWall != static_cast<std::int32_t>(wallIndex) ||
            paired.nextSector != ownerSector)
            return false;
    }

    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.sector < -1 ||
            sprite.sector >= static_cast<std::int32_t>(world.sectors.size()))
            return false;
    }
    return true;
}

bool BuildMapManager::Load(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world || !imports_->assets) return false;

    std::vector<std::uint8_t> data;
    if (!imports_->assets->ReadAsset(path, data)) return false;

    /**
     * @brief Handles reader for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The reader value.
     */
    BuildMapReader reader(data);
    std::int32_t version = 0;
    std::int32_t playerX = 0;
    std::int32_t playerY = 0;
    std::int32_t playerZ = 0;
    std::int16_t playerAngle = 0;
    std::int16_t playerSector = -1;
    std::int16_t sectorCount = 0;

    if (!reader.ReadI32(version) || version != 7 ||
        /**
         * @brief Handles read i32 for this part of NeoBuild.
         * @param playerX The player x value used by this operation.
         * @return The read i32 value.
         */
        !reader.ReadI32(playerX) || !reader.ReadI32(playerY) || !reader.ReadI32(playerZ) ||
        /**
         * @brief Handles read i16 for this part of NeoBuild.
         * @param playerAngle The player angle value used by this operation.
         * @return The read i16 value.
         */
        !reader.ReadI16(playerAngle) || !reader.ReadI16(playerSector) ||
        /**
         * @brief Handles read i16 for this part of NeoBuild.
         * @param sectorCount The sector count value used by this operation.
         * @return The read i16 value.
         */
        !reader.ReadI16(sectorCount) || sectorCount < 0 ||
        sectorCount > static_cast<std::int16_t>(BuildMaxSectors))
        return false;

    BuildCamera camera = imports_->world->camera;
    camera.position = { static_cast<double>(playerX), static_cast<double>(playerY), static_cast<double>(playerZ) };
    camera.angle = playerAngle & 2047;
    camera.sector = playerSector;

    /**
     * @brief Handles sectors for this part of NeoBuild.
     * @return The sectors value.
     */
    std::vector<BuildSector> sectors(static_cast<std::size_t>(sectorCount));
    for (BuildSector &sector : sectors)
    {
        std::int16_t firstWall = 0;
        std::int16_t wallCount = 0;
        if (!reader.ReadI16(firstWall) || !reader.ReadI16(wallCount) ||
            !reader.ReadI32(sector.ceilingZ) || !reader.ReadI32(sector.floorZ) ||
            !reader.ReadU16(sector.ceilingFlags) || !reader.ReadU16(sector.floorFlags) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param ceilingTexture The ceiling texture value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sector.ceilingTexture) || !reader.ReadI16(sector.ceilingSlope) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param ceilingShade The ceiling shade value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(sector.ceilingShade) || !reader.ReadU8(sector.ceilingPalette) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param ceilingXPan The ceiling x pan value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(sector.ceilingXPan) || !reader.ReadU8(sector.ceilingYPan) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param floorTexture The floor texture value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sector.floorTexture) || !reader.ReadI16(sector.floorSlope) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param floorShade The floor shade value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(sector.floorShade) || !reader.ReadU8(sector.floorPalette) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param floorXPan The floor x pan value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(sector.floorXPan) || !reader.ReadU8(sector.floorYPan) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param visibility The visibility value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(sector.visibility) || !reader.ReadU8(sector.reserved) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param lotag The lotag value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sector.lotag) || !reader.ReadI16(sector.hitag) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param extra The extra value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sector.extra))
            return false;

        if (firstWall < 0 || wallCount < 0) return false;
        sector.firstWall = static_cast<std::uint32_t>(firstWall);
        sector.wallCount = static_cast<std::uint32_t>(wallCount);
    }

    std::int16_t wallCount = 0;
    if (!reader.ReadI16(wallCount) || wallCount < 0 ||
        wallCount > static_cast<std::int16_t>(BuildMaxWalls))
        return false;

    /**
     * @brief Handles walls for this part of NeoBuild.
     * @return The walls value.
     */
    std::vector<BuildWall> walls(static_cast<std::size_t>(wallCount));
    for (BuildWall &wall : walls)
    {
        std::int16_t point2 = -1;
        std::int16_t nextWall = -1;
        std::int16_t nextSector = -1;
        if (!reader.ReadI32(wall.x) || !reader.ReadI32(wall.y) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param point2 The point2 value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(point2) || !reader.ReadI16(nextWall) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param nextSector The next sector value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(nextSector) || !reader.ReadU16(wall.flags) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param texture The texture value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(wall.texture) || !reader.ReadI16(wall.overTexture) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param shade The shade value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(wall.shade) || !reader.ReadU8(wall.palette) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param xRepeat The x repeat value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(wall.xRepeat) || !reader.ReadU8(wall.yRepeat) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param xPan The x pan value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(wall.xPan) || !reader.ReadU8(wall.yPan) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param lotag The lotag value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(wall.lotag) || !reader.ReadI16(wall.hitag) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param extra The extra value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(wall.extra))
            return false;
        if (point2 < 0 || point2 >= wallCount || nextWall < -1 || nextWall >= wallCount ||
            nextSector < -1 || nextSector >= sectorCount) return false;
        wall.point2 = static_cast<std::uint32_t>(point2);
        wall.nextWall = nextWall;
        wall.nextSector = nextSector;
    }

    std::int16_t spriteCount = 0;
    if (!reader.ReadI16(spriteCount) || spriteCount < 0 ||
        spriteCount > static_cast<std::int16_t>(BuildMaxSprites))
        return false;

    /**
     * @brief Handles sprites for this part of NeoBuild.
     * @return The sprites value.
     */
    std::vector<BuildSprite> sprites(static_cast<std::size_t>(spriteCount));
    for (BuildSprite &sprite : sprites)
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::int32_t z = 0;
        std::uint8_t filler = 0; // padding byte after clipdist in the 44-byte v7 sprite record
        if (!reader.ReadI32(x) || !reader.ReadI32(y) || !reader.ReadI32(z) ||
            !reader.ReadU16(sprite.flags) || !reader.ReadI16(sprite.texture) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param shade The shade value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(sprite.shade) || !reader.ReadU8(sprite.palette) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param clipDistance The clip distance value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(sprite.clipDistance) || !reader.ReadU8(filler) || !reader.ReadU8(sprite.xRepeat) ||
            /**
             * @brief Handles read u8 for this part of NeoBuild.
             * @param yRepeat The y repeat value used by this operation.
             * @return The read u8 value.
             */
            !reader.ReadU8(sprite.yRepeat) || !reader.ReadI8(sprite.xOffset) ||
            /**
             * @brief Handles read i8 for this part of NeoBuild.
             * @param yOffset The y offset value used by this operation.
             * @return The read i8 value.
             */
            !reader.ReadI8(sprite.yOffset) || !reader.ReadI16(sprite.sector) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param status The status value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sprite.status) || !reader.ReadI16(sprite.angle) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param owner The owner value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sprite.owner) || !reader.ReadI16(sprite.xVelocity) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param yVelocity The y velocity value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sprite.yVelocity) || !reader.ReadI16(sprite.zVelocity) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param lotag The lotag value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sprite.lotag) || !reader.ReadI16(sprite.hitag) ||
            /**
             * @brief Handles read i16 for this part of NeoBuild.
             * @param extra The extra value used by this operation.
             * @return The read i16 value.
             */
            !reader.ReadI16(sprite.extra))
            return false;

        sprite.position = { static_cast<double>(x), static_cast<double>(y), static_cast<double>(z) };
    }

    if (reader.Remaining() != 0) return false;

    BuildWorld candidate;
    candidate.sectors = std::move(sectors);
    candidate.walls = std::move(walls);
    candidate.sprites = std::move(sprites);
    if (!BuildValidateMapGeometry(candidate)) return false;

    if (camera.sector < 0 ||
        camera.sector >= static_cast<std::int32_t>(candidate.sectors.size()) ||
        /**
         * @brief Handles build map point in sector for this part of NeoBuild.
         * @param candidate The candidate value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The build map point in sector value.
         */
        !BuildMapPointInSector(candidate, static_cast<std::size_t>(camera.sector),
                               camera.position.x, camera.position.y))
    {
        camera.sector = -1;
        for (std::size_t sectorIndex = 0; sectorIndex < candidate.sectors.size(); ++sectorIndex)
        {
            if (!BuildMapPointInSector(candidate, sectorIndex,
                                       camera.position.x, camera.position.y))
                continue;
            camera.sector = static_cast<std::int32_t>(sectorIndex);
            break;
        }
        if (camera.sector < 0) return false;
    }
    camera.angle &= 2047;

    BuildWorld &world = *imports_->world;
    world.sectors = std::move(candidate.sectors);
    world.walls = std::move(candidate.walls);
    world.sprites = std::move(candidate.sprites);
    world.camera = camera;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.automapWallVisibility.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.automapSpriteVisibility.clear();
    if (imports_->mirrors) imports_->mirrors->Clear();
    if (imports_->view) imports_->view->SetCamera(camera);
    world.mapVersion = version;
    world.mapName = path.filename().string();
    ++world.frameNumber;
    return true;
}

bool BuildMapManager::Save(const std::filesystem::path &path) const
{
    if (!imports_ || !imports_->world || !imports_->fileSystem) return false;
    const BuildWorld &world = *imports_->world;
    if (!BuildValidateMapGeometry(world) || world.camera.sector < 0 ||
        static_cast<std::size_t>(world.camera.sector) >= world.sectors.size() ||
        /**
         * @brief Handles build map point in sector for this part of NeoBuild.
         * @param world Map and world data used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The build map point in sector value.
         */
        !BuildMapPointInSector(world, static_cast<std::size_t>(world.camera.sector),
                               world.camera.position.x, world.camera.position.y))
        return false;

    std::int32_t playerX = 0;
    std::int32_t playerY = 0;
    std::int32_t playerZ = 0;
    if (!BuildMapCoordinate(world.camera.position.x, playerX) ||
        /**
         * @brief Handles build map coordinate for this part of NeoBuild.
         * @param y The y value used by this operation.
         * @param playerY The player y value used by this operation.
         * @return The build map coordinate value.
         */
        !BuildMapCoordinate(world.camera.position.y, playerY) ||
        /**
         * @brief Handles build map coordinate for this part of NeoBuild.
         * @param z The z value used by this operation.
         * @param playerZ The player z value used by this operation.
         * @return The build map coordinate value.
         */
        !BuildMapCoordinate(world.camera.position.z, playerZ))
        return false;

    std::vector<std::uint8_t> data;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The reserve value.
     */
    data.reserve(24u + world.sectors.size() * 40u + world.walls.size() * 32u + world.sprites.size() * 44u);
    /**
     * @brief Handles build map write u32 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u32 value.
     */
    BuildMapWriteU32(data, 7);
    /**
     * @brief Handles build map write u32 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u32 value.
     */
    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerX));
    /**
     * @brief Handles build map write u32 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u32 value.
     */
    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerY));
    /**
     * @brief Handles build map write u32 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u32 value.
     */
    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerZ));
    /**
     * @brief Handles build map write u16 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u16 value.
     */
    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.camera.angle));
    /**
     * @brief Handles build map write u16 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u16 value.
     */
    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.camera.sector));
    /**
     * @brief Handles build map write u16 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u16 value.
     */
    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.sectors.size()));

    for (const BuildSector &sector : world.sectors)
    {
        if (sector.firstWall > std::numeric_limits<std::uint16_t>::max() ||
            /**
             * @brief Handles max for this part of NeoBuild.
             * @return The max value.
             */
            sector.wallCount > std::numeric_limits<std::uint16_t>::max()) return false;
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.firstWall));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.wallCount));
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(sector.ceilingZ));
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(sector.floorZ));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @param ceilingFlags The ceiling flags value used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, sector.ceilingFlags);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @param floorFlags The floor flags value used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, sector.floorFlags);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.ceilingTexture));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.ceilingSlope));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sector.ceilingShade));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param ceilingPalette The ceiling palette value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.ceilingPalette);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param ceilingXPan The ceiling x pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.ceilingXPan);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param ceilingYPan The ceiling y pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.ceilingYPan);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.floorTexture));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.floorSlope));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sector.floorShade));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param floorPalette The floor palette value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.floorPalette);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param floorXPan The floor x pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.floorXPan);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param floorYPan The floor y pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.floorYPan);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sector.visibility));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param reserved The reserved value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sector.reserved);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.lotag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.hitag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.extra));
    }

    /**
     * @brief Handles build map write u16 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u16 value.
     */
    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(wall.x));
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(wall.y));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.point2));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.nextWall));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.nextSector));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @param flags The flags value used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, wall.flags);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.texture));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.overTexture));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(wall.shade));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param palette Palette index.
         * @return The push_back value.
         */
        data.push_back(wall.palette);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param xRepeat The x repeat value used by this operation.
         * @return The push_back value.
         */
        data.push_back(wall.xRepeat);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param yRepeat The y repeat value used by this operation.
         * @return The push_back value.
         */
        data.push_back(wall.yRepeat);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param xPan The x pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(wall.xPan);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param yPan The y pan value used by this operation.
         * @return The push_back value.
         */
        data.push_back(wall.yPan);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.lotag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.hitag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.extra));
    }

    /**
     * @brief Handles build map write u16 for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The build map write u16 value.
     */
    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.sprites.size()));
    for (const BuildSprite &sprite : world.sprites)
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::int32_t z = 0;
        if (!BuildMapCoordinate(sprite.position.x, x) ||
            /**
             * @brief Handles build map coordinate for this part of NeoBuild.
             * @param y The y value used by this operation.
             * @param y The y value used by this operation.
             * @return The build map coordinate value.
             */
            !BuildMapCoordinate(sprite.position.y, y) ||
            /**
             * @brief Handles build map coordinate for this part of NeoBuild.
             * @param z The z value used by this operation.
             * @param z The z value used by this operation.
             * @return The build map coordinate value.
             */
            !BuildMapCoordinate(sprite.position.z, z))
            return false;

        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(x));
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(y));
        /**
         * @brief Handles build map write u32 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u32 value.
         */
        BuildMapWriteU32(data, static_cast<std::uint32_t>(z));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @param flags The flags value used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, sprite.flags);
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.texture));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sprite.shade));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param palette Palette index.
         * @return The push_back value.
         */
        data.push_back(sprite.palette);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param clipDistance The clip distance value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sprite.clipDistance);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(0);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param xRepeat The x repeat value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sprite.xRepeat);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param yRepeat The y repeat value used by this operation.
         * @return The push_back value.
         */
        data.push_back(sprite.yRepeat);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sprite.xOffset));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>(sprite.yOffset));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.sector));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.status));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.angle));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.owner));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.xVelocity));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.yVelocity));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.zVelocity));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.lotag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.hitag));
        /**
         * @brief Handles build map write u16 for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The build map write u16 value.
         */
        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.extra));
    }

    return imports_->fileSystem->WriteFile(path, data);
}
