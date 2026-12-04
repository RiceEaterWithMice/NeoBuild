/**
 * @file BuildMusic.cpp
 * @brief Plays and controls music tracks used by a game module.
 */
#include "BuildMusic.h"
#include "BuildFluidSynth.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <system_error>
#include <utility>

static constexpr std::size_t MaximumEvents = 4u * 1024u * 1024u;
static constexpr std::uint32_t DefaultTempo = 500000;

/**
 * @brief Handles read u32 be for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read u32 be value.
 */
static std::uint32_t ReadU32BE(const std::uint8_t *p) noexcept
{
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

/**
 * @brief Handles read u16 be for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @return The read u16 be value.
 */
static std::uint16_t ReadU16BE(const std::uint8_t *p) noexcept
{
    return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}

/**
 * @brief Handles read var len for this part of NeoBuild.
 * @param p The p value used by this operation.
 * @param end The end value used by this operation.
 * @param value The value value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ReadVarLen(const std::uint8_t *&p, const std::uint8_t *end, std::uint32_t &value) noexcept
{
    value = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (p >= end) return false;
        const std::uint8_t b = *p++;
        value = (value << 7) | (b & 0x7Fu);
        if ((b & 0x80u) == 0) return true;
    }
    return false;
}

BuildMusic::BuildMusic() = default;

/**
 * @brief Handles ~build music for this part of NeoBuild.
 * @return The ~build music value.
 */
BuildMusic::~BuildMusic()
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    Shutdown();
}

void BuildMusic::Initialize(std::uint32_t sampleRate)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    sampleRate_ = sampleRate != 0 ? sampleRate : 44100;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    synthError_.clear();
    fluid_ = std::make_unique<BuildFluidSynth>();
    if (!fluid_->Open(sampleRate_, &synthError_))
        /**
         * @brief Handles reset for this part of NeoBuild.
         * @return The reset value.
         */
        fluid_.reset();
    initialized_ = true;
    /**
     * @brief Handles reset playback locked for this part of NeoBuild.
     * @return The reset playback locked value.
     */
    ResetPlaybackLocked();
    playing_ = false;
}

void BuildMusic::Shutdown() noexcept
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    playing_ = false;
    paused_ = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    events_.clear();
    /**
     * @brief Handles shrink_to_fit for this part of NeoBuild.
     * @return The shrink_to_fit value.
     */
    events_.shrink_to_fit();
    /**
     * @brief Handles reset for this part of NeoBuild.
     * @return The reset value.
     */
    fluid_.reset();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    synthError_.clear();
    initialized_ = false;
}

bool BuildMusic::EnableSoundFont(const std::string &path, std::string *error)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_)
    {
        if (error) *error = "Music player is not initialized";
        return false;
    }
    if (!fluid_ || !fluid_->IsOpen())
    {
        if (error) *error = synthError_.empty() ? "FluidSynth is not available" : synthError_;
        return false;
    }
    return fluid_->LoadSoundFont(path, error);
}
void BuildMusic::DisableSoundFont()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (fluid_) fluid_->UnloadSoundFont();
}
bool BuildMusic::IsUsingSoundFont() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return fluid_ && fluid_->HasSoundFont();
}
bool BuildMusic::IsSynthAvailable() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return fluid_ && fluid_->IsOpen();
}
bool BuildMusic::EnableDefaultSoundFont(const std::vector<std::string> &directories, std::string *message)
{
    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        if (!initialized_ || !fluid_ || !fluid_->IsOpen())
        {
            if (message) *message = synthError_.empty() ? "FluidSynth is not available" : synthError_;
            return false;
        }
    }
    namespace fs = std::filesystem;
    const auto isSoundFont = [](const fs::path &path)
    {
        std::string extension = path.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return extension == ".sf2" || extension == ".sf3";
    };
    std::vector<std::string> candidates;
    if (const char *environment = std::getenv("BUILD_SOUNDFONT"))
        if (*environment) candidates.emplace_back(environment);
    std::vector<std::string> searchDirectories = directories;
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
    searchDirectories.emplace_back("/usr/share/sounds/sf2");
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
    searchDirectories.emplace_back("/usr/share/sounds/sf3");
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
    searchDirectories.emplace_back("/usr/share/soundfonts");
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
    searchDirectories.emplace_back("/opt/homebrew/share/soundfonts");
    for (const std::string &directory : searchDirectories)
    {
        std::error_code ignored;
        std::vector<std::string> found;
        for (fs::directory_iterator it(directory, ignored), end; !ignored && it != end; it.increment(ignored))
            if (it->is_regular_file(ignored) && isSoundFont(it->path()))
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                found.push_back(it->path().string());
        std::sort(found.begin(), found.end());
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @return The insert value.
         */
        candidates.insert(candidates.end(), found.begin(), found.end());
    }
    if (candidates.empty())
    {
        if (message) *message = "no sound font found; set BUILD_SOUNDFONT or place a .sf2 next to the game data";
        return false;
    }
    std::string lastError;
    for (const std::string &candidate : candidates)
    {
        if (EnableSoundFont(candidate, &lastError))
        {
            if (message) *message = "using sound font " + candidate;
            return true;
        }
    }
    if (message) *message = lastError;
    return false;
}

