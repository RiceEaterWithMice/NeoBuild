#include "Duke3DHud.h"
#include "Duke3DWeaponSystem.h"

#include <Core/BuildWorld.h>
#include <Assets/BuildAssetManager.h>

#include <algorithm>
#include <string>

namespace
{
const char *GetWeaponName(Duke3DWeapon weapon) noexcept
{
    switch (weapon)
    {
    case Duke3DWeapon::Kick: return "KICK";
    case Duke3DWeapon::Pistol: return "PISTOL";
    case Duke3DWeapon::Shotgun: return "SHOTGUN";
    case Duke3DWeapon::Chaingun: return "CHAINGUN";
    case Duke3DWeapon::RPG: return "RPG";
    case Duke3DWeapon::PipeBomb: return "PIPEBOMB";
    case Duke3DWeapon::Shrinker: return "SHRINKER";
    case Duke3DWeapon::Devastator: return "DEVASTATOR";
    case Duke3DWeapon::TripMine: return "TRIPMINE";
    case Duke3DWeapon::FreezeRay: return "FREEZER";
    case Duke3DWeapon::Expander: return "EXPANDER";
    default: return "UNKNOWN";
    }
}
}

void Duke3DHud::Render(const BuildGameImports &imports,
                       const Duke3DPlayerState &player,
                       bool showAutomap,
                       const std::string &message,
                       const Duke3DWeaponSystem *weapons,
                       float damageFlash,
                       std::uint8_t damageColor) const
{
    if (!imports.world || !imports.view) return;

    const BuildWorld &world = *imports.world;
    const float width = static_cast<float>(world.viewport.width);
    const float height = static_cast<float>(world.viewport.height);

    if (damageFlash > 0.0f)
    {
        const float inset = 3.0f + (1.0f - std::clamp(damageFlash, 0.0f, 1.0f)) * 10.0f;
        const float right = std::max(inset, width - inset);
        const float bottom = std::max(inset, height - inset);
        const float thickness = 1.0f + std::clamp(damageFlash, 0.0f, 1.0f) * 4.0f;
        imports.view->DrawLine(inset, inset, right, inset, damageColor, thickness);
        imports.view->DrawLine(right, inset, right, bottom, damageColor, thickness);
        imports.view->DrawLine(right, bottom, inset, bottom, damageColor, thickness);
        imports.view->DrawLine(inset, bottom, inset, inset, damageColor, thickness);
    }

    if (showAutomap)
    {
        BuildAutomapOptions options;
        options.x = 12.0f;
        options.y = 12.0f;
        options.width = std::max(160.0f, width - 24.0f);
        options.height = std::max(120.0f, height - 24.0f);
        options.centerX = world.camera.position.x;
        options.centerY = world.camera.position.y;
        options.scale = 0.035;
        options.gridSpacing = 4096.0;
        options.rotateWithCamera = true;
        options.showGrid = true;
        options.showSprites = true;
        options.showPlayerDirection = true;
        options.respectVisibility = false;
        imports.view->DrawAutomap(options);
    } else
    {
        const float centerX = width * 0.5f;
        const float centerY = height * 0.5f;
        imports.view->DrawLine(centerX - 5.0f, centerY, centerX + 5.0f, centerY, 31, 1.0f);
        imports.view->DrawLine(centerX, centerY - 5.0f, centerX, centerY + 5.0f, 31, 1.0f);
    }

    // Weapon tiles are optional and supplied through DUKE3D.WEAPONS. Keeping
    // their IDs in data files avoids assuming a particular ART tile layout.
    if (!showAutomap && weapons && imports.assets)
    {
        const std::int32_t weaponTile = weapons->GetHudTile();
        const BuildTile *tile = weaponTile >= 0
            ? imports.assets->GetTile(static_cast<std::size_t>(weaponTile)) : nullptr;
        if (tile && tile->width > 0 && tile->height > 0)
        {
            const float targetHeight = std::min(height * 0.48f,
                static_cast<float>(tile->height) * 2.5f);
            const float aspect = static_cast<float>(tile->width) /
                static_cast<float>(tile->height);
            const float targetWidth = targetHeight * aspect;
            const float recoil = weapons->GetHudRecoil();
            imports.view->DrawRotatedTile(static_cast<std::uint32_t>(weaponTile),
                0, 0, width * 0.5f, height - targetHeight * 0.48f + recoil * 18.0f,
                targetWidth, targetHeight, 0.0f);
        }
    }

    const std::string healthText = "HEALTH " + std::to_string(player.GetHealth());
    const std::string armorText = "ARMOR " + std::to_string(player.GetArmor());
    const std::string weaponText = std::string("WEAPON ") + GetWeaponName(player.GetCurrentWeapon());
    const std::string ammoText = "AMMO " + std::to_string(player.GetCurrentAmmo());

    imports.view->DrawText(12.0f, height - 44.0f, healthText, 31, false);
    imports.view->DrawText(124.0f, height - 44.0f, armorText, 31, false);
    imports.view->DrawText(240.0f, height - 44.0f, weaponText, 31, false);
    imports.view->DrawText(380.0f, height - 44.0f, ammoText, 31, false);
    const std::string inventoryText = "ITEMS MED " +
        std::to_string(player.GetInventoryCount(Duke3DInventoryItem::Medkit)) +
        " STR " + std::to_string(player.GetInventoryCount(Duke3DInventoryItem::Steroids)) +
        " JET " + std::to_string(player.GetInventoryCount(Duke3DInventoryItem::Jetpack));
    std::string effectText;
    if (player.HasSteroidsActive()) effectText += "STEROIDS ";
    if (player.HasJetpackActive()) effectText += "JETPACK ";
    if (player.HasScubaActive()) effectText += "SCUBA ";
    if (player.HasNightVisionActive()) effectText += "NIGHT VISION ";
    if (player.HasProtectiveBootsActive()) effectText += "BOOTS ";

    imports.view->DrawText(12.0f, 12.0f,
        "WASD MOVE, SHIFT RUN, SPACE JUMP/THRUST, TAB MAP, B CYCLE ITEM, V USE",
        31, true);
    imports.view->DrawText(12.0f, height - 24.0f, inventoryText + "  " + effectText,
        31, false);
    imports.view->DrawText(std::max(12.0f, width - 250.0f), height - 24.0f,
        "LIVES " + std::to_string(player.GetLives()) +
        "  SCORE " + std::to_string(player.GetScore()), 31, false);
    if (!message.empty())
        imports.view->DrawText(12.0f, 32.0f, message, 31, false);
}
