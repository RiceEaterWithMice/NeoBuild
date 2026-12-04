/**
 * @file Duke3DWeaponSystem.cpp
 * @brief Selects weapons and handles firing, reloading and weapon effects.
 */
#include "Duke3DWeaponSystem.h"

#include "Duke3DActorSystem.h"
#include "Duke3DPlayerController.h"
#include "Duke3DDataFile.h"
#include "Duke3DWorldObjectSystem.h"

#include <Assets/BuildAssetManager.h>
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>
#include <Audio/BuildAudio.h>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <iostream>
#include <sstream>
#include <stdexcept>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr double FullTurn = 6.28318530717958647692;
constexpr double AngleUnitsPerTurn = 2048.0;
constexpr double AimHeightScale = 0.008;
constexpr double ProjectileStepLimit = 0.1;
constexpr double MineArmingTime = 0.6;
constexpr std::uint8_t PrimaryMouseButton = 1;
constexpr std::uint32_t ProjectileClipMask = 0xffffffffu;
constexpr std::int16_t ProjectileSpriteStatus = 96;
constexpr std::int16_t ImpactSpriteStatus = 97;
constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;
constexpr std::int16_t TransientSpriteExtra = INT16_MIN;
constexpr double ImpactDuration = 0.18;
constexpr std::size_t WeaponCount = static_cast<std::size_t>(Duke3DWeapon::Count);
}

bool Duke3DWeaponSystem::Initialize(const BuildGameImports &imports,
                                    Duke3DPlayerController &player,
                                    Duke3DActorSystem &actors,
                                    Duke3DWorldObjectSystem *worldObjects,
                                     Duke3DSoundBank *sounds)
{
    if (!imports.world || !imports.geometry) return false;

    imports_ = &imports;
    player_ = &player;
    actors_ = &actors;
    worldObjects_ = worldObjects;
    sounds_ = sounds;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    projectiles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    impacts_.clear();
    /**
     * @brief Handles assign for this part of Duke3D.
     * @param WeaponCount The weapon count value used by this operation.
     * @return The assign value.
     */
    visuals_.assign(WeaponCount, WeaponVisual{});
    /**
     * @brief Handles fill for this part of Duke3D.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    visualOverrides_.fill(false);

    // Standard ART weapon frames are used unless a game data file overrides them.
    static constexpr std::int32_t IdleTiles[] = {
        2521, 2524, 2613, 2536, 2544, 2573, 2556, 2510, 2566, 2548, 2556
    };
    static constexpr std::int32_t FireTiles[] = {
        2521, 2528, 2614, 2537, 2545, 2574, 2557, 2511, 2567, 2549, 2557
    };
    for (std::size_t index = 0; index < visuals_.size(); ++index)
    {
        visuals_[index].idleTile = IdleTiles[index];
        visuals_[index].fireTile = FireTiles[index];
    }

    if (!LoadVisualDefinitions())
        return false;

    for (std::size_t index = 0; index < visuals_.size(); ++index)
    {
        WeaponVisual &visual = visuals_[index];
        if (imports.assets)
        {
            const auto hasTile = [&](std::int32_t tile)
            {
                if (tile < 0) return false;
                const BuildTile *asset = imports.assets->GetTile(static_cast<std::size_t>(tile));
                return asset && asset->width > 0 && asset->height > 0 &&
                    static_cast<std::uint64_t>(asset->width) * asset->height == asset->pixels.size();
            };

            const bool hasIdle = visual.idleTile < 0 || hasTile(visual.idleTile);
            const bool hasFire = visual.fireTile < 0 || hasTile(visual.fireTile);
            if (!hasIdle || !hasFire)
            {
                if (visualOverrides_[index])
                {
                    const std::int32_t missingTile = !hasIdle ? visual.idleTile : visual.fireTile;
                    std::cerr << "Duke3D: configured weapon ART tile " << missingTile
                              << " is missing or empty\n";
                    return false;
                }

                std::cerr << "Duke3D: disabling "
                          /**
                           * @brief Returns the current default fire sound.
                           * @return The get default fire sound value.
                           */
                          << GetDefaultFireSound(static_cast<Duke3DWeapon>(index))
                          << " weapon presentation; this ART frame is not present in this edition\n";
                visual.idleTile = -1;
                visual.fireTile = -1;
                visual.projectileTile = -1;
                visual.impactTile = -1;
                continue;
            }

            if (visual.idleTile < 0)
                continue;

            if (visual.projectileTile >= 0 && !hasTile(visual.projectileTile))
            {
                std::cerr << "Duke3D: configured projectile ART tile "
                          << visual.projectileTile << " is missing or empty\n";
                return false;
            }
            if (visual.impactTile >= 0 && !hasTile(visual.impactTile))
            {
                std::cerr << "Duke3D: configured impact ART tile "
                          << visual.impactTile << " is missing or empty\n";
                return false;
            }
        }

        if (visual.idleTile >= 0 && sounds_)
        {
            const char *defaultSound = GetDefaultFireSound(static_cast<Duke3DWeapon>(index));
            const std::string soundName = visual.fireSound.empty()
                ? defaultSound : visual.fireSound;
            if (!sounds_->HasSound(soundName))
            {
                if (visualOverrides_[index])
                {
                    std::cerr << "Duke3D: configured weapon sound alias '"
                              << soundName << "' is missing\n";
                    return false;
                }

                std::cerr << "Duke3D: disabling " << soundName
                          << " weapon presentation; this sound is not available in this edition\n";
                visual.idleTile = -1;
                visual.fireTile = -1;
                visual.projectileTile = -1;
                visual.impactTile = -1;
            }
        }
    }
    fireCooldown_ = 0.0;
    fireAnimationRemaining_ = 0.0;
    switchRemaining_ = 0.0;
    pendingWeapon_ = Duke3DWeapon::Count;
    state_ = Duke3DWeaponState::Ready;
    fireHeld_ = false;
    fireRequested_ = false;
    return true;
}

