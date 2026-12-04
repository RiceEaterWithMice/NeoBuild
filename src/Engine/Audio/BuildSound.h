/**
 * @file BuildSound.h
 * @brief Defines decoded PCM sound samples and the WAV, VOC and raw sample decoders.
 */
#pragma once

#include "../Core/BuildExport.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Decoded sound effect: interleaved signed 16-bit PCM, mono or stereo.
/**
 * @brief Stores decoded PCM samples, sample rate, channel count and loop bounds for one sound effect.
 */

struct BuildSound
{
    std::vector<std::int16_t> samples;
    std::uint32_t channels = 1;
    std::uint32_t sampleRate = 11025;

    std::size_t FrameCount() const noexcept
    {
        return channels != 0 ? samples.size() / channels : 0;
    }
};

// Decoders never read outside [data, data + size). Malformed input is rejected
// and leaves the output untouched.
/**
 * @brief Detects the source audio format and converts WAV, VOC or raw sample data to PCM.
 */

class BUILD_ENGINE_API BuildSoundDecoder
{
public:
    /**
     * @brief Identifies the supported source formats handled by the sound decoder.
     */

    enum class Format
    {
        Unknown,
        Wav,
        Voc
    };

    /**
     * @brief Identifies the audio format from the supplied file header.
     * @param data Data buffer used by this operation.
     */

    static Format Detect(const std::uint8_t *data, std::size_t size) noexcept;

    // RIFF/WAVE, uncompressed PCM, 8 or 16 bit, 1 or 2 channels.
    /**
     * @brief Reads WAV headers and converts the sample data to the engine PCM format.
     * @param data Data buffer used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    static bool DecodeWav(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Creative Voice File. Handles sound (1), continuation (2), silence (3),
    // extended/stereo (8) and new-format (9) blocks with uncompressed PCM.
    /**
     * @brief Reads Creative Voice (VOC) records and converts their samples to the engine PCM format.
     * @param data Data buffer used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    static bool DecodeVoc(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Detects WAV or VOC from the header.
    /**
     * @brief Selects the decoder for the detected WAV or VOC format.
     * @param data Data buffer used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    static bool Decode(const std::uint8_t *data, std::size_t size,
                       BuildSound &out, std::string *error = nullptr);

    // Headerless unsigned 8-bit mono PCM.
    /**
     * @brief Converts unsigned 8-bit sample data into the engine PCM sound format.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    static bool FromRaw8(const std::uint8_t *data, std::size_t size,
                         std::uint32_t sampleRate, BuildSound &out);
};
