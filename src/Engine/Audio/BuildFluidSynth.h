#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Wrapper around the FluidSynth C API. This is the engine's only MIDI
// synthesizer; the engine does not contain a replacement software synth.
class BuildFluidSynth final
{
public:
    BuildFluidSynth() = default;
    ~BuildFluidSynth();
    BuildFluidSynth(const BuildFluidSynth &) = delete;
    BuildFluidSynth &operator=(const BuildFluidSynth &) = delete;

    bool Open(std::uint32_t sampleRate, std::string *error = nullptr);
    bool LoadSoundFont(const std::string &soundFontPath, std::string *error = nullptr);
    void UnloadSoundFont() noexcept;
    void Close() noexcept;
    bool IsOpen() const noexcept { return synth_ != nullptr; }
    bool HasSoundFont() const noexcept { return soundFontId_ >= 0; }

    void NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity);
    void NoteOff(std::uint8_t channel, std::uint8_t note);
    void Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value);
    void Program(std::uint8_t channel, std::uint8_t program);
    void PitchBend(std::uint8_t channel, std::uint16_t value);
    void AllNotesOff();
    void AllSoundsOff();
    void Reset();
    void Render(float *interleavedStereo, std::uint32_t frames, float gain);

private:
#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    struct Api;
    static Api *GetApi();
#endif
    void *settings_ = nullptr;
    void *synth_ = nullptr;
    int soundFontId_ = -1;
    std::vector<float> left_;
    std::vector<float> right_;
};
