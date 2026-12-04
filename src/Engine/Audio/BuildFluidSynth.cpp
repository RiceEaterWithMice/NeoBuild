/**
 * @file BuildFluidSynth.cpp
 * @brief Connects MIDI playback to the required FluidSynth library.
 */
#include "BuildFluidSynth.h"

#include <fluidsynth.h>

#include <algorithm>
#include <limits>

#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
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
#include <cstdlib>
#endif

#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
/**
 * @brief Stores or manages the build fluid synth data used by this part of the project.
 */
struct BuildFluidSynth::Api
{
    void *library = nullptr;
    fluid_settings_t *(*new_fluid_settings)() = nullptr;
    void (*delete_fluid_settings)(fluid_settings_t *) = nullptr;
    int (*fluid_settings_setnum)(fluid_settings_t *, const char *, double) = nullptr;
    int (*fluid_settings_setint)(fluid_settings_t *, const char *, int) = nullptr;
    fluid_synth_t *(*new_fluid_synth)(fluid_settings_t *) = nullptr;
    void (*delete_fluid_synth)(fluid_synth_t *) = nullptr;
    int (*fluid_synth_sfload)(fluid_synth_t *, const char *, int) = nullptr;
    int (*fluid_synth_sfunload)(fluid_synth_t *, int, int) = nullptr;
    int (*fluid_synth_noteon)(fluid_synth_t *, int, int, int) = nullptr;
    int (*fluid_synth_noteoff)(fluid_synth_t *, int, int) = nullptr;
    int (*fluid_synth_cc)(fluid_synth_t *, int, int, int) = nullptr;
    int (*fluid_synth_program_change)(fluid_synth_t *, int, int) = nullptr;
    int (*fluid_synth_pitch_bend)(fluid_synth_t *, int, int) = nullptr;
    int (*fluid_synth_all_notes_off)(fluid_synth_t *, int) = nullptr;
    int (*fluid_synth_all_sounds_off)(fluid_synth_t *, int) = nullptr;
    int (*fluid_synth_system_reset)(fluid_synth_t *) = nullptr;
    void (*fluid_synth_set_gain)(fluid_synth_t *, float) = nullptr;
    int (*fluid_synth_write_float)(fluid_synth_t *, int, void *, int, int, void *, int, int) = nullptr;
    bool valid = false;
};
#endif

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
/**
 * @brief Handles open fluid synth library for this part of NeoBuild.
 */
void *OpenFluidSynthLibrary()
{
#if defined(_WIN32)
    return static_cast<void *>(LoadLibraryA("libfluidsynth-3.dll"));
#else
    if (const char *configured = std::getenv("FLUIDSYNTH_LIBRARY"))
    {
        if (*configured != '\\0')
            if (void *library = dlopen(configured, RTLD_NOW | RTLD_LOCAL))
                return library;
    }
#if defined(__APPLE__)
    const char *candidates[] = {
        "/opt/homebrew/opt/fluid-synth/lib/libfluidsynth.3.dylib",
        "/usr/local/opt/fluid-synth/lib/libfluidsynth.3.dylib",
        "libfluidsynth.3.dylib",
        "libfluidsynth.dylib"
    };
#else
    const char *candidates[] = {
        "libfluidsynth.so.3",
        "libfluidsynth.so"
    };
#endif
    for (const char *candidate : candidates)
        if (void *library = dlopen(candidate, RTLD_NOW | RTLD_LOCAL))
            return library;
    return nullptr;
#endif
}

template <typename Function>
/**
 * @brief Handles resolve fluid synth symbol for this part of NeoBuild.
 * @param library The library value used by this operation.
 * @param name Name of the item to find.
 * @param function The function value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ResolveFluidSynthSymbol(void *library, const char *name, Function &function)
{
#if defined(_WIN32)
    function = reinterpret_cast<Function>(GetProcAddress(static_cast<HMODULE>(library), name));
#else
    function = reinterpret_cast<Function>(dlsym(library, name));
#endif
    return function != nullptr;
}
#define FLUIDSYNTH_CALL(function, ...) BuildFluidSynth::GetApi()->function(__VA_ARGS__)
#else
#define FLUIDSYNTH_CALL(function, ...) function(__VA_ARGS__)
#endif
}

#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
/**
 * @brief Returns the current api.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
BuildFluidSynth::Api *BuildFluidSynth::GetApi()
{
    static Api api = []()
    {
        Api loaded;
        loaded.library = OpenFluidSynthLibrary();
        if (!loaded.library) return loaded;
        bool valid = true;
        valid = ResolveFluidSynthSymbol(loaded.library, "new_fluid_settings", loaded.new_fluid_settings) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "delete_fluid_settings", loaded.delete_fluid_settings) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_settings_setnum", loaded.fluid_settings_setnum) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_settings_setint", loaded.fluid_settings_setint) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "new_fluid_synth", loaded.new_fluid_synth) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "delete_fluid_synth", loaded.delete_fluid_synth) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_sfload", loaded.fluid_synth_sfload) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_sfunload", loaded.fluid_synth_sfunload) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_noteon", loaded.fluid_synth_noteon) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_noteoff", loaded.fluid_synth_noteoff) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_cc", loaded.fluid_synth_cc) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_program_change", loaded.fluid_synth_program_change) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_pitch_bend", loaded.fluid_synth_pitch_bend) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_all_notes_off", loaded.fluid_synth_all_notes_off) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_all_sounds_off", loaded.fluid_synth_all_sounds_off) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_system_reset", loaded.fluid_synth_system_reset) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_set_gain", loaded.fluid_synth_set_gain) && valid;
        valid = ResolveFluidSynthSymbol(loaded.library, "fluid_synth_write_float", loaded.fluid_synth_write_float) && valid;
        loaded.valid = valid;
        return loaded;
    }();
    return api.valid ? &api : nullptr;
}
#endif

/**
 * @brief Handles ~build fluid synth for this part of NeoBuild.
 * @return The ~build fluid synth value.
 */
