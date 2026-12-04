/**
 * @file BuildDemoSystem.cpp
 * @brief Records and plays back game input demos.
 */
#include "BuildDemoSystem.h"

#include <Resources/BuildFileSystem.h>
#include <Resources/BuildLzwCompression.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr std::size_t PlayerNameBytes = 16u * 32u;
constexpr std::size_t BoardNameBytes = 128u;
constexpr std::size_t HeaderSizeWithoutAimMode = 674u;
constexpr std::size_t SinglePlayerHeaderSize = HeaderSizeWithoutAimMode + 1u;
constexpr std::uint16_t MaximumEncodedBlockSize =
    static_cast<std::uint16_t>(BuildLzwCompression::MaximumEncodedBlockSize);

/**
 * @brief Handles write u8 for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void WriteU8(std::vector<std::uint8_t> &bytes, std::uint8_t value)
{
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param value Value to set or check.
     * @return The push_back value.
     */
    bytes.push_back(value);
}

/**
 * @brief Handles write u16 for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void WriteU16(std::vector<std::uint8_t> &bytes, std::uint16_t value)
{
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, static_cast<std::uint8_t>(value & 0xffu));
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

/**
 * @brief Handles write u32 for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void WriteU32(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    for (unsigned int shift = 0; shift < 32; shift += 8)
        /**
         * @brief Handles write u8 for this part of NeoBuild.
         * @param bytes The bytes value used by this operation.
         * @return The write u8 value.
         */
        WriteU8(bytes, static_cast<std::uint8_t>((value >> shift) & 0xffu));
}

/**
 * @brief Handles read u16 for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @return The read u16 value.
 */
std::uint16_t ReadU16(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint16_t>(bytes[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[1]) << 8);
}

/**
 * @brief Handles read u32 for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @return The read u32 value.
 */
std::uint32_t ReadU32(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
}

/**
 * @brief Handles read i8 for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The read i8 value.
 */
std::int8_t ReadI8(std::uint8_t value) noexcept
{
    const int signedValue = value <= 127u ? static_cast<int>(value) :
        static_cast<int>(value) - 256;
    return static_cast<std::int8_t>(signedValue);
}

/**
 * @brief Handles read i16 for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The read i16 value.
 */
std::int16_t ReadI16(std::uint16_t value) noexcept
{
    const int signedValue = value <= 32767u ? static_cast<int>(value) :
        static_cast<int>(value) - 65536;
    return static_cast<std::int16_t>(signedValue);
}

/**
 * @brief Handles read i32 for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The read i32 value.
 */
std::int32_t ReadI32(std::uint32_t value) noexcept
{
    const std::int64_t signedValue = value <= 0x7fffffffu
        ? static_cast<std::int64_t>(value)
        : static_cast<std::int64_t>(value) - 0x100000000ll;
    return static_cast<std::int32_t>(signedValue);
}

/**
 * @brief Handles write fixed text for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 * @param capacity The capacity value used by this operation.
 */
void WriteFixedText(std::vector<std::uint8_t> &bytes,
                    const std::string &value, std::size_t capacity)
{
    for (std::size_t index = 0; index < capacity; ++index)
    {
        const char character = index < value.size() ? value[index] : '\0';
        /**
         * @brief Handles write u8 for this part of NeoBuild.
         * @param bytes The bytes value used by this operation.
         * @return The write u8 value.
         */
        WriteU8(bytes, static_cast<std::uint8_t>(character));
    }
}

/**
 * @brief Handles read fixed text for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param size The size value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
bool ReadFixedText(const std::uint8_t *bytes, std::size_t size, std::string &value)
{
    const auto terminator = std::find(bytes, bytes + size, 0u);
    if (terminator == bytes + size) return false;
    /**
     * @brief Handles assign for this part of NeoBuild.
     * @return The assign value.
     */
    value.assign(reinterpret_cast<const char *>(bytes),
                 static_cast<std::size_t>(terminator - bytes));
    return true;
}

/**
 * @brief Checks whether safe name is true.
 * @param value Value to set or check.
 * @param maximumSize The maximum size value used by this operation.
 * @return true when the condition is met; otherwise false.
 */
