/**
 * @file BuildAssetManager.cpp
 * @brief Loads and tracks the game assets used by the shared engine.
 */
#include "BuildAssetManager.h"
#include "BuildPaletteManager.h"

#include "../Core/BuildWorld.h"
#include "../Resources/BuildFileSystem.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

/**
 * @brief Stores or manages the build tables reader data used by this part of the project.
 */
class BuildTablesReader final
{
public:
    explicit BuildTablesReader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

    bool ReadInt16(std::int16_t &value)
    {
        if (Remaining() < 2) return false;
        const std::uint16_t raw = static_cast<std::uint16_t>(bytes_[position_]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes_[position_ + 1]) << 8);
        value = static_cast<std::int16_t>(raw);
        position_ += 2;
        return true;
    }

    bool ReadBytes(std::uint8_t *destination, std::size_t count)
    {
        if (Remaining() < count) return false;
        if (count != 0) std::memcpy(destination, bytes_.data() + position_, count);
        position_ += count;
        return true;
    }

    std::size_t Remaining() const noexcept { return bytes_.size() - position_; }

private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t position_ = 0;
};

bool BuildAssetManager::ReadAsset(const std::filesystem::path &path,
                                  std::vector<std::uint8_t> &data) const
{
    if (!imports_ || !imports_->fileSystem) return false;
    if (imports_->fileSystem->ReadFile(path, data)) return true;
    return imports_->fileSystem->ReadGroupEntry(path.filename().string(), data);
}

bool BuildAssetManager::LoadTables(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world) return false;

    BuildWorld &world = *imports_->world;
    std::vector<std::uint8_t> data;
    if (!ReadAsset(path, data) || data.size() < 2048u * 2u + 1280u + 1024u + 1024u + 16u * 64u)
    {
        for (std::size_t index = 0; index < world.sineTable.size(); ++index)
        {
            const double angle = static_cast<double>(index) *
                (6.283185307179586476925286766559 / 2048.0);
            world.sineTable[index] = static_cast<std::int16_t>(std::lround(std::sin(angle) * 16384.0));
        }

        for (std::size_t shade = 0; shade < 16; ++shade)
            for (std::size_t value = 0; value < 64; ++value)
                world.brightnessTable[shade * 64 + value] = static_cast<std::uint8_t>(
                    std::min<std::size_t>(63, (value * (shade + 1)) / 16));

        if (imports_->palette)
            /**
             * @brief Sets the brightness to the value supplied by the caller.
             * @param brightnessLevel The brightness level value used by this operation.
             * @return The set brightness value.
             */
            imports_->palette->SetBrightness(world.brightnessLevel);
        return false;
    }

    /**
     * @brief Handles reader for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The reader value.
     */
    BuildTablesReader reader(data);
    auto sineTable = world.sineTable;
    auto radarAngles = world.radarAngles;
    auto textFont = world.textFont;
    auto smallTextFont = world.smallTextFont;
    auto brightnessTable = world.brightnessTable;

    for (std::int16_t &value : sineTable)
        if (!reader.ReadInt16(value)) return false;
    if (!reader.ReadBytes(radarAngles.data(), radarAngles.size()) ||
        /**
         * @brief Handles read bytes for this part of NeoBuild.
         * @return The read bytes value.
         */
        !reader.ReadBytes(textFont.data(), textFont.size()) ||
        /**
         * @brief Handles read bytes for this part of NeoBuild.
         * @return The read bytes value.
         */
        !reader.ReadBytes(smallTextFont.data(), smallTextFont.size()) ||
        /**
         * @brief Handles read bytes for this part of NeoBuild.
         * @return The read bytes value.
         */
        !reader.ReadBytes(brightnessTable.data(), brightnessTable.size()))
        return false;

    world.sineTable = sineTable;
    world.radarAngles = radarAngles;
    world.textFont = textFont;
    world.smallTextFont = smallTextFont;
    world.brightnessTable = brightnessTable;
    if (imports_->palette)
        /**
         * @brief Sets the brightness to the value supplied by the caller.
         * @param brightnessLevel The brightness level value used by this operation.
         * @return The set brightness value.
         */
        imports_->palette->SetBrightness(world.brightnessLevel);
    return true;
}

bool BuildAssetManager::LoadTile(std::size_t tileIndex, const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world || tileIndex >= BuildMaxTiles) return false;

    std::vector<std::uint8_t> pixels;
    if (!ReadAsset(path, pixels)) return false;

    BuildTile tile;
    tile.pixels = std::move(pixels);
    return StoreTile(tileIndex, std::move(tile));
}

