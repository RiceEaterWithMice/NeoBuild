/**
 * @file Duke3DHud.cpp
 * @brief Draws the Duke3D status bar, player health, ammunition, inventory and weapon information.
 */
#include "Duke3DHud.h"
#include "Duke3DWeaponSystem.h"

#include <Assets/BuildAssetManager.h>
#include <Core/BuildWorld.h>

#include <algorithm>
#include <stdexcept>
#include <string>

namespace
{
constexpr std::uint32_t BottomStatusBarTile = 2462;
constexpr std::uint32_t DigitalNumberTile = 2472;
// The bottom bar is 34 pixels tall in the 320x200 layout.
constexpr float StatusBarTop = 166.0f;
constexpr float SmallDigitScale = 0.6f;
constexpr std::uint32_t CrosshairTile = 2523;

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
    if (!assets)
        throw std::runtime_error("Duke3D HUD requires the asset manager");
    const BuildTile *tile = assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0)
        throw std::runtime_error("Duke3D HUD is missing required ART tile " +
                                 std::to_string(tileIndex));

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
    if (!assets)
        throw std::runtime_error("Duke3D HUD requires the asset manager");
    const std::string digits = std::to_string(std::max(0, number));
    float totalWidth = 0.0f;
    for (char digit : digits)
    {
        const std::size_t tileIndex = DigitalNumberTile +
            static_cast<std::size_t>(digit - '0');
        const BuildTile *tile = assets->GetTile(tileIndex);
        if (!tile || tile->width == 0 || tile->height == 0)
            throw std::runtime_error("Duke3D HUD is missing required ART number tile " +
                                     std::to_string(tileIndex));
        totalWidth += static_cast<float>(tile->width) * scale + scale;
    }

    float positionX = x - totalWidth * 0.5f;
    for (char digit : digits)
    {
        const std::uint32_t tileIndex = DigitalNumberTile +
            static_cast<std::uint32_t>(digit - '0');
        const BuildTile *tile = assets->GetTile(tileIndex);
        if (!tile || tile->width == 0 || tile->height == 0)
            throw std::runtime_error("Duke3D HUD is missing required ART number tile " +
                                     std::to_string(tileIndex));

        const float width = static_cast<float>(tile->width) * scale;
        const float height = static_cast<float>(tile->height) * scale;

        view.DrawRotatedTile(tileIndex, 0, -16, positionX + width * 0.5f,
                             y, width, height, 0.0f);
        positionX += width + scale;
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

    if (!showAutomap)
    {
        if (!weapons)
            throw std::runtime_error("Duke3D HUD requires the weapon system");
        const std::int32_t weaponTile = weapons->GetHudTile();
        if (weaponTile >= 0)
        {
            const BuildTile *tile = assets->GetTile(static_cast<std::size_t>(weaponTile));
            if (!tile || tile->width == 0 || tile->height == 0)
                throw std::runtime_error("Duke3D is missing required weapon ART tile " +
                                         std::to_string(weaponTile));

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


        DrawTile(view, assets, CrosshairTile, centerX, centerY,
                 scale, 0, 0, 18.0f * scale);
    }

    // The status bar tile already contains the boxes for health, armor, weapons,
    // ammo, inventory and keys, so only the contents are drawn on top of it.

    DrawTile(view, assets, BottomStatusBarTile, centerX,
             offsetY + (StatusBarTop + 17.0f) * scale, scale);

    const auto number = [&](std::int32_t value, float logicalX, float logicalY, float digitScale)
    {

        DrawNumber(view, assets, value, offsetX + logicalX * scale,
                   offsetY + logicalY * scale, scale * digitScale);
    };
    const float mainRow = StatusBarTop + 24.0f;

    number(player.GetHealth(), 31.0f, mainRow, 1.0f);

    number(player.GetArmor(), 63.0f, mainRow, 1.0f);

    number(player.GetCurrentAmmo(), 207.0f, mainRow, 1.0f);

    // The weapons box lists the ammunition of every weapon family in three
    // columns of small digits.
    constexpr float columnX[3] = { 103.0f, 137.0f, 171.0f };
    const float rowY[3] = { StatusBarTop + 14.0f, StatusBarTop + 21.0f, StatusBarTop + 28.0f };
    constexpr int rowsInColumn[3] = { 2, 3, 3 };
    const Duke3DAmmo families[3][3] = {
        { Duke3DAmmo::Bullets, Duke3DAmmo::Shells, Duke3DAmmo::Bullets },
        { Duke3DAmmo::Rockets, Duke3DAmmo::PipeBombs, Duke3DAmmo::ShrinkerCells },
        { Duke3DAmmo::DevastatorRounds, Duke3DAmmo::TripMines, Duke3DAmmo::FreezerCells } };
    for (int column = 0; column < 3; ++column)
        for (int row = 0; row < rowsInColumn[column]; ++row)

            number(player.GetAmmo(families[column][row]), columnX[column], rowY[row], SmallDigitScale);

    // Small icons for the carried items fit three to a box.
    float inventoryX = 239.0f;
    int shownItems = 0;
    const auto drawInventory = [&](Duke3DInventoryItem item, std::uint32_t tile)
    {
        if (shownItems >= 3 || !player.HasInventoryItem(item)) return;

        DrawTile(view, assets, tile, offsetX + inventoryX * scale,
                 offsetY + (StatusBarTop + 24.0f) * scale, scale * 0.65f);
        inventoryX += 11.0f;
        ++shownItems;
    };

    drawInventory(Duke3DInventoryItem::Medkit, 2460);

    drawInventory(Duke3DInventoryItem::Steroids, 2469);

    drawInventory(Duke3DInventoryItem::Jetpack, 2467);

    drawInventory(Duke3DInventoryItem::ScubaGear, 2468);

    drawInventory(Duke3DInventoryItem::NightVision, 2461);

    drawInventory(Duke3DInventoryItem::ProtectiveBoots, 2463);

    const auto drawKey = [&](bool owned, std::uint8_t palette, float logicalY)
    {
        if (owned)

            DrawTile(view, assets, 2471, offsetX + 287.0f * scale,
                     offsetY + logicalY * scale, scale, palette, 0);
    };

    drawKey(player.HasKeycard(Duke3DKeycard::Red), 23, StatusBarTop + 16.0f);

    drawKey(player.HasKeycard(Duke3DKeycard::Blue), 21, StatusBarTop + 23.0f);

    drawKey(player.HasKeycard(Duke3DKeycard::Yellow), 0, StatusBarTop + 30.0f);

    if (!message.empty())

        view.DrawText(12.0f, 12.0f, message, 31, false);


    view.DrawText(12.0f, offsetY + (StatusBarTop - 3.0f) * scale,
        "LIVES " + std::to_string(player.GetLives()) +
        "   SCORE " + std::to_string(player.GetScore()), 31, true);
}
