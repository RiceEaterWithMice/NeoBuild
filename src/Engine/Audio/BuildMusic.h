/**
 * @file BuildMusic.h
 * @brief Defines MIDI music playback and its connection to the FluidSynth synthesizer.
 */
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

/**
 * @brief Parses MIDI tracks and schedules their note and controller events through FluidSynth.
 */

class BUILD_ENGINE_API BuildMusic
{
public:
    BuildMusic();
    ~BuildMusic();
    BuildMusic(const BuildMusic &) = delete;
    BuildMusic &operator=(const BuildMusic &) = delete;

    /**
     * @brief Sets the sample rate used when MIDI events are rendered.
     */

    void Initialize(std::uint32_t sampleRate);
    /**
     * @brief Loads the supplied SoundFont and enables MIDI playback.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool EnableSoundFont(const std::string &path, std::string *error = nullptr);
    /**
     * @brief Stops MIDI playback and releases the active SoundFont.
     */

    void DisableSoundFont();
    bool IsUsingSoundFont() const;
    bool IsSynthAvailable() const;
    /**
     * @brief Searches the supplied folders for a SoundFont and loads the first usable one.
     * @return true when the operation succeeds; otherwise false.
     */

    bool EnableDefaultSoundFont(const std::vector<std::string> &directories = {},
                                std::string *message = nullptr);
    /**
     * @brief Stops music playback and releases MIDI playback resources.
     */

    void Shutdown() noexcept;

    /**
     * @brief Reads a MIDI stream and starts playback with the requested loop setting.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error = nullptr);
    /**
     * @brief Stops the current song and clears its pending MIDI events.
     */

    void Stop();
    /**
     * @brief Pauses MIDI playback without discarding the current song position.
     */

    void Pause();
    /**
     * @brief Continues playback from the saved MIDI position.
     */

    void Resume();
    bool IsPlaying() const;
    bool IsPaused() const;
    void SetLoop(bool loop);
    bool GetLoop() const;
    void SetVolume(std::int32_t volume);
    std::int32_t GetVolume() const;
    std::uint64_t GetPositionMilliseconds() const;
    static std::size_t MeasureMidi(const std::uint8_t *data, std::size_t maximumSize) noexcept;
    /**
     * @brief Renders the pending MIDI events and mixes synthesizer output into the stereo buffer.
     */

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
