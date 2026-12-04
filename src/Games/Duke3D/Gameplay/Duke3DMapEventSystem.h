/**
 * @file Duke3DMapEventSystem.h
 * @brief Processes events and tags attached to the current map.
 */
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
/**
 * @brief Processes events and tags attached to the current map.
 */
class Duke3DMapEventSystem final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param sounds The sounds value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);
    /**
     * @brief Handles on sector activated for this object.
     * @param sectorIndex The sector index value used by this operation.
     */
    void OnSectorActivated(std::int32_t sectorIndex);
    /**
     * @brief Handles on tag activated for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     */
    void OnTagActivated(std::int16_t lotag, std::int16_t hitag);

    // Skips the crash sequence, used when a saved game is restored mid-level.
    /**
     * @brief Handles finish vehicle sequences for this object.
     */
    void FinishVehicleSequences() noexcept;

    // Applies the screen shake of a nearby explosion to the player camera.
    /**
     * @brief Applies camera shake to the current object or world.
     * @param camera Camera state to read or update.
     */
    void ApplyCameraShake(BuildCamera &camera) const noexcept;
    /**
     * @brief Returns the current shake ticks.
     * @return The shake ticks value.
     */
    std::int32_t GetShakeTicks() const noexcept { return shakeTicks_; }
    /**
     * @brief Returns the current emitter count.
     * @return The emitter count value.
     */
    std::size_t GetEmitterCount() const noexcept { return emitters_.size(); }
    /**
     * @brief Returns the current vehicle count.
     * @return The vehicle count value.
     */
    std::size_t GetVehicleCount() const noexcept { return vehicles_.size(); }

    static constexpr std::int16_t AmbientMarkerTile = 5;
    static constexpr std::int16_t CrashingVehicleTile = 2491;
    static constexpr std::int16_t ExplosionTile = 1890;

private:
    /**
     * @brief Lists the values used for emitter mode.
     */
    enum class EmitterMode : std::uint8_t { SoundMarker, Reverb };

    /**
     * @brief Stores the emitter data used by this part of NeoBuild.
     */
    struct Emitter
    {
        std::size_t sprite = 0;
        EmitterMode mode = EmitterMode::SoundMarker;
        std::int32_t sound = 0;
        std::int32_t alternateSound = 0;
        std::int32_t activeSound = 0;
        std::int32_t radius = 0;
        BuildVoiceHandle voice = 0;
        bool activated = false;
    };

    /**
     * @brief Stores the vehicle data used by this part of NeoBuild.
     */
    struct Vehicle
    {
        std::size_t sprite = 0;
        std::int32_t tick = 0;
        std::int32_t velocity = 292;
        std::int32_t fall = 360;
    };

    /**
     * @brief Stores the flash data used by this part of NeoBuild.
     */
    struct Flash
    {
        std::size_t sprite = 0;
        double remaining = 0.0;
    };

    /**
     * @brief Handles build emitters for this object.
     */
    void BuildEmitters();
    /**
     * @brief Handles build vehicles for this object.
     */
    void BuildVehicles();
    /**
     * @brief Updates emitters using the elapsed time.
     */
    void UpdateEmitters();
    /**
     * @brief Updates vehicles using the elapsed time.
     */
    void UpdateVehicles();
    /**
     * @brief Updates flashes using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateFlashes(double deltaSeconds);
    /**
     * @brief Handles spawn flash for this object.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     */
    void SpawnFlash(const BuildVector3 &position, std::int16_t sector);
    /**
     * @brief Handles hide for this object.
     * @param spriteIndex The sprite index value used by this operation.
     */
    void Hide(std::size_t spriteIndex) noexcept;
    /**
     * @brief Handles distance to player for this object.
     * @param sprite The sprite value used by this operation.
     * @return The distance to player value.
     */
    double DistanceToPlayer(const BuildSprite &sprite) const noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    std::vector<Emitter> emitters_;
    std::vector<Vehicle> vehicles_;
    std::vector<Flash> flashes_;
    double tickAccumulator_ = 0.0;
    std::int32_t shakeTicks_ = 0;
    bool reverbActive_ = false;
};
