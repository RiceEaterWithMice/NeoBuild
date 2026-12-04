/**
 * @file MyBuildGame.cpp
 * @brief Shows how a game module can implement the BuildGame interface.
 */
#include <SDK/BuildGameSDK.h>

#include <cstdint>
#include <iostream>

/**
 * @brief Stores or manages the my build game data used by this part of the project.
 */
class MyBuildGame final : public BuildGame
{
public:
    bool Initialize(const BuildGameImports &imports) override
    {
        if (!imports.world || !imports.view || !imports.input) return false;
        imports_ = &imports;

        BuildCamera camera;
        camera.position = { 0.0, 0.0, 0.0 };
        camera.angle = 0;
        camera.horizon = 100;
        camera.sector = -1;
        camera.fieldOfView = 90.0;
        imports.view->SetCamera(camera);

        std::cout << "MyBuildGame initialized\n";
        return true;
    }

    void Shutdown() noexcept override
    {
        std::cout << "MyBuildGame shutdown\n";
        imports_ = nullptr;
    }

    void HandleInput(const BuildInputEvent &event) override
    {
        if (event.type == BuildInputEventType::KeyDown && event.keyCode == 'q')
            quitRequested_ = true;
    }

    void Update(double deltaSeconds) override
    {
        (void)deltaSeconds;
    }

    void Render(const BuildGameFrameContext &context) override
    {
        if (!context.engine || !context.engine->view) return;

        context.engine->view->DrawText(
            16.0f, 16.0f,
            "MyBuildGame - replace this class with your gameplay",
            15, false);
        context.engine->view->DrawLine(
            16.0f, 44.0f, 360.0f, 44.0f, 12, 2.0f);

        if (quitRequested_) context.RequestQuit();
    }

private:
    const BuildGameImports *imports_ = nullptr;
    bool quitRequested_ = false;
};

/**
 * @brief Creates the game object returned to the host application.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static BuildGame *CreateGame()
{
    return new MyBuildGame();
}

/**
 * @brief Releases the game object owned by the host application.
 * @param game The game value used by this operation.
 */
static void DestroyGame(BuildGame *game)
{
    delete game;
}

static const BuildGameExports GameExports = {
    BuildGameApiVersion,
    sizeof(BuildGameExports),
    "MyBuildGame",
    "1.0.0",
    &CreateGame,
    &DestroyGame
};

BUILD_GAME_ENTRY_POINT
{
    if (engineApiVersion != BuildGameApiVersion) return nullptr;
    return &GameExports;
}
