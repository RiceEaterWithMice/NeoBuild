/**
 * @file BuildAudio.h
 * @brief Coordinates sound playback and music through the engine audio backend.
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
 * @brief Stores the build audio options data used by this part of NeoBuild.
 */
struct BuildAudioOptions
{
    std::uint32_t mixRate = 44100;
    std::uint32_t maxVoices = 32;
};

// Per-voice playback parameters. Volume and pan values use the BUILD sound
// convention of 0..255; pitch is in cents (1200 = one octave).
/**
 * @brief Stores the build voice params data used by this part of NeoBuild.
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
 * @brief Coordinates sound playback and music through the engine audio backend.
 */
class BUILD_ENGINE_API BuildAudio : public BuildModule
{
public:
    using VoiceFinishedCallback = std::function<void(std::uint64_t userData)>;

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildAudio();
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildAudio() override;

    // Both must be called before Initialize().
    /**
     * @brief Sets the options to the value supplied by the caller.
     * @param options The options value used by this operation.
     */
    void SetOptions(const BuildAudioOptions &options);
    /**
     * @brief Handles configure backend for this object.
     * @param backend The backend value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConfigureBackend(std::unique_ptr<BuildAudioBackend> backend);

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    // True when a real output device was opened. When false the engine runs
    // silently; Render() still works for tests and offline mixing.
    /**
     * @brief Checks whether device open is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsDeviceOpen() const noexcept;
    /**
     * @brief Returns the current device error.
     * @return Reference to the current device error.
     */
    const std::string &GetDeviceError() const noexcept { return deviceError_; }
    /**
     * @brief Returns the current mix rate.
     * @return The mix rate value.
     */
    std::uint32_t GetMixRate() const noexcept { return mixRate_; }

    // Sound assets.
    /**
     * @brief Adds sound to the collection managed by this object.
     * @param sound The sound value used by this operation.
     * @return The add sound value.
     */
    BuildSoundId AddSound(BuildSound sound);
    /**
     * @brief Loads sound from the configured game data.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The load sound value.
     */
    BuildSoundId LoadSound(const std::uint8_t *data, std::size_t size, std::string *error = nullptr);
    /**
     * @brief Loads sound file from the configured game data.
     * @param name Name of the item to find.
     * @param error Receives a readable explanation if the operation fails.
     * @return The load sound file value.
     */
    BuildSoundId LoadSoundFile(const std::string &name, std::string *error = nullptr);
    /**
     * @brief Loads raw sound from the configured game data.
     * @param data Data buffer used by this operation.
     * @param size The size value used by this operation.
     * @param sampleRate The sample rate value used by this operation.
     * @return The load raw sound value.
     */
    BuildSoundId LoadRawSound(const std::uint8_t *data, std::size_t size, std::uint32_t sampleRate);
    /**
     * @brief Handles unload sound for this object.
     * @param id The id value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UnloadSound(BuildSoundId id);
    /**
     * @brief Returns the current sound.
     * @param id The id value used by this operation.
     * @return The sound value.
     */
    std::shared_ptr<const BuildSound> GetSound(BuildSoundId id) const;

    // Voices. Play() returns a positive handle, 0 when every voice is busy with
    // equal or higher priority, or a negative value for an invalid sound id.
    /**
     * @brief Handles play for this object.
     * @param id The id value used by this operation.
     * @param params The params value used by this operation.
     * @return The play value.
     */
    BuildVoiceHandle Play(BuildSoundId id, const BuildVoiceParams &params = {});
    /**
     * @brief Handles stop for this object.
     * @param handle The handle value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Stop(BuildVoiceHandle handle);
    /**
     * @brief Handles stop all for this object.
     */
    void StopAll();
    /**
     * @brief Checks whether active is true.
     * @param handle The handle value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsActive(BuildVoiceHandle handle) const;
    /**
     * @brief Returns the current active voice count.
     * @return The active voice count value.
     */
    std::uint32_t GetActiveVoiceCount() const;
    // A limit of zero disables playback. Lowering the limit fades out the
    // lowest-priority voices until the active count fits the new limit.
    /**
     * @brief Returns the current maximum voices.
     * @return The maximum voices value.
     */
    std::uint32_t GetMaximumVoices() const;
    /**
     * @brief Sets the maximum voices to the value supplied by the caller.
     * @param maximumVoices The maximum voices value used by this operation.
     */
    void SetMaximumVoices(std::uint32_t maximumVoices);
    // Pure query: reports whether Play() at this priority would get a voice.
    /**
     * @brief Checks whether voice available is true.
     * @param priority Priority used when choosing which sound to play.
     * @return true when the condition is met; otherwise false.
     */
    bool IsVoiceAvailable(std::int32_t priority) const;

