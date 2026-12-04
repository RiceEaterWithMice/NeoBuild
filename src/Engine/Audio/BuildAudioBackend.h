/**
 * @file BuildAudioBackend.h
 * @brief Defines the audio device interface and the null and SDL2 output backends.
 */
#pragma once

#include "../Core/BuildExport.h"

#include <cstdint>
#include <functional>
#include <string>

// Output device abstraction. The engine mixer produces interleaved stereo
// 32-bit float frames; a backend only has to pull them from the callback on
// whatever thread the device uses.
/**
 * @brief Defines how BuildAudio opens an output device and sends it mixed stereo samples.
 */

class BUILD_ENGINE_API BuildAudioBackend
{
public:
    using RenderCallback = std::function<void(float *interleavedStereo, std::uint32_t frames)>;

    virtual ~BuildAudioBackend() = default;

    /**
     * @brief Opens the audio output and stores the callback used to fill each audio buffer.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) = 0;
    /**
     * @brief Stops audio output and releases the device resources.
     */

    virtual void Close() noexcept = 0;
    virtual std::uint32_t GetSampleRate() const noexcept = 0;
    virtual const char *GetName() const noexcept = 0;
};

// No device. The mixer only advances when a caller invokes BuildAudio::Render().
// Used for headless runs and tests.
/**
 * @brief Runs the audio render callback without opening a physical device for headless use.
 */

class BUILD_ENGINE_API BuildNullAudioBackend final : public BuildAudioBackend
{
public:
    /**
     * @brief Opens the audio output and stores the callback used to fill each audio buffer.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    /**
     * @brief Stops audio output and releases the device resources.
     */

    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    const char *GetName() const noexcept override { return "null"; }

private:
    std::uint32_t sampleRate_ = 0;
};

#if defined(BUILD_ENGINE_HAS_SDL2)
// SDL2 audio device in callback mode.
/**
 * @brief Uses an SDL2 audio device to play the mixed stereo samples produced by BuildAudio.
 */

class BUILD_ENGINE_API BuildSdlAudioBackend final : public BuildAudioBackend
{
public:
    ~BuildSdlAudioBackend() override;

    /**
     * @brief Opens the audio output and stores the callback used to fill each audio buffer.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    /**
     * @brief Stops audio output and releases the device resources.
     */

    void Close() noexcept override;
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    const char *GetName() const noexcept override { return "sdl2"; }

private:
    /**
     * @brief Passes the SDL2 audio buffer to the mixer and fills it with stereo samples.
     */

    static void DeviceCallback(void *user, std::uint8_t *stream, int length);

    RenderCallback render_;
    std::uint32_t deviceId_ = 0;
    std::uint32_t sampleRate_ = 0;
    bool ownsSubsystem_ = false;
};
#endif