std::size_t BuildMusic::MeasureMidi(const std::uint8_t *data, std::size_t maximumSize) noexcept
{
    if (!data || maximumSize < 14 || std::memcmp(data, "MThd", 4) != 0) return 0;
    const std::uint32_t headerLength = ReadU32BE(data + 4);
    if (headerLength < 6 || headerLength > maximumSize - 8) return 0;
    const std::uint16_t trackCount = ReadU16BE(data + 10);
    std::size_t position = 8 + headerLength;
    for (std::uint16_t i = 0; i < trackCount; ++i)
    {
        if (position + 8 > maximumSize) return 0;
        const std::uint32_t length = ReadU32BE(data + position + 4);
        if (length > maximumSize - position - 8) return 0;
        position += 8 + length;
    }
    return position;
}

bool BuildMusic::ParseLocked(const std::uint8_t *midi, std::size_t size, std::string *error)
{
    auto fail = [error](const char *message)
    {
        if (error) *error = message;
        return false;
    };

    if (!midi || size < 14 || std::memcmp(midi, "MThd", 4) != 0) return fail("Not a MIDI file");
    const std::uint32_t headerLength = ReadU32BE(midi + 4);
    if (headerLength < 6 || headerLength > size - 8) return fail("MIDI header is truncated");
    const std::uint16_t division = ReadU16BE(midi + 12);
    if (division == 0 || (division & 0x8000u) != 0) return fail("SMPTE-timed MIDI files are not supported");

    std::vector<Event> events;
    std::uint64_t endTick = 0;
    std::size_t position = 8 + headerLength;
    while (position + 8 <= size)
    {
        const std::uint32_t chunkLength = ReadU32BE(midi + position + 4);
        const std::uint8_t *chunk = midi + position + 8;
        const std::size_t available = size - position - 8;
        const std::size_t length = chunkLength > available ? available : chunkLength;
        const bool isTrack = std::memcmp(midi + position, "MTrk", 4) == 0;
        position += 8 + length;
        if (!isTrack) continue;

        const std::uint8_t *p = chunk;
        const std::uint8_t *end = chunk + length;
        std::uint64_t tick = 0;
        std::uint8_t running = 0;
        while (p < end)
        {
            std::uint32_t delta = 0;
            if (!ReadVarLen(p, end, delta) || p >= end) break;
            tick += delta;
            std::uint8_t status = *p;
            if (status >= 0x80) ++p; else status = running;

            if (status == 0xFF)
            {
                if (p >= end) break;
                const std::uint8_t type = *p++;
                std::uint32_t metaLength = 0;
                if (!ReadVarLen(p, end, metaLength) || metaLength > static_cast<std::size_t>(end - p)) break;
                if (type == 0x51 && metaLength == 3)
                {
                    Event e;
                    e.tick = tick;
                    e.status = 0xFF;
                    e.tempo = (static_cast<std::uint32_t>(p[0]) << 16) |
                              (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
                    if (e.tempo != 0 && events.size() < MaximumEvents) events.push_back(e);
                }
                p += metaLength;
                if (type == 0x2F) break;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @param status The status value used by this operation.
             * @return The if value.
             */
            } else if (status == 0xF0 || status == 0xF7)
            {
                std::uint32_t sysexLength = 0;
                if (!ReadVarLen(p, end, sysexLength) || sysexLength > static_cast<std::size_t>(end - p)) break;
                p += sysexLength;
                running = 0;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (status >= 0x80 && status < 0xF0)
            {
                running = status;
                const std::size_t dataBytes = ((status & 0xF0) == 0xC0 || (status & 0xF0) == 0xD0) ? 1 : 2;
                if (static_cast<std::size_t>(end - p) < dataBytes) break;
                Event e;
                e.tick = tick;
                e.status = status;
                e.data1 = static_cast<std::uint8_t>(p[0] & 0x7F);
                e.data2 = dataBytes == 2 ? static_cast<std::uint8_t>(p[1] & 0x7F) : 0;
                p += dataBytes;
                if (events.size() < MaximumEvents) events.push_back(e);
            } else
            {
                break; // running status without a prior status byte, or unsupported system message
            }
        }
        endTick = std::max(endTick, tick);
    }

    if (events.empty()) return fail("MIDI file contains no events");

    std::stable_sort(events.begin(), events.end(),
                     [](const Event &a, const Event &b) { return a.tick < b.tick; });
    events_ = std::move(events);
    endTick_ = std::max(endTick, events_.back().tick);
    division_ = division;
    return true;
}

void BuildMusic::ResetPlaybackLocked()
{
    nextEvent_ = 0;
    tempo_ = DefaultTempo;
    tickPosition_ = 0.0;
    playedFrames_ = 0;
    if (fluid_) fluid_->Reset();
}

bool BuildMusic::Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_)
    {
        if (error) *error = "Music player is not initialized";
        return false;
    }
    if (!fluid_ || !fluid_->IsOpen())
    {
        if (error) *error = synthError_.empty() ? "FluidSynth is not available" : synthError_;
        return false;
    }
    if (!ParseLocked(midi, size, error)) return false;
    /**
     * @brief Handles reset playback locked for this part of NeoBuild.
     * @return The reset playback locked value.
     */
    ResetPlaybackLocked();
    loop_ = loop;
    playing_ = true;
    paused_ = false;
    return true;
}

