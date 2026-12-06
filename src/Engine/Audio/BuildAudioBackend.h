#pragma once

#include "../Core/BuildExport.h"
#include "BuildSound.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct BuildAudioBackendVoice
{
    std::int32_t handle = 0;
    std::shared_ptr<const BuildSound> sound;
    float gainLeft = 0.0f;
    float gainRight = 0.0f;
    float pitchRatio = 1.0f;
    bool loop = false;
    std::uint32_t loopStartFrame = 0;
    std::uint32_t loopEndFrame = 0;
};

struct BuildAudioBackendState
{
    std::vector<BuildAudioBackendVoice> voices;
    std::int32_t reverbAmount = 0;
    std::int32_t reverbDelayMs = 0;
    bool paused = false;
};

// Output device abstraction. A backend can either pull a mixed stereo stream
// or manage independent voices when it supports native voice playback.
class BUILD_ENGINE_API BuildAudioBackend
{
public:
    using RenderCallback = std::function<void(float *interleavedStereo, std::uint32_t frames)>;

    virtual ~BuildAudioBackend() = default;

    virtual bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) = 0;
    virtual void Close() noexcept = 0;
    virtual std::uint32_t GetSampleRate() const noexcept = 0;
    virtual const char *GetName() const noexcept = 0;

    virtual bool UsesNativeVoices() const noexcept { return false; }
    virtual bool HasEfxReverb() const noexcept { return false; }
    virtual void SubmitVoiceState(const BuildAudioBackendState &state) { (void)state; }
    virtual void CollectFinishedVoices(std::vector<std::int32_t> &handles) { (void)handles; }
};

// No device. The mixer only advances when a caller invokes BuildAudio::Render().
// Used for headless runs and tests.
class BUILD_ENGINE_API BuildNullAudioBackend final : public BuildAudioBackend
{
public:
    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    const char *GetName() const noexcept override { return "null"; }

private:
    std::uint32_t sampleRate_ = 0;
};

// OpenAL Soft uses one source for each mono game voice. Stereo assets use a
// paired set of mono sources so their original left/right samples are kept.
class BUILD_ENGINE_API BuildOpenALAudioBackend final : public BuildAudioBackend
{
public:
    BuildOpenALAudioBackend();
    ~BuildOpenALAudioBackend() override;

    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override;
    const char *GetName() const noexcept override { return "openal-soft"; }
    bool UsesNativeVoices() const noexcept override { return true; }
    bool HasEfxReverb() const noexcept override;
    void SubmitVoiceState(const BuildAudioBackendState &state) override;
    void CollectFinishedVoices(std::vector<std::int32_t> &handles) override;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

#if defined(BUILD_ENGINE_HAS_SDL2)
// SDL2 audio device in callback mode.
class BUILD_ENGINE_API BuildSdlAudioBackend final : public BuildAudioBackend
{
public:
    ~BuildSdlAudioBackend() override;

    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    const char *GetName() const noexcept override { return "sdl2"; }

private:
    static void DeviceCallback(void *user, std::uint8_t *stream, int length);

    RenderCallback render_;
    std::uint32_t deviceId_ = 0;
    std::uint32_t sampleRate_ = 0;
    bool ownsSubsystem_ = false;
};
#endif
