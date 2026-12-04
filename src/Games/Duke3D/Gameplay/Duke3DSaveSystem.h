/**
 * @file Duke3DSaveSystem.h
 * @brief Saves and restores the current Duke3D game state.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

#include <string>

class Duke3DActorSystem;
class Duke3DWorldInteraction;
class Duke3DPickupSystem;
class Duke3DScriptRuntime;
class Duke3DWorldSimulation;
class Duke3DWorldObjectSystem;
class Duke3DEpisodeSystem;

/**
 * @brief Saves and restores the current Duke3D game state.
 */
class Duke3DSaveSystem final
{
public:
    /**
     * @brief Returns the current map name.
     * @param imports Engine services supplied when the game module starts.
     * @param path File path used by this operation.
     * @param mapName Name of the map to load or start.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool GetMapName(const BuildGameImports &imports, const std::string &path,
                     std::string &mapName, std::string *error = nullptr) const;
    bool Save(const BuildGameImports &imports,
              const Duke3DPlayerState &player,
              const Duke3DActorSystem &actors,
              const Duke3DWorldInteraction &interactions,
              const Duke3DPickupSystem &pickups,
              const Duke3DScriptRuntime &scripts,
              const Duke3DWorldSimulation &worldSimulation,
              const Duke3DWorldObjectSystem &worldObjects,
              const Duke3DEpisodeSystem &episode,
              const std::string &path,
              std::string *error = nullptr) const;

    bool Load(const BuildGameImports &imports,
              Duke3DPlayerState &player,
              Duke3DActorSystem &actors,
              Duke3DWorldInteraction &interactions,
              Duke3DPickupSystem &pickups,
              Duke3DScriptRuntime &scripts,
              Duke3DWorldSimulation &worldSimulation,
              Duke3DWorldObjectSystem &worldObjects,
              Duke3DEpisodeSystem &episode,
              const std::string &path,
              std::string *error = nullptr) const;
};
