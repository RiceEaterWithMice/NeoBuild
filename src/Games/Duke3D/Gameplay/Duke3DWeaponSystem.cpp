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

std::int64_t ShiftRightArithmetic(std::int64_t value, unsigned int shift) noexcept
{
    const std::int64_t divisor = std::int64_t{ 1 } << shift;
    if (value >= 0) return value / divisor;
    return -(((-value) + divisor - 1) / divisor);
}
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
    projectiles_.clear();
    impacts_.clear();
    heavyBombPickupAges_.clear();
    heavyBombRespawnTics_.clear();
    heavyBombInWater_.clear();
    heavyBombDetonationTics_.clear();
    heavyBombPickupTicAccumulator_ = 0.0;
    heavyBombPickupTile_ = -1;
    waterSplashTile_ = -1;
    waterSplashSlimeTile_ = -1;
    heavyBombBlastRadius_ = 0;
    heavyBombStrength_ = 0;
    explosionTile_ = -1;
    explosionBottomTile_ = -1;
    handRemoteTile_ = -1;
    heavyBombScrapTile_ = -1;
    heavyBombBlastTargetTiles_.fill(-1);
    heavyBombRemoteMode_ = false;
    heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
    heavyBombWeaponTicAccumulator_ = 0.0;
    heavyBombWeaponFrame_ = 0;
    heavyBombHoldDelay_ = 0;
    heavyBombRapidFireHold_ = false;
    heavyBombNeedsFireRelease_ = false;
    heavyBombRespawnItemTime_ = 0;
    playerSpriteTile_ = -1;
    respawnMarkerRedTile_ = -1;
    respawnMarkerYellowTile_ = -1;
    respawnMarkerGreenTile_ = -1;
    transporterStarTile_ = -1;
    respawnItems_ = false;
    visuals_.assign(WeaponCount, WeaponVisual{});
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
    ResetTransientState();
    imports_ = nullptr;
    player_ = nullptr;
    actors_ = nullptr;
    worldObjects_ = nullptr;
    sounds_ = nullptr;
    visuals_.clear();
    heavyBombPickupAges_.clear();
    heavyBombRespawnTics_.clear();
    heavyBombInWater_.clear();
    heavyBombPickupTicAccumulator_ = 0.0;
    heavyBombPickupTile_ = -1;
    waterSplashTile_ = -1;
    waterSplashSlimeTile_ = -1;
    heavyBombBlastRadius_ = 0;
    heavyBombStrength_ = 0;
    explosionTile_ = -1;
    explosionBottomTile_ = -1;
    handRemoteTile_ = -1;
    heavyBombScrapTile_ = -1;
    heavyBombBlastTargetTiles_.fill(-1);
    heavyBombRespawnItemTime_ = 0;
    playerSpriteTile_ = -1;
    respawnMarkerRedTile_ = -1;
    respawnMarkerYellowTile_ = -1;
    respawnMarkerGreenTile_ = -1;
    transporterStarTile_ = -1;
    respawnItems_ = false;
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
    } else if (event.type == BuildInputEventType::MouseButtonUp &&
               event.mouseButton == PrimaryMouseButton)
    {
        fireHeld_ = false;
    } else if (event.type == BuildInputEventType::KeyDown && !event.repeat)
    {
        Duke3DWeapon weapon;
        if (GetWeaponForKey(event.key, weapon))
            RequestWeapon(weapon);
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
                candidateIndex < visuals_.size() && visuals_[candidateIndex].idleTile >= 0)
            {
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
    UpdateProjectiles(step);

    if (state_ == Duke3DWeaponState::Switching)
    {
        if (switchRemaining_ <= 0.0)
        {
            if (pendingWeapon_ != Duke3DWeapon::Count)
                player_->GetMutableState().SelectWeapon(pendingWeapon_);
            pendingWeapon_ = Duke3DWeapon::Count;
            state_ = Duke3DWeaponState::Ready;
        }
        fireRequested_ = false;
        return;
    }

    if (UpdateHeavyBombWeapon(step))
    {
        fireRequested_ = false;
        return;
    }

    if (state_ == Duke3DWeaponState::Firing && fireAnimationRemaining_ <= 0.0)
        state_ = fireCooldown_ > 0.0 ? Duke3DWeaponState::Cooldown : Duke3DWeaponState::Ready;
    else if (state_ == Duke3DWeaponState::Cooldown && fireCooldown_ <= 0.0)
        state_ = Duke3DWeaponState::Ready;

    if ((fireHeld_ || fireRequested_) && fireCooldown_ <= 0.0 &&
        state_ != Duke3DWeaponState::Switching)
        FireCurrentWeapon();

    fireRequested_ = false;
}

void Duke3DWeaponSystem::ResetTransientState() noexcept
{
    for (const Projectile &projectile : projectiles_)
        HideProjectileSprite(projectile.spriteIndex);
    for (const Projectile &impact : impacts_)
        HideProjectileSprite(impact.spriteIndex);
    projectiles_.clear();
    impacts_.clear();
    heavyBombPickupAges_.clear();
    heavyBombInWater_.clear();
    heavyBombDetonationTics_.clear();
    heavyBombPickupTicAccumulator_ = 0.0;
    heavyBombRemoteMode_ = false;
    heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
    heavyBombWeaponTicAccumulator_ = 0.0;
    heavyBombWeaponFrame_ = 0;
    heavyBombHoldDelay_ = 0;
    heavyBombRapidFireHold_ = false;
    heavyBombNeedsFireRelease_ = false;
    fireCooldown_ = 0.0;
    fireAnimationRemaining_ = 0.0;
    switchRemaining_ = 0.0;
    pendingWeapon_ = Duke3DWeapon::Count;
    state_ = Duke3DWeaponState::Ready;
    fireHeld_ = false;
    fireRequested_ = false;
    holstered_ = false;
}

void Duke3DWeaponSystem::SetHeavyBombPickupTile(std::int32_t tile) noexcept
{
    const std::int32_t configuredTile = tile >= 0 && tile <= INT16_MAX ? tile : -1;
    if (heavyBombPickupTile_ == configuredTile) return;
    heavyBombPickupTile_ = configuredTile;
    heavyBombPickupAges_.clear();
    heavyBombRespawnTics_.clear();
    heavyBombInWater_.clear();
    heavyBombDetonationTics_.clear();
    heavyBombRemoteMode_ = false;
    heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
    heavyBombWeaponTicAccumulator_ = 0.0;
    heavyBombWeaponFrame_ = 0;
    heavyBombHoldDelay_ = 0;
    heavyBombRapidFireHold_ = false;
    heavyBombNeedsFireRelease_ = false;
    heavyBombPickupTicAccumulator_ = 0.0;
}

bool Duke3DWeaponSystem::SetHeavyBombDetonationOptions(
    std::int32_t blastRadius, std::int32_t strength,
    std::int32_t explosionTile, std::int32_t explosionBottomTile,
    std::int32_t handRemoteTile, std::int32_t scrapTile) noexcept
{
    if (blastRadius <= 0 || blastRadius > 32767 ||
        strength <= 0 || strength > 32767 ||
        explosionTile < 0 || explosionTile > INT16_MAX ||
        explosionBottomTile < 0 || explosionBottomTile > INT16_MAX ||
        handRemoteTile < 0 || handRemoteTile > INT16_MAX ||
        scrapTile < 0 || scrapTile > INT16_MAX - 15)
        return false;

    heavyBombBlastRadius_ = blastRadius;
    heavyBombStrength_ = strength;
    explosionTile_ = explosionTile;
    explosionBottomTile_ = explosionBottomTile;
    handRemoteTile_ = handRemoteTile;
    heavyBombScrapTile_ = scrapTile;
    return true;
}

void Duke3DWeaponSystem::SetHeavyBombBlastTargetTiles(
    const std::array<std::int32_t, 9> &tiles) noexcept
{
    for (std::size_t index = 0; index < heavyBombBlastTargetTiles_.size(); ++index)
        heavyBombBlastTargetTiles_[index] =
            tiles[index] >= 0 && tiles[index] <= INT16_MAX ? tiles[index] : -1;
}

std::size_t Duke3DWeaponSystem::GetPendingHeavyBombDetonationCount() const noexcept
{
    return heavyBombDetonationTics_.size();
}

