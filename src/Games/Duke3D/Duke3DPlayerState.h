/**
 * @file Duke3DPlayerState.h
 * @brief Handles duke3 d player state for the Duke3D game module.
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// Keep weapon and ammunition choices separate. Some weapons share ammunition,
// while others have their own supply.
/**
 * @brief Lists the values used for duke3 d weapon.
 */
enum class Duke3DWeapon : std::uint8_t
{
    Kick,
    Pistol,
    Shotgun,
    Chaingun,
    RPG,
    PipeBomb,
    Shrinker,
    Devastator,
    TripMine,
    FreezeRay,
    Expander,
    Count
};

/**
 * @brief Lists the values used for duke3 d ammo.
 */
enum class Duke3DAmmo : std::uint8_t
{
    Bullets,
    Shells,
    Rockets,
    PipeBombs,
    ShrinkerCells,
    DevastatorRounds,
    TripMines,
    FreezerCells,
    ExpanderCells,
    Count
};

/**
 * @brief Lists the values used for duke3 d inventory item.
 */
enum class Duke3DInventoryItem : std::uint8_t
{
    Medkit,
    Steroids,
    Jetpack,
    ScubaGear,
    NightVision,
    ProtectiveBoots,
    Count
};

/**
 * @brief Lists the values used for duke3 d damage type.
 */
enum class Duke3DDamageType : std::uint8_t
{
    Generic,
    Melee,
    Projectile,
    Explosion,
    Fire,
    Electric,
    Drowning,
    Fall
};

/**
 * @brief Lists the values used for duke3 d keycard.
 */
enum class Duke3DKeycard : std::uint8_t
{
    Red,
    Blue,
    Yellow,
    Count
};

/**
 * @brief Provides the duke3 d player state operations used by this part of NeoBuild.
 */
class Duke3DPlayerState final
{
public:
    static constexpr std::int32_t StartingAirTicks = 15 * 26;

    using AmmoArray = std::array<std::int32_t, static_cast<std::size_t>(Duke3DAmmo::Count)>;
    using WeaponArray = std::array<bool, static_cast<std::size_t>(Duke3DWeapon::Count)>;
    using InventoryArray = std::array<std::int32_t, static_cast<std::size_t>(Duke3DInventoryItem::Count)>;
    using KeycardArray = std::array<bool, static_cast<std::size_t>(Duke3DKeycard::Count)>;

    /**
     * @brief Stores the save data data used by this part of NeoBuild.
     */
    struct SaveData
    {
        std::int32_t health = 100;
        std::int32_t armor = 0;
        Duke3DWeapon currentWeapon = Duke3DWeapon::Pistol;
        AmmoArray ammunition{};
        WeaponArray ownedWeapons{};
        InventoryArray inventory{};
        KeycardArray keycards{};
        std::int32_t lives = 3;
        std::int32_t score = 0;
        double steroidsRemaining = 0.0;
        double jetpackRemaining = 0.0;
        double scubaRemaining = 0.0;
        double nightVisionRemaining = 0.0;
        double bootsRemaining = 0.0;
        std::int32_t airTicksRemaining = StartingAirTicks;
        std::int32_t drowningDamageAccumulator = 0;
        std::uint8_t jetpackStartupTic = 0;
        std::uint32_t fallDamageRandomSeed = 1;
    };

