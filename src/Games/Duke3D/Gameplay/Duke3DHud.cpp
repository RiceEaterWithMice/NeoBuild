#include "Duke3DHud.h"
#include "Duke3DWeaponSystem.h"

#include <Assets/BuildAssetManager.h>
#include <Core/BuildWorld.h>

#include <algorithm>
#include <string>

namespace
{
constexpr std::uint32_t BottomStatusBarTile = 2462;
constexpr std::uint32_t DigitalNumberTile = 2472;
constexpr std::uint32_t HealthBoxTile = 30;
constexpr std::uint32_t InventoryBoxTile = 33;
constexpr std::uint32_t AmmoBoxTile = 31;
constexpr std::uint32_t CrosshairTile = 2523;

const char *GetWeaponName(Duke3DWeapon weapon) noexcept
{
    switch (weapon)
    {
    case Duke3DWeapon::Kick: return "KICK";
    case Duke3DWeapon::Pistol: return "PISTOL";
    case Duke3DWeapon::Shotgun: return "SHOTGUN";
    case Duke3DWeapon::Chaingun: return "CHAINGUN";
    case Duke3DWeapon::RPG: return "RPG";
    case Duke3DWeapon::PipeBomb: return "PIPE BOMB";
    case Duke3DWeapon::Shrinker: return "SHRINKER";
    case Duke3DWeapon::Devastator: return "DEVASTATOR";
    case Duke3DWeapon::TripMine: return "TRIP MINE";
    case Duke3DWeapon::FreezeRay: return "FREEZE RAY";
    case Duke3DWeapon::Expander: return "EXPANDER";
    default: return "UNKNOWN";
    }
}

std::string BuildAmmoStatus(const Duke3DPlayerState &player)
{
    return "AMMO B:" + std::to_string(player.GetAmmo(Duke3DAmmo::Bullets)) +
        " S:" + std::to_string(player.GetAmmo(Duke3DAmmo::Shells)) +
        " R:" + std::to_string(player.GetAmmo(Duke3DAmmo::Rockets)) +
        " P:" + std::to_string(player.GetAmmo(Duke3DAmmo::PipeBombs)) +
        " SH:" + std::to_string(player.GetAmmo(Duke3DAmmo::ShrinkerCells)) +
        " D:" + std::to_string(player.GetAmmo(Duke3DAmmo::DevastatorRounds)) +
        " M:" + std::to_string(player.GetAmmo(Duke3DAmmo::TripMines)) +
        " F:" + std::to_string(player.GetAmmo(Duke3DAmmo::FreezerCells)) +
        " E:" + std::to_string(player.GetAmmo(Duke3DAmmo::ExpanderCells));
}

std::string BuildInventoryStatus(const Duke3DPlayerState &player)
{
    std::string status = "INV:";
    const auto appendItem = [&](Duke3DInventoryItem item, const char *name)
    {
        const std::int32_t count = player.GetInventoryCount(item);
        if (count <= 0) return;
        status += " ";
        status += name;
        status += ":";
        status += std::to_string(count);
    };

    appendItem(Duke3DInventoryItem::Medkit, "MED");
    appendItem(Duke3DInventoryItem::Steroids, "STR");
    appendItem(Duke3DInventoryItem::Jetpack, "JET");
    appendItem(Duke3DInventoryItem::ScubaGear, "SCUBA");
    appendItem(Duke3DInventoryItem::NightVision, "NV");
    appendItem(Duke3DInventoryItem::ProtectiveBoots, "BOOTS");
    if (status == "INV:") status += " NONE";
    return status;
}

std::string BuildKeycardStatus(const Duke3DPlayerState &player)
{
    std::string status = "KEYS:";
    if (player.HasKeycard(Duke3DKeycard::Red)) status += "R";
    if (player.HasKeycard(Duke3DKeycard::Blue)) status += "B";
    if (player.HasKeycard(Duke3DKeycard::Yellow)) status += "Y";
    if (status == "KEYS:") status += " NONE";
    return status;
}

float GetUiScale(const BuildWorld &world) noexcept
{
    const float horizontal = static_cast<float>(world.viewport.width) / 320.0f;
    const float vertical = static_cast<float>(world.viewport.height) / 200.0f;
    return std::max(0.1f, std::min(horizontal, vertical));
}

float GetUiOffsetX(const BuildWorld &world, float scale) noexcept
{
    return (static_cast<float>(world.viewport.width) - 320.0f * scale) * 0.5f;
}

float GetUiOffsetY(const BuildWorld &world, float scale) noexcept
{
    return (static_cast<float>(world.viewport.height) - 200.0f * scale) * 0.5f;
}

void DrawTile(BuildGameView &view, BuildAssetManager *assets, std::uint32_t tileIndex,
              float x, float y, float scale, std::uint8_t palette = 0,
              std::int8_t shade = 0, float maximumHeight = 0.0f)
{
    if (!assets) return;
    const BuildTile *tile = assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0) return;

