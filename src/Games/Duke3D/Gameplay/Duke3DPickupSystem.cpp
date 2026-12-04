/**
 * @file Duke3DPickupSystem.cpp
 * @brief Handles items that the player can collect from the world.
 */
#include "Duke3DPickupSystem.h"

#include "Duke3DDataFile.h"
#include "Duke3DPlayerController.h"
#include "../Duke3DPlayerState.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr double PickupRange = 160.0;
constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;

/**
 * @brief Handles parse ammo name for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param ammo The ammo value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseAmmoName(const std::string &name, Duke3DAmmo &ammo)
{
    if (name == "bullets") ammo = Duke3DAmmo::Bullets;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "shells") ammo = Duke3DAmmo::Shells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "rockets") ammo = Duke3DAmmo::Rockets;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "pipebombs") ammo = Duke3DAmmo::PipeBombs;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "shrinker") ammo = Duke3DAmmo::ShrinkerCells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "devastator") ammo = Duke3DAmmo::DevastatorRounds;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "tripmines") ammo = Duke3DAmmo::TripMines;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "freezer") ammo = Duke3DAmmo::FreezerCells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "expander") ammo = Duke3DAmmo::ExpanderCells;
    else return false;
    return true;
}

/**
 * @brief Handles parse inventory name for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param item Inventory item or world object to use.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseInventoryName(const std::string &name, Duke3DInventoryItem &item)
{
    if (name == "medkit") item = Duke3DInventoryItem::Medkit;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "steroids") item = Duke3DInventoryItem::Steroids;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "jetpack") item = Duke3DInventoryItem::Jetpack;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "scuba") item = Duke3DInventoryItem::ScubaGear;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "nightvision") item = Duke3DInventoryItem::NightVision;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "boots") item = Duke3DInventoryItem::ProtectiveBoots;
    else return false;
    return true;
}

/**
 * @brief Handles parse keycard name for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param key The key value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseKeycardName(const std::string &name, Duke3DKeycard &key)
{
    if (name == "red") key = Duke3DKeycard::Red;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "blue") key = Duke3DKeycard::Blue;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "yellow") key = Duke3DKeycard::Yellow;
    else return false;
    return true;
}

/**
 * @brief Handles parse weapon name for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param weapon The weapon value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseWeaponName(const std::string &name, Duke3DWeapon &weapon)
{
    if (name == "kick") weapon = Duke3DWeapon::Kick;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "pistol") weapon = Duke3DWeapon::Pistol;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "shotgun") weapon = Duke3DWeapon::Shotgun;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "chaingun") weapon = Duke3DWeapon::Chaingun;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "rpg") weapon = Duke3DWeapon::RPG;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "pipebomb") weapon = Duke3DWeapon::PipeBomb;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "shrinker") weapon = Duke3DWeapon::Shrinker;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "devastator") weapon = Duke3DWeapon::Devastator;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "tripmine") weapon = Duke3DWeapon::TripMine;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "freezer") weapon = Duke3DWeapon::FreezeRay;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "expander") weapon = Duke3DWeapon::Expander;
    else return false;
    return true;
}
}

bool Duke3DPickupSystem::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.geometry || !imports.sprites) return false;

    imports_ = &imports;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    definitions_.clear();
    collectedCount_ = 0;

    // These are the standard Duke3D tile numbers. The optional text file
    // below can replace any of these rules or add map-specific pickups.
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 100, Duke3DPickupKind::Health, 50, 0 }); // Atomic health
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 51, Duke3DPickupKind::Health, 10, 0 }); // Cola
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 52, Duke3DPickupKind::Health, 30, 0 }); // Six-pack
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 53, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Medkit) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 54, Duke3DPickupKind::Armor, 50, 0 }); // Shield

    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 37, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::FreezerCells) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 40, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::Shells) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 41, Duke3DPickupKind::Ammo, 20,
                         static_cast<std::int32_t>(Duke3DAmmo::Bullets) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 42, Duke3DPickupKind::Ammo, 25,
                         static_cast<std::int32_t>(Duke3DAmmo::DevastatorRounds) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 44, Duke3DPickupKind::Ammo, 50,
                         static_cast<std::int32_t>(Duke3DAmmo::Rockets) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 45, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::ExpanderCells) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 46, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::ShrinkerCells) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 47, Duke3DPickupKind::Ammo, 30,
                         static_cast<std::int32_t>(Duke3DAmmo::PipeBombs) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 49, Duke3DPickupKind::Ammo, 25,
                         static_cast<std::int32_t>(Duke3DAmmo::Shells) });

    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 21, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::Pistol) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 28, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::Shotgun) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 22, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::Chaingun) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 23, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::RPG) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 26, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::PipeBomb) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 25, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::Shrinker) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 29, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::Devastator) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 27, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::TripMine) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 24, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::FreezeRay) });

    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 55, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Steroids) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 57, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Jetpack) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 56, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::ScubaGear) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 59, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::NightVision) });
    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 61, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::ProtectiveBoots) });

    /**
     * @brief Handles register definition for this part of Duke3D.
     * @return The register definition value.
     */
    RegisterDefinition({ 60, Duke3DPickupKind::Keycard, 1, -1, true });

    std::string definitionText;
    if (!Duke3DReadTextFile(imports, "DUKE3D.PICKUPS", definitionText))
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
        Duke3DPickupDefinition definition;
        std::string kind;
        if (!(row >> definition.tile >> kind)) continue;

        if (kind == "health" || kind == "armor")
        {
            definition.kind = kind == "health"
                ? Duke3DPickupKind::Health : Duke3DPickupKind::Armor;
            if (!(row >> definition.amount)) definition.amount = 0;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param kind The kind value used by this operation.
         * @return The if value.
         */
        } else if (kind == "ammo")
        {
            std::string ammoName;
            Duke3DAmmo ammo;
            if (!(row >> ammoName >> definition.amount) || !ParseAmmoName(ammoName, ammo))
            {
                std::cerr << "Duke3D: invalid pickup definition at line "
                          << lineNumber << '\n';
                continue;
            }
            definition.kind = Duke3DPickupKind::Ammo;
            definition.item = static_cast<std::int32_t>(ammo);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param kind The kind value used by this operation.
         * @return The if value.
         */
        } else if (kind == "weapon")
        {
            std::string weaponName;
            Duke3DWeapon weapon;
            if (!(row >> weaponName) || !ParseWeaponName(weaponName, weapon))
            {
                std::cerr << "Duke3D: invalid pickup definition at line "
                          << lineNumber << '\n';
                continue;
            }
            definition.kind = Duke3DPickupKind::Weapon;
            definition.item = static_cast<std::int32_t>(weapon);
            definition.amount = 1;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param kind The kind value used by this operation.
         * @return The if value.
         */
        } else if (kind == "inventory")
        {
            std::string itemName;
            Duke3DInventoryItem item;
            if (!(row >> itemName >> definition.amount) ||
                /**
                 * @brief Handles parse inventory name for this part of Duke3D.
                 * @param itemName The item name value used by this operation.
                 * @param item Inventory item or world object to use.
                 * @return The parse inventory name value.
                 */
                !ParseInventoryName(itemName, item))
            {
                std::cerr << "Duke3D: invalid inventory pickup definition at line "
                          << lineNumber << '\n';
                continue;
            }
            definition.kind = Duke3DPickupKind::Inventory;
            definition.item = static_cast<std::int32_t>(item);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param kind The kind value used by this operation.
         * @return The if value.
         */
        } else if (kind == "key")
        {
            std::string keyName;
            Duke3DKeycard key;
            if (!(row >> keyName) || !ParseKeycardName(keyName, key))
            {
                std::cerr << "Duke3D: invalid key pickup at line " << lineNumber << '\n';
                continue;
            }
            definition.kind = Duke3DPickupKind::Keycard;
            definition.item = static_cast<std::int32_t>(key);
            definition.amount = 1;
        } else
        {
            std::cerr << "Duke3D: unknown pickup type at line "
                      << lineNumber << '\n';
            continue;
        }

        if (!RegisterDefinition(definition))
            std::cerr << "Duke3D: ignored invalid pickup definition at line "
                      << lineNumber << '\n';
    }

    return true;
}