bool IsSafeName(const std::string &value, std::size_t maximumSize)
{
    if (value.size() > maximumSize) return false;
    if (!value.empty() && (value.front() == '/' || value.front() == '\\')) return false;
    for (std::size_t index = 0; index < value.size(); ++index)
    {
        const unsigned char character = static_cast<unsigned char>(value[index]);
        if (character < 32u || character > 126u || character == ':' || character == '\\')
            return false;
        if (character == '.' && index + 1 < value.size() && value[index + 1] == '.' &&
            (index == 0 || value[index - 1] == '/' ||
             (index + 2 == value.size()) || value[index + 2] == '/'))
            return false;
    }
    return true;
}

/**
 * @brief Handles write header for this part of NeoBuild.
 * @param header The header value used by this operation.
 * @param frameCount The frame count value used by this operation.
 * @param bytes The bytes value used by this operation.
 */
void WriteHeader(const BuildDmoHeader &header, std::uint32_t frameCount,
                 std::vector<std::uint8_t> &bytes)
{
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param SinglePlayerHeaderSize The single player header size value used by this operation.
     * @return The reserve value.
     */
    bytes.reserve(SinglePlayerHeaderSize);
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param frameCount The frame count value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, frameCount);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param version The version value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.version);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param volumeNumber The volume number value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.volumeNumber);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param levelNumber The level number value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.levelNumber);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param playerSkill The player skill value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.playerSkill);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param cooperative The cooperative value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.cooperative);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param friendlyFire The friendly fire value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.friendlyFire);
    /**
     * @brief Handles write u16 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param playerCount The player count value used by this operation.
     * @return The write u16 value.
     */
    WriteU16(bytes, header.playerCount);
    /**
     * @brief Handles write u16 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param monstersOff The monsters off value used by this operation.
     * @return The write u16 value.
     */
    WriteU16(bytes, header.monstersOff);
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnMonsters));
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnItems));
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnInventory));
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, static_cast<std::uint32_t>(header.playerAi));
    /**
     * @brief Handles insert for this part of NeoBuild.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), header.playerNames.begin(), header.playerNames.end());
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, static_cast<std::uint32_t>(header.autoRun));
    /**
     * @brief Handles write fixed text for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param boardName The board name value used by this operation.
     * @param BoardNameBytes The board name bytes value used by this operation.
     * @return The write fixed text value.
     */
    WriteFixedText(bytes, header.boardName, BoardNameBytes);
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param aimMode The aim mode value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, header.aimMode);
}

/**
 * @brief Handles read header for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @param frameCount The frame count value used by this operation.
 * @param header The header value used by this operation.
 * @param error Receives a readable explanation if the operation fails.
 * @return true when the operation succeeds; otherwise false.
 */
bool ReadHeader(const std::vector<std::uint8_t> &bytes, std::uint32_t &frameCount,
                BuildDmoHeader &header, std::string *error)
{
    if (bytes.size() < SinglePlayerHeaderSize)
    {
        if (error) *error = "DMO file is shorter than the Atomic v1.5 single-player header";
        return false;
    }

    frameCount = ReadU32(bytes.data());
    const std::uint8_t version = bytes[4];
    if (version != BuildDemoSystem::AtomicVersion &&
        version != BuildDemoSystem::SharewareVersion)
    {
        if (error)
            *error = "unsupported DMO version " + std::to_string(version) +
                "; supported versions are Shareware 27 and Atomic/registered 116";
        return false;
    }

    header.version = version;
    header.volumeNumber = bytes[5];
    header.levelNumber = bytes[6];
    header.playerSkill = bytes[7];
    header.cooperative = bytes[8];
    header.friendlyFire = bytes[9];
    header.playerCount = ReadU16(bytes.data() + 10);
    header.monstersOff = ReadU16(bytes.data() + 12);
    header.respawnMonsters = ReadI32(ReadU32(bytes.data() + 14));
    header.respawnItems = ReadI32(ReadU32(bytes.data() + 18));
    header.respawnInventory = ReadI32(ReadU32(bytes.data() + 22));
    header.playerAi = ReadI32(ReadU32(bytes.data() + 26));
    std::copy_n(reinterpret_cast<const char *>(bytes.data() + 30),
                /**
                 * @brief Handles begin for this part of NeoBuild.
                 * @return The begin value.
                 */
                PlayerNameBytes, header.playerNames.begin());
    header.autoRun = ReadI32(ReadU32(bytes.data() + 542));
    if (!ReadFixedText(bytes.data() + 546, BoardNameBytes, header.boardName))
    {
        if (error) *error = "DMO board filename is not NUL terminated";
        return false;
    }
    header.aimMode = bytes[674];

    if (!BuildDemoSystem::ValidateHeader(header, error)) return false;
    if (frameCount > BuildDemoSystem::MaximumFrames)
    {
        if (error) *error = "DMO frame count exceeds the supported limit";
        return false;
    }
    return true;
}

