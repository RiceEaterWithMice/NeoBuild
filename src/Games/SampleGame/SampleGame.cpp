/**
 * @file SampleGame.cpp
 * @brief Shows how a small game module uses the BuildGame SDK.
 */
#include <SDK/BuildGameSDK.h>

#include <iostream>
#include <cmath>
#include <memory>

/**
 * @brief Stores or manages the sample build game data used by this part of the project.
 */
class SampleBuildGame final : public BuildGame
{
public:
    bool Initialize(const BuildGameImports &imports) override
    {
        if (!imports.world || !imports.view || !imports.input)
            return false;

        imports_ = &imports;
        BuildWorld &world = *imports.world;
        world.Reset();

        BuildSector room;
        room.firstWall = 0;
        room.wallCount = 4;
        room.ceilingZ = -8192;
        room.floorZ = 8192;
        room.ceilingTexture = -1;
        room.floorTexture = -1;
        world.sectors.push_back(room);

        world.walls = {
            BuildWall{ -4096, -4096, 1 },
            BuildWall{  4096, -4096, 2 },
            BuildWall{  4096,  4096, 3 },
            BuildWall{ -4096,  4096, 0 }
        };

        BuildCamera camera;
        camera.position = { 0.0, 0.0, 0.0 };
        camera.angle = 0;
        camera.horizon = 100;
        camera.sector = 0;
        camera.fieldOfView = 90.0;
        imports.view->SetCamera(camera);

        std::cout << "SampleBuildGame " << Version << " initialized\n";
        return true;
    }

    void Shutdown() noexcept override
    {
        std::cout << "SampleBuildGame shutdown after " << updateCount_ << " updates\n";
        imports_ = nullptr;
    }

    void HandleInput(const BuildInputEvent &event) override
    {
        if (!imports_ || (event.type != BuildInputEventType::KeyDown &&
                          event.type != BuildInputEventType::KeyUp)) return;
        const bool pressed = event.type == BuildInputEventType::KeyDown;
        if (event.keyCode == 'w' || event.keyCode == 'W') moveForward_ = pressed;
        if (event.keyCode == 's' || event.keyCode == 'S') moveBackward_ = pressed;
        if (event.keyCode == 'a' || event.keyCode == 'A') turnLeft_ = pressed;
        if (event.keyCode == 'd' || event.keyCode == 'D') turnRight_ = pressed;
    }

    void FixedUpdate(double deltaSeconds) override
    {
        if (!imports_ || !imports_->world) return;
        BuildCamera &camera = imports_->world->camera;
        if (turnLeft_) camera.angle = (camera.angle + 12) & 2047;
        if (turnRight_) camera.angle = (camera.angle - 12) & 2047;

        const double angle = static_cast<double>(camera.angle) * (6.283185307179586 / 2048.0);
        const double distance = 1000.0 * deltaSeconds;
        const double direction = moveBackward_ ? -1.0 : (moveForward_ ? 1.0 : 0.0);
        camera.position.x += std::cos(angle) * distance * direction;
        camera.position.y += std::sin(angle) * distance * direction;
    }

    void Update(double deltaSeconds) override
    {
        (void)deltaSeconds;
        ++updateCount_;
    }

    void Render(const BuildGameFrameContext &context) override
    {
        if (!context.engine || !context.engine->view) return;
        context.engine->view->DrawText(16.0f, 16.0f,
            "BuildEngine game module - WASD to move, ESC to quit", 15, false);
        context.engine->view->DrawText(16.0f, 36.0f,
            "This code is running inside SampleBuildGame.dll", 11, true);
        context.engine->view->DrawLine(16.0f, 60.0f, 240.0f, 60.0f, 12, 2.0f);
    }

    void OnResize(std::uint32_t width, std::uint32_t height) override
    {
        (void)width;
        (void)height;
    }

private:
    static constexpr const char *Version = "1.0.0";
    const BuildGameImports *imports_ = nullptr;
    std::uint64_t updateCount_ = 0;
    bool moveForward_ = false;
    bool moveBackward_ = false;
    bool turnLeft_ = false;
    bool turnRight_ = false;
};

/**
 * @brief Creates the sample game object for the module loader.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static BuildGame *CreateSampleGame()
{
    return new SampleBuildGame();
}

/**
 * @brief Releases the sample game object created by the module loader.
 * @param game The game value used by this operation.
 */
static void DestroySampleGame(BuildGame *game)
{
    delete game;
}

static const BuildGameExports SampleGameExports = {
    BuildGameApiVersion,
    sizeof(BuildGameExports),
    "SampleBuildGame",
    "1.0.0",
    &CreateSampleGame,
    &DestroySampleGame
};

BUILD_GAME_ENTRY_POINT
{
    if (engineApiVersion != BuildGameApiVersion) return nullptr;
    return &SampleGameExports;
}
