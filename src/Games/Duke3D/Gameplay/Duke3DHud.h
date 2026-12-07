#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

#include <string>

class Duke3DWeaponSystem;

class Duke3DHud final
{
public:
    void Render(const BuildGameImports &imports,
                const Duke3DPlayerState &player,
                bool showAutomap,
                const std::string &message = {},
                const Duke3DWeaponSystem *weapons = nullptr,
                float damageFlash = 0.0f,
                std::uint8_t damageColor = 14,
                float paletteFlashAlpha = 0.0f,
                std::uint8_t paletteFlashRed = 0,
                std::uint8_t paletteFlashGreen = 0,
                std::uint8_t paletteFlashBlue = 0,
                std::int32_t tipTics = 0,
                std::int32_t tipTile = -1,
                std::int32_t kneeTics = 0,
                std::int32_t kneeTile = -1,
                std::int32_t messageTicsRemaining = 100) const;

private:
    void DrawQuote(const BuildGameImports &imports,
                   const std::string &message,
                   float scale,
                   float offsetX,
                   float offsetY,
                   std::int32_t messageTicsRemaining) const;
};