bool Duke3DWeaponSystem::SetHeavyBombRespawnOptions(
    bool enabled, std::int32_t respawnTics, std::int32_t playerSpriteTile,
    std::int32_t respawnMarkerRedTile, std::int32_t respawnMarkerYellowTile,
    std::int32_t respawnMarkerGreenTile, std::int32_t transporterStarTile) noexcept
{
    const auto validOptionalTile = [](std::int32_t tile)
    {
        return tile >= -1 && tile <= INT16_MAX;
    };
    if (playerSpriteTile < 0 || playerSpriteTile > INT16_MAX ||
        !validOptionalTile(respawnMarkerRedTile) ||
        !validOptionalTile(respawnMarkerYellowTile) ||
        !validOptionalTile(respawnMarkerGreenTile) ||
        !validOptionalTile(transporterStarTile) ||
        (enabled && (respawnTics <= 0 || respawnTics >= INT16_MAX ||
                     respawnMarkerRedTile < 0 ||
                     respawnMarkerYellowTile < 0 ||
                     respawnMarkerGreenTile < 0 ||
                     transporterStarTile < 0)) ||
        (!enabled && (respawnTics < 0 || respawnTics > 32767)))
        return false;

    respawnItems_ = enabled;
    heavyBombRespawnItemTime_ = std::max(0, respawnTics);
    playerSpriteTile_ = playerSpriteTile;
    respawnMarkerRedTile_ = respawnMarkerRedTile;
    respawnMarkerYellowTile_ = respawnMarkerYellowTile;
    respawnMarkerGreenTile_ = respawnMarkerGreenTile;
    transporterStarTile_ = transporterStarTile;
    return true;
}

std::vector<Duke3DHeavyBombRespawnSaveState>
Duke3DWeaponSystem::CaptureHeavyBombRespawnSaveState() const
{
    std::vector<Duke3DHeavyBombRespawnSaveState> state;
    state.reserve(heavyBombRespawnTics_.size());
    for (const auto &entry : heavyBombRespawnTics_)
        state.push_back({ entry.first, entry.second });
    std::sort(state.begin(), state.end(),
        [](const Duke3DHeavyBombRespawnSaveState &left,
           const Duke3DHeavyBombRespawnSaveState &right)
        {
            return left.spriteIndex < right.spriteIndex;
        });
    return state;
}

bool Duke3DWeaponSystem::ValidateHeavyBombRespawnSaveState(
    const std::vector<Duke3DHeavyBombRespawnSaveState> &state,
    const std::vector<BuildSprite> &sprites) const noexcept
{
    if (state.size() > sprites.size()) return false;
    if (!state.empty() &&
        (heavyBombPickupTile_ < 0 || transporterStarTile_ < 0 ||
         !actors_ || heavyBombRespawnItemTime_ <= 0))
        return false;

    std::size_t previousIndex = 0;
    bool first = true;
    for (const Duke3DHeavyBombRespawnSaveState &entry : state)
    {
        if (entry.spriteIndex >= sprites.size() || entry.ticsRemaining <= 0 ||
            entry.ticsRemaining > heavyBombRespawnItemTime_ ||
            (!first && entry.spriteIndex <= previousIndex))
            return false;

        const BuildSprite &sprite = sprites[entry.spriteIndex];
        if (sprite.status != 2 || sprite.texture != heavyBombPickupTile_ ||
            sprite.owner != static_cast<std::int32_t>(entry.spriteIndex) ||
            sprite.xRepeat == 0 || sprite.yRepeat == 0 ||
            (sprite.flags & HiddenSpriteFlag) == 0)
            return false;

        previousIndex = entry.spriteIndex;
        first = false;
    }
    return true;
}

bool Duke3DWeaponSystem::RestoreHeavyBombRespawnSaveState(
    const std::vector<Duke3DHeavyBombRespawnSaveState> &state)
{
    if (!imports_ || !imports_->world ||
        !ValidateHeavyBombRespawnSaveState(state, imports_->world->sprites))
        return false;

    heavyBombRespawnTics_.clear();
    for (const Duke3DHeavyBombRespawnSaveState &entry : state)
    {
        heavyBombRespawnTics_.emplace(entry.spriteIndex, entry.ticsRemaining);
        heavyBombPickupAges_.erase(entry.spriteIndex);
    }
    return true;
}

void Duke3DWeaponSystem::ClearFireInput() noexcept
{
    fireHeld_ = false;
    fireRequested_ = false;
}

void Duke3DWeaponSystem::SelectDmoWeapon(Duke3DWeapon weapon) noexcept
{
    if (!player_ || !IsWeaponSupported(weapon) ||
        !player_->GetState().OwnsWeapon(weapon))
        return;
    RequestWeapon(weapon);
}

void Duke3DWeaponSystem::SelectWeaponFromScript(Duke3DWeapon weapon) noexcept
{
    if (!player_ || !IsWeaponSupported(weapon) ||
        !player_->GetState().OwnsWeapon(weapon))
        return;

    // A later CON weapon grant replaces a switch that has not finished yet.
    if (state_ == Duke3DWeaponState::Switching)
    {
        pendingWeapon_ = Duke3DWeapon::Count;
        switchRemaining_ = 0.0;
        state_ = Duke3DWeaponState::Ready;
    }

    holstered_ = false;
    if (weapon == player_->GetState().GetCurrentWeapon())
    {
        ClearFireInput();
        return;
    }

    RequestWeapon(weapon);
    if (state_ != Duke3DWeaponState::Switching)
    {
        // A missing ART view tile must not prevent a CON script from changing
        // the player's current weapon.
        player_->GetMutableState().SelectWeapon(weapon);
        pendingWeapon_ = Duke3DWeapon::Count;
        switchRemaining_ = 0.0;
        fireHeld_ = false;
        fireRequested_ = false;
        fireAnimationRemaining_ = 0.0;
        state_ = Duke3DWeaponState::Ready;
    }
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
    if (heavyBombRemoteMode_ && player_->GetState().GetCurrentWeapon() == Duke3DWeapon::PipeBomb)
        return handRemoteTile_;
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

    std::istringstream input(definitionText);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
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
        visuals_[index].idleTile < 0 || !player_->GetState().OwnsWeapon(weapon) ||
        weapon == player_->GetState().GetCurrentWeapon() ||
        state_ == Duke3DWeaponState::Switching ||
        heavyBombWeaponPhase_ != HeavyBombWeaponPhase::Ready)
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
    if (player_->IsTipActive() || player_->IsPstomping()) return false;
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
        ? visual->fireSound : GetDefaultFireSound(weapon);
    PlaySound(soundName);

    if (profile.projectile)
    {
        for (std::int32_t index = 0; index < profile.projectileCount; ++index)
        {
            const std::int32_t spread = profile.projectileCount > 1
                ? (index == 0 ? -18 : 18) : 0;
            LaunchProjectile(profile, spread, GetProjectileTile(weapon), GetImpactTile(weapon));
        }
    } else
    {
        FireHitscan(profile);
    }
    return true;
}

bool Duke3DWeaponSystem::ThrowHeavyBomb(std::uint8_t holdDelay)
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry ||
        !player_ || heavyBombPickupTile_ < 0 || heavyBombStrength_ <= 0 ||
        !player_->GetState().OwnsWeapon(Duke3DWeapon::PipeBomb) ||
        player_->GetState().GetAmmo(Duke3DAmmo::PipeBombs) <= 0)
        return false;

    const std::int32_t playerSpriteIndex = player_->GetPlayerSpriteIndex();
    if (playerSpriteIndex < 0) return false;
    const BuildSprite *playerSprite = imports_->sprites->Get(
        static_cast<std::size_t>(playerSpriteIndex));
    if (!playerSprite || playerSprite->sector < 0 ||
        static_cast<std::size_t>(playerSprite->sector) >= imports_->world->sectors.size())
        return false;

    const BuildCamera &camera = imports_->world->camera;
    const double angle = static_cast<double>(camera.angle & 2047) *
        (6.28318530717958647692 / 2048.0);
    const bool groundedCrouch = player_->IsGrounded() && player_->IsCrouching();

    BuildSprite bomb;
    bomb.position = {
        playerSprite->position.x + std::cos(angle) * 256.0,
        playerSprite->position.y + std::sin(angle) * 256.0,
        camera.position.z
    };
    bomb.sector = playerSprite->sector;
    bomb.status = 2;
    bomb.texture = static_cast<std::int16_t>(heavyBombPickupTile_);
    bomb.shade = -16;
    bomb.clipDistance = 0;
    bomb.xRepeat = 9;
    bomb.yRepeat = 9;
    bomb.angle = static_cast<std::int16_t>(camera.angle & 2047);
    bomb.owner = static_cast<std::int16_t>(playerSpriteIndex);
    const std::int32_t launchSpeed = (groundedCrouch ? 15 : 140) +
        (static_cast<std::int32_t>(holdDelay) << 5);
    bomb.xVelocity = static_cast<std::int16_t>(std::clamp(
        launchSpeed, static_cast<std::int32_t>(INT16_MIN),
        static_cast<std::int32_t>(INT16_MAX)));
    bomb.yVelocity = 0;
    bomb.zVelocity = static_cast<std::int16_t>(std::clamp(
        groundedCrouch ? (camera.horizon - 100) * 20
            : -512 - (camera.horizon - 100) * 20,
        static_cast<int>(INT16_MIN), static_cast<int>(INT16_MAX)));
    bomb.flags = 257u;
    bomb.extra = static_cast<std::int16_t>(std::clamp(
        heavyBombStrength_, 0, static_cast<std::int32_t>(INT16_MAX)));
    if (groundedCrouch)
    {
        bomb.yVelocity = 3;
        bomb.position.z += 8.0 * 256.0;
    }

    const BuildVector3 direction{ std::cos(angle), std::sin(angle), 0.0 };
    const BuildRayHit nearHit = imports_->geometry->HitScan(
        playerSprite->position, playerSprite->sector, direction, 512.0, true,
        ProjectileClipMask);
    if (nearHit.hit)
    {
        // Atomic's hits() uses CLIPMASK1 and reacts to any blocking hit.
        bomb.angle = static_cast<std::int16_t>((bomb.angle + 1024) & 2047);
        bomb.zVelocity = static_cast<std::int16_t>(bomb.zVelocity / 3);
        bomb.xVelocity = static_cast<std::int16_t>(bomb.xVelocity / 3);
    }

    const std::int32_t spriteIndex = imports_->sprites->Create(bomb);
    if (spriteIndex < 0)
        throw std::runtime_error("Duke3D could not create the native HEAVYHBOMB actor");
    if (!player_->GetMutableState().SpendAmmo(Duke3DAmmo::PipeBombs, 1))
    {
        imports_->sprites->Destroy(static_cast<std::size_t>(spriteIndex));
        return false;
    }

    heavyBombPickupAges_[static_cast<std::size_t>(spriteIndex)] = 0;
    return true;
}

