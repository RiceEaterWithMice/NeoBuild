/**
 * @file Duke3DGameplayTests.cpp
 * @brief Checks Duke3D player movement, interactions and gameplay rules.
 */
#include "../Duke3DPlayerState.h"
#include "../Gameplay/Duke3DActorSystem.h"
#include "../Gameplay/Duke3DPickupSystem.h"
#include "../Gameplay/Duke3DPlayerController.h"
#include "../Gameplay/Duke3DTraversalSystem.h"
#include "../Gameplay/Duke3DWeaponSystem.h"
#include "../Gameplay/Duke3DWorldInteraction.h"
#include "../Gameplay/Duke3DWorldSimulation.h"
#include "../Gameplay/Duke3DWorldObjectSystem.h"
#include "../Gameplay/Duke3DEpisodeSystem.h"
#include "../Gameplay/Duke3DGameFlow.h"
#include "../Gameplay/Duke3DSettings.h"
#include "../Gameplay/Duke3DParentalLockSystem.h"
#include "../Gameplay/Duke3DMenuSystem.h"
#include "../Gameplay/Duke3DScriptRuntime.h"
#include "../Gameplay/Duke3DSaveSystem.h"
#include "../Gameplay/Duke3DSaveSlots.h"
#include "../Gameplay/Duke3DSpawnRules.h"
#include "../Gameplay/Duke3DMapEventSystem.h"
#include "../Gameplay/Duke3DSoundBank.h"
#include <Systems/BuildDemoSystem.h>
#include <Assets/BuildAssetManager.h>
#include <Core/BuildEngine.h>
#include <Core/BuildGameInterfaces.h>
#include <Core/BuildWorld.h>

#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <map>
#include <iostream>
#include <fstream>
#include <sstream>
#include <array>
#include <algorithm>
#include <memory>
#include <limits>

/**
 * @brief Handles require for this part of the game.
 * @param condition The condition value used by this operation.
 * @param message Text to show to the player.
 */
static void Require(bool condition, const char *message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

/**
 * @brief Stores or manages the recording game view data used by this part of the project.
 */
class RecordingGameView final : public BuildGameView
{
public:
    void SetCamera(const BuildCamera &camera) override { camera_ = camera; }
    const BuildCamera &GetCamera() const noexcept override { return camera_; }

    bool DrawLine(float, float, float, float, std::uint8_t, float) override
    {
        return true;
    }

    bool DrawText(float, float, std::string_view, std::uint8_t, bool) override
    {
        return true;
    }

    /**
     * @brief Stores or manages the tile draw data used by this part of the project.
     */
    struct TileDraw
    {
        std::uint32_t tile = 0;
        float centerX = 0.0f;
        float centerY = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
    };

    bool DrawRotatedTile(std::uint32_t tile, std::uint8_t, std::int8_t,
                         float centerX, float centerY, float width, float height,
                         float, bool, bool, bool) override
    {
        drawnTiles.push_back(tile);
        tileDraws.push_back({ tile, centerX, centerY, width, height });
        return true;
    }

    bool DrawAutomap(const BuildAutomapOptions &) override { return true; }

    std::vector<std::uint32_t> drawnTiles;
    std::vector<TileDraw> tileDraws;

private:
    BuildCamera camera_;
};

/**
 * @brief Handles make game imports for this part of the game.
 * @param engine The engine value used by this operation.
 * @return The make game imports value.
 */
static BuildGameImports MakeGameImports(const BuildEngineImports &engine)
{
    BuildGameImports imports;
    imports.world = engine.world;
    imports.fileSystem = engine.fileSystem;
    imports.geometry = engine.geometry;
    imports.sprites = engine.sprites;
    imports.view = engine.view;
    imports.input = engine.input;
    imports.console = engine.console;
    imports.audio = engine.audio;
    imports.demos = engine.demos;
    return imports;
}

/**
 * @brief Handles test player state for this part of the game.
 */
static void TestPlayerState()
{
    Duke3DPlayerState player;

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetHealth() == 100, "player starts with full health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetArmor() == 0, "player starts without armor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 48, "player starts with pistol ammunition");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.OwnsWeapon(Duke3DWeapon::Kick), "kick is available at the start");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.OwnsWeapon(Duke3DWeapon::Pistol), "pistol is available at the start");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.OwnsWeapon(Duke3DWeapon::Shotgun), "other weapons are locked at the start");

    /**
     * @brief Sets the armor to the value supplied by the caller.
     * @return The set armor value.
     */
    player.SetArmor(20);
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(10);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetArmor() == 15, "armor absorbs part of incoming damage");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetHealth() == 95, "remaining damage reduces health");

    /**
     * @brief Handles add health for this part of the game.
     * @return The add health value.
     */
    player.AddHealth(20);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetHealth() == 100, "health cannot exceed its limit");

    /**
     * @brief Handles add ammo for this part of the game.
     * @param Bullets The bullets value used by this operation.
     * @return The add ammo value.
     */
    player.AddAmmo(Duke3DAmmo::Bullets, 10);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 58, "ammunition can be collected");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.SpendAmmo(Duke3DAmmo::Bullets, 8), "ammunition can be spent");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 50, "spent ammunition is removed");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.SpendAmmo(Duke3DAmmo::Bullets, 500), "cannot spend ammunition that is not available");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param Shotgun The shotgun value used by this operation.
     * @return The unlock weapon value.
     */
    player.UnlockWeapon(Duke3DWeapon::Shotgun);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.SelectWeapon(Duke3DWeapon::Shotgun), "unlocked weapon can be selected");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetCurrentWeapon() == Duke3DWeapon::Shotgun, "selected weapon is stored");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.SelectWeapon(Duke3DWeapon::RPG), "locked weapon cannot be selected");

    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(30);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param Medkit The medkit value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::Medkit, 2);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::Medkit),
            "medkit can be used while health is below its limit");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetHealth() == 100, "medkit restores health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetInventoryCount(Duke3DInventoryItem::Medkit) == 1,
            "using a medkit consumes one item");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.UseInventoryItem(Duke3DInventoryItem::Medkit),
            "medkit is not consumed when health is already full");

    /**
     * @brief Handles add inventory for this part of the game.
     * @param Steroids The steroids value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::Steroids, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param Jetpack The jetpack value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::Jetpack, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param ScubaGear The scuba gear value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param NightVision The night vision value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::NightVision, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param ProtectiveBoots The protective boots value used by this operation.
     * @return The add inventory value.
     */
    player.AddInventory(Duke3DInventoryItem::ProtectiveBoots, 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::Steroids),
            "steroids can be activated");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMovementSpeedMultiplier() > 1.0,
            "steroids increase the movement speed setting");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "jetpack can be activated");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.HasJetpackActive(), "jetpack stays active for a limited time");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::ScubaGear) && player.HasScubaActive(),
            "scuba gear activates underwater movement support");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::NightVision) && player.HasNightVisionActive(),
            "night vision activates for a limited time");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseInventoryItem(Duke3DInventoryItem::ProtectiveBoots) && player.HasProtectiveBootsActive(),
            "protective boots activate for a limited time");
    /**
     * @brief Updates timed effects using the elapsed time.
     * @return The update timed effects value.
     */
    player.UpdateTimedEffects(31.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.HasSteroidsActive() && !player.HasJetpackActive() &&
            /**
             * @brief Handles has scuba active for this part of the game.
             * @return The has scuba active value.
             */
            !player.HasScubaActive() && !player.HasNightVisionActive() &&
            /**
             * @brief Handles has protective boots active for this part of the game.
             * @return The has protective boots active value.
             */
            !player.HasProtectiveBootsActive(),
            "all timed inventory effects expire");

    /**
     * @brief Sets the armor to the value supplied by the caller.
     * @return The set armor value.
     */
    player.SetArmor(40);
    const std::int32_t beforeFireDamage = player.GetHealth();
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(20, 0.1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetArmor() == 38 && player.GetHealth() == beforeFireDamage - 18,
            "damage model allows fire-like damage to bypass most armor");
}


/**
 * @brief Handles test traversal rules for this part of the game.
 */
static void TestTraversalRules()
{
    Duke3DTraversalSystem traversal;
    std::string error;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(traversal.LoadFromText(
        "water 1 -1 0.55 0.25\n"
        "ladder 2 7 720\n", &error),
        "traversal rules parse successfully");

    BuildSector water;
    water.lotag = 1;
    water.hitag = 99;
    Duke3DTraversalProfile profile = traversal.Resolve(water);
    /**
     * @brief Handles require for this part of the game.
     * @param onLadder The on ladder value used by this operation.
     * @return The require value.
     */
    Require(profile.underwater && !profile.onLadder,
            "water rule matches sector lotag and wildcard hitag");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(profile.horizontalScale - 0.55) < 0.001 &&
            std::abs(profile.gravityScale - 0.25) < 0.001,
            "water profile keeps configured movement and gravity values");

    BuildSector ladder;
    ladder.lotag = 2;
    ladder.hitag = 7;
    profile = traversal.Resolve(ladder);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(profile.onLadder && std::abs(profile.climbSpeed - 720.0) < 0.001,
            "ladder rule matches both sector tags");
    ladder.hitag = 8;
    /**
     * @brief Handles require for this part of the game.
     * @param onLadder The on ladder value used by this operation.
     * @return The require value.
     */
    Require(!traversal.Resolve(ladder).onLadder,
            "ladder rule does not match a different hitag");

    // Test the built-in tags after removing the custom lotag 1 water rule.
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    traversal.Shutdown();

    BuildSector stockWater;
    stockWater.lotag = 2;
    stockWater.hitag = 99;
    /**
     * @brief Handles require for this part of the game.
     * @param underwater The underwater value used by this operation.
     * @return The require value.
     */
    Require(traversal.Resolve(stockWater).underwater,
            "native lotag 2 sectors are recognized as underwater without custom rules");

    BuildSector stockShallowWater;
    stockShallowWater.lotag = 1;
    stockShallowWater.hitag = 99;
    /**
     * @brief Handles require for this part of the game.
     * @param underwater The underwater value used by this operation.
     * @return The require value.
     */
    Require(!traversal.Resolve(stockShallowWater).underwater,
            "native lotag 1 shallow-water sectors are distinct from underwater sectors");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!traversal.LoadFromText("water 1 -1 2.0 0.5\n", &error),
            "traversal rejects a movement scale above one");
}

/**
 * @brief Handles test player movement for this part of the game.
 */
static void TestPlayerMovement()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for movement test");

    BuildWorld &world = engine.GetWorld();
    BuildSector room;
    room.firstWall = 0;
    room.wallCount = 4;
    room.ceilingZ = -32768;
    room.floorZ = 8192;
    /**
     * @brief Handles push_back for this part of the game.
     * @param room The room value used by this operation.
     * @return The push_back value.
     */
    world.sectors.push_back(room);
    world.walls = {
        BuildWall{ -4096, -4096, 1 },
        BuildWall{  4096, -4096, 2 },
        BuildWall{  4096,  4096, 3 },
        BuildWall{ -4096,  4096, 0 }
    };
    world.camera.position = { 0.0, 0.0, -1536.0 };
    world.camera.sector = 0;
    world.camera.angle = 0;

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player controller initializes");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        /**
         * @brief Handles the input event received from the host.
         * @param event Input event received from the host.
         * @return The handle input value.
         */
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 30.0);
    };

    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double walkingDistance = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(walkingDistance > 0.0,
            "forward input accelerates the player at the original 30 Hz physics rate");

    // Releasing movement input should not stop the player in a single frame.
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    const double positionAtRelease = world.camera.position.x;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double firstDrift = world.camera.position.x - positionAtRelease;
    const double positionAfterFirstDrift = world.camera.position.x;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double secondDrift = world.camera.position.x - positionAfterFirstDrift;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(firstDrift > 0.0 && secondDrift > 0.0 && secondDrift < firstDrift,
            "horizontal momentum continues after release and decays under friction");

    // Focus loss clears held input but keeps the existing momentum under friction.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    BuildInputEvent focusLost;
    focusLost.type = BuildInputEventType::FocusLost;
    /**
     * @brief Handles the input event received from the host.
     * @param focusLost The focus lost value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(focusLost);
    const double positionAtFocusLoss = world.camera.position.x;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double focusLossDrift = world.camera.position.x - positionAtFocusLoss;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(focusLossDrift > 0.0,
            "focus loss clears movement input without discarding physical momentum");
    for (int index = 0; index < 80; ++index) tick();
    const double settledPosition = world.camera.position.x;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.x - settledPosition) < 0.001,
            "ground friction eventually brings the player to rest");

    // Forward and sideways inputs remain independent, so diagonal travel is faster.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(false, 2.0, false, 1);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double forwardOnlyDistance = world.camera.position.x;

    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Handles send key for this part of the game.
     * @param D The d value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double diagonalDistance = std::hypot(
        world.camera.position.x, world.camera.position.y);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(diagonalDistance > forwardOnlyDistance * 1.3,
            "diagonal movement keeps independent forward and sideways input");

    // Grounded crouching uses the stronger original friction value.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, 2048.0 }, 0, 0);
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double crouchedDistance = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(crouchedDistance < forwardOnlyDistance,
            "grounded crouching applies its stronger horizontal friction");

    // Underwater movement uses the original underwater friction modifier.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    Duke3DTraversalProfile underwaterProfile;
    underwaterProfile.underwater = true;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @param underwaterProfile The underwater profile value used by this operation.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(underwaterProfile);
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    for (int index = 0; index < 10; ++index) tick();
    const double underwaterDistance = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(underwaterDistance < forwardOnlyDistance,
            "underwater movement applies its separate horizontal friction");

    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);

    // Running doubles input thrust. The comparison starts from the same location.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(false, 2.0, false, 1);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double walkingReference = world.camera.position.x;

    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(true, 2.0, false, 1);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double runningReference = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(runningReference > walkingReference * 1.9,
            "run mode applies twice the normal horizontal movement thrust");

    // Holding Run while always-run is enabled must not turn running off.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(true, 2.0, false, 1);
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftShift The left shift value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftShift, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double alwaysRunWithRunKeyReference = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(alwaysRunWithRunKeyReference - runningReference) < 0.01,
            "always-run and the Run key combine with original OR semantics");
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftShift The left shift value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftShift, BuildInputEventType::KeyUp);

    // The internal 30 Hz movement clock must give the same result at 30 and 60 FPS.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(false, 2.0, false, 1);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double thirtyFpsPosition = world.camera.position.x;

    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 20; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 60.0);
    const double sixtyFpsPosition = world.camera.position.x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(thirtyFpsPosition - sixtyFpsPosition) < 0.01,
            "horizontal movement is independent of render frame rate");

    /**
     * @brief Handles the input event received from the host.
     * @param focusLost The focus lost value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(focusLost);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double floorPosition = world.camera.position.z;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded(),
            "the player settles onto the floor before the jump test");

    // The original jump is a timed sine arc, not a one-frame velocity impulse.
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    for (int index = 0; index < 12; ++index) tick();
    const double jumpHeight = floorPosition - world.camera.position.z;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(jumpHeight > 5000.0,
            "the original jump counter drives a multi-tic upward arc after the button is released");

    for (int index = 0; index < 60 && !player.IsGrounded(); ++index) tick();
    for (int index = 0; index < 10; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded() &&
            std::abs(world.camera.position.z - floorPosition) < 512.0,
            "jump gravity returns the player to the floor");

    // A ceiling less than 56 BUILD units above the floor blocks jumping.
    const std::int32_t originalCeiling = world.sectors[0].ceilingZ;
    world.sectors[0].ceilingZ = world.sectors[0].floorZ - (55 * 256);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double blockedJumpStart = world.camera.position.z;
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    for (int index = 0; index < 8; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - blockedJumpStart) < 512.0,
            "the original minimum ceiling clearance prevents jumping");
    world.sectors[0].ceilingZ = originalCeiling;

    // The same jump must produce the same fixed-tic result at different render rates.
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    for (int index = 0; index < 12; ++index) tick();
    const double thirtyFpsJumpPosition = world.camera.position.z;
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    for (int index = 0; index < 24; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 60.0);
    const double sixtyFpsJumpPosition = world.camera.position.z;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(thirtyFpsJumpPosition - sixtyFpsJumpPosition) < 0.01,
            "vertical jump and gravity are independent of render frame rate");
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    // A long fall reaches the original hard-landing state instead of stopping instantly.
    world.sectors[0].ceilingZ = -100000;
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -90000.0 }, 0, 0);
    const double landingFloorLimit = world.sectors[0].floorZ - (40.0 * 256.0);
    for (int index = 0;
         index < 70 && world.camera.position.z < landingFloorLimit; ++index)
        /**
         * @brief Handles tick for this part of the game.
         * @return The tick value.
         */
        tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!player.IsGrounded() && world.camera.position.z >= landingFloorLimit,
            "fall test reaches the floor contact tic before landing is resolved");

    // The original resolves landing before horizontal input on the same tic.
    const double landingPositionX = world.camera.position.x;
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded() && player.GetHardLandingCounter() > 0,
            "a long fall enters the original hard-landing state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.x - landingPositionX) < 0.001,
            "hard landing blocks horizontal movement on the landing tic");
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    const double positionDuringHardLanding = world.camera.position.x;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.x - positionDuringHardLanding) < 0.001,
            "hard landing keeps horizontal movement locked while its counter remains active");

    // Shallow water suppresses the hard-landing reaction at the water surface.
    world.sectors[0].lotag = 1;
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -90000.0 }, 0, 0);
    for (int index = 0; index < 70 && !player.IsGrounded(); ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded() && player.GetHardLandingCounter() == 0,
            "near-surface shallow-water landings do not create a hard-landing movement lock");
    world.sectors[0].lotag = 0;

    world.sectors[0].ceilingZ = originalCeiling;
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    for (int index = 0; index < 8; ++index) tick();

    /**
     * @brief Handles damage for this part of the game.
     * @param Electric The electric value used by this operation.
     * @return The damage value.
     */
    player.Damage(12, Duke3DDamageType::Electric);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetDamageFlashAlpha() > 0.9f && player.GetDamageFlashColor() == 10,
            "electric damage starts a distinct HUD feedback flash");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(0.1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetDamageFlashAlpha() < 0.5f,
            "damage feedback fades over time");

    const auto press = [&player](BuildKey key)
    {
        BuildInputEvent event;
        event.type = BuildInputEventType::KeyDown;
        event.key = key;
        /**
         * @brief Handles the input event received from the host.
         * @param event Input event received from the host.
         * @return The handle input value.
         */
        player.HandleInput(event);
    };
    /**
     * @brief Handles press for this part of the game.
     * @param Space The space value used by this operation.
     * @return The press value.
     */
    press(BuildKey::Space);
    /**
     * @brief Handles press for this part of the game.
     * @param PageUp The page up value used by this operation.
     * @return The press value.
     */
    press(BuildKey::PageUp);
    /**
     * @brief Handles press for this part of the game.
     * @param I The i value used by this operation.
     * @return The press value.
     */
    press(BuildKey::I);
    /**
     * @brief Handles press for this part of the game.
     * @param Home The home value used by this operation.
     * @return The press value.
     */
    press(BuildKey::Home);
    /**
     * @brief Handles press for this part of the game.
     * @param H The h value used by this operation.
     * @return The press value.
     */
    press(BuildKey::H);
    /**
     * @brief Handles press for this part of the game.
     * @param B The b value used by this operation.
     * @return The press value.
     */
    press(BuildKey::B);
    /**
     * @brief Handles press for this part of the game.
     * @param K The k value used by this operation.
     * @return The press value.
     */
    press(BuildKey::K);
    /**
     * @brief Handles press for this part of the game.
     * @param J The j value used by this operation.
     * @return The press value.
     */
    press(BuildKey::J);
    /**
     * @brief Handles press for this part of the game.
     * @param N The n value used by this operation.
     * @return The press value.
     */
    press(BuildKey::N);
    /**
     * @brief Handles press for this part of the game.
     * @param Backspace The backspace value used by this operation.
     * @return The press value.
     */
    press(BuildKey::Backspace);
    /**
     * @brief Handles press for this part of the game.
     * @param E The e value used by this operation.
     * @return The press value.
     */
    press(BuildKey::E);
    /**
     * @brief Handles press for this part of the game.
     * @param V The v value used by this operation.
     * @return The press value.
     */
    press(BuildKey::V);
    const std::uint32_t dmoActions = player.GetDmoActionBits(true);
    const std::uint32_t expectedDmoActions =
        (1u << 0) | (1u << 2) | (1u << 3) | (1u << 13) | (1u << 18) |
        (1u << 19) | (1u << 20) | (1u << 22) | (1u << 25) | (1u << 27) |
        (1u << 28) | (1u << 29) | (1u << 30);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((dmoActions & expectedDmoActions) == expectedDmoActions,
            "player controls serialize the original DMO action-mask bit positions");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles build test room for this part of the game.
 * @param world Map and world data used by this operation.
 */
static void BuildTestRoom(BuildWorld &world)
{
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.sectors.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.walls.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.sprites.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.tiles.clear();

    BuildSector room;
    room.firstWall = 0;
    room.wallCount = 4;
    room.ceilingZ = -8192;
    room.floorZ = 8192;
    /**
     * @brief Handles push_back for this part of the game.
     * @param room The room value used by this operation.
     * @return The push_back value.
     */
    world.sectors.push_back(room);
    world.walls = {
        BuildWall{ -4096, -4096, 1 },
        BuildWall{  4096, -4096, 2 },
        BuildWall{  4096,  4096, 3 },
        BuildWall{ -4096,  4096, 0 }
    };
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.tiles.resize(2);
    for (BuildTile &tile : world.tiles)
    {
        tile.width = 64;
        tile.height = 128;
    }
    world.camera.position = { 0.0, 0.0, -1536.0 };
    world.camera.sector = 0;
    world.camera.angle = 0;
    world.camera.horizon = 100;
}

/**
 * @brief Handles test player special traversal physics for this part of the game.
 */
