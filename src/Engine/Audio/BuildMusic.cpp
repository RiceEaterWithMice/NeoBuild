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

static constexpr float Pi = 3.14159265358979f;
static constexpr std::uint8_t DrumChannel = 9;
static constexpr std::size_t MaximumEvents = 4u * 1024u * 1024u;
static constexpr std::uint32_t DefaultTempo = 500000;

static std::uint32_t ReadU32BE(const std::uint8_t *p) noexcept
{
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

static std::uint16_t ReadU16BE(const std::uint8_t *p) noexcept
{
    return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}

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

static float CoefficientForMilliseconds(float milliseconds, std::uint32_t sampleRate) noexcept
{
    const float samples = std::max(1.0f, milliseconds * 0.001f * static_cast<float>(sampleRate));
    // Exponential approach that covers about 95 percent of the distance in `milliseconds`.
    return 1.0f - std::exp(-3.0f / samples);
}

static float PolyBlep(float t, float dt) noexcept
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

struct ProgramVoicing
{
    std::uint8_t waveform;
    float attackMs;
    float decayMs; // 0 holds at full level
    float sustain;
    float releaseMs;
};

// Indexed by General MIDI program family (program / 8).
static const ProgramVoicing Voicings[16] = {
    {1, 2.0f, 700.0f, 0.25f, 120.0f},  // piano
    {0, 2.0f, 500.0f, 0.00f, 200.0f},  // chromatic percussion
    {6, 5.0f, 0.0f, 1.00f, 40.0f},     // organ
    {2, 2.0f, 600.0f, 0.30f, 100.0f},  // guitar
    {2, 3.0f, 300.0f, 0.60f, 80.0f},   // bass
    {2, 60.0f, 0.0f, 0.90f, 200.0f},   // strings
    {2, 80.0f, 0.0f, 0.90f, 250.0f},   // ensemble
    {2, 30.0f, 0.0f, 0.80f, 80.0f},    // brass
    {4, 20.0f, 0.0f, 0.80f, 80.0f},    // reed
    {0, 30.0f, 0.0f, 0.90f, 100.0f},   // pipe
    {3, 5.0f, 0.0f, 0.90f, 60.0f},     // synth lead
    {1, 120.0f, 0.0f, 0.90f, 300.0f},  // synth pad
    {1, 50.0f, 0.0f, 0.70f, 200.0f},   // synth effects
    {1, 3.0f, 500.0f, 0.20f, 100.0f},  // ethnic
    {0, 1.0f, 300.0f, 0.00f, 100.0f},  // percussive
    {5, 10.0f, 400.0f, 0.10f, 150.0f}, // sound effects
};

BuildMusic::BuildMusic() = default;

BuildMusic::~BuildMusic()
{
    Shutdown();
}

void BuildMusic::Initialize(std::uint32_t sampleRate)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sampleRate_ = sampleRate != 0 ? sampleRate : 44100;
    initialized_ = true;
    ResetPlaybackLocked();
    playing_ = false;
}

void BuildMusic::Shutdown() noexcept
{
    std::lock_guard<std::mutex> lock(mutex_);
    playing_ = false;
    paused_ = false;
    events_.clear();
    events_.shrink_to_fit();
    for (SynthVoice &voice : voices_) voice.active = false;
    fluid_.reset();
    initialized_ = false;
}

bool BuildMusic::EnableSoundFont(const std::string &path, std::string *error)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_)
    {
        if (error) *error = "Music player is not initialized";
        return false;
    }
    auto synth = std::make_unique<BuildFluidSynth>();
    if (!synth->Open(sampleRate_, path, error)) return false;
    fluid_ = std::move(synth);
    for (SynthVoice &voice : voices_) voice.active = false;
    return true;
}

void BuildMusic::DisableSoundFont()
{
    std::lock_guard<std::mutex> lock(mutex_);
    fluid_.reset();
}

bool BuildMusic::IsUsingSoundFont() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return fluid_ != nullptr;
}