bool Duke3DWeaponSystem::UpdateHeavyBombWeapon(double deltaSeconds)
{
    if (!player_ ||
        player_->GetState().GetCurrentWeapon() != Duke3DWeapon::PipeBomb)
        return false;

    if (heavyBombWeaponPhase_ == HeavyBombWeaponPhase::Ready)
    {
        if (heavyBombNeedsFireRelease_)
        {
            if (!fireHeld_) heavyBombNeedsFireRelease_ = false;
            return true;
        }
        if (!(fireHeld_ || fireRequested_)) return false;
        if (player_->IsTipActive() || player_->IsPstomping()) return true;

        if (heavyBombRemoteMode_)
            heavyBombWeaponPhase_ = HeavyBombWeaponPhase::RemoteTriggering;
        else
        {
            if (!player_->GetState().OwnsWeapon(Duke3DWeapon::PipeBomb) ||
                player_->GetState().GetAmmo(Duke3DAmmo::PipeBombs) <= 0)
                return true;
            heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Throwing;
            heavyBombHoldDelay_ = 0;
            heavyBombRapidFireHold_ = false;
        }

        // The input tic sets kb=1; the animation advances on the next tic.
        heavyBombWeaponFrame_ = 1;
        heavyBombWeaponTicAccumulator_ = 0.0;
        fireAnimationDuration_ = 20.0 / 26.0;
        fireAnimationRemaining_ = fireAnimationDuration_;
        fireCooldown_ = 0.0;
        state_ = Duke3DWeaponState::Firing;
        fireRequested_ = false;
        return true;
    }

    constexpr double WeaponTicSeconds = 1.0 / 26.0;
    heavyBombWeaponTicAccumulator_ += std::clamp(deltaSeconds, 0.0, 0.25);
    while (heavyBombWeaponTicAccumulator_ + 1.0e-9 >= WeaponTicSeconds)
    {
        if (heavyBombWeaponPhase_ == HeavyBombWeaponPhase::Throwing)
        {
            if (heavyBombRapidFireHold_)
            {
                if (fireHeld_)
                {
                    heavyBombWeaponTicAccumulator_ = 0.0;
                    break;
                }
                heavyBombRapidFireHold_ = false;
            }

            // The original hand-bomb animation pauses at frame six while fire
            // is held. Releasing fire lets the throw animation continue.
            if (heavyBombWeaponFrame_ == 6 && fireHeld_)
            {
                heavyBombRapidFireHold_ = true;
                heavyBombWeaponTicAccumulator_ = 0.0;
                break;
            }

            ++heavyBombWeaponFrame_;
            if (heavyBombWeaponFrame_ == 12)
            {
                if (!ThrowHeavyBomb(heavyBombHoldDelay_))
                {
                    heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
                    heavyBombWeaponFrame_ = 0;
                    heavyBombWeaponTicAccumulator_ = 0.0;
                    heavyBombNeedsFireRelease_ = fireHeld_;
                    state_ = Duke3DWeaponState::Ready;
                    return true;
                }
            } else if (heavyBombWeaponFrame_ < 12 && fireHeld_ &&
                       heavyBombHoldDelay_ < std::numeric_limits<std::uint8_t>::max())
            {
                ++heavyBombHoldDelay_;
            }

            if (heavyBombWeaponFrame_ > 19)
            {
                // Atomic finishes the hand-bomb animation before showing the
                // remote. A fresh press is needed to trigger the remote.
                heavyBombRemoteMode_ = true;
                heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
                heavyBombWeaponFrame_ = 0;
                heavyBombWeaponTicAccumulator_ = 0.0;
                heavyBombNeedsFireRelease_ = fireHeld_;
                fireCooldown_ = 0.0;
                fireAnimationRemaining_ = 0.0;
                state_ = Duke3DWeaponState::Ready;
                return true;
            }
        } else if (heavyBombWeaponPhase_ == HeavyBombWeaponPhase::RemoteTriggering)
        {
            ++heavyBombWeaponFrame_;
            if (heavyBombWeaponFrame_ == 2)
                DetonateOwnedHeavyBombs();

            if (heavyBombWeaponFrame_ == 10)
            {
                heavyBombRemoteMode_ = false;
                heavyBombWeaponPhase_ = HeavyBombWeaponPhase::Ready;
                heavyBombWeaponFrame_ = 0;
                heavyBombWeaponTicAccumulator_ = 0.0;
                heavyBombNeedsFireRelease_ = fireHeld_;
                fireCooldown_ = 0.0;
                fireAnimationRemaining_ = 0.0;
                state_ = Duke3DWeaponState::Ready;

                if (player_->GetState().GetAmmo(Duke3DAmmo::PipeBombs) <= 0)
                {
                    Duke3DPlayerState &playerState = player_->GetMutableState();
                    for (std::int32_t candidateIndex =
                             static_cast<std::int32_t>(Duke3DWeapon::PipeBomb) - 1;
                         candidateIndex >= 0; --candidateIndex)
                    {
                        const Duke3DWeapon candidate =
                            static_cast<Duke3DWeapon>(candidateIndex);
                        const WeaponProfile candidateProfile = GetProfile(candidate);
                        if (!playerState.OwnsWeapon(candidate) ||
                            (candidateProfile.ammoCost > 0 &&
                             playerState.GetAmmo(candidateProfile.ammo) <= 0))
                            continue;
                        if (playerState.SelectWeapon(candidate)) break;
                    }
                }
                return true;
            }
        }

        heavyBombWeaponTicAccumulator_ -= WeaponTicSeconds;
    }

    state_ = Duke3DWeaponState::Firing;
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
        PlaySound("bullet_impact", &hit.position, hit.sector);
        if (hit.type != BuildRayHit::Type::Sprite || hit.sprite < 0)
            continue;

        const std::size_t spriteIndex = static_cast<std::size_t>(hit.sprite);
        const BuildSprite *hitSprite = imports_->sprites->Get(spriteIndex);
        if (hitSprite && hitSprite->texture == heavyBombPickupTile_)
        {
            StartHeavyBombDetonation(spriteIndex, true);
            continue;
        }
        if (profile.effect != Duke3DActorEffect::None)
            actors_->ApplyEffect(spriteIndex, profile.effect, profile.effectDuration);
        if (profile.damage > 0 &&
            !actors_->ApplyDamage(spriteIndex, profile.damage) && worldObjects_)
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
                actors_->HasLivingActorWithinRadius(projectile.position,
                    projectile.sector, projectile.triggerRadius);
            if (expired || triggered)
            {
                Explode(projectile);
                ShowImpact(projectile, projectile.position, projectile.sector);
                projectile.active = false;
            }
            continue;
        }

        if (projectile.fuse > 0.0 && projectile.age >= projectile.fuse)
        {
            Explode(projectile);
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
            if (hit.type == BuildRayHit::Type::Sprite && hit.sprite >= 0)
            {
                const std::size_t spriteIndex = static_cast<std::size_t>(hit.sprite);
                const BuildSprite *hitSprite = imports_->sprites->Get(spriteIndex);
                if (hitSprite && hitSprite->texture == heavyBombPickupTile_)
                    StartHeavyBombDetonation(spriteIndex, true);
                else if (projectile.explosionRadius <= 0.0 &&
                    !actors_->ApplyDamage(spriteIndex, projectile.damage) && worldObjects_)
                    worldObjects_->ApplyDamage(spriteIndex, projectile.damage);
            }
            if (projectile.explosionRadius > 0.0)
                Explode(projectile);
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

    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return !projectile.active; }), projectiles_.end());

    for (Projectile &impact : impacts_)
    {
        impact.age += deltaSeconds;
        if (impact.age >= ImpactDuration)
        {
            HideProjectileSprite(impact.spriteIndex);
            impact.spriteIndex = -1;
        }
    }
    impacts_.erase(std::remove_if(impacts_.begin(), impacts_.end(),
        [](const Projectile &impact) { return impact.spriteIndex < 0; }), impacts_.end());
}