BuildFluidSynth::~BuildFluidSynth()
{
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    Close();
}

bool BuildFluidSynth::Open(std::uint32_t sampleRate, std::string *error)
{
    /**
     * @brief Handles close for this part of NeoBuild.
     * @return The close value.
     */
    Close();
    if (error) error->clear();
    const auto fail = [&](const char *message)
    {
        if (error) *error = message;
        /**
         * @brief Handles close for this part of NeoBuild.
         * @return The close value.
         */
        Close();
        return false;
    };
#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    if (!GetApi()) return fail("FluidSynth runtime library could not be loaded");
#endif
    if (sampleRate == 0) sampleRate = 44100;
    settings_ = FLUIDSYNTH_CALL(new_fluid_settings);
    if (!settings_) return fail("FluidSynth could not create settings");
    auto *settings = static_cast<fluid_settings_t *>(settings_);
    if (FLUIDSYNTH_CALL(fluid_settings_setnum, settings, "synth.sample-rate",
                                  static_cast<double>(sampleRate)) != FLUID_OK)
        return fail("FluidSynth rejected the requested sample rate");
    if (FLUIDSYNTH_CALL(fluid_settings_setint, settings, "synth.polyphony", 128) != FLUID_OK)
        return fail("FluidSynth rejected the requested polyphony");
    synth_ = FLUIDSYNTH_CALL(new_fluid_synth, settings);
    if (!synth_) return fail("FluidSynth could not create the synthesizer");
    /**
     * @brief Handles fluidsynth_call for this part of NeoBuild.
     * @param fluid_synth_set_gain The fluid_synth_set_gain value used by this operation.
     * @param f The f value used by this operation.
     * @return The fluidsynth_call value.
     */
    FLUIDSYNTH_CALL(fluid_synth_set_gain, static_cast<fluid_synth_t *>(synth_), 0.7f);
    return true;
}

bool BuildFluidSynth::LoadSoundFont(const std::string &soundFontPath, std::string *error)
{
    if (error) error->clear();
    if (!synth_)
    {
        if (error) *error = "FluidSynth is not initialized";
        return false;
    }
    auto *synth = static_cast<fluid_synth_t *>(synth_);
    const int newSoundFont = FLUIDSYNTH_CALL(fluid_synth_sfload, synth, soundFontPath.c_str(), 1);
    if (newSoundFont < 0)
    {
        if (error) *error = "FluidSynth could not load sound font " + soundFontPath;
        return false;
    }
    if (soundFontId_ >= 0)
    {
        if (FLUIDSYNTH_CALL(fluid_synth_sfunload, synth, soundFontId_, 1) < 0)
        {
            /**
             * @brief Handles fluidsynth_call for this part of NeoBuild.
             * @param fluid_synth_sfunload The fluid_synth_sfunload value used by this operation.
             * @param synth The synth value used by this operation.
             * @param newSoundFont The new sound font value used by this operation.
             * @return The fluidsynth_call value.
             */
            FLUIDSYNTH_CALL(fluid_synth_sfunload, synth, newSoundFont, 1);
            if (error) *error = "FluidSynth could not unload the previous sound font";
            return false;
        }
    }
    soundFontId_ = newSoundFont;
    return true;
}

void BuildFluidSynth::UnloadSoundFont() noexcept
{
    if (!synth_ || soundFontId_ < 0) return;
    auto *synth = static_cast<fluid_synth_t *>(synth_);
    /**
     * @brief Handles all sounds off for this part of NeoBuild.
     * @return The all sounds off value.
     */
    AllSoundsOff();
    /**
     * @brief Handles fluidsynth_call for this part of NeoBuild.
     * @param fluid_synth_sfunload The fluid_synth_sfunload value used by this operation.
     * @param synth The synth value used by this operation.
     * @param soundFontId_ The sound font id_ value used by this operation.
     * @return The fluidsynth_call value.
     */
    FLUIDSYNTH_CALL(fluid_synth_sfunload, synth, soundFontId_, 1);
    soundFontId_ = -1;
}