/**
 * @brief Handles extract encoded batch for this part of NeoBuild.
 * @param source Source data used by this operation.
 * @param cursor The cursor value used by this operation.
 * @param expectedOutputBytes The expected output bytes value used by this operation.
 * @param encoded The encoded value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ExtractEncodedBatch(const std::vector<std::uint8_t> &source,
                         std::size_t &cursor, std::size_t expectedOutputBytes,
                         std::vector<std::uint8_t> &encoded)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    encoded.clear();
    std::size_t decodedBytes = 0;
    while (decodedBytes < expectedOutputBytes)
    {
        if (cursor > source.size() || source.size() - cursor < 2) return false;
        const std::size_t encodedSize = ReadU16(source.data() + cursor);
        if (encodedSize < 4 || encodedSize > MaximumEncodedBlockSize ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            encodedSize > source.size() - cursor - 2)
            return false;

        const std::uint8_t *block = source.data() + cursor + 2;
        const std::size_t decodedBlockSize = ReadU16(block);
        if (decodedBlockSize == 0 ||
            decodedBlockSize > BuildLzwCompression::BlockSize ||
            decodedBlockSize % BuildDemoSystem::RecordSize != 0 ||
            decodedBlockSize > expectedOutputBytes - decodedBytes)
            return false;

        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        encoded.insert(encoded.end(), source.begin() + static_cast<std::ptrdiff_t>(cursor),
                       /**
                        * @brief Handles begin for this part of NeoBuild.
                        * @return The begin value.
                        */
                       source.begin() + static_cast<std::ptrdiff_t>(cursor + encodedSize + 2));
        cursor += encodedSize + 2;
        decodedBytes += decodedBlockSize;
    }
    return decodedBytes == expectedOutputBytes;
}
}

bool BuildDemoSystem::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports) || !imports.fileSystem) return false;
    /**
     * @brief Handles stop for this part of NeoBuild.
     * @return The stop value.
     */
    Stop();
    return true;
}

void BuildDemoSystem::Shutdown() noexcept
{
    /**
     * @brief Handles stop for this part of NeoBuild.
     * @return The stop value.
     */
    Stop();
    BuildModule::Shutdown();
}

bool BuildDemoSystem::ValidateHeader(const BuildDmoHeader &header,
                                     std::string *error)
{
    const auto fail = [error](const char *message)
    {
        if (error) *error = message;
        return false;
    };
    if ((header.version != AtomicVersion && header.version != SharewareVersion) ||
        header.volumeNumber > 3 || header.levelNumber > 10 || header.playerSkill > 3)
        return fail("DMO version, episode, level or skill is outside the supported game ranges");
    if (header.playerCount != 1)
        return fail("only single-player DMO streams are supported");
    if (header.friendlyFire > 1 || header.monstersOff > 1)
        return fail("DMO boolean header fields are invalid");
    if (!IsSafeName(header.boardName, BoardNameBytes - 1))
        return fail("DMO board filename contains invalid characters or is too long");
    return true;
}

