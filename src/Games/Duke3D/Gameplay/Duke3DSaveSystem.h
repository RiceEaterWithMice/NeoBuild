#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

#include <string>

class Duke3DActorSystem;
class Duke3DWorldInteraction;
class Duke3DPickupSystem;
class Duke3DPlutoRuntime;
class Duke3DWorldSimulation;
class Duke3DWorldObjectSystem;
class Duke3DEpisodeSystem;
class Duke3DWeaponSystem;

class Duke3DSaveSystem final
{
public:
    bool GetMapName(const BuildGameImports &imports, const std::string &path,
                     std::string &mapName, std::string *error = nullptr) const;
    bool Save(const BuildGameImports &imports,
              const Duke3DPlayerState &player,
              const Duke3DActorSystem &actors,
              const Duke3DWorldInteraction &interactions,
              const Duke3DPickupSystem &pickups,
              const Duke3DPlutoRuntime &scripts,
              const Duke3DWorldSimulation &worldSimulation,
              const Duke3DWorldObjectSystem &worldObjects,
              const Duke3DEpisodeSystem &episode,
              const Duke3DWeaponSystem &weapons,
              const std::string &path,
              std::string *error = nullptr) const;

    bool Load(const BuildGameImports &imports,
              Duke3DPlayerState &player,
              Duke3DActorSystem &actors,
              Duke3DWorldInteraction &interactions,
              Duke3DPickupSystem &pickups,
              Duke3DPlutoRuntime &scripts,
              Duke3DWorldSimulation &worldSimulation,
              Duke3DWorldObjectSystem &worldObjects,
              Duke3DEpisodeSystem &episode,
              Duke3DWeaponSystem &weapons,
              const std::string &path,
              std::string *error = nullptr) const;
};
