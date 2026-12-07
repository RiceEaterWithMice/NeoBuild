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
#include <limits>
#include <sstream>
#include <string>

namespace
{
constexpr double PickupRange = 844.0;
constexpr double PickupTicSeconds = 1.0 / 26.0;
constexpr std::uint8_t PickupActivationTics = 6;
constexpr double LDistanceMajorScale = 125.0 / 128.0;
constexpr double LDistanceMinorScale = 53.0 / 128.0;
constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;

bool ParseAmmoName(const std::string &name, Duke3DAmmo &ammo)
{
    if (name == "bullets") ammo = Duke3DAmmo::Bullets;
    else if (name == "shells") ammo = Duke3DAmmo::Shells;
    else if (name == "rockets") ammo = Duke3DAmmo::Rockets;
    else if (name == "pipebombs") ammo = Duke3DAmmo::PipeBombs;
    else if (name == "shrinker") ammo = Duke3DAmmo::ShrinkerCells;
    else if (name == "devastator") ammo = Duke3DAmmo::DevastatorRounds;
    else if (name == "tripmines") ammo = Duke3DAmmo::TripMines;
    else if (name == "freezer") ammo = Duke3DAmmo::FreezerCells;
    else if (name == "expander") ammo = Duke3DAmmo::ExpanderCells;
    else return false;
    return true;
}

bool ParseInventoryName(const std::string &name, Duke3DInventoryItem &item)
{
    if (name == "medkit") item = Duke3DInventoryItem::Medkit;
    else if (name == "steroids") item = Duke3DInventoryItem::Steroids;
    else if (name == "jetpack") item = Duke3DInventoryItem::Jetpack;
    else if (name == "scuba") item = Duke3DInventoryItem::ScubaGear;
    else if (name == "nightvision") item = Duke3DInventoryItem::NightVision;
    else if (name == "boots") item = Duke3DInventoryItem::ProtectiveBoots;
    else return false;
    return true;
}

bool ParseKeycardName(const std::string &name, Duke3DKeycard &key)
{
    if (name == "red") key = Duke3DKeycard::Red;
    else if (name == "blue") key = Duke3DKeycard::Blue;
    else if (name == "yellow") key = Duke3DKeycard::Yellow;
    else return false;
    return true;
}

bool ParseWeaponName(const std::string &name, Duke3DWeapon &weapon)
{
    if (name == "kick") weapon = Duke3DWeapon::Kick;
    else if (name == "pistol") weapon = Duke3DWeapon::Pistol;
    else if (name == "shotgun") weapon = Duke3DWeapon::Shotgun;
    else if (name == "chaingun") weapon = Duke3DWeapon::Chaingun;
    else if (name == "rpg") weapon = Duke3DWeapon::RPG;
    else if (name == "pipebomb") weapon = Duke3DWeapon::PipeBomb;
    else if (name == "shrinker") weapon = Duke3DWeapon::Shrinker;
    else if (name == "devastator") weapon = Duke3DWeapon::Devastator;
    else if (name == "tripmine") weapon = Duke3DWeapon::TripMine;
    else if (name == "freezer") weapon = Duke3DWeapon::FreezeRay;
    else if (name == "expander") weapon = Duke3DWeapon::Expander;
    else return false;
    return true;
}
}

