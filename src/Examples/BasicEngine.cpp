/**
 * @file BasicEngine.cpp
 * @brief Shows how to create the engine, initialize its services and run without a game module.
 */
#include <Core/BuildEngine.h>

#include <iostream>

int main()
{
    BuildEngine engine;
    if (!engine.Initialize())
    {
        std::cerr << "Failed to initialize BuildEngine\n";
        return 1;
    }

    const BuildEngineExports &api = engine.GetExports();

    api.world->sectors.emplace_back();

    BuildSprite sprite;
    sprite.sector = 0;
    const std::int32_t spriteIndex = api.sprites->Create(sprite);
    if (spriteIndex < 0)
    {
        std::cerr << "Failed to create sprite\n";
        return 1;
    }

    std::cout << "BuildEngine initialized with "

              << api.world->sectors.size() << " sector(s) and "

              << api.world->sprites.size() << " sprite(s)\n";
    return 0;
}
