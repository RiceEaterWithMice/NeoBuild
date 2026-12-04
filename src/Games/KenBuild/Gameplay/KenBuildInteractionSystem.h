/**
 * @file KenBuildInteractionSystem.h
 * @brief Handles the objects and switches the KenBuild player can use.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <vector>

class KenBuildPlayerController;
class KenBuildSound;

/**
 * @brief Handles the objects and switches the KenBuild player can use.
 */
class KenBuildInteractionSystem final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, KenBuildPlayerController &player);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Handles the input event received from the host.
     * @param event Input event received from the host.
     */
    void HandleInput(const BuildInputEvent &event) noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);
    // Optional. A null or empty sound bank leaves the game silent.
    /**
     * @brief Sets the sound to the value supplied by the caller.
     * @param sound Sound effect to play.
     */
    void SetSound(KenBuildSound *sound) noexcept { sound_ = sound; }

private:
    /**
     * @brief Handles run ken build tick for this object.
     */
    void RunKenBuildTick();
    /**
     * @brief Handles use target for this object.
     */
    void UseTarget();
    /**
     * @brief Updates water fountain using the elapsed time.
     */
    void UpdateWaterFountain();
    /**
     * @brief Handles activate sector hitag for this object.
     * @param hitag The hitag value used by this operation.
     */
    void ActivateSectorHitag(std::int16_t hitag);
    /**
     * @brief Handles operate sector for this object.
     * @param sectorIndex Index of the map sector.
     */
    void OperateSector(std::size_t sectorIndex);
    /**
     * @brief Handles toggle switch texture for this object.
     * @param texture The texture value used by this operation.
     * @param oneShot The one shot value used by this operation.
     */
    void ToggleSwitchTexture(std::int16_t &texture, bool &oneShot);
    /**
     * @brief Updates door animations using the elapsed time.
     */
    void UpdateDoorAnimations();
    /**
     * @brief Updates pickups using the elapsed time.
     */
    void UpdatePickups();
    /**
     * @brief Updates respawning pickups using the elapsed time.
     */
    void UpdateRespawningPickups();
    /**
     * @brief Handles say pickup for this object.
     * @param sprite Sprite being moved or checked.
     */
    void SayPickup(const BuildSprite &sprite);
    /**
     * @brief Handles say at for this object.
     * @param name The name value used by this operation.
     * @param frequency The frequency value used by this operation.
     * @param volume The volume value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     */
    void SayAt(const char *name, std::int32_t frequency, std::int32_t volume, double x, double y);
    /**
     * @brief Handles say at sector for this object.
     * @param name The name value used by this operation.
     * @param frequency The frequency value used by this operation.
     * @param volume The volume value used by this operation.
     * @param sector Index of the map sector for this position.
     */
    void SayAtSector(const char *name, std::int32_t frequency, std::int32_t volume, std::size_t sector);

    /**
     * @brief Stores the door animation data used by this part of NeoBuild.
     */
    struct DoorAnimation
    {
        std::size_t sector = 0;
        double closedCeiling = 0.0;
        double closedFloor = 0.0;
        double openCeiling = 0.0;
        double openFloor = 0.0;
        double targetCeiling = 0.0;
        double targetFloor = 0.0;
        double speed = 6.0;
        bool isOpen = false;
        bool targetOpen = false;
        bool animating = false;
    };

    const BuildGameImports *imports_ = nullptr;
    KenBuildPlayerController *player_ = nullptr;
    KenBuildSound *sound_ = nullptr;
    bool usePressed_ = false;
    std::int32_t fountainWall_ = -1;
    std::int32_t fountainClock_ = 0;
    std::int32_t previousSector_ = -1;
    double tickAccumulator_ = 0.0;
    std::vector<DoorAnimation> doors_;
};
