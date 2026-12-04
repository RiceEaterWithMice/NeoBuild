/**
 * @file BuildLzwCompression.cpp
 * @brief Reads and writes the LZW data used by BUILD resource files.
 */
#include "BuildLzwCompression.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>

static constexpr std::size_t BuildLzwHeaderSize = 4;
static constexpr std::size_t BuildLzwDictionaryCapacity = BuildLzwCompression::MaximumEncodedBlockSize;

/**
 * @brief Handles build lzw read u16 for this part of NeoBuild.
 * @param data Data buffer used by this operation.
 * @return The build lzw read u16 value.
 */
static std::uint16_t BuildLzwReadU16(const std::uint8_t *data) noexcept
{
    return static_cast<std::uint16_t>(data[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[1]) << 8);
}

/**
 * @brief Handles build lzw append u16 for this part of NeoBuild.
 * @param data Data buffer used by this operation.
 * @param value Value to set or check.
 */
static void BuildLzwAppendU16(std::vector<std::uint8_t> &data, std::uint16_t value)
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

bool BuildLzwCompression::Compress(const std::vector<std::uint8_t> &source,
                                   std::vector<std::uint8_t> &destination)
{
    if (source.size() > BlockSize || source.size() > std::numeric_limits<std::uint16_t>::max())
        return false;

    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    destination.clear();
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    destination.reserve(BuildLzwHeaderSize + source.size());
    /**
     * @brief Handles build lzw append u16 for this part of NeoBuild.
     * @param destination Destination for the data or object.
     * @return The build lzw append u16 value.
     */
    BuildLzwAppendU16(destination, static_cast<std::uint16_t>(source.size()));
    /**
     * @brief Handles build lzw append u16 for this part of NeoBuild.
     * @param destination Destination for the data or object.
     * @return The build lzw append u16 value.
     */
    BuildLzwAppendU16(destination, 0);
    /**
     * @brief Handles insert for this part of NeoBuild.
     * @return The insert value.
     */
    destination.insert(destination.end(), source.begin(), source.end());
    return true;
}

bool BuildLzwCompression::Decompress(const std::vector<std::uint8_t> &source,
                                     std::vector<std::uint8_t> &destination)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    destination.clear();
    return DecodeBlock(source.data(), source.size(), destination);
}

bool BuildLzwCompression::DecodeBlock(const std::uint8_t *source, std::size_t sourceSize,
                                      std::vector<std::uint8_t> &destination) const
{
    if (!source || sourceSize < BuildLzwHeaderSize)
        return false;

    const std::size_t uncompressedSize = BuildLzwReadU16(source);
    std::size_t stringCount = BuildLzwReadU16(source + 2);
    if (uncompressedSize > BlockSize)
        return false;

    /**
     * @brief Handles assign for this part of NeoBuild.
     * @param uncompressedSize The uncompressed size value used by this operation.
     * @return The assign value.
     */
    destination.assign(uncompressedSize, 0);
    if (stringCount == 0)
    {
        const std::size_t copySize = std::min(uncompressedSize, sourceSize - BuildLzwHeaderSize);
        if (copySize != 0)
            std::memcpy(destination.data(), source + BuildLzwHeaderSize, copySize);
        return true;
    }

    std::array<std::int16_t, BuildLzwDictionaryCapacity> firstCharacter{};
    std::array<std::int16_t, BuildLzwDictionaryCapacity> parentCode{};
    std::array<std::uint8_t, BuildLzwDictionaryCapacity> reverseStack{};
    for (std::size_t index = 0; index < 256; ++index)
    {
        firstCharacter[index] = static_cast<std::int16_t>(index);
        parentCode[index] = static_cast<std::int16_t>(index);
    }

    std::size_t currentString = 256;
    std::size_t bitPosition = 32;
    std::size_t outputPosition = 0;
    unsigned int bitWidth = 8;
    std::size_t nextWidthAt = 256;
    stringCount = std::min(stringCount, BuildLzwDictionaryCapacity);

    const auto getBits = [source, sourceSize](std::size_t offset, unsigned int count) noexcept
    {
        std::uint32_t value = 0;
        for (unsigned int bit = 0; bit < count; ++bit)
        {
            const std::size_t absoluteBit = offset + bit;
            const std::size_t byteIndex = absoluteBit >> 3;
            if (byteIndex >= sourceSize) break;
            if ((source[byteIndex] & (1u << (absoluteBit & 7u))) != 0)
                value |= (1u << bit);
        }
        return value;
    };

    while (currentString < stringCount && outputPosition < uncompressedSize)
    {
        std::size_t code = getBits(bitPosition, bitWidth) & (nextWidthAt - 1u);
        bitPosition += bitWidth;
        if ((code & ((nextWidthAt >> 1u) - 1u)) >
            ((currentString - 1u) & ((nextWidthAt >> 1u) - 1u)))
        {
            code &= (nextWidthAt >> 1u) - 1u;
            --bitPosition;
        }

        parentCode[currentString] = static_cast<std::int16_t>(code);
        std::size_t stackSize = 0;
        std::size_t walk = code;
        std::size_t safety = 0;
        while (walk >= 256u && walk < currentString &&
               /**
                * @brief Handles size for this part of NeoBuild.
                * @return The size value.
                */
               stackSize < reverseStack.size() && safety++ < BuildLzwDictionaryCapacity)
        {
            reverseStack[stackSize++] = static_cast<std::uint8_t>(firstCharacter[walk] & 0xff);
            const std::int16_t parent = parentCode[walk];
            if (parent < 0) return false;
            walk = static_cast<std::size_t>(parent);
        }

        // The original BUILD decoder substitutes zero for an invalid root code
        // and zero-fills any short output. Keep that on-disk behavior, while the
        // bounds above prevent malformed dictionary chains from reading memory.
        const std::uint8_t first = walk <= 255u ? static_cast<std::uint8_t>(walk) : 0;
        destination[outputPosition++] = first;
        while (stackSize != 0 && outputPosition < uncompressedSize)
            destination[outputPosition++] = reverseStack[--stackSize];

        firstCharacter[currentString - 1u] = static_cast<std::int16_t>(first);
        firstCharacter[currentString] = static_cast<std::int16_t>(first);
        ++currentString;
        if (currentString > nextWidthAt)
        {
            ++bitWidth;
            nextWidthAt <<= 1u;
            if (bitWidth > 15u) bitWidth = 15u;
        }
    }

    return true;
}