    float width = static_cast<float>(tile->width) * scale;
    float height = static_cast<float>(tile->height) * scale;
    if (maximumHeight > 0.0f && height > maximumHeight)
    {
        const float factor = maximumHeight / height;
        width *= factor;
        height *= factor;
    }
    view.DrawRotatedTile(tileIndex, palette, shade, x, y, width, height, 0.0f);
}

void DrawNumber(BuildGameView &view, BuildAssetManager *assets,
                std::int32_t number, float x, float y, float scale)
{
    if (!assets) return;
    const std::string digits = std::to_string(std::max(0, number));
    float totalWidth = 0.0f;
    for (char digit : digits)
    {
        const std::size_t tileIndex = DigitalNumberTile +
            static_cast<std::size_t>(digit - '0');
        const BuildTile *tile = assets->GetTile(tileIndex);
        totalWidth += tile && tile->width > 0
            ? static_cast<float>(tile->width) * scale + scale
            : 5.0f * scale;
    }

    float positionX = x - totalWidth * 0.5f;
    for (char digit : digits)
    {
        const std::uint32_t tileIndex = DigitalNumberTile +
            static_cast<std::uint32_t>(digit - '0');
        const BuildTile *tile = assets->GetTile(tileIndex);
        if (!tile || tile->width == 0 || tile->height == 0)
        {
            positionX += 5.0f * scale;
            continue;
        }

        const float width = static_cast<float>(tile->width) * scale;
        const float height = static_cast<float>(tile->height) * scale;
        view.DrawRotatedTile(tileIndex, 0, -16, positionX + width * 0.5f,
                             y, width, height, 0.0f);
        positionX += width + scale;
    }
}

void DrawStatusNumber(BuildGameView &view, BuildAssetManager *assets,
                      std::int32_t number, float logicalX, float logicalY,
                      float scale, float offsetX, float offsetY)
{
    DrawNumber(view, assets, number, offsetX + logicalX * scale,
               offsetY + logicalY * scale, scale);
}

