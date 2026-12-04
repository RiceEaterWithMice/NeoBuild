/**
 * @file BuildAnmAnimation.h
 * @brief Reads frame data stored in BUILD ANM animation files.
 */
#pragma once

#include "../Core/BuildExport.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Palette-cycle records are stored in the ANM header. Duke3D's original
// ANIMLIB keeps them as metadata and does not apply them during playback.
/**
 * @brief Stores the build anm palette cycle data used by this part of NeoBuild.
 */
struct BuildAnmPaletteCycle
{
    std::uint16_t firstWord = 0;
    std::uint16_t rate = 0;
    std::uint16_t flags = 0;
    std::uint8_t low = 0;
    std::uint8_t high = 0;
};

// Reads the 320x200 indexed RunSkipDump animation format used by ANIMLIB.
/**
 * @brief Reads frame data stored in BUILD ANM animation files.
 */
class BUILD_ENGINE_API BuildAnmAnimation final
{
public:
    static constexpr std::uint32_t Width = 320;
    static constexpr std::uint32_t Height = 200;
    static constexpr std::size_t PixelCount = Width * Height;
    static constexpr std::size_t ImageBufferSize = 0x10000;
    static constexpr std::size_t PaletteCycleCount = 16;

    /**
     * @brief Loads the requested data and reports whether it was successful.
     * @param source Source path or data used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::vector<std::uint8_t> &source, std::string *error = nullptr);
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;
    /**
     * @brief Checks whether loaded is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsLoaded() const noexcept;

    /**
     * @brief Returns the current playback frame count.
     * @return The playback frame count value.
     */
    std::size_t GetPlaybackFrameCount() const noexcept;
    /**
     * @brief Returns the current frame count.
     * @return The frame count value.
     */
    std::size_t GetFrameCount() const noexcept;
    /**
     * @brief Returns the current frames per second.
     * @return The frames per second value.
     */
    std::uint16_t GetFramesPerSecond() const noexcept;
    /**
     * @brief Checks whether this object has valid loop delta.
     * @return true when the condition is met; otherwise false.
     */
    bool HasValidLoopDelta() const noexcept;
    /**
     * @brief Returns the current palette.
     * @return Reference to the current palette.
     */
    const std::array<std::uint8_t, 768> &GetPalette() const noexcept;
    /**
     * @brief Returns the current palette cycles.
     * @return Reference to the current palette cycles.
     */
    const std::array<BuildAnmPaletteCycle, PaletteCycleCount> &GetPaletteCycles() const noexcept;

    // Frames are delta records. Seeking backwards starts at a blank image and
    // applies every record up to the requested frame.
    /**
     * @brief Handles decode frame for this object.
     * @param frameIndex Index of the animation frame.
     * @param pixels The pixels value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DecodeFrame(std::size_t frameIndex, std::vector<std::uint8_t> &pixels,
                     std::string *error = nullptr);

private:
    /**
     * @brief Stores the frame record data used by this part of NeoBuild.
     */
    struct FrameRecord
    {
        std::vector<std::uint8_t> runSkipDump;
    };

    /**
     * @brief Handles decode run skip dump for this object.
     * @param source Source path or data used by this operation.
     * @param destination Destination path for the output file.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool DecodeRunSkipDump(const std::vector<std::uint8_t> &source,
                                  std::vector<std::uint8_t> &destination,
                                  std::string *error);
    /**
     * @brief Handles read u16 for this object.
     * @param bytes The bytes value used by this operation.
     * @return The read u16 value.
     */
    static std::uint16_t ReadU16(const std::uint8_t *bytes) noexcept;
    /**
     * @brief Handles read u32 for this object.
     * @param bytes The bytes value used by this operation.
     * @return The read u32 value.
     */
    static std::uint32_t ReadU32(const std::uint8_t *bytes) noexcept;
    /**
     * @brief Handles read i8 for this object.
     * @param value Value to set or check.
     * @return The read i8 value.
     */
    static std::int8_t ReadI8(std::uint8_t value) noexcept;

    std::vector<FrameRecord> frames_;
    std::array<std::uint8_t, 768> palette_{};
    std::array<BuildAnmPaletteCycle, PaletteCycleCount> paletteCycles_{};
    std::vector<std::uint8_t> imageBuffer_;
    std::uint16_t framesPerSecond_ = 0;
    bool hasLastDelta_ = false;
    bool lastDeltaValid_ = false;
    std::int64_t decodedFrame_ = -1;
};