bool BuildLzwCompression::CompressRecords(const std::vector<std::uint8_t> &records,
                                          std::size_t recordSize,
                                          std::size_t recordCount,
                                          std::vector<std::uint8_t> &destination)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    destination.clear();
    if (recordSize == 0 || recordCount == 0)
        return records.empty();
    if (recordCount > std::numeric_limits<std::size_t>::max() / recordSize ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        records.size() != recordSize * recordCount)
        return false;

    const std::size_t totalSize = records.size();
    if (recordSize > BlockSize)
    {
        recordSize = 1;
        recordCount = totalSize;
    }

    /**
     * @brief Handles delta for this part of NeoBuild.
     * @param totalSize The total size value used by this operation.
     * @return The delta value.
     */
    std::vector<std::uint8_t> delta(totalSize);
    std::copy_n(records.begin(), recordSize, delta.begin());
    for (std::size_t record = 1; record < recordCount; ++record)
    {
        const std::size_t offset = record * recordSize;
        const std::size_t previous = offset - recordSize;
        for (std::size_t byte = 0; byte < recordSize; ++byte)
            delta[offset + byte] = static_cast<std::uint8_t>(records[offset + byte] - records[previous + byte]);
    }

    const std::size_t recordsPerBlock = std::max<std::size_t>(1, BlockSize / recordSize);
    std::vector<std::uint8_t> encodedBlock;
    std::size_t firstRecord = 0;
    while (firstRecord < recordCount)
    {
        const std::size_t blockRecords = std::min(recordsPerBlock, recordCount - firstRecord);
        const std::size_t firstByte = firstRecord * recordSize;
        const std::size_t blockSize = blockRecords * recordSize;
        /**
         * @brief Handles block for this part of NeoBuild.
         * @return The block value.
         */
        std::vector<std::uint8_t> block(
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @return The begin value.
             */
            delta.begin() + static_cast<std::ptrdiff_t>(firstByte),
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @return The begin value.
             */
            delta.begin() + static_cast<std::ptrdiff_t>(firstByte + blockSize));
        if (!Compress(block, encodedBlock) || encodedBlock.size() > std::numeric_limits<std::uint16_t>::max())
        {
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            destination.clear();
            return false;
        }
        /**
         * @brief Handles build lzw append u16 for this part of NeoBuild.
         * @param destination Destination for the data or object.
         * @return The build lzw append u16 value.
         */
        BuildLzwAppendU16(destination, static_cast<std::uint16_t>(encodedBlock.size()));
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        destination.insert(destination.end(), encodedBlock.begin(), encodedBlock.end());
        firstRecord += blockRecords;
    }
    return true;
}

bool BuildLzwCompression::DecompressRecords(const std::vector<std::uint8_t> &source,
                                            std::size_t recordSize,
                                            std::size_t recordCount,
                                            std::vector<std::uint8_t> &records) const
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    records.clear();
    if (recordSize == 0 || recordCount == 0)
        return source.empty();
    if (recordCount > std::numeric_limits<std::size_t>::max() / recordSize)
        return false;

    const std::size_t totalSize = recordSize * recordCount;
    if (recordSize > BlockSize)
    {
        recordSize = 1;
        recordCount = totalSize;
    }

    std::vector<std::uint8_t> delta;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param totalSize The total size value used by this operation.
     * @return The reserve value.
     */
    delta.reserve(totalSize);
    std::size_t cursor = 0;
    while (delta.size() < totalSize)
    {
        if (source.size() - cursor < 2) return false;
        const std::size_t encodedSize = BuildLzwReadU16(source.data() + cursor);
        cursor += 2;
        if (encodedSize < BuildLzwHeaderSize || encodedSize > MaximumEncodedBlockSize ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            encodedSize > source.size() - cursor)
            return false;

        std::vector<std::uint8_t> block;
        if (!DecodeBlock(source.data() + cursor, encodedSize, block)) return false;
        cursor += encodedSize;
        if (block.empty() || block.size() > totalSize - delta.size() ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            block.size() % recordSize != 0)
            return false;
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        delta.insert(delta.end(), block.begin(), block.end());
    }
    if (cursor != source.size()) return false;

    /**
     * @brief Handles resize for this part of NeoBuild.
     * @param totalSize The total size value used by this operation.
     * @return The resize value.
     */
    records.resize(totalSize);
    std::copy_n(delta.begin(), recordSize, records.begin());
    for (std::size_t record = 1; record < recordCount; ++record)
    {
        const std::size_t offset = record * recordSize;
        const std::size_t previous = offset - recordSize;
        for (std::size_t byte = 0; byte < recordSize; ++byte)
            records[offset + byte] = static_cast<std::uint8_t>(records[previous + byte] + delta[offset + byte]);
    }
    return true;
}
