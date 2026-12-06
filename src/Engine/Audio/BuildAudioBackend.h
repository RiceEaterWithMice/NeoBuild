#pragma once

#include "../Core/BuildExport.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

// Output device abstraction. The engine mixer produces interleaved stereo
// 32-bit float frames; a backend only has to pull them from the callback on
// whatever thread the device uses.
class BUILD_ENGINE_API BuildAudioBackend
{
public:
    using RenderCallback = std::function<void(float *interleavedStereo, std::uint32_t frames)>;

    virtual ~BuildAudioBackend() = default;

    virtual bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) = 0;
    virtual void Close() noexcept = 0;
    virtual std::uint32_t GetSampleRate() const noexcept = 0;
    virtual const char *GetName() const noexcept = 0;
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

// OpenAL Soft output backend. The engine mixer supplies interleaved stereo
// frames, which this backend streams to the default OpenAL output device.
class BUILD_ENGINE_API BuildOpenALAudioBackend final : public BuildAudioBackend
{
public:
    BuildOpenALAudioBackend();
    ~BuildOpenALAudioBackend() override;

    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override;
    const char *GetName() const noexcept override { return "openal-soft"; }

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
