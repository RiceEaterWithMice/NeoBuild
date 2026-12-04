/**
 * @file BuildArtManager.cpp
 * @brief Loads ART tile data and makes it available to the renderer and game modules.
 */
#include "BuildArtManager.h"

#include "BuildAssetManager.h"
#include "../Core/BuildWorld.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

/**
 * @brief Stores or manages the build art reader data used by this part of the project.
 */
class BuildArtReader final
{
public:
    explicit BuildArtReader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

    bool ReadU16(std::uint16_t &value)
    {
        if (Remaining() < 2) return false;
        value = static_cast<std::uint16_t>(bytes_[position_]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes_[position_ + 1]) << 8);
        position_ += 2;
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

    std::size_t Position() const noexcept { return position_; }
    std::size_t Remaining() const noexcept { return bytes_.size() - position_; }

private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t position_ = 0;
};

bool BuildArtManager::DecodeArchive(const std::vector<std::uint8_t> &data,
                                    std::uint16_t archiveIndex)
{
    if (!imports_ || !imports_->world || data.size() < 16) return false;

    /**
     * @brief Handles reader for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The reader value.
     */
    BuildArtReader reader(data);
    std::uint32_t version = 0;
    std::uint32_t declaredTileCount = 0;
    std::uint32_t firstTile = 0;
    std::uint32_t lastTile = 0;
    if (!reader.ReadU32(version) || !reader.ReadU32(declaredTileCount) ||
        /**
         * @brief Handles read u32 for this part of NeoBuild.
         * @param firstTile The first tile value used by this operation.
         * @return The read u32 value.
         */
        !reader.ReadU32(firstTile) || !reader.ReadU32(lastTile))
        return false;

    if (version != 1 || declaredTileCount > BuildMaxTiles ||
        firstTile >= BuildMaxTiles || lastTile < firstTile || lastTile >= BuildMaxTiles)
        return false;

    const std::size_t count = static_cast<std::size_t>(lastTile - firstTile + 1);
    if (count > (data.size() - 16u) / 8u) return false;

    /**
     * @brief Handles widths for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The widths value.
     */
    std::vector<std::uint16_t> widths(count);
    /**
     * @brief Handles heights for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The heights value.
     */
    std::vector<std::uint16_t> heights(count);
    /**
     * @brief Handles animations for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The animations value.
     */
    std::vector<std::uint32_t> animations(count);
    for (std::uint16_t &width : widths)
        if (!reader.ReadU16(width)) return false;
    for (std::uint16_t &height : heights)
        if (!reader.ReadU16(height)) return false;
    for (std::uint32_t &animation : animations)
        if (!reader.ReadU32(animation)) return false;

    std::size_t payloadOffset = reader.Position();
    std::vector<BuildTile> decodedTiles;
    std::vector<BuildArtTileInfo> decodedInfo;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The reserve value.
     */
    decodedTiles.reserve(count);
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The reserve value.
     */
    decodedInfo.reserve(count);

    constexpr std::uint16_t MaximumArtDimension = 4096;
    constexpr std::uint64_t MaximumArtTilePixels = 16u * 1024u * 1024u;
    std::uint64_t alignedArchiveBytes = 0;
    for (std::size_t index = 0; index < count; ++index)
    {
        if ((widths[index] == 0) != (heights[index] == 0) ||
            widths[index] > MaximumArtDimension || heights[index] > MaximumArtDimension)
            return false;

        const std::uint64_t pixelCount64 = static_cast<std::uint64_t>(widths[index]) * heights[index];
        if (pixelCount64 > MaximumArtTilePixels ||
            /**
             * @brief Handles max for this part of NeoBuild.
             * @return The max value.
             */
            pixelCount64 > std::numeric_limits<std::size_t>::max()) return false;
        const std::size_t pixelCount = static_cast<std::size_t>(pixelCount64);
        if (payloadOffset > data.size() || pixelCount > data.size() - payloadOffset) return false;

        BuildTile tile;
        tile.width = widths[index];
        tile.height = heights[index];
        tile.animation = animations[index];
        /**
         * @brief Handles assign for this part of NeoBuild.
         * @return The assign value.
         */
        tile.pixels.assign(data.begin() + static_cast<std::ptrdiff_t>(payloadOffset),
                           /**
                            * @brief Handles begin for this part of NeoBuild.
                            * @return The begin value.
                            */
                           data.begin() + static_cast<std::ptrdiff_t>(payloadOffset + pixelCount));
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        decodedTiles.push_back(std::move(tile));

        BuildArtTileInfo info;
        info.width = widths[index];
        info.height = heights[index];
        info.animation = animations[index];
        info.dataOffset = payloadOffset;
        info.archive = archiveIndex;
        info.valid = true;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param info The info value used by this operation.
         * @return The push_back value.
         */
        decodedInfo.push_back(info);

        payloadOffset += pixelCount;
        alignedArchiveBytes += (pixelCount64 + 15u) & ~std::uint64_t(15u);
    }

    BuildWorld &world = *imports_->world;
    const std::size_t requiredSize = static_cast<std::size_t>(lastTile) + 1;
    if (world.tiles.size() < requiredSize) world.tiles.resize(requiredSize);
    if (world.artTiles.size() < requiredSize) world.artTiles.resize(requiredSize);

    for (std::size_t index = 0; index < count; ++index)
    {
        const std::size_t tileIndex = static_cast<std::size_t>(firstTile) + index;
        world.tiles[tileIndex] = std::move(decodedTiles[index]);
        world.artTiles[tileIndex] = decodedInfo[index];
    }

    ++world.resourceRevision;
    world.artVersion = static_cast<std::int32_t>(version);
    world.artDataSize += alignedArchiveBytes;
    return true;
}