bool Duke3DWeaponSystem::SetHeavyBombWaterSplashTile(
    std::int32_t tile, std::int32_t slimeTile) noexcept
{
    if (tile < 0 || tile > INT16_MAX - 4 ||
        slimeTile < -1 || slimeTile > INT16_MAX)
    {
        waterSplashTile_ = -1;
        waterSplashSlimeTile_ = -1;
        heavyBombInWater_.clear();
        return false;
    }

    waterSplashTile_ = tile;
    waterSplashSlimeTile_ = slimeTile;
    heavyBombInWater_.clear();
    return true;
}

std::size_t Duke3DWeaponSystem::InitializeHeavyBombMapActors()
{
    if (!imports_ || !imports_->world || !imports_->sprites ||
        heavyBombPickupTile_ < 0)
        return 0;

    std::size_t initialized = 0;
    for (std::size_t spriteIndex = 0;
         spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
    {
        BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (!sprite || sprite->texture != heavyBombPickupTile_ ||
            sprite->sector < 0 ||
            static_cast<std::size_t>(sprite->sector) >= imports_->world->sectors.size() ||
            (sprite->flags & HiddenSpriteFlag) != 0 ||
            sprite->status < 0 || sprite->status > 2)
            continue;

        // Atomic removes palette variants in its single-player spawn path.
        if (sprite->palette != 0)
        {
            sprite->status = 5;
            sprite->xRepeat = 0;
            sprite->yRepeat = 0;
            continue;
        }

        if (sprite->status == 2 && sprite->owner >= 0) continue;

        // Atomic's map spawn path moves HEAVYHBOMB into the normal actor list.
        sprite->status = 2;
        sprite->owner = static_cast<std::int16_t>(spriteIndex);
        sprite->shade = -17;
        sprite->clipDistance = 0;
        sprite->xRepeat = 9;
        sprite->yRepeat = 9;
        sprite->yVelocity = 4;
        sprite->flags = static_cast<std::uint16_t>(sprite->flags | 257u);
        if (sprite->extra <= 0 && heavyBombStrength_ > 0)
            sprite->extra = static_cast<std::int16_t>(heavyBombStrength_);
        ++initialized;
    }

    return initialized;
}

void Duke3DWeaponSystem::UpdateHeavyBombWaterSplashActors(
    std::size_t spriteCount)
{
    if (!imports_ || !imports_->world || !imports_->sprites || waterSplashTile_ < 0)
        return;

    spriteCount = std::min(spriteCount, imports_->world->sprites.size());
    for (std::size_t spriteIndex = 0; spriteIndex < spriteCount; ++spriteIndex)
    {
        BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (!sprite || sprite->status != 5 ||
            sprite->extra != TransientSpriteExtra ||
            sprite->texture < waterSplashTile_ ||
            sprite->texture > waterSplashTile_ + 4 ||
            sprite->owner < 0 ||
            static_cast<std::size_t>(sprite->owner) >= imports_->world->sprites.size())
            continue;

        const BuildSprite *sourceBomb = imports_->sprites->Get(
            static_cast<std::size_t>(sprite->owner));
        if (!sourceBomb || sourceBomb->status != 2)
            continue;

        if (sprite->sector < 0 ||
            static_cast<std::size_t>(sprite->sector) >= imports_->world->sectors.size())
        {
            sprite->texture = -1;
            sprite->flags = HiddenSpriteFlag;
            continue;
        }

        ++sprite->lotag;
        if (sprite->lotag == 1)
        {
            const std::int16_t lotag =
                imports_->world->sectors[static_cast<std::size_t>(sprite->sector)].lotag;
            if (lotag != 1 && lotag != 2)
            {
                sprite->texture = -1;
                sprite->flags = HiddenSpriteFlag;
                continue;
            }

            if (sounds_)
            {
                const Duke3DSoundBank::NumberedSound *splashSound =
                    sounds_->FindAliasDefinition("ITEM_SPLASH");
                if (splashSound && splashSound->number >= 0)
                    sounds_->PlayNumberedAt(splashSound->number, sprite->position,
                        sprite->sector, {}, false, static_cast<std::int32_t>(spriteIndex));
            }
        }

        if (sprite->lotag == 3)
        {
            sprite->lotag = 0;
            ++sprite->hitag;
            if (sprite->hitag >= 5)
            {
                sprite->texture = -1;
                sprite->flags = HiddenSpriteFlag;
            } else
                sprite->texture = static_cast<std::int16_t>(waterSplashTile_ + sprite->hitag);
        }
    }
}

void Duke3DWeaponSystem::UpdateHeavyBombActorTic()
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry ||
        !actors_ || heavyBombPickupTile_ < 0)
        return;

    constexpr std::uint32_t BombClipMask = 0x00010001u;
    constexpr double FloorClearance = 1.0 * 256.0;
    constexpr double MovementClearance = 4.0 * 256.0;
    constexpr double ZRangeDistance = 127.0;
    constexpr std::int32_t MaximumFallSpeed = 6144;
    constexpr std::int32_t WaterFallSpeed = 3144;

    const BuildWorld &world = *imports_->world;
    const std::size_t spriteCount = world.sprites.size();
    std::vector<BuildSprite> pendingWaterSplashes;
    for (std::size_t spriteIndex = 0; spriteIndex < spriteCount; ++spriteIndex)
    {
        BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (!sprite || sprite->status != 2 ||
            sprite->texture != heavyBombPickupTile_ ||
            (sprite->flags & HiddenSpriteFlag) != 0 ||
            sprite->sector < 0 ||
            static_cast<std::size_t>(sprite->sector) >= world.sectors.size())
            continue;

        if (sprite->owner < 0)
        {
            // Atomic's map spawn setup makes the sprite its own owner.
            sprite->owner = static_cast<std::int16_t>(spriteIndex);
            sprite->shade = -17;
            sprite->clipDistance = 0;
            sprite->xRepeat = 9;
            sprite->yRepeat = 9;
            sprite->yVelocity = 4;
            sprite->flags = static_cast<std::uint16_t>(sprite->flags | 257u);
        } else if ((sprite->xRepeat == 0 || sprite->yRepeat == 0) &&
                   heavyBombDetonationTics_.find(spriteIndex) ==
                       heavyBombDetonationTics_.end())
        {
            // Atomic keeps moving the invisible bomb while its explosion timer runs.
            continue;
        }

        // The original findplayer() distance uses the previous player
        // position, Manhattan horizontal distance and a 1/16 vertical term.
        const BuildVector3 previousPlayerPosition = player_->GetPreviousPosition();
        const auto toBuildInteger = [](double value)
        {
            return static_cast<std::int64_t>(value);
        };
        const auto absolute = [](std::int64_t value)
        {
            return value < 0 ? -value : value;
        };
        const std::int64_t distanceX = absolute(
            toBuildInteger(previousPlayerPosition.x) -
            toBuildInteger(sprite->position.x));
        const std::int64_t distanceY = absolute(
            toBuildInteger(previousPlayerPosition.y) -
            toBuildInteger(sprite->position.y));
        const std::int64_t distanceZ = absolute(
            toBuildInteger(previousPlayerPosition.z) -
            toBuildInteger(sprite->position.z) + 28 * 256);
        const std::int64_t playerDistance =
            distanceX + distanceY + (distanceZ >> 4);
        if (playerDistance < 1220)
            sprite->flags = static_cast<std::uint16_t>(sprite->flags & ~257u);
        else
            sprite->flags = static_cast<std::uint16_t>(sprite->flags | 257u);

        const BuildSector &sector =
            world.sectors[static_cast<std::size_t>(sprite->sector)];
        const BuildVector3 rangePosition{
            sprite->position.x, sprite->position.y,
            sprite->position.z - FloorClearance
        };
        const BuildVerticalRange range = imports_->geometry->GetZRange(
            rangePosition, sprite->sector, ZRangeDistance, BombClipMask,
            static_cast<std::int32_t>(spriteIndex));
        if (!std::isfinite(range.floorZ) || !std::isfinite(range.ceilingZ) ||
            range.floorZ < range.ceilingZ)
            continue;

        const double floorLimit = range.floorZ - FloorClearance;
        std::int32_t gravity = actors_->GetGravityConstant();
        if (sector.lotag == 2) gravity /= 6;

        if (sprite->position.z < floorLimit)
        {
            if (sector.lotag == 2 && sprite->zVelocity > 3122)
                sprite->zVelocity = static_cast<std::int16_t>(WaterFallSpeed);

            if (sprite->zVelocity < MaximumFallSpeed)
                sprite->zVelocity = static_cast<std::int16_t>(std::min(
                    MaximumFallSpeed,
                    static_cast<std::int32_t>(sprite->zVelocity) + gravity));
            else
                sprite->zVelocity = static_cast<std::int16_t>(MaximumFallSpeed);
        }

        // The native actor allows three floor bounces. HEAVYHBOMB starts with
        // yvel 4, so ordinary map and tossed bombs settle without extra bounces.
        if (sector.lotag != 1 && sprite->position.z >= floorLimit &&
            sprite->yVelocity < 3)
        {
            if (sprite->yVelocity > 0 ||
                std::abs(range.floorZ - static_cast<double>(sector.floorZ)) < 0.01)
            {
                if (sounds_)
                {
                    const Duke3DSoundBank::NumberedSound *bounceSound =
                        sounds_->FindAliasDefinition("PIPEBOMB_BOUNCE");
                    if (bounceSound && bounceSound->number >= 0)
                        sounds_->PlayNumberedAt(bounceSound->number, sprite->position,
                            sprite->sector, {}, false, static_cast<std::int32_t>(spriteIndex));
                }
            }

            sprite->zVelocity = static_cast<std::int16_t>(
                -((4 - sprite->yVelocity) << 8));
            if (sector.lotag == 2) sprite->zVelocity >>= 2;
            ++sprite->yVelocity;
        }

        if (sprite->position.z < range.ceilingZ)
        {
            sprite->position.z = range.ceilingZ + 3.0 * 256.0;
            sprite->zVelocity = 0;
        }

        BuildMoveResult moved;
        moved.position = sprite->position;
        moved.sector = sprite->sector;
        const std::int32_t angle = sprite->angle & 2047;
        const std::int64_t moveX = ShiftRightArithmetic(
            static_cast<std::int64_t>(sprite->xVelocity) *
                world.sineTable[static_cast<std::size_t>((angle + 512) & 2047)],
            14);
        const std::int64_t moveY = ShiftRightArithmetic(
            static_cast<std::int64_t>(sprite->xVelocity) *
                world.sineTable[static_cast<std::size_t>(angle)],
            14);
        if (moveX != 0 || moveY != 0)
        {
            // Atomic's movesprite clips from the top of the sprite, not its
            // origin. The ART tile height and yrepeat determine that offset.
            double clipZOffset = 0.0;
            if (imports_->assets)
            {
                const BuildTile *tile = imports_->assets->GetTile(
                    static_cast<std::size_t>(sprite->texture));
                if (tile && tile->height > 0)
                    clipZOffset = static_cast<double>(tile->height) *
                        static_cast<double>(sprite->yRepeat) * 2.0;
            }
            BuildVector3 clipPosition = sprite->position;
            clipPosition.z -= clipZOffset;
            moved = imports_->geometry->ClipMove(
                clipPosition, sprite->sector,
                { static_cast<double>(moveX), static_cast<double>(moveY) },
                static_cast<double>(sprite->clipDistance) * 4.0,
                MovementClearance, MovementClearance, BombClipMask,
                static_cast<std::int32_t>(spriteIndex));
            sprite->position.x = moved.position.x;
            sprite->position.y = moved.position.y;
            if (moved.sector >= 0 &&
                static_cast<std::size_t>(moved.sector) < world.sectors.size())
                sprite->sector = static_cast<std::int16_t>(moved.sector);
        }

        // Atomic defines TICSPERFRAME as 120 / 26 == 4. movesprite
        // integrates zvel using (zvel * TICSPERFRAME) >> 3.
        const std::int64_t verticalStep = ShiftRightArithmetic(
            static_cast<std::int64_t>(sprite->zVelocity) * 4, 3);
        const double nextZ = sprite->position.z +
            static_cast<double>(verticalStep);
        if (nextZ > floorLimit && sprite->zVelocity >= 0)
        {
            sprite->position.z = floorLimit;
            sprite->zVelocity = 0;
        } else
            sprite->position.z = nextZ;

        const BuildSector &movedSector =
            world.sectors[static_cast<std::size_t>(sprite->sector)];

        // Atomic offsets a settled bomb by 32 BUILD units in surface water.
        if (movedSector.lotag == 1 && sprite->zVelocity == 0)
        {
            sprite->position.z += 32.0 * 256.0;
            if (heavyBombInWater_.insert(spriteIndex).second && waterSplashTile_ >= 0)
            {
                BuildSprite splash;
                splash.position = sprite->position;
                splash.sector = sprite->sector;
                splash.status = 5;
                splash.texture = static_cast<std::int16_t>(waterSplashTile_);
                splash.flags = 128u;
                splash.shade = -16;
                splash.clipDistance = 0;
                const std::uint8_t splashRepeat = static_cast<std::uint8_t>(
                    8u + (heavyBombRandom_() & 7u));
                splash.xRepeat = splashRepeat;
                splash.yRepeat = splashRepeat;
                if (waterSplashSlimeTile_ >= 0 &&
                    (movedSector.floorTexture == waterSplashSlimeTile_ ||
                     movedSector.ceilingTexture == waterSplashSlimeTile_))
                    splash.palette = 7;
                splash.owner = static_cast<std::int16_t>(spriteIndex);
                splash.angle = sprite->angle;
                splash.extra = TransientSpriteExtra;
                splash.position.z = imports_->geometry->GetFloorZ(
                    sprite->sector, sprite->position.x, sprite->position.y);
                pendingWaterSplashes.push_back(splash);
            }
        } else
            heavyBombInWater_.erase(spriteIndex);

        if (sprite->xVelocity > 0)
        {
            const std::int32_t friction = 5 + (movedSector.lotag == 2 ? 10 : 0);
            sprite->xVelocity = static_cast<std::int16_t>(std::max(
                0, static_cast<std::int32_t>(sprite->xVelocity) - friction));
            if ((sprite->xVelocity & 8) != 0)
                sprite->flags = static_cast<std::uint16_t>(sprite->flags ^ 4u);
        }

        if (moved.hitWall >= 0 &&
            static_cast<std::size_t>(moved.hitWall) < world.walls.size())
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(moved.hitWall)];
            if (wall.point2 < world.walls.size())
            {
                const BuildWall &nextWall = world.walls[wall.point2];
                const std::int32_t wallAngle = imports_->geometry->GetAngle(
                    nextWall.x - wall.x, nextWall.y - wall.y);
                sprite->angle = static_cast<std::int16_t>(
                    ((wallAngle << 1) - sprite->angle) & 2047);
                sprite->xVelocity >>= 1;
            }
        }
    }

    // Add effects after the actor loop so sprite-vector growth cannot invalidate
    // the bomb pointer while its movement and collision state are still in use.
    for (const BuildSprite &splash : pendingWaterSplashes)
        if (imports_->sprites->Create(splash) < 0)
            throw std::runtime_error("Duke3D could not create the HEAVYHBOMB water splash");

    // Sprites created by the bomb actor begin their own updates next tic.
    UpdateHeavyBombWaterSplashActors(spriteCount);
}

