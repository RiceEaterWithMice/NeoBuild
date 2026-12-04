/**
 * @file KenBuildHud.cpp
 * @brief Draws the KenBuild player's status and other on-screen information.
 */
#include "KenBuildHud.h"

#include "KenBuildPlayerController.h"
#include "../KenBuildTiles.h"
#include <Core/BuildWorld.h>
#include <Assets/BuildAssetManager.h>

#include <algorithm>
#include <string>

void KenBuildHud::Render(const BuildGameImports &imports,
                         const KenBuildPlayerController &player,
                         bool showAutomap) const
{
    if (!imports.world || !imports.view) return;
    const BuildWorld &world = *imports.world;
    const float width = static_cast<float>(world.viewport.width);
    const float height = static_cast<float>(world.viewport.height);

    // The status bar spans the window width and sits on the bottom edge. Its
    // height is capped so a very wide window does not bury the 3D view.
    float barTop = height;
    float barHeight = 0.0f;
    if (!showAutomap && imports.assets)
    {
        const BuildTile *statusBar = imports.assets->GetTile(KenBuildTiles::StatusBar);
        if (statusBar && statusBar->width > 0 && statusBar->height > 0)
        {
            const float scale = std::min(width / static_cast<float>(statusBar->width),
                                         height / 4.0f / static_cast<float>(statusBar->height));
            const float drawWidth = static_cast<float>(statusBar->width) * scale;
            barHeight = static_cast<float>(statusBar->height) * scale;
            barTop = height - barHeight;
            /**
             * @brief Draws rotated tile using the supplied position and size.
             * @param StatusBar The status bar value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param drawWidth The draw width value used by this operation.
             * @param barHeight The bar height value used by this operation.
             * @param f The f value used by this operation.
             * @return The draw rotated tile value.
             */
            imports.view->DrawRotatedTile(
                KenBuildTiles::StatusBar, 0, 0,
                width * 0.5f, barTop + barHeight * 0.5f,
                drawWidth, barHeight, 0.0f);
        }

        const float centerX = width * 0.5f;
        const float centerY = height * 0.5f;
        /**
         * @brief Draws line using the supplied position and size.
         * @param f The f value used by this operation.
         * @param centerY The center y value used by this operation.
         * @param f The f value used by this operation.
         * @param centerY The center y value used by this operation.
         * @param f The f value used by this operation.
         * @return The draw line value.
         */
        imports.view->DrawLine(centerX - 5.0f, centerY, centerX + 5.0f, centerY, 31, 1.0f);
        /**
         * @brief Draws line using the supplied position and size.
         * @param centerX The center x value used by this operation.
         * @param f The f value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The draw line value.
         */
        imports.view->DrawLine(centerX, centerY - 5.0f, centerX, centerY + 5.0f, 31, 1.0f);
    } else
    {
        BuildAutomapOptions map;
        map.x = 12.0f;
        map.y = 12.0f;
        map.width = std::max(160.0f, width - 24.0f);
        map.height = std::max(120.0f, height - 48.0f);
        map.centerX = world.camera.position.x;
        map.centerY = world.camera.position.y;
        map.scale = 0.035;
        map.gridSpacing = 4096.0;
        map.rotateWithCamera = true;
        map.showGrid = true;
        map.showSprites = true;
        map.showPlayerDirection = true;
        map.respectVisibility = false;
        /**
         * @brief Draws automap using the supplied position and size.
         * @param map The map value used by this operation.
         * @return The draw automap value.
         */
        imports.view->DrawAutomap(map);
    }

    const std::string health = "HEALTH " + std::to_string(player.GetHealth());
    const std::string inventory = "B " + std::to_string(player.GetBombs()) +
        "   M " + std::to_string(player.GetMissiles()) +
        "   G " + std::to_string(player.GetGrabbers());
    // Text is vertically centred in the bar (the font is 8 pixels tall), or
    // near the bottom edge when the automap replaces the bar.
    const float textY = barHeight > 0.0f ? barTop + (barHeight - 8.0f) * 0.5f : height - 26.0f;
    /**
     * @brief Draws text using the supplied position and size.
     * @param f The f value used by this operation.
     * @param textY The text y value used by this operation.
     * @param health The health value used by this operation.
     * @param false The false value used by this operation.
     * @return The draw text value.
     */
    imports.view->DrawText(width * 0.03f, textY, health, 31, false);
    /**
     * @brief Draws text using the supplied position and size.
     * @param f The f value used by this operation.
     * @param textY The text y value used by this operation.
     * @param inventory The inventory value used by this operation.
     * @param false The false value used by this operation.
     * @return The draw text value.
     */
    imports.view->DrawText(width * 0.2f, textY, inventory, 31, false);
    if (player.GetFlightTimeSeconds() > 0)
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param textY The text y value used by this operation.
         * @param false The false value used by this operation.
         * @return The draw text value.
         */
        imports.view->DrawText(width * 0.9f - 24.0f, textY,
            "FT " + std::to_string(player.GetFlightTimeSeconds()), 31, false);
    /**
     * @brief Draws text using the supplied position and size.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param move The move value used by this operation.
     * @param run The run value used by this operation.
     * @param or The or value used by this operation.
     * @param strafe The strafe value used by this operation.
     * @param use The use value used by this operation.
     * @param true The true value used by this operation.
     * @return The draw text value.
     */
    imports.view->DrawText(12.0f, 12.0f, "KENBUILD - ARROWS move, SHIFT run, RCTRL+LEFT/RIGHT or , . strafe, SPACE use, ESC quit", 31, true);
    if (showAutomap)
        /**
         * @brief Draws text using the supplied position and size.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param true The true value used by this operation.
         * @return The draw text value.
         */
        imports.view->DrawText(12.0f, height - 42.0f, "MAP VIEW - KEYPAD ENTER to return", 31, true);
}