void Duke3DWeaponSystem::Shutdown() noexcept
{
    /**
     * @brief Handles reset transient state for this part of Duke3D.
     * @return The reset transient state value.
     */
    ResetTransientState();
    imports_ = nullptr;
    player_ = nullptr;
    actors_ = nullptr;
    worldObjects_ = nullptr;
    sounds_ = nullptr;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    visuals_.clear();
    fireCooldown_ = 0.0;
    fireAnimationRemaining_ = 0.0;
    switchRemaining_ = 0.0;
    pendingWeapon_ = Duke3DWeapon::Count;
    state_ = Duke3DWeaponState::Ready;
    fireHeld_ = false;
    fireRequested_ = false;
}

void Duke3DWeaponSystem::HandleInput(const BuildInputEvent &event) noexcept
{
    if (!imports_ || !player_) return;

    if (event.type == BuildInputEventType::MouseButtonDown &&
        event.mouseButton == PrimaryMouseButton)
    {
        holstered_ = false;
        fireHeld_ = true;
        fireRequested_ = true;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param type Damage or event type to apply.
     * @return The if value.
     */
    } else if (event.type == BuildInputEventType::MouseButtonUp &&
               event.mouseButton == PrimaryMouseButton)
    {
        fireHeld_ = false;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param type Damage or event type to apply.
     * @return The if value.
     */
    } else if (event.type == BuildInputEventType::KeyDown && !event.repeat)
    {
        Duke3DWeapon weapon;
        if (GetWeaponForKey(event.key, weapon))
            /**
             * @brief Handles request weapon for this part of Duke3D.
             * @param weapon Weapon to use or update.
             * @return The request weapon value.
             */
            RequestWeapon(weapon);
    /**
     * @brief Handles if for this part of Duke3D.
     * @param type Damage or event type to apply.
     * @return The if value.
     */
    } else if (event.type == BuildInputEventType::MouseWheel && event.wheelY != 0)
    {
        Duke3DPlayerState &state = player_->GetMutableState();
        const int direction = event.wheelY > 0 ? 1 : -1;
        const int count = static_cast<int>(Duke3DWeapon::Count);
        int current = static_cast<int>(state.GetCurrentWeapon());
        for (int attempt = 0; attempt < count; ++attempt)
        {
            current = (current + direction + count) % count;
            const Duke3DWeapon candidate = static_cast<Duke3DWeapon>(current);
            const std::size_t candidateIndex = static_cast<std::size_t>(candidate);
            if (IsWeaponSupported(candidate) && state.OwnsWeapon(candidate) &&
                /**
                 * @brief Handles size for this part of Duke3D.
                 * @return The size value.
                 */
                candidateIndex < visuals_.size() && visuals_[candidateIndex].idleTile >= 0)
            {
                /**
                 * @brief Handles request weapon for this part of Duke3D.
                 * @param candidate The candidate value used by this operation.
                 * @return The request weapon value.
                 */
                RequestWeapon(candidate);
                break;
            }
        }
    }
}

void Duke3DWeaponSystem::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !player_ || !actors_ || deltaSeconds <= 0.0) return;

    const double step = std::clamp(deltaSeconds, 0.0, ProjectileStepLimit);
    fireCooldown_ = std::max(0.0, fireCooldown_ - step);
    fireAnimationRemaining_ = std::max(0.0, fireAnimationRemaining_ - step);
    switchRemaining_ = std::max(0.0, switchRemaining_ - step);
    /**
     * @brief Updates projectiles using the elapsed time.
     * @param step The step value used by this operation.
     * @return The update projectiles value.
     */
    UpdateProjectiles(step);

    if (state_ == Duke3DWeaponState::Switching)
    {
        if (switchRemaining_ <= 0.0)
        {
            if (pendingWeapon_ != Duke3DWeapon::Count)
                /**
                 * @brief Returns the current mutable state.
                 * @return The get mutable state value.
                 */
                player_->GetMutableState().SelectWeapon(pendingWeapon_);
            pendingWeapon_ = Duke3DWeapon::Count;
            state_ = Duke3DWeaponState::Ready;
        }
        fireRequested_ = false;
        return;
    }

    if (state_ == Duke3DWeaponState::Firing && fireAnimationRemaining_ <= 0.0)
        state_ = fireCooldown_ > 0.0 ? Duke3DWeaponState::Cooldown : Duke3DWeaponState::Ready;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param state_ The state_ value used by this operation.
     * @return The if value.
     */
    else if (state_ == Duke3DWeaponState::Cooldown && fireCooldown_ <= 0.0)
        state_ = Duke3DWeaponState::Ready;

    if ((fireHeld_ || fireRequested_) && fireCooldown_ <= 0.0 &&
        state_ != Duke3DWeaponState::Switching)
        /**
         * @brief Handles fire current weapon for this part of Duke3D.
         * @return The fire current weapon value.
         */
        FireCurrentWeapon();

    fireRequested_ = false;
}