static void TestPlayerSpecialTraversalPhysics()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless traversal test disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for special traversal tests");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.sectors[0].ceilingZ = -32768;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for traversal physics");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        /**
         * @brief Handles the input event received from the host.
         * @param event Input event received from the host.
         * @return The handle input value.
         */
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 30.0);
    };

    world.sectors[0].lotag = 2;
    Duke3DTraversalProfile waterProfile;
    waterProfile.underwater = true;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @param waterProfile The water profile value used by this operation.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(waterProfile);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);

    const double startWaterZ = world.camera.position.z;
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (startWaterZ - 348.0)) < 0.001,
            "underwater ascent uses the original 348-unit per-tic impulse");
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (startWaterZ - 348.0 - 92.0)) < 0.001,
            "underwater vertical momentum slows by 256 units when input is released");
    const double settledWaterZ = world.camera.position.z;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - settledWaterZ) < 0.001,
            "underwater vertical momentum stops without adding gravity");

    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    const double beforeDive = world.camera.position.z;
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (beforeDive + 348.0)) < 0.001,
            "underwater descent uses the original 348-unit per-tic impulse");
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAirTicksRemaining() == Duke3DPlayerState::StartingAirTicks - 5,
            "oxygen is counted in fixed player tics while underwater");

    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.UseSelectedInventoryItem() == false,
            "unselected scuba gear is not used by the inventory action");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ScubaGear),
            "scuba gear can be activated before entering water");
    const double scubaBeforeUse = player.GetState().GetScubaRemaining();
    const std::int32_t airBeforeScubaUse = player.GetState().GetAirTicksRemaining();
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetScubaRemaining() < scubaBeforeUse &&
            std::abs((scubaBeforeUse - player.GetState().GetScubaRemaining()) -
                     (1.0 / 30.0)) < 0.001,
            "scuba supply is consumed at the player physics tick rate");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAirTicksRemaining() == airBeforeScubaUse,
            "active scuba gear pauses the underwater air timer");

    world.sectors[0].lotag = 0;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    const double scubaBeforeLeavingWater = player.GetState().GetScubaRemaining();
    for (int index = 0; index < 30; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(player.GetState().GetScubaRemaining() - scubaBeforeLeavingWater) < 0.001,
            "scuba supply is not consumed while the player is outside water");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAirTicksRemaining() == Duke3DPlayerState::StartingAirTicks,
            "leaving water restores the original air supply");

    world.sectors[0].lotag = 2;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @param waterProfile The water profile value used by this operation.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(waterProfile);
    for (int index = 0; index < 30; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs((scubaBeforeLeavingWater - player.GetState().GetScubaRemaining()) -
                     1.0) < 0.001,
            "scuba supply resumes draining after the player re-enters water");

    Duke3DPlayerController drowningPlayer;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drowningPlayer.Initialize(imports), "second player initializes for drowning test");
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @param waterProfile The water profile value used by this operation.
     * @return The set traversal profile value.
     */
    drowningPlayer.SetTraversalProfile(waterProfile);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    drowningPlayer.TeleportTo({ 512.0, 0.0, -1536.0 }, 0, 0);
    for (std::int32_t index = 0;
         index < Duke3DPlayerState::StartingAirTicks + 8; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        drowningPlayer.FixedUpdate(1.0 / 30.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drowningPlayer.GetState().GetAirTicksRemaining() == 0 &&
            /**
             * @brief Returns the current game state.
             * @return The get state value.
             */
            drowningPlayer.GetState().GetHealth() == 99,
            "drowning begins after the 15-by-26-tic air supply and applies one health per eight tics");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    drowningPlayer.Shutdown();

    world.sectors[0].lotag = 0;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -15000.0 }, 0, 0);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Jetpack, 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "jetpack can be activated for vertical ramp testing");
    const double jetpackStartZ = world.camera.position.z;
    for (int index = 0; index < 3; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z -
                     (jetpackStartZ - (128.0 + 256.0 + 384.0))) < 0.001,
            "jetpack startup accelerates upward by 128 BUILD units per startup tic");
    for (int index = 3; index < 11; ++index) tick();
    const double jetpackRampEndZ = world.camera.position.z;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(jetpackRampEndZ - (jetpackStartZ - 8448.0)) < 0.001 &&
            /**
             * @brief Returns the current game state.
             * @return The get state value.
             */
            player.GetState().GetJetpackStartupTic() == 11,
            "jetpack startup reaches the original 11-tic ramp");
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - jetpackRampEndZ) < 0.001,
            "jetpack startup stops adding lift after its 11th tic");

    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (jetpackRampEndZ - 2048.0)) < 0.001,
            "jetpack ascent input applies the original vertical step");
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - jetpackRampEndZ) < 0.001,
            "jetpack descent input applies the matching downward step");
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);

    world.sectors[0].lotag = 2;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @param waterProfile The water profile value used by this operation.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(waterProfile);
    const double jetpackUnderwaterStart = world.camera.position.z;
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (jetpackUnderwaterStart - 348.0)) < 0.001,
            "native underwater movement takes priority over an active jetpack");
    /**
     * @brief Handles send key for this part of the game.
     * @param Space The space value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    world.sectors[0].lotag = 0;
    /**
     * @brief Sets the traversal profile to the value supplied by the caller.
     * @return The set traversal profile value.
     */
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().UpdateTimedEffects(121.0, false);
    /**
     * @brief Handles teleport to for this part of the game.
     * @return The teleport to value.
     */
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded(), "player returns to the floor before crouch testing");
    const double standingZ = world.camera.position.z;
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    for (int index = 0; index < 8; ++index) tick();
    const double crouchedZ = world.camera.position.z;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(crouchedZ > standingZ + 4000.0,
            "grounded crouching moves the player position down instead of shrinking the collision body");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!world.sprites.empty() &&
            std::abs(world.sprites[0].position.z - world.camera.position.z -
                     38.0 * 256.0) < 0.001,
            "crouching keeps the original full player sprite height");
    /**
     * @brief Handles send key for this part of the game.
     * @param LeftControl The left control value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.camera.position.z < crouchedZ,
            "releasing crouch lets the original floor correction restore standing height");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}


/**
 * @brief Handles test player fall reactions for this part of the game.
 */
static void TestPlayerFallReactions()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless fall test disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for fall reaction tests");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.sectors[0].ceilingZ = -200000;
    const BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for fall reaction tests");
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().SetArmor(50);

    const auto tick = [&player]()
    {
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 30.0);
    };
    const std::int64_t floorLimit =
        static_cast<std::int64_t>(world.sectors[0].floorZ) - 40 * 256;
    const double shortFallStart = static_cast<double>(floorLimit - 65600);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 0.0, 0.0, shortFallStart }, 0, 0),
            "player starts at the measured short-fall height");
    for (int index = 0; index < 40; ++index) tick();

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetFallingCounter() == 10,
            "fall counter advances only after the original vertical speed threshold");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() >= 90 &&
            /**
             * @brief Returns the current game state.
             * @return The get state value.
             */
            player.GetState().GetHealth() <= 93,
            "landing after ten falling tics applies the original randomized damage range");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetArmor() == 50,
            "fall damage bypasses armor as it does in Atomic");
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetHardLandingCounter() > 0,
            "the original landing speed also starts the horizontal movement lock");

    world.sectors[0].ceilingZ = -500000;
    const double quickFallStart = static_cast<double>(floorLimit - 400000);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 0.0, 0.0, quickFallStart }, 0, 0),
            "player starts a fall beyond the quick-kill threshold");
    for (int index = 0; index < 120 && player.GetState().GetHealth() > 0; ++index)
        /**
         * @brief Handles tick for this part of the game.
         * @return The tick value.
         */
        tick();

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 0,
            "falling counter above 62 triggers the original quick-kill");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((world.sprites[0].flags & 0x8000u) != 0,
            "quick-kill hides the player sprite");
    const BuildVector3 deadPosition = world.camera.position;

    BuildInputEvent move;
    move.type = BuildInputEventType::KeyDown;
    move.key = BuildKey::W;
    /**
     * @brief Handles the input event received from the host.
     * @param move The move value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(move);
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    BuildDmoInput demoMove;
    demoMove.forward = 100;
    /**
     * @brief Applies dmo input to the current object or world.
     * @param demoMove The demo move value used by this operation.
     * @return The apply dmo input value.
     */
    player.ApplyDmoInput(demoMove, 1.0 / 30.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.x - deadPosition.x) < 0.001 &&
            std::abs(world.camera.position.y - deadPosition.y) < 0.001 &&
            std::abs(world.camera.position.z - deadPosition.z) < 0.001,
            "dead players cannot move from keyboard, fixed updates or DMO input");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Respawn(), "player can respawn after quick-kill");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 100 &&
            /**
             * @brief Returns the current game state.
             * @return The get state value.
             */
            player.GetState().GetArmor() == 0,
            "respawn restores full health and clears armor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetFallingCounter() == 0 &&
            /**
             * @brief Returns the current hard landing counter.
             * @return The get hard landing counter value.
             */
            player.GetHardLandingCounter() == 0,
            "respawn clears the fall and hard-landing movement state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((world.sprites[0].flags & 0x8000u) == 0,
            "respawn makes the player sprite visible again");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();

    BuildEngine actorEngine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actorEngine.ConfigureRenderer(nullptr),
            "headless actor knockback test disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actorEngine.Initialize(),
            "engine initializes for hostile floor-sprite knockback tests");
    BuildWorld &actorWorld = actorEngine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param actorWorld The actor world value used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(actorWorld);
    BuildGameImports actorImports = MakeGameImports(actorEngine.GetImports());

    BuildSprite enemy;
    enemy.position = { 200.0, 0.0, 7900.0 };
    enemy.sector = 0;
    enemy.status = 1;
    enemy.texture = 1680;
    enemy.flags = 1;
    enemy.xRepeat = 24;
    enemy.yRepeat = 32;
    enemy.clipDistance = 32;
    const std::int32_t enemyIndex = actorImports.sprites->Create(enemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(enemyIndex >= 0, "test floor enemy is created");

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(actorImports),
            "actor system initializes and discovers the floor enemy");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.IsActor(static_cast<std::size_t>(enemyIndex)) &&
            /**
             * @brief Returns the current health.
             * @return The get health value.
             */
            actors.GetHealth(static_cast<std::size_t>(enemyIndex)) > 0,
            "floor enemy is registered as a living badguy");

    Duke3DPlayerController actorPlayer;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actorPlayer.Initialize(actorImports),
            "player initializes for hostile floor-sprite knockback");
    /**
     * @brief Sets the actor system to the value supplied by the caller.
     * @param actors Actor system used for sprite movement checks.
     * @return The set actor system value.
     */
    actorPlayer.SetActorSystem(&actors);

    const double startX = actorWorld.camera.position.x;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    actorPlayer.FixedUpdate(1.0 / 30.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(actorWorld.camera.position.x - startX) < 0.001,
            "small enemies do not trigger the original floor-sprite knockback");

    /**
     * @brief Handles get for this part of the game.
     * @return The get value.
     */
    actorImports.sprites->Get(static_cast<std::size_t>(enemyIndex))->xRepeat = 25;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actorPlayer.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0),
            "player is repositioned under the larger enemy");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    actorPlayer.FixedUpdate(1.0 / 30.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actorWorld.camera.position.x < -1.0,
            "a living enemy wider than 24 repeats pushes the player away from its floor sprite");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actorPlayer.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actorEngine.Shutdown();
}

/**
 * @brief Handles test player collision and geometry for this part of the game.
 */
static void TestPlayerCollisionAndGeometry()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless collision test disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for player collision tests");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.sectors.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.walls.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.sprites.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.tiles.clear();

    BuildSector first;
    first.firstWall = 0;
    first.wallCount = 4;
    first.ceilingZ = -32768;
    first.floorZ = 8192;
    BuildSector second = first;
    second.firstWall = 4;
    world.sectors = { first, second };

    BuildWall portal0; portal0.x = 0; portal0.y = 0; portal0.point2 = 1;
    BuildWall portal1; portal1.x = 1024; portal1.y = 0; portal1.point2 = 2;
    portal1.nextWall = 7; portal1.nextSector = 1;
    BuildWall portal2; portal2.x = 1024; portal2.y = 1024; portal2.point2 = 3;
    BuildWall portal3; portal3.x = 0; portal3.y = 1024; portal3.point2 = 0;
    BuildWall portal4; portal4.x = 1024; portal4.y = 0; portal4.point2 = 5;
    BuildWall portal5; portal5.x = 4096; portal5.y = 0; portal5.point2 = 6;
    BuildWall portal6; portal6.x = 4096; portal6.y = 1024; portal6.point2 = 7;
    BuildWall portal7; portal7.x = 1024; portal7.y = 1024; portal7.point2 = 4;
    portal7.nextWall = 1; portal7.nextSector = 0;
    world.walls = {
        portal0, portal1, portal2, portal3,
        portal4, portal5, portal6, portal7
    };
    world.camera.position = { 512.0, 512.0, -2048.0 };
    world.camera.sector = 0;
    world.camera.angle = 0;

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for portal movement");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        /**
         * @brief Handles the input event received from the host.
         * @param event Input event received from the host.
         * @return The handle input value.
         */
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        player.FixedUpdate(1.0 / 30.0);
    };

    // A small floor rise is a walkable step and the player sprite follows the portal.
    world.sectors[1].floorZ = 6144;
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 1,
            "player crosses a connected portal with a walkable floor step");
    // Vertical movement runs before horizontal portal crossing in the original tic.
    for (int index = 0; index < 8; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.camera.position.z < -2048.0,
            "player height follows the raised sector floor after entering the portal");
    bool playerSpriteMoved = false;
    for (const BuildSprite &sprite : world.sprites)
        if (sprite.status == 10 && sprite.sector == 1)
            playerSpriteMoved = true;
    /**
     * @brief Handles require for this part of the game.
     * @param playerSpriteMoved The player sprite moved value used by this operation.
     * @return The require value.
     */
    Require(playerSpriteMoved,
            "player sprite sector follows the camera through a portal");

    // A step that exceeds the original available floor clearance blocks the portal.
    world.sectors[1].floorZ = 0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the first sector before the high-step test");
    for (int index = 0; index < 16; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 0 && world.camera.position.x < 900.0,
            "an excessive step-up is blocked by the portal floor clearance");

    // A lower floor is a walkable step down; gravity follows it after crossing.
    world.sectors[1].floorZ = 10240;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the first sector before the step-down test");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 1,
            "player crosses a portal onto a lower floor");
    const double stepDownStartZ = world.camera.position.z;
    // Leave the old portal floor outside GetZRange's broad neighboring-sector search.
    for (int index = 0; index < 80; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 1 && world.camera.position.z > stepDownStartZ,
            "vertical movement follows the lower floor after clearing the portal range");

    // Lotag 1 only uses the shallow-water clearance near its surface.
    world.sectors[0].lotag = 1;
    world.sectors[0].floorZ = 8192;
    world.sectors[1].floorZ = 2048;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the shallow-water sector");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 1,
            "near-surface shallow water uses the original four-unit portal clearance");

    // Farther than PHEIGHT + 16 units, lotag 1 uses normal floor clearance.
    world.sectors[0].floorZ = 8192;
    world.sectors[1].floorZ = 8192 - (40 * 256);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, 8192.0 - (55 * 256) }, 0, 0),
            "player returns to lotag-1 water for the deep-water test");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @param sector Index of the map sector for this position.
     * @return The require value.
     */
    Require(world.camera.sector == 0,
            "deep lotag-1 sectors use normal twenty-unit clearance rather than shallow-water clearance");

    // A floor-aligned cstat 33 sprite is a bridge, not a water floor or a blocking wall.
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    /**
     * @brief Handles assign for this part of the game.
     * @return The assign value.
     */
    world.sectors.assign(1, BuildSector{});
    world.sectors[0].firstWall = 0;
    world.sectors[0].wallCount = 4;
    world.sectors[0].ceilingZ = -32768;
    world.sectors[0].floorZ = 16384;
    world.sectors[0].lotag = 1;
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 1024, 0, 2 },
        BuildWall{ 1024, 1024, 3 },
        BuildWall{ 0, 1024, 0 }
    };
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.tiles.resize(1);
    world.tiles[0].width = 64;
    world.tiles[0].height = 128;
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.sprites.resize(1);
    BuildSprite bridge;
    bridge.position = { 512.0, 512.0, 8192.0 };
    bridge.sector = 0;
    bridge.status = 1;
    bridge.texture = 0;
    bridge.flags = 33;
    bridge.xRepeat = 32;
    bridge.yRepeat = 32;
    bridge.clipDistance = 0;
    /**
     * @brief Handles push_back for this part of the game.
     * @param bridge The bridge value used by this operation.
     * @return The push_back value.
     */
    world.sprites.push_back(bridge);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player starts above the sprite bridge");
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.IsGrounded() && std::abs(world.camera.position.z + 2048.0) < 512.0,
            "sprite bridge supplies a walkable floor and overrides the sector water tag");

    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.sprites.resize(1); // Keep the player sprite and remove the test bridge.
    // Contact with a wall removes only the movement into it, preserving wall sliding.
    /**
     * @brief Handles assign for this part of the game.
     * @return The assign value.
     */
    world.sectors.assign(1, BuildSector{});
    world.sectors[0].firstWall = 0;
    world.sectors[0].wallCount = 4;
    world.sectors[0].ceilingZ = -32768;
    world.sectors[0].floorZ = 8192;
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 1024, 0, 2 },
        BuildWall{ 1024, 2048, 3 },
        BuildWall{ 0, 2048, 0 }
    };
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 500.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the collision room");
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    /**
     * @brief Handles send key for this part of the game.
     * @param D The d value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 16; ++index) tick();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.camera.position.x > 700.0 && world.camera.position.x <= 861.0 &&
            world.camera.position.y > 700.0,
            "wall collision blocks forward motion while preserving the tangent slide");
    /**
     * @brief Handles send key for this part of the game.
     * @param W The w value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    /**
     * @brief Handles send key for this part of the game.
     * @param D The d value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::D, BuildInputEventType::KeyUp);

    // Walking up a slope keeps the camera at the original player floor offset.
    world.sectors[0].floorFlags = 2;
    world.sectors[0].floorSlope = 256;
    const double startFloor = imports.geometry->GetFloorZ(0, 512.0, 512.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, startFloor - 40.0 * 256.0 }, 0, 0),
            "player starts on the sloped floor");
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    /**
     * @brief Handles send key for this part of the game.
     * @param D The d value used by this operation.
     * @param KeyDown The key down value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 8; ++index) tick();
    const double slopeFloor = imports.geometry->GetFloorZ(
        0, world.camera.position.x, world.camera.position.y);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(slopeFloor - startFloor) > 2.0,
            "horizontal travel changes the sampled sloped-floor height");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::abs(world.camera.position.z - (slopeFloor - 40.0 * 256.0)) < 512.0,
            "vertical physics follows the actual sloped floor height");
    /**
     * @brief Handles send key for this part of the game.
     * @param D The d value used by this operation.
     * @param KeyUp The key up value used by this operation.
     * @return The send key value.
     */
    sendKey(BuildKey::D, BuildInputEventType::KeyUp);

    // Moving floor geometry is re-queried and pushes a grounded player with it.
    world.sectors[0].floorFlags = 0;
    world.sectors[0].floorSlope = 0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo({ 512.0, 512.0, 8192.0 - 40.0 * 256.0 }, 0, 0),
            "player returns to the flat floor before the moving-sector test");
    /**
     * @brief Handles tick for this part of the game.
     * @return The tick value.
     */
    tick();
    const double oldFloorPosition = world.camera.position.z;
    world.sectors[0].floorZ -= 2048;
    for (int index = 0; index < 8; ++index) tick();
    const double expectedFloorPosition = world.sectors[0].floorZ - 40.0 * 256.0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.camera.position.z < oldFloorPosition - 1024.0 &&
            std::abs(world.camera.position.z - expectedFloorPosition) < 512.0,
            "a moving sector floor cannot rise through a grounded player");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test actors weapons and pickups for this part of the game.
 */