void Duke3DPickupSystem::Shutdown() noexcept
{
    imports_ = nullptr;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    definitions_.clear();
    collectedCount_ = 0;
}

bool Duke3DPickupSystem::RegisterDefinition(const Duke3DPickupDefinition &definition)
{
    if (definition.tile < 0) return false;
    if ((definition.kind == Duke3DPickupKind::Health ||
         definition.kind == Duke3DPickupKind::Armor ||
         definition.kind == Duke3DPickupKind::Ammo) && definition.amount <= 0)
        return false;
    if (definition.kind == Duke3DPickupKind::Ammo &&
        (definition.item < 0 || definition.item >= static_cast<std::int32_t>(Duke3DAmmo::Count)))
        return false;
    if (definition.kind == Duke3DPickupKind::Weapon &&
        (definition.item < 0 || definition.item >= static_cast<std::int32_t>(Duke3DWeapon::Count)))
        return false;
    if (definition.kind == Duke3DPickupKind::Inventory &&
        (definition.amount <= 0 || definition.item < 0 ||
         definition.item >= static_cast<std::int32_t>(Duke3DInventoryItem::Count)))
        return false;
    if (definition.keycardFromSpritePalette &&
        definition.kind != Duke3DPickupKind::Keycard)
        return false;
    if (definition.kind == Duke3DPickupKind::Keycard &&
        (definition.keycardFromSpritePalette
            ? definition.item != -1
            : (definition.item < 0 ||
               definition.item >= static_cast<std::int32_t>(Duke3DKeycard::Count))))
        return false;

    definitions_[definition.tile] = definition;
    return true;
}