void Duke3DWeaponSystem::ResetTransientState() noexcept
{
    for (const Projectile &projectile : projectiles_)
        /**
         * @brief Handles hide projectile sprite for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The hide projectile sprite value.
         */
        HideProjectileSprite(projectile.spriteIndex);
    for (const Projectile &impact : impacts_)
        /**
         * @brief Handles hide projectile sprite for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The hide projectile sprite value.
         */
        HideProjectileSprite(impact.spriteIndex);
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    projectiles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    impacts_.clear();
    fireCooldown_ = 0.0;
    fireAnimationRemaining_ = 0.0;
    switchRemaining_ = 0.0;
    pendingWeapon_ = Duke3DWeapon::Count;
    state_ = Duke3DWeaponState::Ready;
    fireHeld_ = false;
    fireRequested_ = false;
    holstered_ = false;
}

void Duke3DWeaponSystem::ClearFireInput() noexcept
{
    fireHeld_ = false;
    fireRequested_ = false;
}

void Duke3DWeaponSystem::SelectDmoWeapon(Duke3DWeapon weapon) noexcept
{
    if (!player_ || !IsWeaponSupported(weapon) ||
        /**
         * @brief Returns the current game state.
         * @return The get state value.
         */
        !player_->GetState().OwnsWeapon(weapon))
        return;
    /**
     * @brief Handles request weapon for this part of Duke3D.
     * @param weapon Weapon to use or update.
     * @return The request weapon value.
     */
    RequestWeapon(weapon);
}

void Duke3DWeaponSystem::ToggleHolster() noexcept
{
    holstered_ = !holstered_;
    if (holstered_) ClearFireInput();
}

bool Duke3DWeaponSystem::IsHolstered() const noexcept
{
    return holstered_;
}

void Duke3DWeaponSystem::QuickKick()
{
    if (!player_ || !imports_) return;
    Duke3DPlayerState &playerState = player_->GetMutableState();
    const Duke3DWeapon previousWeapon = playerState.GetCurrentWeapon();
    if (!playerState.SelectWeapon(Duke3DWeapon::Kick)) return;

    holstered_ = false;
    const bool fired = FireCurrentWeapon();
    /**
     * @brief Selects the requested weapon.
     * @param previousWeapon The previous weapon value used by this operation.
     * @return The select weapon value.
     */
    playerState.SelectWeapon(previousWeapon);
    fireHeld_ = false;
    fireRequested_ = false;
    fireAnimationRemaining_ = 0.0;
    state_ = Duke3DWeaponState::Ready;
    if (!fired) fireCooldown_ = 0.0;
}

bool Duke3DWeaponSystem::IsFiring() const noexcept
{
    return state_ == Duke3DWeaponState::Firing || fireHeld_ || fireRequested_;
}

Duke3DWeaponState Duke3DWeaponSystem::GetState() const noexcept
{
    return state_;
}

float Duke3DWeaponSystem::GetSwitchProgress() const noexcept
{
    if (switchDuration_ <= 0.0 || state_ != Duke3DWeaponState::Switching) return 1.0f;
    return static_cast<float>(std::clamp(1.0 - switchRemaining_ / switchDuration_, 0.0, 1.0));
}

std::int32_t Duke3DWeaponSystem::GetHudTile() const noexcept
{
    if (holstered_ || !player_ || visuals_.size() != WeaponCount) return -1;
    const std::size_t index = static_cast<std::size_t>(player_->GetState().GetCurrentWeapon());
    if (index >= visuals_.size()) return -1;
    const WeaponVisual &visual = visuals_[index];
    return state_ == Duke3DWeaponState::Firing && visual.fireTile >= 0
        ? visual.fireTile : visual.idleTile;
}

float Duke3DWeaponSystem::GetHudRecoil() const noexcept
{
    if (fireAnimationDuration_ <= 0.0 || fireAnimationRemaining_ <= 0.0) return 0.0f;
    const double amount = fireAnimationRemaining_ / fireAnimationDuration_;
    return static_cast<float>(std::clamp(amount, 0.0, 1.0));
}

std::size_t Duke3DWeaponSystem::GetActiveProjectileCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return projectile.active; }));
}

std::size_t Duke3DWeaponSystem::GetActiveMineCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) {
            return projectile.active && projectile.proximityMine;
        }));
}

bool Duke3DWeaponSystem::IsWeaponSupported(Duke3DWeapon weapon) noexcept
{
    return GetProfile(weapon).supported;
}