static void TestActorsWeaponsAndPickups()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for gameplay systems test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite enemy;
    enemy.position = { 800.0, 0.0, 8192.0 };
    enemy.sector = 0;
    enemy.status = 1;
    enemy.texture = 0;
    enemy.flags = 1;
    enemy.xRepeat = 16;
    enemy.yRepeat = 32;
    enemy.clipDistance = 64;
    const std::int32_t enemyIndex = imports.sprites->Create(enemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(enemyIndex >= 0, "test enemy sprite is created");

    BuildSprite healthPickup;
    healthPickup.position = { 48.0, 0.0, 8192.0 };
    healthPickup.sector = 0;
    healthPickup.status = 1;
    healthPickup.texture = 1;
    healthPickup.xRepeat = 16;
    healthPickup.yRepeat = 16;
    const std::int32_t pickupIndex = imports.sprites->Create(healthPickup);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickupIndex >= 0, "test health pickup is created");

    BuildSprite inventoryPickup;
    inventoryPickup.position = { 72.0, 0.0, 8192.0 };
    inventoryPickup.sector = 0;
    inventoryPickup.status = 1;
    inventoryPickup.texture = 2;
    inventoryPickup.xRepeat = 16;
    inventoryPickup.yRepeat = 16;
    const std::int32_t inventoryPickupIndex = imports.sprites->Create(inventoryPickup);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(inventoryPickupIndex >= 0, "test inventory pickup is created");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player controller initializes for gameplay systems");
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(25);

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes");
    Duke3DActorDefinition enemyDefinition;
    enemyDefinition.tile = 0;
    enemyDefinition.health = 40;
    enemyDefinition.moveSpeed = 0.0;
    enemyDefinition.contactDamage = 0;
    enemyDefinition.attackRange = 96.0;
    enemyDefinition.collisionRadius = 128.0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(enemyDefinition), "actor definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 1, "map sprite is registered as an actor");

    Duke3DPickupSystem pickups;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.Initialize(imports), "pickup system initializes");
    Duke3DPickupDefinition healthDefinition;
    healthDefinition.tile = 1;
    healthDefinition.kind = Duke3DPickupKind::Health;
    healthDefinition.amount = 25;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.RegisterDefinition(healthDefinition), "pickup definition is accepted");
    Duke3DPickupDefinition inventoryDefinition;
    inventoryDefinition.tile = 2;
    inventoryDefinition.kind = Duke3DPickupKind::Inventory;
    inventoryDefinition.amount = 1;
    inventoryDefinition.item = static_cast<std::int32_t>(Duke3DInventoryItem::Medkit);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.RegisterDefinition(inventoryDefinition), "inventory pickup definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.FixedUpdate(player) == 2, "nearby health and inventory pickups are collected");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 100, "health pickup restores player health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 1,
            "inventory pickup adds a medkit");
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(imports.sprites->Get(static_cast<std::size_t>(inventoryPickupIndex))->texture == -1,
            "collected inventory pickup is hidden without erasing its sprite slot");
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(imports.sprites->Get(static_cast<std::size_t>(pickupIndex))->texture == -1,
            "collected pickup is hidden without moving sprite indexes");

    const auto createDefaultPickup = [&](std::int32_t tile, std::uint8_t palette,
                                         double x)
    {
        BuildSprite sprite;
        sprite.position = { x, 0.0, 8192.0 };
        sprite.sector = 0;
        sprite.status = 1;
        sprite.texture = static_cast<std::int16_t>(tile);
        sprite.palette = palette;
        sprite.xRepeat = 16;
        sprite.yRepeat = 16;
        return imports.sprites->Create(sprite);
    };
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(53, 0, 88.0) >= 0,
            "standard first-aid pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(41, 0, 96.0) >= 0,
            "standard battery ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(40, 0, 104.0) >= 0,
            "standard loose shotgun ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(49, 0, 112.0) >= 0,
            "standard shotgun shell box is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(44, 0, 120.0) >= 0,
            "standard rocket ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(45, 0, 128.0) >= 0,
            "standard expander cell pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(46, 0, 136.0) >= 0,
            "standard shrinker crystal pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(47, 0, 144.0) >= 0,
            "standard pipe bomb ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(42, 0, 152.0) >= 0,
            "standard devastator ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(37, 0, 158.0) >= 0,
            "standard freeze ammunition pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(60, 0, 100.0) >= 0,
            "standard red access card pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(60, 21, 108.0) >= 0,
            "standard blue access card pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(createDefaultPickup(60, 23, 116.0) >= 0,
            "standard yellow access card pickup is created");
    /**
     * @brief Handles require for this part of the game.
     * @param health The health value used by this operation.
     * @return The require value.
     */
    Require(pickups.FixedUpdate(player) == 13,
            "built-in Duke3D health, ammo and access-card pickups are recognized");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 2,
            "Duke3D first-aid tile adds a medkit charge");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 68,
            "Duke3D battery ammo adds shared pistol and chaingun ammunition");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Shells) == 35,
            "Duke3D loose ammo and shotgun box add the correct shell amounts");
    /**
     * @brief Handles require for this part of the game.
     * @param explosive The explosive value used by this operation.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Rockets) == 50 &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetAmmo(Duke3DAmmo::ExpanderCells) == 10 &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetAmmo(Duke3DAmmo::ShrinkerCells) == 10,
            "Duke3D explosive, expander and shrinker ammo tiles are mapped");
    /**
     * @brief Handles require for this part of the game.
     * @param bomb The bomb value used by this operation.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == 30 &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetAmmo(Duke3DAmmo::DevastatorRounds) == 25 &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetAmmo(Duke3DAmmo::FreezerCells) == 10,
            "Duke3D pipe bomb, devastator and freezer ammo tiles are mapped");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red) &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().HasKeycard(Duke3DKeycard::Blue) &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().HasKeycard(Duke3DKeycard::Yellow),
            "Duke3D access-card palettes select all three keycard colors");
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Steroids, 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.CycleInventoryItem(true) &&
                /**
                 * @brief Returns the current selected inventory item.
                 * @return The get selected inventory item value.
                 */
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::Steroids,
            "DMO inventory-left action cycles backward through available items");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.CycleInventoryItem(false) &&
                /**
                 * @brief Returns the current selected inventory item.
                 * @return The get selected inventory item value.
                 */
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::Medkit,
            "DMO inventory-right action cycles forward through available items");

    Duke3DWeaponSystem weapons;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.Initialize(imports, player, actors), "weapon system initializes");
    for (std::uint8_t index = 0; index < static_cast<std::uint8_t>(Duke3DWeapon::Count); ++index)
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(Duke3DWeaponSystem::IsWeaponSupported(static_cast<Duke3DWeapon>(index)),
                "every declared weapon has a firing profile");
    BuildInputEvent fire;
    fire.type = BuildInputEventType::MouseButtonDown;
    fire.mouseButton = 1;
    /**
     * @brief Handles the input event received from the host.
     * @param fire The fire value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(fire);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(1.0 / 60.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 67,
            "pistol shot spends one bullet after the built-in battery ammo pickup");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetHealth(static_cast<std::size_t>(enemyIndex)) == 20,
            "pistol ray hit damages the registered actor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetHudTile() >= 0 && !weapons.IsHolstered(),
            "weapon viewmodel starts visible");
    /**
     * @brief Handles toggle holster for this part of the game.
     * @return The toggle holster value.
     */
    weapons.ToggleHolster();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.IsHolstered() && weapons.GetHudTile() == -1,
            "holster action hides the weapon viewmodel");
    /**
     * @brief Clears fire input and removes its previous state.
     * @return The clear fire input value.
     */
    weapons.ClearFireInput();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.IsHolstered(),
            "clearing held fire input does not undo the holster state");
    /**
     * @brief Handles toggle holster for this part of the game.
     * @return The toggle holster value.
     */
    weapons.ToggleHolster();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!weapons.IsHolstered() && weapons.GetHudTile() >= 0,
            "holster action restores the current weapon viewmodel");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyDamage(static_cast<std::size_t>(enemyIndex), 20),
            "actor accepts a final damage hit");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetLivingActorCount() == 0, "dead actor leaves the active actor list");
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->texture == -1,
            "dead actor is hidden without erasing its sprite slot");

    BuildInputEvent releaseFire;
    releaseFire.type = BuildInputEventType::MouseButtonUp;
    releaseFire.mouseButton = 1;
    /**
     * @brief Handles the input event received from the host.
     * @param releaseFire The release fire value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(releaseFire);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().UnlockWeapon(Duke3DWeapon::RPG);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddAmmo(Duke3DAmmo::Rockets, 1);
    BuildInputEvent selectRpg;
    selectRpg.type = BuildInputEventType::KeyDown;
    selectRpg.key = BuildKey::Digit5;
    /**
     * @brief Handles the input event received from the host.
     * @param selectRpg The select rpg value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(selectRpg);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    BuildInputEvent fireRocket = fire;
    /**
     * @brief Handles the input event received from the host.
     * @param fireRocket The fire rocket value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(fireRocket);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(1.0 / 60.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveProjectileCount() == 1,
            "RPG launches a timed projectile");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Rockets) == 50,
            "RPG launch spends one rocket from the built-in rocket-ammo pickup");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    weapons.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    pickups.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test actor state machine for this part of the game.
 */
static void TestActorStateMachine()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for actor state test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite rangedEnemy;
    rangedEnemy.position = { 800.0, 0.0, 8192.0 };
    rangedEnemy.sector = 0;
    rangedEnemy.status = 1;
    rangedEnemy.texture = 10;
    rangedEnemy.flags = 1;
    const std::int32_t rangedIndex = imports.sprites->Create(rangedEnemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(rangedIndex >= 0, "ranged actor sprite is created");

    BuildSprite distantEnemy;
    distantEnemy.position = { 2400.0, 0.0, 8192.0 };
    distantEnemy.sector = 0;
    distantEnemy.status = 1;
    distantEnemy.texture = 11;
    distantEnemy.flags = 1;
    const std::int32_t distantIndex = imports.sprites->Create(distantEnemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(distantIndex >= 0, "distant actor sprite is created");

    BuildSprite patrolEnemy;
    patrolEnemy.position = { 1600.0, 600.0, 8192.0 };
    patrolEnemy.sector = 0;
    patrolEnemy.status = 1;
    patrolEnemy.texture = 12;
    patrolEnemy.flags = 1;
    const std::int32_t patrolIndex = imports.sprites->Create(patrolEnemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(patrolIndex >= 0, "patrol actor sprite is created");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for actor state test");

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes for state test");

    Duke3DActorDefinition ranged;
    ranged.tile = 10;
    ranged.health = 40;
    ranged.moveSpeed = 0.0;
    ranged.contactDamage = 6;
    ranged.attackRange = 900.0;
    ranged.collisionRadius = 64.0;
    ranged.detectionRange = 3000.0;
    ranged.attackInterval = 0.2;
    ranged.painDuration = 0.5;
    ranged.attackType = Duke3DActorAttackType::Ranged;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(ranged), "ranged actor definition is accepted");

    Duke3DActorDefinition distant;
    distant.tile = 11;
    distant.health = 20;
    distant.moveSpeed = 0.0;
    distant.contactDamage = 8;
    distant.attackRange = 96.0;
    distant.collisionRadius = 64.0;
    distant.detectionRange = 1000.0;
    distant.attackType = Duke3DActorAttackType::Melee;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(distant), "melee actor definition is accepted");

    Duke3DActorDefinition patrol;
    patrol.tile = 12;
    patrol.health = 30;
    patrol.moveSpeed = 120.0;
    patrol.attackRange = 64.0;
    patrol.detectionRange = 100.0;
    patrol.collisionRadius = 48.0;
    patrol.role = Duke3DActorRole::Patrol;
    patrol.patrolRadius = 512.0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(patrol), "patrol actor definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 3, "all configured map actors are registered");

    const double patrolStartX = imports.sprites->Get(static_cast<std::size_t>(patrolIndex))->position.x;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param player Player state used by this system.
     * @return The fixed update value.
     */
    actors.FixedUpdate(0.1, player);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.sprites->Get(static_cast<std::size_t>(patrolIndex))->position.x > patrolStartX,
            "patrol actor walks toward its configured patrol point when the player is not detected");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Alert,
            "actor notices the player before attacking");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetState(static_cast<std::size_t>(distantIndex)) == Duke3DActorState::Dormant,
            "actor stays dormant outside its detection range");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param player Player state used by this system.
     * @return The fixed update value.
     */
    actors.FixedUpdate(0.1, player);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param player Player state used by this system.
     * @return The fixed update value.
     */
    actors.FixedUpdate(0.1, player);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Attack,
            "ranged actor enters its attack state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 94,
            "ranged actor damages the player when it has a clear path");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyDamage(static_cast<std::size_t>(rangedIndex), 2),
            "living actor accepts damage");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Pain,
            "damage puts the actor into its pain state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Frozen, 1.0),
            "freeze effect can be applied to an actor");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param player Player state used by this system.
     * @return The fixed update value.
     */
    actors.FixedUpdate(0.5, player);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(rangedIndex)) == Duke3DActorEffect::Frozen,
            "freeze effect remains active for its configured time");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Shrunk, 3.0),
            "shrink effect can replace another effect");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(rangedIndex)) == Duke3DActorEffect::Shrunk,
            "shrink effect is stored");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Expanded, 3.0),
            "expand effect can be applied");
    const std::int32_t healthBeforeExpandedHit =
        /**
         * @brief Returns the current health.
         * @return The get health value.
         */
        actors.GetHealth(static_cast<std::size_t>(rangedIndex));
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyDamage(static_cast<std::size_t>(rangedIndex), 2),
            "expanded actor accepts damage");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetHealth(static_cast<std::size_t>(rangedIndex)) ==
                healthBeforeExpandedHit - 3,
            "expanded actor takes increased damage");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test built in actor tile mappings for this part of the game.
 */
static void TestBuiltInActorTileMappings()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for built-in actor test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    const std::int32_t shark = imports.sprites->Create(
        BuildSprite{ { 700.0, 0.0, 8192.0 }, 0, 1, 1550 });
    const std::int32_t recon = imports.sprites->Create(
        BuildSprite{ { 1100.0, 0.0, 8192.0 }, 0, 1, 1960 });
    const std::int32_t tank = imports.sprites->Create(
        BuildSprite{ { 1500.0, 0.0, 8192.0 }, 0, 1, 1975 });
    const std::int32_t turret = imports.sprites->Create(
        BuildSprite{ { 1900.0, 0.0, 8192.0 }, 0, 1, 2360 });
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(shark >= 0 && recon >= 0 && tank >= 0 && turret >= 0,
            "built-in enemy test sprites are created");

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes with its built-in tile rules");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.IsActor(static_cast<std::size_t>(shark)),
            "Duke3D shark tile is recognized as an actor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.IsActor(static_cast<std::size_t>(recon)),
            "Duke3D recon tile is recognized as an actor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.IsActor(static_cast<std::size_t>(tank)),
            "Duke3D tank tile is recognized as an actor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.IsActor(static_cast<std::size_t>(turret)),
            "Duke3D rotating gun tile is recognized as an actor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetLivingActorCount() == 4,
            "all built-in enemy sprites enter the actor system");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test weapon and inventory framework for this part of the game.
 */
static void TestWeaponAndInventoryFramework()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for weapon framework test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite target;
    target.position = { 800.0, 0.0, 8192.0 };
    target.sector = 0;
    target.status = 1;
    target.texture = 0;
    target.flags = 1;
    target.xRepeat = 24;
    target.yRepeat = 32;
    target.clipDistance = 64;
    const std::int32_t targetIndex = imports.sprites->Create(target);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(targetIndex >= 0, "weapon test target is created");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for weapon framework test");

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes for weapon framework test");
    Duke3DActorDefinition targetDefinition;
    targetDefinition.tile = 0;
    targetDefinition.health = 500;
    targetDefinition.moveSpeed = 0.0;
    targetDefinition.contactDamage = 0;
    targetDefinition.attackRange = 96.0;
    targetDefinition.collisionRadius = 64.0;
    targetDefinition.attackType = Duke3DActorAttackType::Passive;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(targetDefinition), "weapon test target definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 1, "weapon test target is registered");

    Duke3DWeaponSystem weapons;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.Initialize(imports, player, actors), "weapon system initializes for framework test");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetState() == Duke3DWeaponState::Ready,
            "weapon starts in the ready state");

    auto fire = [&](BuildKey key)
    {
        /**
         * @brief Handles reset transient state for this part of the game.
         * @return The reset transient state value.
         */
        weapons.ResetTransientState();
        BuildInputEvent select;
        select.type = BuildInputEventType::KeyDown;
        select.key = key;
        /**
         * @brief Handles the input event received from the host.
         * @param select The select value used by this operation.
         * @return The handle input value.
         */
        weapons.HandleInput(select);
        if (weapons.GetState() == Duke3DWeaponState::Switching)
        {
            /**
             * @brief Advances game logic by one fixed simulation step.
             * @return The fixed update value.
             */
            weapons.FixedUpdate(0.1);
            /**
             * @brief Advances game logic by one fixed simulation step.
             * @return The fixed update value.
             */
            weapons.FixedUpdate(0.1);
        }

        BuildInputEvent press;
        press.type = BuildInputEventType::MouseButtonDown;
        press.mouseButton = 1;
        /**
         * @brief Handles the input event received from the host.
         * @param press The press value used by this operation.
         * @return The handle input value.
         */
        weapons.HandleInput(press);
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        weapons.FixedUpdate(0.01);

        BuildInputEvent release;
        release.type = BuildInputEventType::MouseButtonUp;
        release.mouseButton = 1;
        /**
         * @brief Handles the input event received from the host.
         * @param release The release value used by this operation.
         * @return The handle input value.
         */
        weapons.HandleInput(release);
    };

    for (std::uint8_t index = 0; index < static_cast<std::uint8_t>(Duke3DWeapon::Count); ++index)
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(Duke3DWeaponSystem::IsWeaponSupported(static_cast<Duke3DWeapon>(index)),
                "all declared weapons have a working profile");

    Duke3DPlayerState &state = player.GetMutableState();
    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param Shrinker The shrinker value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::Shrinker);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param ShrinkerCells The shrinker cells value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::ShrinkerCells, 1);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit7 The digit7 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit7);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Shrunk,
            "shrinker applies its actor effect");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param FreezeRay The freeze ray value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::FreezeRay);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param FreezerCells The freezer cells value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::FreezerCells, 1);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit0 The digit0 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Frozen,
            "freeze ray applies its actor effect");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param Expander The expander value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::Expander);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param ExpanderCells The expander cells value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::ExpanderCells, 1);
    const std::int32_t beforeExpander = actors.GetHealth(static_cast<std::size_t>(targetIndex));
    /**
     * @brief Handles fire for this part of the game.
     * @param Minus The minus value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Minus);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Expanded,
            "expander applies its actor effect");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetHealth(static_cast<std::size_t>(targetIndex)) == beforeExpander - 12,
            "expander damage is increased by the target effect");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param RPG The rpg value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::RPG);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param Rockets The rockets value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::Rockets, 1);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit5 The digit5 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit5);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveProjectileCount() == 1,
            "RPG creates one moving projectile");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param PipeBomb The pipe bomb value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::PipeBomb);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param PipeBombs The pipe bombs value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::PipeBombs, 1);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit6 The digit6 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit6);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveProjectileCount() == 1,
            "pipe bomb creates one timed projectile");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param Devastator The devastator value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::Devastator);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param DevastatorRounds The devastator rounds value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::DevastatorRounds, 2);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit8 The digit8 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit8);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveProjectileCount() == 2,
            "devastator creates a paired projectile burst");

    /**
     * @brief Handles unlock weapon for this part of the game.
     * @param TripMine The trip mine value used by this operation.
     * @return The unlock weapon value.
     */
    state.UnlockWeapon(Duke3DWeapon::TripMine);
    /**
     * @brief Handles add ammo for this part of the game.
     * @param TripMines The trip mines value used by this operation.
     * @return The add ammo value.
     */
    state.AddAmmo(Duke3DAmmo::TripMines, 1);
    /**
     * @brief Handles fire for this part of the game.
     * @param Digit9 The digit9 value used by this operation.
     * @return The fire value.
     */
    fire(BuildKey::Digit9);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveMineCount() == 1,
            "trip mine is deployed and starts in the armed state sequence");
    /**
     * @brief Handles get for this part of the game.
     * @return The get value.
     */
    imports.sprites->Get(static_cast<std::size_t>(targetIndex))->position.x = 300.0;
    for (int index = 0; index < 7; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        weapons.FixedUpdate(0.1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveMineCount() == 0,
            "trip mine detonates after an actor enters its trigger radius");

    /**
     * @brief Handles add inventory for this part of the game.
     * @param Medkit The medkit value used by this operation.
     * @return The add inventory value.
     */
    state.AddInventory(Duke3DInventoryItem::Medkit, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param Steroids The steroids value used by this operation.
     * @return The add inventory value.
     */
    state.AddInventory(Duke3DInventoryItem::Steroids, 1);
    /**
     * @brief Handles add inventory for this part of the game.
     * @param Jetpack The jetpack value used by this operation.
     * @return The add inventory value.
     */
    state.AddInventory(Duke3DInventoryItem::Jetpack, 1);
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(20);
    BuildInputEvent use;
    use.type = BuildInputEventType::KeyDown;
    use.key = BuildKey::V;
    /**
     * @brief Handles the input event received from the host.
     * @param use The use value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(use);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(state.GetHealth() == 100,
            "the selected medkit can be used through the game input");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(state.GetInventoryCount(Duke3DInventoryItem::Medkit) == 0,
            "using an inventory item removes one charge");
    /**
     * @brief Handles the input event received from the host.
     * @param use The use value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(use);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(state.HasSteroidsActive(), "steroids activate from the inventory controls");
    /**
     * @brief Handles the input event received from the host.
     * @param use The use value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(use);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(state.HasJetpackActive(), "jetpack activates from the inventory controls");
    const double beforeThrust = world.camera.position.z;
    BuildInputEvent thrust;
    thrust.type = BuildInputEventType::KeyDown;
    thrust.key = BuildKey::Space;
    /**
     * @brief Handles the input event received from the host.
     * @param thrust The thrust value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(thrust);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(0.05);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.camera.position.z < beforeThrust,
            "holding jump makes the active jetpack lift the camera");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    weapons.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test tagged world interaction for this part of the game.
 */
static void TestTaggedWorldInteraction()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for interaction test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.walls[1].lotag = 5;
    world.walls[1].hitag = 2;
    world.camera.position.x = 3500.0;

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DWorldInteraction interactions;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Initialize(imports), "world interaction system initializes");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.RegisterRule(5, 2, true, -4096.0, 2000.0),
            "tagged ceiling interaction rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Interact(), "looking at a tagged wall activates its rule");

    const std::int32_t closedCeiling = world.sectors[0].ceilingZ;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    interactions.FixedUpdate(0.1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.sectors[0].ceilingZ > closedCeiling,
            "activated ceiling begins moving toward its open position");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}


/**
 * @brief Handles test script runtime for this part of the game.
 */