bool BuildMusic::EnableDefaultSoundFont(const std::vector<std::string> &directories, std::string *message)
{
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
    searchDirectories.emplace_back("/usr/share/sounds/sf2");
    searchDirectories.emplace_back("/usr/share/sounds/sf3");
    searchDirectories.emplace_back("/usr/share/soundfonts");
    searchDirectories.emplace_back("/opt/homebrew/share/soundfonts");
    for (const std::string &directory : searchDirectories)
    {
        std::error_code ignored;
        std::vector<std::string> found;
        for (fs::directory_iterator it(directory, ignored), end; !ignored && it != end; it.increment(ignored))
            if (it->is_regular_file(ignored) && isSoundFont(it->path()))
                found.push_back(it->path().string());
        std::sort(found.begin(), found.end());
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
        // Without the library no candidate can work, so stop at the first failure.
        if (!BuildFluidSynth::IsLibraryAvailable()) break;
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
            } else if (status == 0xF0 || status == 0xF7)
            {
                std::uint32_t sysexLength = 0;
                if (!ReadVarLen(p, end, sysexLength) || sysexLength > static_cast<std::size_t>(end - p)) break;
                p += sysexLength;
                running = 0;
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
    for (Channel &channel : channels_) channel = Channel{};
    for (SynthVoice &voice : voices_) voice.active = false;
    if (fluid_) fluid_->Reset();
}

bool BuildMusic::Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_)
    {
        if (error) *error = "Music player is not initialized";
        return false;
    }
    if (!ParseLocked(midi, size, error)) return false;
    ResetPlaybackLocked();
    loop_ = loop;
    playing_ = true;
    paused_ = false;
    return true;
}

void BuildMusic::Stop()
{
    std::lock_guard<std::mutex> lock(mutex_);
    playing_ = false;
    paused_ = false;
    AllNotesOffLocked(false);
}

void BuildMusic::Pause()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!playing_ || paused_) return;
    paused_ = true;
    AllNotesOffLocked(false);
}

void BuildMusic::Resume()
{
    std::lock_guard<std::mutex> lock(mutex_);
    paused_ = false;
}

bool BuildMusic::IsPlaying() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return playing_;
}

bool BuildMusic::IsPaused() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return playing_ && paused_;
}

void BuildMusic::SetLoop(bool loop)
{
    std::lock_guard<std::mutex> lock(mutex_);
    loop_ = loop;
}

bool BuildMusic::GetLoop() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return loop_;
}

void BuildMusic::SetVolume(std::int32_t volume)
{
    std::lock_guard<std::mutex> lock(mutex_);
    volume_ = std::clamp(volume, 0, 255);
}

std::int32_t BuildMusic::GetVolume() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return volume_;
}

std::uint64_t BuildMusic::GetPositionMilliseconds() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return sampleRate_ ? playedFrames_ * 1000u / sampleRate_ : 0;
}

void BuildMusic::AllNotesOffLocked(bool immediate)
{
    if (fluid_)
    {
        if (immediate) fluid_->AllSoundsOff();
        else fluid_->AllNotesOff();
    }
    for (SynthVoice &voice : voices_)
    {
        if (!voice.active) continue;
        voice.sustained = false;
        if (immediate || voice.drum)
        {
            voice.active = false;
        } else
        {
            voice.stage = Stage::Release;
        }
    }
}

BuildMusic::SynthVoice *BuildMusic::AllocateVoiceLocked()
{
    SynthVoice *best = nullptr;
    for (SynthVoice &voice : voices_)
    {
        if (!voice.active) return &voice;
        if (!best) { best = &voice; continue; }
        const bool voiceReleasing = voice.stage == Stage::Release;
        const bool bestReleasing = best->stage == Stage::Release;
        if (voiceReleasing != bestReleasing)
        {
            if (voiceReleasing) best = &voice;
        } else if (voiceReleasing ? voice.level < best->level : voice.age < best->age)
        {
            best = &voice;
        }
    }
    return best;
}

