#pragma once

#include "../Duke3DPlayerState.h"
#include "Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Duke3DHeavyBombRespawnSaveState
{
    std::size_t spriteIndex = 0;
    std::int32_t ticsRemaining = 0;
};

class Duke3DActorSystem;
class Duke3DPlayerController;
class Duke3DWorldObjectSystem;

enum class Duke3DActorEffect : std::uint8_t;

enum class Duke3DWeaponState : std::uint8_t
{
    Ready,
    Firing,
    Cooldown,
    Switching
};

class Duke3DWeaponSystem final
{
public:
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DActorSystem &actors,
                    Duke3DWorldObjectSystem *worldObjects = nullptr,
                    Duke3DSoundBank *sounds = nullptr);
    void Shutdown() noexcept;
    void HandleInput(const BuildInputEvent &event) noexcept;
    void FixedUpdate(double deltaSeconds);
    void UpdateHeavyBombPickups(double deltaSeconds);
    void ResetTransientState() noexcept;
    void SetHeavyBombPickupTile(std::int32_t tile) noexcept;
    bool SetHeavyBombWaterSplashTile(std::int32_t tile,
                                     std::int32_t slimeTile = -1) noexcept;
    bool SetHeavyBombDetonationOptions(std::int32_t blastRadius,
                                       std::int32_t strength,
                                       std::int32_t explosionTile,
                                       std::int32_t explosionBottomTile,
                                       std::int32_t handRemoteTile,
                                       std::int32_t scrapTile) noexcept;
    void SetHeavyBombBlastTargetTiles(
        const std::array<std::int32_t, 9> &tiles) noexcept;
    std::size_t GetPendingHeavyBombDetonationCount() const noexcept;
    std::size_t InitializeHeavyBombMapActors();
    bool SetHeavyBombRespawnOptions(bool enabled, std::int32_t respawnTics,
                                    std::int32_t playerSpriteTile,
                                    std::int32_t respawnMarkerRedTile,
                                    std::int32_t respawnMarkerYellowTile,
                                    std::int32_t respawnMarkerGreenTile,
                                    std::int32_t transporterStarTile) noexcept;
    std::vector<Duke3DHeavyBombRespawnSaveState>
        CaptureHeavyBombRespawnSaveState() const;
    bool ValidateHeavyBombRespawnSaveState(
        const std::vector<Duke3DHeavyBombRespawnSaveState> &state,
        const std::vector<BuildSprite> &sprites) const noexcept;
    bool RestoreHeavyBombRespawnSaveState(
        const std::vector<Duke3DHeavyBombRespawnSaveState> &state);
    void ClearFireInput() noexcept;
    void SelectDmoWeapon(Duke3DWeapon weapon) noexcept;
    void SelectWeaponFromScript(Duke3DWeapon weapon) noexcept;
    void ToggleHolster() noexcept;
    bool IsHolstered() const noexcept;
    void QuickKick();

    bool IsFiring() const noexcept;
    Duke3DWeaponState GetState() const noexcept;
    float GetSwitchProgress() const noexcept;
    std::int32_t GetHudTile() const noexcept;
    float GetHudRecoil() const noexcept;
    std::size_t GetActiveProjectileCount() const noexcept;
    std::size_t GetActiveMineCount() const noexcept;
    static bool IsWeaponSupported(Duke3DWeapon weapon) noexcept;

