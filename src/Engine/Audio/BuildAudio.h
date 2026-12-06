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

struct BuildAudioOptions
{
    std::uint32_t mixRate = 44100;
    std::uint32_t maxVoices = 32;
};

// Per-voice playback parameters. Volume and pan values use the BUILD sound
// convention of 0..255; pitch is in cents (1200 = one octave).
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
class BUILD_ENGINE_API BuildAudio : public BuildModule
{
public:
    using VoiceFinishedCallback = std::function<void(std::uint64_t userData)>;

    BuildAudio();
    ~BuildAudio() override;

    // Both must be called before Initialize().
    void SetOptions(const BuildAudioOptions &options);
    bool ConfigureBackend(std::unique_ptr<BuildAudioBackend> backend);

    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;

    // True when a real output device was opened. When false the engine runs
    // silently; Render() still works for tests and offline mixing.
    bool IsDeviceOpen() const noexcept;
    bool UsesNativeVoiceBackend() const noexcept;
    bool HasEfxReverb() const noexcept;
    const std::string &GetDeviceError() const noexcept { return deviceError_; }
    std::uint32_t GetMixRate() const noexcept { return mixRate_; }

    // Sound assets.
    BuildSoundId AddSound(BuildSound sound);
    BuildSoundId LoadSound(const std::uint8_t *data, std::size_t size, std::string *error = nullptr);
    BuildSoundId LoadSoundFile(const std::string &name, std::string *error = nullptr);
    BuildSoundId LoadRawSound(const std::uint8_t *data, std::size_t size, std::uint32_t sampleRate);
    bool UnloadSound(BuildSoundId id);
    std::shared_ptr<const BuildSound> GetSound(BuildSoundId id) const;

    // Voices. Play() returns a positive handle, 0 when every voice is busy with
    // equal or higher priority, or a negative value for an invalid sound id.
    BuildVoiceHandle Play(BuildSoundId id, const BuildVoiceParams &params = {});
    bool Stop(BuildVoiceHandle handle);
    void StopAll();
    void Pause();
    void Resume();
    bool IsPaused() const;
    bool IsActive(BuildVoiceHandle handle) const;
    std::uint32_t GetActiveVoiceCount() const;
    // A limit of zero disables playback. Lowering the limit fades out the
    // lowest-priority voices until the active count fits the new limit.
    std::uint32_t GetMaximumVoices() const;
    void SetMaximumVoices(std::uint32_t maximumVoices);
    // Pure query: reports whether Play() at this priority would get a voice.
    bool IsVoiceAvailable(std::int32_t priority) const;

    bool SetPan(BuildVoiceHandle handle, std::int32_t volume, std::int32_t left, std::int32_t right);
    bool SetPitch(BuildVoiceHandle handle, std::int32_t cents);
    bool SetFrequency(BuildVoiceHandle handle, std::uint32_t hertz);
    // angle uses BUILD units (2048 per turn, 0 = straight ahead, 512 = right).
    bool Pan3D(BuildVoiceHandle handle, std::int32_t angle, std::int32_t distance);
    static void ComputePan3D(std::int32_t angle, std::int32_t distance,
                             std::int32_t &volume, std::int32_t &left, std::int32_t &right) noexcept;

    // Master controls, 0..255.
    void SetMasterVolume(std::int32_t volume);
    std::int32_t GetMasterVolume() const;
    void SetReverseStereo(bool reverse);
    bool GetReverseStereo() const;
    // Amount 0..255 (0 disables); delay in milliseconds 0..255.
    void SetReverb(std::int32_t amount);
    std::int32_t GetReverb() const;
    void SetReverbDelay(std::int32_t milliseconds);
    std::int32_t GetReverbDelay() const;
    static constexpr std::int32_t GetMaxReverbDelay() noexcept { return 255; }

    void SetVoiceFinishedCallback(VoiceFinishedCallback callback);
    // Delivers queued voice-finished callbacks. Call once per frame.
    void Update();

    BuildMusic &Music() noexcept { return music_; }
    const BuildMusic &Music() const noexcept { return music_; }

    // Mixes `frames` interleaved stereo float frames. Called by the backend on
    // its device thread; also usable directly for offline rendering.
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
    void SubmitBackendStateLocked();

    BuildAudioOptions options_;
    std::unique_ptr<BuildAudioBackend> backend_;
    std::string deviceError_;
    std::uint32_t mixRate_ = 44100;
    bool deviceOpen_ = false;
    bool paused_ = false;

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
