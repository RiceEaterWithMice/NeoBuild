#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Thin wrapper that drives the FluidSynth library when it is installed.
//
// The library is loaded at run time (dlopen/LoadLibrary) instead of being
// linked, so builds do not need FluidSynth headers or import libraries and the
// engine keeps working without it. FluidSynth is LGPL-2.1; loading it as a
// separate shared library keeps it replaceable by the user. Only plain C entry
// points are used, declared locally with opaque handle types.
class BuildFluidSynth final
{
public:
    BuildFluidSynth() = default;
    ~BuildFluidSynth();

    BuildFluidSynth(const BuildFluidSynth &) = delete;
    BuildFluidSynth &operator=(const BuildFluidSynth &) = delete;

    // Loads the library, creates a synth at `sampleRate` and loads the sound
    // font. Returns false and fills `error` when any step fails.
    bool Open(std::uint32_t sampleRate, const std::string &soundFontPath, std::string *error);
    void Close() noexcept;
    bool IsOpen() const noexcept { return synth_ != nullptr; }

    void NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity);
    void NoteOff(std::uint8_t channel, std::uint8_t note);
    void Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value);
    void Program(std::uint8_t channel, std::uint8_t program);
    // `value` is the 14-bit MIDI bend, 0..16383 with 8192 at center.
    void PitchBend(std::uint8_t channel, std::uint16_t value);
    void AllNotesOff();
    void AllSoundsOff();
    void Reset();

    // Adds `frames` stereo frames, scaled by `gain`, into `interleavedStereo`.
    void Render(float *interleavedStereo, std::uint32_t frames, float gain);

    // True when the shared library can be loaded on this machine.
    static bool IsLibraryAvailable();

private:
    struct Api;
    Api *api_ = nullptr;
    void *settings_ = nullptr;
    void *synth_ = nullptr;
    std::vector<float> left_;
    std::vector<float> right_;
};
