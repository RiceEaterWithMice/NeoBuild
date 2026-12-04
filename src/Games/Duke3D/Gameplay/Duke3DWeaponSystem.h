/**
 * @file Duke3DWeaponSystem.h
 * @brief Selects weapons and handles firing, reloading and weapon effects.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include "Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Duke3DActorSystem;
class Duke3DPlayerController;
class Duke3DWorldObjectSystem;

enum class Duke3DActorEffect : std::uint8_t;

/**
 * @brief Lists the values used for duke3 d weapon state.
 */
enum class Duke3DWeaponState : std::uint8_t
{
    Ready,
    Firing,
    Cooldown,
    Switching
};

/**
 * @brief Selects weapons and handles firing, reloading and weapon effects.
 */
class Duke3DWeaponSystem final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @param actors Actor system used for sprite movement checks.
     * @param worldObjects The world objects value used by this operation.
     * @param sounds The sounds value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DActorSystem &actors,
                    Duke3DWorldObjectSystem *worldObjects = nullptr,
                    Duke3DSoundBank *sounds = nullptr);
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
    /**
     * @brief Handles reset transient state for this object.
     */
    void ResetTransientState() noexcept;
    /**
     * @brief Clears fire input and removes its previous state.
     */
    void ClearFireInput() noexcept;
    /**
     * @brief Selects the requested dmo weapon.
     * @param weapon Weapon to use or update.
     */
    void SelectDmoWeapon(Duke3DWeapon weapon) noexcept;
    /**
     * @brief Handles toggle holster for this object.
     */
    void ToggleHolster() noexcept;
    /**
     * @brief Checks whether holstered is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsHolstered() const noexcept;
    /**
     * @brief Handles quick kick for this object.
     */
    void QuickKick();

    /**
     * @brief Checks whether firing is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsFiring() const noexcept;
    /**
     * @brief Returns the current game state.
     * @return The state value.
     */
    Duke3DWeaponState GetState() const noexcept;
    /**
     * @brief Returns the current switch progress.
     * @return The switch progress value.
     */
    float GetSwitchProgress() const noexcept;
    /**
     * @brief Returns the current hud tile.
     * @return The hud tile value.
     */
    std::int32_t GetHudTile() const noexcept;
    /**
     * @brief Returns the current hud recoil.
     * @return The hud recoil value.
     */
    float GetHudRecoil() const noexcept;
    /**
     * @brief Returns the current active projectile count.
     * @return The active projectile count value.
     */
    std::size_t GetActiveProjectileCount() const noexcept;
    /**
     * @brief Returns the current active mine count.
     * @return The active mine count value.
     */
    std::size_t GetActiveMineCount() const noexcept;
    /**
     * @brief Checks whether weapon supported is true.
     * @param weapon Weapon to use or update.
     * @return true when the condition is met; otherwise false.
     */
    static bool IsWeaponSupported(Duke3DWeapon weapon) noexcept;

private:
    /**
     * @brief Stores the weapon profile data used by this part of NeoBuild.
     */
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

    /**
     * @brief Stores the weapon visual data used by this part of NeoBuild.
     */
    struct WeaponVisual
    {
        std::int32_t idleTile = -1;
        std::int32_t fireTile = -1;
        std::int32_t projectileTile = -1;
        std::int32_t impactTile = -1;
        std::string fireSound;
    };

    /**
     * @brief Stores the projectile data used by this part of NeoBuild.
     */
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

    /**
     * @brief Returns the current profile.
     * @param weapon Weapon to use or update.
     * @return The profile value.
     */
    static WeaponProfile GetProfile(Duke3DWeapon weapon) noexcept;
    /**
     * @brief Returns the current default fire sound.
     * @param weapon Weapon to use or update.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    static const char *GetDefaultFireSound(Duke3DWeapon weapon) noexcept;
    /**
     * @brief Handles parse weapon name for this object.
     * @param name The name value used by this operation.
     * @param weapon Weapon to use or update.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool ParseWeaponName(const std::string &name, Duke3DWeapon &weapon) noexcept;
    /**
     * @brief Loads visual definitions from the configured game data.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadVisualDefinitions();
    /**
     * @brief Returns the current projectile tile.
     * @param weapon Weapon to use or update.
     * @return The projectile tile value.
     */
    std::int32_t GetProjectileTile(Duke3DWeapon weapon) const noexcept;
    /**
     * @brief Returns the current impact tile.
     * @param weapon Weapon to use or update.
     * @return The impact tile value.
     */
    std::int32_t GetImpactTile(Duke3DWeapon weapon) const noexcept;
    /**
     * @brief Returns the current weapon for key.
     * @param key The key value used by this operation.
     * @param weapon Weapon to use or update.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool GetWeaponForKey(BuildKey key, Duke3DWeapon &weapon) noexcept;
    /**
     * @brief Handles request weapon for this object.
     * @param weapon Weapon to use or update.
     */
    void RequestWeapon(Duke3DWeapon weapon) noexcept;
    /**
     * @brief Returns the current aim direction.
     * @param angleOffset The angle offset value used by this operation.
     * @param verticalOffset The vertical offset value used by this operation.
     * @return The aim direction value.
     */
    BuildVector3 GetAimDirection(std::int32_t angleOffset = 0,
                                 double verticalOffset = 0.0) const noexcept;
    /**
     * @brief Handles fire current weapon for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool FireCurrentWeapon();
    /**
     * @brief Handles fire hitscan for this object.
     * @param profile The profile value used by this operation.
     */
    void FireHitscan(const WeaponProfile &profile);
    /**
     * @brief Handles launch projectile for this object.
     * @param profile The profile value used by this operation.
     * @param angleOffset The angle offset value used by this operation.
     * @param projectileTile The projectile tile value used by this operation.
     * @param impactTile The impact tile value used by this operation.
     */
    void LaunchProjectile(const WeaponProfile &profile, std::int32_t angleOffset = 0,
                          std::int32_t projectileTile = -1,
                          std::int32_t impactTile = -1);
    /**
     * @brief Updates projectiles using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateProjectiles(double deltaSeconds);
    /**
     * @brief Handles explode for this object.
     * @param projectile The projectile value used by this operation.
     */
    void Explode(const Projectile &projectile);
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
     * @brief Handles hide projectile sprite for this object.
     * @param spriteIndex The sprite index value used by this operation.
     */
    void HideProjectileSprite(std::int32_t spriteIndex) noexcept;
    /**
     * @brief Handles show impact for this object.
     * @param projectile The projectile value used by this operation.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     */
    void ShowImpact(Projectile &projectile, const BuildVector3 &position,
                    std::int32_t sector);
    /**
     * @brief Handles play sound for this object.
     * @param name The name value used by this operation.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     */
    void PlaySound(const std::string &name, const BuildVector3 *position = nullptr,
                   std::int32_t sector = -1);

    const BuildGameImports *imports_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DActorSystem *actors_ = nullptr;
    Duke3DWorldObjectSystem *worldObjects_ = nullptr;
    std::vector<Projectile> projectiles_;
    std::vector<Projectile> impacts_;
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
