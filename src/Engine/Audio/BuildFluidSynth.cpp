#include "BuildFluidSynth.h"

#include <algorithm>
#include <cstddef>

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

namespace
{
using SettingsNew = void *(*)();
using SettingsDelete = void (*)(void *);
using SettingsSetNum = int (*)(void *, const char *, double);
using SettingsSetInt = int (*)(void *, const char *, int);
using SynthNew = void *(*)(void *);
using SynthDelete = int (*)(void *);
using SynthSfLoad = int (*)(void *, const char *, int);
using SynthNoteOn = int (*)(void *, int, int, int);
using SynthNoteOff = int (*)(void *, int, int);
using SynthControl = int (*)(void *, int, int, int);
using SynthProgram = int (*)(void *, int, int);
using SynthBend = int (*)(void *, int, int);
using SynthAll = int (*)(void *, int);
using SynthReset = int (*)(void *);
using SynthGain = void (*)(void *, float);
using SynthWrite = int (*)(void *, int, void *, int, int, void *, int, int);

#if defined(_WIN32)
using LibraryHandle = HMODULE;
LibraryHandle OpenLibrary(const char *name) { return LoadLibraryA(name); }
void *FindSymbol(LibraryHandle library, const char *name)
{
    return reinterpret_cast<void *>(GetProcAddress(library, name));
}
const char *const LibraryNames[] = { "libfluidsynth-3.dll", "libfluidsynth-2.dll", "fluidsynth.dll" };
#else
using LibraryHandle = void *;
LibraryHandle OpenLibrary(const char *name) { return dlopen(name, RTLD_NOW | RTLD_LOCAL); }
void *FindSymbol(LibraryHandle library, const char *name) { return dlsym(library, name); }
#if defined(__APPLE__)
const char *const LibraryNames[] = { "libfluidsynth.3.dylib", "libfluidsynth.dylib" };
#else
const char *const LibraryNames[] = { "libfluidsynth.so.3", "libfluidsynth.so.2", "libfluidsynth.so" };
#endif
#endif

// The library is opened once and kept for the life of the process. Unloading
// it is unsafe because its dependencies register GObject types that cannot be
// registered a second time after a reload.
LibraryHandle OpenFluidSynthLibrary()
{
    static LibraryHandle library = []() -> LibraryHandle
    {
        for (const char *name : LibraryNames)
            if (LibraryHandle opened = OpenLibrary(name)) return opened;
        return nullptr;
    }();
    return library;
}

template <typename Function>
bool Resolve(LibraryHandle library, const char *name, Function &out)
{
    out = reinterpret_cast<Function>(FindSymbol(library, name));
    return out != nullptr;
}

constexpr float SynthGainValue = 0.7f;
}

struct BuildFluidSynth::Api
{
    LibraryHandle library = nullptr;
    SettingsNew settingsNew = nullptr;
    SettingsDelete settingsDelete = nullptr;
    SettingsSetNum setNum = nullptr;
    SettingsSetInt setInt = nullptr;
    SynthNew synthNew = nullptr;
    SynthDelete synthDelete = nullptr;
    SynthSfLoad sfLoad = nullptr;
    SynthNoteOn noteOn = nullptr;
    SynthNoteOff noteOff = nullptr;
    SynthControl control = nullptr;
    SynthProgram program = nullptr;
    SynthBend bend = nullptr;
    SynthAll allNotesOff = nullptr;
    SynthAll allSoundsOff = nullptr;
    SynthReset reset = nullptr;
    SynthGain gain = nullptr;
    SynthWrite write = nullptr;
};

BuildFluidSynth::~BuildFluidSynth()
{
    Close();
}

bool BuildFluidSynth::IsLibraryAvailable()
{
    return OpenFluidSynthLibrary() != nullptr;
}

