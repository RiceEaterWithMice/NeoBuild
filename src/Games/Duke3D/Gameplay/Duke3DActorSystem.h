#pragma once

#include "../Duke3DPlayerState.h"
#include "Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <unordered_map>
#include <vector>

class Duke3DPlayerController;
class Duke3DWorldObjectSystem;

enum class Duke3DActorState : std::uint8_t
{
    Dormant,
    Alert,
    Chase,
    Attack,
    Pain,
    Dead
};

enum class Duke3DActorRole : std::uint8_t
{
    Chaser,
    Guard,
    Patrol,
    Boss
};

enum class Duke3DActorAttackType : std::uint8_t
{
    Melee,
    Ranged,
    Passive
};

enum class Duke3DActorEffect : std::uint8_t
{
    None,
    Frozen,
    Shrunk,
    Expanded
};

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
    std::int32_t knockbackVelocity = 0;
    std::int32_t knockbackAngle = 0;
};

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
    bool scriptControlled = false;
    bool badGuy = false;
    bool receivesRadialKnockback = true;
    Duke3DActorAttackType attackType = Duke3DActorAttackType::Melee;
    Duke3DActorRole role = Duke3DActorRole::Chaser;
    double patrolRadius = 512.0;
};

class Duke3DActorSystem final
{
public:
    bool Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds = nullptr);
    void Shutdown() noexcept;

    bool RegisterDefinition(const Duke3DActorDefinition &definition);
    void SetDifficulty(std::uint8_t difficulty) noexcept;
    // Skill used to decide which map actors exist. Set before Initialize.
    void SetSpawnSkill(std::uint8_t skill) noexcept { spawnSkill_ = skill; }
    std::size_t BuildActorsFromMap();
    bool TrackActorSprite(std::size_t spriteIndex,
                          bool preserveSpriteProperties = false);
    void SetMonstersOff(bool enabled) noexcept { monstersOff_ = enabled; }
    void SetGravityConstant(std::int32_t gravity) noexcept
    {
        gravityConstant_ = std::clamp(gravity, 0, 32767);
    }
    std::int32_t GetGravityConstant() const noexcept { return gravityConstant_; }
    void SetEffectTiles(std::int32_t jibsSix, std::int32_t bloodPool,
                        std::int32_t dukeLeg, std::int32_t dukeTorso,
                        std::int32_t dukeGun) noexcept
    {
        gibSixTile_ = jibsSix;
        bloodPoolTile_ = bloodPool;
        dukeLegTile_ = dukeLeg;
        dukeTorsoTile_ = dukeTorso;
        dukeGunTile_ = dukeGun;
    }
    void SetSpaceTiles(std::int32_t moonSky, std::int32_t bigOrbit) noexcept
    {
        moonSkyTile_ = moonSky;
        bigOrbitTile_ = bigOrbit;
    }
    void SetFalling(std::size_t spriteIndex, bool falling) noexcept;
    bool IsFalling(std::size_t spriteIndex) const noexcept;
    void UpdateScriptActorVerticalMovement(std::size_t spriteIndex,
                                           double deltaSeconds, bool falling);
    std::size_t SpawnPipeBombScrap(std::size_t sourceSprite,
                                   std::int32_t scrapTile, std::int32_t count,
                                   std::mt19937 &random);
    std::size_t SpawnDebris(std::size_t sourceSprite, std::int32_t tile,
                            std::int32_t count, std::int32_t blimpTile = -1,
                            std::int32_t scrapTile = -1,
                            const std::array<std::int32_t, 15> &weaponTiles = {},
                            std::int32_t scrapRangeStart = -1,
                            std::int32_t scrapRangeEnd = -1);
    std::size_t SpawnGuts(std::size_t sourceSprite, std::int32_t tile,
                          std::int32_t count, std::size_t playerSprite,
                          std::int32_t commanderTile = -1,
                          std::int32_t smallGibTile = -1);
    std::size_t SpawnScatter(std::size_t sourceSprite, std::int32_t tile,
                             std::int32_t count);
    std::size_t SpawnSpriteGlass(std::size_t sourceSprite, std::int32_t glassTile,
                                 std::int32_t count);
    bool ApplyPstompHit(std::size_t targetSprite, std::size_t playerSprite,
                        std::int32_t jibsTile, std::int32_t bloodPoolTile,
                        std::int32_t fecesTile = -1,
                        std::int32_t nukeBarrelTile = -1,
                        std::int32_t tireTile = -1);
    bool SetHealth(std::size_t spriteIndex, std::int32_t health) noexcept;
    bool ApplyDamage(std::size_t spriteIndex, std::int32_t amount) noexcept;
    bool ApplyRadiusKnockback(std::size_t spriteIndex, std::int32_t angle,
                              std::int32_t velocity) noexcept;
    bool Kill(std::size_t spriteIndex) noexcept;
    bool ApplyEffect(std::size_t spriteIndex, Duke3DActorEffect effect,
                     double durationSeconds) noexcept;
    bool HasLivingActorWithinRadius(const BuildVector3 &position, std::int32_t sector,
                                    double radius) const noexcept;
    void ApplyRadiusDamage(const BuildVector3 &position, std::int32_t sector,
                           double radius, std::int32_t damage) noexcept;
    void ApplyRadiusDamage(const BuildVector3 &position, std::int32_t sector,
                           double radius, std::int32_t damage1, std::int32_t damage2,
                           std::int32_t damage3, std::int32_t damage4) noexcept;
    void AddKillCount(std::int32_t amount) noexcept;
    bool LaunchScriptProjectile(std::size_t spriteIndex, std::int32_t tile,
                                std::int32_t damage = 8, double speed = 320.0);
    bool HasProjectileWithinRadius(const BuildVector3 &position,
                                   double radius) const noexcept;
    void FixedUpdate(double deltaSeconds, Duke3DPlayerController &player);
    void SetWorldObjectSystem(Duke3DWorldObjectSystem *objects) noexcept
    {
        worldObjects_ = objects;
    }

    bool IsActor(std::size_t spriteIndex) const noexcept;
    bool IsBadGuy(std::size_t spriteIndex) const noexcept;
    bool IsScriptControlledActor(std::size_t spriteIndex) const noexcept;
    std::int32_t GetHealth(std::size_t spriteIndex) const noexcept;
    std::int32_t GetRadialKnockbackVelocity(std::size_t spriteIndex) const noexcept;
    Duke3DActorState GetState(std::size_t spriteIndex) const noexcept;
    Duke3DActorEffect GetEffect(std::size_t spriteIndex) const noexcept;
    std::size_t GetLivingActorCount() const noexcept;
    std::size_t GetKillCount() const noexcept;
    std::size_t GetActiveProjectileCount() const noexcept;
    void ResetTransientState() noexcept;
    std::vector<Duke3DActorSaveState> CaptureSaveState() const;
    bool RestoreSaveState(const std::vector<Duke3DActorSaveState> &state) noexcept;