bool Duke3DPickupSystem::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.geometry || !imports.sprites) return false;

    imports_ = &imports;
    definitions_.clear();
    explicitPickupTiles_.clear();
    collectedCount_ = 0;
    pickupTicAccumulator_ = 0.0;
    conWeaponPickupTiles_.clear();
    pickupAges_.clear();

    // These are the standard Duke3D tile numbers. The optional text file
    // below can replace any of these rules or add map-specific pickups.
    RegisterDefinition({ 100, Duke3DPickupKind::Health, 50, 0 }); // Atomic health
    RegisterDefinition({ 51, Duke3DPickupKind::Health, 10, 0 }); // Cola
    RegisterDefinition({ 52, Duke3DPickupKind::Health, 30, 0 }); // Six-pack
    RegisterDefinition({ 53, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Medkit) });
    RegisterDefinition({ 54, Duke3DPickupKind::Armor, 50, 0 }); // Shield

    RegisterDefinition({ 37, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::FreezerCells) });
    RegisterDefinition({ 40, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::Shells) });
    RegisterDefinition({ 41, Duke3DPickupKind::Ammo, 20,
                         static_cast<std::int32_t>(Duke3DAmmo::Bullets) });
    RegisterDefinition({ 42, Duke3DPickupKind::Ammo, 25,
                         static_cast<std::int32_t>(Duke3DAmmo::DevastatorRounds) });
    RegisterDefinition({ 44, Duke3DPickupKind::Ammo, 50,
                         static_cast<std::int32_t>(Duke3DAmmo::Rockets) });
    RegisterDefinition({ 45, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::ExpanderCells) });
    RegisterDefinition({ 46, Duke3DPickupKind::Ammo, 10,
                         static_cast<std::int32_t>(Duke3DAmmo::ShrinkerCells) });
    RegisterDefinition({ 47, Duke3DPickupKind::Ammo, 30,
                         static_cast<std::int32_t>(Duke3DAmmo::PipeBombs) });
    RegisterDefinition({ 49, Duke3DPickupKind::Ammo, 25,
                         static_cast<std::int32_t>(Duke3DAmmo::Shells) });

    RegisterDefinition({ 21, Duke3DPickupKind::Weapon, 48,
                         static_cast<std::int32_t>(Duke3DWeapon::Pistol) });
    RegisterDefinition({ 28, Duke3DPickupKind::Weapon, 10,
                         static_cast<std::int32_t>(Duke3DWeapon::Shotgun) });
    RegisterDefinition({ 22, Duke3DPickupKind::Weapon, 50,
                         static_cast<std::int32_t>(Duke3DWeapon::Chaingun) });
    RegisterDefinition({ 23, Duke3DPickupKind::Weapon, 5,
                         static_cast<std::int32_t>(Duke3DWeapon::RPG) });
    RegisterDefinition({ 26, Duke3DPickupKind::Weapon, 5,
                         static_cast<std::int32_t>(Duke3DWeapon::PipeBomb) });
    RegisterDefinition({ 25, Duke3DPickupKind::Weapon, 10,
                         static_cast<std::int32_t>(Duke3DWeapon::Shrinker) });
    RegisterDefinition({ 29, Duke3DPickupKind::Weapon, 15,
                         static_cast<std::int32_t>(Duke3DWeapon::Devastator) });
    RegisterDefinition({ 27, Duke3DPickupKind::Weapon, 1,
                         static_cast<std::int32_t>(Duke3DWeapon::TripMine) });
    RegisterDefinition({ 24, Duke3DPickupKind::Weapon, 25,
                         static_cast<std::int32_t>(Duke3DWeapon::FreezeRay) });

    RegisterDefinition({ 55, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Steroids) });
    RegisterDefinition({ 57, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::Jetpack) });
    RegisterDefinition({ 56, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::ScubaGear) });
    RegisterDefinition({ 59, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::NightVision) });
    RegisterDefinition({ 61, Duke3DPickupKind::Inventory, 1,
                         static_cast<std::int32_t>(Duke3DInventoryItem::ProtectiveBoots) });

    RegisterDefinition({ 60, Duke3DPickupKind::Keycard, 1, -1, true });

    // The built-in rules are defaults. Only entries read from DUKE3D.PICKUPS
    // or registered afterward count as explicit overrides.
    explicitPickupTiles_.clear();

    std::string definitionText;
    if (!Duke3DReadTextFile(imports, "DUKE3D.PICKUPS", definitionText))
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
        Duke3DPickupDefinition definition;
        std::string kind;
        if (!(row >> definition.tile >> kind)) continue;

        if (kind == "health" || kind == "armor")
        {
            definition.kind = kind == "health"
                ? Duke3DPickupKind::Health : Duke3DPickupKind::Armor;
            if (!(row >> definition.amount)) definition.amount = 0;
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
        } else if (kind == "inventory")
        {
            std::string itemName;
            Duke3DInventoryItem item;
            if (!(row >> itemName >> definition.amount) ||
                !ParseInventoryName(itemName, item))
            {
                std::cerr << "Duke3D: invalid inventory pickup definition at line "
                          << lineNumber << '\n';
                continue;
            }
            definition.kind = Duke3DPickupKind::Inventory;
            definition.item = static_cast<std::int32_t>(item);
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
    definitions_.clear();
    explicitPickupTiles_.clear();
    collectedCount_ = 0;
    pickupTicAccumulator_ = 0.0;
    conWeaponPickupTiles_.clear();
    pickupAges_.clear();
}