static void TestScriptRuntime()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for script test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.walls[1].lotag = 5;
    world.walls[1].hitag = 2;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for script test");
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(25);

    Duke3DWorldInteraction interactions;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Initialize(imports), "interactions initialize for script test");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.RegisterRule(5, 2, true, -4096.0, 2000.0),
            "script test interaction rule is accepted");

    const std::string source =
        "event map_start\n"
        "    message \"Welcome to the test map\"\n"
        "    give health 10\n"
        "    give armor 20\n"
        "    give ammo bullets 12\n"
        "    give weapon shotgun\n"
        "    give inventory medkit 2\n"
        "    give inventory jetpack 1\n"
        "    set door_state 0\n"
        "end\n"
        "event use 5 2\n"
        "    if_eq door_state 0\n"
        "        message \"Opening door\"\n"
        "        activate 5 2\n"
        "        set door_state 1\n"
        "    else\n"
        "        message \"Closing door\"\n"
        "        activate 5 2\n"
        "        set door_state 0\n"
        "    endif\n"
        "end\n"
        "event actor_killed\n"
        "    add kills 1\n"
        "end\n"
        "event pickup_collected\n"
        "    add pickups 1\n"
        "end\n"
        "event tick 1.0\n"
        "    add ticks 1\n"
        "end\n";

    Duke3DScriptRuntime scripts;
    std::string error;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.LoadFromText(imports, player, interactions, source, &error),
            "script source parses: " );
    /**
     * @brief Handles trigger map start for this part of the game.
     * @return The trigger map start value.
     */
    scripts.TriggerMapStart();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 85, "map_start grants health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetArmor() == 20, "map_start grants armor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 60,
            "map_start grants ammunition");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().OwnsWeapon(Duke3DWeapon::Shotgun),
            "map_start unlocks a weapon");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 2,
            "map_start grants medkits");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Jetpack) == 1,
            "map_start grants a jetpack");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetMessage() == "Welcome to the test map",
            "script message is kept for the HUD");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.TriggerUse(5, 2), "matching use event runs");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("door_state") == 1,
            "if_eq takes the matching branch");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.HasActiveMotion(), "script can activate a tagged world interaction");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetMessage() == "Opening door", "first use branch sets its message");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.TriggerUse(5, 2), "second matching use event runs");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("door_state") == 0,
            "else branch runs when the condition is false");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetMessage() == "Closing door", "else branch sets its message");

    /**
     * @brief Handles trigger actor killed for this part of the game.
     * @return The trigger actor killed value.
     */
    scripts.TriggerActorKilled();
    /**
     * @brief Handles trigger pickup collected for this part of the game.
     * @return The trigger pickup collected value.
     */
    scripts.TriggerPickupCollected();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("kills") == 1, "actor_killed event updates a variable");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("pickups") == 1, "pickup event updates a variable");
    for (int index = 0; index < 4; ++index) scripts.FixedUpdate(0.25);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("ticks") == 1, "tick event runs at its configured interval");

    const std::string invalidSource =
        "event map_start\n"
        "    if_eq state 1\n"
        "end\n";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!scripts.LoadFromText(imports, player, interactions, invalidSource, &error),
            "script loader rejects an unfinished conditional block");

    const std::string invalidInventorySource =
        "event map_start\n"
        "    give inventory unknown_item 1\n"
        "end\n";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!scripts.LoadFromText(imports, player, interactions,
                                  invalidInventorySource, &error),
            "script loader rejects unknown inventory item names");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    scripts.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}


/**
 * @brief Handles test world simulation for this part of the game.
 */
static void TestWorldSimulation()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for world simulation test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.sectors[0].lotag = 5;
    world.sectors[0].hitag = 7;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "world simulation player initializes");
    Duke3DWorldInteraction interactions;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Initialize(imports), "world interaction system initializes");
    Duke3DWorldSimulation simulation;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.Initialize(imports, player, interactions),
            "world simulation initializes");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.RegisterHazard(5, 7, 5, 0.1),
            "hazard rule is accepted");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    simulation.FixedUpdate(1.0 / 60.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 95,
            "hazard damages the player when entering its sector");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    simulation.FixedUpdate(0.05);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 95,
            "hazard waits for its damage interval");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    simulation.FixedUpdate(0.05);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 90,
            "hazard applies damage again after its interval");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.RegisterTransporter(60, 0, { 900.0, 900.0, -1500.0 }, 0, 512),
            "transporter rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.ActivateByTag(60, 0), "transporter activates by tag");
    /**
     * @brief Handles require for this part of the game.
     * @param x The x value used by this operation.
     * @return The require value.
     */
    Require(world.camera.position.x == 900.0 && world.camera.position.y == 900.0,
            "transporter moves the camera to its destination");
    /**
     * @brief Handles require for this part of the game.
     * @param angle Direction in Build's angle units.
     * @return The require value.
     */
    Require(world.camera.angle == 512, "transporter updates the viewing angle");

    const std::int32_t originalWallX = world.walls[0].x;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.RegisterWallMover(70, 0, 0, 1024.0, 0.0, 1024.0),
            "moving wall rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.ActivateByTag(70, 0), "moving wall starts from a tag");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    simulation.FixedUpdate(0.1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.walls[0].x > originalWallX,
            "moving wall changes its two end points over time");

    const Duke3DWorldSimulation::SaveState saved = simulation.CaptureSaveState();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.ValidateSaveState(saved), "world simulation accepts its own save state");
    Duke3DWorldSimulation::SaveState invalid = saved;
    invalid.wallMotions[0].progress = 2.0;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!simulation.ValidateSaveState(invalid),
            "world simulation rejects motion progress outside its range");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    simulation.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}


/**
 * @brief Handles test world objects and keycards for this part of the game.
 */
static void TestWorldObjectsAndKeycards()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for world object test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.sectors[0].lotag = 20;
    world.sectors[0].hitag = 0;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite keycardPickup;
    keycardPickup.position = { 48.0, 0.0, 8192.0 };
    keycardPickup.sector = 0;
    keycardPickup.status = 1;
    keycardPickup.texture = 4;
    keycardPickup.xRepeat = 16;
    keycardPickup.yRepeat = 16;
    const std::int32_t keycardIndex = imports.sprites->Create(keycardPickup);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(keycardIndex >= 0, "keycard pickup sprite is created");

    BuildSprite breakable;
    breakable.position = { 900.0, 900.0, 8192.0 };
    breakable.sector = 0;
    breakable.status = 1;
    breakable.texture = 3;
    breakable.xRepeat = 16;
    breakable.yRepeat = 16;
    const std::int32_t breakableIndex = imports.sprites->Create(breakable);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(breakableIndex >= 0, "breakable map sprite is created");

    BuildSprite barrel;
    barrel.position = { 1200.0, 900.0, -1536.0 };
    barrel.sector = 0;
    barrel.status = 1;
    barrel.texture = 5;
    barrel.xRepeat = 16;
    barrel.yRepeat = 16;
    const std::int32_t barrelIndex = engine.GetImports().sprites->Create(barrel);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(barrelIndex >= 0, "first explosive barrel sprite is created");
    BuildSprite nearbyBarrel = barrel;
    nearbyBarrel.position.x = 1400.0;
    const std::int32_t nearbyBarrelIndex = engine.GetImports().sprites->Create(nearbyBarrel);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(nearbyBarrelIndex >= 0, "second explosive barrel sprite is created");
    BuildSprite barrelTarget;
    barrelTarget.position = { 1300.0, 900.0, 8192.0 };
    barrelTarget.sector = 0;
    barrelTarget.status = 1;
    barrelTarget.texture = 6;
    barrelTarget.xRepeat = 16;
    barrelTarget.yRepeat = 16;
    const std::int32_t targetIndex = engine.GetImports().sprites->Create(barrelTarget);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(targetIndex >= 0, "actor target is placed beside the barrels");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for world object test");
    Duke3DWorldInteraction interactions;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Initialize(imports), "world object interactions initialize");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.RegisterRule(20, 0, true, -4096.0, 1200.0),
            "target sector interaction is registered");
    Duke3DWorldSimulation simulation;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(simulation.Initialize(imports, player, interactions),
            "world simulation initializes for world objects");
    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "world object actor service initializes");
    Duke3DActorDefinition blastTarget;
    blastTarget.tile = 6;
    blastTarget.health = 100;
    blastTarget.moveSpeed = 0.0;
    blastTarget.attackType = Duke3DActorAttackType::Passive;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(blastTarget), "barrel blast target definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 1, "barrel blast target actor is registered");
    Duke3DWorldObjectSystem objects;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.Initialize(imports, player, simulation, actors),
            "world object system initializes");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.RegisterLockedDoor(10, 1, Duke3DKeycard::Red, 20, 0),
            "red keycard door rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.RegisterSwitch(30, 1, 20, 0, true),
            "one-use switch rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.RegisterBreakableTile(3, 35, -1),
            "breakable tile rule finds the map sprite");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.RegisterExplosiveTile(5, 20, 80, 512.0),
            "explosive tile rule finds map barrels");

    Duke3DPickupSystem pickups;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.Initialize(imports), "keycard pickup system initializes");
    Duke3DPickupDefinition keyDefinition;
    keyDefinition.tile = 4;
    keyDefinition.kind = Duke3DPickupKind::Keycard;
    keyDefinition.item = static_cast<std::int32_t>(Duke3DKeycard::Red);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.RegisterDefinition(keyDefinition), "red keycard pickup rule is accepted");

    std::string message;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ActivateByTag(10, 1, &message),
            "locked door handles use without its key");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(message.find("red keycard") != std::string::npos,
            "locked door explains which key is missing");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.FixedUpdate(player) == 1, "player collects the red keycard pickup");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red),
            "collected keycard is added to player state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ActivateByTag(10, 1, &message),
            "red keycard opens the linked door");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.HasActiveMotion(), "keycard door starts its target sector");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ActivateByTag(30, 1, &message), "one-use switch activates");
    /**
     * @brief Handles require for this part of the game.
     * @param message Text to show to the player.
     * @return The require value.
     */
    Require(message == "Switch activated.", "switch reports successful use");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ActivateByTag(30, 1, &message), "used switch still handles another use");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(message.find("already been used") != std::string::npos,
            "one-use switch cannot trigger twice");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ApplyDamage(static_cast<std::size_t>(breakableIndex), 20),
            "first weapon hit damages the breakable");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ApplyDamage(static_cast<std::size_t>(breakableIndex), 20),
            "second weapon hit destroys the breakable");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((imports.sprites->Get(static_cast<std::size_t>(breakableIndex))->flags & 0x8000u) != 0,
            "destroyed breakable sprite is hidden");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ApplyDamage(static_cast<std::size_t>(barrelIndex), 25),
            "weapon hit detonates an explosive barrel");
    const auto *firstBarrel = imports.sprites->Get(static_cast<std::size_t>(barrelIndex));
    const auto *secondBarrel = imports.sprites->Get(static_cast<std::size_t>(nearbyBarrelIndex));
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((firstBarrel->flags & 0x8000u) != 0 && (secondBarrel->flags & 0x8000u) != 0,
            "barrel explosion triggers a nearby barrel chain reaction");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetHealth(static_cast<std::size_t>(targetIndex)) < 100,
            "barrel blast damages actors within its radius");

    const Duke3DWorldObjectSystem::SaveState saved = objects.CaptureSaveState();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(objects.ValidateSaveState(saved), "world object system accepts its save state");
    auto invalid = saved;
    invalid.breakables[0].health = 10;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!objects.ValidateSaveState(invalid),
            "world object system rejects inconsistent destroyed state");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    objects.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    pickups.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    simulation.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test episode progression for this part of the game.
 */
static void TestEpisodeProgression()
{
    Duke3DEpisodeSystem episode;
    std::string error;
    const std::string source =
        "start E1L1.MAP\n"
        "level E1L1.MAP \"The First Stage\" 120 E1L2.MAP SECRET.MAP\n"
        "level E1L2.MAP \"The Last Stage\" 180 - -\n"
        "exit 100 0 normal\n"
        "exit 101 -1 secret\n"
        "exit 102 0 normal BONUS.MAP\n"
        "level BONUS.MAP \"Bonus Route\" 60 - -\n";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.LoadFromText(source, &error), "episode definition parses");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.GetLevelCount() == 3, "episode stores all configured levels and bonus routes");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.GetStartMap() == "E1L1.MAP", "episode selects its configured start map");
    /**
     * @brief Starts level.
     * @return The begin level value.
     */
    episode.BeginLevel("e1l1.map");
    /**
     * @brief Handles require for this part of the game.
     * @param title The title value used by this operation.
     * @return The require value.
     */
    Require(episode.GetCurrentLevel() && episode.GetCurrentLevel()->title == "The First Stage",
            "episode finds level information without case differences");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    episode.FixedUpdate(5.0);
    /**
     * @brief Handles add kill for this part of the game.
     * @return The add kill value.
     */
    episode.AddKill();
    /**
     * @brief Handles add pickup for this part of the game.
     * @return The add pickup value.
     */
    episode.AddPickup();
    /**
     * @brief Handles add secret for this part of the game.
     * @return The add secret value.
     */
    episode.AddSecret();
    /**
     * @brief Handles require for this part of the game.
     * @param elapsedSeconds The elapsed seconds value used by this operation.
     * @return The require value.
     */
    Require(episode.GetStats().elapsedSeconds == 1.0,
            "episode timer clamps a large single update");
    /**
     * @brief Handles require for this part of the game.
     * @param kills The kills value used by this operation.
     * @return The require value.
     */
    Require(episode.GetStats().kills == 1 && episode.GetStats().pickups == 1 &&
                /**
                 * @brief Returns the current stats.
                 * @return The get stats value.
                 */
                episode.GetStats().secrets == 1,
            "episode tracks player performance");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.TryExit(100, 0), "normal exit starts intermission");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.GetStage() == Duke3DEpisodeSystem::Stage::Intermission,
            "normal exit changes the episode stage");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.Continue(), "intermission can continue to the next map");
    std::string nextMap;
    /**
     * @brief Handles require for this part of the game.
     * @param nextMap The next map value used by this operation.
     * @return The require value.
     */
    Require(episode.ConsumeTransition(nextMap) && nextMap == "E1L2.MAP",
            "normal exit selects the next map");

    /**
     * @brief Starts level.
     * @return The begin level value.
     */
    episode.BeginLevel("E1L1.MAP");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.TryExit(101, 42), "secret exit accepts its wildcard hitag");
    /**
     * @brief Handles require for this part of the game.
     * @param secrets The secrets value used by this operation.
     * @return The require value.
     */
    Require(episode.GetStats().secrets == 1, "secret exit records a discovered secret");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.Continue(), "secret exit continues to its secret map");
    /**
     * @brief Handles require for this part of the game.
     * @param nextMap The next map value used by this operation.
     * @return The require value.
     */
    Require(episode.ConsumeTransition(nextMap) && nextMap == "SECRET.MAP",
            "secret exit selects the secret map");

    /**
     * @brief Starts level.
     * @return The begin level value.
     */
    episode.BeginLevel("E1L1.MAP");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.TryExit(102, 0), "explicit route exit is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @param nextMap The next map value used by this operation.
     * @return The require value.
     */
    Require(episode.Continue() && episode.ConsumeTransition(nextMap) &&
                nextMap == "BONUS.MAP",
            "explicit exit target overrides the default level route");

    /**
     * @brief Starts level.
     * @return The begin level value.
     */
    episode.BeginLevel("E1L2.MAP");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.TryExit(100, 0), "last level exit starts intermission");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!episode.Continue() && episode.GetStage() == Duke3DEpisodeSystem::Stage::Complete,
            "episode ends when the last level has no next map");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!episode.LoadFromText("start MISSING.MAP\nlevel E1L1.MAP \"Bad\" 20 - -\n", &error),
            "episode rejects a start map with no level entry");
}


/**
 * @brief Handles test player settings controls for this part of the game.
 */
static void TestPlayerSettingsControls()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for player settings test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for settings test");
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(false, 4.0, false);
    BuildInputEvent look;
    look.type = BuildInputEventType::MouseMoved;
    look.deltaX = 1;
    /**
     * @brief Handles the input event received from the host.
     * @param look The look value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(look);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(1.0 / 60.0);
    /**
     * @brief Handles require for this part of the game.
     * @param angle Direction in Build's angle units.
     * @return The require value.
     */
    Require(world.camera.angle == 4,
            "mouse sensitivity changes horizontal look speed");

    const BuildVector3 start = world.camera.position;
    BuildInputEvent move;
    move.type = BuildInputEventType::KeyDown;
    move.key = BuildKey::W;
    /**
     * @brief Handles the input event received from the host.
     * @param move The move value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(move);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(1.0 / 60.0);
    const double walkDistance = std::hypot(world.camera.position.x - start.x,
                                           world.camera.position.y - start.y);
    /**
     * @brief Handles the input event received from the host.
     * @return The handle input value.
     */
    player.HandleInput(BuildInputEvent{ BuildInputEventType::KeyUp, 0, BuildKey::W });
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.TeleportTo(start, 0, 0), "player returns to its test start point");
    /**
     * @brief Sets the movement options to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param false The false value used by this operation.
     * @return The set movement options value.
     */
    player.SetMovementOptions(true, 2.0, false);
    /**
     * @brief Handles the input event received from the host.
     * @param move The move value used by this operation.
     * @return The handle input value.
     */
    player.HandleInput(move);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    player.FixedUpdate(1.0 / 30.0);
    const double runDistance = std::hypot(world.camera.position.x - start.x,
                                          world.camera.position.y - start.y);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(runDistance > walkDistance,
            "always-run setting increases movement speed without holding shift");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test parental lock wall filtering for this part of the game.
 */
static void TestParentalLockWallFiltering()
{
    BuildWorld world;
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.walls.resize(5);
    world.walls[0].texture = 1280;
    world.walls[1].texture = 1289;
    world.walls[2].texture = 1298;
    world.walls[3].texture = 1293;
    world.walls[4].texture = 268;

    Duke3DParentalLockSystem parentalLock;
    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param true The true value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, true);
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(world.walls[0].texture == 1293 &&
                world.walls[1].texture == 268 &&
                world.walls[2].texture == 268 &&
                world.walls[3].texture == 1293 &&
                world.walls[4].texture == 268,
            "Adult Mode substitutes only the three interactive female-picture wall tiles");
    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param true The true value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, true);
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(world.walls[0].texture == 1293 &&
                world.walls[1].texture == 268 &&
                world.walls[2].texture == 268,
            "applying the Adult Mode wall filter repeatedly is idempotent");
    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param false The false value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, false);
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(world.walls[0].texture == 1280 &&
                world.walls[1].texture == 1289 &&
                world.walls[2].texture == 1298 &&
                world.walls[3].texture == 1293 &&
                world.walls[4].texture == 268,
            "unlocking restores original wall tiles and preserves pre-censored artwork");

    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param true The true value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, true);
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    parentalLock.Reset();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    world.walls.clear();
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    world.walls.resize(1);
    world.walls[0].texture = 1289;
    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param true The true value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, true);
    /**
     * @brief Handles apply for this part of the game.
     * @param world Map and world data used by this operation.
     * @param false The false value used by this operation.
     * @return The apply value.
     */
    parentalLock.Apply(world, false);
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(world.walls[0].texture == 1289,
            "resetting the wall filter between maps prevents stale wall-index restoration");
}

/**
 * @brief Handles test game flow and menu for this part of the game.
 */