/**
 * @brief Returns the current default fire sound.
 * @param weapon Weapon to use or update.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const char *Duke3DWeaponSystem::GetDefaultFireSound(Duke3DWeapon weapon) noexcept
{
    switch (weapon)
    {
    case Duke3DWeapon::Kick: return "kick_fire";
    case Duke3DWeapon::Pistol: return "pistol_fire";
    case Duke3DWeapon::Shotgun: return "shotgun_fire";
    case Duke3DWeapon::Chaingun: return "chaingun_fire";
    case Duke3DWeapon::RPG: return "rpg_fire";
    case Duke3DWeapon::PipeBomb: return "pipebomb_throw";
    case Duke3DWeapon::Shrinker: return "shrinker_fire";
    case Duke3DWeapon::Devastator: return "devastator_fire";
    case Duke3DWeapon::TripMine: return "tripmine_place";
    case Duke3DWeapon::FreezeRay: return "freeze_fire";
    case Duke3DWeapon::Expander: return "expander_fire";
    default: return "weapon_fire";
    }
}

bool Duke3DWeaponSystem::ParseWeaponName(const std::string &name,
                                         Duke3DWeapon &weapon) noexcept
{
    std::string value = name;
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    static constexpr const char *names[] = {
        "kick", "pistol", "shotgun", "chaingun", "rpg", "pipebomb",
        "shrinker", "devastator", "tripmine", "freezeray", "expander"
    };
    for (std::size_t index = 0; index < WeaponCount; ++index)
    {
        if (value == names[index])
        {
            weapon = static_cast<Duke3DWeapon>(index);
            return true;
        }
    }
    return false;
}

bool Duke3DWeaponSystem::LoadVisualDefinitions()
{
    if (!imports_) return false;
    std::string definitionText;
    if (!Duke3DReadTextFile(*imports_, "DUKE3D.WEAPONS", definitionText))
        return true;

    /**
     * @brief Handles input for this part of Duke3D.
     * @param definitionText The definition text value used by this operation.
     * @return The input value.
     */
    std::istringstream input(definitionText);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        /**
         * @brief Handles row for this part of Duke3D.
         * @param line The line value used by this operation.
         * @return The row value.
         */
        std::istringstream row(line);
        std::string weaponName;
        if (!(row >> weaponName)) continue;

        Duke3DWeapon weapon;
        WeaponVisual visual;
        if (!ParseWeaponName(weaponName, weapon) ||
            !(row >> visual.idleTile >> visual.fireTile >> visual.projectileTile >> visual.impactTile))
        {
            std::cerr << "Duke3D: invalid weapon visual at line " << lineNumber << '\n';
            continue;
        }
        row >> visual.fireSound;
        const auto validTile = [](std::int32_t tile)
        {
            return tile >= -1 && tile <= INT16_MAX;
        };
        if (!validTile(visual.idleTile) || !validTile(visual.fireTile) ||
            /**
             * @brief Handles valid tile for this part of Duke3D.
             * @param projectileTile The projectile tile value used by this operation.
             * @return The valid tile value.
             */
            !validTile(visual.projectileTile) || !validTile(visual.impactTile))
        {
            std::cerr << "Duke3D: ignored out-of-range weapon tile at line "
                      << lineNumber << '\n';
            continue;
        }
        const std::size_t index = static_cast<std::size_t>(weapon);
        visuals_[index] = std::move(visual);
        visualOverrides_[index] = true;
    }
    return true;
}

std::int32_t Duke3DWeaponSystem::GetProjectileTile(Duke3DWeapon weapon) const noexcept
{
    const std::size_t index = static_cast<std::size_t>(weapon);
    return index < visuals_.size() ? visuals_[index].projectileTile : -1;
}

std::int32_t Duke3DWeaponSystem::GetImpactTile(Duke3DWeapon weapon) const noexcept
{
    const std::size_t index = static_cast<std::size_t>(weapon);
    return index < visuals_.size() ? visuals_[index].impactTile : -1;
}