void BuildMusic::Stop()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    playing_ = false;
    paused_ = false;
    /**
     * @brief Handles all notes off locked for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The all notes off locked value.
     */
    AllNotesOffLocked(false);
}

void BuildMusic::Pause()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (!playing_ || paused_) return;
    paused_ = true;
    /**
     * @brief Handles all notes off locked for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The all notes off locked value.
     */
    AllNotesOffLocked(false);
}

void BuildMusic::Resume()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    paused_ = false;
}

bool BuildMusic::IsPlaying() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return playing_;
}

bool BuildMusic::IsPaused() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return playing_ && paused_;
}

void BuildMusic::SetLoop(bool loop)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    loop_ = loop;
}

bool BuildMusic::GetLoop() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return loop_;
}

void BuildMusic::SetVolume(std::int32_t volume)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    volume_ = std::clamp(volume, 0, 255);
}

std::int32_t BuildMusic::GetVolume() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return volume_;
}

std::uint64_t BuildMusic::GetPositionMilliseconds() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return sampleRate_ ? playedFrames_ * 1000u / sampleRate_ : 0;
}

void BuildMusic::AllNotesOffLocked(bool immediate)
{
    if (!fluid_) return;
    if (immediate) fluid_->AllSoundsOff();
    /**
     * @brief Handles all notes off for this part of NeoBuild.
     * @return The all notes off value.
     */
    else fluid_->AllNotesOff();
}

