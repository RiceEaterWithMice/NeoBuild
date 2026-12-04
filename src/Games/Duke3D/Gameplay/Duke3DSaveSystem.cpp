/**
 * @file Duke3DSaveSystem.cpp
 * @brief Saves and restores the current Duke3D game state.
 */
#include "Duke3DSaveSystem.h"

#include "Duke3DActorSystem.h"
#include "Duke3DScriptRuntime.h"
#include "Duke3DPickupSystem.h"
#include "Duke3DWorldInteraction.h"
#include "Duke3DWorldSimulation.h"
#include "Duke3DWorldObjectSystem.h"
#include "Duke3DEpisodeSystem.h"

#include <Core/BuildWorld.h>
#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cctype>
#include <utility>
#include <limits>
#include <map>
#include <vector>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr std::uint32_t SaveVersion = 9;
constexpr std::size_t MaximumSaveSize = 32u * 1024u * 1024u;
constexpr std::uint32_t MaximumVariableCount = 64;
constexpr std::uint32_t MaximumActorCount = 4096;
constexpr std::uint32_t MaximumMotionCount = static_cast<std::uint32_t>(BuildMaxSectors * 2u);

/**
 * @brief Stores or manages the byte writer data used by this part of the project.
 */
class ByteWriter final
{
public:
    void U8(std::uint8_t value) { bytes_.push_back(value); }
    void U16(std::uint16_t value)
    {
        U8(static_cast<std::uint8_t>(value));
        U8(static_cast<std::uint8_t>(value >> 8));
    }
    void U32(std::uint32_t value)
    {
        for (unsigned shift = 0; shift < 32; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void U64(std::uint64_t value)
    {
        for (unsigned shift = 0; shift < 64; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void I32(std::int32_t value) { U32(static_cast<std::uint32_t>(value)); }
    void Double(double value)
    {
        std::uint64_t bits = 0;
        static_assert(sizeof(bits) == sizeof(value), "Save format expects 64-bit doubles");
        std::memcpy(&bits, &value, sizeof(bits));
        U64(bits);
    }
    bool String(const std::string &value)
    {
        if (value.size() > 1024) return false;
        U32(static_cast<std::uint32_t>(value.size()));
        bytes_.insert(bytes_.end(), value.begin(), value.end());
        return true;
    }
    const std::vector<std::uint8_t> &Bytes() const noexcept { return bytes_; }
    std::vector<std::uint8_t> Take() { return std::move(bytes_); }

private:
    std::vector<std::uint8_t> bytes_;
};

/**
 * @brief Stores or manages the byte reader data used by this part of the project.
 */
class ByteReader final
{
public:
    explicit ByteReader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

    bool U8(std::uint8_t &value)
    {
        if (position_ >= bytes_.size()) return false;
        value = bytes_[position_++];
        return true;
    }
    bool U16(std::uint16_t &value)
    {
        std::uint8_t low = 0, high = 0;
        if (!U8(low) || !U8(high)) return false;
        value = static_cast<std::uint16_t>(low | (static_cast<std::uint16_t>(high) << 8));
        return true;
    }
    bool U32(std::uint32_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
        {
            std::uint8_t byte = 0;
            if (!U8(byte)) return false;
            value |= static_cast<std::uint32_t>(byte) << shift;
        }
        return true;
    }
    bool U64(std::uint64_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 64; shift += 8)
        {
            std::uint8_t byte = 0;
            if (!U8(byte)) return false;
            value |= static_cast<std::uint64_t>(byte) << shift;
        }
        return true;
    }
    bool I32(std::int32_t &value)
    {
        std::uint32_t raw = 0;
        if (!U32(raw)) return false;
        value = static_cast<std::int32_t>(raw);
        return true;
    }
    bool Double(double &value)
    {
        std::uint64_t bits = 0;
        if (!U64(bits)) return false;
        std::memcpy(&value, &bits, sizeof(value));
        return std::isfinite(value);
    }
    bool String(std::string &value, std::size_t maximum = 1024)
    {
        std::uint32_t size = 0;
        if (!U32(size) || size > maximum || size > Remaining()) return false;
        value.assign(reinterpret_cast<const char *>(bytes_.data() + position_), size);
        position_ += size;
        return true;
    }
    std::size_t Remaining() const noexcept { return bytes_.size() - position_; }
    bool Finished() const noexcept { return position_ == bytes_.size(); }

private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t position_ = 0;
};

/**
 * @brief Handles hash bytes for this part of Duke3D.
 * @param data Game data used by this operation.
 * @param size The size value used by this operation.
 * @return The hash bytes value.
 */
std::uint64_t HashBytes(const std::uint8_t *data, std::size_t size) noexcept
{
    std::uint64_t hash = 14695981039346656037ull;
    for (std::size_t index = 0; index < size; ++index)
    {
        hash ^= data[index];
        hash *= 1099511628211ull;
    }
    return hash;
}

/**
 * @brief Returns the current map layout hash.
 * @param world Map and world data used by this operation.
 * @return The get map layout hash value.
 */
std::uint64_t GetMapLayoutHash(const BuildWorld &world)
{
    ByteWriter layout;
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param mapVersion The map version value used by this operation.
     * @return The i32 value.
     */
    layout.I32(world.mapVersion);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    layout.U32(static_cast<std::uint32_t>(world.sectors.size()));
    for (const BuildSector &sector : world.sectors)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param firstWall The first wall value used by this operation.
         * @return The u32 value.
         */
        layout.U32(sector.firstWall);
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param wallCount The wall count value used by this operation.
         * @return The u32 value.
         */
        layout.U32(sector.wallCount);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param ceilingTexture The ceiling texture value used by this operation.
         * @return The i32 value.
         */
        layout.I32(sector.ceilingTexture);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param floorTexture The floor texture value used by this operation.
         * @return The i32 value.
         */
        layout.I32(sector.floorTexture);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param lotag The lotag value used by this operation.
         * @return The i32 value.
         */
        layout.I32(sector.lotag);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param hitag The hitag value used by this operation.
         * @return The i32 value.
         */
        layout.I32(sector.hitag);
    }
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    layout.U32(static_cast<std::uint32_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param point2 The point2 value used by this operation.
         * @return The u32 value.
         */
        layout.U32(wall.point2);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param nextWall The next wall value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.nextWall);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param nextSector The next sector value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.nextSector);
        /**
         * @brief Handles u16 for this part of Duke3D.
         * @param flags The flags value used by this operation.
         * @return The u16 value.
         */
        layout.U16(wall.flags);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param texture The texture value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.texture);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param overTexture The over texture value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.overTexture);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param lotag The lotag value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.lotag);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param hitag The hitag value used by this operation.
         * @return The i32 value.
         */
        layout.I32(wall.hitag);
    }
    return HashBytes(layout.Bytes().data(), layout.Bytes().size());
}

