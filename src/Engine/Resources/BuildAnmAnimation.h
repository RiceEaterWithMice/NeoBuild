#pragma once

#include "../Core/BuildExport.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Palette-cycle records are stored in the ANM header. Duke3D's original
// ANIMLIB keeps them as metadata and does not apply them during playback.
struct BuildAnmPaletteCycle
{
    std::uint16_t firstWord = 0;
    std::uint16_t rate = 0;
    std::uint16_t flags = 0;
    std::uint8_t low = 0;
    std::uint8_t high = 0;
};

// Reads the 320x200 indexed RunSkipDump animation format used by ANIMLIB.
class BUILD_ENGINE_API BuildAnmAnimation final
{
public:
    static constexpr std::uint32_t Width = 320;
    static constexpr std::uint32_t Height = 200;
    static constexpr std::size_t PixelCount = Width * Height;
    static constexpr std::size_t ImageBufferSize = 0x10000;
    static constexpr std::size_t PaletteCycleCount = 16;

    bool Load(const std::vector<std::uint8_t> &source, std::string *error = nullptr);
    void Clear() noexcept;
    bool IsLoaded() const noexcept;

    std::size_t GetPlaybackFrameCount() const noexcept;
    std::size_t GetFrameCount() const noexcept;
    std::uint16_t GetFramesPerSecond() const noexcept;
    bool HasValidLoopDelta() const noexcept;
    const std::array<std::uint8_t, 768> &GetPalette() const noexcept;
    const std::array<BuildAnmPaletteCycle, PaletteCycleCount> &GetPaletteCycles() const noexcept;

    // Frames are delta records. Seeking backwards starts at a blank image and
    // applies every record up to the requested frame.
    bool DecodeFrame(std::size_t frameIndex, std::vector<std::uint8_t> &pixels,
                     std::string *error = nullptr);

private:
    struct FrameRecord
    {
        std::vector<std::uint8_t> runSkipDump;
    };

    static bool DecodeRunSkipDump(const std::vector<std::uint8_t> &source,
                                  std::array<std::uint8_t, ImageBufferSize> &destination,
                                  std::string *error);
    static std::uint16_t ReadU16(const std::uint8_t *bytes) noexcept;
    static std::uint32_t ReadU32(const std::uint8_t *bytes) noexcept;
    static std::int8_t ReadI8(std::uint8_t value) noexcept;

    std::vector<FrameRecord> frames_;
    std::array<std::uint8_t, 768> palette_{};
    std::array<BuildAnmPaletteCycle, PaletteCycleCount> paletteCycles_{};
    std::array<std::uint8_t, ImageBufferSize> imageBuffer_{};
    std::uint16_t framesPerSecond_ = 0;
    bool hasLastDelta_ = false;
    bool lastDeltaValid_ = false;
    std::int64_t decodedFrame_ = -1;
};
