/**
 * @file Duke3DWorldObjectSystem.h
 * @brief Updates objects placed in the map that are not controlled by the player.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Duke3DPlayerController;
class Duke3DWorldSimulation;
class Duke3DActorSystem;

/**
 * @brief Stores the duke3 d breakable save state data used by this part of NeoBuild.
 */
struct Duke3DBreakableSaveState
{
    std::uint32_t spriteIndex = 0;
    std::int32_t health = 0;
    bool destroyed = false;
};

/**
 * @brief Stores the duke3 d explosive save state data used by this part of NeoBuild.
 */
struct Duke3DExplosiveSaveState
{
    std::uint32_t spriteIndex = 0;
    std::int32_t health = 0;
    bool exploded = false;
};

/**
 * @brief Updates objects placed in the map that are not controlled by the player.
 */
class Duke3DWorldObjectSystem final
{
public:
    /**
     * @brief Stores the save state data used by this part of NeoBuild.
     */
    struct SaveState
    {
        std::vector<Duke3DBreakableSaveState> breakables;
        std::vector<Duke3DExplosiveSaveState> explosives;
        std::vector<bool> usedSwitches;
    };

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @param worldSimulation The world simulation value used by this operation.
     * @param actors Actor system used for sprite movement checks.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldSimulation &worldSimulation,
                    Duke3DActorSystem &actors);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;

    /**
     * @brief Handles register locked door for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param key The key value used by this operation.
     * @param targetLotag The target lotag value used by this operation.
     * @param targetHitag The target hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterLockedDoor(std::int16_t lotag, std::int16_t hitag,
                            Duke3DKeycard key, std::int16_t targetLotag,
                            std::int16_t targetHitag);
    /**
     * @brief Handles register switch for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param targetLotag The target lotag value used by this operation.
     * @param targetHitag The target hitag value used by this operation.
     * @param oneShot The one shot value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterSwitch(std::int16_t lotag, std::int16_t hitag,
                        std::int16_t targetLotag, std::int16_t targetHitag,
                        bool oneShot);
    /**
     * @brief Handles register breakable tile for this object.
     * @param tile ART tile index to draw or inspect.
     * @param health The health value used by this operation.
     * @param brokenTile The broken tile value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterBreakableTile(std::int32_t tile, std::int32_t health,
                               std::int32_t brokenTile = -1);
    /**
     * @brief Handles register explosive tile for this object.
     * @param tile ART tile index to draw or inspect.
     * @param health The health value used by this operation.
     * @param damage The damage value used by this operation.
     * @param radius The radius value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterExplosiveTile(std::int32_t tile, std::int32_t health,
                               std::int32_t damage, double radius);

    /**
     * @brief Handles activate by tag for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param message Text to show to the player.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ActivateByTag(std::int16_t lotag, std::int16_t hitag,
                       std::string *message = nullptr);
    /**
     * @brief Applies damage to the current object or world.
     * @param spriteIndex The sprite index value used by this operation.
     * @param damage The damage value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ApplyDamage(std::size_t spriteIndex, std::int32_t damage) noexcept;
    /**
     * @brief Handles detonate explosive for this object.
     * @param explosiveIndex The explosive index value used by this operation.
     */
    void DetonateExplosive(std::size_t explosiveIndex) noexcept;

    /**
     * @brief Handles capture save state for this object.
     * @return The capture save state value.
     */
    SaveState CaptureSaveState() const;
    /**
     * @brief Handles validate save state for this object.
     * @param state Game state used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ValidateSaveState(const SaveState &state) const noexcept;
    /**
     * @brief Handles restore save state for this object.
     * @param state Game state used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveState(const SaveState &state) noexcept;
    /**
     * @brief Returns the current breakable count.
     * @return The breakable count value.
     */
    std::size_t GetBreakableCount() const noexcept;

private:
    /**
     * @brief Stores the locked door data used by this part of NeoBuild.
     */
    struct LockedDoor
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = 0;
        std::int16_t targetLotag = 0;
        std::int16_t targetHitag = -1;
        Duke3DKeycard key = Duke3DKeycard::Red;
    };

    /**
     * @brief Stores the switch data used by this part of NeoBuild.
     */
    struct Switch
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = 0;
        std::int16_t targetLotag = 0;
        std::int16_t targetHitag = -1;
        bool oneShot = false;
        bool used = false;
    };

    /**
     * @brief Stores the breakable data used by this part of NeoBuild.
     */
    struct Breakable
    {
        std::size_t spriteIndex = 0;
        std::int32_t health = 0;
        std::int32_t brokenTile = -1;
        bool destroyed = false;
    };

    /**
     * @brief Stores the explosive data used by this part of NeoBuild.
     */
    struct Explosive
    {
        std::size_t spriteIndex = 0;
        std::int32_t health = 0;
        std::int32_t damage = 0;
        double radius = 0.0;
        bool exploded = false;
    };

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldSimulation *worldSimulation_ = nullptr;
    Duke3DActorSystem *actors_ = nullptr;
    std::vector<LockedDoor> lockedDoors_;
    std::vector<Switch> switches_;
    std::vector<Breakable> breakables_;
    std::vector<Explosive> explosives_;
};