/**
 * @brief Handles write sprite for this part of Duke3D.
 * @param writer The writer value used by this operation.
 * @param sprite Sprite being moved or checked.
 */
void WriteSprite(ByteWriter &writer, const BuildSprite &sprite)
{
    /**
     * @brief Handles double for this part of Duke3D.
     * @param x The x value used by this operation.
     * @return The double value.
     */
    writer.Double(sprite.position.x);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param y The y value used by this operation.
     * @return The double value.
     */
    writer.Double(sprite.position.y);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param z The z value used by this operation.
     * @return The double value.
     */
    writer.Double(sprite.position.z);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param sector Index of the map sector for this position.
     * @return The i32 value.
     */
    writer.I32(sprite.sector);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param status The status value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.status);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param texture The texture value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.texture);
    /**
     * @brief Handles u16 for this part of Duke3D.
     * @param flags The flags value used by this operation.
     * @return The u16 value.
     */
    writer.U16(sprite.flags);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @param palette The palette value used by this operation.
     * @return The u8 value.
     */
    writer.U8(sprite.palette);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param shade The shade value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.shade);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @param clipDistance The clip distance value used by this operation.
     * @return The u8 value.
     */
    writer.U8(sprite.clipDistance);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @param xRepeat The x repeat value used by this operation.
     * @return The u8 value.
     */
    writer.U8(sprite.xRepeat);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @param yRepeat The y repeat value used by this operation.
     * @return The u8 value.
     */
    writer.U8(sprite.yRepeat);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param xOffset The x offset value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.xOffset);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param yOffset The y offset value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.yOffset);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param angle Direction in Build's angle units.
     * @return The i32 value.
     */
    writer.I32(sprite.angle);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param owner The owner value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.owner);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param xVelocity The x velocity value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.xVelocity);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param yVelocity The y velocity value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.yVelocity);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param zVelocity The z velocity value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.zVelocity);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param lotag The lotag value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.lotag);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param hitag The hitag value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.hitag);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param extra The extra value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.extra);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param voxelAsset The voxel asset value used by this operation.
     * @return The i32 value.
     */
    writer.I32(sprite.voxelAsset);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param voxelScale The voxel scale value used by this operation.
     * @return The double value.
     */
    writer.Double(sprite.voxelScale);
}

/**
 * @brief Handles read sprite for this part of Duke3D.
 * @param reader The reader value used by this operation.
 * @param sprite Sprite being moved or checked.
 * @return true when the operation succeeds; otherwise false.
 */
bool ReadSprite(ByteReader &reader, BuildSprite &sprite)
{
    std::int32_t sector = 0, status = 0, texture = 0, shade = 0;
    std::int32_t xOffset = 0, yOffset = 0, angle = 0, owner = 0;
    std::int32_t xVelocity = 0, yVelocity = 0, zVelocity = 0;
    std::int32_t lotag = 0, hitag = 0, extra = 0, voxelAsset = 0;
    if (!reader.Double(sprite.position.x) || !reader.Double(sprite.position.y) ||
        !reader.Double(sprite.position.z) || !reader.I32(sector) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param status The status value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(status) || !reader.I32(texture) || !reader.U16(sprite.flags) ||
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @param palette The palette value used by this operation.
         * @return The u8 value.
         */
        !reader.U8(sprite.palette) || !reader.I32(shade) ||
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @param clipDistance The clip distance value used by this operation.
         * @return The u8 value.
         */
        !reader.U8(sprite.clipDistance) || !reader.U8(sprite.xRepeat) ||
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @param yRepeat The y repeat value used by this operation.
         * @return The u8 value.
         */
        !reader.U8(sprite.yRepeat) || !reader.I32(xOffset) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param yOffset The y offset value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(yOffset) || !reader.I32(angle) || !reader.I32(owner) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param xVelocity The x velocity value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(xVelocity) || !reader.I32(yVelocity) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param zVelocity The z velocity value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(zVelocity) || !reader.I32(lotag) || !reader.I32(hitag) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param extra The extra value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(extra) || !reader.I32(voxelAsset) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param voxelScale The voxel scale value used by this operation.
         * @return The double value.
         */
        !reader.Double(sprite.voxelScale))
        return false;

    if (sector < INT16_MIN || sector > INT16_MAX || status < INT16_MIN || status > INT16_MAX ||
        texture < INT16_MIN || texture > INT16_MAX || shade < INT8_MIN || shade > INT8_MAX ||
        xOffset < INT8_MIN || xOffset > INT8_MAX || yOffset < INT8_MIN || yOffset > INT8_MAX ||
        angle < INT16_MIN || angle > INT16_MAX || owner < INT16_MIN || owner > INT16_MAX ||
        xVelocity < INT16_MIN || xVelocity > INT16_MAX || yVelocity < INT16_MIN || yVelocity > INT16_MAX ||
        zVelocity < INT16_MIN || zVelocity > INT16_MAX || lotag < INT16_MIN || lotag > INT16_MAX ||
        hitag < INT16_MIN || hitag > INT16_MAX || extra < INT16_MIN || extra > INT16_MAX ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param voxelScale The voxel scale value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(sprite.voxelScale))
        return false;

    sprite.sector = static_cast<std::int16_t>(sector);
    sprite.status = static_cast<std::int16_t>(status);
    sprite.texture = static_cast<std::int16_t>(texture);
    sprite.shade = static_cast<std::int8_t>(shade);
    sprite.xOffset = static_cast<std::int8_t>(xOffset);
    sprite.yOffset = static_cast<std::int8_t>(yOffset);
    sprite.angle = static_cast<std::int16_t>(angle);
    sprite.owner = static_cast<std::int16_t>(owner);
    sprite.xVelocity = static_cast<std::int16_t>(xVelocity);
    sprite.yVelocity = static_cast<std::int16_t>(yVelocity);
    sprite.zVelocity = static_cast<std::int16_t>(zVelocity);
    sprite.lotag = static_cast<std::int16_t>(lotag);
    sprite.hitag = static_cast<std::int16_t>(hitag);
    sprite.extra = static_cast<std::int16_t>(extra);
    sprite.voxelAsset = voxelAsset;
    return true;
}