bool Duke3DPickupSystem::RegisterDefinition(const Duke3DPickupDefinition &definition)
{
    if (definition.tile < 0 ||
        definition.tile > std::numeric_limits<std::int16_t>::max())
        return false;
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
    explicitPickupTiles_.insert(definition.tile);
    conWeaponPickupTiles_.erase(definition.tile);
    return true;
}

bool Duke3DPickupSystem::RegisterWeaponPickup(std::int32_t tile,
                                               Duke3DWeapon weapon,
                                               std::int32_t ammoAmount)
{
    if (tile < 0 || tile > std::numeric_limits<std::int16_t>::max())
        return false;

    // Keep a map-specific DUKE3D.PICKUPS rule ahead of a default CON alias.
    if (definitions_.find(tile) != definitions_.end())
        return true;

    return RegisterDefinition({ tile, Duke3DPickupKind::Weapon, ammoAmount,
                                static_cast<std::int32_t>(weapon) });
}

void Duke3DPickupSystem::SetConWeaponPickupTiles(
    const std::vector<std::int32_t> &tiles)
{
    conWeaponPickupTiles_.clear();
    for (const std::int32_t tile : tiles)
    {
        if (tile >= 0 && tile <= std::numeric_limits<std::int16_t>::max() &&
            explicitPickupTiles_.find(tile) == explicitPickupTiles_.end())
            conWeaponPickupTiles_.insert(tile);
    }
    pickupAges_.clear();
}

bool Duke3DPickupSystem::IsPickupSprite(const BuildSprite *sprite) const noexcept
{
    if (!sprite || sprite->status != 1 || sprite->texture < 0 ||
        sprite->sector < 0 ||
        static_cast<std::size_t>(sprite->sector) >= imports_->world->sectors.size() ||
        sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
        (sprite->flags & HiddenSpriteFlag) != 0)
        return false;

    // Original weapon actors always own their pickup checks and CON commands.
    if (conWeaponPickupTiles_.find(sprite->texture) != conWeaponPickupTiles_.end())
        return false;

    return definitions_.find(sprite->texture) != definitions_.end();
}

