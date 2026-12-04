#pragma once

#include "../Core/BuildExport.h"

#include "BuildCompression.h"

class BUILD_ENGINE_API BuildLzwCompression final : public BuildCompression
{
public:
    // Standard is the BUILD block layout used by the v1.3D and v1.5 files.
    // Early is the variant found in the Duke Nukem 3D 1.0/1.1 shareware demos:
    // codes start at nine bits, the code width grows one dictionary entry
    // sooner, and the narrow-code correction of the standard layout is absent.
    enum class Format : std::uint8_t
    {
        Standard,
        Early
    };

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
                           std::vector<std::uint8_t> &records,
                           Format format = Format::Standard) const;

private:
    bool DecodeBlock(const std::uint8_t *source, std::size_t sourceSize,
                     std::vector<std::uint8_t> &destination,
                     Format format = Format::Standard) const;
};
