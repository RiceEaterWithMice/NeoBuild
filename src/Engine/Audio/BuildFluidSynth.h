/**
 * @file BuildFluidSynth.h
 * @brief Defines the FluidSynth wrapper used to render MIDI notes into audio samples.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Wrapper around the FluidSynth C API. This is the engine's only MIDI
// synthesizer; the engine does not contain a replacement software synth.
/**
 * @brief Wraps FluidSynth settings, the synthesizer and the loaded SoundFont for MIDI playback.
 */

class BuildFluidSynth final
{
public:
    BuildFluidSynth() = default;
    ~BuildFluidSynth();
    BuildFluidSynth(const BuildFluidSynth &) = delete;
    BuildFluidSynth &operator=(const BuildFluidSynth &) = delete;

    /**
     * @brief Creates the FluidSynth settings and synthesizer at the requested sample rate.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Open(std::uint32_t sampleRate, std::string *error = nullptr);
    /**
     * @brief Loads the supplied SoundFont and makes its instruments available to MIDI playback.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadSoundFont(const std::string &soundFontPath, std::string *error = nullptr);
    /**
     * @brief Stops notes from the current SoundFont and unloads it from the synthesizer.
     */

    void UnloadSoundFont() noexcept;
    /**
     * @brief Stops the synthesizer and releases its SoundFont and settings.
     */

    void Close() noexcept;
    bool IsOpen() const noexcept { return synth_ != nullptr; }
    bool HasSoundFont() const noexcept { return soundFontId_ >= 0; }

    /**
     * @brief Starts the requested MIDI note on the supplied channel.
     */

    void NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity);
    /**
     * @brief Releases the requested MIDI note on the supplied channel.
     */

    void NoteOff(std::uint8_t channel, std::uint8_t note);
    /**
     * @brief Sends a MIDI controller value to the synthesizer.
     * @param value New value to store.
     */

    void Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value);
    /**
     * @brief Changes the instrument program on the supplied MIDI channel.
     */

    void Program(std::uint8_t channel, std::uint8_t program);
    /**
     * @brief Applies the MIDI pitch-bend value to the supplied channel.
     * @param value New value to store.
     */

    void PitchBend(std::uint8_t channel, std::uint16_t value);
    /**
     * @brief Sends the MIDI all-notes-off command on every channel.
     */

    void AllNotesOff();
    /**
     * @brief Stops all sounding notes and voices immediately.
     */

    void AllSoundsOff();
    /**
     * @brief Resets the synthesizer channels and clears any active MIDI notes.
     */

    void Reset();
    /**
     * @brief Renders FluidSynth output into the supplied stereo sample buffer.
     */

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
