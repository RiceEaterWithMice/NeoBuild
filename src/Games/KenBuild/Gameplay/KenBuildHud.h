/**
 * @file KenBuildHud.h
 * @brief Draws the KenBuild player's status and other on-screen information.
 */
#pragma once

#include <SDK/BuildGame.h>

class KenBuildPlayerController;

/**
 * @brief Draws the KenBuild player's status and other on-screen information.
 */
class KenBuildHud final
{
public:
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @param showAutomap The show automap value used by this operation.
     */
    void Render(const BuildGameImports &imports,
                const KenBuildPlayerController &player,
                bool showAutomap) const;
};