bool BuildDemoSystem::MakeHeaderForMap(const std::string &mapName,
                                      std::uint8_t skill,
                                      BuildDmoHeader &header)
{
    header = {};
    header.playerSkill = skill;
    if (skill > 3 || mapName.empty() || mapName.size() >= BoardNameBytes)
        return false;

    std::string normalized = mapName;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
        [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
    if ((normalized.size() == 8 || normalized.size() == 9) &&
        normalized[0] == 'E' &&
        std::isdigit(static_cast<unsigned char>(normalized[1])) &&
        normalized[2] == 'L' && normalized.substr(normalized.size() - 4) == ".MAP")
    {
        const std::string levelText = normalized.substr(3, normalized.size() - 7);
        if (levelText.empty() || levelText.size() > 2 ||
            /**
             * @brief Handles all_of for this part of NeoBuild.
             * @return The all_of value.
             */
            !std::all_of(levelText.begin(), levelText.end(), [](unsigned char character)
            {
                return std::isdigit(character) != 0;
            }))
            return false;
        const unsigned int volume = static_cast<unsigned int>(normalized[1] - '1');
        const unsigned int level = static_cast<unsigned int>(std::stoi(levelText) - 1);
        if (volume > 3 || level > 10) return false;
        header.volumeNumber = static_cast<std::uint8_t>(volume);
        header.levelNumber = static_cast<std::uint8_t>(level);
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        header.boardName.clear();
        return true;
    }

    if (!IsSafeName(mapName, BoardNameBytes - 1)) return false;
    header.boardName = mapName;
    return true;
}

bool BuildDemoSystem::BeginRecording(const BuildDmoHeader &header,
                                     std::string *error)
{
    if (!imports_ || !imports_->fileSystem || mode_ != Mode::Idle)
    {
        if (error) *error = "DMO service is unavailable or already active";
        return false;
    }
    if (!ValidateHeader(header, error)) return false;
    header_ = header;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    frames_.clear();
    playbackPosition_ = 0;
    recordingTickTime_ = 0.0;
    playbackTickTime_ = 0.0;
    pendingAngle_ = pendingHorizon_ = pendingForward_ = pendingSideways_ = 0.0;
    pendingBits_ = 0;
    mode_ = Mode::Recording;
    if (error) error->clear();
    return true;
}

bool BuildDemoSystem::RecordFrame(const BuildDmoInput &input)
{
    if (mode_ != Mode::Recording || frames_.size() >= MaximumFrames) return false;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param input Input event or data to process.
     * @return The push_back value.
     */
    frames_.push_back(input);
    return true;
}

void BuildDemoSystem::WriteInput(const BuildDmoInput &input,
                                 std::vector<std::uint8_t> &bytes)
{
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, static_cast<std::uint8_t>(input.angle));
    /**
     * @brief Handles write u8 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u8 value.
     */
    WriteU8(bytes, static_cast<std::uint8_t>(input.horizon));
    /**
     * @brief Handles write u16 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u16 value.
     */
    WriteU16(bytes, static_cast<std::uint16_t>(input.forward));
    /**
     * @brief Handles write u16 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u16 value.
     */
    WriteU16(bytes, static_cast<std::uint16_t>(input.sideways));
    /**
     * @brief Handles write u16 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @return The write u16 value.
     */
    WriteU16(bytes, 0);
    /**
     * @brief Handles write u32 for this part of NeoBuild.
     * @param bytes The bytes value used by this operation.
     * @param bits The bits value used by this operation.
     * @return The write u32 value.
     */
    WriteU32(bytes, input.bits);
}

bool BuildDemoSystem::ReadInput(const std::uint8_t *bytes, std::size_t size,
                                BuildDmoInput &input) noexcept
{
    if (!bytes || size < RecordSize) return false;
    input.angle = ReadI8(bytes[0]);
    input.horizon = ReadI8(bytes[1]);
    input.forward = ReadI16(ReadU16(bytes + 2));
    input.sideways = ReadI16(ReadU16(bytes + 4));
    input.bits = ReadU32(bytes + 8);
    return true;
}

bool BuildDemoSystem::RecordTimeStep(double deltaSeconds,
                                                const BuildDmoInput &sample)
{
    if (mode_ != Mode::Recording || !std::isfinite(deltaSeconds) ||
        deltaSeconds <= 0.0 || frames_.size() >= MaximumFrames)
        return false;

    constexpr double TicDuration = 1.0 / 26.0;
    double remaining = std::min(deltaSeconds, 0.5);
    while (remaining > 0.0)
    {
        const double portion = std::min(remaining, TicDuration - recordingTickTime_);
        pendingAngle_ += static_cast<double>(sample.angle) * portion;
        pendingHorizon_ += static_cast<double>(sample.horizon) * portion;
        pendingForward_ += static_cast<double>(sample.forward) * portion;
        pendingSideways_ += static_cast<double>(sample.sideways) * portion;
        pendingBits_ |= sample.bits;
        recordingTickTime_ += portion;
        remaining -= portion;

        if (recordingTickTime_ + 1.0e-9 >= TicDuration)
        {
            BuildDmoInput frame;
            frame.angle = static_cast<std::int8_t>(std::clamp(
                static_cast<int>(std::lround(pendingAngle_ / TicDuration)), -128, 127));
            frame.horizon = static_cast<std::int8_t>(std::clamp(
                static_cast<int>(std::lround(pendingHorizon_ / TicDuration)), -128, 127));
            frame.forward = static_cast<std::int16_t>(std::clamp(
                static_cast<int>(std::lround(pendingForward_ / TicDuration)),
                static_cast<int>(std::numeric_limits<std::int16_t>::min()),
                static_cast<int>(std::numeric_limits<std::int16_t>::max())));
            frame.sideways = static_cast<std::int16_t>(std::clamp(
                static_cast<int>(std::lround(pendingSideways_ / TicDuration)),
                static_cast<int>(std::numeric_limits<std::int16_t>::min()),
                static_cast<int>(std::numeric_limits<std::int16_t>::max())));
            frame.bits = pendingBits_;
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param frame Animation frame to read or draw.
             * @return The push_back value.
             */
            frames_.push_back(frame);
            recordingTickTime_ = 0.0;
            pendingAngle_ = pendingHorizon_ = pendingForward_ = pendingSideways_ = 0.0;
            pendingBits_ = 0;
            if (frames_.size() >= MaximumFrames) return false;
        }
    }
    return true;
}

