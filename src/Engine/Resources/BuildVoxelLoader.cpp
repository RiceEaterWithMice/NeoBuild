/**
 * @file BuildVoxelLoader.cpp
 * @brief Loads BUILD voxel models and their animation frames.
 */
#include "BuildVoxel.h"

#include <algorithm>
#include <limits>
#include <sstream>

/**
 * @brief Stores or manages the build voxel reader data used by this part of the project.
 */
class BuildVoxelReader final
{
public:
    explicit BuildVoxelReader(const std::vector<std::uint8_t> &data) : data_(data) {}

    bool ReadU16(std::uint16_t &value)
    {
        if (Remaining() < 2u) return false;
        value = static_cast<std::uint16_t>(data_[position_]) |
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(data_[position_ + 1u]) << 8u);
        position_ += 2u;
        return true;
    }

    bool ReadU32(std::uint32_t &value)
    {
        if (Remaining() < 4u) return false;
        value = static_cast<std::uint32_t>(data_[position_]) |
            (static_cast<std::uint32_t>(data_[position_ + 1u]) << 8u) |
            (static_cast<std::uint32_t>(data_[position_ + 2u]) << 16u) |
            (static_cast<std::uint32_t>(data_[position_ + 3u]) << 24u);
        position_ += 4u;
        return true;
    }

    bool Seek(std::size_t position)
    {
        if (position > data_.size()) return false;
        position_ = position;
        return true;
    }

    std::size_t Position() const noexcept { return position_; }
    std::size_t Remaining() const noexcept { return data_.size() - position_; }

private:
    const std::vector<std::uint8_t> &data_;
    std::size_t position_ = 0;
};

