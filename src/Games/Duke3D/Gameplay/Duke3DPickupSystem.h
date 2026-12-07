#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Duke3DPlayerController;
enum class Duke3DWeapon : std::uint8_t;

enum class Duke3DPickupKind : std::uint8_t
{
    Health,
    Armor,
    Ammo,
    Weapon,
    Inventory,
    Keycard
};

struct Duke3DPickupDefinition
{
    std::int32_t tile = -1;
    Duke3DPickupKind kind = Duke3DPickupKind::Health;
    std::int32_t amount = 0;
    std::int32_t item = 0;
    bool keycardFromSpritePalette = false;
};

class Duke3DPickupSystem final
{
public:
    bool Initialize(const BuildGameImports &imports);
    void Shutdown() noexcept;
    bool RegisterDefinition(const Duke3DPickupDefinition &definition);
    bool RegisterWeaponPickup(std::int32_t tile, Duke3DWeapon weapon,
                              std::int32_t ammoAmount);
    void SetConWeaponPickupTiles(const std::vector<std::int32_t> &tiles);
    std::size_t FixedUpdate(Duke3DPlayerController &player, double deltaSeconds);
    std::size_t GetCollectedCount() const noexcept;
    void RestoreCollectedCount(std::size_t count) noexcept;

private:
    struct PickupAge
    {
        std::int32_t tile = -1;
        std::uint8_t ticks = 0;
    };

    bool IsPickupSprite(const BuildSprite *sprite) const noexcept;
    bool ApplyPickup(const Duke3DPickupDefinition &definition,
                     std::uint8_t spritePalette,
                     Duke3DPlayerController &player) const;
    void HideSprite(std::size_t index) noexcept;

    const BuildGameImports *imports_ = nullptr;
    std::unordered_map<std::int32_t, Duke3DPickupDefinition> definitions_;
    std::unordered_set<std::int32_t> explicitPickupTiles_;
    std::size_t collectedCount_ = 0;
    double pickupTicAccumulator_ = 0.0;
    std::unordered_set<std::int32_t> conWeaponPickupTiles_;
    std::unordered_map<std::size_t, PickupAge> pickupAges_;
};
