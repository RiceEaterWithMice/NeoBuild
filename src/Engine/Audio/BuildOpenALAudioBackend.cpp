#include "BuildAudioBackend.h"

#include <AL/al.h>
#include <AL/alc.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <exception>
#include <future>
#include <limits>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

struct BuildOpenALAudioBackend::Implementation
{
    static constexpr std::uint32_t BufferCount = 4;
    static constexpr std::uint32_t FramesPerBuffer = 1024;

    struct Api
    {
        decltype(&::alcOpenDevice) alcOpenDevice = nullptr;
        decltype(&::alcCreateContext) alcCreateContext = nullptr;
        decltype(&::alcMakeContextCurrent) alcMakeContextCurrent = nullptr;
        decltype(&::alcDestroyContext) alcDestroyContext = nullptr;
        decltype(&::alcCloseDevice) alcCloseDevice = nullptr;
        decltype(&::alcGetError) alcGetError = nullptr;
        decltype(&::alGetError) alGetError = nullptr;
        decltype(&::alGenSources) alGenSources = nullptr;
        decltype(&::alDeleteSources) alDeleteSources = nullptr;
        decltype(&::alGenBuffers) alGenBuffers = nullptr;
        decltype(&::alDeleteBuffers) alDeleteBuffers = nullptr;
        decltype(&::alBufferData) alBufferData = nullptr;
        decltype(&::alSourceQueueBuffers) alSourceQueueBuffers = nullptr;
        decltype(&::alSourceUnqueueBuffers) alSourceUnqueueBuffers = nullptr;
        decltype(&::alGetSourcei) alGetSourcei = nullptr;
        decltype(&::alSourcePlay) alSourcePlay = nullptr;
        decltype(&::alSourceStop) alSourceStop = nullptr;
    };

#if defined(_WIN32)
    HMODULE library = nullptr;
#else
    void *library = nullptr;
#endif
    Api api;
    ALCdevice *device = nullptr;
    ALCcontext *context = nullptr;
    ALuint source = 0;
    std::array<ALuint, BufferCount> buffers{};
    std::uint32_t sampleRate = 0;
    RenderCallback render;
    std::atomic<bool> running{false};
    std::thread worker;
    std::vector<float> mixSamples;
    std::vector<ALshort> outputSamples;

    template <typename Function>
    Function LoadFunction(const char *name)
    {
#if defined(_WIN32)
        return library ? reinterpret_cast<Function>(::GetProcAddress(library, name)) : nullptr;
#else
        return library ? reinterpret_cast<Function>(::dlsym(library, name)) : nullptr;
#endif
    }

    bool LoadLibrary(std::string *error)
    {
#if defined(_WIN32)
        library = ::LoadLibraryA("soft_oal.dll");
        if (!library)
        {
            if (error) *error = "OpenAL Soft runtime soft_oal.dll was not found";
            return false;
        }
#else
        const char *names[] = {
#if defined(__APPLE__)
            "/opt/homebrew/opt/openal-soft/lib/libopenal.dylib",
            "/usr/local/opt/openal-soft/lib/libopenal.dylib",
            "libopenal.dylib",
#else
            "libopenal.so.1",
            "libopenal.so",
#endif
        };
        for (const char *name : names)
        {
            library = ::dlopen(name, RTLD_NOW | RTLD_LOCAL);
            if (library) break;
        }
        if (!library)
        {
            const char *loadError = ::dlerror();
            if (error)
                *error = std::string("OpenAL Soft runtime library could not be loaded: ") +
                         (loadError ? loadError : "library not found");
            return false;
        }
#endif

#define BUILD_OPENAL_LOAD(member, symbol) \
        api.member = LoadFunction<decltype(api.member)>(symbol); \
        if (!api.member) \
        { \
            if (error) *error = std::string("OpenAL Soft is missing required function ") + symbol; \
            return false; \
        }

        BUILD_OPENAL_LOAD(alcOpenDevice, "alcOpenDevice");
        BUILD_OPENAL_LOAD(alcCreateContext, "alcCreateContext");
        BUILD_OPENAL_LOAD(alcMakeContextCurrent, "alcMakeContextCurrent");
        BUILD_OPENAL_LOAD(alcDestroyContext, "alcDestroyContext");
        BUILD_OPENAL_LOAD(alcCloseDevice, "alcCloseDevice");
        BUILD_OPENAL_LOAD(alcGetError, "alcGetError");
        BUILD_OPENAL_LOAD(alGetError, "alGetError");
        BUILD_OPENAL_LOAD(alGenSources, "alGenSources");
        BUILD_OPENAL_LOAD(alDeleteSources, "alDeleteSources");
        BUILD_OPENAL_LOAD(alGenBuffers, "alGenBuffers");
        BUILD_OPENAL_LOAD(alDeleteBuffers, "alDeleteBuffers");
        BUILD_OPENAL_LOAD(alBufferData, "alBufferData");
        BUILD_OPENAL_LOAD(alSourceQueueBuffers, "alSourceQueueBuffers");
        BUILD_OPENAL_LOAD(alSourceUnqueueBuffers, "alSourceUnqueueBuffers");
        BUILD_OPENAL_LOAD(alGetSourcei, "alGetSourcei");
        BUILD_OPENAL_LOAD(alSourcePlay, "alSourcePlay");
        BUILD_OPENAL_LOAD(alSourceStop, "alSourceStop");
#undef BUILD_OPENAL_LOAD
        return true;
    }

