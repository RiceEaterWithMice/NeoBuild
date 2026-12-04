/**
 * @file BuildAudio.h
 * @brief Defines sound sample loading, voice mixing, spatial panning and music control.
 */
#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"
#include "BuildAudioBackend.h"
#include "BuildMusic.h"
#include "BuildSound.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using BuildSoundId = std::int32_t;     // >= 0 when valid
using BuildVoiceHandle = std::int32_t; // > 0 when valid

/**
 * @brief Stores master, music and sound volume settings, voice limits and audio effects.
 */

struct BuildAudioOptions
{
    std::uint32_t mixRate = 44100;
    std::uint32_t maxVoices = 32;
};

// Per-voice playback parameters. Volume and pan values use the BUILD sound
// convention of 0..255; pitch is in cents (1200 = one octave).
/**
 * @brief Stores the volume, pitch, priority, panning and position settings for one sound voice.
 */

struct BuildVoiceParams
{
    std::int32_t volume = 255;
    std::int32_t left = 255;
    std::int32_t right = 255;
    std::int32_t pitchCents = 0;
    std::int32_t priority = 0;
    bool loop = false;
    std::uint32_t loopStartFrame = 0;
    std::uint32_t loopEndFrame = 0; // 0 selects the end of the sound
    std::uint64_t userData = 0;
};

// Sound effects mixer and music player. All mixing is done in software, so
// behavior is identical on every platform and with every output backend.
//
// Threading: the public methods may be called from the game thread while the
// backend's device thread calls Render(). One internal mutex guards the voice
// list. Voice-finished callbacks are queued and delivered from Update() on the
// caller's thread, never from the device thread.
/**
 * @brief Owns sound samples and active voices, mixes their output and controls music playback.
 */

class BUILD_ENGINE_API BuildAudio : public BuildModule
{
public:
    using VoiceFinishedCallback = std::function<void(std::uint64_t userData)>;

    BuildAudio();
    ~BuildAudio() override;

    // Both must be called before Initialize().
    void SetOptions(const BuildAudioOptions &options);
    /**
     * @brief Replaces the audio output backend before the audio service is initialized.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ConfigureBackend(std::unique_ptr<BuildAudioBackend> backend);

    /**
     * @brief Opens the configured audio backend and prepares the sound voice mixer.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Stops active voices, closes the audio backend and releases loaded sound data.
     */

    void Shutdown() noexcept override;

    // True when a real output device was opened. When false the engine runs
    // silently; Render() still works for tests and offline mixing.
    bool IsDeviceOpen() const noexcept;
    const std::string &GetDeviceError() const noexcept { return deviceError_; }
    std::uint32_t GetMixRate() const noexcept { return mixRate_; }

    // Sound assets.
    /**
     * @brief Adds decoded PCM sample data to the sound bank and returns its sound ID.
     */

    BuildSoundId AddSound(BuildSound sound);
    /**
     * @brief Decodes the supplied WAV or VOC data and adds the resulting sample to the sound bank.
     * @param data Data buffer used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     */

    BuildSoundId LoadSound(const std::uint8_t *data, std::size_t size, std::string *error = nullptr);
    /**
     * @brief Reads and decodes a sound file from the game data folder or mounted GRP archives.
     * @param name Name of the item to find.
     * @param error Receives a readable explanation if the operation fails.
     */

    BuildSoundId LoadSoundFile(const std::string &name, std::string *error = nullptr);
    /**
     * @brief Adds raw unsigned 8-bit sample data at the supplied sample rate.
     * @param data Data buffer used by this operation.
     */

    BuildSoundId LoadRawSound(const std::uint8_t *data, std::size_t size, std::uint32_t sampleRate);
    /**
     * @brief Removes a sound sample from the sound bank when it is no longer needed.
     * @return true when the operation succeeds; otherwise false.
     */

    bool UnloadSound(BuildSoundId id);
    std::shared_ptr<const BuildSound> GetSound(BuildSoundId id) const;

    // Voices. Play() returns a positive handle, 0 when every voice is busy with
    // equal or higher priority, or a negative value for an invalid sound id.
    /**
     * @brief Starts a sound voice using the requested priority, pitch, volume and spatial settings.
     */

    BuildVoiceHandle Play(BuildSoundId id, const BuildVoiceParams &params = {});
    /**
     * @brief Stops the voice identified by its handle.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Stop(BuildVoiceHandle handle);
    /**
     * @brief Stops every active sound voice.
     */

    void StopAll();
    bool IsActive(BuildVoiceHandle handle) const;
    std::uint32_t GetActiveVoiceCount() const;
    // A limit of zero disables playback. Lowering the limit fades out the
    // lowest-priority voices until the active count fits the new limit.
    std::uint32_t GetMaximumVoices() const;
    void SetMaximumVoices(std::uint32_t maximumVoices);
    // Pure query: reports whether Play() at this priority would get a voice.
    bool IsVoiceAvailable(std::int32_t priority) const;

