#include "BuildAudioBackend.h"

#define AL_ALEXT_PROTOTYPES
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <AL/efx.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <exception>
#include <future>
#include <limits>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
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
    static constexpr std::uint32_t StreamBufferCount = 4;
    static constexpr std::uint32_t StreamFramesPerBuffer = 1024;
    static constexpr float Pi = 3.14159265358979323846f;

    struct Api
    {
        decltype(&::alcOpenDevice) alcOpenDevice = nullptr;
        decltype(&::alcCreateContext) alcCreateContext = nullptr;
        decltype(&::alcMakeContextCurrent) alcMakeContextCurrent = nullptr;
        decltype(&::alcDestroyContext) alcDestroyContext = nullptr;
        decltype(&::alcCloseDevice) alcCloseDevice = nullptr;
        decltype(&::alcGetError) alcGetError = nullptr;
        decltype(&::alcIsExtensionPresent) alcIsExtensionPresent = nullptr;
        decltype(&::alGetError) alGetError = nullptr;
        decltype(&::alGetProcAddress) alGetProcAddress = nullptr;
        decltype(&::alGenSources) alGenSources = nullptr;
        decltype(&::alDeleteSources) alDeleteSources = nullptr;
        decltype(&::alGenBuffers) alGenBuffers = nullptr;
        decltype(&::alDeleteBuffers) alDeleteBuffers = nullptr;
        decltype(&::alBufferData) alBufferData = nullptr;
        decltype(&::alSourcei) alSourcei = nullptr;
        decltype(&::alSourcef) alSourcef = nullptr;
        decltype(&::alSource3f) alSource3f = nullptr;
        decltype(&::alSource3i) alSource3i = nullptr;
        decltype(&::alGetSourcei) alGetSourcei = nullptr;
        decltype(&::alSourceQueueBuffers) alSourceQueueBuffers = nullptr;
        decltype(&::alSourceUnqueueBuffers) alSourceUnqueueBuffers = nullptr;
        decltype(&::alSourcePlay) alSourcePlay = nullptr;
        decltype(&::alSourcePause) alSourcePause = nullptr;
        decltype(&::alSourceStop) alSourceStop = nullptr;

        LPALGENEFFECTS alGenEffects = nullptr;
        LPALDELETEEFFECTS alDeleteEffects = nullptr;
        LPALEFFECTI alEffecti = nullptr;
        LPALEFFECTF alEffectf = nullptr;
        LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = nullptr;
        LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = nullptr;
        LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = nullptr;
        LPALAUXILIARYEFFECTSLOTF alAuxiliaryEffectSlotf = nullptr;
    };

    struct CachedSound
    {
        std::shared_ptr<const BuildSound> sound;
        std::array<ALuint, 2> buffers{};
        ALsizei bufferCount = 0;
    };

    struct ActiveVoice
    {
        std::shared_ptr<const BuildSound> sound;
        std::array<ALuint, 2> sources{};
        ALsizei sourceCount = 0;
        bool loop = false;
        std::uint32_t loopStartFrame = 0;
        std::uint32_t loopEndFrame = 0;
    };

#if defined(_WIN32)
    HMODULE library = nullptr;
#else
    void *library = nullptr;