bool Duke3DWeaponSystem::StartHeavyBombDetonation(
    std::size_t spriteIndex, bool stopHorizontalMovement) noexcept
{
    if (!imports_ || !imports_->sprites || heavyBombPickupTile_ < 0 ||
        heavyBombBlastRadius_ <= 0 || heavyBombStrength_ <= 0)
        return false;

    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite || sprite->status != 2 ||
        sprite->texture != heavyBombPickupTile_ ||
        sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
        (sprite->flags & HiddenSpriteFlag) != 0)
        return false;

    const bool started = heavyBombDetonationTics_.emplace(spriteIndex, 0u).second;
    if (started && stopHorizontalMovement)
        sprite->xVelocity = 0;
    return started;
}

void Duke3DWeaponSystem::DetonateOwnedHeavyBombs() noexcept
{
    if (!imports_ || !imports_->world || !player_) return;
    const std::int32_t playerSpriteIndex = player_->GetPlayerSpriteIndex();
    if (playerSpriteIndex < 0) return;

    for (std::size_t spriteIndex = 0;
         spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
    {
        const BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (sprite && sprite->owner == playerSpriteIndex)
            StartHeavyBombDetonation(spriteIndex);
    }
}

bool Duke3DWeaponSystem::CreateHeavyBombRespawnMarker(
    std::size_t spriteIndex, const BuildSprite &bomb)
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry ||
        respawnMarkerRedTile_ < 0 || bomb.sector < 0 ||
        static_cast<std::size_t>(bomb.sector) >= imports_->world->sectors.size())
        return false;

    BuildSprite marker;
    marker.position = bomb.position;
    marker.position.z = imports_->geometry->GetFloorZ(
        bomb.sector, bomb.position.x, bomb.position.y);
    marker.sector = bomb.sector;
    marker.status = 1;
    marker.texture = static_cast<std::int16_t>(respawnMarkerRedTile_);
    marker.flags = 0;
    marker.shade = 0;
    marker.clipDistance = 0;
    marker.xRepeat = 24;
    marker.yRepeat = 24;
    marker.owner = static_cast<std::int16_t>(spriteIndex);
    marker.lotag = 0;
    marker.hitag = 0;
    return imports_->sprites->Create(marker) >= 0;
}

