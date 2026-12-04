/**
 * @file BuildAudioBackend.h
 * @brief Defines the audio device operations used by the shared audio system.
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
 * @brief Provides the build audio backend operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildAudioBackend
{
public:
    using RenderCallback = std::function<void(float *interleavedStereo, std::uint32_t frames)>;

    /**
     * @brief Releases the resources owned by this object.
     */
    virtual ~BuildAudioBackend() = default;

    /**
     * @brief Handles open for this object.
     * @param sampleRate The sample rate value used by this operation.
     * @param render The render value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) = 0;
    /**
     * @brief Handles close for this object.
     */
    virtual void Close() noexcept = 0;
    /**
     * @brief Returns the current sample rate.
     * @return The sample rate value.
     */
    virtual std::uint32_t GetSampleRate() const noexcept = 0;
    /**
     * @brief Returns the current name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    virtual const char *GetName() const noexcept = 0;
};

// No device. The mixer only advances when a caller invokes BuildAudio::Render().
// Used for headless runs and tests.
/**
 * @brief Provides the build null audio backend operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildNullAudioBackend final : public BuildAudioBackend
{
public:
    /**
     * @brief Handles open for this object.
     * @param sampleRate The sample rate value used by this operation.
     * @param render The render value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    /**
     * @brief Handles close for this object.
     */
    void Close() noexcept override;
    /**
     * @brief Returns the current sample rate.
     * @return The sample rate value.
     */
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    /**
     * @brief Returns the current name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const char *GetName() const noexcept override { return "null"; }

private:
    std::uint32_t sampleRate_ = 0;
};

#if defined(BUILD_ENGINE_HAS_SDL2)
// SDL2 audio device in callback mode.
/**
 * @brief Provides the build sdl audio backend operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildSdlAudioBackend final : public BuildAudioBackend
{
public:
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildSdlAudioBackend() override;

    /**
     * @brief Handles open for this object.
     * @param sampleRate The sample rate value used by this operation.
     * @param render The render value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Open(std::uint32_t sampleRate, RenderCallback render, std::string *error) override;
    /**
     * @brief Handles close for this object.
     */
    void Close() noexcept override;
    /**
     * @brief Returns the current sample rate.
     * @return The sample rate value.
     */
    std::uint32_t GetSampleRate() const noexcept override { return sampleRate_; }
    /**
     * @brief Returns the current name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const char *GetName() const noexcept override { return "sdl2"; }

private:
    /**
     * @brief Handles device callback for this object.
     * @param user The user value used by this operation.
     * @param stream The stream value used by this operation.
     * @param length The length value used by this operation.
     */
    static void DeviceCallback(void *user, std::uint8_t *stream, int length);

    RenderCallback render_;
    std::uint32_t deviceId_ = 0;
    std::uint32_t sampleRate_ = 0;
    bool ownsSubsystem_ = false;
};
#endif