Duke3DWeaponSystem::WeaponProfile Duke3DWeaponSystem::GetProfile(
    Duke3DWeapon weapon) noexcept
{
    WeaponProfile profile;
    switch (weapon)
    {
    case Duke3DWeapon::Kick:
        profile.damage = 12;
        profile.fireInterval = 0.45;
        profile.range = 160.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Pistol:
        profile.ammo = Duke3DAmmo::Bullets;
        profile.ammoCost = 1;
        profile.damage = 20;
        profile.fireInterval = 0.32;
        profile.range = 8192.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Shotgun:
        profile.ammo = Duke3DAmmo::Shells;
        profile.ammoCost = 1;
        profile.damage = 8;
        profile.pelletCount = 7;
        profile.fireInterval = 0.85;
        profile.range = 4096.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Chaingun:
        profile.ammo = Duke3DAmmo::Bullets;
        profile.ammoCost = 1;
        profile.damage = 10;
        profile.fireInterval = 0.11;
        profile.range = 8192.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::RPG:
        profile.ammo = Duke3DAmmo::Rockets;
        profile.ammoCost = 1;
        profile.damage = 100;
        profile.fireInterval = 0.9;
        profile.projectileSpeed = 3200.0;
        profile.explosionRadius = 512.0;
        profile.projectile = true;
        profile.supported = true;
        break;
    case Duke3DWeapon::PipeBomb:
        profile.ammo = Duke3DAmmo::PipeBombs;
        profile.ammoCost = 1;
        profile.damage = 120;
        profile.fireInterval = 0.65;
        profile.projectileSpeed = 1500.0;
        profile.projectileGravity = 1800.0;
        profile.explosionRadius = 640.0;
        profile.projectileFuse = 2.5;
        profile.projectile = true;
        profile.supported = true;
        break;
    case Duke3DWeapon::Shrinker:
        profile.ammo = Duke3DAmmo::ShrinkerCells;
        profile.ammoCost = 1;
        profile.damage = 4;
        profile.fireInterval = 0.22;
        profile.range = 6144.0;
        profile.effect = Duke3DActorEffect::Shrunk;
        profile.effectDuration = 5.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Devastator:
        profile.ammo = Duke3DAmmo::DevastatorRounds;
        profile.ammoCost = 2;
        profile.damage = 60;
        profile.fireInterval = 0.75;
        profile.projectileSpeed = 2800.0;
        profile.explosionRadius = 360.0;
        profile.projectileCount = 2;
        profile.projectile = true;
        profile.supported = true;
        break;
    case Duke3DWeapon::TripMine:
        profile.ammo = Duke3DAmmo::TripMines;
        profile.ammoCost = 1;
        profile.damage = 150;
        profile.fireInterval = 0.6;
        profile.explosionRadius = 520.0;
        profile.projectileFuse = 30.0;
        profile.mineTriggerRadius = 240.0;
        profile.proximityMine = true;
        profile.projectile = true;
        profile.supported = true;
        break;
    case Duke3DWeapon::FreezeRay:
        profile.ammo = Duke3DAmmo::FreezerCells;
        profile.ammoCost = 1;
        profile.damage = 5;
        profile.fireInterval = 0.15;
        profile.range = 6144.0;
        profile.effect = Duke3DActorEffect::Frozen;
        profile.effectDuration = 3.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Expander:
        profile.ammo = Duke3DAmmo::ExpanderCells;
        profile.ammoCost = 1;
        profile.damage = 8;
        profile.fireInterval = 0.25;
        profile.range = 6144.0;
        profile.effect = Duke3DActorEffect::Expanded;
        profile.effectDuration = 6.0;
        profile.supported = true;
        break;
    case Duke3DWeapon::Count:
    default:
        break;
    }
    return profile;
}

bool Duke3DWeaponSystem::GetWeaponForKey(BuildKey key,
                                         Duke3DWeapon &weapon) noexcept
{
    switch (key)
    {
    case BuildKey::Digit1: weapon = Duke3DWeapon::Kick; return true;
    case BuildKey::Digit2: weapon = Duke3DWeapon::Pistol; return true;
    case BuildKey::Digit3: weapon = Duke3DWeapon::Shotgun; return true;
    case BuildKey::Digit4: weapon = Duke3DWeapon::Chaingun; return true;
    case BuildKey::Digit5: weapon = Duke3DWeapon::RPG; return true;
    case BuildKey::Digit6: weapon = Duke3DWeapon::PipeBomb; return true;
    case BuildKey::Digit7: weapon = Duke3DWeapon::Shrinker; return true;
    case BuildKey::Digit8: weapon = Duke3DWeapon::Devastator; return true;
    case BuildKey::Digit9: weapon = Duke3DWeapon::TripMine; return true;
    case BuildKey::Digit0: weapon = Duke3DWeapon::FreezeRay; return true;
    case BuildKey::Minus: weapon = Duke3DWeapon::Expander; return true;
    default: return false;
    }
}

void Duke3DWeaponSystem::RequestWeapon(Duke3DWeapon weapon) noexcept
{
    const std::size_t index = static_cast<std::size_t>(weapon);
    if (!player_ || index >= visuals_.size() || !IsWeaponSupported(weapon) ||
        /**
         * @brief Returns the current game state.
         * @return The get state value.
         */
        visuals_[index].idleTile < 0 || !player_->GetState().OwnsWeapon(weapon) ||
        weapon == player_->GetState().GetCurrentWeapon() ||
        state_ == Duke3DWeaponState::Switching)
        return;

    pendingWeapon_ = weapon;
    holstered_ = false;
    switchRemaining_ = switchDuration_;
    fireHeld_ = false;
    fireRequested_ = false;
    fireAnimationRemaining_ = 0.0;
    state_ = Duke3DWeaponState::Switching;
}

BuildVector3 Duke3DWeaponSystem::GetAimDirection(std::int32_t angleOffset,
                                                  double verticalOffset) const noexcept
{
    const BuildCamera &camera = imports_->world->camera;
    const double angle = static_cast<double>((camera.angle + angleOffset) & 2047) *
        (FullTurn / AngleUnitsPerTurn);
    BuildVector3 direction{
        std::cos(angle),
        std::sin(angle),
        -(static_cast<double>(camera.horizon - 100) * AimHeightScale + verticalOffset)
    };

    const double length = std::sqrt(direction.x * direction.x +
        direction.y * direction.y + direction.z * direction.z);
    if (length > 0.0)
    {
        direction.x /= length;
        direction.y /= length;
        direction.z /= length;
    }
    return direction;
}

