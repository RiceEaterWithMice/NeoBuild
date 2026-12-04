/**
 * @file Duke3DHud.h
 * @brief Draws the player's health, weapons and status on screen.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

class Duke3DWeaponSystem;

/**
 * @brief Draws the player's health, weapons and status on screen.
 */
class Duke3DHud final
{
public:
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param imports Engine services supplied when the game module starts.
     * @param player The player value used by this operation.
     * @param showAutomap The show automap value used by this operation.
     * @param message Text to show to the player.
     * @param weapons The weapons value used by this operation.
     * @param damageFlash The damage flash value used by this operation.
     * @param damageColor The damage color value used by this operation.
     */
    void Render(const BuildGameImports &imports,
                const Duke3DPlayerState &player,
                bool showAutomap,
                const std::string &message = {},
                const Duke3DWeaponSystem *weapons = nullptr,
                float damageFlash = 0.0f,
                std::uint8_t damageColor = 14) const;
};