    void UnloadLibrary() noexcept
    {
#if defined(_WIN32)
        if (library) ::FreeLibrary(library);
#else
        if (library) ::dlclose(library);
#endif
        library = nullptr;
        api = {};
    }

    bool RenderBuffer(ALuint buffer)
    {
        std::fill(mixSamples.begin(), mixSamples.end(), 0.0f);
        try
        {
            render(mixSamples.data(), FramesPerBuffer);
        }
        catch (...)
        {
            std::fill(mixSamples.begin(), mixSamples.end(), 0.0f);
        }

        for (std::size_t i = 0; i < mixSamples.size(); ++i)
        {
            const float value = std::isfinite(mixSamples[i]) ? std::clamp(mixSamples[i], -1.0f, 1.0f) : 0.0f;
            outputSamples[i] = static_cast<ALshort>(std::lround(value * 32767.0f));
        }

        const ALsizei byteCount = static_cast<ALsizei>(outputSamples.size() * sizeof(ALshort));
        api.alBufferData(buffer, AL_FORMAT_STEREO16, outputSamples.data(), byteCount,
                         static_cast<ALsizei>(sampleRate));
        return api.alGetError() == AL_NO_ERROR;
    }

    void CleanupDevice() noexcept
    {
        if (context && api.alcMakeContextCurrent &&
            api.alcMakeContextCurrent(context) == ALC_TRUE)
        {
            if (source)
            {
                api.alSourceStop(source);
                ALint queued = 0;
                api.alGetSourcei(source, AL_BUFFERS_QUEUED, &queued);
                while (queued-- > 0)
                {
                    ALuint buffer = 0;
                    api.alSourceUnqueueBuffers(source, 1, &buffer);
                }
                api.alDeleteSources(1, &source);
                source = 0;
            }

            std::array<ALuint, BufferCount> validBuffers{};
            ALsizei validCount = 0;
            for (ALuint buffer : buffers)
            {
                if (buffer != 0) validBuffers[static_cast<std::size_t>(validCount++)] = buffer;
            }
            if (validCount > 0) api.alDeleteBuffers(validCount, validBuffers.data());
            buffers.fill(0);
            api.alcMakeContextCurrent(nullptr);
        }

        if (context && api.alcDestroyContext) api.alcDestroyContext(context);
        context = nullptr;
        if (device && api.alcCloseDevice) api.alcCloseDevice(device);
        device = nullptr;
        source = 0;
        buffers.fill(0);
    }