void BuildFluidSynth::Close() noexcept
{
    if (synth_)
    {
        /**
         * @brief Handles unload sound font for this part of NeoBuild.
         * @return The unload sound font value.
         */
        UnloadSoundFont();
        /**
         * @brief Handles fluidsynth_call for this part of NeoBuild.
         * @param delete_fluid_synth The delete_fluid_synth value used by this operation.
         * @return The fluidsynth_call value.
         */
        FLUIDSYNTH_CALL(delete_fluid_synth, static_cast<fluid_synth_t *>(synth_));
    }
    if (settings_)
        /**
         * @brief Handles fluidsynth_call for this part of NeoBuild.
         * @param delete_fluid_settings The delete_fluid_settings value used by this operation.
         * @return The fluidsynth_call value.
         */
        FLUIDSYNTH_CALL(delete_fluid_settings, static_cast<fluid_settings_t *>(settings_));
    synth_ = nullptr;
    settings_ = nullptr;
    soundFontId_ = -1;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    left_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    right_.clear();
}

void BuildFluidSynth::NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity)
{
    if (!synth_) return;
    auto *synth = static_cast<fluid_synth_t *>(synth_);
    if (velocity == 0) FLUIDSYNTH_CALL(fluid_synth_noteoff, synth, channel, note);
    /**
     * @brief Handles fluidsynth_call for this part of NeoBuild.
     * @param fluid_synth_noteon The fluid_synth_noteon value used by this operation.
     * @param synth The synth value used by this operation.
     * @param channel The channel value used by this operation.
     * @param note The note value used by this operation.
     * @param velocity The velocity value used by this operation.
     * @return The fluidsynth_call value.
     */
    else FLUIDSYNTH_CALL(fluid_synth_noteon, synth, channel, note, velocity);
}
void BuildFluidSynth::NoteOff(std::uint8_t channel, std::uint8_t note)
{
    if (synth_) FLUIDSYNTH_CALL(fluid_synth_noteoff, static_cast<fluid_synth_t *>(synth_), channel, note);
}
void BuildFluidSynth::Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value)
{
    if (synth_) FLUIDSYNTH_CALL(fluid_synth_cc, static_cast<fluid_synth_t *>(synth_), channel, controller, value);
}
void BuildFluidSynth::Program(std::uint8_t channel, std::uint8_t program)
{
    if (synth_) FLUIDSYNTH_CALL(fluid_synth_program_change, static_cast<fluid_synth_t *>(synth_), channel, program);
}
void BuildFluidSynth::PitchBend(std::uint8_t channel, std::uint16_t value)
{
    if (synth_) FLUIDSYNTH_CALL(fluid_synth_pitch_bend, static_cast<fluid_synth_t *>(synth_), channel,
                                std::min<int>(value, 16383));
}
void BuildFluidSynth::AllNotesOff()
{
    if (!synth_) return;
    auto *synth = static_cast<fluid_synth_t *>(synth_);
    for (int channel = 0; channel < 16; ++channel)
        /**
         * @brief Handles fluidsynth_call for this part of NeoBuild.
         * @param fluid_synth_all_notes_off The fluid_synth_all_notes_off value used by this operation.
         * @param synth The synth value used by this operation.
         * @param channel The channel value used by this operation.
         * @return The fluidsynth_call value.
         */
        FLUIDSYNTH_CALL(fluid_synth_all_notes_off, synth, channel);
}
void BuildFluidSynth::AllSoundsOff()
{
    if (!synth_) return;
    auto *synth = static_cast<fluid_synth_t *>(synth_);
    for (int channel = 0; channel < 16; ++channel)
        /**
         * @brief Handles fluidsynth_call for this part of NeoBuild.
         * @param fluid_synth_all_sounds_off The fluid_synth_all_sounds_off value used by this operation.
         * @param synth The synth value used by this operation.
         * @param channel The channel value used by this operation.
         * @return The fluidsynth_call value.
         */
        FLUIDSYNTH_CALL(fluid_synth_all_sounds_off, synth, channel);
}
void BuildFluidSynth::Reset()
{
    if (synth_) FLUIDSYNTH_CALL(fluid_synth_system_reset, static_cast<fluid_synth_t *>(synth_));
}
void BuildFluidSynth::Render(float *interleavedStereo, std::uint32_t frames, float gain)
{
    if (!synth_ || soundFontId_ < 0 || !interleavedStereo || frames == 0 ||
        frames > static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        return;
    if (left_.size() < frames)
    {
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param frames The frames value used by this operation.
         * @return The resize value.
         */
        left_.resize(frames);
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param frames The frames value used by this operation.
         * @return The resize value.
         */
        right_.resize(frames);
    }
    const int rendered = FLUIDSYNTH_CALL(fluid_synth_write_float, static_cast<fluid_synth_t *>(synth_),
                                         static_cast<int>(frames), left_.data(), 0, 1,
                                         /**
                                          * @brief Handles data for this part of NeoBuild.
                                          * @return The data value.
                                          */
                                         right_.data(), 0, 1);
    if (rendered < 0) return;
    for (std::uint32_t i = 0; i < frames; ++i)
    {
        interleavedStereo[i * 2] += left_[i] * gain;
        interleavedStereo[i * 2 + 1] += right_[i] * gain;
    }
}
#undef FLUIDSYNTH_CALL