/**
 * @brief Handles build voxel fail for this part of NeoBuild.
 * @param error Receives a readable explanation if the operation fails.
 * @param message The message value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildVoxelFail(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
}

bool BuildVoxelLoader::Load(const std::vector<std::uint8_t> &data,
                            BuildVoxelAsset &asset, std::string *error) const
{
    constexpr std::size_t paletteSize = 256u * 3u;
    constexpr std::size_t fixedMipHeaderSize = 24u;
    constexpr std::uint32_t maximumDimension = 256u;
    constexpr std::size_t maximumMipLevels = 5u;

    if (data.size() < 4u + fixedMipHeaderSize + paletteSize)
        return BuildVoxelFail(error, "KVX file is too small");

    const std::size_t paletteOffset = data.size() - paletteSize;
    /**
     * @brief Handles reader for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @return The reader value.
     */
    BuildVoxelReader reader(data);
    BuildVoxelAsset candidate;
    std::size_t mipIndex = 0;

    while (reader.Position() < paletteOffset)
    {
        if (mipIndex >= maximumMipLevels)
            return BuildVoxelFail(error, "KVX contains more than five mip levels");
        if (paletteOffset - reader.Position() < 4u)
            return BuildVoxelFail(error, "KVX mip size field is truncated");

        std::uint32_t mipByteCount = 0;
        if (!reader.ReadU32(mipByteCount))
            return BuildVoxelFail(error, "KVX mip size field is truncated");
        const std::size_t mipStart = reader.Position();
        if (mipByteCount < fixedMipHeaderSize || mipByteCount > paletteOffset - mipStart)
            return BuildVoxelFail(error, "KVX mip size is outside the file bounds");
        const std::size_t mipEnd = mipStart + mipByteCount;

        BuildVoxelMipLevel level;
        if (!reader.ReadU32(level.width) || !reader.ReadU32(level.depth) ||
            /**
             * @brief Handles read u32 for this part of NeoBuild.
             * @param height Height in pixels.
             * @return The read u32 value.
             */
            !reader.ReadU32(level.height))
            return BuildVoxelFail(error, "KVX dimensions are truncated");
        std::uint32_t pivotX = 0;
        std::uint32_t pivotY = 0;
        std::uint32_t pivotZ = 0;
        if (!reader.ReadU32(pivotX) || !reader.ReadU32(pivotY) || !reader.ReadU32(pivotZ))
            return BuildVoxelFail(error, "KVX pivot is truncated");

        if (level.width == 0 || level.depth == 0 || level.height == 0 ||
            level.width > maximumDimension || level.depth > maximumDimension ||
            level.height > 255u)
            return BuildVoxelFail(error, "KVX dimensions exceed supported limits");

        level.pivotX = static_cast<std::int32_t>(pivotX);
        level.pivotY = static_cast<std::int32_t>(pivotY);
        level.pivotZ = static_cast<std::int32_t>(pivotZ);

        const std::uint64_t xOffsetCount = static_cast<std::uint64_t>(level.width) + 1u;
        const std::uint64_t xyOffsetCount = static_cast<std::uint64_t>(level.width) *
            (static_cast<std::uint64_t>(level.depth) + 1u);
        const std::uint64_t xOffsetBytes = xOffsetCount * 4u;
        const std::uint64_t xyOffsetBytes = xyOffsetCount * 2u;
        const std::uint64_t tableBytes64 = xOffsetBytes + xyOffsetBytes;
        const std::uint64_t fixedBytes64 = fixedMipHeaderSize + tableBytes64;
        if (fixedBytes64 > mipByteCount ||
            /**
             * @brief Handles max for this part of NeoBuild.
             * @return The max value.
             */
            tableBytes64 > std::numeric_limits<std::size_t>::max())
            return BuildVoxelFail(error, "KVX offset tables exceed the mip bounds");
        const std::size_t tableBytes = static_cast<std::size_t>(tableBytes64);

        /**
         * @brief Handles x offsets for this part of NeoBuild.
         * @return The x offsets value.
         */
        std::vector<std::uint32_t> xOffsets(static_cast<std::size_t>(xOffsetCount));
        for (std::uint32_t &offset : xOffsets)
            if (!reader.ReadU32(offset))
                return BuildVoxelFail(error, "KVX X offset table is truncated");

        const std::size_t xyCount = static_cast<std::size_t>(xyOffsetCount);
        /**
         * @brief Handles xy offsets for this part of NeoBuild.
         * @param xyCount The xy count value used by this operation.
         * @return The xy offsets value.
         */
        std::vector<std::uint16_t> xyOffsets(xyCount);
        for (std::uint16_t &offset : xyOffsets)
            if (!reader.ReadU16(offset))
                return BuildVoxelFail(error, "KVX XY offset table is truncated");

        if (xOffsets.front() != tableBytes)
            return BuildVoxelFail(error, "KVX first X offset does not match its offset-table size");
        for (std::size_t index = 1; index < xOffsets.size(); ++index)
            if (xOffsets[index] < xOffsets[index - 1u])
                return BuildVoxelFail(error, "KVX X offsets are not monotonic");

        const std::size_t slabDataStart = reader.Position();
        const std::size_t slabDataSize = mipEnd - slabDataStart;
        if (xOffsets.back() < tableBytes ||
            static_cast<std::uint64_t>(xOffsets.back() - tableBytes) > slabDataSize)
            return BuildVoxelFail(error, "KVX final X offset exceeds slab data");

        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param depth The depth value used by this operation.
         * @return The resize value.
         */
        level.columns.resize(static_cast<std::size_t>(level.width) * level.depth);
        for (std::uint32_t x = 0; x < level.width; ++x)
        {
            const std::size_t rowOffset = static_cast<std::size_t>(x) *
                (static_cast<std::size_t>(level.depth) + 1u);
            for (std::uint32_t y = 0; y < level.depth; ++y)
            {
                const std::uint64_t columnStart64 = static_cast<std::uint64_t>(xOffsets[x]) + xyOffsets[rowOffset + y];
                const std::uint64_t columnEnd64 = static_cast<std::uint64_t>(xOffsets[x]) + xyOffsets[rowOffset + y + 1u];
                if (columnEnd64 < columnStart64 || columnStart64 < tableBytes ||
                    columnEnd64 > static_cast<std::uint64_t>(tableBytes) + slabDataSize)
                    return BuildVoxelFail(error, "KVX column offsets exceed slab data");

                std::size_t columnPosition = slabDataStart +
                    static_cast<std::size_t>(columnStart64 - tableBytes);
                const std::size_t columnEnd = slabDataStart +
                    static_cast<std::size_t>(columnEnd64 - tableBytes);
                BuildVoxelColumn &column = level.columns[static_cast<std::size_t>(x) * level.depth + y];
                while (columnPosition < columnEnd)
                {
                    if (columnEnd - columnPosition < 3u)
                        return BuildVoxelFail(error, "KVX slab header is truncated");
                    const std::uint8_t top = data[columnPosition++];
                    const std::uint8_t length = data[columnPosition++];
                    const std::uint8_t visibility = static_cast<std::uint8_t>(data[columnPosition++] & 0x3fu);
                    if (length == 0 || static_cast<std::uint32_t>(top) + length > level.height ||
                        columnEnd - columnPosition < length)
                        return BuildVoxelFail(error, "KVX slab length or vertical range is invalid");

                    BuildVoxelSlab slab;
                    slab.top = top;
                    slab.faceVisibility = visibility;
                    /**
                     * @brief Handles assign for this part of NeoBuild.
                     * @return The assign value.
                     */
                    slab.colors.assign(data.begin() + static_cast<std::ptrdiff_t>(columnPosition),
                                       /**
                                        * @brief Handles begin for this part of NeoBuild.
                                        * @return The begin value.
                                        */
                                       data.begin() + static_cast<std::ptrdiff_t>(columnPosition + length));
                    columnPosition += length;
                    /**
                     * @brief Handles push_back for this part of NeoBuild.
                     * @return The push_back value.
                     */
                    column.slabs.push_back(std::move(slab));
                }
            }
        }

        if (!reader.Seek(mipEnd))
            return BuildVoxelFail(error, "KVX mip end is outside the file");
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        candidate.mipLevels.push_back(std::move(level));
        ++mipIndex;
    }

    if (reader.Position() != paletteOffset || candidate.mipLevels.empty())
        return BuildVoxelFail(error, "KVX mip chain does not end at the palette");
    std::copy(data.begin() + static_cast<std::ptrdiff_t>(paletteOffset), data.end(),
              /**
               * @brief Handles begin for this part of NeoBuild.
               * @return The begin value.
               */
              candidate.palette.begin());

    asset = std::move(candidate);
    if (error) error->clear();
    return true;
}