std::size_t Duke3DPickupSystem::FixedUpdate(Duke3DPlayerController &player)
{
    if (!imports_ || !imports_->world || !imports_->sprites) return 0;

    const BuildCamera &camera = imports_->world->camera;
    const double rangeSquared = PickupRange * PickupRange;
    std::size_t collectedThisTick = 0;

    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
    {
        BuildSprite *sprite = imports_->sprites->Get(index);
        if (!sprite || sprite->texture < 0 || sprite->sector != camera.sector ||
            (sprite->flags & HiddenSpriteFlag) != 0)
            continue;

        const auto found = definitions_.find(sprite->texture);
        if (found == definitions_.end()) continue;

        const BuildVector3 pickupPosition{
            sprite->position.x,
            sprite->position.y,
            sprite->position.z - 38.0 * 256.0
        };
        const double dx = pickupPosition.x - camera.position.x;
        const double dy = pickupPosition.y - camera.position.y;
        const double dz = pickupPosition.z - camera.position.z;
        if (dx * dx + dy * dy + dz * dz > rangeSquared) continue;
        if (!imports_->geometry->CanSee(
                camera.position, camera.sector, pickupPosition, sprite->sector))
            continue;

        if (!ApplyPickup(found->second, sprite->palette, player)) continue;
        /**
         * @brief Handles hide sprite for this part of Duke3D.
         * @param index Index of the requested item.
         * @return The hide sprite value.
         */
        HideSprite(index);
        ++collectedCount_;
        ++collectedThisTick;
    }

    return collectedThisTick;
}

std::size_t Duke3DPickupSystem::GetCollectedCount() const noexcept
{
    return collectedCount_;
}