static void TestGameFlowAndMenu()
{
    Duke3DGameFlow flow;
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    flow.Reset();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.TogglePause() && flow.GetState() == Duke3DGameFlow::State::Paused,
            "game flow can pause from play");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.TogglePause() && flow.GetState() == Duke3DGameFlow::State::Playing,
            "game flow can resume from pause");

    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    flow.FixedUpdate(1.0 / 60.0, 0, 3);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.GetState() == Duke3DGameFlow::State::Dying,
            "zero health starts the death flow");
    for (int index = 0; index < 8; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        flow.FixedUpdate(0.25, 0, 3);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.ConsumeRespawnRequest(), "death flow requests a respawn when lives remain");
    /**
     * @brief Handles complete respawn for this part of the game.
     * @return The complete respawn value.
     */
    flow.CompleteRespawn();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.GetState() == Duke3DGameFlow::State::Playing,
            "completed respawn returns to play");

    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    flow.FixedUpdate(1.0 / 60.0, 0, 1);
    for (int index = 0; index < 8; ++index)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @return The fixed update value.
         */
        flow.FixedUpdate(0.25, 0, 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flow.GetState() == Duke3DGameFlow::State::GameOver,
            "last death enters game over");

    Duke3DSettings settings;
    std::string error;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(settings.LoadFromText(
        "mouse_sensitivity 3.5\ninvert_mouse 1\nalways_run 1\n"
        "detail_high 0\nshadows_enabled 0\nscreen_tilting 2\n"
        "screen_size 48\nbrightness 40\nsound_enabled 0\nmusic_enabled 0\n"
        "sound_volume 128\nmusic_volume 96\nduke_talk_enabled 0\n"
        "ambience_enabled 0\nreverse_stereo 1\nparental_lock 1\nparental_password hunter2\n", &error),
        "player and audio/video settings parse");
    /**
     * @brief Handles require for this part of the game.
     * @param mouseSensitivity The mouse sensitivity value used by this operation.
     * @return The require value.
     */
    Require(settings.mouseSensitivity == 3.5 && settings.invertMouse && settings.alwaysRun &&
                !settings.detailHigh && !settings.shadowsEnabled &&
                settings.screenTilting == 2 && settings.screenSize == 48 &&
                settings.brightness == 40 && !settings.soundEnabled &&
                !settings.musicEnabled && settings.soundVolume == 128 &&
                settings.musicVolume == 96 && !settings.dukeTalkEnabled &&
                !settings.ambienceEnabled && settings.reverseStereo &&
                settings.parentalLock && settings.parentalPassword == "hunter2",
            "all original Options and Sounds controls and parental password load into runtime settings");
    const std::string savedSettings = settings.ToText();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(savedSettings.find("parental_password hunter2\n") != std::string::npos &&
                /**
                 * @brief Handles find for this part of the game.
                 * @return The find value.
                 */
                savedSettings.find("parental_password hunter2\\n") == std::string::npos,
            "parental password serialization writes a single newline terminator");
    Duke3DSettings loadedSettings;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(loadedSettings.LoadFromText(savedSettings, &error),
            "player settings can be serialized and read again");
    Require(loadedSettings.mouseSensitivity == settings.mouseSensitivity &&
                loadedSettings.invertMouse == settings.invertMouse &&
                loadedSettings.alwaysRun == settings.alwaysRun &&
                loadedSettings.detailHigh == settings.detailHigh &&
                loadedSettings.shadowsEnabled == settings.shadowsEnabled &&
                loadedSettings.screenTilting == settings.screenTilting &&
                loadedSettings.screenSize == settings.screenSize &&
                loadedSettings.brightness == settings.brightness &&
                loadedSettings.soundEnabled == settings.soundEnabled &&
                loadedSettings.musicEnabled == settings.musicEnabled &&
                loadedSettings.soundVolume == settings.soundVolume &&
                loadedSettings.musicVolume == settings.musicVolume &&
                loadedSettings.dukeTalkEnabled == settings.dukeTalkEnabled &&
                loadedSettings.ambienceEnabled == settings.ambienceEnabled &&
                loadedSettings.reverseStereo == settings.reverseStereo &&
                loadedSettings.parentalLock == settings.parentalLock &&
                loadedSettings.parentalPassword == settings.parentalPassword &&
                !loadedSettings.recordingDemo,
            "all persistent audio/video settings round trip without persisting live recording state");
    Duke3DSettings parentalSettings;
    parentalSettings.parentalLock = true;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("") ==
                Duke3DSettings::ParentalPasswordResult::Empty,
            "empty parental passwords are rejected");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("bad password") ==
                Duke3DSettings::ParentalPasswordResult::Invalid &&
                /**
                 * @brief Handles submit parental password for this part of the game.
                 * @return The submit parental password value.
                 */
                parentalSettings.SubmitParentalPassword(std::string(20, 'x')) ==
                Duke3DSettings::ParentalPasswordResult::Invalid,
            "password setup rejects spaces and values longer than nineteen characters");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Stored &&
                parentalSettings.parentalLock &&
                parentalSettings.parentalPassword == "hunter2",
            "first-time password setup stores the password without disabling an active lock");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("wrong") ==
                Duke3DSettings::ParentalPasswordResult::Incorrect &&
                parentalSettings.parentalLock &&
                parentalSettings.parentalPassword == "hunter2",
            "a wrong password leaves Adult Mode locked and preserves the saved password");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the correct password unlocks Adult Mode");
    parentalSettings.parentalLock = true;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the existing password can re-unlock a re-locked game");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("newpass") ==
                Duke3DSettings::ParentalPasswordResult::Stored &&
                parentalSettings.parentalPassword == "newpass" &&
                !parentalSettings.parentalLock,
            "an unlocked game can change its existing password");
    parentalSettings.parentalLock = true;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Incorrect &&
                parentalSettings.parentalLock,
            "the previous password no longer unlocks Adult Mode after a password change");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(parentalSettings.SubmitParentalPassword("newpass") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the replacement password unlocks Adult Mode");
    Duke3DSettings persistedParentalSettings;
    /**
     * @brief Handles require for this part of the game.
     * @param parentalPassword The parental password value used by this operation.
     * @return The require value.
     */
    Require(persistedParentalSettings.LoadFromText(parentalSettings.ToText(), &error) &&
                persistedParentalSettings.parentalPassword == "newpass" &&
                !persistedParentalSettings.parentalLock,
            "password changes and unlock state persist through DUKE3D.CFG");

    /**
     * @brief Handles require for this part of the game.
     * @param ranges The ranges value used by this operation.
     * @return The require value.
     */
    Require(!loadedSettings.LoadFromText("mouse_sensitivity 99\n", &error) &&
                /**
                 * @brief Loads from text from the configured game data.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load from text value.
                 */
                !loadedSettings.LoadFromText("screen_size 65\n", &error) &&
                /**
                 * @brief Loads from text from the configured game data.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load from text value.
                 */
                !loadedSettings.LoadFromText("brightness 64\n", &error) &&
                /**
                 * @brief Loads from text from the configured game data.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load from text value.
                 */
                !loadedSettings.LoadFromText("screen_tilting 3\n", &error) &&
                /**
                 * @brief Loads from text from the configured game data.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load from text value.
                 */
                !loadedSettings.LoadFromText("sound_volume 300\n", &error) &&
                /**
                 * @brief Loads from text from the configured game data.
                 * @param error Receives a readable explanation if the operation fails.
                 * @return The load from text value.
                 */
                !loadedSettings.LoadFromText("parental_password " + std::string(20, 'x') + "\n", &error),
            "settings reject values outside their safe ranges, including oversized parental passwords");

    Duke3DMenuSystem menu;
    /**
     * @brief Sets the shareware edition to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set shareware edition value.
     */
    menu.SetSharewareEdition(true);
    /**
     * @brief Sets the episodes to the value supplied by the caller.
     * @return The set episodes value.
     */
    menu.SetEpisodes({
        { "L.A. MELTDOWN", "E1L1.MAP" },
        { "LUNAR APOCALYPSE", "E2L1.MAP" },
        { "SHRAPNEL CITY", "E3L1.MAP" },
        { "THE BIRTH", "E4L1.MAP" }
    });
    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "game starts at the main menu");

    /**
     * @brief Handles start intro for this part of the game.
     * @return The start intro value.
     */
    menu.StartIntro();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.IsIntroActive(), "the title intro can be started");
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    menu.Update(7.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.IsIntroActive(), "the intro continues into the title-card sequence");
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    menu.Update(8.2);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!menu.IsIntroActive(), "the title intro ends after its complete sequence");
    const std::uint32_t introEvents = menu.ConsumeEvents();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((introEvents & Duke3DMenuSystem::IntroExplosionFirstSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroExplosionSecondSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroExplosionFinalSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroFlyBySound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroFinishSound) != 0,
            "the title reveal schedules the original timed sound cues");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((introEvents & Duke3DMenuSystem::IntroDrealmsPalette) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroTitlePalette) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroRestorePalette) != 0,
            "the title intro switches and restores the original palettes");

    BuildInputEvent enter;
    enter.type = BuildInputEventType::KeyDown;
    enter.key = BuildKey::Enter;
    /**
     * @brief Handles start intro for this part of the game.
     * @return The start intro value.
     */
    menu.StartIntro();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Checks whether intro active is true.
                 * @return The is intro active value.
                 */
                !menu.IsIntroActive() &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "pressing a key skips the intro without activating a menu item");
    const std::uint32_t skipEvents = menu.ConsumeEvents();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((skipEvents & Duke3DMenuSystem::IntroFinishSound) != 0 &&
                (skipEvents & Duke3DMenuSystem::IntroRestorePalette) != 0,
            "skipping the title intro queues its sound and palette restoration");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "new game opens the episode list");
    BuildInputEvent down;
    down.type = BuildInputEventType::KeyDown;
    down.key = BuildKey::Down;
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetSelectedEpisodeMap() == "E2L1.MAP",
            "episode menu keeps the selected map");
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Difficulty,
            "episode selection opens the skill menu");

    // The second ORDERING tile is the mouse pad/strategy guide page. A skill
    // screen must draw the menu panel and skill labels instead of that page.
    BuildEngine menuRenderEngine;
    BuildWorld menuRenderWorld;
    BuildEngineImports menuRenderImports;
    menuRenderImports.engine = &menuRenderEngine;
    menuRenderImports.world = &menuRenderWorld;

    BuildAssetManager menuRenderAssets;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menuRenderAssets.Initialize(menuRenderImports),
            "the skill-menu rendering fixture initializes its assets");
    /**
     * @brief Handles resize for this part of the game.
     * @return The resize value.
     */
    menuRenderWorld.tiles.resize(3300);
    const auto addMenuTestTile = [&menuRenderWorld](std::size_t index,
                                                        std::uint32_t width = 1,
                                                        std::uint32_t height = 1)
    {
        BuildTile tile;
        tile.width = width;
        tile.height = height;
        /**
         * @brief Handles resize for this part of the game.
         * @param height Height in pixels.
         * @return The resize value.
         */
        tile.pixels.resize(static_cast<std::size_t>(width) * height);
        menuRenderWorld.tiles[index] = std::move(tile);
    };
    /**
     * @brief Handles add menu test tile for this part of the game.
     * @return The add menu test tile value.
     */
    addMenuTestTile(2456, 320, 200);
    /**
     * @brief Handles add menu test tile for this part of the game.
     * @return The add menu test tile value.
     */
    addMenuTestTile(2457);
    /**
     * @brief Handles add menu test tile for this part of the game.
     * @return The add menu test tile value.
     */
    addMenuTestTile(3281, 320, 200);
    for (std::size_t index = 2929; index <= 3022; ++index)
        /**
         * @brief Handles add menu test tile for this part of the game.
         * @param index Index of the requested item.
         * @return The add menu test tile value.
         */
        addMenuTestTile(index);
    for (std::size_t index = 3270; index < 3274; ++index)
        /**
         * @brief Handles add menu test tile for this part of the game.
         * @param index Index of the requested item.
         * @return The add menu test tile value.
         */
        addMenuTestTile(index);

    RecordingGameView difficultyView;
    Duke3DSettings renderSettings;
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param difficultyView The difficulty view value used by this operation.
     * @param menuRenderAssets The menu render assets value used by this operation.
     * @param renderSettings The render settings value used by this operation.
     * @return The render value.
     */
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    const auto drewTile = [&difficultyView](std::uint32_t tile)
    {
        return std::find(difficultyView.drawnTiles.begin(),
                         /**
                          * @brief Handles end for this part of the game.
                          * @return The end value.
                          */
                         difficultyView.drawnTiles.end(), tile) !=
               /**
                * @brief Handles end for this part of the game.
                * @return The end value.
                */
               difficultyView.drawnTiles.end();
    };
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drewTile(2456) && drewTile(2457),
            "the skill menu draws its metal panel and heading bar");
    const auto panelDraw = std::find_if(difficultyView.tileDraws.begin(),
        /**
         * @brief Handles end for this part of the game.
         * @return The end value.
         */
        difficultyView.tileDraws.end(),
        [](const RecordingGameView::TileDraw &draw) { return draw.tile == 2456; });
    if (panelDraw == difficultyView.tileDraws.end())
    {
        std::cerr << "The metal menu background did not issue a tile draw\n";
    } else
    {
        std::cerr << "Metal menu draw bounds: left="
                  << panelDraw->centerX - panelDraw->width * 0.5f
                  << " top=" << panelDraw->centerY - panelDraw->height * 0.5f
                  << " right=" << panelDraw->centerX + panelDraw->width * 0.5f
                  << " bottom=" << panelDraw->centerY + panelDraw->height * 0.5f
                  << " viewport=640x480\n";
    }
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(panelDraw != difficultyView.tileDraws.end() &&
                panelDraw->centerX - panelDraw->width * 0.5f <= 0.01f &&
                panelDraw->centerY - panelDraw->height * 0.5f <= 0.01f &&
                panelDraw->centerX + panelDraw->width * 0.5f >= 639.99f &&
                panelDraw->centerY + panelDraw->height * 0.5f >= 479.99f,
            "the metal menu background covers the full viewport without side bars");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drewTile(2955),
            "the skill menu draws the first difficulty label");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::none_of(difficultyView.drawnTiles.begin(),
                         /**
                          * @brief Handles end for this part of the game.
                          * @return The end value.
                          */
                         difficultyView.drawnTiles.end(),
                         [](std::uint32_t tile)
                         {
                             return tile >= 3270 && tile < 3274;
                         }),
            "the skill menu does not draw How to Order artwork");

    /**
     * @brief Handles open loading for this part of the game.
     * @return The open loading value.
     */
    menu.OpenLoading("L.A. MELTDOWN");
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.drawnTiles.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.tileDraws.clear();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param difficultyView The difficulty view value used by this operation.
     * @param menuRenderAssets The menu render assets value used by this operation.
     * @param renderSettings The render settings value used by this operation.
     * @return The render value.
     */
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    const auto loadingDraw = std::find_if(difficultyView.tileDraws.begin(),
        /**
         * @brief Handles end for this part of the game.
         * @return The end value.
         */
        difficultyView.tileDraws.end(),
        [](const RecordingGameView::TileDraw &draw) { return draw.tile == 3281; });
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(loadingDraw != difficultyView.tileDraws.end() &&
                loadingDraw->centerX == 320.0f && loadingDraw->centerY == 240.0f &&
                loadingDraw->width == 640.0f && loadingDraw->height == 480.0f,
            "the loading screen uses the full-screen LOADSCREEN art");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drewTile(2944),
            "the loading screen displays the ENTERING label with the original font");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Loading,
            "the loading screen cannot be dismissed while a map transition is pending");

    /**
     * @brief Handles open loading for this part of the game.
     * @param true The true value used by this operation.
     * @return The open loading value.
     */
    menu.OpenLoading("LOADING...", true);
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.drawnTiles.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.tileDraws.clear();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param difficultyView The difficulty view value used by this operation.
     * @param menuRenderAssets The menu render assets value used by this operation.
     * @param renderSettings The render settings value used by this operation.
     * @return The render value.
     */
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drewTile(3281) && drewTile(2951),
            "the demo/save loading screen displays LOADSCREEN and LOADING text");

    // Shareware does not include the later LOADSCREEN ART tile. Its loading
    // state must use the existing metal panel rather than an ordering card.
    menuRenderWorld.tiles[3281] = {};
    /**
     * @brief Handles open loading for this part of the game.
     * @return The open loading value.
     */
    menu.OpenLoading("L.A. MELTDOWN");
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.drawnTiles.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    difficultyView.tileDraws.clear();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param difficultyView The difficulty view value used by this operation.
     * @param menuRenderAssets The menu render assets value used by this operation.
     * @param renderSettings The render settings value used by this operation.
     * @return The render value.
     */
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(drewTile(2456) && !drewTile(3270) && !drewTile(3281),
            "shareware loading uses the metal panel when LOADSCREEN is not part of its ART set");

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "the main menu can be reopened after dismissing the loading screen");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Difficulty,
            "episode selection is still available after the loading screen is dismissed");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles consume events for this part of the game.
     * @return The consume events value.
     */
    menu.ConsumeEvents();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::StartNewGame &&
                /**
                 * @brief Returns the current selected difficulty.
                 * @return The get selected difficulty value.
                 */
                menu.GetSelectedDifficulty() == 2,
            "skill selection starts a new game at the chosen difficulty");
    const std::uint32_t skillEvents = menu.ConsumeEvents();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((skillEvents & Duke3DMenuSystem::SkillVoiceHard) != 0 &&
                (skillEvents & Duke3DMenuSystem::MenuConfirmSound) == 0,
            "the third skill queues Duke's original voice line instead of the generic confirm sound");

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Options opens from the original main menu");
    BuildInputEvent optionsHomeForTest;
    optionsHomeForTest.type = BuildInputEventType::KeyDown;
    optionsHomeForTest.key = BuildKey::Home;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleDetail,
            "the first original Options row toggles Detail");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleShadows,
            "the second original Options row toggles Shadows");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::CycleScreenTilting,
            "the third original Options row cycles Screen Tilting");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsHomeForTest The options home for test value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHomeForTest);
    BuildInputEvent optionsEscape;
    optionsEscape.type = BuildInputEventType::KeyDown;
    optionsEscape.key = BuildKey::Escape;
    BuildInputEvent optionsHome;
    optionsHome.type = BuildInputEventType::KeyDown;
    optionsHome.key = BuildKey::Home;
    BuildInputEvent optionsEnd;
    optionsEnd.type = BuildInputEventType::KeyDown;
    optionsEnd.key = BuildKey::End;
    BuildInputEvent left;
    left.type = BuildInputEventType::KeyDown;
    left.key = BuildKey::Left;
    BuildInputEvent right = left;
    right.key = BuildKey::Right;

    for (int index = 0; index < 3; ++index) menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::ScreenSizeDown &&
                /**
                 * @brief Handles the input event received from the host.
                 * @param right The right value used by this operation.
                 * @return The handle input value.
                 */
                menu.HandleInput(right) == Duke3DMenuSystem::Action::ScreenSizeUp,
            "the original screen-size widget responds to Left and Right");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::BrightnessDown,
            "the original brightness widget responds to Left");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::SensitivityDown &&
                /**
                 * @brief Handles the input event received from the host.
                 * @param right The right value used by this operation.
                 * @return The handle input value.
                 */
                menu.HandleInput(right) == Duke3DMenuSystem::Action::SensitivityUp,
            "the original mouse-sensitivity widget responds to Left and Right");

    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from the ten-row Options page to its parent");

    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Options can be reopened");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles the input event received from the host.
     * @param optionsHome The options home value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHome);
    for (int index = 0; index < 7; ++index) menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Sounds,
            "the Sounds row opens the original seven-row submenu");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleSound,
            "the Sounds submenu toggles sound effects");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleMusic,
            "the Sounds submenu toggles music");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::SoundVolumeDown,
            "the original sound-volume slider responds to Left");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(right) == Duke3DMenuSystem::Action::MusicVolumeUp,
            "the original music-volume slider responds to Right");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleDukeTalk,
            "the Sounds submenu toggles Duke Talk");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleAmbience,
            "the Sounds submenu toggles Ambience");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleReverseStereo,
            "the Sounds submenu toggles Flip Stereo");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Escape returns from Sounds to Options");

    /**
     * @brief Handles the input event received from the host.
     * @param optionsHome The options home value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHome);
    for (int index = 0; index < 8; ++index) menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "the Parental Lock row opens its dedicated page");
    /**
     * @brief Sets the parental lock state to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @param false The false value used by this operation.
     * @return The set parental lock state value.
     */
    menu.SetParentalLockState(false, false);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleParentalLock,
            "Adult Mode can be enabled before a password has been configured");
    /**
     * @brief Sets the parental lock state to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param false The false value used by this operation.
     * @return The set parental lock state value.
     */
    menu.SetParentalLockState(true, false);
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalPassword,
            "Enter Password opens first-time password setup");
    BuildInputEvent passwordText;
    passwordText.type = BuildInputEventType::TextInput;
    passwordText.text[0] = 'h';
    passwordText.text[1] = 'u';
    passwordText.text[2] = 'n';
    passwordText.text[3] = 't';
    passwordText.text[4] = 'e';
    passwordText.text[5] = 'r';
    passwordText.text[6] = '2';
    passwordText.text[7] = '\0';
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(passwordText) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current password input.
                 * @return The get password input value.
                 */
                menu.GetPasswordInput() == "hunter2",
            "password text input accepts printable characters and stops at the NUL terminator");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SubmitParentalPassword,
            "Enter submits first-time parental password setup");
    /**
     * @brief Handles finish password entry for this part of the game.
     * @return The finish password entry value.
     */
    menu.FinishPasswordEntry();
    /**
     * @brief Sets the parental lock state to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param true The true value used by this operation.
     * @return The set parental lock state value.
     */
    menu.SetParentalLockState(true, true);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "password setup returns to the Adult Mode page");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsHome The options home value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHome);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalPassword,
            "turning Adult Mode off with a password configured requests the password challenge");
    passwordText.text[0] = 'w';
    passwordText.text[1] = 'r';
    passwordText.text[2] = 'o';
    passwordText.text[3] = 'n';
    passwordText.text[4] = 'g';
    passwordText.text[5] = '\0';
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(passwordText) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current password input.
                 * @return The get password input value.
                 */
                menu.GetPasswordInput() == "wrong",
            "password challenge accepts a candidate for verification");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SubmitParentalPassword,
            "password challenge submits the candidate for game-side verification");
    /**
     * @brief Handles finish password entry for this part of the game.
     * @return The finish password entry value.
     */
    menu.FinishPasswordEntry();
    /**
     * @brief Sets the parental lock state to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @param true The true value used by this operation.
     * @return The set parental lock state value.
     */
    menu.SetParentalLockState(true, true);
    /**
     * @brief Handles the input event received from the host.
     * @param optionsHome The options home value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHome);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalPassword,
            "Adult Mode remains locked until the candidate has been verified");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "Escape cancels password entry without leaving the Parental Lock page");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Escape returns from Parental Lock to Options");

    /**
     * @brief Handles the input event received from the host.
     * @param optionsHome The options home value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsHome);
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEnd The options end value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEnd);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleRecording,
            "the tenth Options row exposes demo recording");
    /**
     * @brief Handles the input event received from the host.
     * @param optionsEscape The options escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(optionsEscape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape exits the original Options page without an extra Back row");

    BuildInputEvent escape;
    escape.type = BuildInputEventType::KeyDown;
    escape.key = BuildKey::Escape;

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    for (int index = 0; index < 3; ++index) menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::HowToOrder,
            "the shareware main menu opens its original How to Order pages");
    const std::uint32_t navigationEvents = menu.ConsumeEvents();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((navigationEvents & Duke3DMenuSystem::MenuMoveSound) != 0 &&
                (navigationEvents & Duke3DMenuSystem::MenuConfirmSound) != 0,
            "menu navigation and confirmation queue stock UI sounds");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetContentPage() == 1,
            "How to Order advances through the original ART title cards");
    /**
     * @brief Handles the input event received from the host.
     * @param escape The escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(escape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from How to Order to the main menu");

    Duke3DMenuSystem registeredMenu;
    /**
     * @brief Sets the shareware edition to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set shareware edition value.
     */
    registeredMenu.SetSharewareEdition(false);
    /**
     * @brief Sets the episodes to the value supplied by the caller.
     * @return The set episodes value.
     */
    registeredMenu.SetEpisodes({ { "Episode 1", "E1L1.MAP" } });
    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    registeredMenu.OpenMain(false);
    for (int index = 0; index < 3; ++index) registeredMenu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    registeredMenu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(registeredMenu.GetScreen() == Duke3DMenuSystem::Screen::Help,
            "registered editions show Help instead of How to Order");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(registeredMenu.GetContentPage() == 0,
            "the registered Help screen starts on the original story page");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    registeredMenu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(registeredMenu.GetContentPage() == 1,
            "the registered Help screen advances to the original control page");
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    registeredMenu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(registeredMenu.GetContentPage() == 0,
            "the original Help pages wrap when advanced");
    /**
     * @brief Handles the input event received from the host.
     * @param escape The escape value used by this operation.
     * @return The handle input value.
     */
    registeredMenu.HandleInput(escape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(registeredMenu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from the original Help pages to the main menu");

    Duke3DMenuSystem atomicMenu;
    /**
     * @brief Sets the shareware edition to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set shareware edition value.
     */
    atomicMenu.SetSharewareEdition(false);
    /**
     * @brief Sets the episodes to the value supplied by the caller.
     * @return The set episodes value.
     */
    atomicMenu.SetEpisodes({
        { "L.A. MELTDOWN", "E1L1.MAP" },
        { "LUNAR APOCALYPSE", "E2L1.MAP" },
        { "SHRAPNEL CITY", "E3L1.MAP" },
        { "THE BIRTH", "E4L1.MAP" }
    });
    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    atomicMenu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    atomicMenu.HandleInput(enter);
    BuildInputEvent lastEpisode;
    lastEpisode.type = BuildInputEventType::KeyDown;
    lastEpisode.key = BuildKey::End;
    /**
     * @brief Handles the input event received from the host.
     * @param lastEpisode The last episode value used by this operation.
     * @return The handle input value.
     */
    atomicMenu.HandleInput(lastEpisode);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(atomicMenu.GetSelectedEpisodeMap() == "E4L1.MAP",
            "Atomic episode selection exposes the fourth episode when its map is available");

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    for (int index = 0; index < 4; ++index) menu.HandleInput(down);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Credits &&
                /**
                 * @brief Returns the current content page.
                 * @return The get content page value.
                 */
                menu.GetContentPage() == 0,
            "the Credits entry opens the first original credits page");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetContentPage() == 1,
            "credits navigation advances through the original ART pages");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetContentPage() == 2,
            "credits navigation reaches the final original ART page");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetContentPage() == 0,
            "credits navigation wraps to the first original ART page");
    /**
     * @brief Handles the input event received from the host.
     * @param escape The escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(escape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from Credits to the main menu");

    BuildInputEvent end;
    end.type = BuildInputEventType::KeyDown;
    end.key = BuildKey::End;
    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param end The end value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(end);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ConfirmQuit &&
                /**
                 * @brief Returns the current selection.
                 * @return The get selection value.
                 */
                menu.GetSelection() == 1,
            "quit confirmation defaults to No");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "confirming No returns to the main menu");

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param end The end value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(end);
    /**
     * @brief Handles the input event received from the host.
     * @param enter The enter value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(enter);
    BuildInputEvent up;
    up.type = BuildInputEventType::KeyDown;
    up.key = BuildKey::Up;
    /**
     * @brief Handles the input event received from the host.
     * @param up The up value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(up);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::Quit,
            "choosing Yes returns the quit action");

    /**
     * @brief Handles open main for this part of the game.
     * @param false The false value used by this operation.
     * @return The open main value.
     */
    menu.OpenMain(false);
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((menu.ConsumeEvents() & Duke3DMenuSystem::MenuMoveSound) != 0,
            "moving the menu cursor queues the original selection sound");
    /**
     * @brief Handles open pause for this part of the game.
     * @return The open pause value.
     */
    menu.OpenPause();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "the original in-game menu opens New Game through episode selection");
    /**
     * @brief Handles the input event received from the host.
     * @param escape The escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(escape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Pause,
            "backing out of episode selection returns to the in-game menu");
    /**
     * @brief Handles the input event received from the host.
     * @param down The down value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(down);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetSelection() == 1, "in-game menu moves from New Game to Save Game");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                /**
                 * @brief Returns the current screen.
                 * @return The get screen value.
                 */
                menu.GetScreen() == Duke3DMenuSystem::Screen::SaveGame,
            "the second in-game menu action opens the Save Game slot screen");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SaveSlot,
            "the first Save Game slot returns the save action");
    /**
     * @brief Handles the input event received from the host.
     * @param escape The escape value used by this operation.
     * @return The handle input value.
     */
    menu.HandleInput(escape);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Pause,
            "backing out of Save Game returns to the in-game menu");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(menu.HandleInput(escape) == Duke3DMenuSystem::Action::Resume,
            "escape resumes gameplay from the in-game menu");
}

