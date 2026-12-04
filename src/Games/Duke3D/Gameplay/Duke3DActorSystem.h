/**
 * @file Duke3DActorSystem.h
 * @brief Updates actors that move and interact in the Duke3D world.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include "Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

class Duke3DPlayerController;

/**
 * @brief Lists the values used for duke3 d actor state.
 */
enum class Duke3DActorState : std::uint8_t
{
    Dormant,
    Alert,
    Chase,
    Attack,
    Pain,
    Dead
};

/**
 * @brief Lists the values used for duke3 d actor role.
 */
enum class Duke3DActorRole : std::uint8_t
{
    Chaser,
    Guard,
    Patrol,
    Boss
};

/**
 * @brief Lists the values used for duke3 d actor attack type.
 */
enum class Duke3DActorAttackType : std::uint8_t
{
    Melee,
    Ranged,
    Passive
};

/**
 * @brief Lists the values used for duke3 d actor effect.
 */
enum class Duke3DActorEffect : std::uint8_t
{
    None,
    Frozen,
    Shrunk,
    Expanded
};

/**
 * @brief Stores the duke3 d actor save state data used by this part of NeoBuild.
 */
struct Duke3DActorSaveState
{
    std::size_t spriteIndex = 0;
    std::int32_t health = 0;
    double attackCooldown = 0.0;
    double stateTimer = 0.0;
    double effectRemaining = 0.0;
    Duke3DActorState state = Duke3DActorState::Dormant;
    Duke3DActorEffect effect = Duke3DActorEffect::None;
    bool alive = false;
};

/**
 * @brief Stores the duke3 d actor definition data used by this part of NeoBuild.
 */
struct Duke3DActorDefinition
{
    std::int32_t tile = -1;
    std::int32_t health = 1;
    double moveSpeed = 0.0;
    std::int32_t contactDamage = 0;
    double attackRange = 96.0;
    double collisionRadius = 128.0;
    double detectionRange = 4096.0;
    double attackInterval = 1.0;
    double painDuration = 0.2;
    double projectileSpeed = 0.0;
    std::int32_t projectileDamage = 8;
    std::int32_t projectileTile = -1;
    std::int32_t impactTile = -1;
    Duke3DActorAttackType attackType = Duke3DActorAttackType::Melee;
    Duke3DActorRole role = Duke3DActorRole::Chaser;
    double patrolRadius = 512.0;
};

/**
 * @brief Updates actors that move and interact in the Duke3D world.
 */