/**
 * @brief Returns the current persistent sprite count.
 * @param world Map and world data used by this operation.
 * @param count The count value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool GetPersistentSpriteCount(const BuildWorld &world, std::uint32_t &count)
{
    constexpr std::int16_t TransientSpriteExtra = INT16_MIN;
    count = 0;
    bool foundTransient = false;
    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.extra == TransientSpriteExtra)
        {
            foundTransient = true;
            continue;
        }
        // Runtime sprites are appended after the map's original sprite list.
        // Refuse unexpected ordering rather than dropping a real map sprite.
        if (foundTransient) return false;
        ++count;
    }
    return true;
}

/**
 * @brief Handles fail for this part of Duke3D.
 * @param error Receives a readable explanation if the operation fails.
 * @param message Text to show to the player.
 * @return true when the operation succeeds; otherwise false.
 */
bool Fail(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
}
}

bool Duke3DSaveSystem::GetMapName(const BuildGameImports &imports,
                                  const std::string &path,
                                  std::string &mapName,
                                  std::string *error) const
{
    if (!imports.fileSystem || path.empty())
        return Fail(error, "save path or engine file service is not available");

    std::vector<std::uint8_t> bytes;
    if (!imports.fileSystem->ReadFile(path, bytes) ||
        /**
         * @brief Handles size for this part of Duke3D.
         * @return The size value.
         */
        bytes.size() < 16 || bytes.size() > MaximumSaveSize)
        return Fail(error, "save file could not be read");

    std::uint64_t storedChecksum = 0;
    for (unsigned index = 0; index < 8; ++index)
        storedChecksum |= static_cast<std::uint64_t>(
            /**
             * @brief Handles size for this part of Duke3D.
             * @return The size value.
             */
            bytes[bytes.size() - 8 + index]) << (index * 8);
    if (storedChecksum != HashBytes(bytes.data(), bytes.size() - 8))
        return Fail(error, "save file check failed; the file may be damaged");

    /**
     * @brief Handles resize for this part of Duke3D.
     * @return The resize value.
     */
    bytes.resize(bytes.size() - 8);
    /**
     * @brief Handles reader for this part of Duke3D.
     * @param bytes The bytes value used by this operation.
     * @return The reader value.
     */
    ByteReader reader(bytes);
    std::uint8_t signature[4]{};
    std::uint32_t version = 0;
    for (std::uint8_t &byte : signature)
        if (!reader.U8(byte)) return Fail(error, "save file header is incomplete");
    if (signature[0] != 'D' || signature[1] != '3' ||
        signature[2] != 'S' || signature[3] != 'V' ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param version The version value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(version) || (version < 7 || version > SaveVersion))
        return Fail(error, "save file format is not supported");

    std::int32_t mapVersion = 0;
    std::uint32_t wallCount = 0;
    std::uint64_t layoutHash = 0;
    if (!reader.String(mapName, 64) || mapName.empty() ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param mapVersion The map version value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(mapVersion) || !reader.U32(wallCount) ||
        /**
         * @brief Handles u64 for this part of Duke3D.
         * @param layoutHash The layout hash value used by this operation.
         * @return The u64 value.
         */
        !reader.U64(layoutHash))
        return Fail(error, "save file map information is invalid");

    for (unsigned char character : mapName)
        if (!std::isalnum(character) && character != '_' &&
            character != '-' && character != '.')
            return Fail(error, "save file map name is invalid");

    if (error) error->clear();
    return true;
}

