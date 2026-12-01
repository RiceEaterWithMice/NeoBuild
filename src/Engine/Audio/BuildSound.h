#pragma once

#include "../Core/BuildExport.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Decoded sound effect: interleaved signed 16-bit PCM, mono or stereo.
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
class BUILD_ENGINE_API BuildSoundDecoder
{
public:
    enum class Format
    {
        Unknown,
        Wav,
        Voc
    };

    static Format Detect(const std::uint8_t *data, std::size_t size) noexcept;

    // RIFF/WAVE, uncompressed PCM, 8 or 16 bit, 1 or 2 channels.
    static bool DecodeWav(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Creative Voice File. Handles sound (1), continuation (2), silence (3),
    // extended/stereo (8) and new-format (9) blocks with uncompressed PCM.
    static bool DecodeVoc(const std::uint8_t *data, std::size_t size,
                          BuildSound &out, std::string *error = nullptr);

    // Detects WAV or VOC from the header.
    static bool Decode(const std::uint8_t *data, std::size_t size,
                       BuildSound &out, std::string *error = nullptr);

    // Headerless unsigned 8-bit mono PCM.
    static bool FromRaw8(const std::uint8_t *data, std::size_t size,
                         std::uint32_t sampleRate, BuildSound &out);
};