    /**
     * @brief Sets the pan to the value supplied by the caller.
     * @param handle The handle value used by this operation.
     * @param volume Playback volume.
     * @param left The left value used by this operation.
     * @param right The right value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetPan(BuildVoiceHandle handle, std::int32_t volume, std::int32_t left, std::int32_t right);
    /**
     * @brief Sets the pitch to the value supplied by the caller.
     * @param handle The handle value used by this operation.
     * @param cents The cents value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetPitch(BuildVoiceHandle handle, std::int32_t cents);
    /**
     * @brief Sets the frequency to the value supplied by the caller.
     * @param handle The handle value used by this operation.
     * @param hertz The hertz value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetFrequency(BuildVoiceHandle handle, std::uint32_t hertz);
    // angle uses BUILD units (2048 per turn, 0 = straight ahead, 512 = right).
    /**
     * @brief Handles pan3 d for this object.
     * @param handle The handle value used by this operation.
     * @param angle Direction in Build's angle units.
     * @param distance The distance value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Pan3D(BuildVoiceHandle handle, std::int32_t angle, std::int32_t distance);
    /**
     * @brief Handles compute pan3 d for this object.
     * @param angle Direction in Build's angle units.
     * @param distance The distance value used by this operation.
     * @param volume Playback volume.
     * @param left The left value used by this operation.
     * @param right The right value used by this operation.
     */
    static void ComputePan3D(std::int32_t angle, std::int32_t distance,
                             std::int32_t &volume, std::int32_t &left, std::int32_t &right) noexcept;

    // Master controls, 0..255.
    /**
     * @brief Sets the master volume to the value supplied by the caller.
     * @param volume Playback volume.
     */
    void SetMasterVolume(std::int32_t volume);
    /**
     * @brief Returns the current master volume.
     * @return The master volume value.
     */
    std::int32_t GetMasterVolume() const;
    /**
     * @brief Sets the reverse stereo to the value supplied by the caller.
     * @param reverse The reverse value used by this operation.
     */
    void SetReverseStereo(bool reverse);
    /**
     * @brief Returns the current reverse stereo.
     * @return true when the operation succeeds; otherwise false.
     */
    bool GetReverseStereo() const;
    // Amount 0..255 (0 disables); delay in milliseconds 0..255.
    /**
     * @brief Sets the reverb to the value supplied by the caller.
     * @param amount The amount value used by this operation.
     */
    void SetReverb(std::int32_t amount);
    /**
     * @brief Returns the current reverb.
     * @return The reverb value.
     */
    std::int32_t GetReverb() const;
    /**
     * @brief Sets the reverb delay to the value supplied by the caller.
     * @param milliseconds The milliseconds value used by this operation.
     */
    void SetReverbDelay(std::int32_t milliseconds);
    /**
     * @brief Returns the current reverb delay.
     * @return The reverb delay value.
     */
    std::int32_t GetReverbDelay() const;
    /**
     * @brief Returns the current max reverb delay.
     * @return The max reverb delay value.
     */
    static constexpr std::int32_t GetMaxReverbDelay() noexcept { return 255; }

    /**
     * @brief Sets the voice finished callback to the value supplied by the caller.
     * @param callback The callback value used by this operation.
     */
    void SetVoiceFinishedCallback(VoiceFinishedCallback callback);
    // Delivers queued voice-finished callbacks. Call once per frame.
    /**
     * @brief Updates this object's state using the elapsed time.
     */
    void Update();

    /**
     * @brief Handles music for this object.
     * @return Reference to the current music.
     */
    BuildMusic &Music() noexcept { return music_; }
    /**
     * @brief Handles music for this object.
     * @return Reference to the current music.
     */
    const BuildMusic &Music() const noexcept { return music_; }

    // Mixes `frames` interleaved stereo float frames. Called by the backend on
    // its device thread; also usable directly for offline rendering.
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param interleavedStereo The interleaved stereo value used by this operation.
     * @param frames The frames value used by this operation.
     */
    void Render(float *interleavedStereo, std::uint32_t frames);

private:
    /**
     * @brief Stores the voice data used by this part of NeoBuild.
     */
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

    /**
     * @brief Handles play locked for this object.
     * @param id The id value used by this operation.
     * @param params The params value used by this operation.
     * @return The play locked value.
     */
    BuildVoiceHandle PlayLocked(BuildSoundId id, const BuildVoiceParams &params);
    /**
     * @brief Finds voice locked using the supplied value.
     * @param handle The handle value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    Voice *FindVoiceLocked(BuildVoiceHandle handle);
    /**
     * @brief Finds voice locked using the supplied value.
     * @param handle The handle value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Voice *FindVoiceLocked(BuildVoiceHandle handle) const;
    /**
     * @brief Handles count live voices locked for this object.
     * @return The count live voices locked value.
     */
    std::size_t CountLiveVoicesLocked() const;
    /**
     * @brief Finds steal candidate locked using the supplied value.
     * @param priority Priority used when choosing which sound to play.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    Voice *FindStealCandidateLocked(std::int32_t priority);
    /**
     * @brief Starts stop locked.
     * @param voice The voice value used by this operation.
     */
    void BeginStopLocked(Voice &voice);
    /**
     * @brief Handles refresh gains locked for this object.
     */
    void RefreshGainsLocked();
    /**
     * @brief Handles render voices locked for this object.
     * @param mix The mix value used by this operation.
     * @param frames The frames value used by this operation.
     */
    void RenderVoicesLocked(float *mix, std::uint32_t frames);
    /**
     * @brief Applies reverb locked to the current object or world.
     * @param mix The mix value used by this operation.
     * @param frames The frames value used by this operation.
     */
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
