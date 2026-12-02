#pragma once

#include "../Core/BuildExport.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// Standard MIDI File player. All MIDI synthesis is performed by FluidSynth;
// no internal or alternative synthesizer is provided.
class BuildFluidSynth;

class BUILD_ENGINE_API BuildMusic
{
public:
    BuildMusic();
    ~BuildMusic();
    BuildMusic(const BuildMusic &) = delete;
    BuildMusic &operator=(const BuildMusic &) = delete;

    void Initialize(std::uint32_t sampleRate);
    bool EnableSoundFont(const std::string &path, std::string *error = nullptr);
    void DisableSoundFont();
    bool IsUsingSoundFont() const;
    bool IsSynthAvailable() const;
    bool EnableDefaultSoundFont(const std::vector<std::string> &directories = {},
                                std::string *message = nullptr);
    void Shutdown() noexcept;

    bool Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error = nullptr);
    void Stop();
    void Pause();
    void Resume();
    bool IsPlaying() const;
    bool IsPaused() const;
    void SetLoop(bool loop);
    bool GetLoop() const;
    void SetVolume(std::int32_t volume);
    std::int32_t GetVolume() const;
    std::uint64_t GetPositionMilliseconds() const;
    static std::size_t MeasureMidi(const std::uint8_t *data, std::size_t maximumSize) noexcept;
    void Render(float *interleavedStereo, std::uint32_t frames);

private:
    struct Event
    {
        std::uint64_t tick = 0;
        std::uint8_t status = 0;
        std::uint8_t data1 = 0;
        std::uint8_t data2 = 0;
        std::uint32_t tempo = 0;
    };

    bool ParseLocked(const std::uint8_t *midi, std::size_t size, std::string *error);
    void ResetPlaybackLocked();
    void DispatchLocked(const Event &event);
    void AllNotesOffLocked(bool immediate);

    mutable std::mutex mutex_;
    std::unique_ptr<BuildFluidSynth> fluid_;
    std::string synthError_;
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
};
