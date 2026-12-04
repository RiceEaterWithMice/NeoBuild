/**
 * @file BasicEngine.cpp
 * @brief Shows how to start and use the shared engine without a game module.
 */
#include <Core/BuildEngine.h>

#include <iostream>

/**
 * @brief Starts the program and passes control to the selected application.
 */
int main()
{
    BuildEngine engine;
    if (!engine.Initialize())
    {
        std::cerr << "Failed to initialize BuildEngine\n";
        return 1;
    }

    const BuildEngineExports &api = engine.GetExports();
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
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
              /**
               * @brief Handles size for this part of NeoBuild.
               * @return The size value.
               */
              << api.world->sectors.size() << " sector(s) and "
              /**
               * @brief Handles size for this part of NeoBuild.
               * @return The size value.
               */
              << api.world->sprites.size() << " sprite(s)\n";
    return 0;
}