bool BuildArtManager::LoadArchive(const std::filesystem::path &archivePath,
                                  std::uint16_t archiveIndex)
{
    if (!imports_ || !imports_->assets) return false;
    std::vector<std::uint8_t> data;
    if (!imports_->assets->ReadAsset(archivePath, data)) return false;
    return DecodeArchive(data, archiveIndex);
}

bool BuildArtManager::LoadArchives(const std::filesystem::path &firstArchive)
{
    if (!imports_ || !imports_->assets || !imports_->world) return false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    Clear();

    std::string stem = firstArchive.stem().string();
    std::size_t digitStart = stem.size();
    while (digitStart > 0 && stem[digitStart - 1] >= '0' && stem[digitStart - 1] <= '9')
        --digitStart;

    if (digitStart == stem.size())
        return LoadArchive(firstArchive, 0);

    const std::string prefix = stem.substr(0, digitStart);
    const std::string extension = firstArchive.extension().string();
    const std::filesystem::path parent = firstArchive.parent_path();
    bool loadedAny = false;

    for (std::uint16_t archiveIndex = 0; archiveIndex < 256; ++archiveIndex)
    {
        std::string filename = prefix;
        const std::string number = std::to_string(archiveIndex);
        if (number.size() < 3) filename.append(3 - number.size(), '0');
        filename += number;
        filename += extension;

        std::vector<std::uint8_t> data;
        if (!imports_->assets->ReadAsset(parent / filename, data))
        {
            if (archiveIndex == 0) return false;
            break;
        }

        if (!DecodeArchive(data, archiveIndex))
        {
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            Clear();
            return false;
        }
        loadedAny = true;
    }

    return loadedAny;
}

void BuildArtManager::Clear() noexcept
{
    if (!imports_ || !imports_->world) return;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    imports_->world->artTiles.clear();
    imports_->world->artDataSize = 0;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    imports_->world->tiles.clear();
    ++imports_->world->resourceRevision;
}

std::int32_t BuildArtManager::GetAnimationOffset(std::size_t tileIndex,
                                                std::uint64_t clock) const noexcept
{
    if (!imports_ || !imports_->world || tileIndex >= imports_->world->tiles.size()) return 0;
    const std::uint32_t animation = imports_->world->tiles[tileIndex].animation;
    const std::uint32_t frameCount = animation & 63u;
    if (frameCount == 0) return 0;

    const std::uint64_t frame = clock >> ((animation >> 24u) & 15u);
    switch (animation & 192u)
    {
        case 64u:
        {
            const std::uint64_t cycle = frame % (frameCount * 2u);
            return static_cast<std::int32_t>(cycle < frameCount
                ? cycle : frameCount * 2u - cycle);
        }
        case 128u:
            return static_cast<std::int32_t>(frame % (frameCount + 1u));
        case 192u:
            return -static_cast<std::int32_t>(frame % (frameCount + 1u));
        default:
            return 0;
    }
}

std::size_t BuildArtManager::GetAnimatedTile(std::size_t tileIndex,
                                             std::uint64_t clock) const noexcept
{
    if (!imports_ || !imports_->world || tileIndex >= imports_->world->tiles.size()) return tileIndex;
    const std::int64_t animated = static_cast<std::int64_t>(tileIndex) +
        /**
         * @brief Returns the current animation offset.
         * @param tileIndex Index of the ART tile.
         * @param clock The clock value used by this operation.
         * @return The get animation offset value.
         */
        GetAnimationOffset(tileIndex, clock);
    if (animated < 0 || static_cast<std::uint64_t>(animated) >= BuildMaxTiles)
        return tileIndex;

    // An empty ART frame is a valid animation result. The renderer checks the
    // resolved tile's data and skips drawing it, preserving intentional blanks.
    return static_cast<std::size_t>(animated);
}