/**
 * @brief Handles build voxel has face for this part of NeoBuild.
 * @param mask The mask value used by this operation.
 * @param face The face value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildVoxelHasFace(std::uint8_t mask, BuildVoxelFace face) noexcept
{
    return (mask & static_cast<std::uint8_t>(face)) != 0;
}

bool BuildVoxelMeshBuilder::Build(const BuildVoxelMipLevel &level, BuildVoxelMesh &mesh) const
{
    if (level.width == 0 || level.depth == 0 || level.height == 0 ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        level.columns.size() != static_cast<std::uint64_t>(level.width) * level.depth)
        return false;

    BuildVoxelMesh candidate;
    std::size_t voxelCount = 0;
    for (const BuildVoxelColumn &column : level.columns)
        for (const BuildVoxelSlab &slab : column.slabs)
            voxelCount += slab.colors.size();
    if (voxelCount > std::numeric_limits<std::size_t>::max() / 6u)
        return false;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The reserve value.
     */
    candidate.quads.reserve(voxelCount * 6u);

    const float pivotX = static_cast<float>(level.pivotX) / 256.0f;
    const float pivotY = static_cast<float>(level.pivotY) / 256.0f;
    const float pivotZ = static_cast<float>(level.pivotZ) / 256.0f;
    const auto vertex = [&](float x, float y, float z)
    {
        return BuildVoxelVertex{ x - pivotX, y - pivotY, z - pivotZ };
    };
    const auto addQuad = [&](BuildVoxelFace face, std::uint8_t color,
                             BuildVoxelVertex a, BuildVoxelVertex b,
                             BuildVoxelVertex c, BuildVoxelVertex d)
    {
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        candidate.quads.push_back({ { a, b, c, d }, color, face });
    };

    for (std::uint32_t x = 0; x < level.width; ++x)
    {
        for (std::uint32_t y = 0; y < level.depth; ++y)
        {
            const BuildVoxelColumn &column = level.columns[static_cast<std::size_t>(x) * level.depth + y];
            for (const BuildVoxelSlab &slab : column.slabs)
            {
                for (std::size_t index = 0; index < slab.colors.size(); ++index)
                {
                    const float z = static_cast<float>(slab.top) + static_cast<float>(index);
                    const std::uint8_t color = slab.colors[index];
                    const float x0 = static_cast<float>(x);
                    const float x1 = x0 + 1.0f;
                    const float y0 = static_cast<float>(y);
                    const float y1 = y0 + 1.0f;
                    const float z0 = z;
                    const float z1 = z + 1.0f;

                    if (BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::PositiveX))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param PositiveX The positive x value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::PositiveX, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y0, z0), vertex(x1, y1, z0),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y1, z1), vertex(x1, y0, z1));
                    if (BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::NegativeX))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param NegativeX The negative x value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::NegativeX, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y0, z0), vertex(x0, y0, z1),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y1, z1), vertex(x0, y1, z0));
                    if (BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::PositiveY))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param PositiveY The positive y value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::PositiveY, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y1, z0), vertex(x0, y1, z1),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y1, z1), vertex(x1, y1, z0));
                    if (BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::NegativeY))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param NegativeY The negative y value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::NegativeY, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y0, z0), vertex(x1, y0, z0),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y0, z1), vertex(x0, y0, z1));

                    if (index == 0u && BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::Top))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param Top The top value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::Top, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y0, z0), vertex(x0, y1, z0),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z0 The z0 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y1, z0), vertex(x1, y0, z0));
                    if (index + 1u == slab.colors.size() &&
                        /**
                         * @brief Handles build voxel has face for this part of NeoBuild.
                         * @param faceVisibility The face visibility value used by this operation.
                         * @param Bottom The bottom value used by this operation.
                         * @return The build voxel has face value.
                         */
                        BuildVoxelHasFace(slab.faceVisibility, BuildVoxelFace::Bottom))
                        /**
                         * @brief Handles add quad for this part of NeoBuild.
                         * @param Bottom The bottom value used by this operation.
                         * @param color The color value used by this operation.
                         * @return The add quad value.
                         */
                        addQuad(BuildVoxelFace::Bottom, color,
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x0 The x0 value used by this operation.
                             * @param y0 The y0 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x0, y0, z1), vertex(x1, y0, z1),
                            /**
                             * @brief Handles vertex for this part of NeoBuild.
                             * @param x1 The x1 value used by this operation.
                             * @param y1 The y1 value used by this operation.
                             * @param z1 The z1 value used by this operation.
                             * @return The vertex value.
                             */
                            vertex(x1, y1, z1), vertex(x0, y1, z1));
                }
            }
        }
    }

    mesh = std::move(candidate);
    return true;
}