void Duke3DPickupSystem::RestoreCollectedCount(std::size_t count) noexcept
{
    collectedCount_ = count;
}

bool Duke3DPickupSystem::ApplyPickup(const Duke3DPickupDefinition &definition,
                                    std::uint8_t spritePalette,
                                    Duke3DPlayerController &player) const
{
    Duke3DPlayerState &state = player.GetMutableState();
    switch (definition.kind)
    {
    case Duke3DPickupKind::Health:
    {
        const std::int32_t before = state.GetHealth();
        /**
         * @brief Handles add health for this part of Duke3D.
         * @param amount Amount of damage or health to apply.
         * @return The add health value.
         */
        state.AddHealth(definition.amount);
        return state.GetHealth() > before;
    }
    case Duke3DPickupKind::Armor:
    {
        const std::int32_t before = state.GetArmor();
        /**
         * @brief Handles add armor for this part of Duke3D.
         * @param amount Amount of damage or health to apply.
         * @return The add armor value.
         */
        state.AddArmor(definition.amount);
        return state.GetArmor() > before;
    }
    case Duke3DPickupKind::Ammo:
    {
        const Duke3DAmmo type = static_cast<Duke3DAmmo>(definition.item);
        const std::int32_t before = state.GetAmmo(type);
        /**
         * @brief Handles add ammo for this part of Duke3D.
         * @param type Damage or event type to apply.
         * @param amount Amount of damage or health to apply.
         * @return The add ammo value.
         */
        state.AddAmmo(type, definition.amount);
        return state.GetAmmo(type) > before;
    }
    case Duke3DPickupKind::Weapon:
    {
        const Duke3DWeapon weapon = static_cast<Duke3DWeapon>(definition.item);
        const bool alreadyOwned = state.OwnsWeapon(weapon);
        /**
         * @brief Handles unlock weapon for this part of Duke3D.
         * @param weapon The weapon value used by this operation.
         * @return The unlock weapon value.
         */
        state.UnlockWeapon(weapon);
        return !alreadyOwned;
    }
    case Duke3DPickupKind::Inventory:
    {
        const Duke3DInventoryItem item = static_cast<Duke3DInventoryItem>(definition.item);
        const std::int32_t before = state.GetInventoryCount(item);
        /**
         * @brief Handles add inventory for this part of Duke3D.
         * @param item Inventory item or world object to use.
         * @param amount Amount of damage or health to apply.
         * @return The add inventory value.
         */
        state.AddInventory(item, definition.amount);
        return state.GetInventoryCount(item) > before;
    }
    case Duke3DPickupKind::Keycard:
    {
        Duke3DKeycard key = Duke3DKeycard::Count;
        if (definition.keycardFromSpritePalette)
        {
            // Duke3D uses palette 0 for red, 21 for blue and 23 for yellow.
            if (spritePalette == 0) key = Duke3DKeycard::Red;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param spritePalette The sprite palette value used by this operation.
             * @return The if value.
             */
            else if (spritePalette == 21) key = Duke3DKeycard::Blue;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param spritePalette The sprite palette value used by this operation.
             * @return The if value.
             */
            else if (spritePalette == 23) key = Duke3DKeycard::Yellow;
        } else
            key = static_cast<Duke3DKeycard>(definition.item);

        if (key == Duke3DKeycard::Count) return false;
        const bool alreadyOwned = state.HasKeycard(key);
        /**
         * @brief Handles add keycard for this part of Duke3D.
         * @param key The key value used by this operation.
         * @return The add keycard value.
         */
        state.AddKeycard(key);
        return !alreadyOwned;
    }
    }
    return false;
}

void Duke3DPickupSystem::HideSprite(std::size_t index) noexcept
{
    BuildSprite *sprite = imports_->sprites->Get(index);
    if (!sprite) return;

    // Do not erase the sprite: actor and interaction systems keep stable indexes.
    sprite->texture = -1;
    sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
}
