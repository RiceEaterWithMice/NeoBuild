#include "Duke3DHud.h"
#include "Duke3DWeaponSystem.h"

#include <Assets/BuildAssetManager.h>
#include <Core/BuildWorld.h>

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>

namespace
{
constexpr std::uint32_t BottomStatusBarTile = 2462;
constexpr std::uint32_t DigitalNumberTile = 2472;
constexpr std::uint32_t StartAlphaNumTile = 2822;
constexpr std::uint32_t EndAlphaNumTile = 2915;
// The bottom bar is 34 pixels tall in the 320x200 layout.
constexpr float StatusBarTop = 166.0f;
constexpr std::uint32_t CrosshairTile = 2523;
// Small 3x5 digit font; the two tiles after the digits are the colon after a
// weapon slot number and the slash before the maximum.
constexpr std::uint32_t ThreeByFiveTile = 3010;
constexpr std::int8_t WeaponShadeNormal = 12;
constexpr std::int8_t WeaponShadeCurrent = -7;
constexpr std::int8_t WeaponShadeMissing = 21;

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

// Draws a tile centered on a position in 320x200 space, the way the original
// status bar places its small glyphs (its row patches span the glyph centers).
void DrawGlyph(BuildGameView &view, BuildAssetManager *assets, std::uint32_t tileIndex,
               float offsetX, float offsetY, float scale, float x, float y,
               std::uint8_t palette, std::int8_t shade)
{
    const BuildTile *tile = assets ? assets->GetTile(tileIndex) : nullptr;
    if (!tile || tile->width == 0 || tile->height == 0)
        throw std::runtime_error("Duke3D HUD is missing required ART tile " +
                                 std::to_string(tileIndex));
    const float width = static_cast<float>(tile->width) * scale;
    const float height = static_cast<float>(tile->height) * scale;
    view.DrawRotatedTile(tileIndex, palette, shade,
                         offsetX + x * scale, offsetY + y * scale, width, height, 0.0f);
}

// One weapon cell: slot number, colon and the ammunition count right-aligned in
// a three-digit field. The original also prints a slash and the maximum; the
// player model has no per-weapon maximum yet, so it is left out.
void DrawWeaponCell(BuildGameView &view, BuildAssetManager *assets,
                    float offsetX, float offsetY, float scale,
                    int slot, float x, float y, std::int32_t amount, std::int8_t shade)
{
    DrawGlyph(view, assets, ThreeByFiveTile + static_cast<std::uint32_t>(slot), offsetX,
              offsetY, scale, x - 7.0f, y, 7, static_cast<std::int8_t>(shade - 10));
    DrawGlyph(view, assets, ThreeByFiveTile + 10, offsetX, offsetY, scale, x - 3.0f, y, 0, shade);

    const std::string digits = std::to_string(std::clamp(amount, 0, 999));
    float digitX = x + 8.0f - 4.0f * static_cast<float>(digits.size() - 1);
    for (char digit : digits)
    {
        DrawGlyph(view, assets, ThreeByFiveTile + static_cast<std::uint32_t>(digit - '0'),
                  offsetX, offsetY, scale, digitX, y, 0, shade);
        digitX += 4.0f;
    }
}
}