std::size_t Duke3DPickupSystem::FixedUpdate(Duke3DPlayerController &player,
                                             double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->sprites) return 0;

    if (std::isfinite(deltaSeconds) && deltaSeconds > 0.0)
        pickupTicAccumulator_ += std::min(deltaSeconds, 0.25);

    while (pickupTicAccumulator_ + 1.0e-9 >= PickupTicSeconds)
    {
        for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
        {
            const BuildSprite *sprite = imports_->sprites->Get(index);
            if (!IsPickupSprite(sprite))
            {
                pickupAges_.erase(index);
                continue;
            }

            PickupAge &age = pickupAges_[index];
            if (age.tile != sprite->texture)
            {
                age.tile = sprite->texture;
                age.ticks = 0;
            }
            if (age.ticks < PickupActivationTics) ++age.ticks;
        }
        pickupTicAccumulator_ -= PickupTicSeconds;
    }

    if (player.GetState().GetHealth() <= 0 || player.GetPlayerSpriteXRepeat() < 32)
        return 0;

    const BuildCamera &camera = imports_->world->camera;
    if (camera.sector < 0 ||
        static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
        return 0;
    std::size_t collectedThisTick = 0;

    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
    {
        BuildSprite *sprite = imports_->sprites->Get(index);
        if (!IsPickupSprite(sprite)) continue;

        const auto age = pickupAges_.find(index);
        if (age == pickupAges_.end() || age->second.ticks < PickupActivationTics)
            continue;

        const auto found = definitions_.find(sprite->texture);
        if (found == definitions_.end()) continue;

        const double dx = std::abs(sprite->position.x - camera.position.x);
        const double dy = std::abs(sprite->position.y - camera.position.y);
        const double major = std::max(dx, dy);
        const double minor = std::min(dx, dy);
        // Atomic's ifpdistl uses BUILD's fast planar distance, not 3D distance.
        const double distance = major * LDistanceMajorScale +
            minor * LDistanceMinorScale;
        if (distance >= PickupRange) continue;

        const BuildVector3 pickupPosition{
            sprite->position.x,
            sprite->position.y,
            sprite->position.z - 38.0 * 256.0
        };
        if (!imports_->geometry->CanSee(
                camera.position, camera.sector, pickupPosition, sprite->sector))
            continue;

        if (!ApplyPickup(found->second, sprite->palette, player)) continue;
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
        state.AddHealth(definition.amount);
        return state.GetHealth() > before;
    }
    case Duke3DPickupKind::Armor:
    {
        const std::int32_t before = state.GetArmor();
        state.AddArmor(definition.amount);
        return state.GetArmor() > before;
    }
    case Duke3DPickupKind::Ammo:
    {
        const Duke3DAmmo type = static_cast<Duke3DAmmo>(definition.item);
        const std::int32_t before = state.GetAmmo(type);
        state.AddAmmo(type, definition.amount);
        return state.GetAmmo(type) > before;
    }
    case Duke3DPickupKind::Weapon:
    {
        const Duke3DWeapon weapon = static_cast<Duke3DWeapon>(definition.item);
        state.UnlockWeapon(weapon);

        Duke3DAmmo ammo = Duke3DAmmo::Bullets;
        bool hasAmmo = true;
        switch (weapon)
        {
        case Duke3DWeapon::Kick:
        case Duke3DWeapon::Pistol:
        case Duke3DWeapon::Chaingun:
            ammo = Duke3DAmmo::Bullets;
            break;
        case Duke3DWeapon::Shotgun:
            ammo = Duke3DAmmo::Shells;
            break;
        case Duke3DWeapon::RPG:
            ammo = Duke3DAmmo::Rockets;
            break;
        case Duke3DWeapon::PipeBomb:
            ammo = Duke3DAmmo::PipeBombs;
            break;
        case Duke3DWeapon::Shrinker:
            ammo = Duke3DAmmo::ShrinkerCells;
            break;
        case Duke3DWeapon::Devastator:
            ammo = Duke3DAmmo::DevastatorRounds;
            break;
        case Duke3DWeapon::TripMine:
            ammo = Duke3DAmmo::TripMines;
            break;
        case Duke3DWeapon::FreezeRay:
            ammo = Duke3DAmmo::FreezerCells;
            break;
        case Duke3DWeapon::Expander:
            ammo = Duke3DAmmo::ExpanderCells;
            break;
        default:
            hasAmmo = false;
            break;
        }

        if (hasAmmo && definition.amount > 0)
            state.AddAmmo(ammo, definition.amount);
        state.SelectWeapon(weapon);
        // Atomic removes the pickup after addweapon, even when the player's
        // ammunition is already at its maximum.
        return true;
    }
    case Duke3DPickupKind::Inventory:
    {
        const Duke3DInventoryItem item = static_cast<Duke3DInventoryItem>(definition.item);
        const std::int32_t before = state.GetInventoryCount(item);
        const std::int32_t amount = item == Duke3DInventoryItem::Medkit
            ? state.GetMaximumHealth() : definition.amount;
        state.AddInventory(item, amount);
        return state.GetInventoryCount(item) > before;
    }
    case Duke3DPickupKind::Keycard:
    {
        Duke3DKeycard key = Duke3DKeycard::Count;
        if (definition.keycardFromSpritePalette)
        {
            // Duke3D uses palette 0 for red, 21 for blue and 23 for yellow.
            if (spritePalette == 0) key = Duke3DKeycard::Red;
            else if (spritePalette == 21) key = Duke3DKeycard::Blue;
            else if (spritePalette == 23) key = Duke3DKeycard::Yellow;
        } else
            key = static_cast<Duke3DKeycard>(definition.item);

        if (key == Duke3DKeycard::Count) return false;
        const bool alreadyOwned = state.HasKeycard(key);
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