private:
    struct WeaponProfile
    {
        Duke3DAmmo ammo = Duke3DAmmo::Bullets;
        std::int32_t ammoCost = 0;
        std::int32_t damage = 0;
        std::int32_t pelletCount = 1;
        std::int32_t projectileCount = 1;
        double fireInterval = 0.25;
        double range = 8192.0;
        double projectileSpeed = 0.0;
        double projectileGravity = 0.0;
        double explosionRadius = 0.0;
        double projectileFuse = 0.0;
        double mineTriggerRadius = 0.0;
        double effectDuration = 0.0;
        Duke3DActorEffect effect = static_cast<Duke3DActorEffect>(0);
        bool projectile = false;
        bool proximityMine = false;
        bool supported = false;
    };

    struct WeaponVisual
    {
        std::int32_t idleTile = -1;
        std::int32_t fireTile = -1;
        std::int32_t projectileTile = -1;
        std::int32_t impactTile = -1;
        std::string fireSound;
    };

    struct Projectile
    {
        BuildVector3 position{};
        BuildVector3 velocity{};
        std::int32_t sector = -1;
        std::int32_t damage = 0;
        double explosionRadius = 0.0;
        double gravity = 0.0;
        double fuse = 0.0;
        double triggerRadius = 0.0;
        double age = 0.0;
        std::int32_t spriteIndex = -1;
        std::int32_t impactTile = -1;
        bool proximityMine = false;
        bool active = true;
    };

    enum class HeavyBombWeaponPhase : std::uint8_t
    {
        Ready,
        Throwing,
        RemoteTriggering
    };

    static WeaponProfile GetProfile(Duke3DWeapon weapon) noexcept;
    static const char *GetDefaultFireSound(Duke3DWeapon weapon) noexcept;
    static bool ParseWeaponName(const std::string &name, Duke3DWeapon &weapon) noexcept;
    bool LoadVisualDefinitions();
    std::int32_t GetProjectileTile(Duke3DWeapon weapon) const noexcept;
    std::int32_t GetImpactTile(Duke3DWeapon weapon) const noexcept;
    static bool GetWeaponForKey(BuildKey key, Duke3DWeapon &weapon) noexcept;
    void RequestWeapon(Duke3DWeapon weapon) noexcept;
    BuildVector3 GetAimDirection(std::int32_t angleOffset = 0,
                                 double verticalOffset = 0.0) const noexcept;
    bool FireCurrentWeapon();
    void FireHitscan(const WeaponProfile &profile);
    void LaunchProjectile(const WeaponProfile &profile, std::int32_t angleOffset = 0,
                          std::int32_t projectileTile = -1,
                          std::int32_t impactTile = -1);
    void UpdateProjectiles(double deltaSeconds);
    void UpdateHeavyBombActorTic();
    bool ThrowHeavyBomb(std::uint8_t holdDelay);
    bool UpdateHeavyBombWeapon(double deltaSeconds);
    void DetonateOwnedHeavyBombs() noexcept;
    bool StartHeavyBombDetonation(std::size_t spriteIndex,
                                  bool stopHorizontalMovement = false) noexcept;
    void UpdateHeavyBombDetonations();
    bool CreateHeavyBombRespawnMarker(std::size_t spriteIndex,
                                      const BuildSprite &bomb);
    void ApplyHeavyBombBlast(std::size_t spriteIndex, const BuildSprite &bomb);
    void SpawnHeavyBombBlastEffects(std::size_t spriteIndex, const BuildSprite &bomb);
    void UpdateHeavyBombWaterSplashActors(std::size_t spriteCount);
    void Explode(const Projectile &projectile);
    std::int32_t AcquireProjectileSprite(std::int32_t tile,
                                         const BuildVector3 &position,
                                         std::int32_t sector);
    void HideProjectileSprite(std::int32_t spriteIndex) noexcept;
    void ShowImpact(Projectile &projectile, const BuildVector3 &position,
                    std::int32_t sector);
    void PlaySound(const std::string &name, const BuildVector3 *position = nullptr,
                   std::int32_t sector = -1);

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DActorSystem *actors_ = nullptr;
    Duke3DWorldObjectSystem *worldObjects_ = nullptr;
    std::vector<Projectile> projectiles_;
    std::vector<Projectile> impacts_;
    std::unordered_map<std::size_t, std::uint8_t> heavyBombPickupAges_;
    std::unordered_map<std::size_t, std::int32_t> heavyBombRespawnTics_;
    double heavyBombPickupTicAccumulator_ = 0.0;
    std::int32_t heavyBombPickupTile_ = -1;
    std::int32_t waterSplashTile_ = -1;
    std::int32_t waterSplashSlimeTile_ = -1;
    std::unordered_set<std::size_t> heavyBombInWater_;
    std::unordered_map<std::size_t, std::uint8_t> heavyBombDetonationTics_;
    std::int32_t heavyBombRespawnItemTime_ = 0;
    std::int32_t playerSpriteTile_ = -1;
    std::int32_t respawnMarkerRedTile_ = -1;
    std::int32_t respawnMarkerYellowTile_ = -1;
    std::int32_t respawnMarkerGreenTile_ = -1;
    std::int32_t transporterStarTile_ = -1;
    std::int32_t heavyBombBlastRadius_ = 0;
    std::int32_t heavyBombStrength_ = 0;
    std::int32_t explosionTile_ = -1;
    std::int32_t explosionBottomTile_ = -1;
    std::int32_t handRemoteTile_ = -1;
    std::int32_t heavyBombScrapTile_ = -1;
    std::array<std::int32_t, 9> heavyBombBlastTargetTiles_{
        -1, -1, -1, -1, -1, -1, -1, -1, -1
    };
    std::mt19937 heavyBombRandom_{ 0x48424f4du };
    bool respawnItems_ = false;
    bool heavyBombRemoteMode_ = false;
    HeavyBombWeaponPhase heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
    double heavyBombWeaponTicAccumulator_ = 0.0;
    std::uint8_t heavyBombWeaponFrame_ = 0;
    std::uint8_t heavyBombHoldDelay_ = 0;
    bool heavyBombRapidFireHold_ = false;
    bool heavyBombNeedsFireRelease_ = false;
    std::vector<WeaponVisual> visuals_;
    std::array<bool, static_cast<std::size_t>(Duke3DWeapon::Count)> visualOverrides_{};
    double fireCooldown_ = 0.0;
    double fireAnimationRemaining_ = 0.0;
    double fireAnimationDuration_ = 0.14;
    double switchDuration_ = 0.18;
    double switchRemaining_ = 0.0;
    Duke3DWeapon pendingWeapon_ = Duke3DWeapon::Count;
    Duke3DWeaponState state_ = Duke3DWeaponState::Ready;
    bool fireHeld_ = false;
    bool fireRequested_ = false;
    bool holstered_ = false;
};