void BuildMusic::StartDrumLocked(SynthVoice &voice, std::uint8_t note)
{
    // Kinds: 0 kick, 1 snare/clap, 2 tom, 3 closed hat, 4 open hat, 5 cymbal, 6 percussion click.
    float decayMs = 120.0f;
    switch (note)
    {
    case 35: case 36: voice.drumKind = 0; voice.frequency = 130.0f; decayMs = 160.0f; break;
    case 37: case 38: case 39: case 40: voice.drumKind = 1; voice.frequency = 190.0f; decayMs = 130.0f; break;
    case 41: case 43: case 45: case 47: case 48: case 50:
        voice.drumKind = 2;
        voice.frequency = 80.0f + static_cast<float>(note - 41) * 14.0f;
        decayMs = 220.0f;
        break;
    case 42: case 44: voice.drumKind = 3; voice.frequency = 0.0f; decayMs = 45.0f; break;
    case 46: voice.drumKind = 4; voice.frequency = 0.0f; decayMs = 260.0f; break;
    case 49: case 51: case 52: case 53: case 55: case 57: case 59:
        voice.drumKind = 5; voice.frequency = 0.0f; decayMs = 650.0f; break;
    default: voice.drumKind = 6; voice.frequency = 600.0f + static_cast<float>(note % 12) * 90.0f; decayMs = 70.0f; break;
    }
    voice.sweep = (voice.drumKind == 0 || voice.drumKind == 2) ? 0.99985f : 1.0f;
    voice.releaseRate = std::exp(-3.0f / std::max(1.0f, decayMs * 0.001f * static_cast<float>(sampleRate_)));
    voice.level = 1.0f;
}

void BuildMusic::NoteOnLocked(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity)
{
    if (velocity == 0)
    {
        NoteOffLocked(channel, note);
        return;
    }
    SynthVoice *voice = AllocateVoiceLocked();
    if (!voice) return;

    *voice = SynthVoice{};
    voice->active = true;
    voice->channel = channel;
    voice->note = note;
    voice->velocity = static_cast<float>(velocity) / 127.0f;
    voice->age = ++voiceClock_;
    voice->noise = 0x9E3779B9u ^ static_cast<std::uint32_t>(voiceClock_ * 2654435761u);
    if (voice->noise == 0) voice->noise = 1;

    if (channel == DrumChannel)
    {
        voice->drum = true;
        StartDrumLocked(*voice, note);
        return;
    }

    const ProgramVoicing &voicing = Voicings[channels_[channel].program >> 3];
    voice->waveform = voicing.waveform;
    voice->frequency = 440.0f * std::exp2((static_cast<float>(note) - 69.0f) / 12.0f);
    voice->attackRate = CoefficientForMilliseconds(voicing.attackMs, sampleRate_);
    voice->sustainLevel = voicing.decayMs > 0.0f ? voicing.sustain : 1.0f;
    voice->decayRate = voicing.decayMs > 0.0f ? CoefficientForMilliseconds(voicing.decayMs, sampleRate_) : 0.0f;
    voice->releaseRate = std::exp(-3.0f / std::max(1.0f, voicing.releaseMs * 0.001f * static_cast<float>(sampleRate_)));
    voice->stage = Stage::Attack;
}

void BuildMusic::NoteOffLocked(std::uint8_t channel, std::uint8_t note)
{
    if (channel == DrumChannel) return;
    for (SynthVoice &voice : voices_)
    {
        if (!voice.active || voice.drum || voice.channel != channel || voice.note != note ||
            voice.stage == Stage::Release)
            continue;
        if (channels_[channel].sustain) voice.sustained = true;
        else voice.stage = Stage::Release;
    }
}

void BuildMusic::ControllerLocked(std::uint8_t channel, std::uint8_t controller, std::uint8_t value)
{
    Channel &state = channels_[channel];
    switch (controller)
    {
    case 7: state.volume = value; break;
    case 10: state.pan = value; break;
    case 11: state.expression = value; break;
    case 64:
        state.sustain = value >= 64;
        if (!state.sustain)
        {
            for (SynthVoice &voice : voices_)
            {
                if (voice.active && voice.channel == channel && voice.sustained)
                {
                    voice.sustained = false;
                    voice.stage = Stage::Release;
                }
            }
        }
        break;
    case 120:
        for (SynthVoice &voice : voices_)
            if (voice.channel == channel) voice.active = false;
        break;
    case 121:
        state.volume = 100;
        state.expression = 127;
        state.pan = 64;
        state.bend = 8192;
        state.sustain = false;
        break;
    case 123:
        for (SynthVoice &voice : voices_)
        {
            if (voice.active && voice.channel == channel && !voice.drum && voice.stage != Stage::Release)
                voice.stage = Stage::Release;
        }
        break;
    default:
        break;
    }
}