bool BuildDemoSystem::AdvancePlaybackTime(double deltaSeconds,
                                         BuildDmoInput &input) noexcept
{
    if (mode_ != Mode::Playback || playbackPosition_ >= frames_.size() ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The isfinite value.
         */
        !std::isfinite(deltaSeconds) || deltaSeconds < 0.0)
        return false;

    constexpr double TicDuration = 1.0 / 26.0;
    input = frames_[playbackPosition_];
    playbackTickTime_ += std::min(deltaSeconds, 0.5);
    while (playbackTickTime_ + 1.0e-9 >= TicDuration)
    {
        playbackTickTime_ = std::max(0.0, playbackTickTime_ - TicDuration);
        ++playbackPosition_;
        if (playbackPosition_ >= frames_.size())
        {
            playbackTickTime_ = 0.0;
            mode_ = Mode::Idle;
            break;
        }
    }
    return true;
}

bool BuildDemoSystem::EndRecording(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->fileSystem || mode_ != Mode::Recording ||
        /**
         * @brief Handles empty for this part of NeoBuild.
         * @return The empty value.
         */
        path.empty() || frames_.empty())
    {
        if (error) *error = "DMO recording is not active, empty or has an invalid path";
        return false;
    }

    std::vector<std::uint8_t> bytes;
    /**
     * @brief Handles write header for this part of NeoBuild.
     * @param header_ The header_ value used by this operation.
     * @param bytes The bytes value used by this operation.
     * @return The write header value.
     */
    WriteHeader(header_, static_cast<std::uint32_t>(frames_.size()), bytes);
    BuildLzwCompression compression;
    for (std::size_t firstFrame = 0; firstFrame < frames_.size();)
    {
        const std::size_t batchCount = std::min(RecordsPerBatch, frames_.size() - firstFrame);
        std::vector<std::uint8_t> records;
        /**
         * @brief Handles reserve for this part of NeoBuild.
         * @param RecordSize The record size value used by this operation.
         * @return The reserve value.
         */
        records.reserve(batchCount * RecordSize);
        for (std::size_t index = 0; index < batchCount; ++index)
            /**
             * @brief Handles write input for this part of NeoBuild.
             * @param frames_ The frames_ value used by this operation.
             * @param records The records value used by this operation.
             * @return The write input value.
             */
            WriteInput(frames_[firstFrame + index], records);

        std::vector<std::uint8_t> encoded;
        if (!compression.CompressRecords(records, RecordSize, batchCount, encoded))
        {
            if (error) *error = "engine could not compress the Atomic DMO input batch";
            return false;
        }
        if (encoded.size() > MaximumFileSize - bytes.size())
        {
            if (error) *error = "DMO file exceeds the 64 MiB limit";
            return false;
        }
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        bytes.insert(bytes.end(), encoded.begin(), encoded.end());
        firstFrame += batchCount;
    }

    if (bytes.size() > MaximumFileSize ||
        /**
         * @brief Handles write file for this part of NeoBuild.
         * @param path File path used by this operation.
         * @param bytes The bytes value used by this operation.
         * @return The write file value.
         */
        !imports_->fileSystem->WriteFile(path, bytes))
    {
        if (error) *error = "engine could not write the DMO file";
        return false;
    }

    /**
     * @brief Handles stop for this part of NeoBuild.
     * @return The stop value.
     */
    Stop();
    if (error) error->clear();
    return true;
}