bool Duke3DSaveSystem::Save(const BuildGameImports &imports,
                            const Duke3DPlayerState &player,
                            const Duke3DActorSystem &actors,
                            const Duke3DWorldInteraction &interactions,
                            const Duke3DPickupSystem &pickups,
                            const Duke3DScriptRuntime &scripts,
                            const Duke3DWorldSimulation &worldSimulation,
                            const Duke3DWorldObjectSystem &worldObjects,
                            const Duke3DEpisodeSystem &episode,
                            const std::string &path,
                            std::string *error) const
{
    if (!imports.fileSystem || !imports.world || path.empty())
        return Fail(error, "save path or engine file service is not available");
    const BuildWorld &world = *imports.world;
    if (world.sectors.size() > BuildMaxSectors || world.sprites.size() > BuildMaxSprites)
        return Fail(error, "current map is too large to save");
    std::uint32_t persistentSpriteCount = 0;
    if (!GetPersistentSpriteCount(world, persistentSpriteCount))
        return Fail(error, "runtime sprites are not grouped after map sprites");

    ByteWriter writer;
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @return The u8 value.
     */
    writer.U8('D'); writer.U8('3'); writer.U8('S'); writer.U8('V');
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param SaveVersion The save version value used by this operation.
     * @return The u32 value.
     */
    writer.U32(SaveVersion);
    if (!writer.String(world.mapName)) return Fail(error, "map name is too long");
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param mapVersion The map version value used by this operation.
     * @return The i32 value.
     */
    writer.I32(world.mapVersion);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(world.walls.size()));
    /**
     * @brief Handles u64 for this part of Duke3D.
     * @return The u64 value.
     */
    writer.U64(GetMapLayoutHash(world));

    /**
     * @brief Handles double for this part of Duke3D.
     * @param x The x value used by this operation.
     * @return The double value.
     */
    writer.Double(world.camera.position.x);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param y The y value used by this operation.
     * @return The double value.
     */
    writer.Double(world.camera.position.y);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param z The z value used by this operation.
     * @return The double value.
     */
    writer.Double(world.camera.position.z);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param angle Direction in Build's angle units.
     * @return The i32 value.
     */
    writer.I32(world.camera.angle);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param horizon The horizon value used by this operation.
     * @return The i32 value.
     */
    writer.I32(world.camera.horizon);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param sector Index of the map sector for this position.
     * @return The i32 value.
     */
    writer.I32(world.camera.sector);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param fieldOfView The field of view value used by this operation.
     * @return The double value.
     */
    writer.Double(world.camera.fieldOfView);

    const Duke3DPlayerState::SaveData playerData = player.CaptureSaveData();
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param health The health value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.health);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param armor The armor value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.armor);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @return The u8 value.
     */
    writer.U8(static_cast<std::uint8_t>(playerData.currentWeapon));
    for (std::int32_t ammo : playerData.ammunition) writer.I32(ammo);
    for (bool owned : playerData.ownedWeapons) writer.U8(owned ? 1 : 0);
    for (std::int32_t count : playerData.inventory) writer.I32(count);
    for (bool keycard : playerData.keycards) writer.U8(keycard ? 1 : 0);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param lives The lives value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.lives);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param score The score value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.score);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param steroidsRemaining The steroids remaining value used by this operation.
     * @return The double value.
     */
    writer.Double(playerData.steroidsRemaining);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param jetpackRemaining The jetpack remaining value used by this operation.
     * @return The double value.
     */
    writer.Double(playerData.jetpackRemaining);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param scubaRemaining The scuba remaining value used by this operation.
     * @return The double value.
     */
    writer.Double(playerData.scubaRemaining);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param nightVisionRemaining The night vision remaining value used by this operation.
     * @return The double value.
     */
    writer.Double(playerData.nightVisionRemaining);
    /**
     * @brief Handles double for this part of Duke3D.
     * @param bootsRemaining The boots remaining value used by this operation.
     * @return The double value.
     */
    writer.Double(playerData.bootsRemaining);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param airTicksRemaining The air ticks remaining value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.airTicksRemaining);
    /**
     * @brief Handles i32 for this part of Duke3D.
     * @param drowningDamageAccumulator The drowning damage accumulator value used by this operation.
     * @return The i32 value.
     */
    writer.I32(playerData.drowningDamageAccumulator);
    /**
     * @brief Handles u8 for this part of Duke3D.
     * @param jetpackStartupTic The jetpack startup tic value used by this operation.
     * @return The u8 value.
     */
    writer.U8(playerData.jetpackStartupTic);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param fallDamageRandomSeed The fall damage random seed value used by this operation.
     * @return The u32 value.
     */
    writer.U32(playerData.fallDamageRandomSeed);

    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(world.sectors.size()));
    for (const BuildSector &sector : world.sectors)
    {
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param ceilingZ The ceiling z value used by this operation.
         * @return The i32 value.
         */
        writer.I32(sector.ceilingZ);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param floorZ The floor z value used by this operation.
         * @return The i32 value.
         */
        writer.I32(sector.floorZ);
    }

    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param x The x value used by this operation.
         * @return The i32 value.
         */
        writer.I32(wall.x);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param y The y value used by this operation.
         * @return The i32 value.
         */
        writer.I32(wall.y);
    }

    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param persistentSpriteCount The persistent sprite count value used by this operation.
     * @return The u32 value.
     */
    writer.U32(persistentSpriteCount);
    for (std::size_t index = 0; index < persistentSpriteCount; ++index)
        /**
         * @brief Handles write sprite for this part of Duke3D.
         * @param writer The writer value used by this operation.
         * @param sprites The sprites value used by this operation.
         * @return The write sprite value.
         */
        WriteSprite(writer, world.sprites[index]);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(pickups.GetCollectedCount()));

    const std::vector<Duke3DActorSaveState> actorState = actors.CaptureSaveState();
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(actorState.size()));
    for (const Duke3DActorSaveState &actor : actorState)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @return The u32 value.
         */
        writer.U32(static_cast<std::uint32_t>(actor.spriteIndex));
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param health The health value used by this operation.
         * @return The i32 value.
         */
        writer.I32(actor.health);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param attackCooldown The attack cooldown value used by this operation.
         * @return The double value.
         */
        writer.Double(actor.attackCooldown);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param stateTimer The state timer value used by this operation.
         * @return The double value.
         */
        writer.Double(actor.stateTimer);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param effectRemaining The effect remaining value used by this operation.
         * @return The double value.
         */
        writer.Double(actor.effectRemaining);
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(static_cast<std::uint8_t>(actor.state));
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(static_cast<std::uint8_t>(actor.effect));
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(actor.alive ? 1 : 0);
    }

    const auto motionState = interactions.CaptureSaveState();
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(motionState.size()));
    for (const auto &motion : motionState)
    {
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param sector Index of the map sector for this position.
         * @return The i32 value.
         */
        writer.I32(motion.sector);
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(motion.ceiling ? 1 : 0);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param closedPosition The closed position value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.closedPosition);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param openPosition The open position value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.openPosition);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param targetPosition The target position value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.targetPosition);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param speed The speed value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.speed);
    }

    const Duke3DWorldSimulation::SaveState worldState = worldSimulation.CaptureSaveState();
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(worldState.wallMotions.size()));
    for (const auto &motion : worldState.wallMotions)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param ruleIndex The rule index value used by this operation.
         * @return The u32 value.
         */
        writer.U32(motion.ruleIndex);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param progress The progress value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.progress);
        /**
         * @brief Handles double for this part of Duke3D.
         * @param targetProgress The target progress value used by this operation.
         * @return The double value.
         */
        writer.Double(motion.targetProgress);
    }
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(worldState.hazardCooldowns.size()));
    for (double cooldown : worldState.hazardCooldowns) writer.Double(cooldown);

    const Duke3DWorldObjectSystem::SaveState objectState = worldObjects.CaptureSaveState();
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(objectState.breakables.size()));
    for (const Duke3DBreakableSaveState &breakable : objectState.breakables)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The u32 value.
         */
        writer.U32(breakable.spriteIndex);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param health The health value used by this operation.
         * @return The i32 value.
         */
        writer.I32(breakable.health);
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(breakable.destroyed ? 1 : 0);
    }
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(objectState.explosives.size()));
    for (const Duke3DExplosiveSaveState &explosive : objectState.explosives)
    {
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The u32 value.
         */
        writer.U32(explosive.spriteIndex);
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param health The health value used by this operation.
         * @return The i32 value.
         */
        writer.I32(explosive.health);
        /**
         * @brief Handles u8 for this part of Duke3D.
         * @return The u8 value.
         */
        writer.U8(explosive.exploded ? 1 : 0);
    }
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(objectState.usedSwitches.size()));
    for (bool used : objectState.usedSwitches) writer.U8(used ? 1 : 0);

    const Duke3DEpisodeSystem::SaveState episodeState = episode.CaptureSaveState();
    if (!writer.String(episodeState.mapName)) return Fail(error, "episode map name is too long");
    /**
     * @brief Handles double for this part of Duke3D.
     * @param elapsedSeconds The elapsed seconds value used by this operation.
     * @return The double value.
     */
    writer.Double(episodeState.stats.elapsedSeconds);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param kills The kills value used by this operation.
     * @return The u32 value.
     */
    writer.U32(episodeState.stats.kills);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param pickups The pickups value used by this operation.
     * @return The u32 value.
     */
    writer.U32(episodeState.stats.pickups);
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @param secrets The secrets value used by this operation.
     * @return The u32 value.
     */
    writer.U32(episodeState.stats.secrets);

    const auto &variables = scripts.GetVariables();
    if (variables.size() > MaximumVariableCount)
        return Fail(error, "too many script variables to save");
    /**
     * @brief Handles u32 for this part of Duke3D.
     * @return The u32 value.
     */
    writer.U32(static_cast<std::uint32_t>(variables.size()));
    for (const auto &variable : variables)
    {
        if (!writer.String(variable.first)) return Fail(error, "script variable name is too long");
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param second The second value used by this operation.
         * @return The i32 value.
         */
        writer.I32(variable.second);
    }

    const std::uint64_t checksum = HashBytes(writer.Bytes().data(), writer.Bytes().size());
    /**
     * @brief Handles u64 for this part of Duke3D.
     * @param checksum The checksum value used by this operation.
     * @return The u64 value.
     */
    writer.U64(checksum);
    std::vector<std::uint8_t> bytes = writer.Take();
    if (bytes.size() > MaximumSaveSize)
        return Fail(error, "save file is larger than the allowed limit");
    if (!imports.fileSystem->WriteFile(path, bytes))
        return Fail(error, "engine could not write the save file");
    if (error) error->clear();
    return true;
}