void Duke3DWeaponSystem::ApplyHeavyBombBlast(
    std::size_t spriteIndex, const BuildSprite &bomb)
{
    if (!imports_ || !imports_->world || !imports_->sprites ||
        !imports_->geometry || !actors_ || heavyBombBlastRadius_ <= 0)
        return;

    const std::int32_t strength = bomb.extra > 0
        ? bomb.extra : heavyBombStrength_;
    if (strength <= 0) return;

    const std::int32_t damage1 = strength >> 2;
    const std::int32_t damage2 = strength >> 1;
    const std::int32_t damage3 = strength - (strength >> 2);
    const std::int32_t damage4 = strength;
    const double radius = static_cast<double>(heavyBombBlastRadius_);

    const auto distanceFromBomb = [&bomb](const BuildVector3 &position,
                                           bool playerSprite)
    {
        // Atomic's dist() compresses the vertical delta before FindDistance3D.
        // Its APLAYER sprites are lowered by PHEIGHT for the distance test.
        const std::int64_t dx = static_cast<std::int64_t>(position.x) -
            static_cast<std::int64_t>(bomb.position.x);
        const std::int64_t dy = static_cast<std::int64_t>(position.y) -
            static_cast<std::int64_t>(bomb.position.y);
        const std::int64_t playerHeight = playerSprite ? 38 * 256 : 0;
        const std::int64_t dz = static_cast<std::int64_t>(position.z) -
            static_cast<std::int64_t>(bomb.position.z) - playerHeight;
        const std::int64_t scaledZ = ShiftRightArithmetic(dz, 4);
        return std::sqrt(static_cast<double>(dx) * static_cast<double>(dx) +
                         static_cast<double>(dy) * static_cast<double>(dy) +
                         static_cast<double>(scaledZ) * static_cast<double>(scaledZ));
    };

    const auto damageAtDistance = [this, radius, damage1, damage2,
                                    damage3, damage4](double distance)
    {
        if (distance < radius / 3.0)
        {
            const std::int32_t upper = damage4 > damage3 ? damage4 : damage3 + 1;
            return std::uniform_int_distribution<std::int32_t>(
                damage3, upper - 1)(heavyBombRandom_);
        }
        if (distance < radius * 2.0 / 3.0)
        {
            const std::int32_t upper = damage3 > damage2 ? damage3 : damage2 + 1;
            return std::uniform_int_distribution<std::int32_t>(
                damage2, upper - 1)(heavyBombRandom_);
        }
        const std::int32_t upper = damage2 > damage1 ? damage2 : damage1 + 1;
        return std::uniform_int_distribution<std::int32_t>(
            damage1, upper - 1)(heavyBombRandom_);
    };

    const std::int32_t playerSpriteIndex = player_
        ? player_->GetPlayerSpriteIndex() : -1;
    // Atomic chooses one vertical visibility offset for the whole hitradius pass.
    const double radiusVisibilityOffset =
        -16.0 * 256.0 +
        static_cast<double>(std::uniform_int_distribution<std::int32_t>(
            0, (32 * 256) - 1)(heavyBombRandom_));
    const std::size_t spriteCount = imports_->world->sprites.size();
    for (std::size_t targetIndex = 0; targetIndex < spriteCount; ++targetIndex)
    {
        if (targetIndex == spriteIndex ||
            static_cast<std::int32_t>(targetIndex) == playerSpriteIndex)
            continue;

        BuildSprite *target = imports_->sprites->Get(targetIndex);
        if (!target || target->sector < 0 ||
            static_cast<std::size_t>(target->sector) >= imports_->world->sectors.size() ||
            target->texture < 0 || target->xRepeat == 0 || target->yRepeat == 0 ||
            (target->flags & HiddenSpriteFlag) != 0)
            continue;

        // Atomic's hitradius() only visits these seven sprite status lists.
        const std::int16_t status = target->status;
        const bool unconditionalStatus =
            status == 0 || status == 2 || status == 5;
        const bool conditionalStatus =
            status == 1 || status == 6 || status == 10 || status == 12;
        if (!unconditionalStatus && !conditionalStatus)
            continue;

        const auto hasConfiguredTile = [this, target](std::size_t first,
                                                       std::size_t last)
        {
            for (std::size_t tileIndex = first; tileIndex < last; ++tileIndex)
                if (heavyBombBlastTargetTiles_[tileIndex] >= 0 &&
                    target->texture == heavyBombBlastTargetTiles_[tileIndex])
                    return true;
            return false;
        };

        const bool flammable = conditionalStatus && hasConfiguredTile(4, 9);
        if (conditionalStatus && !flammable)
        {
            const bool specialTarget =
                target->texture == heavyBombBlastTargetTiles_[0] ||
                target->texture == heavyBombBlastTargetTiles_[1] ||
                target->texture == heavyBombBlastTargetTiles_[2] ||
                target->texture == heavyBombBlastTargetTiles_[3];
            const bool eligible = target->extra >= 0 &&
                (specialTarget || actors_->IsBadGuy(targetIndex) ||
                 (target->flags & 257u) != 0);
            if (!eligible)
                continue;
        }

        const bool targetIsPlayer = playerSpriteTile_ >= 0 &&
            target->texture == playerSpriteTile_;
        const double dx = target->position.x - bomb.position.x;
        const double dy = target->position.y - bomb.position.y;
        const double distance = distanceFromBomb(target->position, targetIsPlayer);
        if (distance >= radius) continue;

        if (unconditionalStatus || flammable)
        {
            // Atomic only applies this additional visibility test to bad guys
            // in the unconditional and flammable sprite lists.
            if (actors_->IsBadGuy(targetIndex))
            {
                const BuildVector3 targetVisibility{
                    target->position.x, target->position.y,
                    target->position.z + radiusVisibilityOffset
                };
                const BuildVector3 bombVisibility{
                    bomb.position.x, bomb.position.y,
                    bomb.position.z + radiusVisibilityOffset
                };
                if (!imports_->geometry->CanSee(
                        targetVisibility, target->sector,
                        bombVisibility, bomb.sector))
                    continue;
            }
        } else
        {
            const BuildVector3 targetEye{
                target->position.x, target->position.y,
                target->position.z - 8.0 * 256.0
            };
            const BuildVector3 blastEye{
                bomb.position.x, bomb.position.y,
                bomb.position.z - 12.0 * 256.0
            };
            if (!imports_->geometry->CanSee(
                    targetEye, target->sector, blastEye, bomb.sector))
                continue;
        }

        const std::int32_t damage = damageAtDistance(distance);
        if (actors_->IsActor(targetIndex))
        {
            actors_->ApplyDamage(targetIndex, damage);
            // Atomic's knockback is in the conditional bad-guy/special-target
            // branch, not the unconditional or flammable sprite branch.
            if (!unconditionalStatus && !flammable)
            {
                const std::int32_t knockbackAngle = imports_->geometry->GetAngle(
                    static_cast<std::int32_t>(dx), static_cast<std::int32_t>(dy));
                const std::int32_t knockbackVelocity = static_cast<std::int32_t>(
                    std::min<std::int64_t>(INT16_MAX,
                        static_cast<std::int64_t>(strength) << 2));
                actors_->ApplyRadiusKnockback(
                    targetIndex, knockbackAngle, knockbackVelocity);
            }
        } else if (worldObjects_)
            worldObjects_->ApplyDamage(targetIndex, damage);
    }

    if (player_ && playerSpriteIndex >= 0)
    {
        const BuildSprite *playerSprite = imports_->sprites->Get(
            static_cast<std::size_t>(playerSpriteIndex));
        if (playerSprite && playerSprite->sector >= 0 &&
            static_cast<std::size_t>(playerSprite->sector) < imports_->world->sectors.size())
        {
            const double distance = distanceFromBomb(playerSprite->position, true);
            if (distance < radius)
            {
                const BuildVector3 playerEye{
                    playerSprite->position.x, playerSprite->position.y,
                    playerSprite->position.z - 8.0 * 256.0
                };
                const BuildVector3 blastEye{
                    bomb.position.x, bomb.position.y,
                    bomb.position.z - 12.0 * 256.0
                };
                if (imports_->geometry->CanSee(
                        playerEye, playerSprite->sector, blastEye, bomb.sector))
                {
                    const std::int32_t damage = damageAtDistance(distance);
                    const std::int32_t knockbackAngle = imports_->geometry->GetAngle(
                        static_cast<std::int32_t>(
                            playerSprite->position.x - bomb.position.x),
                        static_cast<std::int32_t>(
                            playerSprite->position.y - bomb.position.y));
                    // ifhitbyweapon adds the radius damage to player momentum
                    // even when that hit reduces health to zero.
                    player_->ApplyRadiusKnockback(knockbackAngle, damage);
                    player_->Damage(damage, Duke3DDamageType::Explosion);
                }
            }
        }
    }
}

