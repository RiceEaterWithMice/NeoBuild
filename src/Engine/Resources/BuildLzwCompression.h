#pragma once

#include "../Core/BuildExport.h"

#include "BuildCompression.h"

class BUILD_ENGINE_API BuildLzwCompression final : public BuildCompression
{
public:
    static constexpr std::size_t BlockSize = 16384;
    static constexpr std::size_t MaximumEncodedBlockSize = BlockSize + (BlockSize >> 4) + 16;

    bool Compress(const std::vector<std::uint8_t> &source,
                  std::vector<std::uint8_t> &destination) override;
    bool Decompress(const std::vector<std::uint8_t> &source,
                    std::vector<std::uint8_t> &destination) override;

    bool CompressRecords(const std::vector<std::uint8_t> &records,
                         std::size_t recordSize, std::size_t recordCount,
                         std::vector<std::uint8_t> &destination);
    bool DecompressRecords(const std::vector<std::uint8_t> &source,
                           std::size_t recordSize, std::size_t recordCount,
                           std::vector<std::uint8_t> &records) const;

private:
    bool DecodeBlock(const std::uint8_t *source, std::size_t sourceSize,
                     std::vector<std::uint8_t> &destination) const;
};