bool Duke3DSaveSystem::Load(const BuildGameImports &imports,
                            Duke3DPlayerState &player,
                            Duke3DActorSystem &actors,
                            Duke3DWorldInteraction &interactions,
                            Duke3DPickupSystem &pickups,
                            Duke3DScriptRuntime &scripts,
                            Duke3DWorldSimulation &worldSimulation,
                            Duke3DWorldObjectSystem &worldObjects,
                            Duke3DEpisodeSystem &episode,
                            const std::string &path,
                            std::string *error) const
{
    if (!imports.fileSystem || !imports.world || path.empty())
        return Fail(error, "save path or engine file service is not available");

    std::vector<std::uint8_t> bytes;
    if (!imports.fileSystem->ReadFile(path, bytes))
        return Fail(error, "save file could not be read");
    if (bytes.size() < 16 || bytes.size() > MaximumSaveSize)
        return Fail(error, "save file size is invalid");

    std::uint64_t storedChecksum = 0;
    for (unsigned index = 0; index < 8; ++index)
        storedChecksum |= static_cast<std::uint64_t>(bytes[bytes.size() - 8 + index]) << (index * 8);
    const std::uint64_t actualChecksum = HashBytes(bytes.data(), bytes.size() - 8);
    if (storedChecksum != actualChecksum)
        return Fail(error, "save file check failed; the file may be damaged");

    /**
     * @brief Handles resize for this part of Duke3D.
     * @return The resize value.
     */
    bytes.resize(bytes.size() - 8);
    /**
     * @brief Handles reader for this part of Duke3D.
     * @param bytes The bytes value used by this operation.
     * @return The reader value.
     */
    ByteReader reader(bytes);
    std::uint8_t signature[4]{};
    std::uint32_t version = 0;
    for (std::uint8_t &byte : signature)
        if (!reader.U8(byte)) return Fail(error, "save file header is incomplete");
    if (signature[0] != 'D' || signature[1] != '3' || signature[2] != 'S' || signature[3] != 'V' ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param version The version value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(version) || (version < 7 || version > SaveVersion))
        return Fail(error, "save file format is not supported");

    std::string mapName;
    std::int32_t mapVersion = 0;
    std::uint32_t wallCount = 0;
    std::uint64_t mapLayoutHash = 0;
    if (!reader.String(mapName) || mapName != imports.world->mapName ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param mapVersion The map version value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(mapVersion) || mapVersion != imports.world->mapVersion ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param wallCount The wall count value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(wallCount) || wallCount != imports.world->walls.size() ||
        !reader.U64(mapLayoutHash) || mapLayoutHash != GetMapLayoutHash(*imports.world))
        return Fail(error, "save file belongs to a different map layout");

    BuildCamera camera;
    if (!reader.Double(camera.position.x) || !reader.Double(camera.position.y) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param z The z value used by this operation.
         * @return The double value.
         */
        !reader.Double(camera.position.z) || !reader.I32(camera.angle) ||
        /**
         * @brief Handles i32 for this part of Duke3D.
         * @param horizon The horizon value used by this operation.
         * @return The i32 value.
         */
        !reader.I32(camera.horizon) || !reader.I32(camera.sector) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param fieldOfView The field of view value used by this operation.
         * @return The double value.
         */
        !reader.Double(camera.fieldOfView))
        return Fail(error, "camera data is invalid");
    if (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= imports.world->sectors.size() ||
        camera.angle < 0 || camera.angle > 2047 || camera.horizon < 0 || camera.horizon > 200 ||
        camera.fieldOfView <= 1.0 || camera.fieldOfView >= 179.0)
        return Fail(error, "camera values are outside the allowed range");

    Duke3DPlayerState::SaveData playerData;
    std::uint8_t weapon = 0;
    if (!reader.I32(playerData.health) || !reader.I32(playerData.armor) || !reader.U8(weapon) ||
        weapon >= static_cast<std::uint8_t>(Duke3DWeapon::Count))
        return Fail(error, "player data is invalid");
    playerData.currentWeapon = static_cast<Duke3DWeapon>(weapon);
    for (std::int32_t &ammo : playerData.ammunition)
        if (!reader.I32(ammo)) return Fail(error, "player ammunition data is incomplete");
    for (bool &owned : playerData.ownedWeapons)
    {
        std::uint8_t value = 0;
        if (!reader.U8(value) || value > 1) return Fail(error, "weapon ownership data is invalid");
        owned = value != 0;
    }
    for (std::int32_t &count : playerData.inventory)
        if (!reader.I32(count)) return Fail(error, "inventory data is incomplete");
    for (bool &keycard : playerData.keycards)
    {
        std::uint8_t value = 0;
        if (!reader.U8(value) || value > 1) return Fail(error, "keycard data is invalid");
        keycard = value != 0;
    }
    if (!reader.I32(playerData.lives) || !reader.I32(playerData.score))
        return Fail(error, "player progress data is incomplete");
    if (!reader.Double(playerData.steroidsRemaining) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param jetpackRemaining The jetpack remaining value used by this operation.
         * @return The double value.
         */
        !reader.Double(playerData.jetpackRemaining) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param scubaRemaining The scuba remaining value used by this operation.
         * @return The double value.
         */
        !reader.Double(playerData.scubaRemaining) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param nightVisionRemaining The night vision remaining value used by this operation.
         * @return The double value.
         */
        !reader.Double(playerData.nightVisionRemaining) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param bootsRemaining The boots remaining value used by this operation.
         * @return The double value.
         */
        !reader.Double(playerData.bootsRemaining))
        return Fail(error, "inventory effect timers are incomplete");
    if (version >= 8 &&
        (!reader.I32(playerData.airTicksRemaining) ||
         /**
          * @brief Handles i32 for this part of Duke3D.
          * @param drowningDamageAccumulator The drowning damage accumulator value used by this operation.
          * @return The i32 value.
          */
         !reader.I32(playerData.drowningDamageAccumulator) ||
         /**
          * @brief Handles u8 for this part of Duke3D.
          * @param jetpackStartupTic The jetpack startup tic value used by this operation.
          * @return The u8 value.
          */
         !reader.U8(playerData.jetpackStartupTic)))
        return Fail(error, "player traversal state is incomplete");
    if (version >= 9 && !reader.U32(playerData.fallDamageRandomSeed))
        return Fail(error, "fall-damage random state is incomplete");
    Duke3DPlayerState playerCheck;
    if (!playerCheck.RestoreSaveData(playerData))
        return Fail(error, "player values are outside the allowed range");

    std::uint32_t sectorCount = 0;
    if (!reader.U32(sectorCount) || sectorCount != imports.world->sectors.size())
        return Fail(error, "save file does not match the current map sectors");
    /**
     * @brief Handles sector state for this part of Duke3D.
     * @param sectorCount The sector count value used by this operation.
     * @return The sector state value.
     */
    std::vector<std::array<std::int32_t, 2>> sectorState(sectorCount);
    for (auto &surface : sectorState)
        if (!reader.I32(surface[0]) || !reader.I32(surface[1]) || surface[0] >= surface[1])
            return Fail(error, "sector surface data is invalid");

    std::uint32_t savedWallCount = 0;
    if (!reader.U32(savedWallCount) || savedWallCount != imports.world->walls.size())
        return Fail(error, "save file does not match the current map walls");
    /**
     * @brief Handles wall state for this part of Duke3D.
     * @param savedWallCount The saved wall count value used by this operation.
     * @return The wall state value.
     */
    std::vector<std::array<std::int32_t, 2>> wallState(savedWallCount);
    for (auto &point : wallState)
        if (!reader.I32(point[0]) || !reader.I32(point[1]))
            return Fail(error, "wall position data is incomplete");

    std::uint32_t spriteCount = 0;
    std::uint32_t currentPersistentSpriteCount = 0;
    if (!GetPersistentSpriteCount(*imports.world, currentPersistentSpriteCount) ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param spriteCount The sprite count value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(spriteCount) || spriteCount != currentPersistentSpriteCount ||
        spriteCount > BuildMaxSprites)
        return Fail(error, "save file does not match the current map sprites");
    /**
     * @brief Handles sprite state for this part of Duke3D.
     * @param spriteCount The sprite count value used by this operation.
     * @return The sprite state value.
     */
    std::vector<BuildSprite> spriteState(spriteCount);
    for (BuildSprite &sprite : spriteState)
    {
        if (!ReadSprite(reader, sprite)) return Fail(error, "sprite data is invalid");
        if (sprite.sector < -1 || (sprite.sector >= 0 &&
            static_cast<std::size_t>(sprite.sector) >= sectorCount))
            return Fail(error, "sprite points to a sector that does not exist");
    }
    std::uint32_t collectedPickupCount = 0;
    if (!reader.U32(collectedPickupCount) || collectedPickupCount > 1000000u)
        return Fail(error, "pickup count is invalid");

    std::uint32_t actorCount = 0;
    if (!reader.U32(actorCount) || actorCount > MaximumActorCount ||
        actorCount != actors.CaptureSaveState().size())
        return Fail(error, "save file actor list does not match the current map");
    /**
     * @brief Handles actor state for this part of Duke3D.
     * @param actorCount The actor count value used by this operation.
     * @return The actor state value.
     */
    std::vector<Duke3DActorSaveState> actorState(actorCount);
    for (Duke3DActorSaveState &actor : actorState)
    {
        std::uint32_t spriteIndex = 0;
        std::uint8_t state = 0;
        std::uint8_t effect = 0;
        std::uint8_t alive = 0;
        if (!reader.U32(spriteIndex) || !reader.I32(actor.health) ||
            !reader.Double(actor.attackCooldown) || !reader.Double(actor.stateTimer) ||
            !reader.Double(actor.effectRemaining) || !reader.U8(state) ||
            !reader.U8(effect) || !reader.U8(alive) || alive > 1 ||
            spriteIndex >= spriteCount || actor.health < 0 ||
            (alive != 0 && actor.health == 0) || (alive == 0 && actor.health != 0) ||
            state > static_cast<std::uint8_t>(Duke3DActorState::Dead) ||
            effect > static_cast<std::uint8_t>(Duke3DActorEffect::Expanded) ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param attackCooldown The attack cooldown value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(actor.attackCooldown) || actor.attackCooldown < 0.0 ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param stateTimer The state timer value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(actor.stateTimer) || actor.stateTimer < 0.0 ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param effectRemaining The effect remaining value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(actor.effectRemaining) || actor.effectRemaining < 0.0 ||
            (alive != 0 && state == static_cast<std::uint8_t>(Duke3DActorState::Dead)) ||
            (alive == 0 && state != static_cast<std::uint8_t>(Duke3DActorState::Dead)) ||
            (effect == static_cast<std::uint8_t>(Duke3DActorEffect::None) &&
                actor.effectRemaining != 0.0) ||
            (effect != static_cast<std::uint8_t>(Duke3DActorEffect::None) &&
                actor.effectRemaining <= 0.0))
            return Fail(error, "actor data is invalid");
        actor.spriteIndex = spriteIndex;
        actor.state = static_cast<Duke3DActorState>(state);
        actor.effect = static_cast<Duke3DActorEffect>(effect);
        actor.alive = alive != 0;
    }
    const auto currentActors = actors.CaptureSaveState();
    for (std::size_t index = 0; index < actorState.size(); ++index)
        if (actorState[index].spriteIndex != currentActors[index].spriteIndex)
            return Fail(error, "save file actor order does not match this map");

    std::uint32_t motionCount = 0;
    if (!reader.U32(motionCount) || motionCount > MaximumMotionCount || motionCount > sectorCount)
        return Fail(error, "sector motion list is invalid");
    /**
     * @brief Handles motion state for this part of Duke3D.
     * @param motionCount The motion count value used by this operation.
     * @return The motion state value.
     */
    std::vector<Duke3DWorldInteraction::MotionSaveState> motionState(motionCount);
    for (auto &motion : motionState)
    {
        std::uint8_t ceiling = 0;
        if (!reader.I32(motion.sector) || !reader.U8(ceiling) || ceiling > 1 ||
            /**
             * @brief Handles double for this part of Duke3D.
             * @param closedPosition The closed position value used by this operation.
             * @return The double value.
             */
            !reader.Double(motion.closedPosition) || !reader.Double(motion.openPosition) ||
            /**
             * @brief Handles double for this part of Duke3D.
             * @param targetPosition The target position value used by this operation.
             * @return The double value.
             */
            !reader.Double(motion.targetPosition) || !reader.Double(motion.speed) ||
            motion.sector < 0 || static_cast<std::size_t>(motion.sector) >= sectorCount ||
            motion.speed <= 0.0)
            return Fail(error, "sector motion data is invalid");
        motion.ceiling = ceiling != 0;
    }

    Duke3DWorldSimulation::SaveState worldState;
    std::uint32_t wallMotionCount = 0;
    if (!reader.U32(wallMotionCount) || wallMotionCount > 256u)
        return Fail(error, "moving wall state list is invalid");
    /**
     * @brief Handles resize for this part of Duke3D.
     * @param wallMotionCount The wall motion count value used by this operation.
     * @return The resize value.
     */
    worldState.wallMotions.resize(wallMotionCount);
    for (auto &motion : worldState.wallMotions)
    {
        if (!reader.U32(motion.ruleIndex) || !reader.Double(motion.progress) ||
            /**
             * @brief Handles double for this part of Duke3D.
             * @param targetProgress The target progress value used by this operation.
             * @return The double value.
             */
            !reader.Double(motion.targetProgress) || motion.progress < 0.0 ||
            motion.progress > 1.0 || (motion.targetProgress != 0.0 && motion.targetProgress != 1.0))
            return Fail(error, "moving wall state data is invalid");
    }
    std::uint32_t hazardCount = 0;
    if (!reader.U32(hazardCount) || hazardCount > 4096u)
        return Fail(error, "environment hazard state list is invalid");
    /**
     * @brief Handles resize for this part of Duke3D.
     * @param hazardCount The hazard count value used by this operation.
     * @return The resize value.
     */
    worldState.hazardCooldowns.resize(hazardCount);
    for (double &cooldown : worldState.hazardCooldowns)
        if (!reader.Double(cooldown) || cooldown < 0.0 || cooldown > 60.0)
            return Fail(error, "environment hazard timer is invalid");

    Duke3DWorldObjectSystem::SaveState objectState;
    std::uint32_t breakableCount = 0;
    if (!reader.U32(breakableCount) || breakableCount > BuildMaxSprites)
        return Fail(error, "breakable object list is invalid");
    /**
     * @brief Handles resize for this part of Duke3D.
     * @param breakableCount The breakable count value used by this operation.
     * @return The resize value.
     */
    objectState.breakables.resize(breakableCount);
    for (auto &breakable : objectState.breakables)
    {
        std::uint8_t destroyed = 0;
        if (!reader.U32(breakable.spriteIndex) || !reader.I32(breakable.health) ||
            /**
             * @brief Handles u8 for this part of Duke3D.
             * @param destroyed The destroyed value used by this operation.
             * @return The u8 value.
             */
            !reader.U8(destroyed) || destroyed > 1)
            return Fail(error, "breakable object data is incomplete");
        breakable.destroyed = destroyed != 0;
    }
    std::uint32_t explosiveCount = 0;
    if (!reader.U32(explosiveCount) || explosiveCount > BuildMaxSprites)
        return Fail(error, "explosive object list is invalid");
    /**
     * @brief Handles resize for this part of Duke3D.
     * @param explosiveCount The explosive count value used by this operation.
     * @return The resize value.
     */
    objectState.explosives.resize(explosiveCount);
    for (auto &explosive : objectState.explosives)
    {
        std::uint8_t exploded = 0;
        if (!reader.U32(explosive.spriteIndex) || !reader.I32(explosive.health) ||
            /**
             * @brief Handles u8 for this part of Duke3D.
             * @param exploded The exploded value used by this operation.
             * @return The u8 value.
             */
            !reader.U8(exploded) || exploded > 1)
            return Fail(error, "explosive object data is incomplete");
        explosive.exploded = exploded != 0;
    }
    std::uint32_t switchCount = 0;
    if (!reader.U32(switchCount) || switchCount > 4096u)
        return Fail(error, "switch state list is invalid");
    /**
     * @brief Handles resize for this part of Duke3D.
     * @param switchCount The switch count value used by this operation.
     * @return The resize value.
     */
    objectState.usedSwitches.resize(switchCount);
    for (std::size_t index = 0; index < objectState.usedSwitches.size(); ++index)
    {
        std::uint8_t used = 0;
        if (!reader.U8(used) || used > 1) return Fail(error, "switch state is invalid");
        objectState.usedSwitches[index] = used != 0;
    }

    Duke3DEpisodeSystem::SaveState episodeState;
    if (!reader.String(episodeState.mapName, 64) ||
        /**
         * @brief Handles double for this part of Duke3D.
         * @param elapsedSeconds The elapsed seconds value used by this operation.
         * @return The double value.
         */
        !reader.Double(episodeState.stats.elapsedSeconds) ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param kills The kills value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(episodeState.stats.kills) ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param pickups The pickups value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(episodeState.stats.pickups) ||
        /**
         * @brief Handles u32 for this part of Duke3D.
         * @param secrets The secrets value used by this operation.
         * @return The u32 value.
         */
        !reader.U32(episodeState.stats.secrets))
        return Fail(error, "episode progress data is incomplete");

    std::uint32_t variableCount = 0;
    if (!reader.U32(variableCount) || variableCount > MaximumVariableCount)
        return Fail(error, "script variable list is invalid");
    std::map<std::string, std::int32_t> variables;
    for (std::uint32_t index = 0; index < variableCount; ++index)
    {
        std::string name;
        std::int32_t value = 0;
        if (!reader.String(name, 32) || name.empty() || !reader.I32(value) ||
            /**
             * @brief Handles emplace for this part of Duke3D.
             * @param name The name value used by this operation.
             * @param value Value to set or check.
             * @return The emplace value.
             */
            !variables.emplace(name, value).second)
            return Fail(error, "script variable data is invalid");
        for (unsigned char character : name)
            if (!std::isalnum(character) && character != '_')
                return Fail(error, "script variable name is invalid");
    }
    if (!reader.Finished()) return Fail(error, "save file contains unexpected data");
    if (!worldSimulation.ValidateSaveState(worldState))
        return Fail(error, "world simulation state does not match this map configuration");
    if (!worldObjects.ValidateSaveState(objectState))
        return Fail(error, "world object state does not match this map configuration");
    if (!episode.ValidateSaveState(episodeState))
        return Fail(error, "episode progress does not match the current map");

    // All data has been checked. Apply it only after the full file is accepted.
    /**
     * @brief Handles restore save data for this part of Duke3D.
     * @param playerData The player data value used by this operation.
     * @return The restore save data value.
     */
    player.RestoreSaveData(playerData);
    imports.world->camera = camera;
    for (std::size_t index = 0; index < sectorState.size(); ++index)
    {
        imports.world->sectors[index].ceilingZ = sectorState[index][0];
        imports.world->sectors[index].floorZ = sectorState[index][1];
    }
    for (std::size_t index = 0; index < wallState.size(); ++index)
    {
        imports.world->walls[index].x = wallState[index][0];
        imports.world->walls[index].y = wallState[index][1];
    }
    imports.world->sprites = std::move(spriteState);
    /**
     * @brief Handles restore collected count for this part of Duke3D.
     * @param collectedPickupCount The collected pickup count value used by this operation.
     * @return The restore collected count value.
     */
    pickups.RestoreCollectedCount(collectedPickupCount);
    /**
     * @brief Handles restore save state for this part of Duke3D.
     * @param actorState The actor state value used by this operation.
     * @return The restore save state value.
     */
    actors.RestoreSaveState(actorState);
    /**
     * @brief Handles restore save state for this part of Duke3D.
     * @param motionState The motion state value used by this operation.
     * @return The restore save state value.
     */
    interactions.RestoreSaveState(motionState);
    if (!worldSimulation.RestoreSaveState(worldState))
        return Fail(error, "world simulation state does not match this map configuration");
    if (!worldObjects.RestoreSaveState(objectState))
        return Fail(error, "world object state does not match this map configuration");
    /**
     * @brief Handles restore variables for this part of Duke3D.
     * @param variables The variables value used by this operation.
     * @return The restore variables value.
     */
    scripts.RestoreVariables(variables);
    /**
     * @brief Handles restore save state for this part of Duke3D.
     * @param episodeState The episode state value used by this operation.
     * @return The restore save state value.
     */
    episode.RestoreSaveState(episodeState);
    if (imports.view) imports.view->SetCamera(imports.world->camera);
    if (error) error->clear();
    return true;
}
