/**
 * @file BuildSound.h
 * @brief Loads and plays sound effects with volume, priority and position.
 */
#pragma once

#include "../Core/BuildExport.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Decoded sound effect: interleaved signed 16-bit PCM, mono or stereo.
/**
 * @brief Stores the build sound data used by this part of NeoBuild.
 */
struct BuildSound
{
    std::vector<std::int16_t> samples;
    std::uint32_t channels = 1;
    std::uint32_t sampleRate = 11025;

    /**
     * @brief Handles frame count for this object.
     * @return The frame count value.
     */
    std::size_t FrameCount() const noexcept
    {
        return channels != 0 ? samples.size() / channels : 0;
    }
};

// Decoders never read outside [data, data + size). Malformed input is rejected
// and leaves the output untouched.
/**
 * @brief Provides the build sound decoder operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildSoundDecoder
{
public:
    /**
     * @brief Lists the values used for format.
     */
    enum class Format
    {
        Unknown,
        Wav,
        Voc
    };

    /**
     * @brief Handles detect for this object.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @return The detect value.
     */
    static Format Detect(const std::uint8_t *data, std::size_t size) noexcept;

    // RIFF/WAVE, uncompressed PCM, 8 or 16 bit, 1 or 2 channels.
    /**
     * @brief Handles decode wav for this object.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param out The out value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool DecodeWav(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Creative Voice File. Handles sound (1), continuation (2), silence (3),
    // extended/stereo (8) and new-format (9) blocks with uncompressed PCM.
    /**
     * @brief Handles decode voc for this object.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param out The out value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool DecodeVoc(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Detects WAV or VOC from the header.
    /**
     * @brief Handles decode for this object.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param out The out value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool Decode(const std::uint8_t *data, std::size_t size,
                       BuildSound &out, std::string *error = nullptr);

    // Headerless unsigned 8-bit mono PCM.
    /**
     * @brief Handles from raw8 for this object.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param sampleRate The sample rate value used by this operation.
     * @param out The out value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool FromRaw8(const std::uint8_t *data, std::size_t size,
                         std::uint32_t sampleRate, BuildSound &out);
};