private:
    struct Actor
    {
        std::size_t spriteIndex = 0;
        std::int32_t health = 0;
        std::int32_t maximumHealth = 0;
        double attackCooldown = 0.0;
        double stateTimer = 0.0;
        double effectRemaining = 0.0;
        double verticalTicAccumulator = 0.0;
        bool falling = false;
        Duke3DActorState state = Duke3DActorState::Dormant;
        Duke3DActorEffect effect = Duke3DActorEffect::None;
        bool alive = true;
        std::int32_t knockbackVelocity = 0;
        std::int32_t knockbackAngle = 0;
        BuildVector3 homePosition{};
        bool patrolOutbound = true;
    };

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

    struct ImpactEffect
    {
        std::int32_t spriteIndex = -1;
        double remaining = 0.0;
    };

    enum class TransientEffectKind : std::uint8_t
    {
        Scrap,
        Stationary,
        Gibs,
        Scatter,
        Glass,
        BloodPool
    };

    struct TransientEffect
    {
        Actor actor;
        TransientEffectKind kind = TransientEffectKind::Scrap;
        double horizontalTicAccumulator = 0.0;
        std::array<std::int32_t, 6> temporaryData{};
    };

    const Duke3DActorDefinition *FindDefinition(std::int32_t tile) const noexcept;
    Actor *FindActor(std::size_t spriteIndex) noexcept;
    const Actor *FindActor(std::size_t spriteIndex) const noexcept;
    void UpdateActor(Actor &actor, double deltaSeconds,
                    Duke3DPlayerController &player);
    void UpdateVerticalMovement(Actor &actor, BuildSprite &sprite,
                                double deltaSeconds) noexcept;
    void LaunchProjectile(const Actor &actor, const BuildSprite &sprite,
                          const Duke3DActorDefinition &definition,
                          const BuildVector3 &targetPosition);
    void UpdateProjectiles(double deltaSeconds, Duke3DPlayerController &player);
    std::int32_t AddTransientEffect(const BuildSprite &sprite,
                                    TransientEffectKind kind);
    void UpdateTransientEffects(double deltaSeconds);
    bool IsFloorSpace(const BuildSector &sector) const noexcept;
    bool IsCeilingSpace(const BuildSector &sector) const noexcept;
    void HideProjectileSprite(std::int32_t spriteIndex) noexcept;
    std::int32_t AcquireProjectileSprite(std::int32_t tile,
                                         const BuildVector3 &position,
                                         std::int32_t sector);
    void RemoveActorFromWorld(Actor &actor) noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    Duke3DWorldObjectSystem *worldObjects_ = nullptr;
    std::unordered_map<std::int32_t, Duke3DActorDefinition> definitions_;
    std::vector<Actor> actors_;
    std::vector<Projectile> projectiles_;
    std::vector<ImpactEffect> impacts_;
    std::vector<TransientEffect> transientEffects_;
    double actorTicAccumulator_ = 0.0;
    std::size_t killCount_ = 0;
    std::mt19937 random_{ 0x44554b45u };
    std::uint8_t difficulty_ = 1;
    std::uint8_t spawnSkill_ = 1;
    bool monstersOff_ = false;
    std::int32_t gravityConstant_ = 176;
    std::int32_t gibSixTile_ = -1;
    std::int32_t bloodPoolTile_ = -1;
    std::int32_t dukeLegTile_ = -1;
    std::int32_t dukeTorsoTile_ = -1;
    std::int32_t dukeGunTile_ = -1;
    std::int32_t moonSkyTile_ = -1;
    std::int32_t bigOrbitTile_ = -1;
};