bool Duke3DWeaponSystem::FireCurrentWeapon()
{
    const Duke3DWeapon weapon = player_->GetState().GetCurrentWeapon();
    const WeaponProfile profile = GetProfile(weapon);
    const std::size_t visualIndex = static_cast<std::size_t>(weapon);
    if (!profile.supported || visualIndex >= visuals_.size() ||
        visuals_[visualIndex].idleTile < 0)
        return false;

    Duke3DPlayerState &state = player_->GetMutableState();
    if (profile.ammoCost > 0 && !state.SpendAmmo(profile.ammo, profile.ammoCost))
    {
        fireCooldown_ = 0.12;
        return false;
    }

    fireCooldown_ = profile.fireInterval;
    fireAnimationDuration_ = std::min(0.22, std::max(0.08, profile.fireInterval * 0.45));
    fireAnimationRemaining_ = fireAnimationDuration_;
    state_ = Duke3DWeaponState::Firing;

    const WeaponVisual *visual = &visuals_[visualIndex];
    const std::string soundName = visual && !visual->fireSound.empty()
        /**
         * @brief Returns the current default fire sound.
         * @param weapon Weapon to use or update.
         * @return The get default fire sound value.
         */
        ? visual->fireSound : GetDefaultFireSound(weapon);
    /**
     * @brief Handles play sound for this part of Duke3D.
     * @param soundName The sound name value used by this operation.
     * @return The play sound value.
     */
    PlaySound(soundName);

    if (profile.projectile)
    {
        for (std::int32_t index = 0; index < profile.projectileCount; ++index)
        {
            const std::int32_t spread = profile.projectileCount > 1
                ? (index == 0 ? -18 : 18) : 0;
            /**
             * @brief Handles launch projectile for this part of Duke3D.
             * @param profile The profile value used by this operation.
             * @param spread The spread value used by this operation.
             * @return The launch projectile value.
             */
            LaunchProjectile(profile, spread, GetProjectileTile(weapon), GetImpactTile(weapon));
        }
    } else
    {
        /**
         * @brief Handles fire hitscan for this part of Duke3D.
         * @param profile The profile value used by this operation.
         * @return The fire hitscan value.
         */
        FireHitscan(profile);
    }
    return true;
}

void Duke3DWeaponSystem::FireHitscan(const WeaponProfile &profile)
{
    const BuildCamera &camera = imports_->world->camera;
    static constexpr std::int32_t spreadOffsets[] = { 0, -26, 26, -52, 52, -78, 78 };

    for (std::int32_t pellet = 0; pellet < profile.pelletCount; ++pellet)
    {
        const std::int32_t offset = profile.pelletCount > 1
            ? spreadOffsets[pellet % (sizeof(spreadOffsets) / sizeof(spreadOffsets[0]))] : 0;
        const double verticalSpread = profile.pelletCount > 1
            ? static_cast<double>((pellet % 3) - 1) * 0.015 : 0.0;
        const BuildVector3 direction = GetAimDirection(offset, verticalSpread);
        const BuildRayHit hit = imports_->geometry->HitScan(
            camera.position, camera.sector, direction, profile.range, true,
            ProjectileClipMask);
        if (!hit.hit) continue;
        /**
         * @brief Handles play sound for this part of Duke3D.
         * @param position Destination position in world coordinates.
         * @param sector Index of the map sector for this position.
         * @return The play sound value.
         */
        PlaySound("bullet_impact", &hit.position, hit.sector);
        if (hit.type != BuildRayHit::Type::Sprite || hit.sprite < 0)
            continue;

        const std::size_t spriteIndex = static_cast<std::size_t>(hit.sprite);
        if (profile.effect != Duke3DActorEffect::None)
            /**
             * @brief Applies effect to the current object or world.
             * @param spriteIndex The sprite index value used by this operation.
             * @param effect The effect value used by this operation.
             * @param effectDuration The effect duration value used by this operation.
             * @return The apply effect value.
             */
            actors_->ApplyEffect(spriteIndex, profile.effect, profile.effectDuration);
        if (profile.damage > 0 &&
            /**
             * @brief Applies damage to the current object or world.
             * @param spriteIndex The sprite index value used by this operation.
             * @param damage The damage value used by this operation.
             * @return The apply damage value.
             */
            !actors_->ApplyDamage(spriteIndex, profile.damage) && worldObjects_)
            /**
             * @brief Applies damage to the current object or world.
             * @param spriteIndex The sprite index value used by this operation.
             * @param damage The damage value used by this operation.
             * @return The apply damage value.
             */
            worldObjects_->ApplyDamage(spriteIndex, profile.damage);
    }
}

void Duke3DWeaponSystem::LaunchProjectile(const WeaponProfile &profile,
                                          std::int32_t angleOffset,
                                          std::int32_t projectileTile,
                                          std::int32_t impactTile)
{
    const BuildCamera &camera = imports_->world->camera;
    const BuildVector3 direction = GetAimDirection(angleOffset);

    Projectile projectile;
    projectile.position = camera.position;
    projectile.velocity = {
        direction.x * profile.projectileSpeed,
        direction.y * profile.projectileSpeed,
        direction.z * profile.projectileSpeed
    };
    projectile.sector = camera.sector;
    projectile.damage = profile.damage;
    projectile.explosionRadius = profile.explosionRadius;
    projectile.gravity = profile.projectileGravity;
    projectile.fuse = profile.projectileFuse;
    projectile.triggerRadius = profile.mineTriggerRadius;
    projectile.proximityMine = profile.proximityMine;
    projectile.impactTile = impactTile;

    if (projectile.proximityMine)
    {
        projectile.position.x += direction.x * 192.0;
        projectile.position.y += direction.y * 192.0;
        projectile.position.z += direction.z * 192.0;
        const std::int32_t targetSector = imports_->geometry->FindSector(
            { projectile.position.x, projectile.position.y }, projectile.sector);
        if (targetSector >= 0) projectile.sector = targetSector;
    }
    if (projectileTile >= 0)
        projectile.spriteIndex = AcquireProjectileSprite(projectileTile,
            projectile.position, projectile.sector);
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param projectile The projectile value used by this operation.
     * @return The push_back value.
     */
    projectiles_.push_back(projectile);
}