/**
 * @brief Handles test enemy projectiles for this part of the game.
 */
static void TestEnemyProjectiles()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for enemy projectile test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite enemy;
    enemy.position = { 1100.0, 0.0, 8192.0 };
    enemy.sector = 0;
    enemy.status = 1;
    enemy.texture = 10;
    enemy.flags = 1;
    enemy.xRepeat = 16;
    enemy.yRepeat = 32;
    enemy.clipDistance = 32;
    const std::int32_t enemyIndex = imports.sprites->Create(enemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(enemyIndex >= 0, "ranged enemy sprite is created");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for enemy projectile test");
    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes for projectile test");
    Duke3DActorDefinition ranged;
    ranged.tile = 10;
    ranged.health = 100;
    ranged.moveSpeed = 0.0;
    ranged.contactDamage = 0;
    ranged.attackRange = 2048.0;
    ranged.collisionRadius = 64.0;
    ranged.detectionRange = 4096.0;
    ranged.attackInterval = 0.25;
    ranged.painDuration = 0.1;
    ranged.attackType = Duke3DActorAttackType::Ranged;
    ranged.projectileSpeed = 18000.0;
    ranged.projectileDamage = 9;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(ranged), "ranged enemy definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 1, "ranged enemy is registered");

    for (int frame = 0; frame < 40; ++frame)
        /**
         * @brief Advances game logic by one fixed simulation step.
         * @param player Player state used by this system.
         * @return The fixed update value.
         */
        actors.FixedUpdate(1.0 / 60.0, player);

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() < 100,
            "ranged enemy projectile can hit and damage the player");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetState(static_cast<std::size_t>(enemyIndex)) == Duke3DActorState::Attack,
            "ranged enemy enters its attack state");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}


/**
 * @brief Handles test weapon visual definitions for this part of the game.
 */
static void TestWeaponVisualDefinitions()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for weapon visual test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);

    const std::filesystem::path contentDirectory =
        std::filesystem::temp_directory_path() / "duke3d_weapon_visual_tests";
    std::filesystem::create_directories(contentDirectory);
    /**
     * @brief Returns the current imports.
     * @return The get imports value.
     */
    engine.GetImports().platform->SetGameContentDirectory(contentDirectory);
    {
        /**
         * @brief Handles definitions for this part of the game.
         * @param trunc The trunc value used by this operation.
         * @return The definitions value.
         */
        std::ofstream definitions(contentDirectory / "DUKE3D.WEAPONS", std::ios::trunc);
        definitions << "pistol 50 51 -1 -1 pistol_test\n";
        definitions << "rpg 52 53 54 55 rpg_test\n";
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(definitions.good(), "weapon visual test definitions are written");
    }

    for (std::size_t tileIndex = 50; tileIndex <= 55; ++tileIndex)
    {
        BuildTile tile;
        tile.width = 32;
        tile.height = 64;
        /**
         * @brief Handles resize for this part of the game.
         * @param u The u value used by this operation.
         * @return The resize value.
         */
        tile.pixels.resize(32u * 64u, 1);
        /**
         * @brief Handles require for this part of the game.
         * @param tileIndex The tile index value used by this operation.
         * @return The require value.
         */
        Require(engine.GetExports().assets->StoreTile(tileIndex, std::move(tile)),
                "weapon view tile is stored");
    }

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "weapon visual player initializes");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol),
            "pistol can be selected for weapon visual validation");
    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "weapon visual actor system initializes");
    Duke3DWeaponSystem weapons;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.Initialize(imports, player, actors),
            "weapon system reads configured view definitions");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetHudTile() == 50, "idle weapon tile is selected from configuration");

    BuildInputEvent press;
    press.type = BuildInputEventType::MouseButtonDown;
    press.mouseButton = 1;
    /**
     * @brief Handles the input event received from the host.
     * @param press The press value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(press);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.01);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetHudTile() == 51, "firing switches to the configured fire tile");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetHudRecoil() > 0.0f, "firing starts the weapon recoil animation");

    /**
     * @brief Handles reset transient state for this part of the game.
     * @return The reset transient state value.
     */
    weapons.ResetTransientState();
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().UnlockWeapon(Duke3DWeapon::RPG);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddAmmo(Duke3DAmmo::Rockets, 1);
    BuildInputEvent selectRpg;
    selectRpg.type = BuildInputEventType::KeyDown;
    selectRpg.key = BuildKey::Digit5;
    /**
     * @brief Handles the input event received from the host.
     * @param selectRpg The select rpg value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(selectRpg);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.1);
    /**
     * @brief Handles the input event received from the host.
     * @param press The press value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(press);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    weapons.FixedUpdate(0.01);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(weapons.GetActiveProjectileCount() == 1,
            "configured RPG projectile is launched");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(world.sprites.size() == 2,
            "projectile visuals are appended after the player sprite");
    /**
     * @brief Handles require for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The require value.
     */
    Require(world.sprites.back().texture == 54 && world.sprites.back().extra ==
                /**
                 * @brief Handles min for this part of the game.
                 * @return The min value.
                 */
                std::numeric_limits<std::int16_t>::min(),
            "projectile visual uses the configured tile and transient marker");

    BuildInputEvent release;
    release.type = BuildInputEventType::MouseButtonUp;
    release.mouseButton = 1;
    /**
     * @brief Handles the input event received from the host.
     * @param release The release value used by this operation.
     * @return The handle input value.
     */
    weapons.HandleInput(release);
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    weapons.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
    std::error_code error;
    std::filesystem::remove_all(contentDirectory, error);
}

/**
 * @brief Handles test atomic dmo files for this part of the game.
 */
static void TestAtomicDmoFiles()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for Atomic DMO test");
    const BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildDmoHeader header;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(BuildDemoSystem::MakeHeaderForMap("E1L1.MAP", 2, header),
            "stock episode map produces an Atomic DMO header");
    /**
     * @brief Handles require for this part of the game.
     * @param volumeNumber The volume number value used by this operation.
     * @return The require value.
     */
    Require(header.volumeNumber == 0 && header.levelNumber == 0 &&
                header.playerSkill == 2 && header.boardName.empty(),
            "stock map metadata uses the original volume and level fields");
    BuildDmoHeader secretLevelHeader;
    /**
     * @brief Handles require for this part of the game.
     * @param volumeNumber The volume number value used by this operation.
     * @return The require value.
     */
    Require(BuildDemoSystem::MakeHeaderForMap("E4L11.MAP", 3, secretLevelHeader) &&
                secretLevelHeader.volumeNumber == 3 &&
                secretLevelHeader.levelNumber == 10 &&
                /**
                 * @brief Handles empty for this part of the game.
                 * @return The empty value.
                 */
                secretLevelHeader.boardName.empty(),
            "two-digit secret levels use original DMO volume and level fields");

    BuildDemoSystem *dmo = imports.demos;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo != nullptr && dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "game imports expose the initialized engine-owned demo service");
    std::string error;
    /**
     * @brief Handles require for this part of the game.
     * @param header The header value used by this operation.
     * @return The require value.
     */
    Require(dmo->BeginRecording(header, &error), "Atomic DMO recording starts");
    const std::filesystem::path emptyPath =
        std::filesystem::temp_directory_path() / "duke3d_empty.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!dmo->EndRecording(emptyPath.string(), &error) &&
                /**
                 * @brief Returns the current mode.
                 * @return The get mode value.
                 */
                dmo->GetMode() == BuildDemoSystem::Mode::Recording,
            "empty recordings are rejected without writing an invalid DMO file");
    /**
     * @brief Stops the current action and clears its active state.
     * @return The stop value.
     */
    dmo->Stop();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!BuildDemoSystem::MakeHeaderForMap("E1L1.MAP", 4, secretLevelHeader),
            "DMO header rejects unsupported difficulty values");
    /**
     * @brief Handles require for this part of the game.
     * @param header The header value used by this operation.
     * @return The require value.
     */
    Require(dmo->BeginRecording(header, &error), "Atomic DMO recording restarts after empty rejection");
    constexpr std::size_t FrameCount = BuildDemoSystem::RecordsPerBatch + 1;
    for (std::size_t frame = 0; frame < FrameCount; ++frame)
    {
        BuildDmoInput input;
        input.angle = static_cast<std::int8_t>(static_cast<int>(frame % 80) - 40);
        input.horizon = static_cast<std::int8_t>(static_cast<int>(frame % 40) - 20);
        input.forward = frame % 2 == 0 ? 1200 : -1200;
        input.sideways = static_cast<std::int16_t>(static_cast<int>(frame % 200) - 100);
        input.bits = 1u << static_cast<unsigned int>(frame % 32);
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(dmo->RecordFrame(input), "Atomic DMO accepts each bounded input record");
    }

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "duke3d_atomic_v1_5_test.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->EndRecording(path.string(), &error),
            "Atomic DMO recording writes a native DMO file");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "Atomic DMO returns to idle after writing");

    std::vector<std::uint8_t> bytes;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.fileSystem->ReadFile(path.string(), bytes) &&
                /**
                 * @brief Handles size for this part of the game.
                 * @return The size value.
                 */
                bytes.size() > 675 + FrameCount * BuildDemoSystem::RecordSize / 2,
            "written DMO has a full header and compressed record payload");
    const std::uint32_t ticCount = static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
    /**
     * @brief Handles require for this part of the game.
     * @param ticCount The tic count value used by this operation.
     * @return The require value.
     */
    Require(ticCount == FrameCount && bytes[4] == BuildDemoSystem::AtomicVersion,
            "DMO header contains the original 32-bit tic count and version 116");
    /**
     * @brief Handles require for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @param episode Episode index to load.
     * @param level Level index to load.
     * @param skill The skill value used by this operation.
     * @return The require value.
     */
    Require(bytes[5] == 0 && bytes[6] == 0 && bytes[7] == 2 &&
                bytes[10] == 1 && bytes[11] == 0 && bytes[546] == 0,
            "DMO header stores episode, level, skill, single-player count and empty stock board name");

    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->BeginPlayback(path.string(), &error),
            "Atomic DMO reader opens a file produced by the native writer");
    /**
     * @brief Handles require for this part of the game.
     * @param playerCount The player count value used by this operation.
     * @return The require value.
     */
    Require(dmo->GetHeader().playerCount == 1 &&
                /**
                 * @brief Returns the current starting map.
                 * @return The get starting map value.
                 */
                dmo->GetStartingMap() == "E1L1.MAP" &&
                /**
                 * @brief Returns the current frame count.
                 * @return The get frame count value.
                 */
                dmo->GetFrameCount() == FrameCount,
            "DMO reader restores the stock map metadata and exact frame count");
    for (std::size_t frame = 0; frame < FrameCount; ++frame)
    {
        BuildDmoInput input;
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(dmo->ConsumeFrame(input), "DMO playback supplies every frame");
        /**
         * @brief Handles require for this part of the game.
         * @param angle Direction in Build's angle units.
         * @return The require value.
         */
        Require(input.angle == static_cast<std::int8_t>(static_cast<int>(frame % 80) - 40) &&
                    input.horizon == static_cast<std::int8_t>(static_cast<int>(frame % 40) - 20) &&
                    input.forward == (frame % 2 == 0 ? 1200 : -1200) &&
                    input.sideways == static_cast<std::int16_t>(static_cast<int>(frame % 200) - 100) &&
                    input.bits == (1u << static_cast<unsigned int>(frame % 32)),
                "DMO reader restores the exact 12-byte input record");
    }
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "DMO playback returns to idle after the last tic");

    /**
     * @brief Handles require for this part of the game.
     * @param header The header value used by this operation.
     * @return The require value.
     */
    Require(dmo->BeginRecording(header, &error),
            "Atomic DMO time-sampled recording starts");
    BuildDmoInput fixedRateInput;
    fixedRateInput.angle = 16;
    fixedRateInput.horizon = -4;
    fixedRateInput.forward = 40;
    fixedRateInput.sideways = -12;
    fixedRateInput.bits = 1u << 5;
    for (int index = 0; index < 60; ++index)
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(dmo->RecordTimeStep(1.0 / 60.0, fixedRateInput),
                "60 Hz engine updates can be accumulated into 26 Hz DMO tics");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->GetFrameCount() == 26,
            "one second of 60 Hz simulation produces exactly 26 original DMO tics");
    const std::filesystem::path sampledPath =
        std::filesystem::temp_directory_path() / "duke3d_atomic_sampled.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->EndRecording(sampledPath.string(), &error),
            "time-sampled DMO recording is written");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->BeginPlayback(sampledPath.string(), &error),
            "time-sampled DMO playback is opened");
    for (int index = 0; index < 60; ++index)
    {
        BuildDmoInput input;
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(dmo->AdvancePlaybackTime(1.0 / 60.0, input),
                "60 Hz playback clock supplies the current 26 Hz DMO tic");
        /**
         * @brief Handles require for this part of the game.
         * @param angle Direction in Build's angle units.
         * @return The require value.
         */
        Require(input.angle == 16 && input.horizon == -4 &&
                    input.forward == 40 && input.sideways == -12 &&
                    input.bits == (1u << 5),
                "time-sampled playback preserves the current DMO tic until its 26 Hz boundary");
    }
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle &&
                /**
                 * @brief Returns the current playback position.
                 * @return The get playback position value.
                 */
                dmo->GetPlaybackPosition() == 26,
            "one second of 60 Hz playback consumes exactly 26 DMO tics");

    BuildDmoHeader sharewareHeader = header;
    sharewareHeader.version = BuildDemoSystem::SharewareVersion;
    /**
     * @brief Handles require for this part of the game.
     * @param sharewareHeader The shareware header value used by this operation.
     * @return The require value.
     */
    Require(dmo->BeginRecording(sharewareHeader, &error),
            "shareware version-27 DMO recording starts");
    BuildDmoInput sharewareInput;
    sharewareInput.forward = 40;
    sharewareInput.bits = 1u << 2;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->RecordFrame(sharewareInput),
            "shareware DMO accepts a single input record");
    const std::filesystem::path sharewarePath =
        std::filesystem::temp_directory_path() / "duke3d_shareware_v27.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(dmo->EndRecording(sharewarePath.string(), &error),
            "shareware version-27 DMO file is written");
    /**
     * @brief Handles require for this part of the game.
     * @param version The version value used by this operation.
     * @return The require value.
     */
    Require(dmo->BeginPlayback(sharewarePath.string(), &error) &&
                /**
                 * @brief Returns the current header.
                 * @return The get header value.
                 */
                dmo->GetHeader().version == BuildDemoSystem::SharewareVersion,
            "DMO reader supports the original VOLUMEONE version byte 27");
    BuildDmoInput sharewareRead;
    /**
     * @brief Handles require for this part of the game.
     * @param forward The forward value used by this operation.
     * @return The require value.
     */
    Require(dmo->ConsumeFrame(sharewareRead) && sharewareRead.forward == 40 &&
                sharewareRead.bits == (1u << 2),
            "shareware DMO preserves its input record");
    /**
     * @brief Stops the current action and clears its active state.
     * @return The stop value.
     */
    dmo->Stop();

    std::vector<std::uint8_t> incompatible = bytes;
    incompatible[4] = 0;
    const std::filesystem::path incompatiblePath =
        std::filesystem::temp_directory_path() / "duke3d_old_version.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.fileSystem->WriteFile(incompatiblePath.string(), incompatible),
            "incompatible DMO fixture is written");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!dmo->BeginPlayback(incompatiblePath.string(), &error) &&
                /**
                 * @brief Handles find for this part of the game.
                 * @return The find value.
                 */
                error.find("version 0") != std::string::npos,
            "Atomic DMO reader rejects version-zero demos instead of misreading their different header");

    /**
     * @brief Handles truncated for this part of the game.
     * @return The truncated value.
     */
    std::vector<std::uint8_t> truncated(bytes.begin(), bytes.begin() + 100);
    const std::filesystem::path truncatedPath =
        std::filesystem::temp_directory_path() / "duke3d_truncated.DMO";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.fileSystem->WriteFile(truncatedPath.string(), truncated),
            "truncated DMO fixture is written");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!dmo->BeginPlayback(truncatedPath.string(), &error),
            "Atomic DMO reader rejects a truncated header");

    std::error_code removeError;
    std::filesystem::remove(path, removeError);
    std::filesystem::remove(emptyPath, removeError);
    std::filesystem::remove(incompatiblePath, removeError);
    std::filesystem::remove(truncatedPath, removeError);
    std::filesystem::remove(sampledPath, removeError);
    std::filesystem::remove(sharewarePath, removeError);
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test save slots for this part of the game.
 */
static void TestSaveSlots()
{
    std::string path;
    /**
     * @brief Handles require for this part of the game.
     * @param path File path used by this operation.
     * @return The require value.
     */
    Require(Duke3DSaveSlots::GetPath(1, path) && path == "Saves/SLOT1.SAV",
            "first save slot has a fixed safe path");
    /**
     * @brief Handles require for this part of the game.
     * @param path File path used by this operation.
     * @return The require value.
     */
    Require(Duke3DSaveSlots::GetPath(8, path) && path == "Saves/SLOT8.SAV",
            "last save slot has a fixed safe path");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!Duke3DSaveSlots::GetPath(0, path) &&
                /**
                 * @brief Returns the current path.
                 * @param path File path used by this operation.
                 * @return The get path value.
                 */
                !Duke3DSaveSlots::GetPath(9, path),
            "save slots reject numbers outside the supported range");
}

/**
 * @brief Handles test save and load for this part of the game.
 */
