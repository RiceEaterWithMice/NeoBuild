#pragma once

#include "../../../SDK/BuildGame.h"

class KenBuildPlayerController;

class KenBuildHud final
{
public:
    void Render(const BuildGameImports &imports,
                const KenBuildPlayerController &player,
                bool showAutomap) const;
};