void Duke3DWeaponSystem::SpawnHeavyBombBlastEffects(
    std::size_t spriteIndex, const BuildSprite &bomb)
{
    if (sounds_)
    {
        const Duke3DSoundBank::NumberedSound *explosionSound =
            sounds_->FindAliasDefinition("PIPEBOMB_EXPLODE");
        if (!explosionSound || explosionSound->number < 0)
            throw std::runtime_error(
                "Duke3D is missing the required PIPEBOMB_EXPLODE sound definition");
        sounds_->PlayNumberedAt(explosionSound->number, bomb.position, bomb.sector,
            {}, false, static_cast<std::int32_t>(spriteIndex));
    }

    const std::size_t scrapCount = actors_->SpawnPipeBombScrap(
        spriteIndex, heavyBombScrapTile_, 8, heavyBombRandom_);
    if (scrapCount != 8)
        throw std::runtime_error(
            "Duke3D could not create all eight native pipe-bomb scrap fragments");
}

void Duke3DWeaponSystem::UpdateHeavyBombDetonations()
{
    if (!imports_ || !imports_->world || !imports_->sprites ||
        !actors_ || explosionTile_ < 0 || explosionBottomTile_ < 0)
        return;

    struct PendingBlast
    {
        std::size_t spriteIndex = 0;
        BuildSprite bomb;
        bool createBottomExplosion = false;
    };
    std::vector<std::size_t> orderedBombIndices;
    orderedBombIndices.reserve(heavyBombDetonationTics_.size());
    for (const auto &entry : heavyBombDetonationTics_)
        orderedBombIndices.push_back(entry.first);
    std::sort(orderedBombIndices.begin(), orderedBombIndices.end());

    std::vector<PendingBlast> pendingBlasts;
    for (const std::size_t spriteIndex : orderedBombIndices)
    {
        auto detonation = heavyBombDetonationTics_.find(spriteIndex);
        if (detonation == heavyBombDetonationTics_.end())
            continue;

        BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (!sprite || sprite->status != 2 ||
            sprite->texture != heavyBombPickupTile_)
        {
            heavyBombDetonationTics_.erase(detonation);
            continue;
        }

        const std::uint8_t tics = ++detonation->second;
        if (tics == 2)
        {
            sprite->yRepeat = 0;
            const BuildSprite bomb = *sprite;
            ApplyHeavyBombBlast(spriteIndex, bomb);
            pendingBlasts.push_back({ spriteIndex, bomb, bomb.zVelocity == 0 });
        }

        if (tics > 20)
        {
            // The map actor is kept hidden for item respawn; a thrown bomb is
            // removed after its source actor has finished the explosion.
            if (sprite->owner == static_cast<std::int32_t>(spriteIndex) &&
                respawnItems_)
            {
                sprite->yRepeat = 9;
                const BuildSprite bombSnapshot = *sprite;
                sprite->flags = HiddenSpriteFlag;
                heavyBombRespawnTics_[spriteIndex] = heavyBombRespawnItemTime_;
                heavyBombPickupAges_.erase(spriteIndex);
                if (!CreateHeavyBombRespawnMarker(spriteIndex, bombSnapshot))
                    throw std::runtime_error(
                        "Duke3D could not create the detonated HEAVYHBOMB respawn marker");
            } else
            {
                sprite->texture = -1;
                sprite->flags = static_cast<std::uint16_t>(
                    sprite->flags | HiddenSpriteFlag);
                sprite->xRepeat = 0;
                sprite->yRepeat = 0;
                heavyBombPickupAges_.erase(spriteIndex);
            }
            heavyBombDetonationTics_.erase(detonation);
        }
    }

    // Atomic finishes one bomb's complete effect sequence before moving to
    // the next actor in the status list.
    for (const PendingBlast &blast : pendingBlasts)
    {
        const auto createExplosion = [this, &blast](std::int32_t tile)
        {
            BuildSprite explosion;
            explosion.position = blast.bomb.position;
            explosion.sector = blast.bomb.sector;
            explosion.status = 5;
            explosion.texture = static_cast<std::int16_t>(tile);
            explosion.flags = 0;
            explosion.shade = -127;
            explosion.clipDistance = 0;
            explosion.xRepeat = 48;
            explosion.yRepeat = 48;
            explosion.owner = static_cast<std::int16_t>(blast.spriteIndex);
            const std::int32_t index = imports_->sprites->Create(explosion);
            if (index < 0 ||
                !actors_->TrackActorSprite(static_cast<std::size_t>(index), true))
                throw std::runtime_error(
                    "Duke3D could not start the CON explosion actor for a pipe bomb");
        };

        createExplosion(explosionTile_);
        if (blast.createBottomExplosion)
            createExplosion(explosionBottomTile_);
        SpawnHeavyBombBlastEffects(blast.spriteIndex, blast.bomb);
    }
}