static void TestSaveAndLoad()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for save test");

    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    world.mapName = "save-test.map";
    world.walls[1].lotag = 5;
    world.walls[1].hitag = 2;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite enemy;
    enemy.position = { 900.0, 0.0, 8192.0 };
    enemy.sector = 0;
    enemy.status = 1;
    enemy.texture = 10;
    enemy.flags = 1;
    const std::int32_t enemyIndex = imports.sprites->Create(enemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(enemyIndex >= 0, "save test enemy sprite is created");

    Duke3DActorSystem actors;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.Initialize(imports), "actor system initializes for save test");
    Duke3DActorDefinition definition;
    definition.tile = 10;
    definition.health = 40;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.RegisterDefinition(definition), "save test actor definition is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.BuildActorsFromMap() == 1, "save test actor is registered");

    Duke3DPlayerController player;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.Initialize(imports), "player initializes for save test");
    /**
     * @brief Handles damage for this part of the game.
     * @return The damage value.
     */
    player.Damage(20);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddArmor(15);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddAmmo(Duke3DAmmo::Shells, 9);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 2);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Steroids, 1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Jetpack, 1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::NightVision, 1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::ProtectiveBoots, 1);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddKeycard(Duke3DKeycard::Red);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().SetLives(2);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddScore(400);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Steroids),
            "save test activates steroids");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "save test activates jetpack");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ScubaGear),
            "save test activates scuba gear");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::NightVision),
            "save test activates night vision");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ProtectiveBoots),
            "save test activates protective boots");
    Duke3DPlayerState::SaveData physicsSaveData = player.GetState().CaptureSaveData();
    physicsSaveData.airTicksRemaining = 123;
    physicsSaveData.drowningDamageAccumulator = 128;
    physicsSaveData.jetpackStartupTic = 7;
    physicsSaveData.fallDamageRandomSeed = 0x8badf00du;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetMutableState().RestoreSaveData(physicsSaveData),
            "save test configures non-default traversal counters");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.ApplyEffect(static_cast<std::size_t>(enemyIndex),
                Duke3DActorEffect::Shrunk, 8.0),
            "save test applies an actor condition");

    Duke3DPickupSystem pickups;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.Initialize(imports), "pickup system initializes for save test");
    /**
     * @brief Handles restore collected count for this part of the game.
     * @return The restore collected count value.
     */
    pickups.RestoreCollectedCount(3);

    Duke3DWorldInteraction interactions;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.Initialize(imports), "interactions initialize for save test");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.RegisterRule(5, 2, true, -4096.0, 1200.0),
            "save test interaction rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.ActivateByTag(5, 2), "save test starts a moving surface");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    interactions.FixedUpdate(0.1);

    Duke3DWorldSimulation worldSimulation;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldSimulation.Initialize(imports, player, interactions),
            "world simulation initializes for save test");
    BuildSprite savedBarrel;
    savedBarrel.position = { 3000.0, 3000.0, -1536.0 };
    savedBarrel.sector = 0;
    savedBarrel.status = 1;
    savedBarrel.texture = 11;
    savedBarrel.xRepeat = 16;
    savedBarrel.yRepeat = 16;
    const std::int32_t savedBarrelIndex = imports.sprites->Create(savedBarrel);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(savedBarrelIndex >= 0, "save test explosive sprite is created");
    Duke3DWorldObjectSystem worldObjects;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldObjects.Initialize(imports, player, worldSimulation, actors),
            "world object system initializes for save test");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldObjects.RegisterExplosiveTile(11, 30, 75, 256.0),
            "save test explosive barrel rule is registered");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldSimulation.RegisterWallMover(5, 2, 1, 1024.0, 0.0, 512.0),
            "save test moving wall rule is accepted");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldSimulation.ActivateByTag(5, 2), "save test starts a moving wall");
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @return The fixed update value.
     */
    worldSimulation.FixedUpdate(0.1);

    Duke3DScriptRuntime scripts;
    const std::string scriptSource =
        "event map_start\n"
        "    set quest_stage 17\n"
        "end\n";
    std::string error;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.LoadFromText(imports, player, interactions, scriptSource, &error),
            "save test script parses");
    /**
     * @brief Handles trigger map start for this part of the game.
     * @return The trigger map start value.
     */
    scripts.TriggerMapStart();

    BuildSprite transientProjectile;
    transientProjectile.position = { 128.0, 128.0, 0.0 };
    transientProjectile.sector = 0;
    transientProjectile.status = 96;
    transientProjectile.texture = 123;
    transientProjectile.extra = std::numeric_limits<std::int16_t>::min();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.sprites->Create(transientProjectile) >= 0,
            "transient projectile sprite is appended after map sprites");

    Duke3DEpisodeSystem episode;
    const std::string episodeText =
        "start SAVE-TEST.MAP\n"
        "level SAVE-TEST.MAP \"Save Test\" 120 NEXT.MAP -\n";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(episode.LoadFromText(episodeText, &error), "save test episode definition parses");
    /**
     * @brief Starts level.
     * @param mapName Name of the map to load or start.
     * @return The begin level value.
     */
    episode.BeginLevel(world.mapName);
    for (int second = 0; second < 12; ++second) episode.FixedUpdate(1.0);
    /**
     * @brief Handles add kill for this part of the game.
     * @return The add kill value.
     */
    episode.AddKill();

    Duke3DSaveSystem saveSystem;
    const std::filesystem::path savePath = "Duke3D_SaveLoad_Test.sav";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(saveSystem.Save(imports, player.GetState(), actors, interactions,
                            pickups, scripts, worldSimulation, worldObjects, episode,
                            /**
                             * @brief Handles string for this part of the game.
                             * @return The string value.
                             */
                            savePath.string(), &error),
            "game state is saved");

    const double savedCameraX = world.camera.position.x;
    const std::int32_t savedCeiling = world.sectors[0].ceilingZ;
    const std::int32_t savedWallX = world.walls[1].x;
    const double savedEnemyX = imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->position.x;
    const std::int32_t savedActorHealth = actors.GetHealth(static_cast<std::size_t>(enemyIndex));
    const double savedSteroidsTime = player.GetState().GetSteroidsRemaining();
    const double savedScubaTime = player.GetState().GetScubaRemaining();
    const double savedNightVisionTime = player.GetState().GetNightVisionRemaining();
    const double savedBootsTime = player.GetState().GetBootsRemaining();
    const std::int32_t savedAirTicks = player.GetState().GetAirTicksRemaining();
    const std::int32_t savedDrowningAccumulator =
        /**
         * @brief Returns the current game state.
         * @return The get state value.
         */
        player.GetState().GetDrowningDamageAccumulator();
    const std::uint8_t savedJetpackStartup = player.GetState().GetJetpackStartupTic();
    const std::uint32_t savedFallDamageSeed =
        /**
         * @brief Returns the current game state.
         * @return The get state value.
         */
        player.GetState().GetFallDamageRandomSeed();

    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().Damage(50);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().UpdateTimedEffects(20.0);
    /**
     * @brief Returns the current mutable state.
     * @return The get mutable state value.
     */
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 5);
    world.camera.position.x = 1800.0;
    world.sectors[0].ceilingZ = -7000;
    world.walls[1].x += 256;
    /**
     * @brief Handles get for this part of the game.
     * @return The get value.
     */
    imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->position.x = 2400.0;
    /**
     * @brief Applies damage to the current object or world.
     * @return The apply damage value.
     */
    actors.ApplyDamage(static_cast<std::size_t>(enemyIndex), 10);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldObjects.ApplyDamage(static_cast<std::size_t>(savedBarrelIndex), 10),
            "save test changes explosive health before loading");
    /**
     * @brief Handles restore collected count for this part of the game.
     * @return The restore collected count value.
     */
    pickups.RestoreCollectedCount(0);
    /**
     * @brief Handles restore variables for this part of the game.
     * @return The restore variables value.
     */
    scripts.RestoreVariables({ { "quest_stage", 99 } });

    const bool loaded = saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                                        pickups, scripts, worldSimulation, worldObjects, episode,
                                        /**
                                         * @brief Handles string for this part of the game.
                                         * @return The string value.
                                         */
                                        savePath.string(), &error);
    if (!loaded) std::cerr << "Save load error: " << error << '\n';
    /**
     * @brief Handles require for this part of the game.
     * @param loaded The loaded value used by this operation.
     * @return The require value.
     */
    Require(loaded, "game state is loaded");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == 80, "load restores player health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetArmor() == 15, "load restores player armor");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetAmmo(Duke3DAmmo::Shells) == 9,
            "load restores ammunition");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 2,
            "load restores inventory item counts");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().HasSteroidsActive() &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetSteroidsRemaining() == savedSteroidsTime,
            "load restores timed inventory effects");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().HasJetpackActive(),
            "load restores the active jetpack");
    /**
     * @brief Handles require for this part of the game.
     * @param scuba The scuba value used by this operation.
     * @return The require value.
     */
    Require(player.GetState().GetScubaRemaining() == savedScubaTime &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetNightVisionRemaining() == savedNightVisionTime &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetBootsRemaining() == savedBootsTime,
            "load restores scuba, night vision and protective boot timers");
    /**
     * @brief Handles require for this part of the game.
     * @param oxygen The oxygen value used by this operation.
     * @param progress The progress value used by this operation.
     * @return The require value.
     */
    Require(player.GetState().GetAirTicksRemaining() == savedAirTicks &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetDrowningDamageAccumulator() == savedDrowningAccumulator &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetJetpackStartupTic() == savedJetpackStartup &&
                /**
                 * @brief Returns the current game state.
                 * @return The get state value.
                 */
                player.GetState().GetFallDamageRandomSeed() == savedFallDamageSeed,
            "load restores oxygen, drowning progress, jetpack startup and fall-damage random state");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldObjects.CaptureSaveState().explosives.size() == 1 &&
                /**
                 * @brief Handles capture save state for this part of the game.
                 * @return The capture save state value.
                 */
                worldObjects.CaptureSaveState().explosives[0].health == 30,
            "load restores explosive barrel health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red),
            "load restores collected keycards");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetLives() == 2 && player.GetState().GetScore() == 400,
            "load restores lives and score");
    /**
     * @brief Handles require for this part of the game.
     * @param x The x value used by this operation.
     * @return The require value.
     */
    Require(world.camera.position.x == savedCameraX, "load restores the player camera");
    /**
     * @brief Handles require for this part of the game.
     * @param ceilingZ The ceiling z value used by this operation.
     * @return The require value.
     */
    Require(world.sectors[0].ceilingZ == savedCeiling, "load restores sector surface positions");
    /**
     * @brief Handles require for this part of the game.
     * @param x The x value used by this operation.
     * @return The require value.
     */
    Require(world.walls[1].x == savedWallX, "load restores moving wall positions");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(worldSimulation.GetActiveWallMoverCount() == 1,
            "load restores moving wall motion progress");
    /**
     * @brief Handles require for this part of the game.
     * @param map The map value used by this operation.
     * @return The require value.
     */
    Require(world.sprites.size() == 3,
            "save data excludes transient projectiles but keeps map, barrel and player sprites");
    /**
     * @brief Handles require for this part of the game.
     * @param x The x value used by this operation.
     * @return The require value.
     */
    Require(imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->position.x == savedEnemyX,
            "load restores map sprite positions");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetHealth(static_cast<std::size_t>(enemyIndex)) == savedActorHealth,
            "load restores actor health");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(actors.GetEffect(static_cast<std::size_t>(enemyIndex)) == Duke3DActorEffect::Shrunk,
            "load restores actor status effects");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(pickups.GetCollectedCount() == 3, "load restores the pickup count");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(scripts.GetVariables().at("quest_stage") == 17,
            "load restores script variables");
    /**
     * @brief Handles require for this part of the game.
     * @param elapsedSeconds The elapsed seconds value used by this operation.
     * @return The require value.
     */
    Require(episode.GetStats().elapsedSeconds == 12.0 && episode.GetStats().kills == 1,
            "load restores episode time and kill count");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(interactions.HasActiveMotion(), "load restores moving sector state");

    const std::int32_t healthBeforeWrongMapLoad = player.GetState().GetHealth();
    world.mapName = "another-map.map";
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             /**
                              * @brief Handles string for this part of the game.
                              * @return The string value.
                              */
                             pickups, scripts, worldSimulation, worldObjects, episode, savePath.string(), &error),
            "load rejects a save from another map");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == healthBeforeWrongMapLoad,
            "rejected map load does not change player state");
    world.mapName = "save-test.map";

    const std::int16_t originalWallTexture = world.walls[0].texture;
    world.walls[0].texture = static_cast<std::int16_t>(originalWallTexture + 1);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             /**
                              * @brief Handles string for this part of the game.
                              * @return The string value.
                              */
                             pickups, scripts, worldSimulation, worldObjects, episode, savePath.string(), &error),
            "load rejects a save when the map layout changed");
    world.walls[0].texture = originalWallTexture;

    std::vector<std::uint8_t> damagedSave;
    /**
     * @brief Handles require for this part of the game.
     * @param savePath The save path value used by this operation.
     * @return The require value.
     */
    Require(imports.fileSystem->ReadFile(savePath, damagedSave) && damagedSave.size() > 16,
            "saved data can be read for corruption test");
    damagedSave[12] ^= 0x40u;
    /**
     * @brief Handles require for this part of the game.
     * @param savePath The save path value used by this operation.
     * @return The require value.
     */
    Require(imports.fileSystem->WriteFile(savePath, damagedSave),
            "damaged save test data can be written");
    const std::int32_t healthBeforeDamagedLoad = player.GetState().GetHealth();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             /**
                              * @brief Handles string for this part of the game.
                              * @return The string value.
                              */
                             pickups, scripts, worldSimulation, worldObjects, episode, savePath.string(), &error),
            "load rejects a save with a broken check value");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(player.GetState().GetHealth() == healthBeforeDamagedLoad,
            "rejected damaged load does not change player state");

    std::error_code removeError;
    std::filesystem::remove(savePath, removeError);
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    scripts.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    worldObjects.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    worldSimulation.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    interactions.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    pickups.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    player.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    actors.Shutdown();
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine.Shutdown();
}

/**
 * @brief Handles test spawn rules for this part of the game.
 */
static void TestSpawnRules()
{
    BuildSprite start;
    start.texture = Duke3DSpawnRules::PlayerStartTile;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(Duke3DSpawnRules::IsExcludedFromSinglePlayer(start), "player start sprites are not drawn");

    BuildSprite pickup;
    pickup.texture = 41;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!Duke3DSpawnRules::IsExcludedFromSinglePlayer(pickup), "plain pickups are kept");
    pickup.palette = 1;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(Duke3DSpawnRules::IsExcludedFromSinglePlayer(pickup), "palette-marked pickups are multiplayer only");

    BuildSprite card;
    card.texture = 60;
    card.palette = 21;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!Duke3DSpawnRules::IsExcludedFromSinglePlayer(card), "keycard palette selects a color");

    BuildSprite enemy;
    enemy.texture = 1680;
    enemy.lotag = 2;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(Duke3DSpawnRules::IsAboveSkill(enemy, 1), "enemy above the chosen skill is dropped");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!Duke3DSpawnRules::IsAboveSkill(enemy, 2), "enemy at the chosen skill stays");

    enemy.flags = 0x0101u;
    Duke3DSpawnRules::Remove(enemy);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((enemy.flags & 0x8000u) != 0 && (enemy.flags & 0x0101u) == 0,
            "removed sprites are hidden and non-blocking");
}

/**
 * @brief Handles test map event vehicle for this part of the game.
 */
static void TestMapEventVehicle()
{
    BuildEngine engine;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine.Initialize(), "engine initializes for map event test");
    BuildWorld &world = engine.GetWorld();
    /**
     * @brief Handles build test room for this part of the game.
     * @param world Map and world data used by this operation.
     * @return The build test room value.
     */
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite vehicle;
    vehicle.position = { 0.0, 0.0, -20000.0 };
    vehicle.sector = 0;
    vehicle.texture = Duke3DMapEventSystem::CrashingVehicleTile;
    vehicle.angle = 0;
    vehicle.xRepeat = 64;
    vehicle.yRepeat = 64;
    const std::int32_t vehicleIndex = imports.sprites->Create(vehicle);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(vehicleIndex >= 0, "crashing vehicle sprite is created");

    Duke3DMapEventSystem events;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(events.Initialize(imports, nullptr), "map events initialize");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(events.GetVehicleCount() == 1, "map events find the vehicle");

    for (int i = 0; i < 60; ++i) events.FixedUpdate(1.0 / 30.0);
    const BuildSprite &flying = world.sprites[static_cast<std::size_t>(vehicleIndex)];
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flying.position.x > 1000.0, "vehicle advances along its heading");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(flying.position.z > -20000.0 + 60 * 300, "vehicle sinks while flying");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((flying.flags & 0x8000u) == 0, "vehicle is visible while flying");

    for (int i = 0; i < 30 * 9; ++i) events.FixedUpdate(1.0 / 30.0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require((world.sprites[static_cast<std::size_t>(vehicleIndex)].flags & 0x8000u) != 0,
            "vehicle disappears after its final explosion");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(events.GetShakeTicks() > 0 || world.sprites.size() > 1,
            "the crash produces an explosion effect");

    BuildCamera camera;
    const double startZ = camera.position.z;
    /**
     * @brief Applies camera shake to the current object or world.
     * @param camera Camera state to read or update.
     * @return The apply camera shake value.
     */
    events.ApplyCameraShake(camera);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(events.GetShakeTicks() == 0 || camera.position.z != startZ,
            "camera shake offsets the view while active");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    events.Shutdown();
}

/**
 * @brief Handles test duke3 d sound definition metadata for this part of the game.
 */
static void TestDuke3DSoundDefinitionMetadata()
{
    Duke3DSoundBank::NumberedSound definition;
    bool hasMetadata = false;
    std::string error;

    /**
     * @brief Handles valid for this part of the game.
     * @return The valid value.
     */
    std::istringstream valid("-120 240 200 29 -64");
    /**
     * @brief Handles require for this part of the game.
     * @param pitch The pitch value used by this operation.
     * @param priority The priority value used by this operation.
     * @return The require value.
     */
    Require(Duke3DSoundBank::ParseMetadataFields(valid, definition, hasMetadata, &error),
            "sound definitions accept complete pitch, priority, flag and distance metadata");
    /**
     * @brief Handles require for this part of the game.
     * @param pitchMin The pitch min value used by this operation.
     * @return The require value.
     */
    Require(hasMetadata && definition.pitchMin == -120 && definition.pitchMax == 240 &&
            definition.priority == 200 && definition.flags == 29 &&
            definition.volumeAdjustment == -64,
            "sound definition metadata keeps every original field");

    std::istringstream absent;
    /**
     * @brief Handles require for this part of the game.
     * @param hasMetadata The has metadata value used by this operation.
     * @return The require value.
     */
    Require(Duke3DSoundBank::ParseMetadataFields(absent, definition, hasMetadata, &error) &&
            !hasMetadata,
            "sound aliases can omit optional manifest metadata");

    /**
     * @brief Handles invalid for this part of the game.
     * @return The invalid value.
     */
    std::istringstream invalid("-120 240 256 1 0");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!Duke3DSoundBank::ParseMetadataFields(invalid, definition, hasMetadata, &error) &&
            /**
             * @brief Handles empty for this part of the game.
             * @return The empty value.
             */
            !error.empty(),
            "sound definitions reject priorities outside the original byte range");

    /**
     * @brief Handles require for this part of the game.
     * @param LoopFlag The loop flag value used by this operation.
     * @return The require value.
     */
    Require(Duke3DSoundBank::LoopFlag == 1 &&
            Duke3DSoundBank::ReservedFlag == 2 &&
            Duke3DSoundBank::PlayerVoiceFlag == 4 &&
            Duke3DSoundBank::ParentalLockFlag == 8 &&
            Duke3DSoundBank::GlobalFlag == 16 &&
            Duke3DSoundBank::DukeTagFlag == 128,
            "sound flags retain their original bit values");
}

/**
 * @brief Handles append sound test u32 for this part of the game.
 * @param data Game data used by this operation.
 * @param value Value to set or check.
 */
static void AppendSoundTestU32(std::vector<std::uint8_t> &data, std::uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8)
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        data.push_back(static_cast<std::uint8_t>((value >> shift) & 0xff));
}

/**
 * @brief Handles append sound test u16 for this part of the game.
 * @param data Game data used by this operation.
 * @param value Value to set or check.
 */
static void AppendSoundTestU16(std::vector<std::uint8_t> &data, std::uint16_t value)
{
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>(value & 0xff));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    data.push_back(static_cast<std::uint8_t>(value >> 8));
}

/**
 * @brief Handles append sound test text for this part of the game.
 * @param data Game data used by this operation.
 * @param value Value to set or check.
 */
static void AppendSoundTestText(std::vector<std::uint8_t> &data, const std::string &value)
{
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    data.insert(data.end(), value.begin(), value.end());
}

/**
 * @brief Handles make sound test wav for this part of the game.
 * @return The make sound test wav value.
 */
static std::vector<std::uint8_t> MakeSoundTestWav()
{
    /**
     * @brief Handles pcm for this part of the game.
     * @return The pcm value.
     */
    std::vector<std::uint8_t> pcm(8000 * 2, 0);
    for (std::size_t frame = 0; frame < 8000; ++frame)
    {
        const std::int16_t sample = static_cast<std::int16_t>((frame % 80) * 500 - 20000);
        pcm[frame * 2] = static_cast<std::uint8_t>(sample & 0xff);
        pcm[frame * 2 + 1] = static_cast<std::uint8_t>(
            (static_cast<std::uint16_t>(sample) >> 8) & 0xff);
    }

    std::vector<std::uint8_t> wav;
    /**
     * @brief Handles append sound test text for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test text value.
     */
    AppendSoundTestText(wav, "RIFF");
    /**
     * @brief Handles append sound test u32 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u32 value.
     */
    AppendSoundTestU32(wav, static_cast<std::uint32_t>(36 + pcm.size()));
    /**
     * @brief Handles append sound test text for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test text value.
     */
    AppendSoundTestText(wav, "WAVEfmt ");
    /**
     * @brief Handles append sound test u32 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u32 value.
     */
    AppendSoundTestU32(wav, 16);
    /**
     * @brief Handles append sound test u16 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u16 value.
     */
    AppendSoundTestU16(wav, 1);
    /**
     * @brief Handles append sound test u16 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u16 value.
     */
    AppendSoundTestU16(wav, 1);
    /**
     * @brief Handles append sound test u32 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u32 value.
     */
    AppendSoundTestU32(wav, 8000);
    /**
     * @brief Handles append sound test u32 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u32 value.
     */
    AppendSoundTestU32(wav, 16000);
    /**
     * @brief Handles append sound test u16 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u16 value.
     */
    AppendSoundTestU16(wav, 2);
    /**
     * @brief Handles append sound test u16 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u16 value.
     */
    AppendSoundTestU16(wav, 16);
    /**
     * @brief Handles append sound test text for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test text value.
     */
    AppendSoundTestText(wav, "data");
    /**
     * @brief Handles append sound test u32 for this part of the game.
     * @param wav The wav value used by this operation.
     * @return The append sound test u32 value.
     */
    AppendSoundTestU32(wav, static_cast<std::uint32_t>(pcm.size()));
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    wav.insert(wav.end(), pcm.begin(), pcm.end());
    return wav;
}

/**
 * @brief Handles test duke3 d sound bank playback for this part of the game.
 */
