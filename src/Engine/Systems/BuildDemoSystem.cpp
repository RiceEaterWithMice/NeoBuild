#include "BuildDemoSystem.h"

#include <Resources/BuildFileSystem.h>
#include <Resources/BuildLzwCompression.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace
{
constexpr std::size_t PlayerNameBytes = 16u * 32u;
constexpr std::size_t BoardNameBytes = 128u;
constexpr std::size_t HeaderSizeWithoutAimMode = 674u;
constexpr std::size_t SinglePlayerHeaderSize = HeaderSizeWithoutAimMode + 1u;
constexpr std::size_t LegacyHeaderSize = 9u;
constexpr std::uint16_t MaximumEncodedBlockSize =
    static_cast<std::uint16_t>(BuildLzwCompression::MaximumEncodedBlockSize);

void WriteU8(std::vector<std::uint8_t> &bytes, std::uint8_t value)
{
    bytes.push_back(value);
}

void WriteU16(std::vector<std::uint8_t> &bytes, std::uint16_t value)
{
    WriteU8(bytes, static_cast<std::uint8_t>(value & 0xffu));
    WriteU8(bytes, static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

void WriteU32(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    for (unsigned int shift = 0; shift < 32; shift += 8)
        WriteU8(bytes, static_cast<std::uint8_t>((value >> shift) & 0xffu));
}

std::uint16_t ReadU16(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint16_t>(bytes[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[1]) << 8);
}

std::uint32_t ReadU32(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
}

std::int8_t ReadI8(std::uint8_t value) noexcept
{
    const int signedValue = value <= 127u ? static_cast<int>(value) :
        static_cast<int>(value) - 256;
    return static_cast<std::int8_t>(signedValue);
}

std::int16_t ReadI16(std::uint16_t value) noexcept
{
    const int signedValue = value <= 32767u ? static_cast<int>(value) :
        static_cast<int>(value) - 65536;
    return static_cast<std::int16_t>(signedValue);
}

std::int32_t ReadI32(std::uint32_t value) noexcept
{
    const std::int64_t signedValue = value <= 0x7fffffffu
        ? static_cast<std::int64_t>(value)
        : static_cast<std::int64_t>(value) - 0x100000000ll;
    return static_cast<std::int32_t>(signedValue);
}

void WriteFixedText(std::vector<std::uint8_t> &bytes,
                    const std::string &value, std::size_t capacity)
{
    for (std::size_t index = 0; index < capacity; ++index)
    {
        const char character = index < value.size() ? value[index] : '\0';
        WriteU8(bytes, static_cast<std::uint8_t>(character));
    }
}

bool ReadFixedText(const std::uint8_t *bytes, std::size_t size, std::string &value)
{
    const auto terminator = std::find(bytes, bytes + size, 0u);
    if (terminator == bytes + size) return false;
    value.assign(reinterpret_cast<const char *>(bytes),
                 static_cast<std::size_t>(terminator - bytes));
    return true;
}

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

void WriteHeader(const BuildDmoHeader &header, std::uint32_t frameCount,
                 std::vector<std::uint8_t> &bytes)
{
    bytes.reserve(SinglePlayerHeaderSize);
    WriteU32(bytes, frameCount);
    WriteU8(bytes, header.version);
    WriteU8(bytes, header.volumeNumber);
    WriteU8(bytes, header.levelNumber);
    WriteU8(bytes, header.playerSkill);
    WriteU8(bytes, header.cooperative);
    WriteU8(bytes, header.friendlyFire);
    WriteU16(bytes, header.playerCount);
    WriteU16(bytes, header.monstersOff);
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnMonsters));
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnItems));
    WriteU32(bytes, static_cast<std::uint32_t>(header.respawnInventory));
    WriteU32(bytes, static_cast<std::uint32_t>(header.playerAi));
    bytes.insert(bytes.end(), header.playerNames.begin(), header.playerNames.end());
    WriteU32(bytes, static_cast<std::uint32_t>(header.autoRun));
    WriteFixedText(bytes, header.boardName, BoardNameBytes);
    WriteU8(bytes, header.aimMode);
}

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
    if (!BuildDemoSystem::IsSupportedVersion(version))
    {
        if (error)
            *error = "unsupported DMO version " + std::to_string(version) +
                "; supported versions are Shareware 27/28 and Atomic/registered 116/117";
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

// The 1.0/1.1 header is tic count, episode, level, skill and a 16-bit player
// count. Byte 4 is the episode index there, so it cannot collide with the
// version bytes (27, 28, 116 and 117) of the later layouts.
bool IsLegacyLayout(const std::vector<std::uint8_t> &bytes)
{
    return bytes.size() >= LegacyHeaderSize &&
        bytes[4] <= 3u;
}

bool ReadLegacyHeader(const std::vector<std::uint8_t> &bytes, std::uint32_t &frameCount,
                      BuildDmoHeader &header, std::string *error)
{
    frameCount = ReadU32(bytes.data());
    header = {};
    header.version = BuildDemoSystem::LegacyVersion;
    header.volumeNumber = bytes[4];
    header.levelNumber = bytes[5];
    header.playerSkill = bytes[6];
    header.playerCount = ReadU16(bytes.data() + 7);
    if (!BuildDemoSystem::ValidateHeader(header, error)) return false;
    if (frameCount > BuildDemoSystem::MaximumFrames)
    {
        if (error) *error = "DMO frame count exceeds the supported limit";
        return false;
    }
    return true;
}

bool ReadLegacyFrames(const std::vector<std::uint8_t> &bytes, std::uint32_t frameCount,
                      std::vector<BuildDmoInput> &frames, std::string *error)
{
    const std::vector<std::uint8_t> body(
        bytes.begin() + static_cast<std::ptrdiff_t>(LegacyHeaderSize), bytes.end());
    std::vector<std::uint8_t> records;
    BuildLzwCompression compression;
    if (!compression.DecompressRecords(body, BuildDemoSystem::LegacyRecordSize, frameCount,
                                       records, BuildLzwCompression::Format::Early))
    {
        if (error) *error = "legacy DMO input blocks are truncated, malformed or do not match the tic count";
        return false;
    }

    frames.clear();
    frames.reserve(frameCount);
    for (std::size_t index = 0; index < frameCount; ++index)
    {
        const std::uint8_t *record = records.data() + index * BuildDemoSystem::LegacyRecordSize;
        BuildDmoInput input;
        input.angle = ReadI8(record[0]);
        input.horizon = ReadI8(record[1]);
        input.forward = ReadI16(ReadU16(record + 2));
        input.sideways = ReadI16(ReadU16(record + 4));
        input.bits = ReadU32(record + 6);
        frames.push_back(input);
    }
    return true;
}

bool ExtractEncodedBatch(const std::vector<std::uint8_t> &source,
                         std::size_t &cursor, std::size_t expectedOutputBytes,
                         std::vector<std::uint8_t> &encoded)
{
    encoded.clear();
    std::size_t decodedBytes = 0;
    while (decodedBytes < expectedOutputBytes)
    {
        if (cursor > source.size() || source.size() - cursor < 2) return false;
        const std::size_t encodedSize = ReadU16(source.data() + cursor);
        if (encodedSize < 4 || encodedSize > MaximumEncodedBlockSize ||
            encodedSize > source.size() - cursor - 2)
            return false;

        const std::uint8_t *block = source.data() + cursor + 2;
        const std::size_t decodedBlockSize = ReadU16(block);
        if (decodedBlockSize == 0 ||
            decodedBlockSize > BuildLzwCompression::BlockSize ||
            decodedBlockSize % BuildDemoSystem::RecordSize != 0 ||
            decodedBlockSize > expectedOutputBytes - decodedBytes)
            return false;

        encoded.insert(encoded.end(), source.begin() + static_cast<std::ptrdiff_t>(cursor),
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
    Stop();
    return true;
}

void BuildDemoSystem::Shutdown() noexcept
{
    Stop();
    BuildModule::Shutdown();
}

bool BuildDemoSystem::IsSupportedVersion(std::uint8_t version) noexcept
{
    return version == SharewareVersion || version == AtomicVersion ||
        version == EarlierSharewareVersion || version == EarlierAtomicVersion;
}

bool BuildDemoSystem::ValidateHeader(const BuildDmoHeader &header,
                                     std::string *error)
{
    const auto fail = [error](const char *message)
    {
        if (error) *error = message;
        return false;
    };
    if ((!IsSupportedVersion(header.version) && header.version != LegacyVersion) ||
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
    if (header.version == LegacyVersion)
    {
        if (error) *error = "the 1.0/1.1 DMO layout is playback only";
        return false;
    }
    header_ = header;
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
    frames_.push_back(input);
    return true;
}

void BuildDemoSystem::WriteInput(const BuildDmoInput &input,
                                 std::vector<std::uint8_t> &bytes)
{
    WriteU8(bytes, static_cast<std::uint8_t>(input.angle));
    WriteU8(bytes, static_cast<std::uint8_t>(input.horizon));
    WriteU16(bytes, static_cast<std::uint16_t>(input.forward));
    WriteU16(bytes, static_cast<std::uint16_t>(input.sideways));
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
    input.bits = ReadU32(bytes + 6);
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
        !std::isfinite(deltaSeconds) || deltaSeconds < 0.0)
        return false;

    const double TicDuration = 1.0 / GetTicsPerSecond();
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

double BuildDemoSystem::GetTicsPerSecond() const noexcept
{
    // The 1.0/1.1 layout is read at 30 tics per second: the consulted v1.5
    // source derives its input rate as TICRATE (120) / TICSPERFRAME (4). That
    // constant has not been confirmed for the 1.0/1.1 files themselves.
    return header_.version == LegacyVersion ? 30.0 : 26.0;
}

bool BuildDemoSystem::TakePlaybackTics(double deltaSeconds, std::vector<BuildDmoInput> &tics)
{
    tics.clear();
    if (mode_ != Mode::Playback || !std::isfinite(deltaSeconds) || deltaSeconds < 0.0)
        return false;

    const double ticDuration = 1.0 / GetTicsPerSecond();
    playbackTickTime_ += std::min(deltaSeconds, 0.5);
    while (playbackPosition_ < frames_.size() && playbackTickTime_ + 1.0e-9 >= ticDuration)
    {
        playbackTickTime_ = std::max(0.0, playbackTickTime_ - ticDuration);
        tics.push_back(frames_[playbackPosition_++]);
    }
    if (playbackPosition_ >= frames_.size())
    {
        playbackTickTime_ = 0.0;
        mode_ = Mode::Idle;
    }
    return true;
}

bool BuildDemoSystem::EndRecording(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->fileSystem || mode_ != Mode::Recording ||
        path.empty() || frames_.empty())
    {
        if (error) *error = "DMO recording is not active, empty or has an invalid path";
        return false;
    }

    std::vector<std::uint8_t> bytes;
    WriteHeader(header_, static_cast<std::uint32_t>(frames_.size()), bytes);
    BuildLzwCompression compression;
    for (std::size_t firstFrame = 0; firstFrame < frames_.size();)
    {
        const std::size_t batchCount = std::min(RecordsPerBatch, frames_.size() - firstFrame);
        std::vector<std::uint8_t> records;
        records.reserve(batchCount * RecordSize);
        for (std::size_t index = 0; index < batchCount; ++index)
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
        bytes.insert(bytes.end(), encoded.begin(), encoded.end());
        firstFrame += batchCount;
    }

    if (bytes.size() > MaximumFileSize ||
        !imports_->fileSystem->WriteFile(path, bytes))
    {
        if (error) *error = "engine could not write the DMO file";
        return false;
    }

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
        bytes.size() < LegacyHeaderSize || bytes.size() > MaximumFileSize)
    {
        if (error) *error = "DMO file could not be read or has an invalid size";
        return false;
    }

    std::uint32_t frameCount = 0;
    BuildDmoHeader parsedHeader;
    const bool legacy = IsLegacyLayout(bytes);
    if (!(legacy ? ReadLegacyHeader(bytes, frameCount, parsedHeader, error)
                 : ReadHeader(bytes, frameCount, parsedHeader, error)))
        return false;
    if (frameCount == 0)
    {
        if (error) *error = "DMO file contains no recorded tics";
        return false;
    }

    if (legacy)
    {
        std::vector<BuildDmoInput> legacyFrames;
        if (!ReadLegacyFrames(bytes, frameCount, legacyFrames, error)) return false;
        header_ = std::move(parsedHeader);
        frames_ = std::move(legacyFrames);
        playbackPosition_ = 0;
        recordingTickTime_ = 0.0;
        playbackTickTime_ = 0.0;
        mode_ = Mode::Playback;
        if (error) error->clear();
        return true;
    }

    std::vector<BuildDmoInput> loadedFrames;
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