void DrawInventoryIcon(BuildGameView &view, BuildAssetManager *assets,
                       std::uint32_t tile, float logicalX, float logicalY,
                       float scale, float offsetX, float offsetY)
{
    DrawTile(view, assets, tile, offsetX + logicalX * scale,
             offsetY + logicalY * scale, scale);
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
    BuildGameView &view = *imports.view;
    BuildAssetManager *assets = imports.assets;
    const float width = static_cast<float>(world.viewport.width);
    const float height = static_cast<float>(world.viewport.height);
    const float scale = GetUiScale(world);
    const float offsetX = GetUiOffsetX(world, scale);
    const float offsetY = GetUiOffsetY(world, scale);
    const float centerX = width * 0.5f;
    const float centerY = height * 0.5f;

    if (damageFlash > 0.0f)
    {
        const float inset = 3.0f + (1.0f - std::clamp(damageFlash, 0.0f, 1.0f)) * 10.0f;
        const float right = std::max(inset, width - inset);
        const float bottom = std::max(inset, height - inset);
        const float thickness = 1.0f + std::clamp(damageFlash, 0.0f, 1.0f) * 4.0f;
        view.DrawLine(inset, inset, right, inset, damageColor, thickness);
        view.DrawLine(right, inset, right, bottom, damageColor, thickness);
        view.DrawLine(right, bottom, inset, bottom, damageColor, thickness);
        view.DrawLine(inset, bottom, inset, inset, damageColor, thickness);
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
        view.DrawAutomap(options);
    }

    // Duke's status bar and number tiles come from the user's ART files.
    DrawTile(view, assets, BottomStatusBarTile, centerX,
             offsetY + 184.0f * scale, scale, 0, 0,
             32.0f * scale);
    DrawTile(view, assets, HealthBoxTile, offsetX + 5.0f * scale,
             offsetY + 172.0f * scale, scale, 0, 21);
    DrawTile(view, assets, AmmoBoxTile, offsetX + 37.0f * scale,
             offsetY + 172.0f * scale, scale, 0, 21);
    DrawTile(view, assets, InventoryBoxTile, offsetX + 69.0f * scale,
             offsetY + 172.0f * scale, scale, 0, 21);

    DrawStatusNumber(view, assets, player.GetHealth(), 32.0f, 183.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetArmor(), 64.0f, 183.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetCurrentAmmo(), 208.0f, 183.0f,
                     scale, offsetX, offsetY);

    // Show the ammunition for each weapon family, not just the one in hand.
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::Bullets), 102.0f, 181.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::Shells), 102.0f, 187.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::Rockets), 143.0f, 181.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::PipeBombs), 143.0f, 187.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::ShrinkerCells), 143.0f, 193.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::DevastatorRounds), 174.0f, 181.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::TripMines), 174.0f, 187.0f,
                     scale, offsetX, offsetY);
    DrawStatusNumber(view, assets, player.GetAmmo(Duke3DAmmo::FreezerCells), 174.0f, 193.0f,
                     scale, offsetX, offsetY);

    // The small icons show which items are in the player's inventory.
    float inventoryX = 232.0f;
    const float inventoryY = 179.0f;
    const auto drawInventory = [&](Duke3DInventoryItem item, std::uint32_t tile)
    {
        if (!player.HasInventoryItem(item)) return;
        DrawInventoryIcon(view, assets, tile, inventoryX, inventoryY,
                          scale, offsetX, offsetY);
        inventoryX += 12.0f;
    };
    drawInventory(Duke3DInventoryItem::Medkit, 2460);
    drawInventory(Duke3DInventoryItem::Steroids, 2469);
    drawInventory(Duke3DInventoryItem::Jetpack, 2467);
    drawInventory(Duke3DInventoryItem::ScubaGear, 2468);
    drawInventory(Duke3DInventoryItem::NightVision, 2461);
    drawInventory(Duke3DInventoryItem::ProtectiveBoots, 2463);

    if (player.HasKeycard(Duke3DKeycard::Red))
        DrawTile(view, assets, 2471, offsetX + 275.0f * scale,
                 offsetY + 187.0f * scale, scale, 23, 0);
    if (player.HasKeycard(Duke3DKeycard::Blue))
        DrawTile(view, assets, 2471, offsetX + 288.0f * scale,
                 offsetY + 182.0f * scale, scale, 21, 0);
    if (player.HasKeycard(Duke3DKeycard::Yellow))
        DrawTile(view, assets, 2471, offsetX + 281.0f * scale,
                 offsetY + 190.0f * scale, scale, 0, 0);

    if (!showAutomap && assets)
    {
        const std::int32_t weaponTile = weapons ? weapons->GetHudTile() : -1;
        if (weaponTile >= 0)
        {
            const BuildTile *tile = assets->GetTile(static_cast<std::size_t>(weaponTile));
            if (tile && tile->width > 0 && tile->height > 0)
            {
                const float targetHeight = std::min(height * 0.48f,
                    static_cast<float>(tile->height) * scale * 2.4f);
                const float aspect = static_cast<float>(tile->width) /
                    static_cast<float>(tile->height);
                const float targetWidth = targetHeight * aspect;
                const float recoil = weapons->GetHudRecoil();
                view.DrawRotatedTile(static_cast<std::uint32_t>(weaponTile),
                    0, 0, centerX, height - targetHeight * 0.42f + recoil * 18.0f,
                    targetWidth, targetHeight, 0.0f);
            }
        }

        DrawTile(view, assets, CrosshairTile, centerX, centerY,
                 scale, 0, 0, 18.0f * scale);
    }

    if (!message.empty())
        view.DrawText(12.0f, 12.0f, message, 31, false);

    const std::string playerStatus =
        "HP:" + std::to_string(player.GetHealth()) +
        " ARM:" + std::to_string(player.GetArmor()) +
        " WPN:" + GetWeaponName(player.GetCurrentWeapon()) +
        " AMMO:" + std::to_string(player.GetCurrentAmmo()) +
        " LIVES:" + std::to_string(player.GetLives()) +
        " SCORE:" + std::to_string(player.GetScore());
    view.DrawText(12.0f, height - 38.0f, playerStatus, 31, true);
    view.DrawText(12.0f, height - 26.0f, BuildAmmoStatus(player), 31, true);
    view.DrawText(12.0f, height - 14.0f,
        BuildInventoryStatus(player) + "  " + BuildKeycardStatus(player), 31, true);
}