void Duke3DWeaponSystem::UpdateProjectiles(double deltaSeconds)
{
    for (Projectile &projectile : projectiles_)
    {
        if (!projectile.active) continue;

        projectile.age += deltaSeconds;
        if (projectile.proximityMine)
        {
            const bool expired = projectile.fuse > 0.0 && projectile.age >= projectile.fuse;
            const bool triggered = projectile.age >= MineArmingTime &&
                /**
                 * @brief Handles has living actor within radius for this part of Duke3D.
                 * @param position Destination position in world coordinates.
                 * @param sector Index of the map sector for this position.
                 * @param triggerRadius The trigger radius value used by this operation.
                 * @return The has living actor within radius value.
                 */
                actors_->HasLivingActorWithinRadius(projectile.position,
                    projectile.sector, projectile.triggerRadius);
            if (expired || triggered)
            {
                /**
                 * @brief Handles explode for this part of Duke3D.
                 * @param projectile The projectile value used by this operation.
                 * @return The explode value.
                 */
                Explode(projectile);
                /**
                 * @brief Handles show impact for this part of Duke3D.
                 * @param projectile The projectile value used by this operation.
                 * @param position Destination position in world coordinates.
                 * @param sector Index of the map sector for this position.
                 * @return The show impact value.
                 */
                ShowImpact(projectile, projectile.position, projectile.sector);
                projectile.active = false;
            }
            continue;
        }

        if (projectile.fuse > 0.0 && projectile.age >= projectile.fuse)
        {
            /**
             * @brief Handles explode for this part of Duke3D.
             * @param projectile The projectile value used by this operation.
             * @return The explode value.
             */
            Explode(projectile);
            /**
             * @brief Handles show impact for this part of Duke3D.
             * @param projectile The projectile value used by this operation.
             * @param position Destination position in world coordinates.
             * @param sector Index of the map sector for this position.
             * @return The show impact value.
             */
            ShowImpact(projectile, projectile.position, projectile.sector);
            projectile.active = false;
            continue;
        }

        // A thrown explosive follows a simple falling arc.
        projectile.velocity.z += projectile.gravity * deltaSeconds;
        const BuildVector3 movement{
            projectile.velocity.x * deltaSeconds,
            projectile.velocity.y * deltaSeconds,
            projectile.velocity.z * deltaSeconds
        };
        const double distance = std::sqrt(movement.x * movement.x +
            movement.y * movement.y + movement.z * movement.z);
        if (distance <= 0.001) continue;

        const BuildVector3 direction{
            movement.x / distance,
            movement.y / distance,
            movement.z / distance
        };
        const BuildRayHit hit = imports_->geometry->HitScan(
            projectile.position, projectile.sector, direction, distance, true,
            ProjectileClipMask);
        if (hit.hit)
        {
            projectile.position = hit.position;
            projectile.sector = hit.sector;
            if (projectile.explosionRadius > 0.0)
                /**
                 * @brief Handles explode for this part of Duke3D.
                 * @param projectile The projectile value used by this operation.
                 * @return The explode value.
                 */
                Explode(projectile);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param type Damage or event type to apply.
             * @return The if value.
             */
            else if (hit.type == BuildRayHit::Type::Sprite && hit.sprite >= 0)
            {
                const std::size_t spriteIndex = static_cast<std::size_t>(hit.sprite);
                if (!actors_->ApplyDamage(spriteIndex, projectile.damage) && worldObjects_)
                    /**
                     * @brief Applies damage to the current object or world.
                     * @param spriteIndex The sprite index value used by this operation.
                     * @param damage The damage value used by this operation.
                     * @return The apply damage value.
                     */
                    worldObjects_->ApplyDamage(spriteIndex, projectile.damage);
            }
            /**
             * @brief Handles show impact for this part of Duke3D.
             * @param projectile The projectile value used by this operation.
             * @param position Destination position in world coordinates.
             * @param sector Index of the map sector for this position.
             * @return The show impact value.
             */
            ShowImpact(projectile, projectile.position, projectile.sector);
            projectile.active = false;
            continue;
        }

        projectile.position.x += movement.x;
        projectile.position.y += movement.y;
        projectile.position.z += movement.z;
        const std::int32_t nextSector = imports_->geometry->FindSector(
            { projectile.position.x, projectile.position.y }, projectile.sector);
        if (nextSector < 0)
        {
            if (projectile.explosionRadius > 0.0) Explode(projectile);
            /**
             * @brief Handles hide projectile sprite for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The hide projectile sprite value.
             */
            HideProjectileSprite(projectile.spriteIndex);
            projectile.active = false;
        } else
        {
            projectile.sector = nextSector;
            if (projectile.spriteIndex >= 0)
            {
                BuildSprite *sprite = imports_->sprites->Get(
                    static_cast<std::size_t>(projectile.spriteIndex));
                if (sprite)
                {
                    sprite->position = projectile.position;
                    sprite->sector = static_cast<std::int16_t>(projectile.sector);
                }
            }
        }
    }

    /**
     * @brief Handles erase for this part of Duke3D.
     * @return The erase value.
     */
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return !projectile.active; }), projectiles_.end());

    for (Projectile &impact : impacts_)
    {
        impact.age += deltaSeconds;
        if (impact.age >= ImpactDuration)
        {
            /**
             * @brief Handles hide projectile sprite for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The hide projectile sprite value.
             */
            HideProjectileSprite(impact.spriteIndex);
            impact.spriteIndex = -1;
        }
    }
    /**
     * @brief Handles erase for this part of Duke3D.
     * @return The erase value.
     */
    impacts_.erase(std::remove_if(impacts_.begin(), impacts_.end(),
        [](const Projectile &impact) { return impact.spriteIndex < 0; }), impacts_.end());
}