void Duke3DHud::DrawQuote(const BuildGameImports &imports,
                          const std::string &message,
                          float scale,
                          float offsetX,
                          float offsetY,
                          std::int32_t messageTicsRemaining) const
{
    if (message.empty() || messageTicsRemaining <= 1) return;
    if (!imports.world || !imports.view) return;
    if (!imports.assets)
        throw std::runtime_error("Duke3D quote display requires the asset manager");

    BuildAssetManager *assets = imports.assets;
    BuildGameView &view = *imports.view;
    float quoteWidth = 0.0f;

    // First measure the same printable characters that the original game accepts.
    for (unsigned char character : message)
    {
        if (character == ' ')
        {
            quoteWidth += 5.0f;
            continue;
        }
        const std::int32_t tileIndex = static_cast<std::int32_t>(StartAlphaNumTile) +
            static_cast<std::int32_t>(character) - static_cast<std::int32_t>('!');
        if (tileIndex < static_cast<std::int32_t>(StartAlphaNumTile) ||
            tileIndex > static_cast<std::int32_t>(EndAlphaNumTile))
            break;

        const BuildTile *tile = assets->GetTile(static_cast<std::size_t>(tileIndex));
        if (!tile || tile->width == 0 || tile->height == 0)
            throw std::runtime_error("Duke3D is missing required quote font ART tile " +
                                     std::to_string(tileIndex));
        quoteWidth += character >= '0' && character <= '9'
            ? 8.0f : static_cast<float>(tile->width);
    }

    float positionX = (320.0f - quoteWidth) * 0.5f;
    const bool translucent = messageTicsRemaining <= 4;
    for (unsigned char character : message)
    {
        if (character == ' ')
        {
            positionX += 5.0f;
            continue;
        }
        const std::int32_t tileIndex = static_cast<std::int32_t>(StartAlphaNumTile) +
            static_cast<std::int32_t>(character) - static_cast<std::int32_t>('!');
        if (tileIndex < static_cast<std::int32_t>(StartAlphaNumTile) ||
            tileIndex > static_cast<std::int32_t>(EndAlphaNumTile))
            break;

        const BuildTile *tile = assets->GetTile(static_cast<std::size_t>(tileIndex));
        if (!tile || tile->width == 0 || tile->height == 0)
            throw std::runtime_error("Duke3D is missing required quote font ART tile " +
                                     std::to_string(tileIndex));

        const float glyphWidth = character >= '0' && character <= '9'
            ? 8.0f : static_cast<float>(tile->width);
        const float glyphHeight = static_cast<float>(tile->height);
        const float centerX = offsetX + (positionX + glyphWidth * 0.5f) * scale;
        const float centerY = offsetY + glyphHeight * scale * 0.5f;
        view.DrawRotatedTile(static_cast<std::uint32_t>(tileIndex), 0, 0,
                             centerX, centerY, glyphWidth * scale,
                             glyphHeight * scale, 0.0f, false, false, translucent);
        positionX += glyphWidth;
    }
}