void BuildMusic::DispatchLocked(const Event &event)
{
    if (event.status == 0xFF)
    {
        if (event.tempo != 0) tempo_ = event.tempo;
        return;
    }
    if (!fluid_) return;
    const std::uint8_t channel = event.status & 0x0F;
    switch (event.status & 0xF0)
    {
    /**
     * @brief Handles note off for this part of NeoBuild.
     * @param channel The channel value used by this operation.
     * @param data1 The data1 value used by this operation.
     * @return The note off value.
     */
    case 0x80: fluid_->NoteOff(channel, event.data1); break;
    /**
     * @brief Handles note on for this part of NeoBuild.
     * @param channel The channel value used by this operation.
     * @param data1 The data1 value used by this operation.
     * @param data2 The data2 value used by this operation.
     * @return The note on value.
     */
    case 0x90: fluid_->NoteOn(channel, event.data1, event.data2); break;
    /**
     * @brief Handles controller for this part of NeoBuild.
     * @param channel The channel value used by this operation.
     * @param data1 The data1 value used by this operation.
     * @param data2 The data2 value used by this operation.
     * @return The controller value.
     */
    case 0xB0: fluid_->Controller(channel, event.data1, event.data2); break;
    /**
     * @brief Handles program for this part of NeoBuild.
     * @param channel The channel value used by this operation.
     * @param data1 The data1 value used by this operation.
     * @return The program value.
     */
    case 0xC0: fluid_->Program(channel, event.data1); break;
    /**
     * @brief Handles pitch bend for this part of NeoBuild.
     * @param channel The channel value used by this operation.
     * @return The pitch bend value.
     */
    case 0xE0: fluid_->PitchBend(channel, static_cast<std::uint16_t>(event.data1 | (event.data2 << 7))); break;
    default: break;
    }
}

void BuildMusic::Render(float *interleavedStereo, std::uint32_t frames)
{
    if (!interleavedStereo || frames == 0) return;
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || !fluid_ || !fluid_->IsOpen()) return;

    std::uint32_t done = 0;
    while (done < frames)
    {
        std::uint32_t chunk = frames - done;
        double ticksPerSample = 0.0;
        const bool sequencing = playing_ && !paused_ && !events_.empty();
        if (sequencing)
        {
            ticksPerSample = (static_cast<double>(division_) * 1.0e6 / static_cast<double>(tempo_)) /
                             static_cast<double>(sampleRate_);

            while (nextEvent_ < events_.size() &&
                   static_cast<double>(events_[nextEvent_].tick) <= tickPosition_ + 1.0e-9)
            {
                /**
                 * @brief Handles dispatch locked for this part of NeoBuild.
                 * @param events_ The events_ value used by this operation.
                 * @return The dispatch locked value.
                 */
                DispatchLocked(events_[nextEvent_]);
                ++nextEvent_;
                ticksPerSample = (static_cast<double>(division_) * 1.0e6 / static_cast<double>(tempo_)) /
                                 static_cast<double>(sampleRate_);
            }

            const double targetTick = nextEvent_ < events_.size()
                ? static_cast<double>(events_[nextEvent_].tick)
                : static_cast<double>(endTick_);
            if (nextEvent_ >= events_.size() && tickPosition_ >= targetTick)
            {
                if (loop_ && endTick_ > 0)
                {
                    /**
                     * @brief Handles all notes off locked for this part of NeoBuild.
                     * @param false The false value used by this operation.
                     * @return The all notes off locked value.
                     */
                    AllNotesOffLocked(false);
                    nextEvent_ = 0;
                    tempo_ = DefaultTempo;
                    tickPosition_ = 0.0;
                    if (fluid_) fluid_->Reset();
                } else
                {
                    playing_ = false;
                    /**
                     * @brief Handles all notes off locked for this part of NeoBuild.
                     * @param false The false value used by this operation.
                     * @return The all notes off locked value.
                     */
                    AllNotesOffLocked(false);
                }
                continue;
            }
            const double samplesToTarget = std::ceil((targetTick - tickPosition_) / ticksPerSample);
            const std::uint32_t samples = samplesToTarget < 1.0 ? 1u
                : (samplesToTarget > static_cast<double>(chunk) ? chunk : static_cast<std::uint32_t>(samplesToTarget));
            chunk = std::min(chunk, samples);
        }

        /**
         * @brief Handles render for this part of NeoBuild.
         * @param chunk The chunk value used by this operation.
         * @param f The f value used by this operation.
         * @return The render value.
         */
        fluid_->Render(interleavedStereo + static_cast<std::size_t>(done) * 2, chunk,
                       static_cast<float>(volume_) / 255.0f);
        if (sequencing)
        {
            tickPosition_ += static_cast<double>(chunk) * ticksPerSample;
            playedFrames_ += chunk;
        }
        done += chunk;
    }
}
