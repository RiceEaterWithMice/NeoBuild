#include "Duke3DReplaySystem.h"

#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <limits>

namespace
{
constexpr std::uint32_t ReplayVersion = 1;
constexpr std::size_t MaximumReplaySize = 16u * 1024u * 1024u;
constexpr std::size_t MaximumReplayEvents = 1000000u;
constexpr std::size_t MaximumMapName = 64u;

class Writer final
{
public:
    void U8(std::uint8_t value) { bytes.push_back(value); }
    void U32(std::uint32_t value)
    {
        for (unsigned shift = 0; shift < 32; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void U64(std::uint64_t value)
    {
        for (unsigned shift = 0; shift < 64; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void I32(std::int32_t value) { U32(static_cast<std::uint32_t>(value)); }
    bool String(const std::string &value)
    {
        if (value.size() > MaximumMapName) return false;
        U32(static_cast<std::uint32_t>(value.size()));
        bytes.insert(bytes.end(), value.begin(), value.end());
        return true;
    }
    std::vector<std::uint8_t> bytes;
};

class Reader final
{
public:
    explicit Reader(const std::vector<std::uint8_t> &source) : bytes(source) {}
    bool U8(std::uint8_t &value)
    {
        if (position >= bytes.size()) return false;
        value = bytes[position++];
        return true;
    }
    bool U32(std::uint32_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
        {
            std::uint8_t part = 0;
            if (!U8(part)) return false;
            value |= static_cast<std::uint32_t>(part) << shift;
        }
        return true;
    }
    bool U64(std::uint64_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 64; shift += 8)
        {
            std::uint8_t part = 0;
            if (!U8(part)) return false;
            value |= static_cast<std::uint64_t>(part) << shift;
        }
        return true;
    }
    bool I32(std::int32_t &value)
    {
        std::uint32_t raw = 0;
        if (!U32(raw)) return false;
        value = static_cast<std::int32_t>(raw);
        return true;
    }
    bool String(std::string &value)
    {
        std::uint32_t size = 0;
        if (!U32(size) || size > MaximumMapName || size > bytes.size() - position)
            return false;
        value.assign(reinterpret_cast<const char *>(bytes.data() + position), size);
        position += size;
        return true;
    }
    bool Finished() const { return position == bytes.size(); }
private:
    const std::vector<std::uint8_t> &bytes;
    std::size_t position = 0;
};

std::uint64_t Hash(const std::uint8_t *bytes, std::size_t size)
{
    std::uint64_t value = 1469598103934665603ull;
    for (std::size_t index = 0; index < size; ++index)
    {
        value ^= bytes[index];
        value *= 1099511628211ull;
    }
    return value;
}

std::string NormalizeMap(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
    return value;
}

bool IsSupportedEvent(const BuildInputEvent &event)
{
    return event.type >= BuildInputEventType::KeyDown &&
        event.type <= BuildInputEventType::MouseWheel &&
        event.key < BuildKey::Count && event.mouseButton <= 8;
}

void WriteEvent(Writer &writer, std::uint64_t frame, const BuildInputEvent &event)
{
    writer.U64(frame);
    writer.U8(static_cast<std::uint8_t>(event.type));
    writer.U8(static_cast<std::uint8_t>(event.key));
    writer.I32(event.keyCode);
    writer.I32(event.scanCode);
    writer.I32(event.mouseX);
    writer.I32(event.mouseY);
    writer.I32(event.deltaX);
    writer.I32(event.deltaY);
    writer.I32(event.wheelX);
    writer.I32(event.wheelY);
    writer.I32(event.width);
    writer.I32(event.height);
    writer.U8(event.mouseButton);
    writer.U8(event.repeat ? 1 : 0);
    for (char character : event.text) writer.U8(static_cast<std::uint8_t>(character));
}

bool ReadEvent(Reader &reader, std::uint64_t &frame, BuildInputEvent &event)
{
    std::uint8_t type = 0, key = 0, repeat = 0;
    if (!reader.U64(frame) || !reader.U8(type) || !reader.U8(key) ||
        !reader.I32(event.keyCode) || !reader.I32(event.scanCode) ||
        !reader.I32(event.mouseX) || !reader.I32(event.mouseY) ||
        !reader.I32(event.deltaX) || !reader.I32(event.deltaY) ||
        !reader.I32(event.wheelX) || !reader.I32(event.wheelY) ||
        !reader.I32(event.width) || !reader.I32(event.height) ||
        !reader.U8(event.mouseButton) || !reader.U8(repeat) || repeat > 1)
        return false;

    if (type < static_cast<std::uint8_t>(BuildInputEventType::KeyDown) ||
        type > static_cast<std::uint8_t>(BuildInputEventType::MouseWheel) ||
        key >= static_cast<std::uint8_t>(BuildKey::Count) || event.mouseButton > 8)
        return false;

    event.type = static_cast<BuildInputEventType>(type);
    event.key = static_cast<BuildKey>(key);
    event.repeat = repeat != 0;
    for (char &character : event.text)
    {
        std::uint8_t byte = 0;
        if (!reader.U8(byte)) return false;
        character = static_cast<char>(byte);
    }
    event.timestamp = 0;
    return true;
}
}

bool Duke3DReplaySystem::Initialize(const BuildGameImports &imports) noexcept
{
    if (!imports.fileSystem) return false;
    imports_ = &imports;
    Stop();
    return true;
}

void Duke3DReplaySystem::Shutdown() noexcept
{
    Stop();
    imports_ = nullptr;
}

bool Duke3DReplaySystem::BeginRecording(const std::string &mapName)
{
    if (!imports_ || mapName.empty() || mapName.size() > MaximumMapName) return false;
    for (unsigned char character : mapName)
        if (!std::isalnum(character) && character != '_' && character != '-' && character != '.')
            return false;

    events_.clear();
    playbackCursor_ = 0;
    frame_ = 0;
    mapName_ = NormalizeMap(mapName);
    mode_ = Mode::Recording;
    return true;
}

void Duke3DReplaySystem::RecordInput(const BuildInputEvent &event)
{
    if (mode_ != Mode::Recording || events_.size() >= MaximumReplayEvents ||
        !IsSupportedEvent(event))
        return;
    events_.push_back({ frame_, event });
}

bool Duke3DReplaySystem::EndRecording(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->fileSystem || mode_ != Mode::Recording ||
        path.empty())
    {
        if (error) *error = "replay recording is not active or the path is invalid";
        return false;
    }

    Writer writer;
    writer.U8('D'); writer.U8('3'); writer.U8('R'); writer.U8('P');
    writer.U32(ReplayVersion);
    if (!writer.String(mapName_) || events_.size() > MaximumReplayEvents)
    {
        if (error) *error = "replay metadata is invalid";
        return false;
    }
    writer.U32(static_cast<std::uint32_t>(events_.size()));
    for (const Event &entry : events_) WriteEvent(writer, entry.frame, entry.input);
    const std::uint64_t checksum = Hash(writer.bytes.data(), writer.bytes.size());
    writer.U64(checksum);
    if (writer.bytes.size() > MaximumReplaySize)
    {
        if (error) *error = "replay file exceeds the size limit";
        return false;
    }
    if (!imports_->fileSystem->WriteFile(path, writer.bytes))
    {
        if (error) *error = "engine could not write the replay file";
        return false;
    }

    mode_ = Mode::Idle;
    events_.clear();
    playbackCursor_ = 0;
    frame_ = 0;
    if (error) error->clear();
    return true;
}

bool Duke3DReplaySystem::BeginPlayback(const std::string &path,
                                      const std::string &expectedMap,
                                      std::string *error)
{
    if (!imports_ || !imports_->fileSystem || path.empty())
    {
        if (error) *error = "replay path or file service is not available";
        return false;
    }

    std::vector<std::uint8_t> bytes;
    if (!imports_->fileSystem->ReadFile(path, bytes) || bytes.size() < 20 ||
        bytes.size() > MaximumReplaySize)
    {
        if (error) *error = "replay file could not be read or has an invalid size";
        return false;
    }
    std::uint64_t checksum = 0;
    for (unsigned shift = 0; shift < 64; shift += 8)
        checksum |= static_cast<std::uint64_t>(bytes[bytes.size() - 8 + shift / 8]) << shift;
    if (checksum != Hash(bytes.data(), bytes.size() - 8))
    {
        if (error) *error = "replay check failed; the file may be damaged";
        return false;
    }
    bytes.resize(bytes.size() - 8);
    Reader reader(bytes);
    std::uint8_t signature[4]{};
    for (std::uint8_t &byte : signature)
        if (!reader.U8(byte)) return false;
    std::uint32_t version = 0, eventCount = 0;
    std::string mapName;
    if (signature[0] != 'D' || signature[1] != '3' ||
        signature[2] != 'R' || signature[3] != 'P' ||
        !reader.U32(version) || version != ReplayVersion ||
        !reader.String(mapName) || !reader.U32(eventCount) ||
        eventCount > MaximumReplayEvents || eventCount > bytes.size() / 84u)
    {
        if (error) *error = "replay header is invalid or unsupported";
        return false;
    }
    if (NormalizeMap(mapName) != NormalizeMap(expectedMap))
    {
        if (error) *error = "replay was recorded on a different starting map";
        return false;
    }

    std::vector<Event> loaded;
    loaded.reserve(eventCount);
    std::uint64_t previousFrame = 0;
    for (std::uint32_t index = 0; index < eventCount; ++index)
    {
        Event entry;
        if (!ReadEvent(reader, entry.frame, entry.input) ||
            (index != 0 && entry.frame < previousFrame))
        {
            if (error) *error = "replay input data is invalid";
            return false;
        }
        previousFrame = entry.frame;
        loaded.push_back(entry);
    }
    if (!reader.Finished())
    {
        if (error) *error = "replay contains unexpected data";
        return false;
    }

    events_ = std::move(loaded);
    mapName_ = NormalizeMap(mapName);
    playbackCursor_ = 0;
    frame_ = 0;
    mode_ = Mode::Playback;
    if (error) error->clear();
    return true;
}

std::vector<BuildInputEvent> Duke3DReplaySystem::ConsumeCurrentFrame()
{
    std::vector<BuildInputEvent> result;
    if (mode_ != Mode::Playback) return result;
    while (playbackCursor_ < events_.size() &&
           events_[playbackCursor_].frame == frame_)
    {
        result.push_back(events_[playbackCursor_].input);
        ++playbackCursor_;
    }
    return result;
}

void Duke3DReplaySystem::AdvanceFrame() noexcept
{
    if (mode_ == Mode::Idle) return;
    if (frame_ < std::numeric_limits<std::uint64_t>::max()) ++frame_;
    if (mode_ == Mode::Playback && playbackCursor_ >= events_.size())
    {
        // Keep playback active until the last event's frame has been processed.
        if (frame_ > 0 && (events_.empty() || events_.back().frame < frame_)) Stop();
    }
}

void Duke3DReplaySystem::Stop() noexcept
{
    events_.clear();
    playbackCursor_ = 0;
    frame_ = 0;
    mode_ = Mode::Idle;
    mapName_.clear();
}

Duke3DReplaySystem::Mode Duke3DReplaySystem::GetMode() const noexcept
{
    return mode_;
}

std::uint64_t Duke3DReplaySystem::GetFrame() const noexcept
{
    return frame_;
}

std::size_t Duke3DReplaySystem::GetEventCount() const noexcept
{
    return events_.size();
}
