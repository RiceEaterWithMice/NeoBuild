/**
 * @file BuildFluidSynth.h
 * @brief Connects MIDI playback to the required FluidSynth library.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Wrapper around the FluidSynth C API. This is the engine's only MIDI
// synthesizer; the engine does not contain a replacement software synth.
/**
 * @brief Provides the build fluid synth operations used by this part of NeoBuild.
 */
class BuildFluidSynth final
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildFluidSynth() = default;
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildFluidSynth();
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildFluidSynth(const BuildFluidSynth &) = delete;
    BuildFluidSynth &operator=(const BuildFluidSynth &) = delete;

    /**
     * @brief Handles open for this object.
     * @param sampleRate The sample rate value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Open(std::uint32_t sampleRate, std::string *error = nullptr);
    /**
     * @brief Loads sound font from the configured game data.
     * @param soundFontPath The sound font path value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadSoundFont(const std::string &soundFontPath, std::string *error = nullptr);
    /**
     * @brief Handles unload sound font for this object.
     */
    void UnloadSoundFont() noexcept;
    /**
     * @brief Handles close for this object.
     */
    void Close() noexcept;
    /**
     * @brief Checks whether open is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsOpen() const noexcept { return synth_ != nullptr; }
    /**
     * @brief Checks whether this object has sound font.
     * @return true when the condition is met; otherwise false.
     */
    bool HasSoundFont() const noexcept { return soundFontId_ >= 0; }

    /**
     * @brief Handles note on for this object.
     * @param channel The channel value used by this operation.
     * @param note The note value used by this operation.
     * @param velocity The velocity value used by this operation.
     */
    void NoteOn(std::uint8_t channel, std::uint8_t note, std::uint8_t velocity);
    /**
     * @brief Handles note off for this object.
     * @param channel The channel value used by this operation.
     * @param note The note value used by this operation.
     */
    void NoteOff(std::uint8_t channel, std::uint8_t note);
    /**
     * @brief Handles controller for this object.
     * @param channel The channel value used by this operation.
     * @param controller The controller value used by this operation.
     * @param value New value to store.
     */
    void Controller(std::uint8_t channel, std::uint8_t controller, std::uint8_t value);
    /**
     * @brief Handles program for this object.
     * @param channel The channel value used by this operation.
     * @param program The program value used by this operation.
     */
    void Program(std::uint8_t channel, std::uint8_t program);
    /**
     * @brief Handles pitch bend for this object.
     * @param channel The channel value used by this operation.
     * @param value New value to store.
     */
    void PitchBend(std::uint8_t channel, std::uint16_t value);
    /**
     * @brief Handles all notes off for this object.
     */
    void AllNotesOff();
    /**
     * @brief Handles all sounds off for this object.
     */
    void AllSoundsOff();
    /**
     * @brief Restores this object to its starting state.
     */
    void Reset();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param interleavedStereo The interleaved stereo value used by this operation.
     * @param frames The frames value used by this operation.
     * @param gain The gain value used by this operation.
     */
    void Render(float *interleavedStereo, std::uint32_t frames, float gain);

private:
#if defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    struct Api;
    /**
     * @brief Returns the current api.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    static Api *GetApi();
#endif
    void *settings_ = nullptr;
    void *synth_ = nullptr;
    int soundFontId_ = -1;
    std::vector<float> left_;
    std::vector<float> right_;
};
