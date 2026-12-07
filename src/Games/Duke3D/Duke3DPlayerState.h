#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// Keep weapon and ammunition choices separate. Some weapons share ammunition,
// while others have their own supply.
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

enum class Duke3DInventoryItem : std::uint8_t
{
    Medkit,
    Steroids,
    Jetpack,
    ScubaGear,
    NightVision,
    ProtectiveBoots,
    HoloDuke,
    Count
};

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

enum class Duke3DKeycard : std::uint8_t
{
    Red,
    Blue,
    Yellow,
    Count
};

class Duke3DPlayerState final
{
public:
    static constexpr std::int32_t MaximumArmor = 100;
    static constexpr std::int32_t StartingAirTicks = 15 * 26;
    static constexpr std::int32_t MaximumInventoryTimerTicks = 32767;

    using AmmoArray = std::array<std::int32_t, static_cast<std::size_t>(Duke3DAmmo::Count)>;
    using WeaponArray = std::array<bool, static_cast<std::size_t>(Duke3DWeapon::Count)>;
    using InventoryArray = std::array<std::int32_t, static_cast<std::size_t>(Duke3DInventoryItem::Count)>;
    using KeycardArray = std::array<bool, static_cast<std::size_t>(Duke3DKeycard::Count)>;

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
        std::int32_t holoDukeAmount = 0;
        bool holoDukeOn = false;
    };

    Duke3DPlayerState() noexcept
    {
        ownedWeapons_.fill(false);
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Kick)] = true;
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Pistol)] = true;
        ammunition_.fill(0);
        ammunition_[static_cast<std::size_t>(Duke3DAmmo::Bullets)] = 48;
        inventory_.fill(0);
        maximumAmmunition_.fill(999);
        keycards_.fill(false);
    }

    std::int32_t GetHealth() const noexcept { return health_; }
    std::int32_t GetArmor() const noexcept { return armor_; }
    std::int32_t GetMaximumHealth() const noexcept { return maximumHealth_; }
    std::int32_t GetStartingArmor() const noexcept { return startingArmor_; }

    void SetMaximumHealth(std::int32_t amount) noexcept
    {
        maximumHealth_ = Clamp(amount, 1, 32767);
        health_ = std::min(health_, maximumHealth_);
    }

    void SetStartingArmor(std::int32_t amount) noexcept
    {
        startingArmor_ = Clamp(amount, 0, 32767);
    }
    Duke3DWeapon GetCurrentWeapon() const noexcept { return currentWeapon_; }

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

    std::int32_t GetAmmo(Duke3DAmmo type) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        return index < ammunition_.size() ? ammunition_[index] : 0;
    }

    std::int32_t GetMaximumAmmo(Duke3DAmmo type) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        return index < maximumAmmunition_.size() ? maximumAmmunition_[index] : 0;
    }

    void SetMaximumAmmo(Duke3DAmmo type, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        if (index >= maximumAmmunition_.size()) return;
        maximumAmmunition_[index] = Clamp(amount, 0, 999);
        ammunition_[index] = std::min(ammunition_[index], maximumAmmunition_[index]);
    }

    bool OwnsWeapon(Duke3DWeapon weapon) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(weapon);
        return index < ownedWeapons_.size() && ownedWeapons_[index];
    }

    std::int32_t GetInventoryCount(Duke3DInventoryItem item) const noexcept
    {
        if (item == Duke3DInventoryItem::HoloDuke) return holoDukeAmount_;
        const std::size_t index = static_cast<std::size_t>(item);
        return index < inventory_.size() ? inventory_[index] : 0;
    }

    bool HasInventoryItem(Duke3DInventoryItem item) const noexcept
    {
        return GetInventoryCount(item) > 0;
    }

    bool HasKeycard(Duke3DKeycard key) const noexcept
    {
        const std::size_t index = static_cast<std::size_t>(key);
        return index < keycards_.size() && keycards_[index];
    }

    void AddKeycard(Duke3DKeycard key) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(key);
        if (index < keycards_.size()) keycards_[index] = true;
    }

    std::int32_t GetLives() const noexcept { return lives_; }
    void SetLives(std::int32_t lives) noexcept { lives_ = Clamp(lives, 0, 99); }
    void PrepareRespawn() noexcept
    {
        health_ = maximumHealth_;
        armor_ = 0;
        steroidsRemaining_ = 0.0;
        jetpackRemaining_ = 0.0;
        scubaRemaining_ = 0.0;
        nightVisionRemaining_ = 0.0;
        bootsRemaining_ = 0.0;
        holoDukeOn_ = false;
        ResetAirSupply();
        ResetJetpackStartupTic();
    }

    void StartNewGame() noexcept
    {
        const std::int32_t maximumHealth = maximumHealth_;
        const std::int32_t startingArmor = startingArmor_;
        const AmmoArray maximumAmmunition = maximumAmmunition_;
        *this = Duke3DPlayerState{};
        maximumHealth_ = maximumHealth;
        startingArmor_ = startingArmor;
        maximumAmmunition_ = maximumAmmunition;
        health_ = maximumHealth_;
        armor_ = startingArmor_;
        for (std::size_t index = 0; index < ammunition_.size(); ++index)
            ammunition_[index] = std::min(ammunition_[index], maximumAmmunition_[index]);
    }
    bool UseLife() noexcept
    {
        if (lives_ <= 0) return false;
        --lives_;
        return true;
    }

    std::int32_t GetScore() const noexcept { return score_; }
    std::int32_t GetHoloDukeAmount() const noexcept { return holoDukeAmount_; }
    void SetHoloDukeAmount(std::int32_t amount) noexcept
    {
        holoDukeAmount_ = std::clamp(amount, 0, 32767);
        if (holoDukeAmount_ == 0) holoDukeOn_ = false;
    }
    bool IsHoloDukeOn() const noexcept { return holoDukeOn_; }
    bool SetHoloDukeOn(bool enabled) noexcept
    {
        if (enabled && holoDukeAmount_ <= 0) return false;
        holoDukeOn_ = enabled;
        return true;
    }
    bool AdvanceHoloDukeTic() noexcept
    {
        if (!holoDukeOn_) return false;
        if (holoDukeAmount_ > 0) --holoDukeAmount_;
        if (holoDukeAmount_ <= 0)
        {
            holoDukeAmount_ = 0;
            holoDukeOn_ = false;
            return true;
        }
        return false;
    }
    void AddScore(std::int32_t amount) noexcept
    {
        if (amount > 0)
            score_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                999999999, static_cast<std::int64_t>(score_) + amount));
    }

    double GetSteroidsRemaining() const noexcept { return steroidsRemaining_; }
    double GetJetpackRemaining() const noexcept { return jetpackRemaining_; }
    double GetScubaRemaining() const noexcept { return scubaRemaining_; }
    double GetNightVisionRemaining() const noexcept { return nightVisionRemaining_; }
    double GetBootsRemaining() const noexcept { return bootsRemaining_; }

    void SetSteroidsRemaining(double seconds) noexcept
    {
        if (std::isfinite(seconds)) steroidsRemaining_ = std::clamp(seconds, 0.0, 120.0);
    }
    void SetJetpackRemaining(double seconds) noexcept
    {
        if (std::isfinite(seconds)) jetpackRemaining_ = std::clamp(seconds, 0.0, 120.0);
    }
    void SetScubaRemaining(double seconds) noexcept
    {
        if (std::isfinite(seconds))
            scubaRemaining_ = std::clamp(seconds, 0.0,
                static_cast<double>(MaximumInventoryTimerTicks) / 26.0);
    }
    void SetNightVisionRemaining(double seconds) noexcept
    {
        if (std::isfinite(seconds)) nightVisionRemaining_ = std::clamp(seconds, 0.0, 180.0);
    }
    void SetBootsRemaining(double seconds) noexcept
    {
        if (std::isfinite(seconds)) bootsRemaining_ = std::clamp(seconds, 0.0, 180.0);
    }
    std::int32_t GetAirTicksRemaining() const noexcept { return airTicksRemaining_; }
    std::int32_t GetDrowningDamageAccumulator() const noexcept
    {
        return drowningDamageAccumulator_;
    }
    std::uint8_t GetJetpackStartupTic() const noexcept { return jetpackStartupTic_; }
    std::uint32_t GetFallDamageRandomSeed() const noexcept { return fallDamageRandomSeed_; }
    std::uint32_t NextFallDamageRandom() noexcept
    {
        fallDamageRandomSeed_ = fallDamageRandomSeed_ * 1664525u + 221297u;
        return fallDamageRandomSeed_ >> 16;
    }
    bool HasSteroidsActive() const noexcept { return steroidsRemaining_ > 0.0; }
    bool HasJetpackActive() const noexcept { return jetpackRemaining_ > 0.0; }
    bool HasScubaActive() const noexcept { return scubaRemaining_ > 0.0; }
    bool HasNightVisionActive() const noexcept { return nightVisionRemaining_ > 0.0; }
    bool HasProtectiveBootsActive() const noexcept { return bootsRemaining_ > 0.0; }

    double GetMovementSpeedMultiplier() const noexcept
    {
        return HasSteroidsActive() ? 1.5 : 1.0;
    }

    void SetArmor(std::int32_t amount) noexcept
    {
        armor_ = Clamp(amount, 0, maximumHealth_);
    }

    void AddArmor(std::int32_t amount) noexcept
    {
        if (amount > 0)
            armor_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                maximumHealth_, static_cast<std::int64_t>(armor_) + amount));
    }

    void AddHealth(std::int32_t amount) noexcept
    {
        if (amount > 0 && health_ > 0)
            health_ = static_cast<std::int32_t>(std::min<std::int64_t>(
                maximumHealth_, static_cast<std::int64_t>(health_) + amount));
    }

    void AddAmmo(Duke3DAmmo type, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        if (amount <= 0 || index >= ammunition_.size()) return;
        ammunition_[index] = static_cast<std::int32_t>(std::min<std::int64_t>(
            maximumAmmunition_[index],
            static_cast<std::int64_t>(ammunition_[index]) + amount));
    }

    bool SpendAmmo(Duke3DAmmo type, std::int32_t amount) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(type);
        if (amount <= 0 || index >= ammunition_.size() || ammunition_[index] < amount)
            return false;

        ammunition_[index] -= amount;
        return true;
    }

    void UnlockWeapon(Duke3DWeapon weapon) noexcept
    {
        const std::size_t index = static_cast<std::size_t>(weapon);
        if (index < ownedWeapons_.size())
        {
            ownedWeapons_[index] = true;
            if (weapon == Duke3DWeapon::Shrinker)
                ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Expander)] = true;
        }
    }

    bool SelectWeapon(Duke3DWeapon weapon) noexcept
    {
        if (!OwnsWeapon(weapon)) return false;
        currentWeapon_ = weapon;
        return true;
    }

    void AddInventory(Duke3DInventoryItem item, std::int32_t amount) noexcept
    {
        if (item == Duke3DInventoryItem::HoloDuke)
        {
            if (amount <= 0) return;
            SetHoloDukeAmount(static_cast<std::int32_t>(std::min<std::int64_t>(
                32767, static_cast<std::int64_t>(holoDukeAmount_) + amount)));
            return;
        }
        const std::size_t index = static_cast<std::size_t>(item);
        if (index >= inventory_.size()) return;

        if (item == Duke3DInventoryItem::Medkit)
        {
            inventory_[index] = Clamp(amount, 0, maximumHealth_);
            return;
        }

        if (amount <= 0) return;
        inventory_[index] = static_cast<std::int32_t>(std::min<std::int64_t>(
            99, static_cast<std::int64_t>(inventory_[index]) + amount));
    }

    bool UseInventoryItem(Duke3DInventoryItem item) noexcept
    {
        if (health_ <= 0) return false;
        if (item == Duke3DInventoryItem::HoloDuke)
        {
            if (holoDukeAmount_ <= 0) return false;
            holoDukeOn_ = !holoDukeOn_;
            return true;
        }

        const std::size_t index = static_cast<std::size_t>(item);
        if (index >= inventory_.size() || inventory_[index] <= 0)
            return false;

        switch (item)
        {
        case Duke3DInventoryItem::Medkit:
        {
            if (health_ >= maximumHealth_) return false;
            const std::int32_t restored = std::min({
                25, inventory_[index], maximumHealth_ - health_
            });
            if (restored <= 0) return false;
            health_ += restored;
            inventory_[index] -= restored;
            return true;
        }
        case Duke3DInventoryItem::Steroids:
            steroidsRemaining_ = std::min(120.0, steroidsRemaining_ + 15.0);
            break;
        case Duke3DInventoryItem::Jetpack:
            jetpackRemaining_ = std::min(120.0, jetpackRemaining_ + 15.0);
            break;
        case Duke3DInventoryItem::ScubaGear:
            scubaRemaining_ = std::min(
                static_cast<double>(MaximumInventoryTimerTicks) / 26.0,
                scubaRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::NightVision:
            nightVisionRemaining_ = std::min(180.0, nightVisionRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::ProtectiveBoots:
            bootsRemaining_ = std::min(180.0, bootsRemaining_ + 30.0);
            break;
        case Duke3DInventoryItem::HoloDuke:
        case Duke3DInventoryItem::Count:
        default:
            return false;
        }

        --inventory_[index];
        return true;
    }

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

    void UpdateScubaTime(double deltaSeconds) noexcept
    {
        if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
        scubaRemaining_ = std::max(0.0, scubaRemaining_ -
            std::min(deltaSeconds, 180.0));
    }

    void ResetAirSupply() noexcept
    {
        airTicksRemaining_ = StartingAirTicks;
        drowningDamageAccumulator_ = 0;
    }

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

    void ResetJetpackStartupTic() noexcept
    {
        jetpackStartupTic_ = 0;
    }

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
        data.holoDukeAmount = holoDukeAmount_;
        data.holoDukeOn = holoDukeOn_;
        return data;
    }

    bool RestoreSaveData(const SaveData &data) noexcept
    {
        const std::size_t weaponIndex = static_cast<std::size_t>(data.currentWeapon);
        if (data.health < 0 || data.health > maximumHealth_ ||
            data.armor < 0 || data.armor > maximumHealth_ ||
            weaponIndex >= data.ownedWeapons.size() || !data.ownedWeapons[weaponIndex] ||
            !std::isfinite(data.steroidsRemaining) || data.steroidsRemaining < 0.0 ||
            data.steroidsRemaining > 120.0 || !std::isfinite(data.jetpackRemaining) ||
            data.jetpackRemaining < 0.0 || data.jetpackRemaining > 120.0 ||
            data.airTicksRemaining < 0 || data.airTicksRemaining > StartingAirTicks ||
            data.drowningDamageAccumulator < 0 || data.drowningDamageAccumulator >= 256 ||
            data.jetpackStartupTic > 11 || data.holoDukeAmount < 0 ||
            (data.holoDukeOn && data.holoDukeAmount <= 0) ||
            (data.jetpackStartupTic > 0 && data.jetpackRemaining <= 0.0) ||
            data.lives < 0 || data.lives > 99 || data.score < 0 || data.score > 999999999)
            return false;
        for (std::int32_t amount : data.ammunition)
            if (amount < 0 || amount > 999) return false;
        for (std::size_t index = 0; index < data.inventory.size(); ++index)
        {
            const std::int32_t maximum = index ==
                static_cast<std::size_t>(Duke3DInventoryItem::Medkit)
                    ? maximumHealth_ : 99;
            if (data.inventory[index] < 0 || data.inventory[index] > maximum)
                return false;
        }

        health_ = data.health;
        armor_ = data.armor;
        currentWeapon_ = data.currentWeapon;
        ammunition_ = data.ammunition;
        for (std::size_t index = 0; index < ammunition_.size(); ++index)
            ammunition_[index] = std::min(ammunition_[index], maximumAmmunition_[index]);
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
        holoDukeAmount_ = data.holoDukeAmount;
        holoDukeOn_ = data.holoDukeOn;
        ownedWeapons_[static_cast<std::size_t>(Duke3DWeapon::Kick)] = true;
        return true;
    }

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
    static std::int32_t Clamp(std::int32_t value, std::int32_t minimum,
                              std::int32_t maximum) noexcept
    {
        return value < minimum ? minimum : (value > maximum ? maximum : value);
    }

    std::int32_t health_ = 100;
    std::int32_t armor_ = 0;
    std::int32_t maximumHealth_ = 100;
    std::int32_t startingArmor_ = 0;
    Duke3DWeapon currentWeapon_ = Duke3DWeapon::Pistol;
    AmmoArray ammunition_{};
    AmmoArray maximumAmmunition_{};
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
    std::int32_t holoDukeAmount_ = 0;
    bool holoDukeOn_ = false;
};