class Duke3DActorSystem final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param sounds The sounds value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds = nullptr);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;

    /**
     * @brief Handles register definition for this object.
     * @param definition The definition value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterDefinition(const Duke3DActorDefinition &definition);
    /**
     * @brief Sets the difficulty to the value supplied by the caller.
     * @param difficulty Selected game difficulty.
     */
    void SetDifficulty(std::uint8_t difficulty) noexcept;
    // Skill used to decide which map actors exist. Set before Initialize.
    /**
     * @brief Sets the spawn skill to the value supplied by the caller.
     * @param skill The skill value used by this operation.
     */
    void SetSpawnSkill(std::uint8_t skill) noexcept { spawnSkill_ = skill; }
    /**
     * @brief Handles build actors from map for this object.
     * @return The build actors from map value.
     */
    std::size_t BuildActorsFromMap();
    /**
     * @brief Applies damage to the current object or world.
     * @param spriteIndex The sprite index value used by this operation.
     * @param amount Amount of damage or health to apply.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ApplyDamage(std::size_t spriteIndex, std::int32_t amount) noexcept;
    /**
     * @brief Applies effect to the current object or world.
     * @param spriteIndex The sprite index value used by this operation.
     * @param effect The effect value used by this operation.
     * @param durationSeconds The duration seconds value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ApplyEffect(std::size_t spriteIndex, Duke3DActorEffect effect,
                     double durationSeconds) noexcept;
    /**
     * @brief Checks whether this object has living actor within radius.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @param radius The radius value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool HasLivingActorWithinRadius(const BuildVector3 &position, std::int32_t sector,
                                    double radius) const noexcept;
    /**
     * @brief Applies radius damage to the current object or world.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @param radius The radius value used by this operation.
     * @param damage The damage value used by this operation.
     */
    void ApplyRadiusDamage(const BuildVector3 &position, std::int32_t sector,
                           double radius, std::int32_t damage) noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param player The player value used by this operation.
     */
    void FixedUpdate(double deltaSeconds, Duke3DPlayerController &player);

    /**
     * @brief Checks whether actor is true.
     * @param spriteIndex The sprite index value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsActor(std::size_t spriteIndex) const noexcept;
    /**
     * @brief Returns the current health.
     * @param spriteIndex The sprite index value used by this operation.
     * @return The health value.
     */
    std::int32_t GetHealth(std::size_t spriteIndex) const noexcept;
    /**
     * @brief Returns the current state.
     * @param spriteIndex The sprite index value used by this operation.
     * @return The state value.
     */
    Duke3DActorState GetState(std::size_t spriteIndex) const noexcept;
    /**
     * @brief Returns the current effect.
     * @param spriteIndex The sprite index value used by this operation.
     * @return The effect value.
     */
    Duke3DActorEffect GetEffect(std::size_t spriteIndex) const noexcept;
    /**
     * @brief Returns the current living actor count.
     * @return The living actor count value.
     */
    std::size_t GetLivingActorCount() const noexcept;
    /**
     * @brief Returns the current kill count.
     * @return The kill count value.
     */
    std::size_t GetKillCount() const noexcept;
    /**
     * @brief Returns the current active projectile count.
     * @return The active projectile count value.
     */
    std::size_t GetActiveProjectileCount() const noexcept;
    /**
     * @brief Handles reset transient state for this object.
     */
    void ResetTransientState() noexcept;
    /**
     * @brief Handles capture save state for this object.
     * @return The capture save state value.
     */
    std::vector<Duke3DActorSaveState> CaptureSaveState() const;
    /**
     * @brief Handles restore save state for this object.
     * @param state The state value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveState(const std::vector<Duke3DActorSaveState> &state) noexcept;

private:
    /**
     * @brief Stores the actor data used by this part of NeoBuild.
     */
    struct Actor
    {
        std::size_t spriteIndex = 0;
        std::int32_t health = 0;
        std::int32_t maximumHealth = 0;
        double attackCooldown = 0.0;
        double stateTimer = 0.0;
        double effectRemaining = 0.0;
        Duke3DActorState state = Duke3DActorState::Dormant;
        Duke3DActorEffect effect = Duke3DActorEffect::None;
        bool alive = true;
        BuildVector3 homePosition{};
        bool patrolOutbound = true;
    };

    /**
     * @brief Stores the projectile data used by this part of NeoBuild.
     */
    struct Projectile
    {
        BuildVector3 position{};
        BuildVector3 velocity{};
        std::int32_t sector = -1;
        std::size_t ownerSprite = 0;
        std::int32_t spriteIndex = -1;
        std::int32_t impactTile = -1;
        double age = 0.0;
        std::int32_t damage = 0;
        bool active = true;
    };

    /**
     * @brief Stores the impact effect data used by this part of NeoBuild.
     */
    struct ImpactEffect
    {
        std::int32_t spriteIndex = -1;
        double remaining = 0.0;
    };

    /**
     * @brief Finds definition using the supplied value.
     * @param tile ART tile index to draw or inspect.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Duke3DActorDefinition *FindDefinition(std::int32_t tile) const noexcept;
    /**
     * @brief Finds actor using the supplied value.
     * @param spriteIndex The sprite index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    Actor *FindActor(std::size_t spriteIndex) noexcept;
    /**
     * @brief Finds actor using the supplied value.
     * @param spriteIndex The sprite index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Actor *FindActor(std::size_t spriteIndex) const noexcept;
    /**
     * @brief Updates actor using the elapsed time.
     * @param actor The actor value used by this operation.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param player The player value used by this operation.
     */
    void UpdateActor(Actor &actor, double deltaSeconds,
                    Duke3DPlayerController &player);
    /**
     * @brief Handles launch projectile for this object.
     * @param actor The actor value used by this operation.
     * @param sprite The sprite value used by this operation.
     * @param definition The definition value used by this operation.
     * @param camera Camera state to read or update.
     */
    void LaunchProjectile(const Actor &actor, const BuildSprite &sprite,
                          const Duke3DActorDefinition &definition,
                          const BuildCamera &camera);
    /**
     * @brief Updates projectiles using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param player The player value used by this operation.
     */
    void UpdateProjectiles(double deltaSeconds, Duke3DPlayerController &player);
    /**
     * @brief Handles hide projectile sprite for this object.
     * @param spriteIndex The sprite index value used by this operation.
     */
    void HideProjectileSprite(std::int32_t spriteIndex) noexcept;
    /**
     * @brief Handles acquire projectile sprite for this object.
     * @param tile ART tile index to draw or inspect.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @return The acquire projectile sprite value.
     */
    std::int32_t AcquireProjectileSprite(std::int32_t tile,
                                         const BuildVector3 &position,
                                         std::int32_t sector);
    /**
     * @brief Handles remove actor from world for this object.
     * @param actor The actor value used by this operation.
     */
    void RemoveActorFromWorld(Actor &actor) noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    std::unordered_map<std::int32_t, Duke3DActorDefinition> definitions_;
    std::vector<Actor> actors_;
    std::vector<Projectile> projectiles_;
    std::vector<ImpactEffect> impacts_;
    std::size_t killCount_ = 0;
    std::uint8_t difficulty_ = 1;
    std::uint8_t spawnSkill_ = 1;
};