bool BuildFluidSynth::Open(std::uint32_t sampleRate, const std::string &soundFontPath, std::string *error)
{
    Close();
    const auto fail = [&](const std::string &message)
    {
        if (error) *error = message;
        Close();
        return false;
    };

    api_ = new Api();
    api_->library = OpenFluidSynthLibrary();
    if (!api_->library) return fail("FluidSynth library was not found");

    Api &api = *api_;
    const bool resolved =
        Resolve(api.library, "new_fluid_settings", api.settingsNew) &&
        Resolve(api.library, "delete_fluid_settings", api.settingsDelete) &&
        Resolve(api.library, "fluid_settings_setnum", api.setNum) &&
        Resolve(api.library, "fluid_settings_setint", api.setInt) &&
        Resolve(api.library, "new_fluid_synth", api.synthNew) &&
        Resolve(api.library, "delete_fluid_synth", api.synthDelete) &&
        Resolve(api.library, "fluid_synth_sfload", api.sfLoad) &&
        Resolve(api.library, "fluid_synth_noteon", api.noteOn) &&
        Resolve(api.library, "fluid_synth_noteoff", api.noteOff) &&
        Resolve(api.library, "fluid_synth_cc", api.control) &&
        Resolve(api.library, "fluid_synth_program_change", api.program) &&
        Resolve(api.library, "fluid_synth_pitch_bend", api.bend) &&
        Resolve(api.library, "fluid_synth_all_notes_off", api.allNotesOff) &&
        Resolve(api.library, "fluid_synth_all_sounds_off", api.allSoundsOff) &&
        Resolve(api.library, "fluid_synth_system_reset", api.reset) &&
        Resolve(api.library, "fluid_synth_set_gain", api.gain) &&
        Resolve(api.library, "fluid_synth_write_float", api.write);
    if (!resolved) return fail("FluidSynth library is missing required functions");

    settings_ = api.settingsNew();
    if (!settings_) return fail("FluidSynth could not create its settings");
    api.setNum(settings_, "synth.sample-rate", static_cast<double>(sampleRate != 0 ? sampleRate : 44100));
    api.setInt(settings_, "synth.polyphony", 128);

    synth_ = api.synthNew(settings_);
    if (!synth_) return fail("FluidSynth could not create a synthesizer");
    if (api.sfLoad(synth_, soundFontPath.c_str(), 1) < 0)
        return fail("FluidSynth could not load sound font " + soundFontPath);
    api.gain(synth_, SynthGainValue);
    return true;
}

void BuildFluidSynth::Close() noexcept
{
    if (api_)
    {
        if (synth_ && api_->synthDelete) api_->synthDelete(synth_);
        if (settings_ && api_->settingsDelete) api_->settingsDelete(settings_);
        delete api_;
    }
    api_ = nullptr;
    synth_ = nullptr;
    settings_ = nullptr;
}

void BuildFluidSynth::NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity)
{
    if (!synth_) return;
    if (velocity == 0) api_->noteOff(synth_, channel, note);
    else api_->noteOn(synth_, channel, note, velocity);
}

void BuildFluidSynth::NoteOff(std::uint8_t channel, std::uint8_t note)
{
    if (synth_) api_->noteOff(synth_, channel, note);
}

void BuildFluidSynth::Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value)
{
    if (synth_) api_->control(synth_, channel, controller, value);
}

void BuildFluidSynth::Program(std::uint8_t channel, std::uint8_t program)
{
    if (synth_) api_->program(synth_, channel, program);
}

void BuildFluidSynth::PitchBend(std::uint8_t channel, std::uint16_t value)
{
    if (synth_) api_->bend(synth_, channel, std::min<int>(value, 16383));
}

void BuildFluidSynth::AllNotesOff()
{
    if (!synth_) return;
    for (int channel = 0; channel < 16; ++channel) api_->allNotesOff(synth_, channel);
}

void BuildFluidSynth::AllSoundsOff()
{
    if (!synth_) return;
    for (int channel = 0; channel < 16; ++channel) api_->allSoundsOff(synth_, channel);
}

void BuildFluidSynth::Reset()
{
    if (synth_) api_->reset(synth_);
}

void BuildFluidSynth::Render(float *interleavedStereo, std::uint32_t frames, float gain)
{
    if (!synth_ || !interleavedStereo || frames == 0) return;
    if (left_.size() < frames)
    {
        left_.resize(frames);
        right_.resize(frames);
    }
    api_->write(synth_, static_cast<int>(frames), left_.data(), 0, 1, right_.data(), 0, 1);
    for (std::uint32_t i = 0; i < frames; ++i)
    {
        interleavedStereo[i * 2] += left_[i] * gain;
        interleavedStereo[i * 2 + 1] += right_[i] * gain;
    }
}