bool BuildDemoSystem::BeginPlayback(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->fileSystem || mode_ != Mode::Idle || path.empty())
    {
        if (error) *error = "DMO path or file service is unavailable";
        return false;
    }

    std::vector<std::uint8_t> bytes;
    if (!imports_->fileSystem->ReadFile(path, bytes) ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        bytes.size() < SinglePlayerHeaderSize || bytes.size() > MaximumFileSize)
    {
        if (error) *error = "DMO file could not be read or has an invalid size";
        return false;
    }

    std::uint32_t frameCount = 0;
    BuildDmoHeader parsedHeader;
    if (!ReadHeader(bytes, frameCount, parsedHeader, error)) return false;
    if (frameCount == 0)
    {
        if (error) *error = "DMO file contains no recorded tics";
        return false;
    }

    std::vector<BuildDmoInput> loadedFrames;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param frameCount The frame count value used by this operation.
     * @return The reserve value.
     */
    loadedFrames.reserve(frameCount);
    BuildLzwCompression compression;
    std::size_t cursor = SinglePlayerHeaderSize;
    for (std::size_t firstFrame = 0; firstFrame < frameCount;)
    {
        const std::size_t batchCount = std::min(RecordsPerBatch, frameCount - firstFrame);
        const std::size_t batchBytes = batchCount * RecordSize;
        std::vector<std::uint8_t> encoded;
        if (!ExtractEncodedBatch(bytes, cursor, batchBytes, encoded))
        {
            if (error) *error = "DMO input block framing is invalid or truncated";
            return false;
        }

        std::vector<std::uint8_t> records;
        if (!compression.DecompressRecords(encoded, RecordSize, batchCount, records) ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            records.size() != batchBytes)
        {
            if (error) *error = "DMO input block decompression failed";
            return false;
        }

        for (std::size_t index = 0; index < batchCount; ++index)
        {
            BuildDmoInput input;
            if (!ReadInput(records.data() + index * RecordSize, RecordSize, input))
            {
                if (error) *error = "DMO input record is truncated";
                return false;
            }
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param input Input event or data to process.
             * @return The push_back value.
             */
            loadedFrames.push_back(input);
        }
        firstFrame += batchCount;
    }
    if (cursor != bytes.size())
    {
        if (error) *error = "DMO file contains trailing data after the final input record";
        return false;
    }

    header_ = std::move(parsedHeader);
    frames_ = std::move(loadedFrames);
    playbackPosition_ = 0;
    recordingTickTime_ = 0.0;
    playbackTickTime_ = 0.0;
    mode_ = Mode::Playback;
    if (error) error->clear();
    return true;
}

bool BuildDemoSystem::ConsumeFrame(BuildDmoInput &input) noexcept
{
    if (mode_ != Mode::Playback || playbackPosition_ >= frames_.size()) return false;
    input = frames_[playbackPosition_++];
    if (playbackPosition_ >= frames_.size())
        mode_ = Mode::Idle;
    return true;
}

void BuildDemoSystem::Stop() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    frames_.clear();
    playbackPosition_ = 0;
    recordingTickTime_ = 0.0;
    playbackTickTime_ = 0.0;
    pendingAngle_ = pendingHorizon_ = pendingForward_ = pendingSideways_ = 0.0;
    pendingBits_ = 0;
    mode_ = Mode::Idle;
    header_ = {};
}

BuildDemoSystem::Mode BuildDemoSystem::GetMode() const noexcept
{
    return mode_;
}

/**
 * @brief Returns the current header.
 * @return The get header value.
 */
const BuildDmoHeader &BuildDemoSystem::GetHeader() const noexcept
{
    return header_;
}

std::size_t BuildDemoSystem::GetFrameCount() const noexcept
{
    return frames_.size();
}

std::size_t BuildDemoSystem::GetPlaybackPosition() const noexcept
{
    return playbackPosition_;
}

std::string BuildDemoSystem::GetStartingMap() const
{
    if (!header_.boardName.empty()) return header_.boardName;
    return "E" + std::to_string(static_cast<unsigned int>(header_.volumeNumber) + 1u) +
        "L" + std::to_string(static_cast<unsigned int>(header_.levelNumber) + 1u) + ".MAP";
}