void BuildMusic::DispatchLocked(const Event &event)
{
    if (event.status == 0xFF)
    {
        if (event.tempo != 0) tempo_ = event.tempo;
        return;
    }
    const std::uint8_t channel = event.status & 0x0F;
    if (fluid_)
    {
        switch (event.status & 0xF0)
        {
        case 0x80: fluid_->NoteOff(channel, event.data1); break;
        case 0x90: fluid_->NoteOn(channel, event.data1, event.data2); break;
        case 0xB0: fluid_->Controller(channel, event.data1, event.data2); break;
        case 0xC0: fluid_->Program(channel, event.data1); break;
        case 0xE0:
            fluid_->PitchBend(channel, static_cast<std::uint16_t>(event.data1 | (event.data2 << 7)));
            break;
        default: break;
        }
        return;
    }
    switch (event.status & 0xF0)
    {
    case 0x80: NoteOffLocked(channel, event.data1); break;
    case 0x90: NoteOnLocked(channel, event.data1, event.data2); break;
    case 0xB0: ControllerLocked(channel, event.data1, event.data2); break;
    case 0xC0: channels_[channel].program = event.data1; break;
    case 0xE0:
        channels_[channel].bend = static_cast<std::uint16_t>(event.data1 | (event.data2 << 7));
        break;
    default: break;
    }
}

float BuildMusic::RenderVoiceSample(SynthVoice &voice, float &panLeft, float &panRight)
{
    (void)panLeft;
    (void)panRight;
    const float inverseRate = 1.0f / static_cast<float>(sampleRate_);

    if (voice.drum)
    {
        voice.level *= voice.releaseRate;
        if (voice.level < 0.0005f)
        {
            voice.active = false;
            return 0.0f;
        }
        voice.noise ^= voice.noise << 13;
        voice.noise ^= voice.noise >> 17;
        voice.noise ^= voice.noise << 5;
        const float white = static_cast<float>(static_cast<std::int32_t>(voice.noise)) * (1.0f / 2147483648.0f);
        // One-pole high-pass for hats and cymbals.
        voice.filter += (white - voice.filter) * 0.15f;
        const float bright = white - voice.filter;

        float tone = 0.0f;
        if (voice.frequency > 0.0f)
        {
            voice.phase += voice.frequency * inverseRate;
            voice.phase -= std::floor(voice.phase);
            voice.frequency = std::max(voice.frequency * voice.sweep, 35.0f);
            tone = std::sin(2.0f * Pi * voice.phase);
        }
        float sample = 0.0f;
        switch (voice.drumKind)
        {
        case 0: sample = tone; break;
        case 1: sample = 0.35f * tone + 0.65f * white; break;
        case 2: sample = tone; break;
        case 3: case 4: case 5: sample = bright * 0.8f; break;
        default: sample = 0.7f * tone + 0.3f * white; break;
        }
        return sample * voice.level * voice.velocity;
    }

    switch (voice.stage)
    {
    case Stage::Attack:
        voice.level += (1.0f - voice.level) * voice.attackRate;
        if (voice.level >= 0.98f) voice.stage = Stage::Decay;
        break;
    case Stage::Decay:
        voice.level += (voice.sustainLevel - voice.level) * voice.decayRate;
        break;
    case Stage::Release:
        voice.level *= voice.releaseRate;
        if (voice.level < 0.0005f)
        {
            voice.active = false;
            return 0.0f;
        }
        break;
    }
    // A decaying percussive voice that has faded away frees itself.
    if (voice.stage == Stage::Decay && voice.sustainLevel < 0.01f && voice.level < 0.002f)
    {
        voice.active = false;
        return 0.0f;
    }

    const float bend = voice.frequency; // already includes the per-block bend multiplier
    const float dt = std::min(0.45f, bend * inverseRate);
    voice.phase += dt;
    if (voice.phase >= 1.0f) voice.phase -= 1.0f;
    const float phase = voice.phase;

    float wave = 0.0f;
    switch (voice.waveform)
    {
    case 0: wave = std::sin(2.0f * Pi * phase); break;
    case 1: wave = 1.0f - 4.0f * std::fabs(phase - 0.5f); break;
    case 2: wave = 2.0f * phase - 1.0f - PolyBlep(phase, dt); break;
    case 3:
    case 4:
    {
        const float width = voice.waveform == 3 ? 0.5f : 0.25f;
        wave = phase < width ? 1.0f : -1.0f;
        wave += PolyBlep(phase, dt);
        float shifted = phase - width;
        if (shifted < 0.0f) shifted += 1.0f;
        wave -= PolyBlep(shifted, dt);
        break;
    }
    case 5:
    {
        voice.noise ^= voice.noise << 13;
        voice.noise ^= voice.noise >> 17;
        voice.noise ^= voice.noise << 5;
        wave = static_cast<float>(static_cast<std::int32_t>(voice.noise)) * (1.0f / 2147483648.0f);
        break;
    }
    default:
        wave = (std::sin(2.0f * Pi * phase) + 0.5f * std::sin(4.0f * Pi * phase) +
                0.25f * std::sin(6.0f * Pi * phase)) * (1.0f / 1.75f);
        break;
    }
    return wave * voice.level * voice.velocity;
}

