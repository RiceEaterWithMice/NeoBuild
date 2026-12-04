/**
 * @file BuildMapManager.cpp
 * @brief Loads BUILD v7 maps into BuildWorld and writes edited sectors, walls and sprites back to map files.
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

static void BuildMapWriteU16(std::vector<std::uint8_t> &data, std::uint16_t value)
{

    data.push_back(static_cast<std::uint8_t>(value & 0xffu));

    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

static void BuildMapWriteU32(std::vector<std::uint8_t> &data, std::uint32_t value)
{

    data.push_back(static_cast<std::uint8_t>(value & 0xffu));

    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));

    data.push_back(static_cast<std::uint8_t>((value >> 16) & 0xffu));

    data.push_back(static_cast<std::uint8_t>((value >> 24) & 0xffu));
}

static bool BuildMapCoordinate(double value, std::int32_t &result) noexcept
{
    if (value < static_cast<double>(std::numeric_limits<std::int32_t>::min()) ||
        value > static_cast<double>(std::numeric_limits<std::int32_t>::max()))
        return false;
    result = static_cast<std::int32_t>(value);
    return true;
}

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

static bool BuildValidateMapGeometry(const BuildWorld &world)
{
    if (world.sectors.empty() || world.walls.empty() ||

        world.sectors.size() > BuildMaxSectors || world.walls.size() > BuildMaxWalls ||

        world.sprites.size() > BuildMaxSprites || !world.IsValid())
        return false;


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


    BuildMapReader reader(data);
    std::int32_t version = 0;
    std::int32_t playerX = 0;
    std::int32_t playerY = 0;
    std::int32_t playerZ = 0;
    std::int16_t playerAngle = 0;
    std::int16_t playerSector = -1;
    std::int16_t sectorCount = 0;

    if (!reader.ReadI32(version) || version != 7 ||

        !reader.ReadI32(playerX) || !reader.ReadI32(playerY) || !reader.ReadI32(playerZ) ||

        !reader.ReadI16(playerAngle) || !reader.ReadI16(playerSector) ||

        !reader.ReadI16(sectorCount) || sectorCount < 0 ||
        sectorCount > static_cast<std::int16_t>(BuildMaxSectors))
        return false;

    BuildCamera camera = imports_->world->camera;
    camera.position = { static_cast<double>(playerX), static_cast<double>(playerY), static_cast<double>(playerZ) };
    camera.angle = playerAngle & 2047;
    camera.sector = playerSector;


    std::vector<BuildSector> sectors(static_cast<std::size_t>(sectorCount));
    for (BuildSector &sector : sectors)
    {
        std::int16_t firstWall = 0;
        std::int16_t wallCount = 0;
        if (!reader.ReadI16(firstWall) || !reader.ReadI16(wallCount) ||
            !reader.ReadI32(sector.ceilingZ) || !reader.ReadI32(sector.floorZ) ||
            !reader.ReadU16(sector.ceilingFlags) || !reader.ReadU16(sector.floorFlags) ||

            !reader.ReadI16(sector.ceilingTexture) || !reader.ReadI16(sector.ceilingSlope) ||

            !reader.ReadI8(sector.ceilingShade) || !reader.ReadU8(sector.ceilingPalette) ||

            !reader.ReadU8(sector.ceilingXPan) || !reader.ReadU8(sector.ceilingYPan) ||

            !reader.ReadI16(sector.floorTexture) || !reader.ReadI16(sector.floorSlope) ||

            !reader.ReadI8(sector.floorShade) || !reader.ReadU8(sector.floorPalette) ||

            !reader.ReadU8(sector.floorXPan) || !reader.ReadU8(sector.floorYPan) ||

            !reader.ReadI8(sector.visibility) || !reader.ReadU8(sector.reserved) ||

            !reader.ReadI16(sector.lotag) || !reader.ReadI16(sector.hitag) ||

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


    std::vector<BuildWall> walls(static_cast<std::size_t>(wallCount));
    for (BuildWall &wall : walls)
    {
        std::int16_t point2 = -1;
        std::int16_t nextWall = -1;
        std::int16_t nextSector = -1;
        if (!reader.ReadI32(wall.x) || !reader.ReadI32(wall.y) ||

            !reader.ReadI16(point2) || !reader.ReadI16(nextWall) ||

            !reader.ReadI16(nextSector) || !reader.ReadU16(wall.flags) ||

            !reader.ReadI16(wall.texture) || !reader.ReadI16(wall.overTexture) ||

            !reader.ReadI8(wall.shade) || !reader.ReadU8(wall.palette) ||

            !reader.ReadU8(wall.xRepeat) || !reader.ReadU8(wall.yRepeat) ||

            !reader.ReadU8(wall.xPan) || !reader.ReadU8(wall.yPan) ||

            !reader.ReadI16(wall.lotag) || !reader.ReadI16(wall.hitag) ||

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


    std::vector<BuildSprite> sprites(static_cast<std::size_t>(spriteCount));
    for (BuildSprite &sprite : sprites)
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::int32_t z = 0;
        std::uint8_t filler = 0; // padding byte after clipdist in the 44-byte v7 sprite record
        if (!reader.ReadI32(x) || !reader.ReadI32(y) || !reader.ReadI32(z) ||
            !reader.ReadU16(sprite.flags) || !reader.ReadI16(sprite.texture) ||

            !reader.ReadI8(sprite.shade) || !reader.ReadU8(sprite.palette) ||

            !reader.ReadU8(sprite.clipDistance) || !reader.ReadU8(filler) || !reader.ReadU8(sprite.xRepeat) ||

            !reader.ReadU8(sprite.yRepeat) || !reader.ReadI8(sprite.xOffset) ||

            !reader.ReadI8(sprite.yOffset) || !reader.ReadI16(sprite.sector) ||

            !reader.ReadI16(sprite.status) || !reader.ReadI16(sprite.angle) ||

            !reader.ReadI16(sprite.owner) || !reader.ReadI16(sprite.xVelocity) ||

            !reader.ReadI16(sprite.yVelocity) || !reader.ReadI16(sprite.zVelocity) ||

            !reader.ReadI16(sprite.lotag) || !reader.ReadI16(sprite.hitag) ||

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

    world.automapWallVisibility.clear();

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

        !BuildMapPointInSector(world, static_cast<std::size_t>(world.camera.sector),
                               world.camera.position.x, world.camera.position.y))
        return false;

    std::int32_t playerX = 0;
    std::int32_t playerY = 0;
    std::int32_t playerZ = 0;
    if (!BuildMapCoordinate(world.camera.position.x, playerX) ||

        !BuildMapCoordinate(world.camera.position.y, playerY) ||

        !BuildMapCoordinate(world.camera.position.z, playerZ))
        return false;

    std::vector<std::uint8_t> data;

    data.reserve(24u + world.sectors.size() * 40u + world.walls.size() * 32u + world.sprites.size() * 44u);

    BuildMapWriteU32(data, 7);

    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerX));

    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerY));

    BuildMapWriteU32(data, static_cast<std::uint32_t>(playerZ));

    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.camera.angle));

    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.camera.sector));

    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.sectors.size()));

    for (const BuildSector &sector : world.sectors)
    {
        if (sector.firstWall > std::numeric_limits<std::uint16_t>::max() ||

            sector.wallCount > std::numeric_limits<std::uint16_t>::max()) return false;

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.firstWall));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.wallCount));

        BuildMapWriteU32(data, static_cast<std::uint32_t>(sector.ceilingZ));

        BuildMapWriteU32(data, static_cast<std::uint32_t>(sector.floorZ));

        BuildMapWriteU16(data, sector.ceilingFlags);

        BuildMapWriteU16(data, sector.floorFlags);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.ceilingTexture));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.ceilingSlope));

        data.push_back(static_cast<std::uint8_t>(sector.ceilingShade));

        data.push_back(sector.ceilingPalette);

        data.push_back(sector.ceilingXPan);

        data.push_back(sector.ceilingYPan);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.floorTexture));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.floorSlope));

        data.push_back(static_cast<std::uint8_t>(sector.floorShade));

        data.push_back(sector.floorPalette);

        data.push_back(sector.floorXPan);

        data.push_back(sector.floorYPan);

        data.push_back(static_cast<std::uint8_t>(sector.visibility));

        data.push_back(sector.reserved);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.lotag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.hitag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sector.extra));
    }


    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {

        BuildMapWriteU32(data, static_cast<std::uint32_t>(wall.x));

        BuildMapWriteU32(data, static_cast<std::uint32_t>(wall.y));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.point2));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.nextWall));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.nextSector));

        BuildMapWriteU16(data, wall.flags);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.texture));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.overTexture));

        data.push_back(static_cast<std::uint8_t>(wall.shade));

        data.push_back(wall.palette);

        data.push_back(wall.xRepeat);

        data.push_back(wall.yRepeat);

        data.push_back(wall.xPan);

        data.push_back(wall.yPan);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.lotag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.hitag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(wall.extra));
    }


    BuildMapWriteU16(data, static_cast<std::uint16_t>(world.sprites.size()));
    for (const BuildSprite &sprite : world.sprites)
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::int32_t z = 0;
        if (!BuildMapCoordinate(sprite.position.x, x) ||

            !BuildMapCoordinate(sprite.position.y, y) ||

            !BuildMapCoordinate(sprite.position.z, z))
            return false;


        BuildMapWriteU32(data, static_cast<std::uint32_t>(x));

        BuildMapWriteU32(data, static_cast<std::uint32_t>(y));

        BuildMapWriteU32(data, static_cast<std::uint32_t>(z));

        BuildMapWriteU16(data, sprite.flags);

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.texture));

        data.push_back(static_cast<std::uint8_t>(sprite.shade));

        data.push_back(sprite.palette);

        data.push_back(sprite.clipDistance);

        data.push_back(0);

        data.push_back(sprite.xRepeat);

        data.push_back(sprite.yRepeat);

        data.push_back(static_cast<std::uint8_t>(sprite.xOffset));

        data.push_back(static_cast<std::uint8_t>(sprite.yOffset));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.sector));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.status));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.angle));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.owner));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.xVelocity));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.yVelocity));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.zVelocity));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.lotag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.hitag));

        BuildMapWriteU16(data, static_cast<std::uint16_t>(sprite.extra));
    }

    return imports_->fileSystem->WriteFile(path, data);
}
