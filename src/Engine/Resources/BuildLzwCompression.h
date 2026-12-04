/**
 * @file BuildLzwCompression.h
 * @brief Reads and writes the LZW data used by BUILD resource files.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "BuildCompression.h"

/**
 * @brief Reads and writes the LZW data used by BUILD resource files.
 */
class BUILD_ENGINE_API BuildLzwCompression final : public BuildCompression
{
public:
    static constexpr std::size_t BlockSize = 16384;
    static constexpr std::size_t MaximumEncodedBlockSize = BlockSize + (BlockSize >> 4) + 16;

    /**
     * @brief Handles compress for this object.
     * @param source Source path or data used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Compress(const std::vector<std::uint8_t> &source,
                  std::vector<std::uint8_t> &destination) override;
    /**
     * @brief Handles decompress for this object.
     * @param source Source path or data used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Decompress(const std::vector<std::uint8_t> &source,
                    std::vector<std::uint8_t> &destination) override;

    /**
     * @brief Handles compress records for this object.
     * @param records The records value used by this operation.
     * @param recordSize The record size value used by this operation.
     * @param recordCount The record count value used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CompressRecords(const std::vector<std::uint8_t> &records,
                         std::size_t recordSize, std::size_t recordCount,
                         std::vector<std::uint8_t> &destination);
    /**
     * @brief Handles decompress records for this object.
     * @param source Source path or data used by this operation.
     * @param recordSize The record size value used by this operation.
     * @param recordCount The record count value used by this operation.
     * @param records The records value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DecompressRecords(const std::vector<std::uint8_t> &source,
                           std::size_t recordSize, std::size_t recordCount,
                           std::vector<std::uint8_t> &records) const;

private:
    /**
     * @brief Handles decode block for this object.
     * @param source Source path or data used by this operation.
     * @param sourceSize The source size value used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DecodeBlock(const std::uint8_t *source, std::size_t sourceSize,
                     std::vector<std::uint8_t> &destination) const;
};