bool BuildAssetManager::StoreTile(std::size_t tileIndex, BuildTile tile)
{
    if (!imports_ || !imports_->world || tileIndex >= BuildMaxTiles) return false;

    if (tile.width != 0 && tile.height != 0)
    {
        const std::uint64_t required = static_cast<std::uint64_t>(tile.width) * tile.height;
        if (required != tile.pixels.size()) return false;
    }

    if (tileIndex >= imports_->world->tiles.size())
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @return The resize value.
         */
        imports_->world->tiles.resize(tileIndex + 1);
    imports_->world->tiles[tileIndex] = std::move(tile);
    ++imports_->world->resourceRevision;
    return true;
}

/**
 * @brief Returns the ART tile at the supplied index.
 * @param tileIndex Index of the ART tile.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const BuildTile *BuildAssetManager::GetTile(std::size_t tileIndex) const noexcept
{
    if (!imports_ || !imports_->world || tileIndex >= imports_->world->tiles.size()) return nullptr;
    return &imports_->world->tiles[tileIndex];
}

bool BuildAssetManager::CopyTileRegion(std::size_t sourceTile, std::int32_t sourceX,
                                       std::int32_t sourceY, std::uint32_t width,
                                       std::uint32_t height, std::size_t destinationTile,
                                       std::int32_t destinationX, std::int32_t destinationY)
{
    if (!imports_ || !imports_->world || sourceTile >= imports_->world->tiles.size() ||
        destinationTile >= imports_->world->tiles.size())
        return false;

    BuildTile &source = imports_->world->tiles[sourceTile];
    BuildTile &destination = imports_->world->tiles[destinationTile];
    if (source.width == 0 || source.height == 0 || destination.width == 0 ||
        destination.height == 0 || source.pixels.size() !=
        static_cast<std::uint64_t>(source.width) * source.height ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        destination.pixels.size() != static_cast<std::uint64_t>(destination.width) * destination.height)
        return false;

    const auto wrap = [](std::int64_t value, std::uint32_t dimension)
    {
        const std::int64_t size = static_cast<std::int64_t>(dimension);
        const std::int64_t wrapped = value % size;
        return static_cast<std::uint32_t>(wrapped < 0 ? wrapped + size : wrapped);
    };

    bool changed = false;
    for (std::uint32_t x = 0; x < width; ++x)
    {
        for (std::uint32_t y = 0; y < height; ++y)
        {
            const std::int64_t dx = static_cast<std::int64_t>(destinationX) + x;
            const std::int64_t dy = static_cast<std::int64_t>(destinationY) + y;
            if (dx < 0 || dy < 0 || dx >= destination.width || dy >= destination.height)
                continue;

            const std::uint32_t sx = wrap(static_cast<std::int64_t>(sourceX) + x, source.width);
            const std::uint32_t sy = wrap(static_cast<std::int64_t>(sourceY) + y, source.height);
            const std::uint8_t pixel = source.pixels[static_cast<std::size_t>(sx) * source.height + sy];
            if (pixel == 255u) continue;
            destination.pixels[static_cast<std::size_t>(dx) * destination.height +
                               static_cast<std::size_t>(dy)] = pixel;
            changed = true;
        }
    }
    if (changed) ++imports_->world->resourceRevision;
    return true;
}

bool BuildAssetManager::RotateSquareTile(std::size_t tileIndex)
{
    if (!imports_ || !imports_->world || tileIndex >= imports_->world->tiles.size())
        return false;
    BuildTile &tile = imports_->world->tiles[tileIndex];
    if (tile.width == 0 || tile.width != tile.height ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        tile.pixels.size() != static_cast<std::uint64_t>(tile.width) * tile.height)
        return false;

    /**
     * @brief Handles rotated for this part of NeoBuild.
     * @return The rotated value.
     */
    std::vector<std::uint8_t> rotated(tile.pixels.size());
    for (std::uint32_t x = 0; x < tile.width; ++x)
        for (std::uint32_t y = 0; y < tile.height; ++y)
            rotated[static_cast<std::size_t>(tile.width - 1u - y) * tile.height + x] =
                tile.pixels[static_cast<std::size_t>(x) * tile.height + y];
    tile.pixels = std::move(rotated);
    ++imports_->world->resourceRevision;
    return true;
}

void BuildAssetManager::Clear() noexcept
{
    if (imports_ && imports_->world)
    {
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        imports_->world->tiles.clear();
        ++imports_->world->resourceRevision;
    }
}