    /**
     * @brief Creates this object and sets up its initial state.
     */
    Duke3DPlayerState() noexcept
    {
        ownedWeapons_.fill(false);
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Kick)] = true;
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Pistol)] = true;
        ammunition_.fill(0);
        ammunition_[static_cast<std::size_t>(Duke3DAmmo::Bullets)] = 48;
        inventory_.fill(0);
        keycards_.fill(false);
    }

    /**
     * @brief Returns the current health.
     * @return The health value.
     */
    std::int32_t GetHealth() const noexcept { return health_; }
    /**
     * @brief Returns the current armor.
     * @return The armor value.
     */
    std::int32_t GetArmor() const noexcept { return armor_; }
    /**
     * @brief Returns the current current weapon.
     * @return The current weapon value.
     */
    Duke3DWeapon GetCurrentWeapon() const noexcept { return currentWeapon_; }

    /**
     * @brief Returns the current current ammo.
     * @return The current ammo value.
     */
    std::int32_t GetCurrentAmmo() const noexcept
    {
        switch (currentWeapon_)
        {
        case Duke3DWeapon::Shotgun: return GetAmmo(Duke3DAmmo::Shells);
        case Duke3DWeapon::RPG: return GetAmmo(Duke3DAmmo::Rockets);
        case Duke3DWeapon::PipeBomb: return GetAmmo(Duke3DAmmo::PipeBombs);
        case Duke3DWeapon::Shrinker: return GetAmmo(Duke3DAmmo::ShrinkerCells);
        case Duke3DWeapon::Devastator: return GetAmmo(Duke3DAmmo::DevastatorRounds);
        case Duke3DWeapon::TripMine: return GetAmmo(Duke3DAmmo::TripMines);
        case Duke3DWeapon::FreezeRay: return GetAmmo(Duke3DAmmo::FreezerCells);
        case Duke3DWeapon::Expander: return GetAmmo(Duke3DAmmo::ExpanderCells);
        case Duke3DWeapon::Kick: return 0;
        case Duke3DWeapon::Pistol:
        case Duke3DWeapon::Chaingun:
        default: return GetAmmo(Duke3DAmmo::Bullets);
        }
    }

    /**
     * @brief Returns the current ammo.
     * @param type The type value used by this operation.
     * @return The ammo value.
     */
    std::int32_t GetAmmo(Duke3DAmmo type) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        return index < ammunition_.size() ? ammunition_[index] : 0;
    }

    /**
     * @brief Handles owns weapon for this object.
     * @param weapon The weapon value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool OwnsWeapon(Duke3DWeapon weapon) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(weapon);
        return index < ownedWeapons_.size() && ownedWeapons_[index];
    }

    /**
     * @brief Returns the current inventory count.
     * @param item The item value used by this operation.
     * @return The inventory count value.
     */
    std::int32_t GetInventoryCount(Duke3DInventoryItem item) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(item);
        return index < inventory_.size() ? inventory_[index] : 0;
    }

    /**
     * @brief Checks whether this object has inventory item.
     * @param item The item value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool HasInventoryItem(Duke3DInventoryItem item) const noexcept
    {
        return GetInventoryCount(item) > 0;
    }

    /**
     * @brief Checks whether this object has keycard.
     * @param key Key whose state should be checked.
     * @return true when the condition is met; otherwise false.
     */
    bool HasKeycard(Duke3DKeycard key) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(key);
        return index < keycards_.size() && keycards_[index];
    }

    /**
     * @brief Handles add keycard for this object.
     * @param key Key whose state should be checked.
     */
    void AddKeycard(Duke3DKeycard key) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(key);
        if (index < keycards_.size()) keycards_[index] = true;
    }

    /**
     * @brief Returns the current lives.
     * @return The lives value.
     */
    std::int32_t GetLives() const noexcept { return lives_; }
    /**
     * @brief Sets the lives to the value supplied by the caller.
     * @param lives The lives value used by this operation.
     */
    void SetLives(std::int32_t lives) noexcept { lives_ = Clamp(lives, 0, 99); }
    /**
     * @brief Handles prepare respawn for this object.
     */
    void PrepareRespawn() noexcept
    {
        health_ = 100;
        armor_ = 0;
        steroidsRemaining_ = 0.0;
        jetpackRemaining_ = 0.0;
        scubaRemaining_ = 0.0;
        nightVisionRemaining_ = 0.0;
        bootsRemaining_ = 0.0;
        ResetAirSupply();
        ResetJetpackStartupTic();
    }

    /**
     * @brief Handles start new game for this object.
     */
    void StartNewGame() noexcept
    {
        *this = Duke3DPlayerState{};
    }
    /**
     * @brief Handles use life for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UseLife() noexcept
    {
        if (lives_ <= 0) return false;
        --lives_;
        return true;
    }

    /**
     * @brief Returns the current score.
     * @return The score value.
     */
    std::int32_t GetScore() const noexcept { return score_; }
    /**
     * @brief Handles add score for this object.
     * @param amount The amount value used by this operation.
     */
    void AddScore(std::int32_t amount) noexcept
    {
        if (amount > 0)
            score_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                999999999, static_cast<std::int64_t>(score_) + amount));
    }

    /**
     * @brief Returns the current steroids remaining.
     * @return The steroids remaining value.
     */
    double GetSteroidsRemaining() const noexcept { return steroidsRemaining_; }
    /**
     * @brief Returns the current jetpack remaining.
     * @return The jetpack remaining value.
     */
    double GetJetpackRemaining() const noexcept { return jetpackRemaining_; }
    /**
     * @brief Returns the current scuba remaining.
     * @return The scuba remaining value.
     */
    double GetScubaRemaining() const noexcept { return scubaRemaining_; }
    /**
     * @brief Returns the current night vision remaining.
     * @return The night vision remaining value.
     */
    double GetNightVisionRemaining() const noexcept { return nightVisionRemaining_; }
    /**
     * @brief Returns the current boots remaining.
     * @return The boots remaining value.
     */
    double GetBootsRemaining() const noexcept { return bootsRemaining_; }
    /**
     * @brief Returns the current air ticks remaining.
     * @return The air ticks remaining value.
     */
    std::int32_t GetAirTicksRemaining() const noexcept { return airTicksRemaining_; }
    /**
     * @brief Returns the current drowning damage accumulator.
     * @return The drowning damage accumulator value.
     */
    std::int32_t GetDrowningDamageAccumulator() const noexcept
    {
        return drowningDamageAccumulator_;
    }
    /**
     * @brief Returns the current jetpack startup tic.
     * @return The jetpack startup tic value.
     */
    std::uint8_t GetJetpackStartupTic() const noexcept { return jetpackStartupTic_; }
    /**
     * @brief Returns the current fall damage random seed.
     * @return The fall damage random seed value.
     */
    std::uint32_t GetFallDamageRandomSeed() const noexcept { return fallDamageRandomSeed_; }
    /**
     * @brief Handles next fall damage random for this object.
     * @return The next fall damage random value.
     */
    std::uint32_t NextFallDamageRandom() noexcept
    {
        fallDamageRandomSeed_ = fallDamageRandomSeed_ * 1664525u + 221297u;
        return fallDamageRandomSeed_ >> 16;
    }
    /**
     * @brief Checks whether this object has steroids active.
     * @return true when the condition is met; otherwise false.
     */
    bool HasSteroidsActive() const noexcept { return steroidsRemaining_ > 0.0; }
    /**
     * @brief Checks whether this object has jetpack active.
     * @return true when the condition is met; otherwise false.
     */
    bool HasJetpackActive() const noexcept { return jetpackRemaining_ > 0.0; }
    /**
     * @brief Checks whether this object has scuba active.
     * @return true when the condition is met; otherwise false.
     */
    bool HasScubaActive() const noexcept { return scubaRemaining_ > 0.0; }
    /**
     * @brief Checks whether this object has night vision active.
     * @return true when the condition is met; otherwise false.
     */
    bool HasNightVisionActive() const noexcept { return nightVisionRemaining_ > 0.0; }
    /**
     * @brief Checks whether this object has protective boots active.
     * @return true when the condition is met; otherwise false.
     */
    bool HasProtectiveBootsActive() const noexcept { return bootsRemaining_ > 0.0; }

    /**
     * @brief Returns the current movement speed multiplier.
     * @return The movement speed multiplier value.
     */
    double GetMovementSpeedMultiplier() const noexcept
    {
        return HasSteroidsActive() ? 1.5 : 1.0;
    }

    /**
     * @brief Sets the armor to the value supplied by the caller.
     * @param amount The amount value used by this operation.
     */
    void SetArmor(std::int32_t amount) noexcept
    {
        armor_ = Clamp(amount, 0, 100);
    }

    /**
     * @brief Handles add armor for this object.
     * @param amount The amount value used by this operation.
     */
    void AddArmor(std::int32_t amount) noexcept
    {
        if (amount > 0)
            armor_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                100, static_cast<std::int64_t>(armor_) + amount));
    }

    /**
     * @brief Handles add health for this object.
     * @param amount The amount value used by this operation.
     */
    void AddHealth(std::int32_t amount) noexcept
    {
        if (amount > 0 && health_ > 0)
            health_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                100, static_cast<std::int64_t>(health_) + amount));
    }

    /**
     * @brief Handles add ammo for this object.
     * @param type The type value used by this operation.
     * @param amount The amount value used by this operation.
     */
    void AddAmmo(Duke3DAmmo type, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        if (amount <= 0 || index >= ammunition_.size()) return;
        ammunition_[index] = static_cast<std::int32_t>(std::min<std::int64_t>(
            999, static_cast<std::int64_t>(ammunition_[index]) + amount));
    }

    /**
     * @brief Handles spend ammo for this object.
     * @param type The type value used by this operation.
     * @param amount The amount value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SpendAmmo(Duke3DAmmo type, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        if (amount <= 0 || index >= ammunition_.size() || ammunition_[index] < amount)
            return false;

        ammunition_[index] -= amount;
        return true;
    }

    /**
     * @brief Handles unlock weapon for this object.
     * @param weapon The weapon value used by this operation.
     */
    void UnlockWeapon(Duke3DWeapon weapon) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(weapon);
        if (index < ownedWeapons_.size()) ownedWeapons_[index] = true;
    }

    /**
     * @brief Handles select weapon for this object.
     * @param weapon The weapon value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SelectWeapon(Duke3DWeapon weapon) noexcept
    {
        if (!OwnsWeapon(weapon)) return false;
        currentWeapon_ = weapon;
        return true;
    }

    /**
     * @brief Handles add inventory for this object.
     * @param item The item value used by this operation.
     * @param amount The amount value used by this operation.
     */
    void AddInventory(Duke3DInventoryItem item, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(item);
        if (amount <= 0 || index >= inventory_.size()) return;
        inventory_[index] = static_cast<std::int32_t>(std::min<std::int64_t>(
            99, static_cast<std::int64_t>(inventory_[index]) + amount));
    }

    /**
     * @brief Handles use inventory item for this object.
     * @param item The item value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UseInventoryItem(Duke3DInventoryItem item) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(item);
        if (index >= inventory_.size() || inventory_[index] <= 0 || health_ <= 0)
            return false;

        switch (item)
        {
        case Duke3DInventoryItem::Medkit:
            if (health_ >= 100) return false;
            AddHealth(25);
            break;
        case Duke3DInventoryItem::Steroids:
            steroidsRemaining_ = std::min(120.0, steroidsRemaining_ + 15.0);
            break;
        case Duke3DInventoryItem::Jetpack:
            jetpackRemaining_ = std::min(120.0, jetpackRemaining_ + 15.0);
            break;
        case Duke3DInventoryItem::ScubaGear:
            scubaRemaining_ = std::min(180.0, scubaRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::NightVision:
            nightVisionRemaining_ = std::min(180.0, nightVisionRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::ProtectiveBoots:
            bootsRemaining_ = std::min(180.0, bootsRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::Count:
        default:
            return false;
        }

        --inventory_[index];
        return true;
    }

    /**
     * @brief Updates timed effects using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param updateScuba The update scuba value used by this operation.
     */
    void UpdateTimedEffects(double deltaSeconds, bool updateScuba = true) noexcept
    {
        if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
        const double step = std::min(deltaSeconds, 120.0);
        steroidsRemaining_ = std::max(0.0, steroidsRemaining_ - step);
        jetpackRemaining_ = std::max(0.0, jetpackRemaining_ - step);
        if (updateScuba) UpdateScubaTime(step);
        nightVisionRemaining_ = std::max(0.0, nightVisionRemaining_ - step);
        bootsRemaining_ = std::max(0.0, bootsRemaining_ - step);
    }

    /**
     * @brief Updates scuba time using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateScubaTime(double deltaSeconds) noexcept
    {
        if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
        scubaRemaining_ = std::max(0.0, scubaRemaining_ -
            std::min(deltaSeconds, 180.0));
    }

    /**
     * @brief Handles reset air supply for this object.
     */
    void ResetAirSupply() noexcept
    {
        airTicksRemaining_ = StartingAirTicks;
        drowningDamageAccumulator_ = 0;
    }

    /**
     * @brief Updates air supply using the elapsed time.
     * @param protectedByScuba The protected by scuba value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UpdateAirSupply(bool protectedByScuba) noexcept
    {
        if (protectedByScuba) return false;
        if (airTicksRemaining_ > 0)
        {
            --airTicksRemaining_;
            return false;
        }

        drowningDamageAccumulator_ += 32;
        if (drowningDamageAccumulator_ < 256) return false;
        drowningDamageAccumulator_ = 0;
        return true;
    }

    /**
     * @brief Handles advance jetpack startup tic for this object.
     * @return The advance jetpack startup tic value.
     */
    std::uint8_t AdvanceJetpackStartupTic() noexcept
    {
        if (!HasJetpackActive())
        {
            ResetJetpackStartupTic();
            return 0;
        }
        if (jetpackStartupTic_ < 11) ++jetpackStartupTic_;
        return jetpackStartupTic_;
    }

    /**
     * @brief Handles reset jetpack startup tic for this object.
     */
    void ResetJetpackStartupTic() noexcept
    {
        jetpackStartupTic_ = 0;
    }

    /**
     * @brief Handles capture save data for this object.
     * @return The capture save data value.
     */
    SaveData CaptureSaveData() const noexcept
    {
        SaveData data;
        data.health = health_;
        data.armor = armor_;
        data.currentWeapon = currentWeapon_;
        data.ammunition = ammunition_;
        data.ownedWeapons = ownedWeapons_;
        data.inventory = inventory_;
        data.keycards = keycards_;
        data.lives = lives_;
        data.score = score_;
        data.steroidsRemaining = steroidsRemaining_;
        data.jetpackRemaining = jetpackRemaining_;
        data.scubaRemaining = scubaRemaining_;
        data.nightVisionRemaining = nightVisionRemaining_;
        data.bootsRemaining = bootsRemaining_;
        data.airTicksRemaining = airTicksRemaining_;
        data.drowningDamageAccumulator = drowningDamageAccumulator_;
        data.jetpackStartupTic = jetpackStartupTic_;
        data.fallDamageRandomSeed = fallDamageRandomSeed_;
        return data;
    }

    /**
     * @brief Handles restore save data for this object.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveData(const SaveData &data) noexcept
    {
        const std::size_t weaponIndex = static_cast<std::size_t>(data.currentWeapon);
        if (data.health < 0 || data.health > 100 || data.armor < 0 || data.armor > 100 ||
            weaponIndex >= data.ownedWeapons.size() || !data.ownedWeapons[weaponIndex] ||
            !std::isfinite(data.steroidsRemaining) || data.steroidsRemaining < 0.0 ||
            data.steroidsRemaining > 120.0 || !std::isfinite(data.jetpackRemaining) ||
            data.jetpackRemaining < 0.0 || data.jetpackRemaining > 120.0 ||
            data.airTicksRemaining < 0 || data.airTicksRemaining > StartingAirTicks ||
            data.drowningDamageAccumulator < 0 || data.drowningDamageAccumulator >= 256 ||
            data.jetpackStartupTic > 11 ||
            (data.jetpackStartupTic > 0 && data.jetpackRemaining <= 0.0) ||
            data.lives < 0 || data.lives > 99 || data.score < 0 || data.score > 999999999)
            return false;
        for (std::int32_t amount : data.ammunition)
            if (amount < 0 || amount > 999) return false;
        for (std::int32_t amount : data.inventory)
            if (amount < 0 || amount > 99) return false;

        health_ = data.health;
        armor_ = data.armor;
        currentWeapon_ = data.currentWeapon;
        ammunition_ = data.ammunition;
        ownedWeapons_ = data.ownedWeapons;
        inventory_ = data.inventory;
        keycards_ = data.keycards;
        lives_ = data.lives;
        score_ = data.score;
        steroidsRemaining_ = data.steroidsRemaining;
        jetpackRemaining_ = data.jetpackRemaining;
        scubaRemaining_ = data.scubaRemaining;
        nightVisionRemaining_ = data.nightVisionRemaining;
        bootsRemaining_ = data.bootsRemaining;
        airTicksRemaining_ = data.airTicksRemaining;
        drowningDamageAccumulator_ = data.drowningDamageAccumulator;
        jetpackStartupTic_ = data.jetpackStartupTic;
        fallDamageRandomSeed_ = data.fallDamageRandomSeed;
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Kick)] = true;
        return true;
    }

    /**
     * @brief Handles damage for this object.
     * @param amount The amount value used by this operation.
     * @param armorAbsorption The armor absorption value used by this operation.
     */
    void Damage(std::int32_t amount, double armorAbsorption = 0.5) noexcept
    {
        if (amount <= 0 || health_ <= 0 || !std::isfinite(armorAbsorption)) return;

        const double ratio = std::clamp(armorAbsorption, 0.0, 1.0);
        const std::int32_t requestedAbsorption = static_cast<std::int32_t>(
            std::floor(static_cast<double>(amount) * ratio));
        const std::int32_t absorbed = std::min(armor_, requestedAbsorption);
        armor_ -= absorbed;
        health_ = std::max(0, health_ - (amount - absorbed));
    }