    bool InitializeDevice(std::string &error)
    {
        device = api.alcOpenDevice(nullptr);
        if (!device)
        {
            error = "OpenAL Soft could not open the default output device";
            return false;
        }

        const ALCint attributes[] = {
            ALC_FREQUENCY, static_cast<ALCint>(sampleRate),
            0
        };
        context = api.alcCreateContext(device, attributes);
        if (!context)
        {
            error = "OpenAL Soft could not create an audio context";
            return false;
        }
        if (api.alcMakeContextCurrent(context) == ALC_FALSE)
        {
            error = "OpenAL Soft could not activate its audio context";
            return false;
        }

        api.alGenSources(1, &source);
        if (api.alGetError() != AL_NO_ERROR || source == 0)
        {
            error = "OpenAL Soft could not create the streaming source";
            return false;
        }

        api.alGenBuffers(static_cast<ALsizei>(buffers.size()), buffers.data());
        if (api.alGetError() != AL_NO_ERROR ||
            std::any_of(buffers.begin(), buffers.end(), [](ALuint buffer) { return buffer == 0; }))
        {
            error = "OpenAL Soft could not create the streaming buffers";
            return false;
        }

        for (ALuint buffer : buffers)
        {
            if (!RenderBuffer(buffer))
            {
                error = "OpenAL Soft rejected a streamed audio buffer";
                return false;
            }
        }

        api.alSourceQueueBuffers(source, static_cast<ALsizei>(buffers.size()), buffers.data());
        if (api.alGetError() != AL_NO_ERROR)
        {
            error = "OpenAL Soft could not queue the audio buffers";
            return false;
        }
        api.alSourcePlay(source);
        if (api.alGetError() != AL_NO_ERROR)
        {
            error = "OpenAL Soft could not start audio playback";
            return false;
        }
        return true;
    }

    void Run(std::promise<std::string> startup)
    {
        std::string error;
        if (!InitializeDevice(error))
        {
            startup.set_value(error);
            CleanupDevice();
            return;
        }

        startup.set_value({});
        while (running.load())
        {
            ALint processed = 0;
            api.alGetSourcei(source, AL_BUFFERS_PROCESSED, &processed);
            while (processed-- > 0 && running.load())
            {
                ALuint buffer = 0;
                api.alSourceUnqueueBuffers(source, 1, &buffer);
                if (RenderBuffer(buffer)) api.alSourceQueueBuffers(source, 1, &buffer);
            }

            ALint state = AL_STOPPED;
            api.alGetSourcei(source, AL_SOURCE_STATE, &state);
            if (state != AL_PLAYING) api.alSourcePlay(source);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }

        CleanupDevice();
    }

    bool Open(std::uint32_t requestedRate, RenderCallback callback, std::string *error)
    {
        Close();
        if (error) error->clear();
        if (requestedRate == 0 ||
            requestedRate > static_cast<std::uint32_t>(std::numeric_limits<ALsizei>::max()) ||
            !callback)
        {
            if (error) *error = "Invalid OpenAL audio device configuration";
            return false;
        }

        if (!LoadLibrary(error))
        {
            UnloadLibrary();
            return false;
        }

        sampleRate = requestedRate;
        render = std::move(callback);
        mixSamples.assign(static_cast<std::size_t>(FramesPerBuffer) * 2, 0.0f);
        outputSamples.assign(mixSamples.size(), 0);

        std::promise<std::string> startup;
        std::future<std::string> ready = startup.get_future();
        running.store(true);
        try
        {
            worker = std::thread(&Implementation::Run, this, std::move(startup));
        }
        catch (const std::exception &exception)
        {
            running.store(false);
            if (error) *error = std::string("Could not start the OpenAL audio worker: ") + exception.what();
            sampleRate = 0;
            render = nullptr;
            mixSamples.clear();
            outputSamples.clear();
            UnloadLibrary();
            return false;
        }

        const std::string startupError = ready.get();
        if (!startupError.empty())
        {
            running.store(false);
            if (worker.joinable()) worker.join();
            if (error) *error = startupError;
            sampleRate = 0;
            render = nullptr;
            mixSamples.clear();
            outputSamples.clear();
            UnloadLibrary();
            return false;
        }
        return true;
    }

    void Close() noexcept
    {
        running.store(false);
        if (worker.joinable()) worker.join();
        UnloadLibrary();
        sampleRate = 0;
        render = nullptr;
        mixSamples.clear();
        outputSamples.clear();
    }
};

BuildOpenALAudioBackend::BuildOpenALAudioBackend()
    : implementation_(std::make_unique<Implementation>())
{
}

BuildOpenALAudioBackend::~BuildOpenALAudioBackend()
{
    Close();
}

bool BuildOpenALAudioBackend::Open(std::uint32_t sampleRate, RenderCallback render, std::string *error)
{
    return implementation_ && implementation_->Open(sampleRate, std::move(render), error);
}

void BuildOpenALAudioBackend::Close() noexcept
{
    if (implementation_) implementation_->Close();
}

std::uint32_t BuildOpenALAudioBackend::GetSampleRate() const noexcept
{
    return implementation_ ? implementation_->sampleRate : 0;
}
