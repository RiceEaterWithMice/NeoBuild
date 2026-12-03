#pragma once

#include "../Core/BuildExport.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Bounds-checked decoder for the original 320x200, 256-colour ANIMLIB format.
class BUILD_ENGINE_API BuildAnmAnimation final
{
public:
    static constexpr std::uint32_t Width = 320;
    static constexpr std::uint32_t Height = 200;
    static constexpr std::size_t PixelCount = Width * Height;
    static constexpr std::size_t ImageBufferSize = 0x10000;

    bool Load(const std::vector<std::uint8_t> &source, std::string *error = nullptr);
    void Clear() noexcept;
    bool IsLoaded() const noexcept;
    // Original ANIMLIB draws records 0 through nRecords - 2; the final
    // record is reserved for the loop delta and is not shown as a frame.
    std::size_t GetPlaybackFrameCount() const noexcept;
    std::size_t GetFrameCount() const noexcept;
    std::uint16_t GetFramesPerSecond() const noexcept;
    const std::array<std::uint8_t, 768> &GetPalette() const noexcept;

    // Decodes forward from the last requested frame, or resets and decodes
    // from frame zero when seeking backwards.
    bool DecodeFrame(std::size_t frameIndex, std::vector<std::uint8_t> &pixels,
                     std::string *error = nullptr);

private:
    struct FrameRecord
    {
        std::size_t offset = 0;
        std::size_t size = 0;
    };

    static bool DecodeRunSkipDump(const std::uint8_t *source,
                                  std::size_t sourceSize,
                                  std::array<std::uint8_t, ImageBufferSize> &destination,
                                  std::string *error);
    static std::uint16_t ReadU16(const std::uint8_t *bytes) noexcept;
    static std::uint32_t ReadU32(const std::uint8_t *bytes) noexcept;
    static std::int8_t ReadI8(std::uint8_t value) noexcept;

    std::vector<std::uint8_t> source_;
    std::vector<FrameRecord> frames_;
    std::array<std::uint8_t, 768> palette_{};
    std::array<std::uint8_t, ImageBufferSize> imageBuffer_{};
    std::uint16_t framesPerSecond_ = 0;
    std::int64_t decodedFrame_ = -1;
};
