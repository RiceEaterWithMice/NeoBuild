/**
 * @file BuildMusic.h
 * @brief Plays and controls music tracks used by a game module.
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
 * @brief Provides the build music operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildMusic
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildMusic();
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildMusic();
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildMusic(const BuildMusic &) = delete;
    BuildMusic &operator=(const BuildMusic &) = delete;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param sampleRate The sample rate value used by this operation.
     */
    void Initialize(std::uint32_t sampleRate);
    /**
     * @brief Handles enable sound font for this object.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EnableSoundFont(const std::string &path, std::string *error = nullptr);
    /**
     * @brief Handles disable sound font for this object.
     */
    void DisableSoundFont();
    /**
     * @brief Checks whether using sound font is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsUsingSoundFont() const;
    /**
     * @brief Checks whether synth available is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsSynthAvailable() const;
    /**
     * @brief Handles enable default sound font for this object.
     * @param directories The directories value used by this operation.
     * @param message The message value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EnableDefaultSoundFont(const std::vector<std::string> &directories = {},
                                std::string *message = nullptr);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;

    /**
     * @brief Handles play for this object.
     * @param midi The midi value used by this operation.
     * @param size The size value used by this operation.
     * @param loop The loop value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Play(const std::uint8_t *midi, std::size_t size, bool loop, std::string *error = nullptr);
    /**
     * @brief Handles stop for this object.
     */
    void Stop();
    /**
     * @brief Handles pause for this object.
     */
    void Pause();
    /**
     * @brief Handles resume for this object.
     */
    void Resume();
    /**
     * @brief Checks whether playing is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPlaying() const;
    /**
     * @brief Checks whether paused is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPaused() const;
    /**
     * @brief Sets the loop to the value supplied by the caller.
     * @param loop The loop value used by this operation.
     */
    void SetLoop(bool loop);
    /**
     * @brief Returns the current loop.
     * @return true when the operation succeeds; otherwise false.
     */
    bool GetLoop() const;
    /**
     * @brief Sets the volume to the value supplied by the caller.
     * @param volume Playback volume.
     */
    void SetVolume(std::int32_t volume);
    /**
     * @brief Returns the current volume.
     * @return The volume value.
     */
    std::int32_t GetVolume() const;
    /**
     * @brief Returns the current position milliseconds.
     * @return The position milliseconds value.
     */
    std::uint64_t GetPositionMilliseconds() const;
    /**
     * @brief Handles measure midi for this object.
     * @param data Data buffer used by this operation.
     * @param maximumSize The maximum size value used by this operation.
     * @return The measure midi value.
     */
    static std::size_t MeasureMidi(const std::uint8_t *data, std::size_t maximumSize) noexcept;
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param interleavedStereo The interleaved stereo value used by this operation.
     * @param frames The frames value used by this operation.
     */
    void Render(float *interleavedStereo, std::uint32_t frames);

private:
    /**
     * @brief Stores the event data used by this part of NeoBuild.
     */
    struct Event
    {
        std::uint64_t tick = 0;
        std::uint8_t status = 0;
        std::uint8_t data1 = 0;
        std::uint8_t data2 = 0;
        std::uint32_t tempo = 0;
    };

    /**
     * @brief Handles parse locked for this object.
     * @param midi The midi value used by this operation.
     * @param size The size value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ParseLocked(const std::uint8_t *midi, std::size_t size, std::string *error);
    /**
     * @brief Handles reset playback locked for this object.
     */
    void ResetPlaybackLocked();
    /**
     * @brief Handles dispatch locked for this object.
     * @param event Input event received from the host.
     */
    void DispatchLocked(const Event &event);
    /**
     * @brief Handles all notes off locked for this object.
     * @param immediate The immediate value used by this operation.
     */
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