private:
    /**
     * @brief Handles clamp for this object.
     * @param value Value to set or check.
     * @param minimum The minimum value used by this operation.
     * @param maximum The maximum value used by this operation.
     * @return The clamp value.
     */
    static std::int32_t Clamp(std::int32_t value, std::int32_t minimum,
                              std::int32_t maximum) noexcept
    {
        return value < minimum ? minimum : (value > maximum ? maximum : value);
    }

    std::int32_t health_ = 100;
    std::int32_t armor_ = 0;
    Duke3DWeapon currentWeapon_ = Duke3DWeapon::Pistol;
    AmmoArray ammunition_{};
    WeaponArray ownedWeapons_{};
    InventoryArray inventory_{};
    KeycardArray keycards_{};
    std::int32_t lives_ = 3;
    std::int32_t score_ = 0;
    double steroidsRemaining_ = 0.0;
    double jetpackRemaining_ = 0.0;
    double scubaRemaining_ = 0.0;
    double nightVisionRemaining_ = 0.0;
    double bootsRemaining_ = 0.0;
    std::int32_t airTicksRemaining_ = StartingAirTicks;
    std::int32_t drowningDamageAccumulator_ = 0;
    std::uint8_t jetpackStartupTic_ = 0;
    std::uint32_t fallDamageRandomSeed_ = 1;
};