void Duke3DWeaponSystem::Explode(const Projectile &projectile)
{
    /**
     * @brief Applies radius damage to the current object or world.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @param explosionRadius The explosion radius value used by this operation.
     * @param damage The damage value used by this operation.
     * @return The apply radius damage value.
     */
    actors_->ApplyRadiusDamage(projectile.position, projectile.sector,
        projectile.explosionRadius, projectile.damage);
    /**
     * @brief Handles play sound for this part of Duke3D.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @return The play sound value.
     */
    PlaySound("explosion", &projectile.position, projectile.sector);
}

std::int32_t Duke3DWeaponSystem::AcquireProjectileSprite(
    std::int32_t tile, const BuildVector3 &position, std::int32_t sector)
{
    if (!imports_ || !imports_->world || !imports_->sprites || tile < 0 ||
        sector < 0 || static_cast<std::size_t>(sector) >= imports_->world->sectors.size())
        return -1;

    BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        BuildSprite &sprite = world.sprites[index];
        if (sprite.status != ProjectileSpriteStatus || sprite.texture >= 0 ||
            (sprite.flags & HiddenSpriteFlag) == 0)
            continue;
        sprite.position = position;
        sprite.sector = static_cast<std::int16_t>(sector);
        sprite.texture = static_cast<std::int16_t>(tile);
        sprite.flags = 0;
        sprite.extra = TransientSpriteExtra;
        sprite.xRepeat = 8;
        sprite.yRepeat = 8;
        return static_cast<std::int32_t>(index);
    }

    if (world.sprites.size() >= BuildMaxSprites) return -1;
    BuildSprite sprite;
    sprite.position = position;
    sprite.sector = static_cast<std::int16_t>(sector);
    sprite.status = ProjectileSpriteStatus;
    sprite.texture = static_cast<std::int16_t>(tile);
    sprite.extra = TransientSpriteExtra;
    sprite.xRepeat = 8;
    sprite.yRepeat = 8;
    return imports_->sprites->Create(sprite);
}

void Duke3DWeaponSystem::HideProjectileSprite(std::int32_t spriteIndex) noexcept
{
    if (spriteIndex < 0 || !imports_ || !imports_->sprites) return;
    BuildSprite *sprite = imports_->sprites->Get(static_cast<std::size_t>(spriteIndex));
    if (!sprite) return;
    sprite->texture = -1;
    sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
    sprite->extra = TransientSpriteExtra;
    sprite->status = ProjectileSpriteStatus;
}

void Duke3DWeaponSystem::ShowImpact(Projectile &projectile,
                                   const BuildVector3 &position,
                                   std::int32_t sector)
{
    if (projectile.spriteIndex < 0 || projectile.impactTile < 0 || !imports_ ||
        !imports_->sprites)
    {
        /**
         * @brief Handles hide projectile sprite for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The hide projectile sprite value.
         */
        HideProjectileSprite(projectile.spriteIndex);
        return;
    }

    BuildSprite *sprite = imports_->sprites->Get(
        static_cast<std::size_t>(projectile.spriteIndex));
    if (!sprite)
    {
        projectile.spriteIndex = -1;
        return;
    }
    sprite->position = position;
    sprite->sector = static_cast<std::int16_t>(sector);
    sprite->texture = static_cast<std::int16_t>(projectile.impactTile);
    sprite->status = ImpactSpriteStatus;
    projectile.age = 0.0;
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param projectile The projectile value used by this operation.
     * @return The push_back value.
     */
    impacts_.push_back(projectile);
    projectile.spriteIndex = -1;
}

void Duke3DWeaponSystem::PlaySound(const std::string &name,
                                   const BuildVector3 *position,
                                   std::int32_t sector)
{
    if (!sounds_) return;
    if (name.empty() || !sounds_->HasSound(name))
        throw std::runtime_error("Duke3D is missing required sound asset '" + name + "'");
    if (position) sounds_->PlayAt(name, *position, sector);
    /**
     * @brief Handles play for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The play value.
     */
    else sounds_->Play(name);
}
