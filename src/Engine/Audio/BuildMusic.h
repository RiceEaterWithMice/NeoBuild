#pragma once

#include "../Core/BuildExport.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// Standard MIDI File player with a small built-in polyphonic software synth.
// It needs no system MIDI device or sound font, so music sounds the same on
// every platform. When the FluidSynth library and a sound font are available the
// same sequencer drives FluidSynth instead, which sounds like real General MIDI. Timbres are simple band-limited waveforms chosen per General
// MIDI program family; channel 10 plays synthesized drums.
class BuildFluidSynth;

class BUILD_ENGINE_API BuildMusic
{
public:
    BuildMusic();
    ~BuildMusic();

    BuildMusic(const BuildMusic &) = delete;
    BuildMusic &operator=(const BuildMusic &) = delete;

    void Initialize(std::uint32_t sampleRate);

    // Routes music through FluidSynth using the given .sf2/.sf3 file. Returns
    // false, with the reason in `error`, when the library or file is unusable;
    // the built-in synth stays active in that case.
    bool EnableSoundFont(const std::string &path, std::string *error = nullptr);
    void DisableSoundFont();
    bool IsUsingSoundFont() const;
    // Picks a sound font from the BUILD_SOUNDFONT environment variable, then the
    // first .sf2/.sf3 in `directories`, then common system locations, and enables
    // it. `message` receives what was chosen or why nothing was.
    bool EnableDefaultSoundFont(const std::vector<std::string> &directories = {},
                                std::string *message = nullptr);
    void Shutdown() noexcept;

    // Parses and starts a Standard MIDI File (format 0, 1 or 2; PPQN timing).
    // The data is copied; the caller's buffer may be released afterwards.
    bool Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error = nullptr);
    void Stop();
    void Pause();
    void Resume();
    bool IsPlaying() const;
    bool IsPaused() const;

    void SetLoop(bool loop);
    bool GetLoop() const;
    // 0..255.
    void SetVolume(std::int32_t volume);
    std::int32_t GetVolume() const;
    std::uint64_t GetPositionMilliseconds() const;

    // Total length of a MIDI file image in bytes, found by walking its chunks.
    // Returns 0 when the data is not a MIDI file. Useful for callers that hold
    // a pointer to a song without knowing its size.
    static std::size_t MeasureMidi(const std::uint8_t *data, std::size_t maximumSize) noexcept;

    // Adds the music mix into `interleavedStereo` (does not clear it).
    void Render(float *interleavedStereo, std::uint32_t frames);

private:
    struct Event
    {
        std::uint64_t tick = 0;
        std::uint8_t status = 0;
        std::uint8_t data1 = 0;
        std::uint8_t data2 = 0;
        std::uint32_t tempo = 0; // microseconds per quarter note; non-zero for tempo events
    };

    struct Channel
    {
        std::uint8_t program = 0;
        std::uint8_t volume = 100;
        std::uint8_t expression = 127;
        std::uint8_t pan = 64;
        std::uint16_t bend = 8192;
        bool sustain = false;
    };

    enum class Stage : std::uint8_t
    {
        Attack,
        Decay,
        Release
    };

    struct SynthVoice
    {
        bool active = false;
        bool drum = false;
        bool sustained = false; // note released while the pedal was down
        std::uint8_t channel = 0;
        std::uint8_t note = 0;
        float velocity = 0.0f;
        float phase = 0.0f;
        float frequency = 0.0f;
        float sweep = 1.0f;     // per-sample frequency multiplier for drum sweeps
        float level = 0.0f;
        float sustainLevel = 0.0f;
        float attackRate = 0.0f;
        float decayRate = 0.0f;
        float releaseRate = 0.0f;
        std::uint8_t waveform = 0;
        std::uint8_t drumKind = 0;
        std::uint32_t noise = 1;
        float filter = 0.0f;
        Stage stage = Stage::Attack;
        std::uint64_t age = 0;
    };

    static constexpr std::size_t MaximumVoices = 32;

    bool ParseLocked(const std::uint8_t *midi, std::size_t size, std::string *error);
    void ResetPlaybackLocked();
    void DispatchLocked(const Event &event);
    void NoteOnLocked(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity);
    void NoteOffLocked(std::uint8_t channel, std::uint8_t note);
    void AllNotesOffLocked(bool immediate);
    void ControllerLocked(std::uint8_t channel, std::uint8_t controller, std::uint8_t value);
    SynthVoice *AllocateVoiceLocked();
    void StartDrumLocked(SynthVoice &voice, std::uint8_t note);
    void RenderSynthLocked(float *mix, std::uint32_t frames);
    float RenderVoiceSample(SynthVoice &voice, float &panLeft, float &panRight);

    mutable std::mutex mutex_;
    std::unique_ptr<BuildFluidSynth> fluid_;
    std::uint32_t sampleRate_ = 44100;
    bool initialized_ = false;

    std::vector<Event> events_;
    std::uint64_t endTick_ = 0;
    std::size_t nextEvent_ = 0;
    std::uint32_t division_ = 480;
    std::uint32_t tempo_ = 500000;
    double tickPosition_ = 0.0;
    std::uint64_t playedFrames_ = 0;
    bool playing_ = false;
    bool paused_ = false;
    bool loop_ = false;
    std::int32_t volume_ = 255;

    std::array<Channel, 16> channels_{};
    std::array<SynthVoice, MaximumVoices> voices_{};
    std::uint64_t voiceClock_ = 0;
};