    /**
     * @brief Changes the stereo balance of an active sound voice.
     * @param volume Playback volume.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetPan(BuildVoiceHandle handle, std::int32_t volume, std::int32_t left, std::int32_t right);
    /**
     * @brief Changes the pitch of an active sound voice in cents.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetPitch(BuildVoiceHandle handle, std::int32_t cents);
    /**
     * @brief Sets the playback frequency of an active sound voice.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetFrequency(BuildVoiceHandle handle, std::uint32_t hertz);
    // angle uses BUILD units (2048 per turn, 0 = straight ahead, 512 = right).
    /**
     * @brief Calculates left and right channel levels from the sound angle and distance.
     * @param angle Direction in Build's angle units.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Pan3D(BuildVoiceHandle handle, std::int32_t angle, std::int32_t distance);
    static void ComputePan3D(std::int32_t angle, std::int32_t distance,
                             std::int32_t &volume, std::int32_t &left, std::int32_t &right) noexcept;

    // Master controls, 0..255.
    /**
     * @brief Sets the master output volume applied to the mixed audio.
     * @param volume Playback volume.
     */

    void SetMasterVolume(std::int32_t volume);
    std::int32_t GetMasterVolume() const;
    /**
     * @brief Swaps the left and right output channels when reverse stereo is enabled.
     */

    void SetReverseStereo(bool reverse);
    bool GetReverseStereo() const;
    // Amount 0..255 (0 disables); delay in milliseconds 0..255.
    /**
     * @brief Sets the amount of reverb applied to the mixed sound output.
     */

    void SetReverb(std::int32_t amount);
    std::int32_t GetReverb() const;
    /**
     * @brief Sets the delay used by the audio reverb effect.
     */

    void SetReverbDelay(std::int32_t milliseconds);
    std::int32_t GetReverbDelay() const;
    static constexpr std::int32_t GetMaxReverbDelay() noexcept { return 255; }

    /**
     * @brief Sets the callback called when a sound voice reaches the end of playback.
     */

    void SetVoiceFinishedCallback(VoiceFinishedCallback callback);
    // Delivers queued voice-finished callbacks. Call once per frame.
    /**
     * @brief Updates voice state and advances sound playback before the next mix.
     */

    void Update();

    BuildMusic &Music() noexcept { return music_; }
    const BuildMusic &Music() const noexcept { return music_; }

    // Mixes `frames` interleaved stereo float frames. Called by the backend on
    // its device thread; also usable directly for offline rendering.
    /**
     * @brief Mixes active sound voices and music into the supplied interleaved stereo buffer.
     */

    void Render(float *interleavedStereo, std::uint32_t frames);

private:
    struct Voice
    {
        BuildVoiceHandle handle = 0;
        std::shared_ptr<const BuildSound> sound;
        double position = 0.0;      // in source frames
        double pitchRatio = 1.0;
        float gainLeft = 0.0f;
        float gainRight = 0.0f;
        float targetLeft = 0.0f;
        float targetRight = 0.0f;
        std::int32_t volume = 255;
        std::int32_t left = 255;
        std::int32_t right = 255;
        std::int32_t priority = 0;
        bool loop = false;
        std::uint32_t loopStart = 0;
        std::uint32_t loopEnd = 0;
        std::uint64_t userData = 0;
        bool stopping = false; // fading out; counts as inactive
    };

    BuildVoiceHandle PlayLocked(BuildSoundId id, const BuildVoiceParams &params);
    Voice *FindVoiceLocked(BuildVoiceHandle handle);
    const Voice *FindVoiceLocked(BuildVoiceHandle handle) const;
    std::size_t CountLiveVoicesLocked() const;
    Voice *FindStealCandidateLocked(std::int32_t priority);
    void BeginStopLocked(Voice &voice);
    void RefreshGainsLocked();
    void RenderVoicesLocked(float *mix, std::uint32_t frames);
    void ApplyReverbLocked(float *mix, std::uint32_t frames);

    BuildAudioOptions options_;
    std::unique_ptr<BuildAudioBackend> backend_;
    std::string deviceError_;
    std::uint32_t mixRate_ = 44100;
    bool deviceOpen_ = false;

    mutable std::mutex mutex_;
    std::vector<std::shared_ptr<const BuildSound>> sounds_;
    std::vector<Voice> voices_;
    std::vector<std::uint64_t> finished_;
    VoiceFinishedCallback finishedCallback_;
    BuildVoiceHandle nextHandle_ = 1;

    std::int32_t masterVolume_ = 255;
    bool reverseStereo_ = false;
    std::int32_t reverbAmount_ = 0;
    std::int32_t reverbDelayMs_ = 0;
    std::vector<float> reverbBuffer_;
    std::size_t reverbPosition_ = 0;

    BuildMusic music_;
    std::vector<float> scratch_;
};