#endif
    Api api;
    ALCdevice *device = nullptr;
    ALCcontext *context = nullptr;
    ALuint musicSource = 0;
    std::array<ALuint, StreamBufferCount> musicBuffers{};
    std::uint32_t sampleRate = 0;
    RenderCallback renderMusic;
    std::atomic<bool> running{false};
    std::atomic<bool> efxAvailable{false};
    std::thread worker;
    std::vector<float> mixSamples;
    std::vector<ALshort> outputSamples;

    ALuint reverbEffect = 0;
    ALuint reverbSlot = 0;
    std::int32_t appliedReverbAmount = -1;
    std::int32_t appliedReverbDelay = -1;
    bool appliedPaused = false;

    std::unordered_map<const BuildSound *, CachedSound> soundBuffers;
    std::unordered_map<std::int32_t, ActiveVoice> activeVoices;
    std::unordered_set<std::int32_t> completedHandles;

    std::mutex commandMutex;
    std::condition_variable commandChanged;
    BuildAudioBackendState pendingState;
    bool hasPendingState = false;
    std::vector<std::int32_t> finishedHandles;

    template <typename Function>
    Function LoadFunction(const char *name)
    {
#if defined(_WIN32)
        return library ? reinterpret_cast<Function>(::GetProcAddress(library, name)) : nullptr;
#else
        return library ? reinterpret_cast<Function>(::dlsym(library, name)) : nullptr;
#endif
    }

    template <typename Function>
    Function LoadExtensionFunction(const char *name)
    {
        return api.alGetProcAddress
            ? reinterpret_cast<Function>(api.alGetProcAddress(name))
            : nullptr;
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
        BUILD_OPENAL_LOAD(alcIsExtensionPresent, "alcIsExtensionPresent");
        BUILD_OPENAL_LOAD(alGetError, "alGetError");
        BUILD_OPENAL_LOAD(alGetProcAddress, "alGetProcAddress");
        BUILD_OPENAL_LOAD(alGenSources, "alGenSources");
        BUILD_OPENAL_LOAD(alDeleteSources, "alDeleteSources");
        BUILD_OPENAL_LOAD(alGenBuffers, "alGenBuffers");
        BUILD_OPENAL_LOAD(alDeleteBuffers, "alDeleteBuffers");
        BUILD_OPENAL_LOAD(alBufferData, "alBufferData");
        BUILD_OPENAL_LOAD(alSourcei, "alSourcei");
        BUILD_OPENAL_LOAD(alSourcef, "alSourcef");
        BUILD_OPENAL_LOAD(alSource3f, "alSource3f");
        BUILD_OPENAL_LOAD(alSource3i, "alSource3i");
        BUILD_OPENAL_LOAD(alGetSourcei, "alGetSourcei");
        BUILD_OPENAL_LOAD(alSourceQueueBuffers, "alSourceQueueBuffers");
        BUILD_OPENAL_LOAD(alSourceUnqueueBuffers, "alSourceUnqueueBuffers");
        BUILD_OPENAL_LOAD(alSourcePlay, "alSourcePlay");
        BUILD_OPENAL_LOAD(alSourcePause, "alSourcePause");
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
        efxAvailable.store(false);
    }

    bool InitializeEfx()
    {
        if (!device || api.alcIsExtensionPresent(device, ALC_EXT_EFX_NAME) != ALC_TRUE)
            return false;

        api.alGenEffects = LoadExtensionFunction<LPALGENEFFECTS>("alGenEffects");
        api.alDeleteEffects = LoadExtensionFunction<LPALDELETEEFFECTS>("alDeleteEffects");
        api.alEffecti = LoadExtensionFunction<LPALEFFECTI>("alEffecti");
        api.alEffectf = LoadExtensionFunction<LPALEFFECTF>("alEffectf");
        api.alGenAuxiliaryEffectSlots =
            LoadExtensionFunction<LPALGENAUXILIARYEFFECTSLOTS>("alGenAuxiliaryEffectSlots");
        api.alDeleteAuxiliaryEffectSlots =
            LoadExtensionFunction<LPALDELETEAUXILIARYEFFECTSLOTS>("alDeleteAuxiliaryEffectSlots");
        api.alAuxiliaryEffectSloti =
            LoadExtensionFunction<LPALAUXILIARYEFFECTSLOTI>("alAuxiliaryEffectSloti");
        api.alAuxiliaryEffectSlotf =
            LoadExtensionFunction<LPALAUXILIARYEFFECTSLOTF>("alAuxiliaryEffectSlotf");

        if (!api.alGenEffects || !api.alDeleteEffects || !api.alEffecti || !api.alEffectf ||
            !api.alGenAuxiliaryEffectSlots || !api.alDeleteAuxiliaryEffectSlots ||
            !api.alAuxiliaryEffectSloti || !api.alAuxiliaryEffectSlotf)
            return false;

        api.alGenEffects(1, &reverbEffect);
        if (api.alGetError() != AL_NO_ERROR || reverbEffect == 0) return false;
        api.alEffecti(reverbEffect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
        if (api.alGetError() != AL_NO_ERROR) return false;

        api.alEffectf(reverbEffect, AL_REVERB_DENSITY, 0.8f);
        api.alEffectf(reverbEffect, AL_REVERB_DIFFUSION, 0.85f);
        api.alEffectf(reverbEffect, AL_REVERB_GAIN, 0.32f);
        api.alEffectf(reverbEffect, AL_REVERB_GAINHF, 0.75f);
        api.alEffectf(reverbEffect, AL_REVERB_DECAY_TIME, 1.4f);
        api.alEffectf(reverbEffect, AL_REVERB_DECAY_HFRATIO, 0.75f);
        api.alEffectf(reverbEffect, AL_REVERB_REFLECTIONS_GAIN, 0.08f);
        api.alEffectf(reverbEffect, AL_REVERB_REFLECTIONS_DELAY, 0.03f);
        api.alEffectf(reverbEffect, AL_REVERB_LATE_REVERB_GAIN, 1.1f);
        api.alEffectf(reverbEffect, AL_REVERB_LATE_REVERB_DELAY, 0.012f);
        if (api.alGetError() != AL_NO_ERROR) return false;

        api.alGenAuxiliaryEffectSlots(1, &reverbSlot);
        if (api.alGetError() != AL_NO_ERROR || reverbSlot == 0) return false;
        api.alAuxiliaryEffectSloti(reverbSlot, AL_EFFECTSLOT_EFFECT, static_cast<ALint>(reverbEffect));
        api.alAuxiliaryEffectSlotf(reverbSlot, AL_EFFECTSLOT_GAIN, 0.0f);
        if (api.alGetError() != AL_NO_ERROR) return false;

        efxAvailable.store(true);
        return true;
    }

    void AttachReverb(ALuint source)
    {
        if (efxAvailable.load() && reverbSlot != 0)
            api.alSource3i(source, AL_AUXILIARY_SEND_FILTER,
                           static_cast<ALint>(reverbSlot), 0, AL_FILTER_NULL);
    }

    void UpdateReverb(const BuildAudioBackendState &state)
    {
        if (!efxAvailable.load() || reverbSlot == 0) return;
        if (state.reverbAmount == appliedReverbAmount &&
            state.reverbDelayMs == appliedReverbDelay)
            return;

        const float amount = static_cast<float>(std::clamp(state.reverbAmount, 0, 255)) / 255.0f;
        const std::int32_t delayMs = state.reverbDelayMs > 0 ? state.reverbDelayMs : 30;
        const float delay = std::clamp(static_cast<float>(delayMs) / 1000.0f, 0.0f, 0.3f);

        api.alEffectf(reverbEffect, AL_REVERB_REFLECTIONS_DELAY, delay);
        api.alEffectf(reverbEffect, AL_REVERB_DECAY_TIME, 0.45f + amount * 1.75f);
        api.alEffectf(reverbEffect, AL_REVERB_GAIN, 0.32f);
        api.alEffectf(reverbEffect, AL_REVERB_LATE_REVERB_GAIN, 0.8f + amount * 0.8f);
        api.alAuxiliaryEffectSloti(reverbSlot, AL_EFFECTSLOT_EFFECT, static_cast<ALint>(reverbEffect));
        api.alAuxiliaryEffectSlotf(reverbSlot, AL_EFFECTSLOT_GAIN, amount * 0.6f);
        api.alGetError();
        appliedReverbAmount = state.reverbAmount;
        appliedReverbDelay = state.reverbDelayMs;
    }

    bool CreateCachedSound(const std::shared_ptr<const BuildSound> &sound)
    {
        if (!sound || sound->samples.empty() ||
            (sound->channels != 1 && sound->channels != 2) ||
            sound->sampleRate == 0 ||
            sound->sampleRate > static_cast<std::uint32_t>(std::numeric_limits<ALsizei>::max()))
            return false;

        const std::size_t frames = sound->FrameCount();
        if (frames == 0 || frames > static_cast<std::size_t>(std::numeric_limits<ALsizei>::max()) /
                                      sizeof(ALshort))
            return false;

        CachedSound cached;
        cached.sound = sound;
        cached.bufferCount = sound->channels == 2 ? 2 : 1;
        api.alGenBuffers(cached.bufferCount, cached.buffers.data());
        if (api.alGetError() != AL_NO_ERROR ||
            std::any_of(cached.buffers.begin(), cached.buffers.begin() + cached.bufferCount,
                        [](ALuint buffer) { return buffer == 0; }))
        {
            if (cached.buffers[0] || cached.buffers[1])
                api.alDeleteBuffers(cached.bufferCount, cached.buffers.data());
            return false;
        }

        if (sound->channels == 1)
        {
            const ALsizei bytes = static_cast<ALsizei>(sound->samples.size() * sizeof(ALshort));
            api.alBufferData(cached.buffers[0], AL_FORMAT_MONO16, sound->samples.data(), bytes,
                             static_cast<ALsizei>(sound->sampleRate));
        } else
        {
            std::vector<ALshort> left(frames);
            std::vector<ALshort> right(frames);
            for (std::size_t i = 0; i < frames; ++i)
            {
                left[i] = sound->samples[i * 2];
                right[i] = sound->samples[i * 2 + 1];
            }
            const ALsizei bytes = static_cast<ALsizei>(frames * sizeof(ALshort));
            api.alBufferData(cached.buffers[0], AL_FORMAT_MONO16, left.data(), bytes,
                             static_cast<ALsizei>(sound->sampleRate));
            api.alBufferData(cached.buffers[1], AL_FORMAT_MONO16, right.data(), bytes,
                             static_cast<ALsizei>(sound->sampleRate));
        }

        if (api.alGetError() != AL_NO_ERROR)
        {
            api.alDeleteBuffers(cached.bufferCount, cached.buffers.data());
            return false;
        }
        soundBuffers.emplace(sound.get(), std::move(cached));
        return true;
    }

    bool IsFullLoop(const BuildAudioBackendVoice &voice) const
    {
        const std::size_t frames = voice.sound ? voice.sound->FrameCount() : 0;
        return voice.loop && voice.loopStartFrame == 0 &&
               voice.loopEndFrame >= frames && frames > 0;
    }

    void SetMonoPosition(ALuint source, float gainLeft, float gainRight)
    {
        const float left = std::max(0.0f, gainLeft);
        const float right = std::max(0.0f, gainRight);
        const float magnitude = std::sqrt(left * left + right * right);
        float pan = 0.0f;
        if (magnitude > 0.00001f)
        {
            const float angle = std::atan2(right, left);
            pan = std::clamp((angle / (Pi * 0.5f)) * 2.0f - 1.0f, -1.0f, 1.0f);
        }
        const float azimuth = pan * (Pi * 0.5f);
        api.alSource3f(source, AL_POSITION, std::sin(azimuth), 0.0f, -std::cos(azimuth));
        api.alSourcef(source, AL_GAIN, magnitude);
    }

    void SetVoiceParameters(ActiveVoice &active, const BuildAudioBackendVoice &voice)
    {
        const float pitch = std::clamp(voice.pitchRatio, 0.01f, 16.0f);
        const bool fullLoop = IsFullLoop(voice);
        for (ALsizei i = 0; i < active.sourceCount; ++i)
        {
            api.alSourcef(active.sources[static_cast<std::size_t>(i)], AL_PITCH, pitch);
            api.alSourcei(active.sources[static_cast<std::size_t>(i)], AL_LOOPING,
                          fullLoop ? AL_TRUE : AL_FALSE);
        }

        if (active.sourceCount == 1)
        {
            SetMonoPosition(active.sources[0], voice.gainLeft, voice.gainRight);
        } else
        {
            api.alSource3f(active.sources[0], AL_POSITION, -1.0f, 0.0f, -0.001f);
            api.alSource3f(active.sources[1], AL_POSITION, 1.0f, 0.0f, -0.001f);
            api.alSourcef(active.sources[0], AL_GAIN, std::max(0.0f, voice.gainLeft));
            api.alSourcef(active.sources[1], AL_GAIN, std::max(0.0f, voice.gainRight));
        }

        active.loop = voice.loop;
        active.loopStartFrame = voice.loopStartFrame;
        active.loopEndFrame = voice.loopEndFrame;
    }

    void DeleteVoice(ActiveVoice &voice) noexcept
    {
        if (voice.sourceCount > 0)
        {
            for (ALsizei i = 0; i < voice.sourceCount; ++i)
                if (voice.sources[static_cast<std::size_t>(i)] != 0)
                    api.alSourceStop(voice.sources[static_cast<std::size_t>(i)]);
            api.alDeleteSources(voice.sourceCount, voice.sources.data());
        }
        voice.sources.fill(0);
        voice.sourceCount = 0;
    }

    void RemoveVoice(std::unordered_map<std::int32_t, ActiveVoice>::iterator voice)
    {
        DeleteVoice(voice->second);
        activeVoices.erase(voice);
    }

    bool CreateVoice(const BuildAudioBackendVoice &voice)
    {
        if (!voice.sound) return false;
        auto cached = soundBuffers.find(voice.sound.get());
        if (cached == soundBuffers.end())
        {
            if (!CreateCachedSound(voice.sound)) return false;
            cached = soundBuffers.find(voice.sound.get());
            if (cached == soundBuffers.end()) return false;
        }

        ActiveVoice active;
        active.sound = voice.sound;
        active.sourceCount = cached->second.bufferCount;
        api.alGenSources(active.sourceCount, active.sources.data());
        if (api.alGetError() != AL_NO_ERROR ||
            std::any_of(active.sources.begin(), active.sources.begin() + active.sourceCount,
                        [](ALuint source) { return source == 0; }))
        {
            if (active.sources[0] || active.sources[1])
                api.alDeleteSources(active.sourceCount, active.sources.data());
            return false;
        }

        for (ALsizei i = 0; i < active.sourceCount; ++i)
        {
            const ALuint source = active.sources[static_cast<std::size_t>(i)];
            api.alSourcei(source, AL_BUFFER, static_cast<ALint>(cached->second.buffers[static_cast<std::size_t>(i)]));
            api.alSourcei(source, AL_SOURCE_RELATIVE, AL_TRUE);
            api.alSourcef(source, AL_ROLLOFF_FACTOR, 0.0f);
            api.alSourcef(source, AL_MAX_GAIN, 2.0f);
            AttachReverb(source);
        }
        SetVoiceParameters(active, voice);

        for (ALsizei i = 0; i < active.sourceCount; ++i)
            api.alSourcePlay(active.sources[static_cast<std::size_t>(i)]);
        if (appliedPaused)
        {
            for (ALsizei i = 0; i < active.sourceCount; ++i)
                api.alSourcePause(active.sources[static_cast<std::size_t>(i)]);
        }
        if (api.alGetError() != AL_NO_ERROR)
        {
            DeleteVoice(active);
            return false;
        }

        activeVoices.emplace(voice.handle, std::move(active));
        return true;
    }

    void CleanUnusedSoundBuffers()
    {
        for (auto it = soundBuffers.begin(); it != soundBuffers.end();)
        {
            const bool inUse = std::any_of(activeVoices.begin(), activeVoices.end(),
                [&it](const auto &voice) { return voice.second.sound.get() == it->first; });
            if (inUse)
            {
                ++it;
                continue;
            }
            api.alDeleteBuffers(it->second.bufferCount, it->second.buffers.data());
            it = soundBuffers.erase(it);
        }
    }

    void QueueFinished(std::int32_t handle)
    {
        completedHandles.insert(handle);
        std::lock_guard<std::mutex> lock(commandMutex);
        finishedHandles.push_back(handle);
    }

    void ApplyPause(bool paused)
    {
        if (paused == appliedPaused) return;
        for (auto &entry : activeVoices)
        {
            ActiveVoice &voice = entry.second;
            for (ALsizei i = 0; i < voice.sourceCount; ++i)
            {
                if (paused) api.alSourcePause(voice.sources[static_cast<std::size_t>(i)]);
                else api.alSourcePlay(voice.sources[static_cast<std::size_t>(i)]);
            }
        }
        if (musicSource != 0)
        {
            if (paused) api.alSourcePause(musicSource);
            else api.alSourcePlay(musicSource);
        }
        appliedPaused = paused;
    }

    void ApplyState(const BuildAudioBackendState &state)
    {
        std::unordered_set<std::int32_t> wanted;
        wanted.reserve(state.voices.size());
        for (const BuildAudioBackendVoice &voice : state.voices)
        {
            if (!voice.sound || voice.handle <= 0) continue;
            wanted.insert(voice.handle);
            if (completedHandles.find(voice.handle) != completedHandles.end()) continue;

            auto existing = activeVoices.find(voice.handle);
            if (existing != activeVoices.end() && existing->second.sound.get() != voice.sound.get())
            {
                RemoveVoice(existing);
                existing = activeVoices.end();
            }

            if (existing == activeVoices.end())
            {
                if (!CreateVoice(voice)) QueueFinished(voice.handle);
            } else
            {
                SetVoiceParameters(existing->second, voice);
            }
        }

        for (auto it = activeVoices.begin(); it != activeVoices.end();)
        {
            if (wanted.find(it->first) == wanted.end())
            {
                DeleteVoice(it->second);
                it = activeVoices.erase(it);
            } else
            {
                ++it;
            }
        }

        for (auto it = completedHandles.begin(); it != completedHandles.end();)
        {
            if (wanted.find(*it) == wanted.end()) it = completedHandles.erase(it);
            else ++it;
        }

        UpdateReverb(state);
        ApplyPause(state.paused);
        CleanUnusedSoundBuffers();
    }

    void UpdateVoicePlayback()
    {
        for (auto it = activeVoices.begin(); it != activeVoices.end();)
        {
            ActiveVoice &voice = it->second;
            ALint state = AL_STOPPED;
            api.alGetSourcei(voice.sources[0], AL_SOURCE_STATE, &state);
            const bool customLoop = voice.loop &&
                !(voice.loopStartFrame == 0 && voice.loopEndFrame >= voice.sound->FrameCount());

            if (customLoop)
            {
                ALint sampleOffset = 0;
                api.alGetSourcei(voice.sources[0], AL_SAMPLE_OFFSET, &sampleOffset);
                if (sampleOffset >= static_cast<ALint>(voice.loopEndFrame) || state == AL_STOPPED)
                {
                    for (ALsizei i = 0; i < voice.sourceCount; ++i)
                    {
                        const ALuint source = voice.sources[static_cast<std::size_t>(i)];
                        api.alSourcei(source, AL_SAMPLE_OFFSET, static_cast<ALint>(voice.loopStartFrame));
                        if (state == AL_STOPPED) api.alSourcePlay(source);
                    }
                    state = AL_PLAYING;
                }
            }

            if (!voice.loop && state == AL_STOPPED)
            {
                const std::int32_t handle = it->first;
                DeleteVoice(voice);
                it = activeVoices.erase(it);
                QueueFinished(handle);
            } else
            {
                ++it;
            }
        }
        CleanUnusedSoundBuffers();
    }

    bool RenderBuffer(ALuint buffer)
    {
        std::fill(mixSamples.begin(), mixSamples.end(), 0.0f);
        try
        {
            renderMusic(mixSamples.data(), StreamFramesPerBuffer);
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

    void UpdateMusicStream()
    {
        ALint processed = 0;
        api.alGetSourcei(musicSource, AL_BUFFERS_PROCESSED, &processed);
        while (processed-- > 0 && running.load())
        {
            ALuint buffer = 0;
            api.alSourceUnqueueBuffers(musicSource, 1, &buffer);
            if (RenderBuffer(buffer))
                api.alSourceQueueBuffers(musicSource, 1, &buffer);
        }

        ALint state = AL_STOPPED;
        api.alGetSourcei(musicSource, AL_SOURCE_STATE, &state);
        if (state != AL_PLAYING && !appliedPaused) api.alSourcePlay(musicSource);
    }

    void CleanupDevice() noexcept
    {
        if (context && api.alcMakeContextCurrent &&
            api.alcMakeContextCurrent(context) == ALC_TRUE)
        {
            for (auto &entry : activeVoices) DeleteVoice(entry.second);
            activeVoices.clear();

            for (auto &entry : soundBuffers)
                api.alDeleteBuffers(entry.second.bufferCount, entry.second.buffers.data());
            soundBuffers.clear();

            if (musicSource != 0)
            {
                api.alSourceStop(musicSource);
                ALint queued = 0;
                api.alGetSourcei(musicSource, AL_BUFFERS_QUEUED, &queued);
                while (queued-- > 0)
                {
                    ALuint buffer = 0;
                    api.alSourceUnqueueBuffers(musicSource, 1, &buffer);
                }
                api.alDeleteSources(1, &musicSource);
                musicSource = 0;
            }

            std::array<ALuint, StreamBufferCount> validBuffers{};
            ALsizei validCount = 0;
            for (ALuint buffer : musicBuffers)
            {
                if (buffer != 0) validBuffers[static_cast<std::size_t>(validCount++)] = buffer;
            }
            if (validCount > 0) api.alDeleteBuffers(validCount, validBuffers.data());
            musicBuffers.fill(0);

            if (reverbSlot != 0 && api.alDeleteAuxiliaryEffectSlots)
            {
                api.alDeleteAuxiliaryEffectSlots(1, &reverbSlot);
                reverbSlot = 0;
            }
            if (reverbEffect != 0 && api.alDeleteEffects)
            {
                api.alDeleteEffects(1, &reverbEffect);
                reverbEffect = 0;
            }
            api.alcMakeContextCurrent(nullptr);
        }

        if (context && api.alcDestroyContext) api.alcDestroyContext(context);
        context = nullptr;
        if (device && api.alcCloseDevice) api.alcCloseDevice(device);
        device = nullptr;
        musicSource = 0;
        musicBuffers.fill(0);
        efxAvailable.store(false);
        appliedPaused = false;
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

        InitializeEfx();

        api.alGenSources(1, &musicSource);
        if (api.alGetError() != AL_NO_ERROR || musicSource == 0)
        {
            error = "OpenAL Soft could not create the music stream source";
            return false;
        }
        api.alSourcei(musicSource, AL_SOURCE_RELATIVE, AL_TRUE);
        api.alSource3f(musicSource, AL_POSITION, 0.0f, 0.0f, -1.0f);
        api.alSourcef(musicSource, AL_ROLLOFF_FACTOR, 0.0f);
        AttachReverb(musicSource);

        api.alGenBuffers(static_cast<ALsizei>(musicBuffers.size()), musicBuffers.data());
        if (api.alGetError() != AL_NO_ERROR ||
            std::any_of(musicBuffers.begin(), musicBuffers.end(), [](ALuint buffer) { return buffer == 0; }))
        {
            error = "OpenAL Soft could not create the music stream buffers";
            return false;
        }

        for (ALuint buffer : musicBuffers)
        {
            if (!RenderBuffer(buffer))
            {
                error = "OpenAL Soft rejected a music stream buffer";
                return false;
            }
        }

        api.alSourceQueueBuffers(musicSource, static_cast<ALsizei>(musicBuffers.size()), musicBuffers.data());
        if (api.alGetError() != AL_NO_ERROR)
        {
            error = "OpenAL Soft could not queue the music stream buffers";
            return false;
        }
        api.alSourcePlay(musicSource);
        if (api.alGetError() != AL_NO_ERROR)
        {
            error = "OpenAL Soft could not start the music stream";
            return false;
        }
        return true;
    }

    void TakePendingState()
    {
        BuildAudioBackendState state;
        bool hasState = false;
        {
            std::lock_guard<std::mutex> lock(commandMutex);
            if (hasPendingState)
            {
                state = std::move(pendingState);
                pendingState = {};
                hasPendingState = false;
                hasState = true;
            }
        }
        if (hasState) ApplyState(state);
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
            TakePendingState();
            UpdateVoicePlayback();
            UpdateMusicStream();

            std::unique_lock<std::mutex> lock(commandMutex);
            commandChanged.wait_for(lock, std::chrono::milliseconds(2),
                [this]() { return hasPendingState || !running.load(); });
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
        renderMusic = std::move(callback);
        mixSamples.assign(static_cast<std::size_t>(StreamFramesPerBuffer) * 2, 0.0f);
        outputSamples.assign(mixSamples.size(), 0);
        {
            std::lock_guard<std::mutex> lock(commandMutex);
            pendingState = {};
            hasPendingState = false;
            finishedHandles.clear();
        }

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
            renderMusic = nullptr;
            mixSamples.clear();
            outputSamples.clear();
            UnloadLibrary();
            return false;
        }

        const std::string startupError = ready.get();
        if (!startupError.empty())
        {
            running.store(false);
            commandChanged.notify_all();
            if (worker.joinable()) worker.join();
            if (error) *error = startupError;
            sampleRate = 0;
            renderMusic = nullptr;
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
        commandChanged.notify_all();
        if (worker.joinable()) worker.join();
        UnloadLibrary();
        sampleRate = 0;
        renderMusic = nullptr;
        mixSamples.clear();
        outputSamples.clear();
        {
            std::lock_guard<std::mutex> lock(commandMutex);
            pendingState = {};
            hasPendingState = false;
            finishedHandles.clear();
        }
        completedHandles.clear();
    }

    void Submit(const BuildAudioBackendState &state)
    {
        {
            std::lock_guard<std::mutex> lock(commandMutex);
            pendingState = state;
            hasPendingState = true;
        }
        commandChanged.notify_one();
    }

    void CollectFinished(std::vector<std::int32_t> &handles)
    {
        std::lock_guard<std::mutex> lock(commandMutex);
        handles.insert(handles.end(), finishedHandles.begin(), finishedHandles.end());
        finishedHandles.clear();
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

bool BuildOpenALAudioBackend::HasEfxReverb() const noexcept
{
    return implementation_ && implementation_->efxAvailable.load();
}

void BuildOpenALAudioBackend::SubmitVoiceState(const BuildAudioBackendState &state)
{
    if (implementation_) implementation_->Submit(state);
}

void BuildOpenALAudioBackend::CollectFinishedVoices(std::vector<std::int32_t> &handles)
{
    if (implementation_) implementation_->CollectFinished(handles);
}
