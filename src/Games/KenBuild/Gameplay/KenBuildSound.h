#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// Sound effects for KenBuild. Effects come from the original WAVES.KWV bank
// (a sample bank, not a RIFF file) and are played through the engine mixer.
class KenBuildSound final
{
public:
    struct Wave
    {
        std::string name; // upper case, up to 16 characters
        std::vector<std::uint8_t> samples; // unsigned 8-bit mono at 11025 Hz
        std::uint32_t repeatStart = 0;
        std::uint32_t repeatLength = 0;
        std::int32_t fineTune = 0;
    };

    // Layout: i32 version (0), i32 count, count * {char[16] name, i32 length,
    // i32 repeatStart, i32 repeatLength, i32 fineTune}, then all sample data.
    // Rejects truncated, oversized or inconsistent banks.
    static bool ParseBank(const std::uint8_t *data, std::size_t size, std::vector<Wave> &waves);

    // Loads WAVES.KWV if present. A missing bank is not an error: the game
    // simply runs silent. Returns the number of effects loaded.
    std::size_t Initialize(const BuildGameImports &imports);
    void Shutdown() noexcept;
    bool IsAvailable() const noexcept { return !ids_.empty(); }
    bool Has(const std::string &name) const;

    // frequency: 4096 is the recorded pitch, 2048 is an octave down.
    // volume: 0..256. The position is in map units and is turned into pan and
    // attenuation relative to the camera.
    void Play(const std::string &name, std::int32_t frequency, std::int32_t volume, double x, double y);
    // Same, but heard at full volume in both ears (player's own sounds).
    void PlayLocal(const std::string &name, std::int32_t frequency, std::int32_t volume);

    // Pitch jitter source. The original used krand(); this is a private
    // generator so playback never perturbs gameplay random numbers.
    std::int32_t Jitter(std::int32_t mask);

private:
    std::int32_t Find(const std::string &name) const;

    const BuildGameImports *imports_ = nullptr;
    std::unordered_map<std::string, std::int32_t> ids_;
    std::uint32_t random_ = 0x9E3779B9u;
};