void BuildMusic::RenderSynthLocked(float *mix, std::uint32_t frames)
{
    if (fluid_)
    {
        fluid_->Render(mix, frames, static_cast<float>(volume_) / 255.0f);
        return;
    }
    bool any = false;
    for (const SynthVoice &voice : voices_) any = any || voice.active;
    if (!any) return;

    float bendMultiplier[16];
    float gainLeft[16];
    float gainRight[16];
    const float master = static_cast<float>(volume_) / 255.0f;
    for (int c = 0; c < 16; ++c)
    {
        const Channel &channel = channels_[static_cast<std::size_t>(c)];
        const float semitones = (static_cast<float>(channel.bend) - 8192.0f) / 8192.0f * 2.0f;
        bendMultiplier[c] = std::exp2(semitones / 12.0f);
        const float volume = static_cast<float>(channel.volume) / 127.0f;
        const float expression = static_cast<float>(channel.expression) / 127.0f;
        const float level = master * volume * volume * expression * expression * 0.22f;
        const float angle = static_cast<float>(channel.pan) / 127.0f * (Pi * 0.5f);
        gainLeft[c] = level * std::cos(angle);
        gainRight[c] = level * std::sin(angle);
    }

    for (SynthVoice &voice : voices_)
    {
        if (!voice.active) continue;
        const float baseFrequency = voice.frequency;
        float unusedL = 0.0f, unusedR = 0.0f;
        const float effective = voice.drum ? baseFrequency : baseFrequency * bendMultiplier[voice.channel];
        for (std::uint32_t i = 0; i < frames && voice.active; ++i)
        {
            // Melodic voices read the bent frequency through voice.frequency, then restore it.
            if (!voice.drum) voice.frequency = effective;
            const float sample = RenderVoiceSample(voice, unusedL, unusedR);
            if (!voice.drum) voice.frequency = baseFrequency;
            mix[i * 2] += sample * gainLeft[voice.channel];
            mix[i * 2 + 1] += sample * gainRight[voice.channel];
        }
    }
}

void BuildMusic::Render(float *interleavedStereo, std::uint32_t frames)
{
    if (!interleavedStereo || frames == 0) return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) return;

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
                    AllNotesOffLocked(false);
                    nextEvent_ = 0;
                    tempo_ = DefaultTempo;
                    tickPosition_ = 0.0;
                    for (Channel &channel : channels_) channel = Channel{};
                } else
                {
                    playing_ = false;
                    AllNotesOffLocked(false);
                }
                continue;
            }
            const double samplesToTarget = std::ceil((targetTick - tickPosition_) / ticksPerSample);
            const std::uint32_t samples = samplesToTarget < 1.0 ? 1u
                : (samplesToTarget > static_cast<double>(chunk) ? chunk : static_cast<std::uint32_t>(samplesToTarget));
            chunk = std::min(chunk, samples);
        }

        RenderSynthLocked(interleavedStereo + static_cast<std::size_t>(done) * 2, chunk);
        if (sequencing)
        {
            tickPosition_ += static_cast<double>(chunk) * ticksPerSample;
            playedFrames_ += chunk;
        }
        done += chunk;
    }
}
