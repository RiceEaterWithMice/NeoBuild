/**
 * @file BuildSound.cpp
 * @brief Loads and plays sound effects with volume, priority and position.
 */
#include "BuildSound.h"

#include <algorithm>
#include <cstring>
#include <utility>

/**
 * @brief Handles read u16 le for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read u16 le value.
 */
static std::uint16_t ReadU16LE(const std::uint8_t *p) noexcept
{
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}

/**
 * @brief Handles read u24 le for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read u24 le value.
 */
static std::uint32_t ReadU24LE(const std::uint8_t *p) noexcept
{
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16);
}

/**
 * @brief Handles read u32 le for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read u32 le value.
 */
static std::uint32_t ReadU32LE(const std::uint8_t *p) noexcept
{
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

/**
 * @brief Handles fail for this part of NeoBuild.
 * @param error Receives a readable explanation if the operation fails.
 * @param message The message value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool Fail(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
}

static constexpr std::uint32_t MaximumSampleRate = 192000;
static constexpr std::size_t MaximumSoundFrames = 1u << 28;

/**
 * @brief Handles from unsigned8 for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The from unsigned8 value.
 */
static std::int16_t FromUnsigned8(std::uint8_t value) noexcept
{
    return static_cast<std::int16_t>((static_cast<int>(value) - 128) * 256);
}

/**
 * @brief Handles read signed16 for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read signed16 value.
 */
static std::int16_t ReadSigned16(const std::uint8_t *p) noexcept
{
    return static_cast<std::int16_t>(ReadU16LE(p));
}

static const char VocSignature[] = "Creative Voice File";

BuildSoundDecoder::Format BuildSoundDecoder::Detect(const std::uint8_t *data, std::size_t size) noexcept
{
    if (!data) return Format::Unknown;
    if (size >= 12 && std::memcmp(data, "RIFF", 4) == 0 && std::memcmp(data + 8, "WAVE", 4) == 0)
        return Format::Wav;
    if (size >= 26 && std::memcmp(data, VocSignature, sizeof(VocSignature) - 1) == 0)
        return Format::Voc;
    return Format::Unknown;
}

bool BuildSoundDecoder::DecodeWav(const std::uint8_t *data, std::size_t size,
                                  BuildSound &out, std::string *error)
{
    if (Detect(data, size) != Format::Wav) return Fail(error, "Not a RIFF/WAVE file");

    std::size_t end = size;
    const std::uint64_t declared = static_cast<std::uint64_t>(ReadU32LE(data + 4)) + 8u;
    if (declared < end) end = static_cast<std::size_t>(declared);

    bool haveFormat = false;
    std::uint16_t formatTag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sampleRate = 0;
    std::uint16_t blockAlign = 0;
    std::uint16_t bitsPerSample = 0;
    const std::uint8_t *pcm = nullptr;
    std::size_t pcmSize = 0;

    std::size_t offset = 12;
    while (offset + 8 <= end)
    {
        const std::uint8_t *id = data + offset;
        std::size_t chunkSize = ReadU32LE(data + offset + 4);
        const std::size_t body = offset + 8;
        // A data chunk written by a streaming tool may claim more than exists.
        if (chunkSize > end - body) chunkSize = end - body;

        if (std::memcmp(id, "fmt ", 4) == 0 && chunkSize >= 16)
        {
            formatTag = ReadU16LE(data + body);
            channels = ReadU16LE(data + body + 2);
            sampleRate = ReadU32LE(data + body + 4);
            blockAlign = ReadU16LE(data + body + 12);
            bitsPerSample = ReadU16LE(data + body + 14);
            haveFormat = true;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
        } else if (std::memcmp(id, "data", 4) == 0 && !pcm)
        {
            pcm = data + body;
            pcmSize = chunkSize;
        }
        offset = body + chunkSize + (chunkSize & 1u);
    }

    if (!haveFormat) return Fail(error, "WAV file has no fmt chunk");
    if (!pcm) return Fail(error, "WAV file has no data chunk");
    if (formatTag != 1) return Fail(error, "Only uncompressed PCM WAV is supported");
    if (channels != 1 && channels != 2) return Fail(error, "WAV must be mono or stereo");
    if (bitsPerSample != 8 && bitsPerSample != 16) return Fail(error, "WAV must be 8 or 16 bit");
    if (sampleRate == 0 || sampleRate > MaximumSampleRate) return Fail(error, "WAV sample rate is out of range");
    if (blockAlign != channels * (bitsPerSample / 8)) return Fail(error, "WAV block alignment is inconsistent");

    const std::size_t bytesPerSample = bitsPerSample / 8;
    const std::size_t sampleCount = pcmSize / bytesPerSample / channels * channels;
    if (sampleCount == 0) return Fail(error, "WAV contains no samples");

    BuildSound sound;
    sound.channels = channels;
    sound.sampleRate = sampleRate;
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @param sampleCount The sample count value used by this operation.
     * @return The resize value.
     */
    sound.samples.resize(sampleCount);
    for (std::size_t i = 0; i < sampleCount; ++i)
    {
        sound.samples[i] = bitsPerSample == 8 ? FromUnsigned8(pcm[i])
                                              /**
                                               * @brief Handles read signed16 for this part of NeoBuild.
                                               * @return The read signed16 value.
                                               */
                                              : ReadSigned16(pcm + i * 2);
    }
    out = std::move(sound);
    return true;
}

bool BuildSoundDecoder::DecodeVoc(const std::uint8_t *data, std::size_t size,
                                  BuildSound &out, std::string *error)
{
    if (Detect(data, size) != Format::Voc) return Fail(error, "Not a Creative Voice file");

    const std::size_t headerSize = ReadU16LE(data + 20);
    if (headerSize < 26 || headerSize > size) return Fail(error, "VOC header size is invalid");

    BuildSound sound;
    bool formatKnown = false;
    // Parameters announced by an extended block (type 8) for the next sound block.
    bool extendedPending = false;
    std::uint32_t extendedRate = 0;
    std::uint32_t extendedChannels = 1;

    std::size_t offset = headerSize;
    bool done = false;
    while (!done && offset < size)
    {
        const std::uint8_t type = data[offset++];
        if (type == 0) break;
        if (offset + 3 > size) break;
        const std::size_t blockSize = ReadU24LE(data + offset);
        offset += 3;
        if (blockSize > size - offset) break;
        const std::uint8_t *block = data + offset;
        offset += blockSize;

        std::uint32_t rate = 0;
        std::uint32_t channels = 0;
        const std::uint8_t *pcm = nullptr;
        std::size_t pcmSize = 0;
        bool sixteenBit = false;

        switch (type)
        {
        case 1:
        {
            if (blockSize < 2) { done = true; break; }
            if (block[1] != 0) return Fail(error, "Compressed VOC data is not supported");
            if (extendedPending)
            {
                rate = extendedRate;
                channels = extendedChannels;
                extendedPending = false;
            } else
            {
                rate = 1000000u / (256u - block[0]);
                channels = 1;
            }
            pcm = block + 2;
            pcmSize = blockSize - 2;
            break;
        }
        case 2:
            if (!formatKnown) return Fail(error, "VOC continuation block precedes any sound block");
            rate = sound.sampleRate;
            channels = sound.channels;
            pcm = block;
            pcmSize = blockSize;
            break;
        case 3:
        {
            if (!formatKnown || blockSize < 3) break;
            const std::size_t frames = static_cast<std::size_t>(ReadU16LE(block)) + 1u;
            if (sound.FrameCount() + frames > MaximumSoundFrames) { done = true; break; }
            /**
             * @brief Handles insert for this part of NeoBuild.
             * @param channels The channels value used by this operation.
             * @return The insert value.
             */
            sound.samples.insert(sound.samples.end(), frames * sound.channels, 0);
            break;
        }
        case 8:
        {
            if (blockSize < 4) break;
            if (block[2] != 0) return Fail(error, "Compressed VOC data is not supported");
            extendedChannels = static_cast<std::uint32_t>(block[3]) + 1u;
            const std::uint32_t timeConstant = ReadU16LE(block);
            const std::uint32_t divisor = (65536u - timeConstant) * extendedChannels;
            extendedRate = divisor ? 256000000u / divisor : 0;
            extendedPending = extendedChannels == 1 || extendedChannels == 2;
            break;
        }
        case 9:
        {
            if (blockSize < 12) break;
            rate = ReadU32LE(block);
            const std::uint8_t bits = block[4];
            channels = block[5];
            const std::uint16_t codec = ReadU16LE(block + 6);
            if ((codec != 0 && codec != 4) || (bits != 8 && bits != 16))
                return Fail(error, "Unsupported VOC sample format");
            sixteenBit = bits == 16;
            pcm = block + 12;
            pcmSize = blockSize - 12;
            break;
        }
        default:
            break;
        }

        if (!pcm) continue;
        if (rate == 0 || rate > MaximumSampleRate || (channels != 1 && channels != 2))
            return Fail(error, "VOC block has an invalid format");
        if (!formatKnown)
        {
            sound.sampleRate = rate;
            sound.channels = channels;
            formatKnown = true;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
        } else if (rate != sound.sampleRate || channels != sound.channels)
        {
            // Mixed formats inside one file are not resampled; keep what was decoded.
            break;
        }

        const std::size_t bytesPerSample = sixteenBit ? 2 : 1;
        std::size_t samples = pcmSize / bytesPerSample;
        samples -= samples % channels;
        if (sound.samples.size() + samples > MaximumSoundFrames) break;
        const std::size_t first = sound.samples.size();
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param samples The samples value used by this operation.
         * @return The resize value.
         */
        sound.samples.resize(first + samples);
        for (std::size_t i = 0; i < samples; ++i)
        {
            sound.samples[first + i] = sixteenBit ? ReadSigned16(pcm + i * 2)
                                                  /**
                                                   * @brief Handles from unsigned8 for this part of NeoBuild.
                                                   * @param pcm The pcm value used by this operation.
                                                   * @return The from unsigned8 value.
                                                   */
                                                  : FromUnsigned8(pcm[i]);
        }
    }

    if (!formatKnown || sound.samples.empty()) return Fail(error, "VOC file contains no sound data");
    out = std::move(sound);
    return true;
}

bool BuildSoundDecoder::Decode(const std::uint8_t *data, std::size_t size,
                               BuildSound &out, std::string *error)
{
    switch (Detect(data, size))
    {
    /**
     * @brief Handles decode wav for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param out The out value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The decode wav value.
     */
    case Format::Wav: return DecodeWav(data, size, out, error);
    /**
     * @brief Handles decode voc for this part of NeoBuild.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param out The out value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The decode voc value.
     */
    case Format::Voc: return DecodeVoc(data, size, out, error);
    /**
     * @brief Handles fail for this part of NeoBuild.
     * @param error Receives a readable explanation if the operation fails.
     * @return The fail value.
     */
    default: return Fail(error, "Unrecognized sound format");
    }
}

bool BuildSoundDecoder::FromRaw8(const std::uint8_t *data, std::size_t size,
                                 std::uint32_t sampleRate, BuildSound &out)
{
    if (!data || size == 0 || sampleRate == 0 || sampleRate > MaximumSampleRate) return false;
    BuildSound sound;
    sound.channels = 1;
    sound.sampleRate = sampleRate;
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @param size The size value used by this operation.
     * @return The resize value.
     */
    sound.samples.resize(size);
    for (std::size_t i = 0; i < size; ++i) sound.samples[i] = FromUnsigned8(data[i]);
    out = std::move(sound);
    return true;
}
