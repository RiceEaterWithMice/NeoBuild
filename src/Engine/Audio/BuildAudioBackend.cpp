/**
 * @file BuildAudioBackend.cpp
 * @brief Provides the audio device operations used by the shared audio system.
 */
#include "BuildAudioBackend.h"

#include <cstring>
#include <utility>

#if defined(BUILD_ENGINE_HAS_SDL2)
    #define SDL_MAIN_HANDLED
    #include <SDL.h>
#endif

bool BuildNullAudioBackend::Open(std::uint32_t sampleRate, RenderCallback render, std::string *error)
{
    (void)render;
    if (sampleRate == 0)
    {
        if (error) *error = "Audio sample rate must be non-zero";
        return false;
    }
    sampleRate_ = sampleRate;
    return true;
}

void BuildNullAudioBackend::Close() noexcept
{
    sampleRate_ = 0;
}

#if defined(BUILD_ENGINE_HAS_SDL2)

/**
 * @brief Handles ~build sdl audio backend for this part of NeoBuild.
 * @return The ~build sdl audio backend value.
 */
BuildSdlAudioBackend::~BuildSdlAudioBackend()
{
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    Close();
}

bool BuildSdlAudioBackend::Open(std::uint32_t sampleRate, RenderCallback render, std::string *error)
{
    if (deviceId_ != 0) return true;
    if (sampleRate == 0 || !render)
    {
        if (error) *error = "Invalid audio device configuration";
        return false;
    }

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0)
    {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        {
            if (error) *error = std::string("SDL audio init failed: ") + SDL_GetError();
            return false;
        }
        ownsSubsystem_ = true;
    }

    render_ = std::move(render);

    SDL_AudioSpec wanted;
    /**
     * @brief Handles sdl_zero for this part of NeoBuild.
     * @param wanted The wanted value used by this operation.
     * @return The sdl_zero value.
     */
    SDL_zero(wanted);
    wanted.freq = static_cast<int>(sampleRate);
    wanted.format = AUDIO_F32SYS;
    wanted.channels = 2;
    wanted.samples = 1024;
    wanted.callback = &BuildSdlAudioBackend::DeviceCallback;
    wanted.userdata = this;

    SDL_AudioSpec obtained;
    /**
     * @brief Handles sdl_zero for this part of NeoBuild.
     * @param obtained The obtained value used by this operation.
     * @return The sdl_zero value.
     */
    SDL_zero(obtained);
    // No allowed changes: SDL converts to the device format, so the mixer
    // always sees the rate and sample type it asked for.
    const SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &wanted, &obtained, 0);
    if (device == 0)
    {
        if (error) *error = std::string("SDL_OpenAudioDevice failed: ") + SDL_GetError();
        render_ = nullptr;
        if (ownsSubsystem_)
        {
            /**
             * @brief Handles sdl_quit sub system for this part of NeoBuild.
             * @param SDL_INIT_AUDIO The sdl_init_audio value used by this operation.
             * @return The sdl_quit sub system value.
             */
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            ownsSubsystem_ = false;
        }
        return false;
    }

    deviceId_ = device;
    sampleRate_ = sampleRate;
    /**
     * @brief Handles sdl_pause audio device for this part of NeoBuild.
     * @param device The device value used by this operation.
     * @return The sdl_pause audio device value.
     */
    SDL_PauseAudioDevice(device, 0);
    return true;
}

void BuildSdlAudioBackend::Close() noexcept
{
    if (deviceId_ != 0)
    {
        // Closing the device waits for any callback in flight to return.
        /**
         * @brief Handles sdl_close audio device for this part of NeoBuild.
         * @return The sdl_close audio device value.
         */
        SDL_CloseAudioDevice(static_cast<SDL_AudioDeviceID>(deviceId_));
        deviceId_ = 0;
    }
    render_ = nullptr;
    sampleRate_ = 0;
    if (ownsSubsystem_)
    {
        /**
         * @brief Handles sdl_quit sub system for this part of NeoBuild.
         * @param SDL_INIT_AUDIO The sdl_init_audio value used by this operation.
         * @return The sdl_quit sub system value.
         */
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        ownsSubsystem_ = false;
    }
}

void BuildSdlAudioBackend::DeviceCallback(void *user, std::uint8_t *stream, int length)
{
    BuildSdlAudioBackend *self = static_cast<BuildSdlAudioBackend *>(user);
    if (!self || !self->render_ || length <= 0)
    {
        if (stream && length > 0) std::memset(stream, 0, static_cast<std::size_t>(length));
        return;
    }
    const std::uint32_t frames = static_cast<std::uint32_t>(length) / (sizeof(float) * 2);
    /**
     * @brief Handles render_ for this part of NeoBuild.
     * @param frames The frames value used by this operation.
     * @return The render_ value.
     */
    self->render_(reinterpret_cast<float *>(stream), frames);
}

#endif