void Duke3DWeaponSystem::UpdateHeavyBombPickups(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry ||
        !player_ || heavyBombPickupTile_ < 0 ||
        ((!heavyBombRespawnTics_.empty() || respawnItems_) &&
            (!actors_ || transporterStarTile_ < 0 ||
             respawnMarkerRedTile_ < 0 || respawnMarkerYellowTile_ < 0 ||
             respawnMarkerGreenTile_ < 0)) ||
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    constexpr double ActorTicSeconds = 1.0 / 26.0;
    constexpr std::uint8_t PickupDelayTics = 8;
    constexpr double PickupRange = 788.0;
    constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;
    heavyBombPickupTicAccumulator_ += std::min(deltaSeconds, 0.25);

    const std::int32_t playerSpriteIndex = player_->GetPlayerSpriteIndex();
    if (playerSpriteIndex < 0) return;

    const BuildCamera &camera = imports_->world->camera;
    const bool cameraSectorValid = camera.sector >= 0 &&
        static_cast<std::size_t>(camera.sector) < imports_->world->sectors.size();
    Duke3DPlayerState &state = player_->GetMutableState();
    const bool playerCanCollect = state.GetHealth() > 0 &&
        player_->GetPlayerSpriteXRepeat() >= 32;
    const std::int32_t maximumAmmo = state.GetMaximumAmmo(Duke3DAmmo::PipeBombs);

    while (heavyBombPickupTicAccumulator_ + 1.0e-9 >= ActorTicSeconds)
    {
        std::vector<std::size_t> respawnedThisTic;
        // New marker actors created during the bomb pass begin updating next tic.
        const std::size_t markerCountAtTicStart = imports_->world->sprites.size();

        // Move native bomb actors before testing their pickup conditions.
        UpdateHeavyBombActorTic();

        // Atomic's respawn marker changes from red to yellow to green while
        // its bomb counts down. Store the actor age in a sprite field so it
        // survives the normal world-sprite save path.
        if (heavyBombRespawnItemTime_ > 0 &&
            respawnMarkerRedTile_ >= 0 && respawnMarkerYellowTile_ >= 0 &&
            respawnMarkerGreenTile_ >= 0)
        {
            for (std::size_t markerIndex = 0;
                 markerIndex < markerCountAtTicStart; ++markerIndex)
            {
                BuildSprite *marker = imports_->sprites->Get(markerIndex);
                if (!marker || marker->status != 1 ||
                    (marker->texture != respawnMarkerRedTile_ &&
                     marker->texture != respawnMarkerYellowTile_ &&
                     marker->texture != respawnMarkerGreenTile_) ||
                    marker->owner < 0)
                    continue;

                const BuildSprite *owner = imports_->sprites->Get(
                    static_cast<std::size_t>(marker->owner));
                if (!owner || owner->texture != heavyBombPickupTile_)
                    continue;

                if (marker->hitag < INT16_MAX) ++marker->hitag;
                if (marker->hitag > heavyBombRespawnItemTime_)
                {
                    marker->texture = -1;
                    marker->flags = HiddenSpriteFlag;
                    marker->xRepeat = 0;
                    marker->yRepeat = 0;
                    continue;
                }

                const std::int32_t yellowStart = heavyBombRespawnItemTime_ >> 1;
                const std::int32_t greenStart = yellowStart +
                    (heavyBombRespawnItemTime_ >> 2);
                if (marker->hitag >= yellowStart && marker->hitag < greenStart)
                    marker->texture = static_cast<std::int16_t>(respawnMarkerYellowTile_);
                else if (marker->hitag > greenStart)
                    marker->texture = static_cast<std::int16_t>(respawnMarkerGreenTile_);
            }
        }

        // A collected map bomb stays hidden until its item-respawn timer ends.
        for (std::size_t spriteIndex = 0;
             spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
        {
            auto respawn = heavyBombRespawnTics_.find(spriteIndex);
            if (respawn == heavyBombRespawnTics_.end()) continue;

            BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
            if (!sprite || sprite->status != 2 ||
                sprite->texture != heavyBombPickupTile_ ||
                (sprite->flags & HiddenSpriteFlag) == 0)
            {
                heavyBombRespawnTics_.erase(respawn);
                continue;
            }

            if (--respawn->second > 0) continue;

            sprite->flags = 257u;
            heavyBombRespawnTics_.erase(respawn);
            respawnedThisTic.push_back(spriteIndex);
            // A bomb keeps the age it had when Atomic hid it for respawn.
            heavyBombPickupAges_[spriteIndex] = PickupDelayTics;

            if (sounds_)
            {
                const Duke3DSoundBank::NumberedSound *teleporterSound =
                    sounds_->FindAliasDefinition("TELEPORTER");
                if (!teleporterSound || teleporterSound->number < 0)
                    throw std::runtime_error(
                        "Duke3D is missing the required TELEPORTER respawn sound definition");
                sounds_->PlayNumberedAt(teleporterSound->number, sprite->position,
                    sprite->sector, {}, false, static_cast<std::int32_t>(spriteIndex));
            }

            BuildSprite transporterStar;
            transporterStar.position = sprite->position;
            transporterStar.sector = sprite->sector;
            transporterStar.status = 5;
            transporterStar.texture = static_cast<std::int16_t>(transporterStarTile_);
            transporterStar.flags = 130u;
            transporterStar.shade = -127;
            transporterStar.clipDistance = 0;
            transporterStar.xRepeat = 48;
            transporterStar.yRepeat = 64;
            transporterStar.angle = sprite->angle;
            transporterStar.owner = static_cast<std::int16_t>(spriteIndex);
            transporterStar.xVelocity = 128;
            transporterStar.extra = INT16_MIN;
            const std::int32_t starIndex = imports_->sprites->Create(transporterStar);
            if (starIndex < 0 ||
                !actors_->TrackActorSprite(static_cast<std::size_t>(starIndex), true))
                throw std::runtime_error(
                    "Duke3D could not create the CON transporter-star respawn effect");


        }

        // Detonations start after this tic's existing respawn countdown has
        // advanced, so a newly hidden map bomb keeps its full initial timer.
        UpdateHeavyBombDetonations();

        // Atomic checks temp_data[0] before increasing it at the end of the
        // actor update. Keeping that order makes the first pickup possible
        // on the ninth update, when the stored count is already greater than 7.
        if (playerCanCollect && cameraSectorValid &&
            state.GetAmmo(Duke3DAmmo::PipeBombs) < maximumAmmo)
        {
            // Resolve simultaneous pickups in sprite order, like the game
            // actor loop. This also makes a single remaining ammo slot stable.
            for (std::size_t spriteIndex = 0;
                 spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
            {
                if (std::find(respawnedThisTic.begin(), respawnedThisTic.end(),
                              spriteIndex) != respawnedThisTic.end())
                    continue;

                auto age = heavyBombPickupAges_.find(spriteIndex);
                if (state.GetAmmo(Duke3DAmmo::PipeBombs) >= maximumAmmo)
                    break;
                if (age == heavyBombPickupAges_.end() ||
                    age->second < PickupDelayTics)
                    continue;

                BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
                if (!sprite || sprite->status != 2 ||
                    sprite->texture != heavyBombPickupTile_ ||
                    sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
                    (sprite->flags & HiddenSpriteFlag) != 0)
                {
                    heavyBombPickupAges_.erase(age);
                    continue;
                }
                if (sprite->xVelocity != 0)
                    continue;

                const double dx = std::abs(sprite->position.x - camera.position.x);
                const double dy = std::abs(sprite->position.y - camera.position.y);
                const double major = std::max(dx, dy);
                const double minor = std::min(dx, dy);
                const double distance = major * (125.0 / 128.0) +
                    minor * (53.0 / 128.0);
                if (distance >= PickupRange ||
                    !imports_->geometry->CanSee(
                        { sprite->position.x, sprite->position.y,
                          sprite->position.z - 8.0 * 256.0 },
                        sprite->sector, camera.position, camera.sector))
                    continue;

                const BuildSprite *pickupPlayer = imports_->sprites->Get(
                    static_cast<std::size_t>(playerSpriteIndex));
                if (!pickupPlayer) continue;

                const BuildSprite *ownerSprite = sprite->owner >= 0
                    ? imports_->sprites->Get(static_cast<std::size_t>(sprite->owner))
                    : nullptr;
                const bool ownerIsPlayer = sprite->owner == playerSpriteIndex ||
                    (ownerSprite && ownerSprite->texture == playerSpriteTile_);

                const Duke3DSoundBank::NumberedSound *pickupSound = nullptr;
                if (sounds_)
                {
                    pickupSound = sounds_->FindAliasDefinition("DUKE_GET");
                    if (!pickupSound || pickupSound->number < 0)
                        throw std::runtime_error(
                            "Duke3D is missing the required DUKE_GET pickup sound definition");
                }

                const std::int32_t ammoBefore = state.GetAmmo(Duke3DAmmo::PipeBombs);
                state.AddAmmo(Duke3DAmmo::PipeBombs, 1);
                if (state.GetAmmo(Duke3DAmmo::PipeBombs) == ammoBefore)
                    continue;

                if (sounds_)
                {
                    // Atomic plays DUKE_GET from the player's sprite on pickup.
                    sounds_->PlayNumberedAt(pickupSound->number, pickupPlayer->position,
                        pickupPlayer->sector, {}, false, playerSpriteIndex);
                }

                // Atomic only selects the pipe-bomb weapon for a new weapon
                // grant or when the player is reclaiming their own dropped bomb.
                if (!state.OwnsWeapon(Duke3DWeapon::PipeBomb) ||
                    sprite->owner == playerSpriteIndex)
                {
                    state.UnlockWeapon(Duke3DWeapon::PipeBomb);
                    SelectWeaponFromScript(Duke3DWeapon::PipeBomb);
                }
                if (!ownerIsPlayer)
                    player_->SetPaletteFlash(32, 0, 32, 0);

                if (sprite->owner == static_cast<std::int32_t>(spriteIndex) &&
                    respawnItems_)
                {
                    // Map bombs respawn in place; tossed player bombs are removed.
                    const BuildSprite bombSnapshot = *sprite;
                    sprite->flags = HiddenSpriteFlag;
                    heavyBombRespawnTics_[spriteIndex] = heavyBombRespawnItemTime_;
                    if (!CreateHeavyBombRespawnMarker(spriteIndex, bombSnapshot))
                        throw std::runtime_error(
                            "Duke3D could not create the HEAVYHBOMB respawn marker");
                } else
                {
                    sprite->texture = -1;
                    sprite->flags = static_cast<std::uint16_t>(
                        sprite->flags | HiddenSpriteFlag);
                    heavyBombRespawnTics_.erase(spriteIndex);
                }
                heavyBombPickupAges_.erase(age);
            }
        }

        // The source actor raises its age after trying the pickup. Keep
        // tracking every native HEAVYHBOMB actor, including map-owned bombs.
        for (std::size_t spriteIndex = 0;
             spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
        {
            BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
            if (!sprite || sprite->status != 2 ||
                sprite->texture != heavyBombPickupTile_ ||
                sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
                (sprite->flags & HiddenSpriteFlag) != 0)
            {
                heavyBombPickupAges_.erase(spriteIndex);
                continue;
            }

            // Map actors have no owner in a map file. Atomic gives them
            // themselves as the owner when it runs the native spawn setup.
            if (sprite->owner < 0)
                sprite->owner = static_cast<std::int16_t>(spriteIndex);

            std::uint8_t &age = heavyBombPickupAges_[spriteIndex];
            if (age < PickupDelayTics) ++age;
        }

        heavyBombPickupTicAccumulator_ -= ActorTicSeconds;
    }
}

void Duke3DWeaponSystem::Explode(const Projectile &projectile)
{
    actors_->ApplyRadiusDamage(projectile.position, projectile.sector,
        projectile.explosionRadius, projectile.damage);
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
    else sounds_->Play(name);
}