void Duke3DHud::Render(const BuildGameImports &imports,
                       const Duke3DPlayerState &player,
                       bool showAutomap,
                       const std::string &message,
                       const Duke3DWeaponSystem *weapons,
                       float damageFlash,
                       std::uint8_t damageColor,
                       float paletteFlashAlpha,
                       std::uint8_t paletteFlashRed,
                       std::uint8_t paletteFlashGreen,
                       std::uint8_t paletteFlashBlue,
                       std::int32_t tipTics,
                       std::int32_t tipTile,
                       std::int32_t kneeTics,
                       std::int32_t kneeTile,
                       std::int32_t messageTicsRemaining) const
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

    if (paletteFlashAlpha > 0.0f)
        view.DrawColorOverlay(0.0f, 0.0f, width, height,
                              paletteFlashRed, paletteFlashGreen,
                              paletteFlashBlue, paletteFlashAlpha);

    if (tipTics > 0 && tipTile >= 0)
    {
        const std::uint32_t frame = static_cast<std::uint32_t>(
            std::clamp((26 - tipTics) >> 4, 0, 1));
        DrawTile(view, assets, static_cast<std::uint32_t>(tipTile) + frame,
            centerX, height - 32.0f * scale, scale, 0, 0, 20.0f * scale);
    }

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
        options.respectVisibility = true;
        view.DrawAutomap(options);
    }

    if (!showAutomap)
    {
        if (!weapons)
            throw std::runtime_error("Duke3D HUD requires the weapon system");
        if (kneeTics > 0 && kneeTics <= 11 && kneeTile >= 0)
        {
            static constexpr std::array<std::int32_t, 12> KneeOffsets = {
                0, -8, -16, -32, -64, -84, -108, -108, -108, -72, -32, -8
            };
            const std::int32_t frame = std::clamp(kneeTics, 0, 11);
            DrawTile(view, assets, static_cast<std::uint32_t>(kneeTile),
                centerX, height - (60.0f + KneeOffsets[static_cast<std::size_t>(frame)]) * scale,
                scale, 0, 0, 64.0f * scale);
        } else
        {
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

    // The weapons box is a 3x3 grid. Cells are dimmed when the weapon is not
    // owned and brightened for the weapon in hand, as in the original.
    struct WeaponCell { Duke3DWeapon weapon; Duke3DAmmo ammo; float x; float y; };
    const Duke3DWeapon current = player.GetCurrentWeapon();
    const bool showExpander = current == Duke3DWeapon::Expander;
    const WeaponCell cells[] = {
        { Duke3DWeapon::Pistol, Duke3DAmmo::Bullets, 96.0f, 182.0f },
        { Duke3DWeapon::Shotgun, Duke3DAmmo::Shells, 96.0f, 188.0f },
        { Duke3DWeapon::Chaingun, Duke3DAmmo::Bullets, 96.0f, 194.0f },
        { Duke3DWeapon::RPG, Duke3DAmmo::Rockets, 135.0f, 182.0f },
        { Duke3DWeapon::PipeBomb, Duke3DAmmo::PipeBombs, 135.0f, 188.0f },
        { showExpander ? Duke3DWeapon::Expander : Duke3DWeapon::Shrinker,
          showExpander ? Duke3DAmmo::ExpanderCells : Duke3DAmmo::ShrinkerCells, 135.0f, 194.0f },
        { Duke3DWeapon::Devastator, Duke3DAmmo::DevastatorRounds, 166.0f, 182.0f },
        { Duke3DWeapon::TripMine, Duke3DAmmo::TripMines, 166.0f, 188.0f },
        { Duke3DWeapon::FreezeRay, Duke3DAmmo::FreezerCells, 166.0f, 194.0f } };
    for (const WeaponCell &cell : cells)
    {
        const bool owned = player.OwnsWeapon(cell.weapon);
        const bool isCurrent = current == cell.weapon;
        std::int8_t shade = WeaponShadeNormal;
        if (isCurrent) shade = WeaponShadeCurrent;
        else if (!owned || (cell.weapon == Duke3DWeapon::PipeBomb &&
                            player.GetAmmo(cell.ammo) == 0)) shade = WeaponShadeMissing;
        // Slot keys are one more than the weapon index, with the freeze ray on 0.
        const int slot = cell.weapon == Duke3DWeapon::FreezeRay ? 0 :
            cell.weapon == Duke3DWeapon::Expander ? 7 :
            static_cast<int>(cell.weapon) + 1;
        DrawWeaponCell(view, assets, offsetX, offsetY, scale, slot, cell.x, cell.y,
                       player.GetAmmo(cell.ammo), shade);
    }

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
    drawInventory(Duke3DInventoryItem::HoloDuke, 2470);

    const auto drawKey = [&](bool owned, std::uint8_t palette, float logicalY)
    {
        if (owned)
            DrawTile(view, assets, 2471, offsetX + 287.0f * scale,
                     offsetY + logicalY * scale, scale, palette, 0);
    };
    drawKey(player.HasKeycard(Duke3DKeycard::Red), 23, StatusBarTop + 16.0f);
    drawKey(player.HasKeycard(Duke3DKeycard::Blue), 21, StatusBarTop + 23.0f);
    drawKey(player.HasKeycard(Duke3DKeycard::Yellow), 0, StatusBarTop + 30.0f);

    DrawQuote(imports, message, scale, offsetX, offsetY, messageTicsRemaining);
}
