#pragma once

#include <Audio/BuildAudio.h>
#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <vector>

class Duke3DSoundBank;

// Map-driven events that the stock maps rely on without any script text:
// ambient sound markers (tile 5) and the vehicle that crashes during the
// opening of Episode 1 (tile 2491 and its helicopter sibling).
class Duke3DMapEventSystem final
{
public:
    bool Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds);
    void Shutdown() noexcept;
    void FixedUpdate(double deltaSeconds);

    // Skips the crash sequence, used when a saved game is restored mid-level.
    void FinishVehicleSequences() noexcept;

    // Applies the screen shake of a nearby explosion to the player camera.
    void ApplyCameraShake(BuildCamera &camera) const noexcept;
    std::int32_t GetShakeTicks() const noexcept { return shakeTicks_; }
    std::size_t GetEmitterCount() const noexcept { return emitters_.size(); }
    std::size_t GetVehicleCount() const noexcept { return vehicles_.size(); }

    static constexpr std::int16_t AmbientMarkerTile = 5;
    static constexpr std::int16_t CrashingVehicleTile = 2491;
    static constexpr std::int16_t ExplosionTile = 1890;

private:
    enum class EmitterMode : std::uint8_t { RangeLoop, SectorRandom, Reverb };

    struct Emitter
    {
        std::size_t sprite = 0;
        EmitterMode mode = EmitterMode::RangeLoop;
        std::int32_t sound = 0;
        std::int32_t radius = 0;
        BuildVoiceHandle voice = 0;
        double cooldown = 0.0;
        bool inside = false;
    };

    struct Vehicle
    {
        std::size_t sprite = 0;
        std::int32_t tick = 0;
        std::int32_t velocity = 292;
        std::int32_t fall = 360;
    };

    struct Flash
    {
        std::size_t sprite = 0;
        double remaining = 0.0;
    };

    void BuildEmitters();
    void BuildVehicles();
    void UpdateEmitters(double deltaSeconds);
    void UpdateVehicles();
    void UpdateFlashes(double deltaSeconds);
    void SpawnFlash(const BuildVector3 &position, std::int16_t sector);
    void Hide(std::size_t spriteIndex) noexcept;
    double DistanceToPlayer(const BuildSprite &sprite) const noexcept;
    void PanVoice(BuildVoiceHandle voice, const BuildSprite &sprite, double radius) const;
    std::uint32_t NextRandom() noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    std::vector<Emitter> emitters_;
    std::vector<Vehicle> vehicles_;
    std::vector<Flash> flashes_;
    double tickAccumulator_ = 0.0;
    std::int32_t shakeTicks_ = 0;
    std::uint32_t random_ = 0x2545F491u;
    bool reverbActive_ = false;
};