static void TestDuke3DSoundBankPlayback()
{
    auto engine = std::make_unique<BuildEngine>();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine->ConfigureRenderer(nullptr), "sound bank test disables the renderer");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(engine->Initialize(), "engine initializes for sound bank tests");
    /**
     * @brief Handles build test room for this part of the game.
     * @return The build test room value.
     */
    BuildTestRoom(engine->GetWorld());
    BuildGameImports imports = MakeGameImports(engine->GetImports());

    BuildFileSystem *fileSystem = imports.fileSystem;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(fileSystem != nullptr, "sound bank receives the engine file system");

    /**
     * @brief Stores or manages the file backup data used by this part of the project.
     */
    struct FileBackup
    {
        const char *path = nullptr;
        std::vector<std::uint8_t> data;
        bool existed = false;
    };
    std::array<FileBackup, 4> backups = {{
        { "DUKE3D.SOUNDS", {}, false },
        { "DEFS.CON", {}, false },
        { "USER.CON", {}, false },
        { "TEST.WAV", {}, false }
    }};
    for (FileBackup &backup : backups)
        backup.existed = fileSystem->ReadFile(backup.path, backup.data);

    std::ostringstream manifest;
    static constexpr const char *RequiredAliases[] = {
        "enemy_death", "enemy_pain", "player_pain", "kick_fire", "pistol_fire",
        "shotgun_fire", "chaingun_fire", "rpg_fire", "pipebomb_throw",
        "bullet_impact", "explosion"
    };
    for (const char *alias : RequiredAliases)
        manifest << alias << " TEST.WAV\n";
    manifest << "custom_metadata TEST.WAV -50 50 150 0 24\n";
    for (int index = 0; index < 16; ++index)
        manifest << "extra_" << index << " TEST.WAV\n";

    std::ostringstream definitions;
    std::ostringstream userSounds;
    definitions << "define PISTOL_FIRE 2\n"
                << "define DUKE_LAND_HURT 4\n"
                << "define LOCKED_TEST 5\n"
                << "define AMBIENT_TEST 6\n"
                << "define LOOP_TEST 7\n"
                << "define AMBIENCE_START 8\n"
                << "define AMBIENCE_END 9\n";
    userSounds << "definesound PISTOL_FIRE TEST.WAV -120 120 123 16 -64\n"
               << "definesound DUKE_LAND_HURT TEST.WAV -20 20 80 4 0\n"
               << "definesound LOCKED_TEST TEST.WAV 0 0 80 8 0\n"
               << "definesound AMBIENT_TEST TEST.WAV 0 0 80 2 0\n"
               << "definesound LOOP_TEST TEST.WAV 0 0 80 1 0\n"
               << "definesound AMBIENCE_START TEST.WAV 0 0 80 1 0\n"
               << "definesound AMBIENCE_END TEST.WAV 0 0 80 0 0\n";
    for (int index = 0; index < 16; ++index)
    {
        definitions << "define TEST_SOUND_" << index << " " << (100 + index) << '\n';
        userSounds << "definesound TEST_SOUND_" << index
                   << " TEST.WAV 0 0 10 0 0\n";
    }
    definitions << "define TEST_HIGH_PRIORITY 116\n";
    userSounds << "definesound TEST_HIGH_PRIORITY TEST.WAV 0 0 255 0 0\n";

    const auto bytes = [](const std::string &value)
    {
        return std::vector<std::uint8_t>(value.begin(), value.end());
    };
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(fileSystem->WriteFile("DUKE3D.SOUNDS", bytes(manifest.str())) &&
            /**
             * @brief Handles write file for this part of the game.
             * @return The write file value.
             */
            fileSystem->WriteFile("DEFS.CON", bytes(definitions.str())) &&
            /**
             * @brief Handles write file for this part of the game.
             * @return The write file value.
             */
            fileSystem->WriteFile("USER.CON", bytes(userSounds.str())) &&
            /**
             * @brief Handles write file for this part of the game.
             * @return The write file value.
             */
            fileSystem->WriteFile("TEST.WAV", MakeSoundTestWav()),
            "sound bank test writes temporary sound, alias and definition assets");

    const std::uint32_t originalMaximumVoices = imports.audio->GetMaximumVoices();
    Duke3DSoundBank sounds;
    std::string error;
    const bool initialized = sounds.Initialize(imports, &error);
    /**
     * @brief Handles require for this part of the game.
     * @param initialized The initialized value used by this operation.
     * @return The require value.
     */
    Require(initialized, error.empty() ?
        /**
         * @brief Handles c_str for this part of the game.
         * @return The c_str value.
         */
        "sound bank initializes from temporary assets" : error.c_str());
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetMaximumVoices() == Duke3DSoundBank::DefaultMaximumVoices,
            "Duke3D applies its original eight-voice effects limit");

    const Duke3DSoundBank::NumberedSound *pistol = sounds.FindNumberedSound(2);
    const Duke3DSoundBank::NumberedSound *pistolAlias =
        /**
         * @brief Finds alias definition using the supplied value.
         * @return The find alias definition value.
         */
        sounds.FindAliasDefinition("pistol_fire");
    /**
     * @brief Handles require for this part of the game.
     * @param priority The priority value used by this operation.
     * @return The require value.
     */
    Require(pistol && pistolAlias && pistol->priority == 123 &&
            pistol->pitchMin == -120 && pistol->pitchMax == 120 &&
            pistol->flags == Duke3DSoundBank::GlobalFlag &&
            pistol->volumeAdjustment == -64 &&
            pistolAlias->number == 2 && pistolAlias->priority == 123,
            "legacy numbered and alias definitions preserve pitch, priority, flags and distance offset");

    const Duke3DSoundBank::NumberedSound *custom =
        /**
         * @brief Finds alias definition using the supplied value.
         * @return The find alias definition value.
         */
        sounds.FindAliasDefinition("custom_metadata");
    /**
     * @brief Handles require for this part of the game.
     * @param pitchMin The pitch min value used by this operation.
     * @return The require value.
     */
    Require(custom && custom->pitchMin == -50 && custom->pitchMax == 50 &&
            custom->priority == 150 && custom->volumeAdjustment == 24,
            "explicit sound manifest metadata overrides legacy defaults");

    const BuildVoiceHandle directVoice = sounds.PlayNumbered(2);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(directVoice > 0,
            "numbered sounds can use the direct non-positional playback path");

    const BuildVoiceHandle firstOwnedVoice = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 42);
    const BuildVoiceHandle positional = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 42);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(firstOwnedVoice > 0 && positional > 0 &&
            /**
             * @brief Checks whether active is true.
             * @param firstOwnedVoice The first owned voice value used by this operation.
             * @return The is active value.
             */
            !imports.audio->IsActive(firstOwnedVoice),
            "a positioned sound replaces its previous voice from the same source owner");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(sounds.UpdateVoicePosition(positional,
        { 1536.0, 512.0, -1536.0 }, 0),
        "active positional aliases update their pan and distance");

    /**
     * @brief Handles stop voice for this part of the game.
     * @param positional The positional value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(positional);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(!imports.audio->IsActive(positional) &&
            /**
             * @brief Checks whether active is true.
             * @param directVoice The direct voice value used by this operation.
             * @return The is active value.
             */
            imports.audio->IsActive(directVoice),
            /**
             * @brief Handles sound for this part of the game.
             * @return The sound value.
             */
            "stopping managed positional voices leaves direct sound() voices active");
    /**
     * @brief Handles stop voice for this part of the game.
     * @param directVoice The direct voice value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(directVoice);

    const BuildVoiceHandle oldestVoice = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 70);
    const BuildVoiceHandle middleVoice = sounds.PlayAt(
        "pistol_fire", { 1088.0, 512.0, -1536.0 }, 0, {}, 71);
    const BuildVoiceHandle newestVoice = sounds.PlayAt(
        "pistol_fire", { 1152.0, 512.0, -1536.0 }, 0, {}, 72);
    const BuildVoiceHandle replacementVoice = sounds.PlayAt(
        "pistol_fire", { 1216.0, 512.0, -1536.0 }, 0, {}, 73);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(oldestVoice > 0 && middleVoice > 0 && newestVoice > 0 &&
            replacementVoice > 0 &&
            /**
             * @brief Checks whether active is true.
             * @param oldestVoice The oldest voice value used by this operation.
             * @return The is active value.
             */
            imports.audio->IsActive(oldestVoice) &&
            /**
             * @brief Checks whether active is true.
             * @param middleVoice The middle voice value used by this operation.
             * @return The is active value.
             */
            !imports.audio->IsActive(middleVoice) &&
            /**
             * @brief Checks whether active is true.
             * @param newestVoice The newest voice value used by this operation.
             * @return The is active value.
             */
            !imports.audio->IsActive(newestVoice) &&
            /**
             * @brief Checks whether active is true.
             * @param replacementVoice The replacement voice value used by this operation.
             * @return The is active value.
             */
            imports.audio->IsActive(replacementVoice),
            "new positional owners replace the most recent voice once two are active");
    /**
     * @brief Handles stop voice for this part of the game.
     * @param oldestVoice The oldest voice value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(oldestVoice);
    /**
     * @brief Handles stop voice for this part of the game.
     * @param middleVoice The middle voice value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(middleVoice);
    /**
     * @brief Handles stop voice for this part of the game.
     * @param replacementVoice The replacement voice value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(replacementVoice);

    /**
     * @brief Sets the voices enabled to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set voices enabled value.
     */
    sounds.SetVoicesEnabled(false);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(sounds.PlayNumbered(4) == 0,
            "the voice option blocks definitions marked as player voice");
    /**
     * @brief Sets the voices enabled to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set voices enabled value.
     */
    sounds.SetVoicesEnabled(true);
    const BuildVoiceHandle playerVoice = sounds.PlayAt(
        "player_pain", { 1024.0, 512.0, -1536.0 }, 0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(playerVoice > 0 && sounds.PlayNumberedAt(4,
                { 1536.0, 512.0, -1536.0 }, 0) == 0,
            "positioned player voices share one active voice channel");
    /**
     * @brief Handles stop voice for this part of the game.
     * @param playerVoice The player voice value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(playerVoice);

    /**
     * @brief Sets the parental lock to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set parental lock value.
     */
    sounds.SetParentalLock(true);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(sounds.PlayNumbered(5) == 0,
            "parental lock blocks definitions carrying the parental-lock flag");
    /**
     * @brief Sets the parental lock to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set parental lock value.
     */
    sounds.SetParentalLock(false);

    /**
     * @brief Sets the ambience enabled to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set ambience enabled value.
     */
    sounds.SetAmbienceEnabled(false);
    const BuildVoiceHandle directWhenAmbienceDisabled = sounds.PlayNumbered(6);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(directWhenAmbienceDisabled > 0,
            "the map-emitter flag does not mute ordinary direct sound playback");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(sounds.PlayNumberedAt(6, { 1024.0, 512.0, -1536.0 },
                0, {}, true, 91) == 0,
            "the ambience setting blocks map-emitter playback");
    /**
     * @brief Handles stop voice for this part of the game.
     * @param directWhenAmbienceDisabled The direct when ambience disabled value used by this operation.
     * @return The stop voice value.
     */
    sounds.StopVoice(directWhenAmbienceDisabled);
    /**
     * @brief Sets the ambience enabled to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set ambience enabled value.
     */
    sounds.SetAmbienceEnabled(true);

    const BuildVoiceHandle directAmbientVoice = sounds.PlayNumbered(6);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(directAmbientVoice > 0,
            /**
             * @brief Handles sound for this part of the game.
             * @return The sound value.
             */
            "ambient sound definitions can also use direct sound() playback");

    std::array<BuildVoiceHandle, 4> ambientVoices{};
    for (std::size_t index = 0; index < ambientVoices.size(); ++index)
    {
        ambientVoices[index] = sounds.PlayNumberedAt(6,
            { 1024.0 + static_cast<double>(index * 64), 512.0, -1536.0 },
            0, {}, true, static_cast<std::int32_t>(index + 1));
        /**
         * @brief Handles require for this part of the game.
         * @return The require value.
         */
        Require(ambientVoices[index] > 0,
                "ambient-compatible sounds can overlap up to the four-voice limit");
    }
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(sounds.PlayNumberedAt(6, { 1536.0, 512.0, -1536.0 },
                0, {}, true, 5) == 0,
            "ambient-compatible sounds stop at the four-instance limit");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->IsActive(directAmbientVoice),
            /**
             * @brief Handles sound for this part of the game.
             * @return The sound value.
             */
            "direct sound() playback does not consume a positional ambient slot");

    /**
     * @brief Handles stop all sounds for this part of the game.
     * @return The stop all sounds value.
     */
    sounds.StopAllSounds();
    const BuildVoiceHandle loop = sounds.PlayNumberedAt(
        7, { 1024.0, 512.0, -1536.0 }, 0, {}, false, 100);
    /**
     * @brief Handles require for this part of the game.
     * @param false The false value used by this operation.
     * @return The require value.
     */
    Require(loop > 0 && sounds.PlayNumberedAt(
                7, { 1088.0, 512.0, -1536.0 }, 0, {}, false, 101) == 0,
            "positioned loop definitions do not start duplicate instances");
    /**
     * @brief Handles stop all sounds for this part of the game.
     * @return The stop all sounds value.
     */
    sounds.StopAllSounds();

    BuildSprite musicAndSfx;
    musicAndSfx.position = { 1024.0, 512.0, -1536.0 };
    musicAndSfx.sector = 0;
    musicAndSfx.texture = Duke3DMapEventSystem::AmbientMarkerTile;
    musicAndSfx.lotag = 8;
    musicAndSfx.hitag = 9;
    /**
     * @brief Returns the current world.
     * @return The get world value.
     */
    engine->GetWorld().sprites.push_back(musicAndSfx);

    Duke3DMapEventSystem mapEvents;
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(mapEvents.Initialize(imports, &sounds) &&
            /**
             * @brief Returns the current emitter count.
             * @return The get emitter count value.
             */
            mapEvents.GetEmitterCount() == 1,
            "MUSICANDSFX marker is registered from its map sprite");
    /**
     * @brief Handles on sector activated for this part of the game.
     * @return The on sector activated value.
     */
    mapEvents.OnSectorActivated(0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "first sector activation starts the lotag sound");
    /**
     * @brief Handles on sector activated for this part of the game.
     * @return The on sector activated value.
     */
    mapEvents.OnSectorActivated(0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "second activation plays hitag and stops the looped lotag voice");
    /**
     * @brief Handles on sector activated for this part of the game.
     * @return The on sector activated value.
     */
    mapEvents.OnSectorActivated(0);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "third activation plays lotag and stops the previous hitag voice");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    mapEvents.Shutdown();
    /**
     * @brief Handles stop all sounds for this part of the game.
     * @return The stop all sounds value.
     */
    sounds.StopAllSounds();

    const std::vector<std::uint8_t> externalWav = MakeSoundTestWav();
    const BuildSoundId externalSound = imports.audio->LoadSound(
        /**
         * @brief Handles data for this part of the game.
         * @return The data value.
         */
        externalWav.data(), externalWav.size(), &error);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(externalSound >= 0, "an unrelated engine-owned sound can be loaded");
    const BuildVoiceHandle externalVoice = imports.audio->Play(externalSound);
    const BuildVoiceHandle managedVoice = sounds.PlayNumbered(7);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(externalVoice > 0 && managedVoice > 0,
            "managed and unrelated engine voices can play at the same time");
    /**
     * @brief Handles stop all sounds for this part of the game.
     * @return The stop all sounds value.
     */
    sounds.StopAllSounds();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->IsActive(externalVoice) &&
            /**
             * @brief Checks whether active is true.
             * @param managedVoice The managed voice value used by this operation.
             * @return The is active value.
             */
            !imports.audio->IsActive(managedVoice),
            "Duke3D stop-all stops only voices owned by the sound bank");
    /**
     * @brief Stops the current action and clears its active state.
     * @param externalVoice The external voice value used by this operation.
     * @return The stop value.
     */
    imports.audio->Stop(externalVoice);
    /**
     * @brief Handles unload sound for this part of the game.
     * @param externalSound The external sound value used by this operation.
     * @return The unload sound value.
     */
    imports.audio->UnloadSound(externalSound);

    std::vector<BuildVoiceHandle> lowPriorityVoices;
    /**
     * @brief Handles reserve for this part of the game.
     * @param DefaultMaximumVoices The default maximum voices value used by this operation.
     * @return The reserve value.
     */
    lowPriorityVoices.reserve(Duke3DSoundBank::DefaultMaximumVoices);
    for (int number = 100; number < 104; ++number)
    {
        for (int instance = 0; instance < 2; ++instance)
        {
            const BuildVoiceHandle handle = sounds.PlayNumbered(number);
            /**
             * @brief Handles require for this part of the game.
             * @return The require value.
             */
            Require(handle > 0, "normal-priority sounds use available mixer voices");
            /**
             * @brief Handles push_back for this part of the game.
             * @param handle The handle value used by this operation.
             * @return The push_back value.
             */
            lowPriorityVoices.push_back(handle);
        }
    }
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetActiveVoiceCount() == Duke3DSoundBank::DefaultMaximumVoices,
            "the test fills every Duke3D mixer voice with low-priority sounds");
    const BuildVoiceHandle highPriority = sounds.PlayNumbered(116);
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(highPriority > 0 && imports.audio->IsActive(highPriority),
            "a higher-priority sound can acquire a voice from a full mixer");
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(std::any_of(lowPriorityVoices.begin(), lowPriorityVoices.end(),
        [&imports](BuildVoiceHandle handle) { return !imports.audio->IsActive(handle); }),
        "a high-priority sound replaces a lower-priority active voice");

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    sounds.Shutdown();
    /**
     * @brief Handles require for this part of the game.
     * @return The require value.
     */
    Require(imports.audio->GetMaximumVoices() == originalMaximumVoices,
            "sound bank restores the engine's previous mixer voice limit");
    for (const FileBackup &backup : backups)
    {
        if (backup.existed)
            /**
             * @brief Handles require for this part of the game.
             * @param path File path used by this operation.
             * @return The require value.
             */
            Require(fileSystem->WriteFile(backup.path, backup.data),
                    "original sound test asset is restored");
        else
            /**
             * @brief Handles require for this part of the game.
             * @return The require value.
             */
            Require(fileSystem->DeleteFile(backup.path),
                    "temporary sound test asset is removed");
    }
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine->Shutdown();
}

/**
 * @brief Handles run duke3 d gameplay tests for this part of the game.
 * @return The run duke3 d gameplay tests value.
 */
int RunDuke3DGameplayTests()
{
    /**
     * @brief Handles test duke3 d sound definition metadata for this part of the game.
     * @return The test duke3 d sound definition metadata value.
     */
    TestDuke3DSoundDefinitionMetadata();
    /**
     * @brief Handles test duke3 d sound bank playback for this part of the game.
     * @return The test duke3 d sound bank playback value.
     */
    TestDuke3DSoundBankPlayback();
    /**
     * @brief Handles test map event vehicle for this part of the game.
     * @return The test map event vehicle value.
     */
    TestMapEventVehicle();
    /**
     * @brief Handles test spawn rules for this part of the game.
     * @return The test spawn rules value.
     */
    TestSpawnRules();
    /**
     * @brief Handles test player state for this part of the game.
     * @return The test player state value.
     */
    TestPlayerState();
    /**
     * @brief Handles test player movement for this part of the game.
     * @return The test player movement value.
     */
    TestPlayerMovement();
    /**
     * @brief Handles test player special traversal physics for this part of the game.
     * @return The test player special traversal physics value.
     */
    TestPlayerSpecialTraversalPhysics();
    /**
     * @brief Handles test player fall reactions for this part of the game.
     * @return The test player fall reactions value.
     */
    TestPlayerFallReactions();
    /**
     * @brief Handles test player collision and geometry for this part of the game.
     * @return The test player collision and geometry value.
     */
    TestPlayerCollisionAndGeometry();
    /**
     * @brief Handles test traversal rules for this part of the game.
     * @return The test traversal rules value.
     */
    TestTraversalRules();
    /**
     * @brief Handles test actors weapons and pickups for this part of the game.
     * @return The test actors weapons and pickups value.
     */
    TestActorsWeaponsAndPickups();
    /**
     * @brief Handles test actor state machine for this part of the game.
     * @return The test actor state machine value.
     */
    TestActorStateMachine();
    /**
     * @brief Handles test built in actor tile mappings for this part of the game.
     * @return The test built in actor tile mappings value.
     */
    TestBuiltInActorTileMappings();
    /**
     * @brief Handles test weapon and inventory framework for this part of the game.
     * @return The test weapon and inventory framework value.
     */
    TestWeaponAndInventoryFramework();
    /**
     * @brief Handles test tagged world interaction for this part of the game.
     * @return The test tagged world interaction value.
     */
    TestTaggedWorldInteraction();
    /**
     * @brief Handles test script runtime for this part of the game.
     * @return The test script runtime value.
     */
    TestScriptRuntime();
    /**
     * @brief Handles test world simulation for this part of the game.
     * @return The test world simulation value.
     */
    TestWorldSimulation();
    /**
     * @brief Handles test world objects and keycards for this part of the game.
     * @return The test world objects and keycards value.
     */
    TestWorldObjectsAndKeycards();
    /**
     * @brief Handles test episode progression for this part of the game.
     * @return The test episode progression value.
     */
    TestEpisodeProgression();
    /**
     * @brief Handles test player settings controls for this part of the game.
     * @return The test player settings controls value.
     */
    TestPlayerSettingsControls();
    /**
     * @brief Handles test parental lock wall filtering for this part of the game.
     * @return The test parental lock wall filtering value.
     */
    TestParentalLockWallFiltering();
    /**
     * @brief Handles test game flow and menu for this part of the game.
     * @return The test game flow and menu value.
     */
    TestGameFlowAndMenu();
    /**
     * @brief Handles test enemy projectiles for this part of the game.
     * @return The test enemy projectiles value.
     */
    TestEnemyProjectiles();
    /**
     * @brief Handles test weapon visual definitions for this part of the game.
     * @return The test weapon visual definitions value.
     */
    TestWeaponVisualDefinitions();
    /**
     * @brief Handles test atomic dmo files for this part of the game.
     * @return The test atomic dmo files value.
     */
    TestAtomicDmoFiles();
    /**
     * @brief Handles test save slots for this part of the game.
     * @return The test save slots value.
     */
    TestSaveSlots();
    /**
     * @brief Handles test save and load for this part of the game.
     * @return The test save and load value.
     */
    TestSaveAndLoad();
    std::cout << "Duke3D gameplay tests passed\n";
    return EXIT_SUCCESS;
}
