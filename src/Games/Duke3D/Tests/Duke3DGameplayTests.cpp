#include "../Duke3DPlayerState.h"
#include "../Gameplay/Duke3DActorSystem.h"
#include "../Gameplay/Duke3DAutomapDiscovery.h"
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
#include "../Gameplay/Duke3DConCompiler.h"
#include "../Gameplay/Duke3DPlutoRuntime.h"
#include "../Gameplay/Duke3DSaveSystem.h"
#include "../Gameplay/Duke3DSaveSlots.h"
#include "../Gameplay/Duke3DSpawnRules.h"
#include "../Gameplay/Duke3DMapEventSystem.h"
#include "../Gameplay/Duke3DSoundBank.h"
#include "../Gameplay/Duke3DHud.h"
#include <Systems/BuildDemoSystem.h>
#include <Assets/BuildAssetManager.h>
#include <Core/BuildEngine.h>
#include <Core/BuildGameInterfaces.h>
#include <Core/BuildWorld.h>
#include <Geometry/BuildSpriteSystem.h>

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
#include <utility>
#include <limits>

static void Require(bool condition, const char *message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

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
        ++drawTextCount;
        return true;
    }

    struct TileDraw
    {
        std::uint32_t tile = 0;
        float centerX = 0.0f;
        float centerY = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        bool translucent = false;
    };

    bool DrawRotatedTile(std::uint32_t tile, std::uint8_t, std::int8_t,
                         float centerX, float centerY, float width, float height,
                         float, bool, bool, bool translucent) override
    {
        drawnTiles.push_back(tile);
        tileDraws.push_back({ tile, centerX, centerY, width, height, translucent });
        return true;
    }

    bool DrawAutomap(const BuildAutomapOptions &) override { return true; }

    std::vector<std::uint32_t> drawnTiles;
    std::vector<TileDraw> tileDraws;
    std::size_t drawTextCount = 0;

private:
    BuildCamera camera_;
};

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

static void TestDuke3DQuoteHud()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for the quote HUD test");

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    imports.assets = engine.GetImports().assets;
    RecordingGameView view;
    imports.view = &view;
    Require(imports.assets != nullptr, "quote HUD test receives the engine asset manager");
    BuildWorld &world = engine.GetWorld();
    world.viewport.width = 320;
    world.viewport.height = 200;

    const auto storeTile = [assets = imports.assets](std::size_t index,
                                                      std::uint32_t width,
                                                      std::uint32_t height)
    {
        BuildTile tile;
        tile.width = width;
        tile.height = height;
        tile.pixels.resize(static_cast<std::size_t>(width) * height);
        Require(assets->StoreTile(index, std::move(tile)),
                "quote HUD test font tile is stored");
    };

    storeTile(2462, 320, 34);
    for (std::size_t index = 2472; index <= 2481; ++index)
        storeTile(index, 8, 8);
    for (std::size_t index = 3010; index <= 3020; ++index)
        storeTile(index, 4, 5);
    storeTile(2854, 6, 8);
    storeTile(2855, 7, 8);
    storeTile(2838, 8, 8);
    storeTile(2839, 8, 8);

    Duke3DPlayerState player;
    Duke3DHud hud;
    hud.Render(imports, player, true, "AB 12", nullptr,
               0.0f, 14, 0.0f, 0, 0, 0, 0, -1, 0, -1, 100);

    Require(view.drawTextCount == 0,
            "CON quote presentation no longer uses the engine debug text font");
    Require(view.tileDraws.size() >= 4,
            "CON quote presentation draws the four printable ART font glyphs");
    const std::size_t firstQuoteDraw = view.tileDraws.size() - 4;
    const RecordingGameView::TileDraw &letterA = view.tileDraws[firstQuoteDraw];
    const RecordingGameView::TileDraw &letterB = view.tileDraws[firstQuoteDraw + 1];
    const RecordingGameView::TileDraw &digitOne = view.tileDraws[firstQuoteDraw + 2];
    const RecordingGameView::TileDraw &digitTwo = view.tileDraws[firstQuoteDraw + 3];
    Require(letterA.tile == 2854 && letterB.tile == 2855 &&
                digitOne.tile == 2838 && digitTwo.tile == 2839,
            "CON quote characters map to the original STARTALPHANUM ART tile range");
    Require(std::abs(letterA.centerX - 146.0f) < 0.01f &&
                std::abs(letterB.centerX - 152.5f) < 0.01f &&
                std::abs(digitOne.centerX - 165.0f) < 0.01f &&
                std::abs(digitTwo.centerX - 173.0f) < 0.01f,
            "CON quote text is centered using ART glyph widths, five-pixel spaces and eight-pixel digits");
    Require(!letterA.translucent && !letterB.translucent &&
                !digitOne.translucent && !digitTwo.translucent,
            "FTA quote text stays opaque outside its final fade tics");

    view.drawnTiles.clear();
    view.tileDraws.clear();
    hud.Render(imports, player, true, "AB 12", nullptr,
               0.0f, 14, 0.0f, 0, 0, 0, 0, -1, 0, -1, 4);
    Require(view.tileDraws.size() >= 4,
            "FTA quote remains visible during its last four tics");
    const std::size_t fadingQuoteDraw = view.tileDraws.size() - 4;
    Require(std::all_of(view.tileDraws.begin() + static_cast<std::ptrdiff_t>(fadingQuoteDraw),
                        view.tileDraws.end(),
                        [](const RecordingGameView::TileDraw &draw)
                        {
                            return draw.translucent;
                        }),
            "the final four FTA quote tics use translucent ART drawing");

    view.drawnTiles.clear();
    view.tileDraws.clear();
    hud.Render(imports, player, true, "AB 12", nullptr,
               0.0f, 14, 0.0f, 0, 0, 0, 0, -1, 0, -1, 1);
    Require(std::none_of(view.tileDraws.begin(), view.tileDraws.end(),
                         [](const RecordingGameView::TileDraw &draw)
                         {
                             return draw.tile == 2854 || draw.tile == 2855 ||
                                 draw.tile == 2838 || draw.tile == 2839;
                         }),
            "FTA quote is hidden when its timer reaches one tic");

    engine.Shutdown();
}

static void TestPlayerState()
{
    Duke3DPlayerState player;

    Require(player.GetHealth() == 100, "player starts with full health");
    Require(player.GetArmor() == 0, "player starts without armor");
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 48, "player starts with pistol ammunition");
    Require(player.OwnsWeapon(Duke3DWeapon::Kick), "kick is available at the start");
    Require(player.OwnsWeapon(Duke3DWeapon::Pistol), "pistol is available at the start");
    Require(!player.OwnsWeapon(Duke3DWeapon::Shotgun), "other weapons are locked at the start");

    player.SetArmor(20);
    player.Damage(10);
    Require(player.GetArmor() == 15, "armor absorbs part of incoming damage");
    Require(player.GetHealth() == 95, "remaining damage reduces health");

    player.AddHealth(20);
    Require(player.GetHealth() == 100, "health cannot exceed its limit");

    player.AddAmmo(Duke3DAmmo::Bullets, 10);
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 58, "ammunition can be collected");
    Require(player.SpendAmmo(Duke3DAmmo::Bullets, 8), "ammunition can be spent");
    Require(player.GetAmmo(Duke3DAmmo::Bullets) == 50, "spent ammunition is removed");
    Require(!player.SpendAmmo(Duke3DAmmo::Bullets, 500), "cannot spend ammunition that is not available");

    player.UnlockWeapon(Duke3DWeapon::Shotgun);
    Require(player.SelectWeapon(Duke3DWeapon::Shotgun), "unlocked weapon can be selected");
    Require(player.GetCurrentWeapon() == Duke3DWeapon::Shotgun, "selected weapon is stored");
    Require(!player.SelectWeapon(Duke3DWeapon::RPG), "locked weapon cannot be selected");

    player.SetHoloDukeAmount(2400);
    Require(player.GetMutableState().SetHoloDukeOn(true),
            "HoloDuke can only activate when its energy timer is nonzero");
    Duke3DPlayerState restoredHoloDuke;
    Require(restoredHoloDuke.RestoreSaveData(player.CaptureSaveData()) &&
                restoredHoloDuke.GetHoloDukeAmount() == 2400 &&
                restoredHoloDuke.IsHoloDukeOn(),
            "player save data retains both HoloDuke energy and activation state");
    player.SetHoloDukeAmount(0);
    Require(!player.GetState().IsHoloDukeOn(),
            "clearing HoloDuke energy automatically disables the hologram");

    player.Damage(30);
    player.AddInventory(Duke3DInventoryItem::Medkit, 30);
    Require(player.UseInventoryItem(Duke3DInventoryItem::Medkit),
            "first aid can be used while health is below its limit");
    Require(player.GetHealth() == 95 &&
                player.GetInventoryCount(Duke3DInventoryItem::Medkit) == 5,
            "first aid consumes the twenty-five health points it restores");
    Require(player.UseInventoryItem(Duke3DInventoryItem::Medkit) &&
                player.GetHealth() == 100 &&
                player.GetInventoryCount(Duke3DInventoryItem::Medkit) == 0,
            "first aid uses only the remaining five points needed to restore full health");
    Require(!player.UseInventoryItem(Duke3DInventoryItem::Medkit),
            "first aid cannot be used when its health reserve is empty");

    player.AddInventory(Duke3DInventoryItem::Steroids, 1);
    player.AddInventory(Duke3DInventoryItem::Jetpack, 1);
    player.AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    player.AddInventory(Duke3DInventoryItem::NightVision, 1);
    player.AddInventory(Duke3DInventoryItem::ProtectiveBoots, 1);
    Require(player.UseInventoryItem(Duke3DInventoryItem::Steroids),
            "steroids can be activated");
    Require(player.GetMovementSpeedMultiplier() > 1.0,
            "steroids increase the movement speed setting");
    Require(player.UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "jetpack can be activated");
    Require(player.HasJetpackActive(), "jetpack stays active for a limited time");
    Require(player.UseInventoryItem(Duke3DInventoryItem::ScubaGear) && player.HasScubaActive(),
            "scuba gear activates underwater movement support");
    Require(player.UseInventoryItem(Duke3DInventoryItem::NightVision) && player.HasNightVisionActive(),
            "night vision activates for a limited time");
    Require(player.UseInventoryItem(Duke3DInventoryItem::ProtectiveBoots) && player.HasProtectiveBootsActive(),
            "protective boots activate for a limited time");
    player.UpdateTimedEffects(31.0);
    Require(!player.HasSteroidsActive() && !player.HasJetpackActive() &&
            !player.HasScubaActive() && !player.HasNightVisionActive() &&
            !player.HasProtectiveBootsActive(),
            "all timed inventory effects expire");

    player.SetArmor(40);
    const std::int32_t beforeFireDamage = player.GetHealth();
    player.Damage(20, 0.1);
    Require(player.GetArmor() == 38 && player.GetHealth() == beforeFireDamage - 18,
            "damage model allows fire-like damage to bypass most armor");
}


static void TestHoloDukeDecoy()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless HoloDuke test disables rendering");
    Require(engine.Initialize(), "engine initializes for HoloDuke test");
    BuildTestRoom(engine.GetWorld());
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for HoloDuke test");
    player.SetHoloDukeTile(1405);
    player.GetMutableState().SetHoloDukeAmount(100);
    Require(player.CycleInventoryItem() &&
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::HoloDuke,
            "the HoloDuke appears in the cycle when its energy is available");
    Require(player.UseSelectedInventoryItem() && player.IsHoloDukeActive(),
            "using the selected HoloDuke toggles the decoy on");
    const BuildSprite *holo = player.GetHoloDukeSprite();
    Require(holo && holo->status == 1 && holo->texture == 1405 &&
                holo->owner == player.GetPlayerSpriteIndex() &&
                holo->palette == 1 && holo->hitag == 0x484f,
            "the active HoloDuke creates a translucent player-owned APLAYER sprite");

    player.FixedUpdate(1.0 / 30.0);
    Require(player.GetState().GetHoloDukeAmount() == 99,
            "HoloDuke energy decreases on the original 26 Hz clock");

    Require(player.UseSelectedInventoryItem() && !player.IsHoloDukeActive() &&
                !player.GetHoloDukeSprite(),
            "using the selected HoloDuke again switches off and removes its decoy sprite");
    player.GetMutableState().SetHoloDukeAmount(1);
    Require(player.GetMutableState().SetHoloDukeOn(true),
            "HoloDuke can be activated with one tic remaining");
    player.FixedUpdate(1.0 / 26.0);
    Require(!player.IsHoloDukeActive() && !player.GetHoloDukeSprite(),
            "HoloDuke energy expiry automatically removes the decoy");

    player.GetMutableState().SetHoloDukeAmount(100);
    Require(player.GetMutableState().SetHoloDukeOn(true),
            "HoloDuke can be reactivated before the enemy target test");
    player.FixedUpdate(1.0 / 30.0);
    const BuildSprite *decoy = player.GetHoloDukeSprite();
    Require(decoy != nullptr, "HoloDuke decoy exists before the enemy target test");
    Require(player.TeleportTo({ 3000.0, 0.0, -1536.0 }, 0, 0),
            "player moves away while the hologram remains at its deployment point");

    BuildSprite enemy;
    enemy.position = { 600.0, 0.0, 8192.0 };
    enemy.sector = 0;
    enemy.status = 1;
    enemy.texture = 90;
    enemy.xRepeat = 32;
    enemy.yRepeat = 32;
    const std::int32_t enemyIndex = imports.sprites->Create(enemy);
    Require(enemyIndex >= 0, "HoloDuke target enemy sprite is created");

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for HoloDuke target test");
    Duke3DActorDefinition enemyDefinition;
    enemyDefinition.tile = 90;
    enemyDefinition.health = 40;
    enemyDefinition.moveSpeed = 0.0;
    enemyDefinition.contactDamage = 8;
    enemyDefinition.attackRange = 900.0;
    enemyDefinition.detectionRange = 1200.0;
    enemyDefinition.collisionRadius = 64.0;
    enemyDefinition.attackType = Duke3DActorAttackType::Melee;
    enemyDefinition.badGuy = true;
    Require(actors.RegisterDefinition(enemyDefinition) &&
                actors.TrackActorSprite(static_cast<std::size_t>(enemyIndex)),
            "HoloDuke target enemy is registered");
    const std::int32_t healthBeforeAttack = player.GetState().GetHealth();
    for (int tic = 0; tic < 8; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    Require(player.GetState().GetHealth() == healthBeforeAttack &&
                !player.IsHoloDukeActive() &&
                !player.GetHoloDukeSprite(),
            "enemy AI attacks the active decoy instead of damaging Duke");

    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestPlayerActionTimers()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless action-timer test disables rendering");
    Require(engine.Initialize(), "engine initializes for player action-timer test");
    BuildTestRoom(engine.GetWorld());

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for action-timer test");

    player.SetTipTimer(26);
    for (int tic = 0; tic < 6; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(player.IsTipActive() && player.GetTipTimer() == 20,
            "tip remains active for twenty tics after six 26 Hz updates");
    for (int tic = 0; tic < 20; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(!player.IsTipActive() && player.GetTipTimer() == 0,
            "tip expires after exactly twenty-six 26 Hz updates");

    player.StartQuickKick();
    for (int tic = 0; tic < 5; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(player.IsQuickKickActive() && !player.ConsumeQuickKickFireRequest(),
            "quick kick does not fire before its eighth-tic knee strike");
    player.FixedUpdate(1.0 / 26.0);
    Require(player.ConsumeQuickKickFireRequest(),
            "quick kick requests the knee strike on its eighth remaining tic");
    for (int tic = 0; tic < 8; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(!player.IsQuickKickActive(),
            "quick kick finishes after its fourteen-tic animation");
    player.SetEndGameTimer(3);
    for (int tic = 0; tic < 2; ++tic)
        player.ApplyDmoInput({}, 1.0 / 26.0);
    Require(player.GetEndGameTimer() == 1 && !player.ConsumeEndGameRequest(),
            "endofgame countdown advances during modern DMO playback");
    player.ApplyDmoInput({}, 1.0 / 26.0);
    Require(player.GetEndGameTimer() == 0 && player.ConsumeEndGameRequest(),
            "modern DMO updates deliver the end-of-game request on the exact requested tic");

    player.SetEndGameTimer(1);
    player.ApplyLegacyDmoTic({});
    Require(!player.ConsumeEndGameRequest(),
            "legacy DMO action clock does not round up a partial player tic");
    player.ApplyLegacyDmoTic({});
    Require(player.ConsumeEndGameRequest(),
            "legacy DMO updates advance Atomic action timers using their recorded tic rate");

    player.SetHoloDukeTile(90);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::HoloDuke, 12);
    Require(player.CycleInventoryItem() &&
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::HoloDuke,
            "the HoloDuke can be selected from the inventory wheel");
    Require(player.UseSelectedInventoryItem() && player.IsHoloDukeActive(),
            "using HoloDuke activates its player state and creates the hologram sprite");
    const BuildSprite *hologram = player.GetHoloDukeSprite();
    Require(hologram && hologram->texture == 90 && hologram->status == 10 &&
                hologram->owner == -1 && hologram->hitag != 0 &&
                hologram->xRepeat == 0 && hologram->yRepeat == 0,
            "HoloDuke starts as its own status-ten player actor with an appearance sequence");
    BuildSprite spriteAfterHolo;
    spriteAfterHolo.position = { 512.0, 512.0, 8192.0 };
    spriteAfterHolo.sector = 0;
    spriteAfterHolo.status = 1;
    spriteAfterHolo.texture = 91;
    spriteAfterHolo.xRepeat = 32;
    spriteAfterHolo.yRepeat = 32;
    const std::int32_t spriteAfterHoloIndex = imports.sprites->Create(spriteAfterHolo);
    Require(spriteAfterHoloIndex >= 0,
            "a later world sprite is created after the HoloDuke");
    for (int tic = 0; tic < 8; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    hologram = player.GetHoloDukeSprite();
    Require(hologram && hologram->extra == 8 && hologram->xRepeat == 32 &&
                hologram->yRepeat == 32,
            "the HoloDuke appearance sequence advances its actor size over eight game tics");
    player.FixedUpdate(1.0 / 26.0);
    hologram = player.GetHoloDukeSprite();
    Require(hologram && hologram->xRepeat == 36 && hologram->yRepeat == 36 &&
                hologram->angle == ((2047 - imports.world->camera.angle) & 2047),
            "the completed HoloDuke faces away from the real player");
    for (int tic = 0; tic < 2; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(player.IsHoloDukeActive() && player.GetState().GetHoloDukeAmount() == 1 &&
                player.GetHoloDukeSprite() != nullptr,
            "the HoloDuke remains active while its original player timer counts down");
    player.FixedUpdate(1.0 / 26.0);
    Require(!player.IsHoloDukeActive() && player.GetState().GetHoloDukeAmount() == 0 &&
                player.GetHoloDukeSprite() == nullptr,
            "HoloDuke timer expiry disables and removes the hologram sprite");
    const BuildSprite *spriteAfterExpiry = imports.sprites->Get(
        static_cast<std::size_t>(spriteAfterHoloIndex));
    Require(spriteAfterExpiry && spriteAfterExpiry->texture == 91,
            "HoloDuke expiry preserves later sprite indexes in the shared world");

    BuildSprite stompingActor;
    stompingActor.position = { 256.0, 0.0, 8192.0 };
    stompingActor.sector = 0;
    stompingActor.status = 1;
    stompingActor.texture = 90;
    stompingActor.xRepeat = 32;
    stompingActor.yRepeat = 32;
    const std::int32_t stompingActorIndex = imports.sprites->Create(stompingActor);
    Require(stompingActorIndex >= 0, "pstomp target actor sprite is created");
    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for pstomp action test");
    Duke3DActorDefinition stompingDefinition;
    stompingDefinition.tile = 90;
    stompingDefinition.health = 40;
    stompingDefinition.badGuy = true;
    stompingDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(stompingDefinition) &&
                actors.TrackActorSprite(static_cast<std::size_t>(stompingActorIndex)),
            "pstomp target enters the actor system");

    Require(player.TryStartPstomp(static_cast<std::size_t>(stompingActorIndex)) &&
                player.IsPstomping(),
            "pstomp starts only for a visible target while the player is standing");
    for (int tic = 0; tic < 14; ++tic)
        player.FixedUpdate(1.0 / 26.0);
    Require(player.IsPstomping() && player.ConsumePstompTarget() < 0,
            "pstomp holds the target through the fifteen-tic knee animation");
    player.FixedUpdate(1.0 / 26.0);
    const std::int32_t stompTarget = player.ConsumePstompTarget();
    Require(stompTarget == stompingActorIndex && !player.IsPstomping(),
            "pstomp releases the original actor target after its knee animation");
    Require(actors.ApplyPstompHit(static_cast<std::size_t>(stompTarget),
                static_cast<std::size_t>(player.GetPlayerSpriteIndex()), -1, -1) &&
                !actors.IsActor(static_cast<std::size_t>(stompTarget)) &&
                actors.GetKillCount() == 1,
            "a close pstomp target is removed and counted as one bad-guy kill");

    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestTraversalRules()
{
    Duke3DTraversalSystem traversal;
    std::string error;
    Require(traversal.LoadFromText(
        "water 1 -1 0.55 0.25\n"
        "ladder 2 7 720\n", &error),
        "traversal rules parse successfully");

    BuildSector water;
    water.lotag = 1;
    water.hitag = 99;
    Duke3DTraversalProfile profile = traversal.Resolve(water);
    Require(profile.underwater && !profile.onLadder,
            "water rule matches sector lotag and wildcard hitag");
    Require(std::abs(profile.horizontalScale - 0.55) < 0.001 &&
            std::abs(profile.gravityScale - 0.25) < 0.001,
            "water profile keeps configured movement and gravity values");

    BuildSector ladder;
    ladder.lotag = 2;
    ladder.hitag = 7;
    profile = traversal.Resolve(ladder);
    Require(profile.onLadder && std::abs(profile.climbSpeed - 720.0) < 0.001,
            "ladder rule matches both sector tags");
    ladder.hitag = 8;
    Require(!traversal.Resolve(ladder).onLadder,
            "ladder rule does not match a different hitag");

    // Test the built-in tags after removing the custom lotag 1 water rule.
    traversal.Shutdown();

    BuildSector stockWater;
    stockWater.lotag = 2;
    stockWater.hitag = 99;
    Require(traversal.Resolve(stockWater).underwater,
            "native lotag 2 sectors are recognized as underwater without custom rules");

    BuildSector stockShallowWater;
    stockShallowWater.lotag = 1;
    stockShallowWater.hitag = 99;
    Require(!traversal.Resolve(stockShallowWater).underwater,
            "native lotag 1 shallow-water sectors are distinct from underwater sectors");

    Require(!traversal.LoadFromText("water 1 -1 2.0 0.5\n", &error),
            "traversal rejects a movement scale above one");
}

static void TestPlayerMovement()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for movement test");

    BuildWorld &world = engine.GetWorld();
    BuildSector room;
    room.firstWall = 0;
    room.wallCount = 4;
    room.ceilingZ = -32768;
    room.floorZ = 8192;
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
    Require(player.Initialize(imports), "player controller initializes");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        player.FixedUpdate(1.0 / 30.0);
    };

    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double walkingDistance = world.camera.position.x;
    Require(walkingDistance > 0.0,
            "forward input accelerates the player at the original 30 Hz physics rate");

    // Releasing movement input should not stop the player in a single frame.
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    const double positionAtRelease = world.camera.position.x;
    tick();
    const double firstDrift = world.camera.position.x - positionAtRelease;
    const double positionAfterFirstDrift = world.camera.position.x;
    tick();
    const double secondDrift = world.camera.position.x - positionAfterFirstDrift;
    Require(firstDrift > 0.0 && secondDrift > 0.0 && secondDrift < firstDrift,
            "horizontal momentum continues after release and decays under friction");

    // Focus loss clears held input but keeps the existing momentum under friction.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    BuildInputEvent focusLost;
    focusLost.type = BuildInputEventType::FocusLost;
    player.HandleInput(focusLost);
    const double positionAtFocusLoss = world.camera.position.x;
    tick();
    const double focusLossDrift = world.camera.position.x - positionAtFocusLoss;
    Require(focusLossDrift > 0.0,
            "focus loss clears movement input without discarding physical momentum");
    for (int index = 0; index < 80; ++index) tick();
    const double settledPosition = world.camera.position.x;
    tick();
    Require(std::abs(world.camera.position.x - settledPosition) < 0.001,
            "ground friction eventually brings the player to rest");

    // Forward and sideways inputs remain independent, so diagonal travel is faster.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    player.SetMovementOptions(false, 2.0, false, 1);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double forwardOnlyDistance = world.camera.position.x;

    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double diagonalDistance = std::hypot(
        world.camera.position.x, world.camera.position.y);
    Require(diagonalDistance > forwardOnlyDistance * 1.3,
            "diagonal movement keeps independent forward and sideways input");

    // Grounded crouching uses the stronger original friction value.
    player.TeleportTo({ 0.0, 0.0, 2048.0 }, 0, 0);
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double crouchedDistance = world.camera.position.x;
    Require(crouchedDistance < forwardOnlyDistance,
            "grounded crouching applies its stronger horizontal friction");

    // Underwater movement uses the original underwater friction modifier.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    Duke3DTraversalProfile underwaterProfile;
    underwaterProfile.underwater = true;
    player.SetTraversalProfile(underwaterProfile);
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    for (int index = 0; index < 10; ++index) tick();
    const double underwaterDistance = world.camera.position.x;
    Require(underwaterDistance < forwardOnlyDistance,
            "underwater movement applies its separate horizontal friction");

    player.SetTraversalProfile(Duke3DTraversalProfile{});
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);

    // Running doubles input thrust. The comparison starts from the same location.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    player.SetMovementOptions(false, 2.0, false, 1);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double walkingReference = world.camera.position.x;

    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    player.SetMovementOptions(true, 2.0, false, 1);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double runningReference = world.camera.position.x;
    Require(runningReference > walkingReference * 1.9,
            "run mode applies twice the normal horizontal movement thrust");

    // Holding Run while always-run is enabled must not turn running off.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    player.SetMovementOptions(true, 2.0, false, 1);
    sendKey(BuildKey::LeftShift, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double alwaysRunWithRunKeyReference = world.camera.position.x;
    Require(std::abs(alwaysRunWithRunKeyReference - runningReference) < 0.01,
            "always-run and the Run key combine with original OR semantics");
    sendKey(BuildKey::LeftShift, BuildInputEventType::KeyUp);

    // The internal 30 Hz movement clock must give the same result at 30 and 60 FPS.
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    player.SetMovementOptions(false, 2.0, false, 1);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 10; ++index) tick();
    const double thirtyFpsPosition = world.camera.position.x;

    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 20; ++index)
        player.FixedUpdate(1.0 / 60.0);
    const double sixtyFpsPosition = world.camera.position.x;
    Require(std::abs(thirtyFpsPosition - sixtyFpsPosition) < 0.01,
            "horizontal movement is independent of render frame rate");

    player.HandleInput(focusLost);
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    tick();
    const double floorPosition = world.camera.position.z;
    Require(player.IsGrounded(),
            "the player settles onto the floor before the jump test");

    // The original jump is a timed sine arc, not a one-frame velocity impulse.
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    tick();
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    for (int index = 0; index < 12; ++index) tick();
    const double jumpHeight = floorPosition - world.camera.position.z;
    Require(jumpHeight > 5000.0,
            "the original jump counter drives a multi-tic upward arc after the button is released");

    for (int index = 0; index < 60 && !player.IsGrounded(); ++index) tick();
    for (int index = 0; index < 10; ++index) tick();
    Require(player.IsGrounded() &&
            std::abs(world.camera.position.z - floorPosition) < 512.0,
            "jump gravity returns the player to the floor");

    // A ceiling less than 56 BUILD units above the floor blocks jumping.
    const std::int32_t originalCeiling = world.sectors[0].ceilingZ;
    world.sectors[0].ceilingZ = world.sectors[0].floorZ - (55 * 256);
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    tick();
    const double blockedJumpStart = world.camera.position.z;
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    tick();
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    for (int index = 0; index < 8; ++index) tick();
    Require(std::abs(world.camera.position.z - blockedJumpStart) < 512.0,
            "the original minimum ceiling clearance prevents jumping");
    world.sectors[0].ceilingZ = originalCeiling;

    // The same jump must produce the same fixed-tic result at different render rates.
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    tick();
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    for (int index = 0; index < 12; ++index) tick();
    const double thirtyFpsJumpPosition = world.camera.position.z;
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    tick();
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    for (int index = 0; index < 24; ++index)
        player.FixedUpdate(1.0 / 60.0);
    const double sixtyFpsJumpPosition = world.camera.position.z;
    Require(std::abs(thirtyFpsJumpPosition - sixtyFpsJumpPosition) < 0.01,
            "vertical jump and gravity are independent of render frame rate");
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    // A long fall reaches the original hard-landing state instead of stopping instantly.
    world.sectors[0].ceilingZ = -100000;
    player.TeleportTo({ 0.0, 0.0, -90000.0 }, 0, 0);
    const double landingFloorLimit = world.sectors[0].floorZ - (40.0 * 256.0);
    for (int index = 0;
         index < 70 && world.camera.position.z < landingFloorLimit; ++index)
        tick();
    Require(!player.IsGrounded() && world.camera.position.z >= landingFloorLimit,
            "fall test reaches the floor contact tic before landing is resolved");

    // The original resolves landing before horizontal input on the same tic.
    const double landingPositionX = world.camera.position.x;
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    tick();
    Require(player.IsGrounded() && player.GetHardLandingCounter() > 0,
            "a long fall enters the original hard-landing state");
    Require(std::abs(world.camera.position.x - landingPositionX) < 0.001,
            "hard landing blocks horizontal movement on the landing tic");
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    const double positionDuringHardLanding = world.camera.position.x;
    tick();
    Require(std::abs(world.camera.position.x - positionDuringHardLanding) < 0.001,
            "hard landing keeps horizontal movement locked while its counter remains active");

    // Shallow water suppresses the hard-landing reaction at the water surface.
    world.sectors[0].lotag = 1;
    player.TeleportTo({ 0.0, 0.0, -90000.0 }, 0, 0);
    for (int index = 0; index < 70 && !player.IsGrounded(); ++index) tick();
    Require(player.IsGrounded() && player.GetHardLandingCounter() == 0,
            "near-surface shallow-water landings do not create a hard-landing movement lock");
    world.sectors[0].lotag = 0;

    world.sectors[0].ceilingZ = originalCeiling;
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    for (int index = 0; index < 8; ++index) tick();

    player.Damage(12, Duke3DDamageType::Electric);
    Require(player.GetDamageFlashAlpha() > 0.9f && player.GetDamageFlashColor() == 10,
            "electric damage starts a distinct HUD feedback flash");
    player.FixedUpdate(0.1);
    player.FixedUpdate(0.1);
    Require(player.GetDamageFlashAlpha() < 0.5f,
            "damage feedback fades over time");

    const auto press = [&player](BuildKey key)
    {
        BuildInputEvent event;
        event.type = BuildInputEventType::KeyDown;
        event.key = key;
        player.HandleInput(event);
    };
    press(BuildKey::Space);
    press(BuildKey::PageUp);
    press(BuildKey::I);
    press(BuildKey::Home);
    press(BuildKey::H);
    press(BuildKey::B);
    press(BuildKey::K);
    press(BuildKey::J);
    press(BuildKey::N);
    press(BuildKey::Backspace);
    press(BuildKey::E);
    press(BuildKey::V);
    const std::uint32_t dmoActions = player.GetDmoActionBits(true);
    const std::uint32_t expectedDmoActions =
        (1u << 0) | (1u << 2) | (1u << 3) | (1u << 13) | (1u << 18) |
        (1u << 19) | (1u << 20) | (1u << 22) | (1u << 25) | (1u << 27) |
        (1u << 28) | (1u << 29) | (1u << 30);
    Require((dmoActions & expectedDmoActions) == expectedDmoActions,
            "player controls serialize the original DMO action-mask bit positions");

    player.Shutdown();
    engine.Shutdown();
}

static void BuildTestRoom(BuildWorld &world)
{
    world.sectors.clear();
    world.walls.clear();
    world.sprites.clear();
    world.tiles.clear();

    BuildSector room;
    room.firstWall = 0;
    room.wallCount = 4;
    room.ceilingZ = -8192;
    room.floorZ = 8192;
    world.sectors.push_back(room);
    world.walls = {
        BuildWall{ -4096, -4096, 1 },
        BuildWall{  4096, -4096, 2 },
        BuildWall{  4096,  4096, 3 },
        BuildWall{ -4096,  4096, 0 }
    };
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

static void TestPlayerSpecialTraversalPhysics()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless traversal test disables rendering");
    Require(engine.Initialize(), "engine initializes for special traversal tests");

    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.sectors[0].ceilingZ = -32768;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for traversal physics");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        player.FixedUpdate(1.0 / 30.0);
    };

    world.sectors[0].lotag = 2;
    Duke3DTraversalProfile waterProfile;
    waterProfile.underwater = true;
    player.SetTraversalProfile(waterProfile);
    player.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0);

    const double startWaterZ = world.camera.position.z;
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    tick();
    Require(std::abs(world.camera.position.z - (startWaterZ - 348.0)) < 0.001,
            "underwater ascent uses the original 348-unit per-tic impulse");
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    tick();
    Require(std::abs(world.camera.position.z - (startWaterZ - 348.0 - 92.0)) < 0.001,
            "underwater vertical momentum slows by 256 units when input is released");
    const double settledWaterZ = world.camera.position.z;
    tick();
    Require(std::abs(world.camera.position.z - settledWaterZ) < 0.001,
            "underwater vertical momentum stops without adding gravity");

    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    const double beforeDive = world.camera.position.z;
    tick();
    Require(std::abs(world.camera.position.z - (beforeDive + 348.0)) < 0.001,
            "underwater descent uses the original 348-unit per-tic impulse");
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    tick();
    Require(player.GetState().GetAirTicksRemaining() == Duke3DPlayerState::StartingAirTicks - 5,
            "oxygen is counted in fixed player tics while underwater");

    player.GetMutableState().AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    Require(player.UseSelectedInventoryItem() == false,
            "unselected scuba gear is not used by the inventory action");
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ScubaGear),
            "scuba gear can be activated before entering water");
    const double scubaBeforeUse = player.GetState().GetScubaRemaining();
    const std::int32_t airBeforeScubaUse = player.GetState().GetAirTicksRemaining();
    tick();
    Require(player.GetState().GetScubaRemaining() < scubaBeforeUse &&
            std::abs((scubaBeforeUse - player.GetState().GetScubaRemaining()) -
                     (1.0 / 30.0)) < 0.001,
            "scuba supply is consumed at the player physics tick rate");
    Require(player.GetState().GetAirTicksRemaining() == airBeforeScubaUse,
            "active scuba gear pauses the underwater air timer");

    world.sectors[0].lotag = 0;
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    const double scubaBeforeLeavingWater = player.GetState().GetScubaRemaining();
    for (int index = 0; index < 30; ++index) tick();
    Require(std::abs(player.GetState().GetScubaRemaining() - scubaBeforeLeavingWater) < 0.001,
            "scuba supply is not consumed while the player is outside water");
    Require(player.GetState().GetAirTicksRemaining() == Duke3DPlayerState::StartingAirTicks,
            "leaving water restores the original air supply");

    world.sectors[0].lotag = 2;
    player.SetTraversalProfile(waterProfile);
    for (int index = 0; index < 30; ++index) tick();
    Require(std::abs((scubaBeforeLeavingWater - player.GetState().GetScubaRemaining()) -
                     1.0) < 0.001,
            "scuba supply resumes draining after the player re-enters water");

    Duke3DPlayerController drowningPlayer;
    Require(drowningPlayer.Initialize(imports), "second player initializes for drowning test");
    drowningPlayer.SetTraversalProfile(waterProfile);
    drowningPlayer.TeleportTo({ 512.0, 0.0, -1536.0 }, 0, 0);
    for (std::int32_t index = 0;
         index < Duke3DPlayerState::StartingAirTicks + 8; ++index)
        drowningPlayer.FixedUpdate(1.0 / 30.0);
    Require(drowningPlayer.GetState().GetAirTicksRemaining() == 0 &&
            drowningPlayer.GetState().GetHealth() == 99,
            "drowning begins after the 15-by-26-tic air supply and applies one health per eight tics");
    drowningPlayer.Shutdown();

    world.sectors[0].lotag = 0;
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    player.TeleportTo({ 0.0, 0.0, -15000.0 }, 0, 0);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Jetpack, 1);
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "jetpack can be activated for vertical ramp testing");
    const double jetpackStartZ = world.camera.position.z;
    for (int index = 0; index < 3; ++index) tick();
    Require(std::abs(world.camera.position.z -
                     (jetpackStartZ - (128.0 + 256.0 + 384.0))) < 0.001,
            "jetpack startup accelerates upward by 128 BUILD units per startup tic");
    for (int index = 3; index < 11; ++index) tick();
    const double jetpackRampEndZ = world.camera.position.z;
    Require(std::abs(jetpackRampEndZ - (jetpackStartZ - 8448.0)) < 0.001 &&
            player.GetState().GetJetpackStartupTic() == 11,
            "jetpack startup reaches the original 11-tic ramp");
    tick();
    Require(std::abs(world.camera.position.z - jetpackRampEndZ) < 0.001,
            "jetpack startup stops adding lift after its 11th tic");

    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    tick();
    Require(std::abs(world.camera.position.z - (jetpackRampEndZ - 2048.0)) < 0.001,
            "jetpack ascent input applies the original vertical step");
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    tick();
    Require(std::abs(world.camera.position.z - jetpackRampEndZ) < 0.001,
            "jetpack descent input applies the matching downward step");
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);

    world.sectors[0].lotag = 2;
    player.SetTraversalProfile(waterProfile);
    const double jetpackUnderwaterStart = world.camera.position.z;
    sendKey(BuildKey::Space, BuildInputEventType::KeyDown);
    tick();
    Require(std::abs(world.camera.position.z - (jetpackUnderwaterStart - 348.0)) < 0.001,
            "native underwater movement takes priority over an active jetpack");
    sendKey(BuildKey::Space, BuildInputEventType::KeyUp);

    world.sectors[0].lotag = 0;
    player.SetTraversalProfile(Duke3DTraversalProfile{});
    player.GetMutableState().UpdateTimedEffects(121.0, false);
    player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0);
    tick();
    Require(player.IsGrounded(), "player returns to the floor before crouch testing");
    const double standingZ = world.camera.position.z;
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyDown);
    for (int index = 0; index < 8; ++index) tick();
    const double crouchedZ = world.camera.position.z;
    Require(crouchedZ > standingZ + 4000.0,
            "grounded crouching moves the player position down instead of shrinking the collision body");
    Require(!world.sprites.empty() &&
            std::abs(world.sprites[0].position.z - world.camera.position.z -
                     38.0 * 256.0) < 0.001,
            "crouching keeps the original full player sprite height");
    sendKey(BuildKey::LeftControl, BuildInputEventType::KeyUp);
    tick();
    Require(world.camera.position.z < crouchedZ,
            "releasing crouch lets the original floor correction restore standing height");

    player.Shutdown();
    engine.Shutdown();
}


static void TestPlayerFallReactions()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless fall test disables rendering");
    Require(engine.Initialize(), "engine initializes for fall reaction tests");

    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.sectors[0].ceilingZ = -200000;
    const BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for fall reaction tests");
    player.GetMutableState().SetArmor(50);

    const auto tick = [&player]()
    {
        player.FixedUpdate(1.0 / 30.0);
    };
    const std::int64_t floorLimit =
        static_cast<std::int64_t>(world.sectors[0].floorZ) - 40 * 256;
    const double shortFallStart = static_cast<double>(floorLimit - 65600);
    Require(player.TeleportTo({ 0.0, 0.0, shortFallStart }, 0, 0),
            "player starts at the measured short-fall height");
    for (int index = 0; index < 40; ++index) tick();

    Require(player.GetFallingCounter() == 10,
            "fall counter advances only after the original vertical speed threshold");
    Require(player.GetState().GetHealth() >= 90 &&
            player.GetState().GetHealth() <= 93,
            "landing after ten falling tics applies the original randomized damage range");
    Require(player.GetState().GetArmor() == 50,
            "fall damage bypasses armor as it does in Atomic");
    tick();
    Require(player.GetHardLandingCounter() > 0,
            "the original landing speed also starts the horizontal movement lock");

    world.sectors[0].ceilingZ = -500000;
    const double quickFallStart = static_cast<double>(floorLimit - 400000);
    Require(player.TeleportTo({ 0.0, 0.0, quickFallStart }, 0, 0),
            "player starts a fall beyond the quick-kill threshold");
    for (int index = 0; index < 120 && player.GetState().GetHealth() > 0; ++index)
        tick();

    Require(player.GetState().GetHealth() == 0,
            "falling counter above 62 triggers the original quick-kill");
    Require((world.sprites[0].flags & 0x8000u) != 0,
            "quick-kill hides the player sprite");
    const BuildVector3 deadPosition = world.camera.position;

    BuildInputEvent move;
    move.type = BuildInputEventType::KeyDown;
    move.key = BuildKey::W;
    player.HandleInput(move);
    tick();
    BuildDmoInput demoMove;
    demoMove.forward = 100;
    player.ApplyDmoInput(demoMove, 1.0 / 30.0);
    Require(std::abs(world.camera.position.x - deadPosition.x) < 0.001 &&
            std::abs(world.camera.position.y - deadPosition.y) < 0.001 &&
            std::abs(world.camera.position.z - deadPosition.z) < 0.001,
            "dead players cannot move from keyboard, fixed updates or DMO input");

    Require(player.Respawn(), "player can respawn after quick-kill");
    Require(player.GetState().GetHealth() == 100 &&
            player.GetState().GetArmor() == 0,
            "respawn restores full health and clears armor");
    Require(player.GetFallingCounter() == 0 &&
            player.GetHardLandingCounter() == 0,
            "respawn clears the fall and hard-landing movement state");
    Require((world.sprites[0].flags & 0x8000u) == 0,
            "respawn makes the player sprite visible again");
    player.Shutdown();
    engine.Shutdown();

    BuildEngine actorEngine;
    Require(actorEngine.ConfigureRenderer(nullptr),
            "headless actor knockback test disables rendering");
    Require(actorEngine.Initialize(),
            "engine initializes for hostile floor-sprite knockback tests");
    BuildWorld &actorWorld = actorEngine.GetWorld();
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
    Require(enemyIndex >= 0, "test floor enemy is created");

    Duke3DActorSystem actors;
    Require(actors.Initialize(actorImports),
            "actor system initializes and discovers the floor enemy");
    Require(actors.IsActor(static_cast<std::size_t>(enemyIndex)) &&
            actors.GetHealth(static_cast<std::size_t>(enemyIndex)) > 0,
            "floor enemy is registered as a living badguy");

    Duke3DPlayerController actorPlayer;
    Require(actorPlayer.Initialize(actorImports),
            "player initializes for hostile floor-sprite knockback");
    actorPlayer.SetActorSystem(&actors);

    const double startX = actorWorld.camera.position.x;
    actorPlayer.FixedUpdate(1.0 / 30.0);
    Require(std::abs(actorWorld.camera.position.x - startX) < 0.001,
            "small enemies do not trigger the original floor-sprite knockback");

    actorImports.sprites->Get(static_cast<std::size_t>(enemyIndex))->xRepeat = 25;
    Require(actorPlayer.TeleportTo({ 0.0, 0.0, -1536.0 }, 0, 0),
            "player is repositioned under the larger enemy");
    actorPlayer.FixedUpdate(1.0 / 30.0);
    Require(actorWorld.camera.position.x < -1.0,
            "a living enemy wider than 24 repeats pushes the player away from its floor sprite");

    actors.Shutdown();
    actorPlayer.Shutdown();
    actorEngine.Shutdown();
}

static void TestPlayerCollisionAndGeometry()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless collision test disables rendering");
    Require(engine.Initialize(), "engine initializes for player collision tests");

    BuildWorld &world = engine.GetWorld();
    world.sectors.clear();
    world.walls.clear();
    world.sprites.clear();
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
    Require(player.Initialize(imports), "player initializes for portal movement");

    const auto sendKey = [&player](BuildKey key, BuildInputEventType type)
    {
        BuildInputEvent event;
        event.type = type;
        event.key = key;
        player.HandleInput(event);
    };
    const auto tick = [&player]()
    {
        player.FixedUpdate(1.0 / 30.0);
    };

    // A small floor rise is a walkable step and the player sprite follows the portal.
    world.sectors[1].floorZ = 6144;
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    Require(world.camera.sector == 1,
            "player crosses a connected portal with a walkable floor step");
    // Vertical movement runs before horizontal portal crossing in the original tic.
    for (int index = 0; index < 8; ++index) tick();
    Require(world.camera.position.z < -2048.0,
            "player height follows the raised sector floor after entering the portal");
    bool playerSpriteMoved = false;
    for (const BuildSprite &sprite : world.sprites)
        if (sprite.status == 10 && sprite.sector == 1)
            playerSpriteMoved = true;
    Require(playerSpriteMoved,
            "player sprite sector follows the camera through a portal");

    // A step that exceeds the original available floor clearance blocks the portal.
    world.sectors[1].floorZ = 0;
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the first sector before the high-step test");
    for (int index = 0; index < 16; ++index) tick();
    Require(world.camera.sector == 0 && world.camera.position.x < 900.0,
            "an excessive step-up is blocked by the portal floor clearance");

    // A lower floor is a walkable step down; gravity follows it after crossing.
    world.sectors[1].floorZ = 10240;
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the first sector before the step-down test");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    Require(world.camera.sector == 1,
            "player crosses a portal onto a lower floor");
    const double stepDownStartZ = world.camera.position.z;
    // Leave the old portal floor outside GetZRange's broad neighboring-sector search.
    for (int index = 0; index < 80; ++index) tick();
    Require(world.camera.sector == 1 && world.camera.position.z > stepDownStartZ,
            "vertical movement follows the lower floor after clearing the portal range");

    // Lotag 1 only uses the shallow-water clearance near its surface.
    world.sectors[0].lotag = 1;
    world.sectors[0].floorZ = 8192;
    world.sectors[1].floorZ = 2048;
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the shallow-water sector");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    Require(world.camera.sector == 1,
            "near-surface shallow water uses the original four-unit portal clearance");

    // Farther than PHEIGHT + 16 units, lotag 1 uses normal floor clearance.
    world.sectors[0].floorZ = 8192;
    world.sectors[1].floorZ = 8192 - (40 * 256);
    Require(player.TeleportTo({ 512.0, 512.0, 8192.0 - (55 * 256) }, 0, 0),
            "player returns to lotag-1 water for the deep-water test");
    for (int index = 0; index < 16 && world.camera.sector == 0; ++index) tick();
    Require(world.camera.sector == 0,
            "deep lotag-1 sectors use normal twenty-unit clearance rather than shallow-water clearance");

    // A floor-aligned cstat 33 sprite is a bridge, not a water floor or a blocking wall.
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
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
    world.tiles.resize(1);
    world.tiles[0].width = 64;
    world.tiles[0].height = 128;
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
    world.sprites.push_back(bridge);
    Require(player.TeleportTo({ 512.0, 512.0, -2048.0 }, 0, 0),
            "player starts above the sprite bridge");
    tick();
    Require(player.IsGrounded() && std::abs(world.camera.position.z + 2048.0) < 512.0,
            "sprite bridge supplies a walkable floor and overrides the sector water tag");

    world.sprites.resize(1); // Keep the player sprite and remove the test bridge.
    // Contact with a wall removes only the movement into it, preserving wall sliding.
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
    Require(player.TeleportTo({ 500.0, 512.0, -2048.0 }, 0, 0),
            "player returns to the collision room");
    sendKey(BuildKey::W, BuildInputEventType::KeyDown);
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 16; ++index) tick();
    Require(world.camera.position.x > 700.0 && world.camera.position.x <= 861.0 &&
            world.camera.position.y > 700.0,
            "wall collision blocks forward motion while preserving the tangent slide");
    sendKey(BuildKey::W, BuildInputEventType::KeyUp);
    sendKey(BuildKey::D, BuildInputEventType::KeyUp);

    // Walking up a slope keeps the camera at the original player floor offset.
    world.sectors[0].floorFlags = 2;
    world.sectors[0].floorSlope = 256;
    const double startFloor = imports.geometry->GetFloorZ(0, 512.0, 512.0);
    Require(player.TeleportTo({ 512.0, 512.0, startFloor - 40.0 * 256.0 }, 0, 0),
            "player starts on the sloped floor");
    tick();
    sendKey(BuildKey::D, BuildInputEventType::KeyDown);
    for (int index = 0; index < 8; ++index) tick();
    const double slopeFloor = imports.geometry->GetFloorZ(
        0, world.camera.position.x, world.camera.position.y);
    Require(std::abs(slopeFloor - startFloor) > 2.0,
            "horizontal travel changes the sampled sloped-floor height");
    Require(std::abs(world.camera.position.z - (slopeFloor - 40.0 * 256.0)) < 512.0,
            "vertical physics follows the actual sloped floor height");
    sendKey(BuildKey::D, BuildInputEventType::KeyUp);

    // Moving floor geometry is re-queried and pushes a grounded player with it.
    world.sectors[0].floorFlags = 0;
    world.sectors[0].floorSlope = 0;
    Require(player.TeleportTo({ 512.0, 512.0, 8192.0 - 40.0 * 256.0 }, 0, 0),
            "player returns to the flat floor before the moving-sector test");
    tick();
    const double oldFloorPosition = world.camera.position.z;
    world.sectors[0].floorZ -= 2048;
    for (int index = 0; index < 8; ++index) tick();
    const double expectedFloorPosition = world.sectors[0].floorZ - 40.0 * 256.0;
    Require(world.camera.position.z < oldFloorPosition - 1024.0 &&
            std::abs(world.camera.position.z - expectedFloorPosition) < 512.0,
            "a moving sector floor cannot rise through a grounded player");

    player.Shutdown();
    engine.Shutdown();
}

static void TestActorsWeaponsAndPickups()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for gameplay systems test");

    BuildWorld &world = engine.GetWorld();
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
    Require(enemyIndex >= 0, "test enemy sprite is created");

    BuildSprite healthPickup;
    healthPickup.position = { 48.0, 0.0, 8192.0 };
    healthPickup.sector = 0;
    healthPickup.status = 1;
    healthPickup.texture = 1;
    healthPickup.xRepeat = 16;
    healthPickup.yRepeat = 16;
    const std::int32_t pickupIndex = imports.sprites->Create(healthPickup);
    Require(pickupIndex >= 0, "test health pickup is created");

    BuildSprite inventoryPickup;
    inventoryPickup.position = { 72.0, 0.0, 8192.0 };
    inventoryPickup.sector = 0;
    inventoryPickup.status = 1;
    inventoryPickup.texture = 2;
    inventoryPickup.xRepeat = 16;
    inventoryPickup.yRepeat = 16;
    const std::int32_t inventoryPickupIndex = imports.sprites->Create(inventoryPickup);
    Require(inventoryPickupIndex >= 0, "test inventory pickup is created");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player controller initializes for gameplay systems");
    player.Damage(25);

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes");
    Duke3DActorDefinition enemyDefinition;
    enemyDefinition.tile = 0;
    enemyDefinition.health = 40;
    enemyDefinition.moveSpeed = 0.0;
    enemyDefinition.contactDamage = 0;
    enemyDefinition.attackRange = 96.0;
    enemyDefinition.collisionRadius = 128.0;
    Require(actors.RegisterDefinition(enemyDefinition), "actor definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "map sprite is registered as an actor");

    const double droppedWeaponFloor = imports.geometry->GetFloorZ(0, 2000.0, 2000.0);
    BuildSprite droppedWeapon;
    droppedWeapon.position = { 2000.0, 2000.0, droppedWeaponFloor - 32.0 * 256.0 };
    droppedWeapon.sector = 0;
    droppedWeapon.status = 1;
    droppedWeapon.texture = 23;
    droppedWeapon.xRepeat = 32;
    droppedWeapon.yRepeat = 32;
    droppedWeapon.zVelocity = -1024;
    const std::int32_t droppedWeaponIndex = imports.sprites->Create(droppedWeapon);
    Require(droppedWeaponIndex >= 0 &&
                !actors.IsActor(static_cast<std::size_t>(droppedWeaponIndex)),
            "dropped RPG sprite is a pickup rather than a registered CON actor");
    const double droppedWeaponStartZ = droppedWeapon.position.z;
    actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *risingDroppedWeapon = imports.sprites->Get(
        static_cast<std::size_t>(droppedWeaponIndex));
    Require(risingDroppedWeapon && risingDroppedWeapon->position.z < droppedWeaponStartZ,
            "a loose dropped weapon follows its upward toss before gravity reverses it");
    for (int tic = 0; tic < 120; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *landedDroppedWeapon = imports.sprites->Get(
        static_cast<std::size_t>(droppedWeaponIndex));
    Require(landedDroppedWeapon && landedDroppedWeapon->zVelocity == 0 &&
                std::abs(landedDroppedWeapon->position.z - droppedWeaponFloor) <= 1024.0,
            "a loose dropped weapon falls and settles on the sector floor");

    Duke3DPickupSystem pickups;
    Require(pickups.Initialize(imports), "pickup system initializes");
    const auto advancePickupTics = [&pickups, &player](int tics = 6)
    {
        std::size_t collected = 0;
        for (int tic = 0; tic < tics; ++tic)
            collected += pickups.FixedUpdate(player, 1.0 / 26.0);
        return collected;
    };
    Duke3DPickupDefinition healthDefinition;
    healthDefinition.tile = 1;
    healthDefinition.kind = Duke3DPickupKind::Health;
    healthDefinition.amount = 25;
    Require(pickups.RegisterDefinition(healthDefinition), "pickup definition is accepted");
    Duke3DPickupDefinition inventoryDefinition;
    inventoryDefinition.tile = 2;
    inventoryDefinition.kind = Duke3DPickupKind::Inventory;
    inventoryDefinition.amount = 1;
    inventoryDefinition.item = static_cast<std::int32_t>(Duke3DInventoryItem::Medkit);
    Require(pickups.RegisterDefinition(inventoryDefinition), "inventory pickup definition is accepted");
    Require(advancePickupTics() == 2, "nearby health and inventory pickups are collected after six actor tics");
    Require(player.GetState().GetHealth() == 100, "health pickup restores player health");
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 100,
            "first-aid pickup sets the reserve to MAXPLAYERHEALTH");
    Require(imports.sprites->Get(static_cast<std::size_t>(inventoryPickupIndex))->texture == -1,
            "collected inventory pickup is hidden without erasing its sprite slot");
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
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 1);
    Require(createDefaultPickup(53, 0, 88.0) >= 0,
            "standard first-aid pickup is created");
    Require(createDefaultPickup(41, 0, 96.0) >= 0,
            "standard battery ammunition pickup is created");
    Require(createDefaultPickup(40, 0, 104.0) >= 0,
            "standard loose shotgun ammunition pickup is created");
    Require(createDefaultPickup(49, 0, 112.0) >= 0,
            "standard shotgun shell box is created");
    Require(createDefaultPickup(44, 0, 120.0) >= 0,
            "standard rocket ammunition pickup is created");
    Require(createDefaultPickup(45, 0, 128.0) >= 0,
            "standard expander cell pickup is created");
    Require(createDefaultPickup(46, 0, 136.0) >= 0,
            "standard shrinker crystal pickup is created");
    Require(createDefaultPickup(47, 0, 144.0) >= 0,
            "standard pipe bomb ammunition pickup is created");
    Require(createDefaultPickup(42, 0, 152.0) >= 0,
            "standard devastator ammunition pickup is created");
    Require(createDefaultPickup(37, 0, 158.0) >= 0,
            "standard freeze ammunition pickup is created");
    Require(createDefaultPickup(60, 0, 100.0) >= 0,
            "standard red access card pickup is created");
    Require(createDefaultPickup(60, 21, 108.0) >= 0,
            "standard blue access card pickup is created");
    Require(createDefaultPickup(60, 23, 116.0) >= 0,
            "standard yellow access card pickup is created");
    Require(advancePickupTics() == 13,
            "built-in Duke3D health, ammo and access-card pickups are recognized");
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 100,
            "Duke3D first-aid tile refills the Atomic first-aid health reserve");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 68,
            "Duke3D battery ammo adds shared pistol and chaingun ammunition");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Shells) == 35,
            "Duke3D loose ammo and shotgun box add the correct shell amounts");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Rockets) == 50 &&
                player.GetState().GetAmmo(Duke3DAmmo::ExpanderCells) == 10 &&
                player.GetState().GetAmmo(Duke3DAmmo::ShrinkerCells) == 10,
            "Duke3D explosive, expander and shrinker ammo tiles are mapped");
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == 30 &&
                player.GetState().GetAmmo(Duke3DAmmo::DevastatorRounds) == 25 &&
                player.GetState().GetAmmo(Duke3DAmmo::FreezerCells) == 10,
            "Duke3D pipe bomb, devastator and freezer ammo tiles are mapped");
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red) &&
                player.GetState().HasKeycard(Duke3DKeycard::Blue) &&
                player.GetState().HasKeycard(Duke3DKeycard::Yellow),
            "Duke3D access-card palettes select all three keycard colors");

    player.Damage(25, Duke3DDamageType::Generic);
    const std::int32_t mediumRangePickup = createDefaultPickup(1, 0, 500.0);
    const std::int32_t beyondRangePickup = createDefaultPickup(1, 0, 900.0);
    BuildSprite inactivePickup;
    inactivePickup.position = { 40.0, 0.0, 8192.0 };
    inactivePickup.sector = 0;
    inactivePickup.status = 0;
    inactivePickup.texture = 1;
    inactivePickup.xRepeat = 16;
    inactivePickup.yRepeat = 16;
    const std::int32_t inactivePickupIndex = imports.sprites->Create(inactivePickup);
    Require(mediumRangePickup >= 0 && beyondRangePickup >= 0 && inactivePickupIndex >= 0,
            "pickup distance and inactive-sprite fixtures are created");
    Require(advancePickupTics() == 1,
            "Atomic's 844-unit pickup distance accepts a reachable item but rejects a farther one after six tics");
    Require(imports.sprites->Get(static_cast<std::size_t>(mediumRangePickup))->texture == -1 &&
                imports.sprites->Get(static_cast<std::size_t>(beyondRangePickup))->texture == 1,
            "pickup range uses planar Build distance and does not collect outside its limit");
    Require(imports.sprites->Get(static_cast<std::size_t>(inactivePickupIndex))->texture == 1,
            "inactive sprite slots cannot be collected as map pickups");

    BuildSprite *playerSprite = imports.sprites->Get(
        static_cast<std::size_t>(player.GetPlayerSpriteIndex()));
    Require(playerSprite != nullptr, "player sprite is available for shrunk-pickup test");
    playerSprite->xRepeat = 16;
    const std::int32_t shrunkPlayerPickup = createDefaultPickup(1, 0, 48.0);
    Require(shrunkPlayerPickup >= 0 && advancePickupTics() == 0 &&
                imports.sprites->Get(static_cast<std::size_t>(shrunkPlayerPickup))->texture == 1,
            "Atomic pickup actors ignore Duke while the player is shrunk");
    playerSprite->xRepeat = 64;
    imports.sprites->Get(static_cast<std::size_t>(shrunkPlayerPickup))->texture = -1;

    const std::array<std::pair<std::int32_t, double>, 10> weaponPickupFixtures = {{
        { 21, 200.0 },
        { 28, 208.0 },
        { 28, 216.0 },
        { 22, 224.0 },
        { 23, 232.0 },
        { 26, 240.0 },
        { 25, 248.0 },
        { 29, 256.0 },
        { 27, 264.0 },
        { 24, 272.0 }
    }};
    for (const auto &fixture : weaponPickupFixtures)
        Require(createDefaultPickup(fixture.first, 0, fixture.second) >= 0,
                "Atomic map weapon pickup fixture is created");
    Require(advancePickupTics() == weaponPickupFixtures.size(),
            "every standard Atomic weapon pickup, including a duplicate shotgun, is consumed");
    Require(player.GetState().OwnsWeapon(Duke3DWeapon::Pistol) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Shotgun) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Chaingun) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::RPG) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::PipeBomb) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Shrinker) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Expander) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Devastator) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::TripMine) &&
                player.GetState().OwnsWeapon(Duke3DWeapon::FreezeRay),
            "Atomic weapon pickups grant their weapons and Shrinker also unlocks Expander");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 166 &&
                player.GetState().GetAmmo(Duke3DAmmo::Shells) == 55 &&
                player.GetState().GetAmmo(Duke3DAmmo::Rockets) == 55 &&
                player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == 35 &&
                player.GetState().GetAmmo(Duke3DAmmo::ShrinkerCells) == 20 &&
                player.GetState().GetAmmo(Duke3DAmmo::DevastatorRounds) == 40 &&
                player.GetState().GetAmmo(Duke3DAmmo::TripMines) == 1 &&
                player.GetState().GetAmmo(Duke3DAmmo::FreezerCells) == 35,
            "Atomic weapon pickup amounts are added, including ammo from a duplicate weapon");
    Require(player.GetState().GetCurrentWeapon() == Duke3DWeapon::FreezeRay,
            "collecting a map weapon selects it using Atomic addweapon behavior");
    player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol);

    player.GetMutableState().AddInventory(Duke3DInventoryItem::Steroids, 1);
    Require(player.CycleInventoryItem(true) &&
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::Steroids,
            "DMO inventory-left action cycles backward through available items");
    Require(player.CycleInventoryItem(false) &&
                player.GetSelectedInventoryItem() == Duke3DInventoryItem::Medkit,
            "DMO inventory-right action cycles forward through available items");

    Duke3DWeaponSystem weapons;
    Require(weapons.Initialize(imports, player, actors), "weapon system initializes");
    imports.assets = engine.GetImports().assets;
    Require(imports.assets != nullptr,
            "HEAVYHBOMB clip test receives the engine ART asset manager");
    BuildTile heavyBombArtTile;
    heavyBombArtTile.width = 16;
    heavyBombArtTile.height = 16;
    heavyBombArtTile.pixels.resize(16u * 16u);
    Require(imports.assets->StoreTile(362, std::move(heavyBombArtTile)),
            "HEAVYHBOMB clip test stores the tile height used by Atomic's movesprite");
    for (std::uint8_t index = 0; index < static_cast<std::uint8_t>(Duke3DWeapon::Count); ++index)
        Require(Duke3DWeaponSystem::IsWeaponSupported(static_cast<Duke3DWeapon>(index)),
                "every declared weapon has a firing profile");
    BuildInputEvent fire;
    fire.type = BuildInputEventType::MouseButtonDown;
    fire.mouseButton = 1;
    weapons.HandleInput(fire);
    weapons.FixedUpdate(1.0 / 60.0);
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 67,
            "pistol shot spends one bullet after the built-in battery ammo pickup");
    Require(actors.GetHealth(static_cast<std::size_t>(enemyIndex)) == 20,
            "pistol ray hit damages the registered actor");
    Require(weapons.GetHudTile() >= 0 && !weapons.IsHolstered(),
            "weapon viewmodel starts visible");
    weapons.ToggleHolster();
    Require(weapons.IsHolstered() && weapons.GetHudTile() == -1,
            "holster action hides the weapon viewmodel");
    weapons.ClearFireInput();
    Require(weapons.IsHolstered(),
            "clearing held fire input does not undo the holster state");
    weapons.ToggleHolster();
    Require(!weapons.IsHolstered() && weapons.GetHudTile() >= 0,
            "holster action restores the current weapon viewmodel");

    Require(actors.ApplyDamage(static_cast<std::size_t>(enemyIndex), 20),
            "actor accepts a final damage hit");
    Require(actors.GetLivingActorCount() == 0, "dead actor leaves the active actor list");
    Require(imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->texture == -1,
            "dead actor is hidden without erasing its sprite slot");

    BuildInputEvent releaseFire;
    releaseFire.type = BuildInputEventType::MouseButtonUp;
    releaseFire.mouseButton = 1;
    weapons.HandleInput(releaseFire);
    weapons.FixedUpdate(0.1);
    weapons.FixedUpdate(0.1);
    weapons.FixedUpdate(0.1);
    weapons.FixedUpdate(0.1);
    player.GetMutableState().UnlockWeapon(Duke3DWeapon::RPG);
    player.GetMutableState().AddAmmo(Duke3DAmmo::Rockets, 1);
    BuildInputEvent selectRpg;
    selectRpg.type = BuildInputEventType::KeyDown;
    selectRpg.key = BuildKey::Digit5;
    weapons.HandleInput(selectRpg);
    weapons.FixedUpdate(0.1);
    weapons.FixedUpdate(0.1);
    BuildInputEvent fireRocket = fire;
    weapons.HandleInput(fireRocket);
    weapons.FixedUpdate(1.0 / 60.0);
    Require(weapons.GetActiveProjectileCount() == 1,
            "RPG launches a timed projectile");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Rockets) == 50,
            "RPG launch spends one rocket from the built-in rocket-ammo pickup");

    weapons.ResetTransientState();
    player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol);
    player.SetTipTimer(26);
    const std::int32_t pistolAmmoBeforeTip = player.GetState().GetAmmo(Duke3DAmmo::Bullets);
    const std::int32_t targetHealthBeforeTip = actors.GetHealth(
        static_cast<std::size_t>(targetIndex));
    BuildInputEvent tipFire;
    tipFire.type = BuildInputEventType::MouseButtonDown;
    tipFire.mouseButton = 1;
    weapons.HandleInput(tipFire);
    weapons.FixedUpdate(0.01);
    BuildInputEvent tipRelease;
    tipRelease.type = BuildInputEventType::MouseButtonUp;
    tipRelease.mouseButton = 1;
    weapons.HandleInput(tipRelease);
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == pistolAmmoBeforeTip &&
                actors.GetHealth(static_cast<std::size_t>(targetIndex)) == targetHealthBeforeTip,
            "tip blocks weapon fire and does not spend ammo while its animation is active");
    player.SetTipTimer(0);
    weapons.ResetTransientState();

    const BuildSprite *droppedPickupPlayer = imports.sprites->Get(
        static_cast<std::size_t>(player.GetPlayerSpriteIndex()));
    Require(droppedPickupPlayer && droppedPickupPlayer->sector >= 0,
            "tossed pickup test has a valid player sprite");
    const double droppedPickupFloor = imports.geometry->GetFloorZ(
        droppedPickupPlayer->sector, droppedPickupPlayer->position.x + 128.0,
        droppedPickupPlayer->position.y);
    BuildSprite droppedRpgPickup;
    droppedRpgPickup.position = {
        droppedPickupPlayer->position.x + 128.0,
        droppedPickupPlayer->position.y,
        droppedPickupFloor - 32.0 * 256.0
    };
    droppedRpgPickup.sector = droppedPickupPlayer->sector;
    droppedRpgPickup.status = 1;
    droppedRpgPickup.texture = 23;
    droppedRpgPickup.xRepeat = 32;
    droppedRpgPickup.yRepeat = 32;
    droppedRpgPickup.zVelocity = -1024;
    const std::int32_t droppedRpgPickupIndex = imports.sprites->Create(droppedRpgPickup);
    Require(droppedRpgPickupIndex >= 0,
            "a tossed RPG pickup is created as a normal status-one sprite");
    const std::int32_t rocketsBeforeDroppedPickup =
        player.GetState().GetAmmo(Duke3DAmmo::Rockets);
    for (int tic = 0; tic < 120; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *landedRpgPickup = imports.sprites->Get(
        static_cast<std::size_t>(droppedRpgPickupIndex));
    Require(landedRpgPickup && landedRpgPickup->zVelocity == 0 &&
                std::abs(landedRpgPickup->position.z - droppedPickupFloor) <= 1024.0,
            "tossed RPG pickup receives gravity and settles before collection");
    std::size_t droppedPickupCount = 0;
    for (int tic = 0; tic < 6; ++tic)
        droppedPickupCount += pickups.FixedUpdate(player, 1.0 / 26.0);
    Require(droppedPickupCount == 1 &&
                imports.sprites->Get(static_cast<std::size_t>(droppedRpgPickupIndex))->texture == -1 &&
                player.GetState().GetAmmo(Duke3DAmmo::Rockets) ==
                    rocketsBeforeDroppedPickup + 5,
            "the landed tossed RPG uses the regular pickup path and grants Atomic rocket ammo");

    weapons.SetHeavyBombPickupTile(362);
    Require(weapons.SetHeavyBombRespawnOptions(false, 768, 1405, -1, -1, -1, -1),
            "Atomic APLAYER and item-respawn settings are configured for pipe bombs");
    const auto advancePipeBombTic = [&weapons, &actors, &player]()
    {
        constexpr double ActorTic = 1.0 / 26.0;
        weapons.FixedUpdate(ActorTic);
        actors.FixedUpdate(ActorTic, player);
        weapons.UpdateHeavyBombPickups(ActorTic);
    };
    const BuildSprite *bombPickupPlayerReference = imports.sprites->Get(
        static_cast<std::size_t>(player.GetPlayerSpriteIndex()));
    Require(bombPickupPlayerReference && bombPickupPlayerReference->sector >= 0,
            "dedicated pipe-bomb pickup has a valid local player");
    const BuildSprite bombPickupPlayer = *bombPickupPlayerReference;
    const auto placePipeBombOnFloor = [&imports](BuildSprite &sprite)
    {
        sprite.position.z = imports.geometry->GetFloorZ(
            sprite.sector, sprite.position.x, sprite.position.y) - 256.0;
    };

    const std::vector<BuildSector> originalPortalTestSectors = world.sectors;
    const std::vector<BuildWall> originalPortalTestWalls = world.walls;
    BuildSector adjacentPortalSector;
    adjacentPortalSector.firstWall = 4;
    adjacentPortalSector.wallCount = 4;
    adjacentPortalSector.ceilingZ = world.sectors[0].ceilingZ;
    adjacentPortalSector.floorZ = world.sectors[0].floorZ;
    world.sectors.push_back(adjacentPortalSector);
    world.walls[1].nextWall = 7;
    world.walls[1].nextSector = 1;
    world.walls.push_back(BuildWall{ 4096, 4096, 5 });
    world.walls.push_back(BuildWall{ 12288, 4096, 6 });
    world.walls.push_back(BuildWall{ 12288, -4096, 7 });
    world.walls.push_back(BuildWall{ 4096, -4096, 4 });
    world.walls[7].nextWall = 1;
    world.walls[7].nextSector = 0;

    BuildSprite portalPipeBomb;
    portalPipeBomb.position = { 4088.25, 0.0,
        static_cast<double>(world.sectors[0].floorZ) - 900.0 };
    portalPipeBomb.sector = 0;
    portalPipeBomb.status = 2;
    portalPipeBomb.clipDistance = 0;
    portalPipeBomb.texture = 362;
    portalPipeBomb.shade = -17;
    portalPipeBomb.xRepeat = 9;
    portalPipeBomb.yRepeat = 9;
    portalPipeBomb.yVelocity = 4;
    portalPipeBomb.flags = 257u;
    portalPipeBomb.angle = 0;
    portalPipeBomb.xVelocity = 16;
    portalPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    const std::int32_t portalPipeBombIndex = imports.sprites->Create(portalPipeBomb);
    Require(portalPipeBombIndex >= 0,
            "a HEAVYHBOMB is created immediately before a portal with narrow floor clearance");
    advancePipeBombTic();
    const BuildSprite *portalMovedPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(portalPipeBombIndex));
    Require(portalMovedPipeBomb && portalMovedPipeBomb->sector == 1 &&
                portalMovedPipeBomb->position.x > 4096.0,
            "HEAVYHBOMB crosses the portal using its ART-height sprite-top clip origin");
    Require(imports.sprites->Destroy(static_cast<std::size_t>(portalPipeBombIndex)),
            "the portal collision fixture is removed");
    world.sectors = originalPortalTestSectors;
    world.walls = originalPortalTestWalls;

    BuildSprite nearbyCollisionPipeBomb;
    nearbyCollisionPipeBomb.position = { bombPickupPlayer.position.x + 500.0,
                                         bombPickupPlayer.position.y,
                                         bombPickupPlayer.position.z };
    nearbyCollisionPipeBomb.sector = bombPickupPlayer.sector;
    nearbyCollisionPipeBomb.status = 2;
    nearbyCollisionPipeBomb.clipDistance = 0;
    nearbyCollisionPipeBomb.texture = 362;
    nearbyCollisionPipeBomb.shade = -17;
    nearbyCollisionPipeBomb.xRepeat = 9;
    nearbyCollisionPipeBomb.yRepeat = 9;
    nearbyCollisionPipeBomb.yVelocity = 4;
    nearbyCollisionPipeBomb.flags = 257u | 4u;
    nearbyCollisionPipeBomb.owner =
        static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(nearbyCollisionPipeBomb);
    const std::int32_t nearbyCollisionPipeBombIndex =
        imports.sprites->Create(nearbyCollisionPipeBomb);
    Require(nearbyCollisionPipeBombIndex >= 0,
            "nearby HEAVYHBOMB fixture is created for its collision-state test");

    BuildSprite distantCollisionPipeBomb = nearbyCollisionPipeBomb;
    distantCollisionPipeBomb.position.x = bombPickupPlayer.position.x + 1200.0;
    const std::int32_t distantCollisionPipeBombIndex =
        imports.sprites->Create(distantCollisionPipeBomb);
    Require(distantCollisionPipeBombIndex >= 0,
            "distant HEAVYHBOMB fixture is created for its collision-state test");

    advancePipeBombTic();
    const BuildSprite *nearbyCollisionPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(nearbyCollisionPipeBombIndex));
    const BuildSprite *distantCollisionPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(distantCollisionPipeBombIndex));
    Require(nearbyCollisionPipeBombSprite &&
                (nearbyCollisionPipeBombSprite->flags & 257u) == 0 &&
                (nearbyCollisionPipeBombSprite->flags & 4u) != 0 &&
                distantCollisionPipeBombSprite &&
                (distantCollisionPipeBombSprite->flags & 257u) == 257u,
            "HEAVYHBOMB clears collision bits within 1220 findplayer units and restores them beyond");

    Require(weapons.SetHeavyBombWaterSplashTile(1600, 200),
            "water splash animation and FLOORSLIME tiles are configured for the native actor test");
    BuildSector &pipeBombWaterSector =
        world.sectors[static_cast<std::size_t>(bombPickupPlayer.sector)];
    const std::int16_t originalPipeBombSectorLotag = pipeBombWaterSector.lotag;
    const std::int16_t originalPipeBombFloorTexture = pipeBombWaterSector.floorTexture;
    pipeBombWaterSector.lotag = 1;
    pipeBombWaterSector.floorTexture = 200;
    BuildSprite waterPipeBomb;
    waterPipeBomb.position = { bombPickupPlayer.position.x + 900.0,
                               bombPickupPlayer.position.y,
                               bombPickupPlayer.position.z };
    waterPipeBomb.sector = bombPickupPlayer.sector;
    waterPipeBomb.status = 2;
    waterPipeBomb.clipDistance = 0;
    waterPipeBomb.texture = 362;
    waterPipeBomb.shade = -17;
    waterPipeBomb.xRepeat = 9;
    waterPipeBomb.yRepeat = 9;
    waterPipeBomb.yVelocity = 4;
    waterPipeBomb.flags = 257u;
    waterPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(waterPipeBomb);
    const double waterPipeBombFloor = imports.geometry->GetFloorZ(
        waterPipeBomb.sector, waterPipeBomb.position.x, waterPipeBomb.position.y);
    const std::int32_t waterPipeBombIndex = imports.sprites->Create(waterPipeBomb);
    Require(waterPipeBombIndex >= 0,
            "native HEAVYHBOMB is created in a surface-water sector");
    const std::size_t waterSplashStart = world.sprites.size();
    advancePipeBombTic();
    const BuildSprite *floatingWaterPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(waterPipeBombIndex));
    Require(floatingWaterPipeBomb &&
                std::abs(floatingWaterPipeBomb->position.z -
                    (waterPipeBombFloor - 256.0 + 32.0 * 256.0)) < 0.01,
            "a settled HEAVYHBOMB moves by 32 BUILD units in surface water");
    const auto firstWaterSplash = std::find_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(waterSplashStart),
        world.sprites.end(),
        [waterPipeBombIndex](const BuildSprite &candidate)
        {
            return candidate.owner == waterPipeBombIndex && candidate.texture == 1600 &&
                candidate.status == 5;
        });
    Require(firstWaterSplash != world.sprites.end() &&
                firstWaterSplash->flags == 128u && firstWaterSplash->shade == -16 &&
                firstWaterSplash->xRepeat >= 8 && firstWaterSplash->xRepeat <= 15 &&
                firstWaterSplash->xRepeat == firstWaterSplash->yRepeat &&
                firstWaterSplash->palette == 7 &&
                firstWaterSplash->extra == std::numeric_limits<std::int16_t>::min() &&
                firstWaterSplash->clipDistance == 0 &&
                std::abs(firstWaterSplash->position.z - waterPipeBombFloor) < 0.01,
            "surface-water HEAVYHBOMB creates a random-sized slime-paletted WATERSPLASH2 sprite");
    for (int tic = 0; tic < 3; ++tic)
        advancePipeBombTic();
    const std::size_t repeatedWaterSplashes = static_cast<std::size_t>(std::count_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(waterSplashStart),
        world.sprites.end(),
        [waterPipeBombIndex](const BuildSprite &candidate)
        {
            return candidate.owner == waterPipeBombIndex && candidate.texture >= 1600 &&
                candidate.texture <= 1604;
        }));
    Require(repeatedWaterSplashes == 1 &&
                firstWaterSplash->texture == 1601,
            "HEAVYHBOMB emits one splash on water entry and advances its native splash frames");
    for (int tic = 0; tic < 12; ++tic)
        advancePipeBombTic();
    Require(firstWaterSplash->texture == -1,
            "the WATERSPLASH2 actor completes its five-frame transient lifecycle");
    pipeBombWaterSector.lotag = originalPipeBombSectorLotag;
    pipeBombWaterSector.floorTexture = originalPipeBombFloorTexture;
    weapons.SetHeavyBombWaterSplashTile(-1);

    BuildSprite bouncingPipeBomb;
    bouncingPipeBomb.position = { bombPickupPlayer.position.x + 900.0,
                                  bombPickupPlayer.position.y,
                                  bombPickupPlayer.position.z };
    bouncingPipeBomb.sector = bombPickupPlayer.sector;
    bouncingPipeBomb.status = 2;
    bouncingPipeBomb.clipDistance = 0;
    bouncingPipeBomb.texture = 362;
    bouncingPipeBomb.shade = -17;
    bouncingPipeBomb.xRepeat = 9;
    bouncingPipeBomb.yRepeat = 9;
    bouncingPipeBomb.yVelocity = 0;
    bouncingPipeBomb.flags = 257u;
    bouncingPipeBomb.angle = 0;
    bouncingPipeBomb.xVelocity = 16;
    bouncingPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(bouncingPipeBomb);
    const double bouncingPipeBombFloor = imports.geometry->GetFloorZ(
        bouncingPipeBomb.sector, bouncingPipeBomb.position.x, bouncingPipeBomb.position.y);
    const std::int32_t bouncingPipeBombIndex = imports.sprites->Create(bouncingPipeBomb);
    Require(bouncingPipeBombIndex >= 0,
            "native HEAVYHBOMB actor is created for gravity and bounce testing");
    advancePipeBombTic();
    const BuildSprite *firstBouncePipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(bouncingPipeBombIndex));
    Require(firstBouncePipeBomb && firstBouncePipeBomb->yVelocity == 1 &&
                firstBouncePipeBomb->zVelocity == -1024 &&
                std::abs(firstBouncePipeBomb->position.z -
                    (bouncingPipeBombFloor - 256.0 - 512.0)) < 0.01 &&
                firstBouncePipeBomb->position.x == bouncingPipeBomb.position.x + 16.0 &&
                firstBouncePipeBomb->xVelocity == 11 &&
                (firstBouncePipeBomb->flags & 4u) != 0,
            "HEAVYHBOMB performs its first floor bounce, moves horizontally and damps x velocity");
    for (int tic = 0; tic < 120; ++tic)
        advancePipeBombTic();
    const BuildSprite *settledBouncePipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(bouncingPipeBombIndex));
    Require(settledBouncePipeBomb && settledBouncePipeBomb->yVelocity == 3 &&
                settledBouncePipeBomb->zVelocity == 0 &&
                std::abs(settledBouncePipeBomb->position.z -
                    (bouncingPipeBombFloor - 256.0)) < 0.01 &&
                settledBouncePipeBomb->xVelocity == 0,
            "HEAVYHBOMB completes its three native bounces and settles on the floor");

    BuildSprite wallBouncePipeBomb;
    wallBouncePipeBomb.position = { 4000.0, 0.0, bombPickupPlayer.position.z };
    wallBouncePipeBomb.sector = bombPickupPlayer.sector;
    wallBouncePipeBomb.status = 2;
    wallBouncePipeBomb.clipDistance = 0;
    wallBouncePipeBomb.texture = 362;
    wallBouncePipeBomb.shade = -17;
    wallBouncePipeBomb.xRepeat = 9;
    wallBouncePipeBomb.yRepeat = 9;
    wallBouncePipeBomb.yVelocity = 4;
    wallBouncePipeBomb.flags = 257u;
    wallBouncePipeBomb.angle = 0;
    wallBouncePipeBomb.xVelocity = 128;
    wallBouncePipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(wallBouncePipeBomb);
    const std::int32_t wallBouncePipeBombIndex = imports.sprites->Create(wallBouncePipeBomb);
    Require(wallBouncePipeBombIndex >= 0,
            "native HEAVYHBOMB is created near a wall for reflection testing");
    advancePipeBombTic();
    const BuildSprite *reflectedWallPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(wallBouncePipeBombIndex));
    Require(reflectedWallPipeBomb && reflectedWallPipeBomb->angle == 1024 &&
                reflectedWallPipeBomb->xVelocity < 64 &&
                reflectedWallPipeBomb->position.x <= 4096.0,
            "HEAVYHBOMB reflects its direction and loses half its speed after a wall hit");

    BuildSprite spriteCollisionBlocker;
    spriteCollisionBlocker.position = { 2700.0, 0.0,
        imports.geometry->GetFloorZ(0, 2700.0, 0.0) - 256.0 };
    spriteCollisionBlocker.sector = 0;
    spriteCollisionBlocker.status = 1;
    spriteCollisionBlocker.texture = 0;
    spriteCollisionBlocker.flags = 1u;
    spriteCollisionBlocker.xRepeat = 16;
    spriteCollisionBlocker.yRepeat = 32;
    spriteCollisionBlocker.clipDistance = 32;
    const std::int32_t spriteCollisionBlockerIndex =
        imports.sprites->Create(spriteCollisionBlocker);
    Require(spriteCollisionBlockerIndex >= 0,
            "a clipping sprite is created for HEAVYHBOMB collision-type testing");

    BuildSprite spriteCollisionPipeBomb;
    spriteCollisionPipeBomb.position = { 2500.0, 0.0,
        imports.geometry->GetFloorZ(0, 2500.0, 0.0) - 256.0 };
    spriteCollisionPipeBomb.sector = 0;
    spriteCollisionPipeBomb.status = 2;
    spriteCollisionPipeBomb.clipDistance = 0;
    spriteCollisionPipeBomb.texture = 362;
    spriteCollisionPipeBomb.shade = -17;
    spriteCollisionPipeBomb.xRepeat = 9;
    spriteCollisionPipeBomb.yRepeat = 9;
    spriteCollisionPipeBomb.yVelocity = 4;
    spriteCollisionPipeBomb.flags = 257u;
    spriteCollisionPipeBomb.angle = 0;
    spriteCollisionPipeBomb.xVelocity = 128;
    spriteCollisionPipeBomb.owner =
        static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    const std::int32_t spriteCollisionPipeBombIndex =
        imports.sprites->Create(spriteCollisionPipeBomb);
    Require(spriteCollisionPipeBombIndex >= 0,
            "HEAVYHBOMB is created with a sprite directly in its path");
    advancePipeBombTic();
    const BuildSprite *spriteCollisionPipeBombResult = imports.sprites->Get(
        static_cast<std::size_t>(spriteCollisionPipeBombIndex));
    Require(spriteCollisionPipeBombResult &&
                spriteCollisionPipeBombResult->position.x < 2700.0 &&
                spriteCollisionPipeBombResult->angle == 0,
            "HEAVYHBOMB stops at a sprite without applying the wall-reflection response");
    Require(imports.sprites->Destroy(
                static_cast<std::size_t>(spriteCollisionPipeBombIndex)) &&
                imports.sprites->Destroy(
                    static_cast<std::size_t>(spriteCollisionBlockerIndex)),
            "HEAVYHBOMB sprite-collision fixtures are removed");

    BuildSprite negativeFractionPipeBomb;
    negativeFractionPipeBomb.position = {
        bombPickupPlayer.position.x + 900.0,
        bombPickupPlayer.position.y + 900.0,
        bombPickupPlayer.position.z
    };
    negativeFractionPipeBomb.sector = bombPickupPlayer.sector;
    negativeFractionPipeBomb.status = 2;
    negativeFractionPipeBomb.clipDistance = 0;
    negativeFractionPipeBomb.texture = 362;
    negativeFractionPipeBomb.shade = -17;
    negativeFractionPipeBomb.xRepeat = 9;
    negativeFractionPipeBomb.yRepeat = 9;
    negativeFractionPipeBomb.yVelocity = 4;
    negativeFractionPipeBomb.flags = 257u;
    negativeFractionPipeBomb.angle = 1728;
    negativeFractionPipeBomb.xVelocity = 1;
    negativeFractionPipeBomb.owner =
        static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(negativeFractionPipeBomb);
    const std::int32_t negativeFractionPipeBombIndex =
        imports.sprites->Create(negativeFractionPipeBomb);
    Require(negativeFractionPipeBombIndex >= 0 &&
                world.sineTable[1728] < 0 && world.sineTable[1728] > -16384,
            "a one-unit pipe-bomb velocity produces a negative fractional fixed-point step");
    advancePipeBombTic();
    const BuildSprite *negativeFractionPipeBombResult = imports.sprites->Get(
        static_cast<std::size_t>(negativeFractionPipeBombIndex));
    Require(negativeFractionPipeBombResult &&
                negativeFractionPipeBombResult->position.y ==
                    negativeFractionPipeBomb.position.y - 1.0,
            "Atomic arithmetic shifting preserves a negative one-unit bomb movement step");

    BuildSprite negativeVerticalPipeBomb;
    negativeVerticalPipeBomb.position = { bombPickupPlayer.position.x + 900.0,
                                          bombPickupPlayer.position.y + 900.0,
                                          0.0 };
    negativeVerticalPipeBomb.sector = bombPickupPlayer.sector;
    negativeVerticalPipeBomb.status = 2;
    negativeVerticalPipeBomb.clipDistance = 0;
    negativeVerticalPipeBomb.texture = 362;
    negativeVerticalPipeBomb.shade = -17;
    negativeVerticalPipeBomb.xRepeat = 9;
    negativeVerticalPipeBomb.yRepeat = 9;
    negativeVerticalPipeBomb.yVelocity = 4;
    negativeVerticalPipeBomb.zVelocity = -177;
    negativeVerticalPipeBomb.flags = 257u;
    negativeVerticalPipeBomb.owner =
        static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    const std::int32_t negativeVerticalPipeBombIndex =
        imports.sprites->Create(negativeVerticalPipeBomb);
    Require(negativeVerticalPipeBombIndex >= 0,
            "a HEAVYHBOMB is created with a one-unit negative vertical remainder");
    advancePipeBombTic();
    const BuildSprite *negativeVerticalPipeBombResult = imports.sprites->Get(
        static_cast<std::size_t>(negativeVerticalPipeBombIndex));
    Require(negativeVerticalPipeBombResult &&
                negativeVerticalPipeBombResult->zVelocity == -1 &&
                negativeVerticalPipeBombResult->position.z == -1.0,
            "Atomic vertical TICSPERFRAME integration preserves negative fractional movement");
    Require(imports.sprites->Destroy(
                static_cast<std::size_t>(negativeVerticalPipeBombIndex)),
            "the negative vertical movement fixture is removed");

    const std::int32_t pipeBombAmmoBeforeDrop =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    BuildSprite droppedPipeBomb;
    droppedPipeBomb.position = { bombPickupPlayer.position.x + 128.0,
                                 bombPickupPlayer.position.y,
                                 bombPickupPlayer.position.z };
    droppedPipeBomb.sector = bombPickupPlayer.sector;
    droppedPipeBomb.status = 2;
    droppedPipeBomb.clipDistance = 0;
    droppedPipeBomb.texture = 362;
    droppedPipeBomb.shade = -17;
    droppedPipeBomb.xRepeat = 9;
    droppedPipeBomb.yRepeat = 9;
    droppedPipeBomb.yVelocity = 4;
    droppedPipeBomb.flags = 257u;
    droppedPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(droppedPipeBomb);
    const std::int32_t droppedPipeBombIndex = imports.sprites->Create(droppedPipeBomb);
    Require(droppedPipeBombIndex >= 0,
            "tossweapon-style HEAVYHBOMB sprite is created for its dedicated pickup path");
    for (int tic = 0; tic < 8; ++tic)
        advancePipeBombTic();
    const BuildSprite *youngPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(droppedPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == pipeBombAmmoBeforeDrop &&
                youngPipeBomb && youngPipeBomb->texture == 362,
            "a thrown HEAVYHBOMB is not collectible during its first eight actor updates");
    advancePipeBombTic();
    const BuildSprite *collectedPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(droppedPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == pipeBombAmmoBeforeDrop + 1 &&
                player.GetState().GetCurrentWeapon() == Duke3DWeapon::PipeBomb &&
                collectedPipeBomb && collectedPipeBomb->texture == -1 &&
                (collectedPipeBomb->flags & 0x8000u) != 0,
            "a tossed HEAVYHBOMB becomes collectible on the ninth actor update");

    const std::int32_t pipeBombAmmoBeforeStop =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    BuildSprite movingPipeBomb;
    movingPipeBomb.position = { bombPickupPlayer.position.x + 128.0,
                                bombPickupPlayer.position.y,
                                bombPickupPlayer.position.z };
    movingPipeBomb.sector = bombPickupPlayer.sector;
    movingPipeBomb.status = 2;
    movingPipeBomb.clipDistance = 0;
    movingPipeBomb.texture = 362;
    movingPipeBomb.shade = -17;
    movingPipeBomb.xRepeat = 9;
    movingPipeBomb.yRepeat = 9;
    movingPipeBomb.yVelocity = 4;
    movingPipeBomb.flags = 257u;
    movingPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    movingPipeBomb.xVelocity = 64;
    placePipeBombOnFloor(movingPipeBomb);
    const std::int32_t movingPipeBombIndex = imports.sprites->Create(movingPipeBomb);
    Require(movingPipeBombIndex >= 0, "moving HEAVYHBOMB pickup is created");
    for (int tic = 0; tic < 8; ++tic)
        advancePipeBombTic();
    BuildSprite *movingPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(movingPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == pipeBombAmmoBeforeStop &&
                movingPipeBombSprite && movingPipeBombSprite->texture == 362,
            "a thrown HEAVYHBOMB waits while it still has horizontal motion");
    movingPipeBombSprite->xVelocity = 0;
    advancePipeBombTic();
    const BuildSprite *collectedMovingPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(movingPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == pipeBombAmmoBeforeStop + 1 &&
                collectedMovingPipeBomb && collectedMovingPipeBomb->texture == -1,
            "a moving HEAVYHBOMB becomes collectible when its horizontal velocity reaches zero");

    BuildSprite distantPipeBomb;
    distantPipeBomb.position = { bombPickupPlayer.position.x + 900.0,
                                  bombPickupPlayer.position.y,
                                  bombPickupPlayer.position.z };
    distantPipeBomb.sector = bombPickupPlayer.sector;
    distantPipeBomb.status = 2;
    distantPipeBomb.clipDistance = 0;
    distantPipeBomb.texture = 362;
    distantPipeBomb.shade = -17;
    distantPipeBomb.xRepeat = 9;
    distantPipeBomb.yRepeat = 9;
    distantPipeBomb.yVelocity = 4;
    distantPipeBomb.flags = 257u;
    distantPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(distantPipeBomb);
    const std::int32_t distantPipeBombIndex = imports.sprites->Create(distantPipeBomb);
    Require(distantPipeBombIndex >= 0, "distant tossed pipe bomb is created");
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *distantPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(distantPipeBombIndex));
    Require(distantPipeBombSprite && distantPipeBombSprite->texture == 362,
            "the dedicated HEAVYHBOMB pickup keeps the original shorter 788-unit range");

    const std::int32_t pipeBombAmmoBeforeLongWait =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    BuildSprite longWaitingPipeBomb;
    longWaitingPipeBomb.position = { bombPickupPlayer.position.x + 900.0,
                                     bombPickupPlayer.position.y,
                                     bombPickupPlayer.position.z };
    longWaitingPipeBomb.sector = bombPickupPlayer.sector;
    longWaitingPipeBomb.status = 2;
    longWaitingPipeBomb.clipDistance = 0;
    longWaitingPipeBomb.texture = 362;
    longWaitingPipeBomb.shade = -17;
    longWaitingPipeBomb.xRepeat = 9;
    longWaitingPipeBomb.yRepeat = 9;
    longWaitingPipeBomb.yVelocity = 4;
    longWaitingPipeBomb.flags = 257u;
    longWaitingPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(longWaitingPipeBomb);
    const std::int32_t longWaitingPipeBombIndex =
        imports.sprites->Create(longWaitingPipeBomb);
    Require(longWaitingPipeBombIndex >= 0,
            "long-wait HEAVYHBOMB pickup is created outside the pickup range");
    for (int tic = 0; tic < 250; ++tic)
        advancePipeBombTic();
    BuildSprite *longWaitingPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(longWaitingPipeBombIndex));
    Require(longWaitingPipeBombSprite && longWaitingPipeBombSprite->texture == 362,
            "an owned HEAVYHBOMB remains available while it waits outside pickup range");
    longWaitingPipeBombSprite->position.x = bombPickupPlayer.position.x + 96.0;
    advancePipeBombTic();
    const BuildSprite *collectedLongWaitingPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(longWaitingPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                pipeBombAmmoBeforeLongWait + 1 &&
                collectedLongWaitingPipeBomb && collectedLongWaitingPipeBomb->texture == -1,
            "a long-wait HEAVYHBOMB remains eligible after its eight-tic age has elapsed");

    player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol);
    BuildSprite mapOwnedPipeBomb;
    mapOwnedPipeBomb.position = { bombPickupPlayer.position.x + 96.0,
                                  bombPickupPlayer.position.y,
                                  bombPickupPlayer.position.z };
    mapOwnedPipeBomb.sector = bombPickupPlayer.sector;
    mapOwnedPipeBomb.status = 0;
    mapOwnedPipeBomb.texture = 362;
    const std::int32_t mapOwnedPipeBombIndex = imports.sprites->Create(mapOwnedPipeBomb);
    Require(mapOwnedPipeBombIndex >= 0, "map-owned HEAVYHBOMB sprite is created");
    const BuildSprite *mapOwnedPipeBombBeforeSetup = imports.sprites->Get(
        static_cast<std::size_t>(mapOwnedPipeBombIndex));
    Require(mapOwnedPipeBombBeforeSetup && mapOwnedPipeBombBeforeSetup->owner == -1 &&
                mapOwnedPipeBombBeforeSetup->xRepeat == 0,
            "map-owned HEAVYHBOMB begins with uninitialized map spawn fields");
    Require(weapons.InitializeHeavyBombMapActors() >= 1,
            "native map HEAVYHBOMB sprites are initialized before the actor loop");
    BuildSprite *mapOwnedPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(mapOwnedPipeBombIndex));
    Require(mapOwnedPipeBombSprite && mapOwnedPipeBombSprite->status == 2 &&
                mapOwnedPipeBombSprite->owner == mapOwnedPipeBombIndex &&
                mapOwnedPipeBombSprite->xRepeat == 9 && mapOwnedPipeBombSprite->yRepeat == 9 &&
                mapOwnedPipeBombSprite->shade == -17 &&
                mapOwnedPipeBombSprite->clipDistance == 0 &&
                mapOwnedPipeBombSprite->yVelocity == 4 &&
                (mapOwnedPipeBombSprite->flags & 257u) == 257u,
            "map HEAVYHBOMB receives Atomic's native owner, status, size and actor fields");
    placePipeBombOnFloor(*mapOwnedPipeBombSprite);
    const std::int32_t pipeBombAmmoBeforeMapPickup =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *collectedMapPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(mapOwnedPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                pipeBombAmmoBeforeMapPickup + 1 &&
                player.GetState().GetCurrentWeapon() == Duke3DWeapon::Pistol &&
                player.GetPaletteFlashRed() == 0 &&
                player.GetPaletteFlashGreen() == 32 &&
                player.GetPaletteFlashBlue() == 0 &&
                collectedMapPipeBomb && collectedMapPipeBomb->texture == -1 &&
                collectedMapPipeBomb->owner == mapOwnedPipeBombIndex,
            "a map-owned HEAVYHBOMB grants ammo, flashes green and keeps the current weapon");

    Duke3DActorDefinition transporterStarDefinition;
    transporterStarDefinition.tile = 1630;
    transporterStarDefinition.scriptControlled = true;
    Require(actors.RegisterDefinition(transporterStarDefinition),
            "the CON transporter-star actor definition is registered for respawn tests");
    Require(!weapons.SetHeavyBombRespawnOptions(true, 32767, 1405,
                3190, 3200, 3210, 1630),
            "item respawn rejects a duration that cannot fit the marker's signed age field");
    Require(weapons.SetHeavyBombRespawnOptions(true, 768, 1405, 3190, 3200, 3210, 1630),
            "Atomic item respawn is enabled for map-owned pipe bombs");
    BuildSprite respawningMapPipeBomb;
    respawningMapPipeBomb.position = { bombPickupPlayer.position.x + 96.0,
                                       bombPickupPlayer.position.y,
                                       bombPickupPlayer.position.z };
    respawningMapPipeBomb.sector = bombPickupPlayer.sector;
    respawningMapPipeBomb.status = 2;
    respawningMapPipeBomb.clipDistance = 0;
    respawningMapPipeBomb.texture = 362;
    respawningMapPipeBomb.shade = -17;
    respawningMapPipeBomb.xRepeat = 9;
    respawningMapPipeBomb.yRepeat = 9;
    respawningMapPipeBomb.yVelocity = 4;
    respawningMapPipeBomb.flags = 257u;
    placePipeBombOnFloor(respawningMapPipeBomb);
    const std::int32_t respawningMapPipeBombIndex =
        imports.sprites->Create(respawningMapPipeBomb);
    Require(respawningMapPipeBombIndex >= 0,
            "a map-owned HEAVYHBOMB is created for item respawn testing");
    const std::size_t respawnMarkerStart = world.sprites.size();
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *hiddenRespawningPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(respawningMapPipeBombIndex));
    Require(hiddenRespawningPipeBomb && hiddenRespawningPipeBomb->texture == 362 &&
                hiddenRespawningPipeBomb->flags == 0x8000u,
            "collecting a map-owned HEAVYHBOMB hides it without deleting its tile");
    auto respawnMarker = std::find_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(respawnMarkerStart),
        world.sprites.end(),
        [respawningMapPipeBombIndex](const BuildSprite &candidate)
        {
            return candidate.status == 1 && candidate.texture == 3190 &&
                candidate.owner == respawningMapPipeBombIndex;
        });
    Require(respawnMarker != world.sprites.end() &&
                respawnMarker->xRepeat == 24 && respawnMarker->yRepeat == 24 &&
                respawnMarker->clipDistance == 0 && respawnMarker->hitag == 0,
            "collecting a map-owned HEAVYHBOMB creates Atomic's red respawn marker");
    const std::size_t respawnMarkerIndex = static_cast<std::size_t>(
        std::distance(world.sprites.begin(), respawnMarker));

    for (int tic = 0; tic < 383; ++tic)
        advancePipeBombTic();
    const BuildSprite *redRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(redRespawnMarker && redRespawnMarker->texture == 3190 &&
                redRespawnMarker->hitag == 383,
            "the Atomic respawn marker stays red through the first 383 tics");
    advancePipeBombTic();
    const BuildSprite *yellowRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(yellowRespawnMarker && yellowRespawnMarker->texture == 3200 &&
                yellowRespawnMarker->hitag == 384,
            "the Atomic respawn marker turns yellow at half the item timer");
    for (int tic = 0; tic < 192; ++tic)
        advancePipeBombTic();
    yellowRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(yellowRespawnMarker && yellowRespawnMarker->texture == 3200 &&
                yellowRespawnMarker->hitag == 576,
            "the Atomic respawn marker remains yellow through three quarters of the timer");
    advancePipeBombTic();
    const BuildSprite *greenRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(greenRespawnMarker && greenRespawnMarker->texture == 3210 &&
                greenRespawnMarker->hitag == 577,
            "the Atomic respawn marker turns green after three quarters of the timer");
    for (int tic = 0; tic < 190; ++tic)
        advancePipeBombTic();
    hiddenRespawningPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(respawningMapPipeBombIndex));
    greenRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(hiddenRespawningPipeBomb && hiddenRespawningPipeBomb->texture == 362 &&
                hiddenRespawningPipeBomb->flags == 0x8000u &&
                greenRespawnMarker && greenRespawnMarker->texture == 3210 &&
                greenRespawnMarker->hitag == 767,
            "the map bomb and green respawn marker remain active one tic before respawn");
    const std::size_t respawnStarStart = world.sprites.size();
    advancePipeBombTic();
    BuildSprite *reappearedMapPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(respawningMapPipeBombIndex));
    Require(reappearedMapPipeBomb && reappearedMapPipeBomb->texture == 362 &&
                reappearedMapPipeBomb->flags == 257u,
            "a map-owned HEAVYHBOMB returns with Atomic's visible and hittable cstat");
    const auto transporterStar = std::find_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(respawnStarStart),
        world.sprites.end(),
        [respawningMapPipeBombIndex](const BuildSprite &candidate)
        {
            return candidate.texture == 1630 && candidate.status == 5 &&
                candidate.owner == respawningMapPipeBombIndex;
        });
    Require(transporterStar != world.sprites.end() &&
                transporterStar->flags == 130u && transporterStar->shade == -127 &&
                transporterStar->xRepeat == 48 && transporterStar->yRepeat == 64 &&
                transporterStar->xVelocity == 128 &&
                actors.IsActor(static_cast<std::size_t>(
                    std::distance(world.sprites.begin(), transporterStar))),
            "map bomb respawn creates a registered Atomic transporter-star actor");
    reappearedMapPipeBomb->position.x += 900.0;
    advancePipeBombTic();
    const BuildSprite *expiredRespawnMarker = imports.sprites->Get(respawnMarkerIndex);
    Require(expiredRespawnMarker && expiredRespawnMarker->texture == -1 &&
                expiredRespawnMarker->xRepeat == 0 && expiredRespawnMarker->yRepeat == 0,
            "the Atomic respawn marker is removed after the item respawn timer expires");

    BuildSprite thrownWhileRespawning;
    thrownWhileRespawning.position = { bombPickupPlayer.position.x + 96.0,
                                       bombPickupPlayer.position.y,
                                       bombPickupPlayer.position.z };
    thrownWhileRespawning.sector = bombPickupPlayer.sector;
    thrownWhileRespawning.status = 2;
    thrownWhileRespawning.clipDistance = 0;
    thrownWhileRespawning.texture = 362;
    thrownWhileRespawning.shade = -17;
    thrownWhileRespawning.xRepeat = 9;
    thrownWhileRespawning.yRepeat = 9;
    thrownWhileRespawning.yVelocity = 4;
    thrownWhileRespawning.flags = 257u;
    thrownWhileRespawning.owner =
        static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(thrownWhileRespawning);
    const std::int32_t thrownWhileRespawningIndex =
        imports.sprites->Create(thrownWhileRespawning);
    Require(thrownWhileRespawningIndex >= 0,
            "a player-owned pipe bomb is created while item respawn is enabled");
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *removedThrownWhileRespawning = imports.sprites->Get(
        static_cast<std::size_t>(thrownWhileRespawningIndex));
    Require(removedThrownWhileRespawning && removedThrownWhileRespawning->texture == -1,
            "player-thrown HEAVYHBOMB pickups are removed rather than respawned");

    Require(weapons.SetHeavyBombRespawnOptions(false, 768, 1405, -1, -1, -1, -1),
            "item respawn is disabled again after the map-bomb lifecycle test");

    player.SetPaletteFlash(0, 0, 0, 0);
    BuildSprite otherPlayerOwner;
    otherPlayerOwner.position = bombPickupPlayer.position;
    otherPlayerOwner.sector = bombPickupPlayer.sector;
    otherPlayerOwner.status = 10;
    otherPlayerOwner.texture = 1405;
    otherPlayerOwner.xRepeat = 32;
    otherPlayerOwner.yRepeat = 32;
    const std::int32_t otherPlayerOwnerIndex = imports.sprites->Create(otherPlayerOwner);
    Require(otherPlayerOwnerIndex >= 0,
            "a second player sprite is created as a pipe-bomb owner fixture");
    BuildSprite otherPlayerPipeBomb;
    otherPlayerPipeBomb.position = { bombPickupPlayer.position.x + 96.0,
                                     bombPickupPlayer.position.y,
                                     bombPickupPlayer.position.z };
    otherPlayerPipeBomb.sector = bombPickupPlayer.sector;
    otherPlayerPipeBomb.status = 2;
    otherPlayerPipeBomb.clipDistance = 0;
    otherPlayerPipeBomb.texture = 362;
    otherPlayerPipeBomb.shade = -17;
    otherPlayerPipeBomb.xRepeat = 9;
    otherPlayerPipeBomb.yRepeat = 9;
    otherPlayerPipeBomb.yVelocity = 4;
    otherPlayerPipeBomb.flags = 257u;
    otherPlayerPipeBomb.owner = static_cast<std::int16_t>(otherPlayerOwnerIndex);
    placePipeBombOnFloor(otherPlayerPipeBomb);
    const std::int32_t otherPlayerPipeBombIndex =
        imports.sprites->Create(otherPlayerPipeBomb);
    Require(otherPlayerPipeBombIndex >= 0,
            "a pipe bomb owned by another player sprite is created");
    const std::int32_t pipeBombAmmoBeforeOtherPlayerPickup =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *collectedOtherPlayerPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(otherPlayerPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                pipeBombAmmoBeforeOtherPlayerPickup + 1 &&
                player.GetState().GetCurrentWeapon() == Duke3DWeapon::Pistol &&
                player.GetPaletteFlashGreen() == 0 &&
                collectedOtherPlayerPipeBomb && collectedOtherPlayerPipeBomb->texture == -1,
            "a bomb owned by another APLAYER grants ammo without the map-item green flash or a weapon switch");

    const std::int32_t maximumPipeBombAmmo =
        player.GetState().GetMaximumAmmo(Duke3DAmmo::PipeBombs);
    player.GetMutableState().AddAmmo(
        Duke3DAmmo::PipeBombs,
        maximumPipeBombAmmo - player.GetState().GetAmmo(Duke3DAmmo::PipeBombs));
    BuildSprite fullAmmoPipeBomb;
    fullAmmoPipeBomb.position = { bombPickupPlayer.position.x + 96.0,
                                  bombPickupPlayer.position.y,
                                  bombPickupPlayer.position.z };
    fullAmmoPipeBomb.sector = bombPickupPlayer.sector;
    fullAmmoPipeBomb.status = 2;
    fullAmmoPipeBomb.clipDistance = 0;
    fullAmmoPipeBomb.texture = 362;
    fullAmmoPipeBomb.shade = -17;
    fullAmmoPipeBomb.xRepeat = 9;
    fullAmmoPipeBomb.yRepeat = 9;
    fullAmmoPipeBomb.yVelocity = 4;
    fullAmmoPipeBomb.flags = 257u;
    fullAmmoPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(fullAmmoPipeBomb);
    const std::int32_t fullAmmoPipeBombIndex = imports.sprites->Create(fullAmmoPipeBomb);
    Require(fullAmmoPipeBombIndex >= 0, "full-ammo HEAVYHBOMB fixture is created");

    BuildSprite secondFullAmmoPipeBomb = fullAmmoPipeBomb;
    secondFullAmmoPipeBomb.position.x += 32.0;
    const std::int32_t secondFullAmmoPipeBombIndex =
        imports.sprites->Create(secondFullAmmoPipeBomb);
    Require(secondFullAmmoPipeBombIndex > fullAmmoPipeBombIndex,
            "a second full-ammo HEAVYHBOMB fixture follows the first in sprite order");

    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *fullAmmoPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(fullAmmoPipeBombIndex));
    const BuildSprite *secondFullAmmoPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(secondFullAmmoPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == maximumPipeBombAmmo &&
                fullAmmoPipeBombSprite && fullAmmoPipeBombSprite->texture == 362 &&
                secondFullAmmoPipeBombSprite && secondFullAmmoPipeBombSprite->texture == 362,
            "tossed HEAVYHBOMB pickups remain in the world when pipe-bomb ammo is full");
    Require(player.GetMutableState().SpendAmmo(Duke3DAmmo::PipeBombs, 1),
            "one pipe bomb can be spent before retrying the waiting pickups");
    advancePipeBombTic();
    const BuildSprite *collectedAfterAmmoSpace = imports.sprites->Get(
        static_cast<std::size_t>(fullAmmoPipeBombIndex));
    secondFullAmmoPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(secondFullAmmoPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == maximumPipeBombAmmo &&
                collectedAfterAmmoSpace && collectedAfterAmmoSpace->texture == -1 &&
                secondFullAmmoPipeBombSprite && secondFullAmmoPipeBombSprite->texture == 362,
            "simultaneous pipe-bomb pickups resolve in sprite order when only one ammo slot is free");
    Require(player.GetMutableState().SpendAmmo(Duke3DAmmo::PipeBombs, 1),
            "a second pipe bomb can be spent before retrying the remaining pickup");
    advancePipeBombTic();
    secondFullAmmoPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(secondFullAmmoPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == maximumPipeBombAmmo &&
                secondFullAmmoPipeBombSprite && secondFullAmmoPipeBombSprite->texture == -1,
            "the remaining tossed HEAVYHBOMB is collected after another ammo slot opens");

    Duke3DPickupSystem conOwnedPickups;
    Require(conOwnedPickups.Initialize(imports),
            "CON-owned pickup system initializes");
    conOwnedPickups.SetConWeaponPickupTiles({ 21 });
    BuildSprite conWeaponPickup;
    conWeaponPickup.position = { bombPickupPlayer.position.x + 64.0,
                                 bombPickupPlayer.position.y,
                                 bombPickupPlayer.position.z };
    conWeaponPickup.sector = bombPickupPlayer.sector;
    conWeaponPickup.status = 1;
    conWeaponPickup.texture = 21;
    conWeaponPickup.xRepeat = 32;
    conWeaponPickup.yRepeat = 32;
    const std::int32_t conWeaponPickupIndex = imports.sprites->Create(conWeaponPickup);
    Require(conWeaponPickupIndex >= 0, "CON-owned weapon pickup fixture is created");
    std::size_t conOwnedCollections = 0;
    for (int tic = 0; tic < 8; ++tic)
        conOwnedCollections += conOwnedPickups.FixedUpdate(player, 1.0 / 26.0);
    const BuildSprite *conWeaponPickupSprite = imports.sprites->Get(
        static_cast<std::size_t>(conWeaponPickupIndex));
    Require(conOwnedCollections == 0 && conWeaponPickupSprite &&
                conWeaponPickupSprite->texture == 21,
            "CON-owned weapon sprites are not consumed by the generic pickup system");

    Require(conOwnedPickups.RegisterDefinition({
                21, Duke3DPickupKind::Ammo, 5,
                static_cast<std::int32_t>(Duke3DAmmo::Rockets) }),
            "an explicit pickup rule can override a built-in CON weapon tile");
    const std::int32_t overriddenWeaponRocketsBefore =
        player.GetState().GetAmmo(Duke3DAmmo::Rockets);
    std::size_t overriddenWeaponCollections = 0;
    for (int tic = 0; tic < 6; ++tic)
        overriddenWeaponCollections += conOwnedPickups.FixedUpdate(player, 1.0 / 26.0);
    conWeaponPickupSprite = imports.sprites->Get(
        static_cast<std::size_t>(conWeaponPickupIndex));
    Require(overriddenWeaponCollections == 1 && conWeaponPickupSprite &&
                conWeaponPickupSprite->texture == -1 &&
                player.GetState().GetAmmo(Duke3DAmmo::Rockets) ==
                    overriddenWeaponRocketsBefore + 5,
            "an explicit pickup rule restores generic handling for its CON weapon tile");

    Require(conOwnedPickups.RegisterWeaponPickup(650, Duke3DWeapon::RPG, 5),
            "a custom weapon pickup can be registered beside the original CON tiles");
    BuildSprite customWeaponPickup;
    customWeaponPickup.position = { bombPickupPlayer.position.x + 64.0,
                                    bombPickupPlayer.position.y,
                                    bombPickupPlayer.position.z };
    customWeaponPickup.sector = bombPickupPlayer.sector;
    customWeaponPickup.status = 1;
    customWeaponPickup.texture = 650;
    customWeaponPickup.xRepeat = 32;
    customWeaponPickup.yRepeat = 32;
    const std::int32_t customWeaponPickupIndex =
        imports.sprites->Create(customWeaponPickup);
    Require(customWeaponPickupIndex >= 0,
            "custom weapon pickup sprite is created");
    const std::int32_t customWeaponRocketsBefore =
        player.GetState().GetAmmo(Duke3DAmmo::Rockets);
    std::size_t customWeaponCollections = 0;
    for (int tic = 0; tic < 6; ++tic)
        customWeaponCollections += conOwnedPickups.FixedUpdate(player, 1.0 / 26.0);
    const BuildSprite *customWeaponPickupSprite = imports.sprites->Get(
        static_cast<std::size_t>(customWeaponPickupIndex));
    Require(customWeaponCollections == 1 && customWeaponPickupSprite &&
                customWeaponPickupSprite->texture == -1 &&
                player.GetState().GetAmmo(Duke3DAmmo::Rockets) ==
                    customWeaponRocketsBefore + 5,
            "custom weapon pickups still use the generic pickup system");
    conOwnedPickups.Shutdown();

    Require(player.GetMutableState().SpendAmmo(Duke3DAmmo::PipeBombs, 1),
            "one pipe bomb is spent before checking pickups after player death");
    BuildSprite deadPlayerPipeBomb;
    deadPlayerPipeBomb.position = { bombPickupPlayer.position.x + 96.0,
                                    bombPickupPlayer.position.y,
                                    bombPickupPlayer.position.z };
    deadPlayerPipeBomb.sector = bombPickupPlayer.sector;
    deadPlayerPipeBomb.status = 2;
    deadPlayerPipeBomb.clipDistance = 0;
    deadPlayerPipeBomb.texture = 362;
    deadPlayerPipeBomb.shade = -17;
    deadPlayerPipeBomb.xRepeat = 9;
    deadPlayerPipeBomb.yRepeat = 9;
    deadPlayerPipeBomb.yVelocity = 4;
    deadPlayerPipeBomb.flags = 257u;
    deadPlayerPipeBomb.owner = static_cast<std::int16_t>(player.GetPlayerSpriteIndex());
    placePipeBombOnFloor(deadPlayerPipeBomb);
    const std::int32_t deadPlayerPipeBombIndex =
        imports.sprites->Create(deadPlayerPipeBomb);
    Require(deadPlayerPipeBombIndex >= 0,
            "HEAVYHBOMB is created before the player death pickup check");
    const std::int32_t pipeBombAmmoBeforeDeath = player.GetState().GetAmmo(
        Duke3DAmmo::PipeBombs);
    player.Damage(100, Duke3DDamageType::Generic);
    Require(player.GetState().GetHealth() <= 0,
            "the pipe-bomb pickup regression player is dead");
    for (int tic = 0; tic < 9; ++tic)
        advancePipeBombTic();
    const BuildSprite *deadPlayerPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(deadPlayerPipeBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == pipeBombAmmoBeforeDeath &&
                deadPlayerPipeBombSprite && deadPlayerPipeBombSprite->texture == 362,
            "a HEAVYHBOMB remains in the world and grants no ammo after the player dies");

    const std::int32_t deadPlayerPickup = createDefaultPickup(1, 0, 64.0);
    Require(deadPlayerPickup >= 0, "dead-player pickup fixture is created");
    player.Damage(100, Duke3DDamageType::Generic);
    const BuildSprite *pickupAfterDeath = imports.sprites->Get(
        static_cast<std::size_t>(deadPlayerPickup));
    Require(advancePickupTics() == 0 && pickupAfterDeath && pickupAfterDeath->texture == 1,
            "Atomic pickup actors ignore Duke after the player dies");

    weapons.Shutdown();
    pickups.Shutdown();
    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestActorStateMachine()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for actor state test");

    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite rangedEnemy;
    rangedEnemy.position = { 800.0, 0.0, 8192.0 };
    rangedEnemy.sector = 0;
    rangedEnemy.status = 1;
    rangedEnemy.texture = 10;
    rangedEnemy.flags = 1;
    const std::int32_t rangedIndex = imports.sprites->Create(rangedEnemy);
    Require(rangedIndex >= 0, "ranged actor sprite is created");

    BuildSprite distantEnemy;
    distantEnemy.position = { 2400.0, 0.0, 8192.0 };
    distantEnemy.sector = 0;
    distantEnemy.status = 1;
    distantEnemy.texture = 11;
    distantEnemy.flags = 1;
    const std::int32_t distantIndex = imports.sprites->Create(distantEnemy);
    Require(distantIndex >= 0, "distant actor sprite is created");

    BuildSprite patrolEnemy;
    patrolEnemy.position = { 1600.0, 600.0, 8192.0 };
    patrolEnemy.sector = 0;
    patrolEnemy.status = 1;
    patrolEnemy.texture = 12;
    patrolEnemy.flags = 1;
    const std::int32_t patrolIndex = imports.sprites->Create(patrolEnemy);
    Require(patrolIndex >= 0, "patrol actor sprite is created");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for actor state test");

    Duke3DActorSystem actors;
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
    Require(actors.RegisterDefinition(patrol), "patrol actor definition is accepted");
    Require(actors.BuildActorsFromMap() == 3, "all configured map actors are registered");

    const double patrolStartX = imports.sprites->Get(static_cast<std::size_t>(patrolIndex))->position.x;
    actors.FixedUpdate(0.1, player);
    Require(imports.sprites->Get(static_cast<std::size_t>(patrolIndex))->position.x > patrolStartX,
            "patrol actor walks toward its configured patrol point when the player is not detected");
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Alert,
            "actor notices the player before attacking");
    Require(actors.GetState(static_cast<std::size_t>(distantIndex)) == Duke3DActorState::Dormant,
            "actor stays dormant outside its detection range");
    actors.FixedUpdate(0.1, player);
    actors.FixedUpdate(0.1, player);
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Attack,
            "ranged actor enters its attack state");
    Require(player.GetState().GetHealth() == 94,
            "ranged actor damages the player when it has a clear path");

    Require(actors.ApplyDamage(static_cast<std::size_t>(rangedIndex), 2),
            "living actor accepts damage");
    Require(actors.GetState(static_cast<std::size_t>(rangedIndex)) == Duke3DActorState::Pain,
            "damage puts the actor into its pain state");
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Frozen, 1.0),
            "freeze effect can be applied to an actor");
    actors.FixedUpdate(0.5, player);
    Require(actors.GetEffect(static_cast<std::size_t>(rangedIndex)) == Duke3DActorEffect::Frozen,
            "freeze effect remains active for its configured time");
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Shrunk, 3.0),
            "shrink effect can replace another effect");
    Require(actors.GetEffect(static_cast<std::size_t>(rangedIndex)) == Duke3DActorEffect::Shrunk,
            "shrink effect is stored");
    Require(actors.ApplyEffect(static_cast<std::size_t>(rangedIndex),
                Duke3DActorEffect::Expanded, 3.0),
            "expand effect can be applied");
    const std::int32_t healthBeforeExpandedHit =
        actors.GetHealth(static_cast<std::size_t>(rangedIndex));
    Require(actors.ApplyDamage(static_cast<std::size_t>(rangedIndex), 2),
            "expanded actor accepts damage");
    Require(actors.GetHealth(static_cast<std::size_t>(rangedIndex)) ==
                healthBeforeExpandedHit - 3,
            "expanded actor takes increased damage");

    const BuildVector3 patrolInitialPosition{ 1600.0, 600.0, 8192.0 };
    const auto simulatePatrol = [&](double frameStep, int frameCount)
    {
        actors.ResetTransientState();
        BuildSprite *patrolSprite = imports.sprites->Get(
            static_cast<std::size_t>(patrolIndex));
        Require(patrolSprite != nullptr,
                "patrol sprite remains available for the actor clock test");
        patrolSprite->position = patrolInitialPosition;
        for (int frame = 0; frame < frameCount; ++frame)
            actors.FixedUpdate(frameStep, player);
        return patrolSprite->position;
    };
    const BuildVector3 atThirtyUpdates = simulatePatrol(1.0 / 30.0, 30);
    const BuildVector3 atSixtyUpdates = simulatePatrol(1.0 / 60.0, 60);
    Require(std::abs(atThirtyUpdates.x - atSixtyUpdates.x) < 0.001 &&
                std::abs(atThirtyUpdates.y - atSixtyUpdates.y) < 0.001,
            "native actor movement advances on the same 26 Hz clock at 30 and 60 updates per second");

    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestBossDifficultyThreshold()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for boss difficulty test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite boss;
    boss.position = { 500.0, 0.0, 8192.0 };
    boss.sector = 0;
    boss.status = 1;
    boss.texture = 10;
    boss.flags = 1;
    boss.xRepeat = 16;
    boss.yRepeat = 32;
    boss.clipDistance = 32;
    const std::int32_t bossIndex = imports.sprites->Create(boss);
    Require(bossIndex >= 0, "boss sprite is created");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for boss difficulty test");
    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for boss difficulty test");

    Duke3DActorDefinition definition;
    definition.tile = 10;
    definition.health = 100;
    definition.moveSpeed = 0.0;
    definition.contactDamage = 0;
    definition.attackRange = 1024.0;
    definition.collisionRadius = 64.0;
    definition.detectionRange = 2048.0;
    definition.attackInterval = 1.0;
    definition.painDuration = 0.0;
    definition.attackType = Duke3DActorAttackType::Ranged;
    definition.projectileSpeed = 1.0;
    definition.projectileDamage = 10;
    definition.role = Duke3DActorRole::Boss;
    Require(actors.RegisterDefinition(definition), "boss definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "boss is registered");

    actors.SetDifficulty(0);
    Require(actors.GetHealth(static_cast<std::size_t>(bossIndex)) == 75,
            "easy difficulty applies its reduced maximum boss health");
    Require(actors.ApplyDamage(static_cast<std::size_t>(bossIndex), 35) &&
                actors.GetHealth(static_cast<std::size_t>(bossIndex)) == 40,
            "boss can be damaged to just above half of its adjusted maximum health");

    for (int tic = 0; tic < 20; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    Require(actors.GetActiveProjectileCount() == 1,
            "boss launches its first projectile after detecting the player");

    for (int tic = 0; tic < 18; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    Require(actors.GetActiveProjectileCount() == 1,
            "boss above half of difficulty-adjusted health keeps its normal attack interval");

    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestBuiltInActorTileMappings()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for built-in actor test");

    BuildWorld &world = engine.GetWorld();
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
    Require(shark >= 0 && recon >= 0 && tank >= 0 && turret >= 0,
            "built-in enemy test sprites are created");

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes with its built-in tile rules");
    Require(actors.IsActor(static_cast<std::size_t>(shark)),
            "Duke3D shark tile is recognized as an actor");
    Require(actors.IsActor(static_cast<std::size_t>(recon)),
            "Duke3D recon tile is recognized as an actor");
    Require(actors.IsActor(static_cast<std::size_t>(tank)),
            "Duke3D tank tile is recognized as an actor");
    Require(actors.IsActor(static_cast<std::size_t>(turret)),
            "Duke3D rotating gun tile is recognized as an actor");
    Require(actors.GetLivingActorCount() == 4,
            "all built-in enemy sprites enter the actor system");

    BuildSprite fallingActor;
    fallingActor.position = { 2500.0, 0.0, 4096.0 };
    fallingActor.sector = 0;
    fallingActor.status = 1;
    fallingActor.texture = 99;
    fallingActor.xRepeat = 16;
    fallingActor.yRepeat = 32;
    const std::int32_t fallingActorIndex = imports.sprites->Create(fallingActor);
    Require(fallingActorIndex >= 0, "airborne actor test sprite is created");

    Duke3DActorDefinition passive;
    passive.tile = 99;
    passive.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(passive), "passive falling actor definition is accepted");
    Require(actors.TrackActorSprite(static_cast<std::size_t>(fallingActorIndex)),
            "airborne actor is registered");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for actor gravity test");
    actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *fallingAfterFirstTic = imports.sprites->Get(
        static_cast<std::size_t>(fallingActorIndex));
    Require(fallingAfterFirstTic && fallingAfterFirstTic->position.z > 4096.0 &&
                fallingAfterFirstTic->zVelocity == 176,
            "actors gain vertical speed and fall on the original 26 Hz actor clock");

    for (int tic = 0; tic < 100; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *landedActor = imports.sprites->Get(
        static_cast<std::size_t>(fallingActorIndex));
    Require(landedActor && std::abs(landedActor->position.z - (8192.0 - 1.0 * 256.0)) < 1.0 &&
                landedActor->zVelocity == 0,
            "falling actors stop one Atomic FOURSLEIGHT above the floor and clear their vertical speed");

    player.Shutdown();
    actors.Shutdown();

    Duke3DActorSystem noMonsters;
    noMonsters.SetMonstersOff(true);
    Require(noMonsters.Initialize(imports),
            "actor system initializes with monsters disabled");
    Require(!noMonsters.IsActor(static_cast<std::size_t>(shark)) &&
                !noMonsters.IsActor(static_cast<std::size_t>(recon)) &&
                !noMonsters.IsActor(static_cast<std::size_t>(tank)) &&
                !noMonsters.IsActor(static_cast<std::size_t>(turret)),
            "monsters_off removes bad-guy map actors before they enter the actor list");
    Require((imports.sprites->Get(static_cast<std::size_t>(shark))->flags & 0x8000u) != 0 &&
                (imports.sprites->Get(static_cast<std::size_t>(recon))->flags & 0x8000u) != 0,
            "monsters_off hides the original map sprites without changing their indexes");
    noMonsters.Shutdown();
    engine.Shutdown();
}

static void TestRewardScatterCollision()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless reward scatter test disables rendering");
    Require(engine.Initialize(), "engine initializes for reward scatter test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite source;
    source.position = { 3600.0, 0.0, 4096.0 };
    source.sector = 0;
    source.status = 1;
    source.texture = 90;
    source.xRepeat = 16;
    source.yRepeat = 32;
    const std::int32_t sourceIndex = imports.sprites->Create(source);
    Require(sourceIndex >= 0, "reward scatter source sprite is created");

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for reward scatter test");
    const std::size_t firstEffect = world.sprites.size();
    const std::size_t created = actors.SpawnScatter(
        static_cast<std::size_t>(sourceIndex), 330, 48);
    Require(created == 48, "all requested money sprites are created");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for reward scatter test");
    for (int tic = 0; tic < 260; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);

    std::size_t visibleRewards = 0;
    for (std::size_t index = firstEffect; index < world.sprites.size(); ++index)
    {
        const BuildSprite *reward = imports.sprites->Get(index);
        if (!reward || reward->texture != 330 || reward->xRepeat == 0 ||
            reward->yRepeat == 0)
            continue;

        ++visibleRewards;
        Require(reward->sector == 0 &&
                    std::abs(reward->position.x) <= 4096.0 &&
                    std::abs(reward->position.y) <= 4096.0,
                "reward movement clips at the room walls instead of leaving its sector");
    }
    Require(visibleRewards == created,
            "reward sprites remain in the world after colliding with the room boundary");

    player.Shutdown();
    actors.Shutdown();
    engine.Shutdown();
}

static void TestWeaponAndInventoryFramework()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for weapon framework test");

    BuildWorld &world = engine.GetWorld();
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
    Require(targetIndex >= 0, "weapon test target is created");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for weapon framework test");

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for weapon framework test");
    Duke3DActorDefinition targetDefinition;
    targetDefinition.tile = 0;
    targetDefinition.health = 500;
    targetDefinition.moveSpeed = 0.0;
    targetDefinition.contactDamage = 0;
    targetDefinition.attackRange = 96.0;
    targetDefinition.collisionRadius = 64.0;
    targetDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(targetDefinition), "weapon test target definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "weapon test target is registered");

    Duke3DWeaponSystem weapons;
    Require(weapons.Initialize(imports, player, actors), "weapon system initializes for framework test");
    weapons.SetHeavyBombPickupTile(362);
    Require(weapons.SetHeavyBombDetonationOptions(128, 140, 360, 2219, 2570, 2390),
            "native pipe bombs use the Atomic blast, strength and Hand Remote definitions");
    Duke3DActorDefinition explosionDefinition;
    explosionDefinition.tile = 360;
    explosionDefinition.health = 1;
    explosionDefinition.scriptControlled = true;
    Require(actors.RegisterDefinition(explosionDefinition),
            "the test registers the Atomic EXPLOSION2 CON actor");
    Require(weapons.GetState() == Duke3DWeaponState::Ready,
            "weapon starts in the ready state");

    auto fire = [&](BuildKey key)
    {
        weapons.ResetTransientState();
        BuildInputEvent select;
        select.type = BuildInputEventType::KeyDown;
        select.key = key;
        weapons.HandleInput(select);
        if (weapons.GetState() == Duke3DWeaponState::Switching)
        {
            weapons.FixedUpdate(0.1);
            weapons.FixedUpdate(0.1);
        }

        BuildInputEvent press;
        press.type = BuildInputEventType::MouseButtonDown;
        press.mouseButton = 1;
        weapons.HandleInput(press);

        if (key == BuildKey::Digit6)
        {
            constexpr double WeaponTic = 1.0 / 26.0;
            const std::size_t spritesBeforeThrow = world.sprites.size();
            const std::int32_t ammoBeforeThrow =
                player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
            for (int tic = 0; tic < 5; ++tic)
                weapons.FixedUpdate(WeaponTic);
            weapons.FixedUpdate(2.0 * WeaponTic);
            Require(world.sprites.size() == spritesBeforeThrow &&
                        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) == ammoBeforeThrow,
                    "the Hand Bomb waits at animation frame six while fire remains held");

            BuildInputEvent release;
            release.type = BuildInputEventType::MouseButtonUp;
            release.mouseButton = 1;
            weapons.HandleInput(release);
            for (int tic = 0; tic < 6; ++tic)
                weapons.FixedUpdate(WeaponTic);

            const auto thrown = std::find_if(
                world.sprites.begin() + static_cast<std::ptrdiff_t>(spritesBeforeThrow),
                world.sprites.end(), [](const BuildSprite &candidate)
                {
                    return candidate.texture == 362 && candidate.status == 2;
                });
            Require(thrown != world.sprites.end() &&
                        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                            ammoBeforeThrow - 1 &&
                        thrown->xVelocity == 100 &&
                        thrown->zVelocity == -170 &&
                        thrown->angle == ((world.camera.angle + 1024) & 2047) &&
                        std::abs(thrown->position.z - world.camera.position.z) < 0.01,
                    "a blocking sprite within 512 units reverses and slows the Atomic hand-bomb throw");

            for (int tic = 0; tic < 8; ++tic)
                weapons.FixedUpdate(WeaponTic);
        } else
        {
            weapons.FixedUpdate(0.01);
            BuildInputEvent release;
            release.type = BuildInputEventType::MouseButtonUp;
            release.mouseButton = 1;
            weapons.HandleInput(release);
        }
    };

    for (std::uint8_t index = 0; index < static_cast<std::uint8_t>(Duke3DWeapon::Count); ++index)
        Require(Duke3DWeaponSystem::IsWeaponSupported(static_cast<Duke3DWeapon>(index)),
                "all declared weapons have a working profile");

    Duke3DPlayerState &state = player.GetMutableState();
    state.UnlockWeapon(Duke3DWeapon::Shrinker);
    state.AddAmmo(Duke3DAmmo::ShrinkerCells, 1);
    fire(BuildKey::Digit7);
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Shrunk,
            "shrinker applies its actor effect");

    state.UnlockWeapon(Duke3DWeapon::FreezeRay);
    state.AddAmmo(Duke3DAmmo::FreezerCells, 1);
    fire(BuildKey::Digit0);
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Frozen,
            "freeze ray applies its actor effect");

    state.UnlockWeapon(Duke3DWeapon::Expander);
    state.AddAmmo(Duke3DAmmo::ExpanderCells, 1);
    const std::int32_t beforeExpander = actors.GetHealth(static_cast<std::size_t>(targetIndex));
    fire(BuildKey::Minus);
    Require(actors.GetEffect(static_cast<std::size_t>(targetIndex)) == Duke3DActorEffect::Expanded,
            "expander applies its actor effect");
    Require(actors.GetHealth(static_cast<std::size_t>(targetIndex)) == beforeExpander - 12,
            "expander damage is increased by the target effect");

    state.UnlockWeapon(Duke3DWeapon::RPG);
    state.AddAmmo(Duke3DAmmo::Rockets, 1);
    fire(BuildKey::Digit5);
    Require(weapons.GetActiveProjectileCount() == 1,
            "RPG creates one moving projectile");

    state.UnlockWeapon(Duke3DWeapon::PipeBomb);
    state.AddAmmo(Duke3DAmmo::PipeBombs, 1);
    const BuildSprite *pipeBombThrowPlayer = imports.sprites->Get(
        static_cast<std::size_t>(player.GetPlayerSpriteIndex()));
    Require(pipeBombThrowPlayer != nullptr,
            "pipe-bomb obstruction regression has a player sprite");
    const double pipeBombThrowAngle = static_cast<double>(world.camera.angle & 2047) *
        (6.28318530717958647692 / 2048.0);
    BuildSprite shortRangeSpriteBlocker;
    shortRangeSpriteBlocker.position = {
        pipeBombThrowPlayer->position.x + std::cos(pipeBombThrowAngle) * 256.0,
        pipeBombThrowPlayer->position.y + std::sin(pipeBombThrowAngle) * 256.0,
        pipeBombThrowPlayer->position.z
    };
    shortRangeSpriteBlocker.sector = pipeBombThrowPlayer->sector;
    shortRangeSpriteBlocker.status = 1;
    shortRangeSpriteBlocker.texture = 0;
    shortRangeSpriteBlocker.flags = 1u;
    shortRangeSpriteBlocker.xRepeat = 32;
    shortRangeSpriteBlocker.yRepeat = 32;
    shortRangeSpriteBlocker.clipDistance = 32;
    const std::int32_t shortRangeSpriteBlockerIndex =
        imports.sprites->Create(shortRangeSpriteBlocker);
    Require(shortRangeSpriteBlockerIndex >= 0,
            "a sprite is placed in front of the pipe-bomb throw origin");
    const std::size_t spritesBeforePipeBomb = world.sprites.size();
    fire(BuildKey::Digit6);
    Require(imports.sprites->Destroy(
                static_cast<std::size_t>(shortRangeSpriteBlockerIndex)),
            "the short-range sprite obstruction is removed after the throw regression");
    std::int32_t thrownPipeBombIndex = -1;
    for (std::size_t index = spritesBeforePipeBomb; index < world.sprites.size(); ++index)
    {
        const BuildSprite &candidate = world.sprites[index];
        if (candidate.texture == 362 && candidate.status == 2 &&
            candidate.owner == player.GetPlayerSpriteIndex())
        {
            thrownPipeBombIndex = static_cast<std::int32_t>(index);
            break;
        }
    }
    Require(thrownPipeBombIndex >= 0 && weapons.GetActiveProjectileCount() == 0 &&
                weapons.GetHudTile() == 2570,
            "pipe bomb creates a native HEAVYHBOMB and switches to the Hand Remote");

    const BuildSprite *movingThrownPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(thrownPipeBombIndex));
    Require(movingThrownPipeBomb && movingThrownPipeBomb->xVelocity > 0,
            "the thrown HEAVYHBOMB retains its launch momentum before remote detonation");
    const std::int16_t thrownPipeBombVelocity = movingThrownPipeBomb->xVelocity;

    weapons.FixedUpdate(0.7);
    BuildInputEvent remotePress;
    remotePress.type = BuildInputEventType::MouseButtonDown;
    remotePress.mouseButton = 1;
    weapons.HandleInput(remotePress);
    weapons.FixedUpdate(1.0 / 26.0);
    Require(weapons.GetPendingHeavyBombDetonationCount() == 0,
            "the Hand Remote does not trigger on its first animation frame");
    weapons.FixedUpdate(1.0 / 26.0);
    BuildInputEvent remoteRelease;
    remoteRelease.type = BuildInputEventType::MouseButtonUp;
    remoteRelease.mouseButton = 1;
    weapons.HandleInput(remoteRelease);
    const BuildSprite *remoteTriggeredPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(thrownPipeBombIndex));
    Require(weapons.GetPendingHeavyBombDetonationCount() == 1 &&
                weapons.GetHudTile() == 2570 &&
                remoteTriggeredPipeBomb &&
                remoteTriggeredPipeBomb->xVelocity == thrownPipeBombVelocity,
            "the Hand Remote triggers at its second animation frame without stopping bomb movement");
    for (int tic = 0; tic < 8; ++tic)
        weapons.FixedUpdate(1.0 / 26.0);
    Require(player.GetState().GetCurrentWeapon() == Duke3DWeapon::Pistol &&
                weapons.GetHudTile() != 2570,
            "the Hand Remote returns to an available weapon on its tenth animation frame");

    BuildSprite *bombForVerticalBlast = imports.sprites->Get(
        static_cast<std::size_t>(thrownPipeBombIndex));
    BuildSprite *verticalBlastTarget = imports.sprites->Get(
        static_cast<std::size_t>(targetIndex));
    Require(bombForVerticalBlast && verticalBlastTarget,
            "the vertical blast-distance regression has both sprites available");
    const std::int32_t targetHealthBeforeVerticalBlast = actors.GetHealth(
        static_cast<std::size_t>(targetIndex));
    const std::int32_t originalBlastTestCeiling = world.sectors[0].ceilingZ;
    const std::int32_t originalBlastTestFloor = world.sectors[0].floorZ;
    // Keep the bomb stationary horizontally and start it just above the floor.
    // Its small gravity step must still leave the target in the middle damage tier.
    bombForVerticalBlast->xVelocity = 0;
    bombForVerticalBlast->yVelocity = 3;
    bombForVerticalBlast->zVelocity = 0;
    bombForVerticalBlast->position.z = originalBlastTestFloor - 256.0;
    world.sectors[0].ceilingZ = static_cast<std::int32_t>(
        bombForVerticalBlast->position.z - 4096.0);
    world.sectors[0].floorZ = static_cast<std::int32_t>(
        bombForVerticalBlast->position.z + 4096.0);
    verticalBlastTarget->position = {
        bombForVerticalBlast->position.x + 16.0,
        bombForVerticalBlast->position.y,
        bombForVerticalBlast->position.z + 1024.0
    };
    const std::int32_t targetDistanceFromBomb =
        static_cast<std::int32_t>(
            verticalBlastTarget->position.z - bombForVerticalBlast->position.z) >> 4;
    Require(targetDistanceFromBomb == 64,
            "the vertical blast fixture is halfway through the 128-unit Atomic radius");
    const BuildVector3 blastTargetFixturePosition = verticalBlastTarget->position;
    const std::int16_t blastTargetFixtureSector = verticalBlastTarget->sector;

    Duke3DActorDefinition bossBlastDefinition;
    bossBlastDefinition.tile = 1014;
    bossBlastDefinition.health = 500;
    bossBlastDefinition.badGuy = true;
    bossBlastDefinition.attackType = Duke3DActorAttackType::Passive;
    bossBlastDefinition.role = Duke3DActorRole::Boss;
    Require(actors.RegisterDefinition(bossBlastDefinition),
            "a passive boss is registered for Atomic blast knockback immunity testing");
    BuildSprite bossBlastSprite;
    bossBlastSprite.position = {
        bombForVerticalBlast->position.x - 32.0,
        blastTargetFixturePosition.y,
        blastTargetFixturePosition.z
    };
    bossBlastSprite.sector = blastTargetFixtureSector;
    bossBlastSprite.status = 1;
    bossBlastSprite.texture = 1014;
    bossBlastSprite.flags = 257u;
    bossBlastSprite.xRepeat = 16;
    bossBlastSprite.yRepeat = 32;
    bossBlastSprite.extra = 500;
    const std::int32_t bossBlastTargetIndex = imports.sprites->Create(bossBlastSprite);
    Require(bossBlastTargetIndex >= 0 &&
                actors.TrackActorSprite(
                    static_cast<std::size_t>(bossBlastTargetIndex), true),
            "the boss blast target is registered as a live actor");
    const std::int32_t bossHealthBeforeBlast = actors.GetHealth(
        static_cast<std::size_t>(bossBlastTargetIndex));
    const BuildVector3 bossPositionBeforeBlast = imports.sprites->Get(
        static_cast<std::size_t>(bossBlastTargetIndex))->position;

    weapons.SetHeavyBombBlastTargetTiles({
        -1, -1, -1, -1, 1012, -1, -1, -1, -1
    });

    Duke3DActorDefinition flammableActorDefinition;
    flammableActorDefinition.tile = 1012;
    flammableActorDefinition.health = 400;
    flammableActorDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(flammableActorDefinition),
            "a configured flammable actor definition is registered");
    BuildSprite flammableStatusOne;
    flammableStatusOne.position = blastTargetFixturePosition;
    flammableStatusOne.sector = blastTargetFixtureSector;
    flammableStatusOne.status = 1;
    flammableStatusOne.texture = 1012;
    flammableStatusOne.flags = 0;
    flammableStatusOne.xRepeat = 16;
    flammableStatusOne.yRepeat = 32;
    const std::int32_t flammableStatusOneIndex =
        imports.sprites->Create(flammableStatusOne);
    Require(flammableStatusOneIndex >= 0 &&
                actors.TrackActorSprite(
                    static_cast<std::size_t>(flammableStatusOneIndex), true),
            "a status-one flammable sprite is registered without blocking cstat");
    BuildSprite *flammableStatusOneSprite = imports.sprites->Get(
        static_cast<std::size_t>(flammableStatusOneIndex));
    Require(flammableStatusOneSprite != nullptr,
            "the flammable status-one sprite remains available");
    flammableStatusOneSprite->extra = -1;

    Duke3DActorDefinition unarmedActorDefinition;
    unarmedActorDefinition.tile = 1010;
    unarmedActorDefinition.health = 400;
    unarmedActorDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(unarmedActorDefinition),
            "a passive actor definition is registered for radius eligibility testing");
    BuildSprite unarmedStatusOne;
    unarmedStatusOne.position = blastTargetFixturePosition;
    unarmedStatusOne.sector = blastTargetFixtureSector;
    unarmedStatusOne.status = 1;
    unarmedStatusOne.texture = 1010;
    unarmedStatusOne.flags = 0;
    unarmedStatusOne.xRepeat = 16;
    unarmedStatusOne.yRepeat = 32;
    const std::int32_t unarmedStatusOneIndex =
        imports.sprites->Create(unarmedStatusOne);
    Require(unarmedStatusOneIndex >= 0 &&
                actors.TrackActorSprite(
                    static_cast<std::size_t>(unarmedStatusOneIndex), true),
            "a status-one actor without a blocking cstat is registered");

    Duke3DActorDefinition missingExtraDefinition;
    missingExtraDefinition.tile = 1013;
    missingExtraDefinition.health = 400;
    missingExtraDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(missingExtraDefinition),
            "an actor definition is registered for missing extra eligibility testing");
    BuildSprite missingExtraStatusOne;
    missingExtraStatusOne.position = blastTargetFixturePosition;
    missingExtraStatusOne.sector = blastTargetFixtureSector;
    missingExtraStatusOne.status = 1;
    missingExtraStatusOne.texture = 1013;
    missingExtraStatusOne.flags = 257u;
    missingExtraStatusOne.xRepeat = 16;
    missingExtraStatusOne.yRepeat = 32;
    const std::int32_t missingExtraStatusOneIndex =
        imports.sprites->Create(missingExtraStatusOne);
    Require(missingExtraStatusOneIndex >= 0 &&
                actors.TrackActorSprite(
                    static_cast<std::size_t>(missingExtraStatusOneIndex), true),
            "a status-one blocking actor is registered");
    BuildSprite *missingExtraSprite = imports.sprites->Get(
        static_cast<std::size_t>(missingExtraStatusOneIndex));
    Require(missingExtraSprite != nullptr,
            "the status-one blocking actor remains available");
    missingExtraSprite->extra = -1;

    Duke3DActorDefinition unsupportedStatusDefinition;
    unsupportedStatusDefinition.tile = 1011;
    unsupportedStatusDefinition.health = 400;
    unsupportedStatusDefinition.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(unsupportedStatusDefinition),
            "an actor definition is registered for an unsupported stat list");
    BuildSprite unsupportedStatus;
    unsupportedStatus.position = blastTargetFixturePosition;
    unsupportedStatus.sector = blastTargetFixtureSector;
    unsupportedStatus.status = 3;
    unsupportedStatus.texture = 1011;
    unsupportedStatus.flags = 257u;
    unsupportedStatus.xRepeat = 16;
    unsupportedStatus.yRepeat = 32;
    const std::int32_t unsupportedStatusIndex =
        imports.sprites->Create(unsupportedStatus);
    Require(unsupportedStatusIndex >= 0 &&
                actors.TrackActorSprite(
                    static_cast<std::size_t>(unsupportedStatusIndex), true),
            "an actor outside Atomic's seven radius-damage stat lists is registered");

    const std::int32_t flammableHealthBeforeBlast =
        actors.GetHealth(static_cast<std::size_t>(flammableStatusOneIndex));
    const std::int32_t unarmedHealthBeforeBlast =
        actors.GetHealth(static_cast<std::size_t>(unarmedStatusOneIndex));
    const std::int32_t missingExtraHealthBeforeBlast =
        actors.GetHealth(static_cast<std::size_t>(missingExtraStatusOneIndex));
    const std::int32_t unsupportedHealthBeforeBlast =
        actors.GetHealth(static_cast<std::size_t>(unsupportedStatusIndex));
    weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    const std::int32_t targetHealthAfterVerticalBlast = actors.GetHealth(
        static_cast<std::size_t>(targetIndex));
    Require(actors.GetHealth(static_cast<std::size_t>(bossBlastTargetIndex)) <
                bossHealthBeforeBlast,
            "HEAVYHBOMB damages a boss even though its native radial impulse is suppressed");
    Require(actors.GetHealth(static_cast<std::size_t>(flammableStatusOneIndex)) <
                flammableHealthBeforeBlast,
            "Atomic flammable tile exceptions bypass the status-one cstat and extra checks");
    Require(actors.GetHealth(static_cast<std::size_t>(unarmedStatusOneIndex)) ==
                unarmedHealthBeforeBlast &&
                actors.GetHealth(static_cast<std::size_t>(missingExtraStatusOneIndex)) ==
                    missingExtraHealthBeforeBlast &&
                actors.GetHealth(static_cast<std::size_t>(unsupportedStatusIndex)) ==
                    unsupportedHealthBeforeBlast,
            "HEAVYHBOMB ignores non-bad-guy sprites without cstat and unsupported stat lists");
    const std::int32_t verticalBlastDamage =
        targetHealthBeforeVerticalBlast - targetHealthAfterVerticalBlast;
    Require(verticalBlastDamage >= 70 && verticalBlastDamage <= 104,
            "HEAVYHBOMB uses Atomic's one-sixteenth vertical distance for mid-radius damage");

    const BuildSprite *targetBeforeBlastImpulse = imports.sprites->Get(
        static_cast<std::size_t>(targetIndex));
    Require(targetBeforeBlastImpulse != nullptr,
            "the blast target remains available before knockback movement");
    const double targetXBeforeBlastImpulse = targetBeforeBlastImpulse->position.x;
    actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *knockedBackBlastTarget = imports.sprites->Get(
        static_cast<std::size_t>(targetIndex));
    Require(knockedBackBlastTarget &&
                knockedBackBlastTarget->position.x >= targetXBeforeBlastImpulse + 500.0,
            "HEAVYHBOMB applies the Atomic radial impulse to a living non-boss actor");
    const BuildSprite *bossAfterBlastImpulse = imports.sprites->Get(
        static_cast<std::size_t>(bossBlastTargetIndex));
    Require(bossAfterBlastImpulse &&
                bossAfterBlastImpulse->position.x == bossPositionBeforeBlast.x &&
                bossAfterBlastImpulse->position.y == bossPositionBeforeBlast.y,
            "Atomic boss targets receive no radial knockback");
    world.sectors[0].ceilingZ = originalBlastTestCeiling;
    world.sectors[0].floorZ = originalBlastTestFloor;

    const BuildSprite *detonatingPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(thrownPipeBombIndex));
    const bool spawnedPipeBombExplosion = std::any_of(
        world.sprites.begin(), world.sprites.end(), [thrownPipeBombIndex](const BuildSprite &sprite)
        {
            return sprite.texture == 360 && sprite.owner == thrownPipeBombIndex &&
                sprite.status == 5;
        });
    const BuildSprite bombAtDetonation = detonatingPipeBomb
        ? *detonatingPipeBomb : BuildSprite{};
    const std::vector<BuildSprite> pipeBombScrap = [&world, thrownPipeBombIndex]()
    {
        std::vector<BuildSprite> result;
        for (const BuildSprite &sprite : world.sprites)
        {
            if (sprite.owner == thrownPipeBombIndex && sprite.status == 5 &&
                sprite.extra == std::numeric_limits<std::int16_t>::min() &&
                sprite.texture >= 2390 && sprite.texture <= 2405)
                result.push_back(sprite);
        }
        return result;
    }();
    Require(detonatingPipeBomb && detonatingPipeBomb->yRepeat == 0 &&
                spawnedPipeBombExplosion && pipeBombScrap.size() == 8 &&
                std::all_of(pipeBombScrap.begin(), pipeBombScrap.end(),
                    [&bombAtDetonation](const BuildSprite &scrap)
                    {
                        const double zOffset =
                            bombAtDetonation.position.z - scrap.position.z;
                        return scrap.xRepeat == 48 && scrap.yRepeat == 48 &&
                            scrap.shade == -8 && scrap.clipDistance == 32 &&
                            scrap.angle >= 0 && scrap.angle < 2048 &&
                            scrap.position.x >= bombAtDetonation.position.x - 128.0 &&
                            scrap.position.x <= bombAtDetonation.position.x + 127.0 &&
                            scrap.position.y >= bombAtDetonation.position.y - 128.0 &&
                            scrap.position.y <= bombAtDetonation.position.y + 127.0 &&
                            zOffset >= 2048.0 && zOffset <= 10239.0 &&
                            scrap.xVelocity >= 64 && scrap.xVelocity <= 127 &&
                            scrap.zVelocity >= -2559 && scrap.zVelocity <= -512;
                    }),
            "native pipe-bomb detonation creates eight Atomic RANDOMSCRAP fragments");

    const std::int16_t bombVelocityDuringExplosion = detonatingPipeBomb->xVelocity;
    weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    const BuildSprite *movingInvisiblePipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(thrownPipeBombIndex));
    Require(movingInvisiblePipeBomb && movingInvisiblePipeBomb->yRepeat == 0 &&
                movingInvisiblePipeBomb->xVelocity < bombVelocityDuringExplosion,
            "an invisible HEAVYHBOMB continues losing horizontal speed during its detonation delay");

    Duke3DActorDefinition transporterStarDefinition;
    transporterStarDefinition.tile = 1630;
    transporterStarDefinition.scriptControlled = true;
    Require(actors.RegisterDefinition(transporterStarDefinition),
            "the source CON transporter-star actor is registered for detonation respawn");
    Require(weapons.SetHeavyBombRespawnOptions(true, 768, 1405,
                3190, 3200, 3210, 1630),
            "item respawn is enabled for the native detonation regression");

    world.camera.angle = 0;
    world.camera.horizon = 100;
    imports.view->SetCamera(world.camera);
    Require(world.camera.sector >= 0,
            "weapon-hit respawn test has a valid player camera sector");
    BuildSprite detonatedMapBomb;
    detonatedMapBomb.position = { world.camera.position.x + 400.0,
                                  world.camera.position.y,
                                  world.camera.position.z };
    detonatedMapBomb.sector = world.camera.sector;
    detonatedMapBomb.status = 2;
    detonatedMapBomb.texture = 362;
    detonatedMapBomb.owner = -1;
    detonatedMapBomb.xVelocity = 32;
    detonatedMapBomb.flags = 257u;
    detonatedMapBomb.clipDistance = 0;
    detonatedMapBomb.shade = -17;
    detonatedMapBomb.xRepeat = 9;
    detonatedMapBomb.yRepeat = 9;
    detonatedMapBomb.yVelocity = 4;
    detonatedMapBomb.extra = 140;
    const std::int32_t detonatedMapBombIndex =
        imports.sprites->Create(detonatedMapBomb);
    Require(detonatedMapBombIndex >= 0,
            "a native map-owned bomb is created for weapon-hit respawn testing");
    BuildSprite *detonatedMapBombOwner = imports.sprites->Get(
        static_cast<std::size_t>(detonatedMapBombIndex));
    Require(detonatedMapBombOwner != nullptr,
            "the map-owned bomb has a writable owner field");
    detonatedMapBombOwner->owner = static_cast<std::int16_t>(detonatedMapBombIndex);

    fire(BuildKey::Digit2);
    const BuildSprite *stoppedDetonatedMapBomb = imports.sprites->Get(
        static_cast<std::size_t>(detonatedMapBombIndex));
    Require(weapons.GetPendingHeavyBombDetonationCount() == 1 &&
                stoppedDetonatedMapBomb && stoppedDetonatedMapBomb->xVelocity == 0,
            "a weapon hit starts bomb detonation and immediately stops horizontal movement");
    for (int tic = 0; tic < 21; ++tic)
        weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    const BuildSprite *hiddenDetonatedMapBomb = imports.sprites->Get(
        static_cast<std::size_t>(detonatedMapBombIndex));
    const auto detonatedMapRespawnMarker = std::find_if(
        world.sprites.begin(), world.sprites.end(),
        [detonatedMapBombIndex](const BuildSprite &candidate)
        {
            return candidate.status == 1 && candidate.texture == 3190 &&
                candidate.owner == detonatedMapBombIndex;
        });
    Require(hiddenDetonatedMapBomb && hiddenDetonatedMapBomb->texture == 362 &&
                hiddenDetonatedMapBomb->flags == 0x8000u &&
                hiddenDetonatedMapBomb->xRepeat == 9 &&
                hiddenDetonatedMapBomb->yRepeat == 9 &&
                detonatedMapRespawnMarker != world.sprites.end() &&
                detonatedMapRespawnMarker->xRepeat == 24 &&
                detonatedMapRespawnMarker->yRepeat == 24 &&
                detonatedMapRespawnMarker->hitag == 0,
            "a detonated map-owned HEAVYHBOMB restores its pickup height and creates a red marker");

    const std::size_t detonatedMapRespawnMarkerIndex =
        static_cast<std::size_t>(std::distance(world.sprites.begin(),
                                               detonatedMapRespawnMarker));
    const std::size_t detonatedMapRespawnStarStart = world.sprites.size();
    for (int tic = 0; tic < 767; ++tic)
        weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    hiddenDetonatedMapBomb = imports.sprites->Get(
        static_cast<std::size_t>(detonatedMapBombIndex));
    const BuildSprite *lastDetonationMarker = imports.sprites->Get(
        detonatedMapRespawnMarkerIndex);
    Require(hiddenDetonatedMapBomb && hiddenDetonatedMapBomb->texture == 362 &&
                hiddenDetonatedMapBomb->flags == 0x8000u &&
                hiddenDetonatedMapBomb->yRepeat == 9 &&
                lastDetonationMarker && lastDetonationMarker->texture == 3210 &&
                lastDetonationMarker->hitag == 767,
            "a detonated map-owned bomb remains hidden through 767 full respawn tics");

    weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    BuildSprite *reappearedDetonatedMapBomb = imports.sprites->Get(
        static_cast<std::size_t>(detonatedMapBombIndex));
    const auto detonatedMapTransporterStar = std::find_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(detonatedMapRespawnStarStart),
        world.sprites.end(),
        [detonatedMapBombIndex](const BuildSprite &candidate)
        {
            return candidate.texture == 1630 && candidate.status == 5 &&
                candidate.owner == detonatedMapBombIndex;
        });
    Require(reappearedDetonatedMapBomb &&
                reappearedDetonatedMapBomb->texture == 362 &&
                reappearedDetonatedMapBomb->flags == 257u &&
                reappearedDetonatedMapBomb->xRepeat == 9 &&
                reappearedDetonatedMapBomb->yRepeat == 9 &&
                detonatedMapTransporterStar != world.sprites.end(),
            "a detonated map-owned bomb becomes functional again on respawn tic 768");
    reappearedDetonatedMapBomb->position.x += 900.0;
    weapons.UpdateHeavyBombPickups(1.0 / 26.0);
    const BuildSprite *expiredDetonatedMapMarker = imports.sprites->Get(
        detonatedMapRespawnMarkerIndex);
    Require(expiredDetonatedMapMarker && expiredDetonatedMapMarker->texture == -1 &&
                expiredDetonatedMapMarker->xRepeat == 0 &&
                expiredDetonatedMapMarker->yRepeat == 0,
            "the detonated bomb's respawn marker is removed after the full timer");

    Require(weapons.SetHeavyBombRespawnOptions(false, 768, 1405,
                -1, -1, -1, -1),
            "the detonation respawn lifecycle test can disable further map item respawns");

    state.UnlockWeapon(Duke3DWeapon::Devastator);
    state.AddAmmo(Duke3DAmmo::DevastatorRounds, 2);
    fire(BuildKey::Digit8);
    Require(weapons.GetActiveProjectileCount() == 2,
            "devastator creates a paired projectile burst");

    state.UnlockWeapon(Duke3DWeapon::TripMine);
    state.AddAmmo(Duke3DAmmo::TripMines, 1);
    fire(BuildKey::Digit9);
    Require(weapons.GetActiveMineCount() == 1,
            "trip mine is deployed and starts in the armed state sequence");
    imports.sprites->Get(static_cast<std::size_t>(targetIndex))->position.x = 300.0;
    for (int index = 0; index < 7; ++index)
        weapons.FixedUpdate(0.1);
    Require(weapons.GetActiveMineCount() == 0,
            "trip mine detonates after an actor enters its trigger radius");

    state.AddInventory(Duke3DInventoryItem::Medkit, 20);
    state.AddInventory(Duke3DInventoryItem::Steroids, 1);
    state.AddInventory(Duke3DInventoryItem::Jetpack, 1);
    player.Damage(20);
    BuildInputEvent use;
    use.type = BuildInputEventType::KeyDown;
    use.key = BuildKey::V;
    player.HandleInput(use);
    Require(state.GetHealth() == 100,
            "the selected medkit can be used through the game input");
    Require(state.GetInventoryCount(Duke3DInventoryItem::Medkit) == 0,
            "using first aid consumes the health points it restores");
    player.HandleInput(use);
    Require(state.HasSteroidsActive(), "steroids activate from the inventory controls");
    player.HandleInput(use);
    Require(state.HasJetpackActive(), "jetpack activates from the inventory controls");
    const double beforeThrust = world.camera.position.z;
    BuildInputEvent thrust;
    thrust.type = BuildInputEventType::KeyDown;
    thrust.key = BuildKey::Space;
    player.HandleInput(thrust);
    player.FixedUpdate(0.05);
    Require(world.camera.position.z < beforeThrust,
            "holding jump makes the active jetpack lift the camera");

    weapons.Shutdown();
    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestTaggedWorldInteraction()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for interaction test");

    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.walls[1].lotag = 5;
    world.walls[1].hitag = 2;
    world.camera.position.x = 3500.0;

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "world interaction system initializes");
    Require(interactions.RegisterRule(5, 2, true, -4096.0, 2000.0),
            "tagged ceiling interaction rule is accepted");
    Require(interactions.Interact(), "looking at a tagged wall activates its rule");

    const std::int32_t closedCeiling = world.sectors[0].ceilingZ;
    interactions.FixedUpdate(0.1);
    Require(world.sectors[0].ceilingZ > closedCeiling,
            "activated ceiling begins moving toward its open position");

    interactions.Shutdown();
    engine.Shutdown();
}


static std::vector<std::uint8_t> MakeSoundTestWav();

static void TestPlutoRuntime()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for Pluto runtime test");

    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.camera.position.z = -7000.0;
    BuildGameImports imports = MakeGameImports(engine.GetImports());
    BuildFileSystem *fileSystem = imports.fileSystem;
    Require(fileSystem != nullptr, "CON import receives the engine file system");

    struct FileBackup
    {
        const char *path = nullptr;
        std::vector<std::uint8_t> data;
        bool existed = false;
    };
    std::array<FileBackup, 9> backups = {{
        { "GAME.CON", {}, false },
        { "DEFS.CON", {}, false },
        { "USER.CON", {}, false },
        { "DUKE3D.SOUNDS", {}, false },
        { "TEST.WAV", {}, false },
        { "Scripts/CON/manifest.pluto", {}, false },
        { "Scripts/CON/GAME.pluto", {}, false },
        { "Scripts/CON/defs.pluto", {}, false },
        { "Scripts/CON/user.pluto", {}, false }
    }};
    for (FileBackup &backup : backups)
    {
        backup.existed = fileSystem->ReadFile(backup.path, backup.data);
        fileSystem->DeleteFile(backup.path);
    }

    const auto toBytes = [](const std::string &source)
    {
        return std::vector<std::uint8_t>(source.begin(), source.end());
    };

    std::ostringstream soundManifest;
    static constexpr const char *RequiredSoundAliases[] = {
        "enemy_death", "enemy_pain", "player_pain", "kick_fire", "pistol_fire",
        "shotgun_fire", "chaingun_fire", "rpg_fire", "pipebomb_throw",
        "bullet_impact", "explosion"
    };
    for (const char *alias : RequiredSoundAliases)
        soundManifest << alias << " TEST.WAV\n";
    Require(fileSystem->WriteFile("DUKE3D.SOUNDS", toBytes(soundManifest.str())) &&
                fileSystem->WriteFile("TEST.WAV", MakeSoundTestWav()),
            "test numbered sound manifest and wave file are written");
    Require(fileSystem->WriteFile("GAME.CON",
                toBytes("include defs.con\n"
                        "include user.con\n"
                        "gamestartup 1 2 150 50 0 0 0 320 0 0 0 0 0 0 0 64 50 120 30 25 20 30 5 40 50 0 0 0 0 0\n"
                        "gamevar TEST_GLOBAL 0 0\n"
                        "gamevar TEST_START_FALL 0 0\n"
                        "gamevar TEST_ACTOR 0 2\n"
                        "gamevar TEST_RESULT 0 2\n"
                        "gamevar TEST_SIZE 0 2\n"
                        "gamevar TEST_COPYVAR 0 2\n"
                        "gamevar TEST_SEQ1 0 2\n"
                        "gamevar TEST_SEQ2 0 2\n"
                        "gamevar TEST_FALL_DONE 0 2\n"
                        "gamevar TEST_EFFECTS_START 0 0\n"
                        "gamevar TEST_SOUND_MODE 0 0\n"
                        "gamevar TEST_QUOTE_MODE 0 0\n"
                        "gamevar TEST_WEAPON_MODE 0 0\n"
                        "gamevar TEST_TOSSWEAPON_MODE 0 0\n"
                        "gamevar TEST_SCUBA_MODE 0 0\n"
                        "gamevar TEST_FIRSTAID_MODE 0 0\n"
                        "gamearray TEST_ARRAY 4 2\n"
                        "gamearray TEST_COPY 4 2\n"
                        "state TEST_STATE\n"
                        "    ifdead\n"
                        "        killit\n"
                        "    else\n"
                        "        ifstrength 50\n"
                        "            ifp 64\n"
                        "                ifp 1024\n"
                        "                    strength 10\n"
                        "                else\n"
                        "                    ifgapzl 65\n"
                        "                        iffloordistl 10\n"
                        "                            ifceilingdistl 60\n"
                        "                                ifpinventory 1 0\n"
                        "                                    ifgotweaponce 1\n"
                        "                                        strength 18\n"
                        "                                    else\n"
                        "                                        strength 17\n"
                        "                                else\n"
                        "                                    strength 10\n"
                        "                            else\n"
                        "                                strength 10\n"
                        "                        else\n"
                        "                            strength 10\n"
                        "                    else\n"
                        "                        strength 10\n"
                        "            else\n"
                        "                strength 10\n"
                        "            else\n"
                        "                strength 10\n"
                        "        else\n"
                        "            strength 10\n"
                        "    addphealth 5\n"
                        "    addammo 0 10\n"
                        "    addweapon 2 5\n"
                        "    ifactioncount 1\n"
                        "        strength 19\n"
                        "    else\n"
                        "        strength 4\n"
                        "ends\n"
                        "state TEST_HOLODUKE\n"
                        "    addinventory 3 52\n"
                        "    ifpinventory 3 52\n"
                        "        strength 7\n"
                        "    else\n"
                        "        strength 17\n"
                        "    ifpinventory 3 53\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "    ifpinventory 3 51\n"
                        "        strength 30\n"
                        "    else\n"
                        "        strength 12\n"
                        "ends\n"
                        "state TEST_EFFECTS\n"
                        "    ifvare TEST_EFFECTS_START 1\n"
                        "        set TEST_EFFECTS_START 2\n"
                        "        debris SCRAP1 2\n"
                        "        debris TEST_DEBRIS 2\n"
                        "        guts TEST_GUTS 2\n"
                        "        money 2\n"
                        "        mail 2\n"
                        "        paper 2\n"
                        "        lotsofglass 2\n"
                        "        tip\n"
                        "        pstomp\n"
                        "    else\n"
                        "        nullop\n"
                        "ends\n"
                        "state TEST_BREAKABLE\n"
                        "    ifhitweapon\n"
                        "    {\n"
                        "        debris TEST_DEBRIS 2\n"
                        "        killit\n"
                        "    }\n"
                        "ends\n"
                        "state TEST_DODGE_MOVE\n"
                        "    move TEST_MOVE 4096\n"
                        "ends\n"
                        "state TEST_FURTHEST_DIR\n"
                        "    move TEST_MOVE 1024\n"
                        "ends\n"
                        "state TEST_FLEE_ENEMY\n"
                        "    move TEST_MOVE 128\n"
                        "ends\n"
                        "state TEST_FACE_PLAYER\n"
                        "    move TEST_MOVE 1\n"
                        "ends\n"
                        "state TEST_FACE_PLAYER_SLOW\n"
                        "    move TEST_MOVE 16\n"
                        "ends\n"
                        "state TEST_FACE_PLAYER_SMART\n"
                        "    move TEST_MOVE 64\n"
                        "ends\n"
                        "state TEST_SPIN\n"
                        "    move TEST_MOVE 32\n"
                        "ends\n"
                        "state TEST_IFP_CROUCH\n"
                        "    ifp 8\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_SOUND_ONCE\n"
                        "    ifvare TEST_SOUND_MODE 1\n"
                        "        soundonce 42\n"
                        "ends\n"
                        "state TEST_SOUND_SOURCE\n"
                        "    ifvare TEST_SOUND_MODE 2\n"
                        "        sound 42\n"
                        "ends\n"
                        "state TEST_SOUND_STOP\n"
                        "    ifvare TEST_SOUND_MODE 3\n"
                        "        stopsound 42\n"
                        "ends\n"
                        "state TEST_GLOBAL_SOUND\n"
                        "    ifvare TEST_SOUND_MODE 4\n"
                        "        globalsound 42\n"
                        "ends\n"
                        "state TEST_MIKE_SOUND\n"
                        "    ifvare TEST_SOUND_MODE 6\n"
                        "        mikesnd\n"
                        "ends\n"
                        "state TEST_IFNOSOUNDS\n"
                        "    ifvare TEST_SOUND_MODE 5\n"
                        "    {\n"
                        "        ifnosounds\n"
                        "        {\n"
                        "            sound 42\n"
                        "            strength 29\n"
                        "        }\n"
                        "        else\n"
                        "            strength 13\n"
                        "    }\n"
                        "ends\n"
                        "state TEST_ADD_WEAPON\n"
                        "    ifvare TEST_WEAPON_MODE 1\n"
                        "        addweapon 2 15\n"
                        "ends\n"
                        "state TEST_TOSSWEAPON\n"
                        "    ifvare TEST_TOSSWEAPON_MODE 1\n"
                        "        tossweapon\n"
                        "    set TEST_TOSSWEAPON_MODE 0\n"
                        "ends\n"
                        "state TEST_SCUBA\n"
                        "    ifvare TEST_SCUBA_MODE 1\n"
                        "        addinventory 2 6400\n"
                        "ends\n"
                        "state TEST_FIRSTAID\n"
                        "    ifvare TEST_FIRSTAID_MODE 1\n"
                        "        addinventory 9 75\n"
                        "    ifvare TEST_FIRSTAID_MODE 2\n"
                        "        addinventory 9 0\n"
                        "ends\n"
                        "state TEST_QUOTE\n"
                        "    ifvare TEST_QUOTE_MODE 5\n"
                        "        quote 0\n"
                        "    ifvare TEST_QUOTE_MODE 7\n"
                        "        quote 115\n"
                        "    ifvare TEST_QUOTE_MODE 9\n"
                        "        quote 116\n"
                        "ends\n"
                        "state TEST_MISSING_QUOTE\n"
                        "    ifvare TEST_QUOTE_MODE 6\n"
                        "        quote 99\n"
                        "    ifvare TEST_QUOTE_MODE 8\n"
                        "        quote 0\n"
                        "    ifvare TEST_QUOTE_MODE 10\n"
                        "        quote 0\n"
                        "ends\n"
                        "state TEST_IFP_ENDGAME\n"
                        "    ifp 16384\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_CEILINGSPACE\n"
                        "    ifinspace\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_FLOORSPACE\n"
                        "    ifinouterspace\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_HITSPACE\n"
                        "    ifhitspace\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_IFRESPAWN\n"
                        "    ifrespawn\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_BULLETNEAR\n"
                        "    ifbulletnear\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_SQUISHED\n"
                        "    ifsquished\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_FALL\n"
                        "    ifvare TEST_START_FALL 1\n"
                        "        ifvare TEST_FALL_DONE 0\n"
                        "            set TEST_FALL_DONE 1\n"
                        "            fall\n"
                        "        else\n"
                        "            nullop\n"
                        "    else\n"
                        "        nullop\n"
                        "ends\n"
                        "state TEST_SHOOT\n"
                        "    ifcanshoottarget\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_PLAYERDIST_LT\n"
                        "    ifpdistl 1024\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_PLAYERDIST_GT\n"
                        "    ifpdistg 1024\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_RESPAWN\n"
                        "    respawnhitag\n"
                        "ends\n"
                        "state TEST_WASWEAPON\n"
                        "    ifwasweapon 100\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_SEETARGET\n"
                        "    ifcanseetarget\n"
                        "        strength 28\n"
                        "    else\n"
                        "        strength 12\n"
                        "ends\n"
                        "state TEST_NOTMOVING\n"
                        "    ifnotmoving\n"
                        "        strength 29\n"
                        "    else\n"
                        "        strength 13\n"
                        "ends\n"
                        "state TEST_VARIABLES\n"
                        "    set TEST_GLOBAL 5 + 4\n"
                        "    add TEST_GLOBAL 4\n"
                        "    set TEST_ACTOR 33\n"
                        "    setarray TEST_ARRAY 1 40 + 2\n"
                        "    getarray TEST_RESULT TEST_ARRAY 1\n"
                        "    resizearray TEST_ARRAY 5\n"
                        "    getarraysize TEST_ARRAY TEST_SIZE\n"
                        "    copyarray TEST_ARRAY 1 TEST_COPY 0 1\n"
                        "    getarray TEST_COPYVAR TEST_COPY 0\n"
                        "    setarraysequence TEST_ARRAY 2 TEST_GLOBAL TEST_ACTOR\n"
                        "    getarraysequence TEST_ARRAY 2 TEST_SEQ1 TEST_SEQ2\n"
                        "    ifvare TEST_GLOBAL 13\n"
                        "        strength 27\n"
                        "    else\n"
                        "        strength 11\n"
                        "    ifvare TEST_RESULT 42\n"
                        "        strength 26\n"
                        "    else\n"
                        "        strength 10\n"
                        "    ifvare TEST_SIZE 5\n"
                        "        strength 25\n"
                        "    else\n"
                        "        strength 9\n"
                        "    ifvare TEST_COPYVAR 42\n"
                        "        strength 24\n"
                        "    else\n"
                        "        strength 8\n"
                        "    ifvare TEST_SEQ1 13\n"
                        "        strength 23\n"
                        "    else\n"
                        "        strength 7\n"
                        "    ifvare TEST_SEQ2 33\n"
                        "        strength 22\n"
                        "    else\n"
                        "        strength 6\n"
                        "    ifvare TEST_ACTOR 33\n"
                        "        strength 21\n"
                        "    else\n"
                        "        strength 5\n"
                        "    addinventory 0 52\n"
                        "    ifpinventory 0 52\n"
                        "        strength 6\n"
                        "    else\n"
                        "        strength 20\n"
                        "    ifpinventory 0 53\n"
                        "        strength 18\n"
                        "    else\n"
                        "        strength 19\n"
                        "    palfrom 26 5 64 5\n"
                        "ends\n"
                        "action TEST_ACTION 0 4 1 0 0\n"
                        "move TEST_MOVE 100 0\n"
                        "ai TEST_AI TEST_ACTION TEST_MOVE\n"
                        "actor 100 50 TEST_ACTION TEST_MOVE face_player\n"
                        "    ai TEST_AI\n"
                        "    state TEST_STATE\n"
                        "enda\n"
                        "useractor 1 101 50\n"
                        "    state TEST_SHOOT\n"
                        "enda\n"
                        "actor 102 50\n"
                        "    state TEST_SHOOT\n"
                        "enda\n"
                        "actor 103 50\n"
                        "    state TEST_PLAYERDIST_LT\n"
                        "enda\n"
                        "actor 104 50\n"
                        "    state TEST_PLAYERDIST_GT\n"
                        "enda\n"
                        "actor 105 50\n"
                        "    state TEST_VARIABLES\n"
                        "enda\n"
                        "useractor enemystayput 106 50\n"
                        "    state TEST_VARIABLES\n"
                        "enda\n"
                        "actor 107 50\n"
                        "    state TEST_RESPAWN\n"
                        "enda\n"
                        "actor 108 50\n"
                        "    state TEST_WASWEAPON\n"
                        "enda\n"
                        "actor 109 50\n"
                        "    state TEST_SEETARGET\n"
                        "enda\n"
                        "actor 110 50 TEST_ACTION TEST_MOVE\n"
                        "    state TEST_NOTMOVING\n"
                        "enda\n"
                        "actor 111 50\n"
                        "    state TEST_FALL\n"
                        "enda\n"
                        "useractor rotfixed 112 50\n"
                        "    state TEST_VARIABLES\n"
                        "enda\n"
                        "actor 113 50\n"
                        "    state TEST_HOLODUKE\n"
                        "enda\n"
                        "actor 114 50\n"
                        "    state TEST_EFFECTS\n"
                        "enda\n"
                        "actor 115 50\n"
                        "    state TEST_BULLETNEAR\n"
                        "enda\n"
                        "actor 116 50\n"
                        "    state TEST_BULLETNEAR\n"
                        "enda\n"
                        "actor 117 50\n"
                        "    state TEST_SQUISHED\n"
                        "enda\n"
                        "actor 118 50\n"
                        "    state TEST_SQUISHED\n"
                        "enda\n"
                        "useractor enemy 119 50\n"
                        "    state TEST_IFRESPAWN\n"
                        "enda\n"
                        "actor 357 50\n"
                        "    state TEST_IFRESPAWN\n"
                        "enda\n"
                        "actor 122 50\n"
                        "    state TEST_IFRESPAWN\n"
                        "enda\n"
                        "actor 123 50\n"
                        "    state TEST_HITSPACE\n"
                        "enda\n"
                        "actor 124 50\n"
                        "    state TEST_CEILINGSPACE\n"
                        "enda\n"
                        "actor 125 50\n"
                        "    state TEST_FLOORSPACE\n"
                        "enda\n"
                        "actor 126 50\n"
                        "    state TEST_IFP_ENDGAME\n"
                        "enda\n"
                        "actor 127 50\n"
                        "    state TEST_IFP_CROUCH\n"
                        "enda\n"
                        "actor 128 50\n"
                        "    state TEST_SOUND_ONCE\n"
                        "enda\n"
                        "actor 129 50\n"
                        "    state TEST_SOUND_ONCE\n"
                        "enda\n"
                        "actor 130 50\n"
                        "    state TEST_SOUND_SOURCE\n"
                        "enda\n"
                        "actor 131 50\n"
                        "    state TEST_SOUND_STOP\n"
                        "enda\n"
                        "actor 132 50\n"
                        "    state TEST_GLOBAL_SOUND\n"
                        "enda\n"
                        "actor 151 50\n"
                        "    state TEST_MIKE_SOUND\n"
                        "enda\n"
                        "actor 150 50\n"
                        "    state TEST_IFNOSOUNDS\n"
                        "enda\n"
                        "actor 133 50\n"
                        "    state TEST_QUOTE\n"
                        "enda\n"
                        "actor 134 50\n"
                        "    state TEST_MISSING_QUOTE\n"
                        "enda\n"
                        "actor 135 50\n"
                        "    state TEST_BREAKABLE\n"
                        "enda\n"
                        "actor 136 50\n"
                        "    state TEST_ADD_WEAPON\n"
                        "enda\n"
                        "actor 137 50\n"
                        "    state TEST_DODGE_MOVE\n"
                        "enda\n"
                        "actor 138 50\n"
                        "    state TEST_FURTHEST_DIR\n"
                        "enda\n"
                        "actor 139 50\n"
                        "    state TEST_FLEE_ENEMY\n"
                        "enda\n"
                        "actor 140 50\n"
                        "    state TEST_FACE_PLAYER\n"
                        "enda\n"
                        "actor 141 50\n"
                        "    state TEST_FACE_PLAYER_SLOW\n"
                        "enda\n"
                        "actor 142 50\n"
                        "    state TEST_FACE_PLAYER_SMART\n"
                        "enda\n"
                        "actor 143 50\n"
                        "    state TEST_SPIN\n"
                        "enda\n"
                        "actor 144 50\n"
                        "    state TEST_SCUBA\n"
                        "enda\n"
                        "actor 145 50\n"
                        "    state TEST_FIRSTAID\n"
                        "enda\n"
                        "actor 146 50\n"
                        "    state TEST_TOSSWEAPON\n"
                        "enda\n"
                        "actor 350 50\n"
                        "    fall\n"
                        "enda\n"
                        "actor 361 50\n"
                        "    fall\n"
                        "enda\n")),
            "test GAME.CON is written");
    Require(fileSystem->WriteFile("DEFS.CON",
                toBytes("define TEST_TILE 100\ndefine TEST_HEALTH 25\n"
                        "define RESPAWN 200\ndefine TRANSPORTERSTAR 201\n"
                        "define BLIMP 114\ndefine SCRAP1 300\n"
                        "define SCRAP6 290\ndefine SCRAP5 316\n"
                        "define MOONSKY1 500\ndefine BIGORBIT1 501\n"
                        "define TEST_DEBRIS 310\ndefine TEST_GUTS 320\n"
                        "define JIBS2 321\ndefine JIBS6 323\ndefine BLOODPOOL 324\n"
                        "define DUKELEG 325\ndefine DUKETORSO 326\ndefine DUKEGUN 327\n"
                        "define MONEY 330\ndefine MAIL 331\ndefine PAPER 332\n"
                        "define GLASSPIECES 340\n"
                        "define RPGSPRITE 350\ndefine CHAINGUNSPRITE 351\n"
                        "define EXPLOSION2 360\ndefine SHRINKERSPRITE 361\n"
                        "define HEAVYHBOMB 362\n"
                        "define DEVISTATORAMMO 352\ndefine RPGAMMO 353\n"
                        "define JETPACK 354\ndefine SHIELD 355\ndefine FIRSTAID 356\n"
                        "define STEROIDS 357\ndefine FREEZESPRITE 358\n"
                        "define FREEZEAMMO 359\ndefine COMMANDER 115\n"
                        "define DUKE_GET 210\ndefine TEST_SOUND 42\n")),
            "test DEFS.CON is written");
    Require(fileSystem->WriteFile("USER.CON",
                toBytes("definequote 0 TEST QUOTE\n"
                        "definequote 115 KILL PRIORITY\n"
                        "definequote 116 DEATH PRIORITY\n"
                        "definesound TEST_SOUND TEST.WAV 0 0 3 0 0\n"
                        "definesound DUKE_GET TEST.WAV -64 64 255 0 0\n"
                        "definelevelname 1 0 TRACKMAP.MAP 1:00 1:00 TEST LEVEL ONE\n"
                        "definelevelname 1 1 TRACKMAP2.MAP 1:00 1:00 TEST LEVEL TWO\n"
                        "music 0 TITLE_TEST.MID\n"
                        "music 1 TRACK0.MID TRACK1.MID\n")),
            "test USER.CON is written");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for Pluto runtime test");
    Require(player.GetPlayerSpriteXRepeat() == 64 && !player.IsCrouching(),
            "the player starts at normal sprite size until crouch input is pressed");
    Require(player.TeleportTo({ 0.0, 0.0, -2048.0 }, 0, 0),
            "the ifp test player is placed directly on the room floor");
    player.FixedUpdate(1.0 / 26.0);
    Require(player.IsGrounded(),
            "the player is grounded before checking the Atomic crouch condition");
    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "interactions initialize for Pluto runtime test");

    Duke3DPlutoRuntime runtime;
    std::string error;
    Require(runtime.Initialize(imports, player, interactions, &error),
            "CON files convert to valid Pluto modules and load");
    std::vector<std::uint8_t> originalSource;
    Require(!fileSystem->ReadFile("GAME.CON", originalSource),
            "loose GAME.CON is removed after successful conversion");
    Require(!fileSystem->ReadFile("DEFS.CON", originalSource),
            "loose DEFS.CON is removed after successful conversion");
    Require(!fileSystem->ReadFile("USER.CON", originalSource),
            "loose USER.CON is removed after successful conversion");

    std::vector<std::uint8_t> generated;
    Require(fileSystem->ReadFile(Duke3DConCompiler::ManifestPath, generated),
            "conversion writes a Pluto manifest");
    Require(fileSystem->ReadFile("Scripts/CON/GAME.pluto", generated) &&
                fileSystem->ReadFile("Scripts/CON/defs.pluto", generated) &&
                fileSystem->ReadFile("Scripts/CON/user.pluto", generated),
            "every included CON file receives its own Pluto output");

    Duke3DSoundBank sounds;
    Require(sounds.Initialize(imports, &error, &runtime),
            error.empty() ? "sound bank initializes from generated CON definitions" :
                error.c_str());

    Duke3DPickupSystem tossedPickups;
    Require(tossedPickups.Initialize(imports),
            "pickup system initializes for tossed CON weapon sprites");
    const std::int32_t rpgPickupTile = runtime.GetDefineValue("RPGSPRITE");
    const std::int32_t shrinkerPickupTile = runtime.GetDefineValue("SHRINKERSPRITE");
    Require(rpgPickupTile == 350 && shrinkerPickupTile == 361 &&
                tossedPickups.RegisterWeaponPickup(rpgPickupTile, Duke3DWeapon::RPG, 5) &&
                tossedPickups.RegisterWeaponPickup(
                    shrinkerPickupTile, Duke3DWeapon::Shrinker, 10),
            "standalone pickup tests can register the synthetic CON weapon tiles");

    std::string musicTrack;
    Require(runtime.HasMusicDefinitions() &&
                runtime.GetMusicTrack(1, 0, musicTrack) &&
                musicTrack == "TRACK0.MID",
            "CON music volume one uses zero-based level indexing");
    Require(runtime.GetMusicTrack(1, 1, musicTrack) &&
                musicTrack == "TRACK1.MID",
            "CON music selects the second entry for level one");
    Require(runtime.GetMusicTrack(0, 0, musicTrack) &&
                musicTrack == "TITLE_TEST.MID",
            "CON music volume zero supplies the title/environment track");
    Require(runtime.GetMusicTrackForMap("trackmap2.map", musicTrack) &&
                musicTrack == "TRACK1.MID",
            "definelevelname connects map filenames to the correct CON music entry");
    Require(sounds.GetMusicTrackForMap("TRACKMAP2.MAP", musicTrack) &&
                musicTrack == "TRACK1.MID",
            "Duke3D sound bank resolves map music from generated CON definitions");
    Require(sounds.GetMusicTrackForMap("TRACKMAP.MAP", musicTrack) &&
                musicTrack == "TRACK0.MID",
            "Duke3D sound bank keeps volume and level selection separate");

    runtime.SetMessage("Pluto is running");
    Require(runtime.GetMessage() == "Pluto is running" &&
                runtime.GetMessageSerial() == 1,
            "Pluto runtime messages remain available to the HUD");

    BuildSprite actorSprite;
    actorSprite.position = { 512.0, 512.0, world.camera.position.z + 13000.0 };
    actorSprite.sector = 0;
    actorSprite.status = 1;
    actorSprite.texture = 100;
    actorSprite.extra = 40;
    actorSprite.xRepeat = 16;
    actorSprite.yRepeat = 32;
    const std::int32_t actorIndex = imports.sprites->Create(actorSprite);
    Require(actorIndex >= 0, "test CON actor sprite is created");

    BuildSprite effectsActor;
    effectsActor.position = { 3500.0, 1200.0, 8192.0 };
    effectsActor.sector = 0;
    effectsActor.status = 1;
    effectsActor.texture = 114;
    effectsActor.extra = 40;
    effectsActor.xRepeat = 16;
    effectsActor.yRepeat = 32;
    const std::int32_t effectsActorIndex = imports.sprites->Create(effectsActor);
    Require(effectsActorIndex >= 0, "CON effect source actor is created");

    BuildSprite fallingConActor;
    fallingConActor.position = { 3400.0, 3400.0, 4096.0 };
    fallingConActor.sector = 0;
    fallingConActor.status = 1;
    fallingConActor.texture = 111;
    fallingConActor.extra = 40;
    fallingConActor.xRepeat = 16;
    fallingConActor.yRepeat = 32;
    const std::int32_t fallingConActorIndex = imports.sprites->Create(fallingConActor);
    Require(fallingConActorIndex >= 0,
            "CON-controlled actor for shared gravity test is created");

    world.tiles.resize(202);
    world.tiles[100].width = 64;
    world.tiles[100].height = 128;
    world.tiles[101].width = 64;
    world.tiles[101].height = 128;
    world.tiles[102].width = 64;
    world.tiles[102].height = 128;
    world.tiles[103].width = 64;
    world.tiles[103].height = 128;
    world.tiles[104].width = 64;
    world.tiles[104].height = 128;
    world.tiles[105].width = 64;
    world.tiles[105].height = 128;
    world.tiles[106].width = 64;
    world.tiles[106].height = 128;
    world.tiles[107].width = 64;
    world.tiles[107].height = 128;
    world.tiles[110].width = 64;
    world.tiles[110].height = 128;
    world.tiles[200].width = 64;
    world.tiles[200].height = 64;
    world.tiles[201].width = 64;
    world.tiles[201].height = 64;

    const auto createShootTestActor = [&imports](std::int16_t texture,
                                                  BuildVector3 position,
                                                  std::int16_t angle,
                                                  std::uint8_t xRepeat)
    {
        BuildSprite shooter;
        shooter.position = position;
        shooter.sector = 0;
        shooter.status = 1;
        shooter.texture = texture;
        shooter.extra = 40;
        shooter.xRepeat = xRepeat;
        shooter.yRepeat = 32;
        shooter.angle = angle;
        return imports.sprites->Create(shooter);
    };
    const double shooterZ = world.camera.position.z + 13000.0;
    const double shortcutZ = world.camera.position.z + 28.0 * 256.0;
    const std::int32_t closeShooterIndex = createShootTestActor(
        102, { 512.0, 512.0, shortcutZ }, 0, 16);
    const std::int32_t smallShooterIndex = createShootTestActor(
        101, { 2000.0, 0.0, shooterZ }, 0, 16);
    const std::int32_t largeShooterIndex = createShootTestActor(
        101, { 0.0, 2000.0, shooterZ }, 512, 64);
    const std::int32_t ordinaryLargeActorIndex = createShootTestActor(
        102, { 0.0, -3000.0, shooterZ }, 1536, 64);
    const std::int32_t edgeShooterIndex = createShootTestActor(
        102, { 700.0, 400.0, shortcutZ }, 0, 16);
    const std::int32_t playerDistanceLessIndex = createShootTestActor(
        103, { 512.0, 512.0, shooterZ }, 0, 16);
    const std::int32_t playerDistanceGreaterIndex = createShootTestActor(
        104, { 512.0, 512.0, shooterZ }, 0, 16);
    const std::int32_t variableActorIndex = createShootTestActor(
        105, { 1200.0, 1200.0, shooterZ }, 0, 16);
    const std::int32_t stayPutActorIndex = createShootTestActor(
        106, { 1600.0, 1600.0, shooterZ }, 0, 16);
    const std::int32_t rotfixedActorIndex = createShootTestActor(
        112, { 3000.0, 3000.0, shooterZ }, 0, 16);
    const std::int32_t holoInventoryActorIndex = createShootTestActor(
        113, { 3400.0, 3000.0, shooterZ }, 0, 16);
    const std::int32_t bulletNearActorIndex = createShootTestActor(
        115, { 2800.0, 1800.0, shooterZ }, 0, 16);
    const std::int32_t bulletAwayActorIndex = createShootTestActor(
        116, { 2800.0, 2200.0, shooterZ }, 0, 16);
    const std::int32_t squishedActorIndex = createShootTestActor(
        117, { 2800.0, 2600.0, shooterZ }, 0, 16);
    const std::int32_t paletteSquishedActorIndex = createShootTestActor(
        118, { 2800.0, 3000.0, shooterZ }, 0, 16);
    const std::int32_t respawnOptionActorIndex = createShootTestActor(
        119, { 3000.0, 3300.0, shooterZ }, 0, 16);
    const std::int32_t respawnInventoryActorIndex = createShootTestActor(
        357, { 3200.0, 3300.0, shooterZ }, 0, 16);
    const std::int32_t respawnItemActorIndex = createShootTestActor(
        122, { 3400.0, 3300.0, shooterZ }, 0, 16);
    const std::int32_t hitSpaceActorIndex = createShootTestActor(
        123, { 3600.0, 3300.0, shooterZ }, 0, 16);
    const std::int32_t ceilingSpaceActorIndex = createShootTestActor(
        124, { 3600.0, 3500.0, shooterZ }, 0, 16);
    const std::int32_t floorSpaceActorIndex = createShootTestActor(
        125, { 3600.0, 3700.0, shooterZ }, 0, 16);
    const std::int32_t endGamePlayerActorIndex = createShootTestActor(
        126, { 3600.0, 3900.0, shooterZ }, 0, 16);
    const std::int32_t crouchConditionActorIndex = createShootTestActor(
        127, { 3600.0, 4050.0, shooterZ }, 0, 16);
    const std::int32_t soundOnceFirstActorIndex = createShootTestActor(
        128, { 3000.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t soundOnceSecondActorIndex = createShootTestActor(
        129, { 3200.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t soundSourceActorIndex = createShootTestActor(
        130, { 3400.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t soundStopActorIndex = createShootTestActor(
        131, { 3600.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t globalSoundActorIndex = createShootTestActor(
        132, { 3800.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t mikeSoundActorIndex = createShootTestActor(
        151, { 4600.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t soundOwnerConditionActorIndex = createShootTestActor(
        150, { 4400.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t quoteActorIndex = createShootTestActor(
        133, { 4000.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t missingQuoteActorIndex = createShootTestActor(
        134, { 4200.0, -3000.0, shooterZ }, 0, 16);
    const std::int32_t breakableActorIndex = createShootTestActor(
        135, { 4000.0, 3600.0, shooterZ }, 0, 16);
    const std::int32_t addWeaponActorIndex = createShootTestActor(
        136, { 3800.0, 3600.0, shooterZ }, 0, 16);
    const std::int32_t dodgeMoveActorIndex = createShootTestActor(
        137, { 1000.0, 2500.0, shooterZ }, 0, 16);
    const std::int32_t furthestDirectionActorIndex = createShootTestActor(
        138, { 3500.0, 0.0, 4096.0 }, 0, 16);
    const std::int32_t fleeEnemyActorIndex = createShootTestActor(
        139, { 3500.0, -1600.0, 4096.0 }, 0, 16);
    const std::int32_t facePlayerActorIndex = createShootTestActor(
        140, { 1000.0, 1000.0, 4096.0 }, 0, 16);
    const std::int32_t facePlayerSlowActorIndex = createShootTestActor(
        141, { 2000.0, -500.0, 4096.0 }, 0, 16);
    const std::int32_t facePlayerSmartActorIndex = createShootTestActor(
        142, { -1200.0, 600.0, 4096.0 }, 0, 16);
    const std::int32_t spinActorIndex = createShootTestActor(
        143, { -1800.0, -1200.0, 4096.0 }, 256, 16);
    const std::int32_t scubaActorIndex = createShootTestActor(
        144, { -2400.0, -1600.0, 4096.0 }, 0, 16);
    const std::int32_t firstAidActorIndex = createShootTestActor(
        145, { -2800.0, -1800.0, 4096.0 }, 0, 16);
    Require(closeShooterIndex >= 0 && smallShooterIndex >= 0 &&
                largeShooterIndex >= 0 && ordinaryLargeActorIndex >= 0 &&
                edgeShooterIndex >= 0 && playerDistanceLessIndex >= 0 &&
                playerDistanceGreaterIndex >= 0 && variableActorIndex >= 0 &&
                stayPutActorIndex >= 0 && rotfixedActorIndex >= 0 && holoInventoryActorIndex >= 0 &&
                bulletNearActorIndex >= 0 && bulletAwayActorIndex >= 0 &&
                squishedActorIndex >= 0 && paletteSquishedActorIndex >= 0 &&
                respawnOptionActorIndex >= 0 && respawnInventoryActorIndex >= 0 &&
                respawnItemActorIndex >= 0 && hitSpaceActorIndex >= 0 &&
                ceilingSpaceActorIndex >= 0 && floorSpaceActorIndex >= 0 &&
                endGamePlayerActorIndex >= 0 && crouchConditionActorIndex >= 0 &&
                soundOnceFirstActorIndex >= 0 && soundOnceSecondActorIndex >= 0 &&
                soundSourceActorIndex >= 0 && soundStopActorIndex >= 0 &&
                globalSoundActorIndex >= 0 && mikeSoundActorIndex >= 0 &&
                soundOwnerConditionActorIndex >= 0 &&
                quoteActorIndex >= 0 &&
                missingQuoteActorIndex >= 0 && breakableActorIndex >= 0 &&
                addWeaponActorIndex >= 0 && dodgeMoveActorIndex >= 0 &&
                furthestDirectionActorIndex >= 0 && fleeEnemyActorIndex >= 0 &&
                facePlayerActorIndex >= 0 && facePlayerSlowActorIndex >= 0 &&
                facePlayerSmartActorIndex >= 0 && spinActorIndex >= 0 &&
                scubaActorIndex >= 0 && firstAidActorIndex >= 0 &&
                ownerTileActorIndex >= 0 &&
                seeTargetActorIndex >= 0 && notMovingActorIndex >= 0 &&
                movementBlockerIndex >= 0,
            "test sprites for Atomic target hitscan are created");

    BuildSprite closeRangeBlocker;
    closeRangeBlocker.position = { 600.0, 512.0, shortcutZ };
    closeRangeBlocker.sector = 0;
    closeRangeBlocker.status = 1;
    closeRangeBlocker.texture = 1;
    closeRangeBlocker.flags = 1;
    closeRangeBlocker.xRepeat = 2;
    closeRangeBlocker.yRepeat = 32;
    const std::int32_t closeRangeBlockerIndex = imports.sprites->Create(closeRangeBlocker);
    Require(closeRangeBlockerIndex >= 0, "short-range blocker sprite is created");

    BuildSprite ownerTileActor;
    ownerTileActor.position = { 1100.0, 1200.0, shooterZ };
    ownerTileActor.sector = 0;
    ownerTileActor.status = 1;
    ownerTileActor.texture = 108;
    ownerTileActor.extra = 40;
    ownerTileActor.owner = static_cast<std::int16_t>(actorIndex);
    ownerTileActor.xRepeat = 16;
    ownerTileActor.yRepeat = 32;
    const std::int32_t ownerTileActorIndex = imports.sprites->Create(ownerTileActor);

    BuildSprite seeTargetActor;
    seeTargetActor.position = { 1200.0, 1200.0, shooterZ };
    seeTargetActor.sector = 0;
    seeTargetActor.status = 1;
    seeTargetActor.texture = 109;
    seeTargetActor.extra = 40;
    seeTargetActor.xRepeat = 16;
    seeTargetActor.yRepeat = 32;
    const std::int32_t seeTargetActorIndex = imports.sprites->Create(seeTargetActor);

    BuildSprite notMovingActor;
    notMovingActor.position = { 1000.0, 1000.0, shooterZ };
    notMovingActor.sector = 0;
    notMovingActor.status = 1;
    notMovingActor.texture = 110;
    notMovingActor.extra = 40;
    notMovingActor.xRepeat = 16;
    notMovingActor.yRepeat = 32;
    notMovingActor.angle = 0;
    const std::int32_t notMovingActorIndex = imports.sprites->Create(notMovingActor);

    BuildSprite movementBlocker;
    movementBlocker.position = { 1220.0, 1000.0, shooterZ };
    movementBlocker.sector = 0;
    movementBlocker.status = 1;
    movementBlocker.texture = 1;
    movementBlocker.flags = 1;
    movementBlocker.clipDistance = 32;
    movementBlocker.xRepeat = 16;
    movementBlocker.yRepeat = 32;
    const std::int32_t movementBlockerIndex = imports.sprites->Create(movementBlocker);
    Require(ownerTileActorIndex >= 0 && seeTargetActorIndex >= 0 &&
                notMovingActorIndex >= 0 && movementBlockerIndex >= 0,
            "owner-tile, target-visibility and movement-collision fixture actors are created");

    BuildSprite respawnActor;
    respawnActor.position = { 2500.0, 1500.0, shooterZ };
    respawnActor.sector = 0;
    respawnActor.status = 1;
    respawnActor.texture = 107;
    respawnActor.extra = 40;
    respawnActor.hitag = 22;
    respawnActor.xRepeat = 16;
    respawnActor.yRepeat = 32;
    const std::int32_t respawnActorIndex = imports.sprites->Create(respawnActor);

    BuildSprite respawnMarker;
    respawnMarker.position = { 3000.0, 1500.0, shooterZ };
    respawnMarker.sector = 0;
    respawnMarker.status = 11;
    respawnMarker.texture = 200;
    respawnMarker.lotag = 22;
    respawnMarker.xRepeat = 32;
    respawnMarker.yRepeat = 32;
    const std::int32_t respawnMarkerIndex = imports.sprites->Create(respawnMarker);
    Require(respawnActorIndex >= 0 && respawnMarkerIndex >= 0,
            "respawn actor and status-11 marker sprites are created");

    BuildSprite edgeBlocker;
    edgeBlocker.position = { 850.0, 400.0, shortcutZ };
    edgeBlocker.sector = 0;
    edgeBlocker.status = 1;
    edgeBlocker.texture = 1;
    edgeBlocker.flags = 1;
    edgeBlocker.xRepeat = 2;
    edgeBlocker.yRepeat = 32;
    const std::int32_t edgeBlockerIndex = imports.sprites->Create(edgeBlocker);
    Require(edgeBlockerIndex >= 0, "distance-threshold blocker sprite is created");

    BuildSprite sideBlocker;
    sideBlocker.position = { 2200.0, 10.0, shooterZ - 42.0 * 256.0 + 2048.0 };
    sideBlocker.sector = 0;
    sideBlocker.status = 1;
    sideBlocker.texture = 1;
    sideBlocker.flags = 1;
    sideBlocker.xRepeat = 1;
    sideBlocker.yRepeat = 32;
    const std::int32_t sideBlockerIndex = imports.sprites->Create(sideBlocker);
    Require(sideBlockerIndex >= 0, "offset-ray blocker sprite is created");

    BuildSprite approachingWeapon;
    approachingWeapon.position = { 1500.0, 2500.0, shooterZ };
    approachingWeapon.sector = 0;
    approachingWeapon.status = 4;
    approachingWeapon.texture = 1;
    approachingWeapon.angle = 1024;
    approachingWeapon.owner = -1;
    const std::int32_t approachingWeaponIndex = imports.sprites->Create(approachingWeapon);

    BuildSprite recedingWeapon;
    recedingWeapon.position = { 3300.0, 2200.0, shooterZ };
    recedingWeapon.sector = 0;
    recedingWeapon.status = 4;
    recedingWeapon.texture = 1;
    recedingWeapon.angle = 0;
    recedingWeapon.owner = -1;
    const std::int32_t recedingWeaponIndex = imports.sprites->Create(recedingWeapon);
    Require(approachingWeaponIndex >= 0 && recedingWeaponIndex >= 0,
            "approaching and receding weapon sprites are created for ifbulletnear");

    BuildSprite *paletteSquishedActor = imports.sprites->Get(
        static_cast<std::size_t>(paletteSquishedActorIndex));
    Require(paletteSquishedActor != nullptr, "palette-sensitive squish actor is available");
    paletteSquishedActor->palette = 1;

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for CON actor test");
    Duke3DWeaponSystem heavyBombWeapons;
    Require(heavyBombWeapons.Initialize(imports, player, actors, nullptr, &sounds),
            "weapon system initializes for the dropped pipe-bomb pickup regression");
    heavyBombWeapons.SetHeavyBombPickupTile(runtime.GetDefineValue("HEAVYHBOMB"));
    Require(heavyBombWeapons.SetHeavyBombRespawnOptions(false,
                runtime.GetDefineValue("RESPAWNITEMTIME"),
                runtime.GetDefineValue("APLAYER"),
                runtime.GetDefineValue("RESPAWNMARKERRED"),
                runtime.GetDefineValue("RESPAWNMARKERYELLOW"),
                runtime.GetDefineValue("RESPAWNMARKERGREEN"),
                runtime.GetDefineValue("TRANSPORTERSTAR")),
            "runtime HEAVYHBOMB ownership uses the original APLAYER tile");
    const auto advanceRuntimePipeBombTic = [&heavyBombWeapons, &actors, &player]()
    {
        constexpr double ActorTic = 1.0 / 26.0;
        heavyBombWeapons.FixedUpdate(ActorTic);
        actors.FixedUpdate(ActorTic, player);
        heavyBombWeapons.UpdateHeavyBombPickups(ActorTic);
    };
    Require(runtime.BindGameplaySystems(actors, nullptr, &sounds, &error),
            "Pluto registers the CON actor system");

    const Duke3DSoundBank::NumberedSound *dukeGetSound =
        sounds.FindAliasDefinition("DUKE_GET");
    Require(dukeGetSound && dukeGetSound->number == 210,
            "the Atomic DUKE_GET alias resolves to its original numbered sound");

    const std::int32_t heavyBombPlayerIndex = player.GetPlayerSpriteIndex();
    const BuildSprite *heavyBombPlayerReference = imports.sprites->Get(
        static_cast<std::size_t>(heavyBombPlayerIndex));
    Require(heavyBombPlayerIndex >= 0 && heavyBombPlayerReference &&
                heavyBombPlayerReference->sector >= 0,
            "dropped pipe-bomb pickup has a valid local player sprite");
    const BuildSprite heavyBombPlayer = *heavyBombPlayerReference;
    const auto placeRuntimePipeBombOnFloor = [&imports](BuildSprite &sprite)
    {
        sprite.position.z = imports.geometry->GetFloorZ(
            sprite.sector, sprite.position.x, sprite.position.y) - 256.0;
    };
    BuildSprite droppedHeavyBomb;
    droppedHeavyBomb.position = { heavyBombPlayer.position.x + 96.0,
                                  heavyBombPlayer.position.y,
                                  heavyBombPlayer.position.z };
    droppedHeavyBomb.sector = heavyBombPlayer.sector;
    droppedHeavyBomb.status = 2;
    droppedHeavyBomb.clipDistance = 0;
    droppedHeavyBomb.texture = static_cast<std::int16_t>(
        runtime.GetDefineValue("HEAVYHBOMB"));
    droppedHeavyBomb.shade = -17;
    droppedHeavyBomb.xRepeat = 9;
    droppedHeavyBomb.yRepeat = 9;
    droppedHeavyBomb.yVelocity = 4;
    droppedHeavyBomb.flags = 257u;
    droppedHeavyBomb.owner = static_cast<std::int16_t>(heavyBombPlayerIndex);
    placeRuntimePipeBombOnFloor(droppedHeavyBomb);
    const std::int32_t droppedHeavyBombIndex = imports.sprites->Create(droppedHeavyBomb);
    Require(droppedHeavyBombIndex >= 0,
            "a player-owned HEAVYHBOMB sprite is created for pickup testing");
    const std::int32_t pipeBombAmmoBeforePickup =
        player.GetState().GetAmmo(Duke3DAmmo::PipeBombs);
    for (int tic = 0; tic < 8; ++tic)
        advanceRuntimePipeBombTic();
    const BuildSprite *youngHeavyBomb = imports.sprites->Get(
        static_cast<std::size_t>(droppedHeavyBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                pipeBombAmmoBeforePickup &&
                youngHeavyBomb && youngHeavyBomb->texture ==
                    runtime.GetDefineValue("HEAVYHBOMB"),
            "a dropped HEAVYHBOMB waits through its first eight actor updates");
    advanceRuntimePipeBombTic();
    const BuildSprite *collectedHeavyBomb = imports.sprites->Get(
        static_cast<std::size_t>(droppedHeavyBombIndex));
    Require(player.GetState().GetAmmo(Duke3DAmmo::PipeBombs) ==
                pipeBombAmmoBeforePickup + 1 &&
                collectedHeavyBomb && collectedHeavyBomb->texture == -1,
            "a dropped HEAVYHBOMB grants one pipe bomb on the ninth actor update");
    Require(sounds.HasActiveSpriteNumberedSound(dukeGetSound->number) &&
                sounds.HasActiveVoiceForOwner(heavyBombPlayerIndex),
            "collecting a dropped HEAVYHBOMB plays DUKE_GET from the player sprite");
    Require(player.GetState().GetMaximumHealth() == 150 &&
                player.GetState().GetStartingArmor() == 50,
            "gamestartup applies MAXPLAYERHEALTH and STARTARMORHEALTH");
    Require(player.GetState().GetMaximumAmmo(Duke3DAmmo::Bullets) == 120 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::Shells) == 50 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::Rockets) == 30 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::PipeBombs) == 25 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::ShrinkerCells) == 20 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::DevastatorRounds) == 30 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::TripMines) == 5 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::FreezerCells) == 40 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::ExpanderCells) == 50,
            "gamestartup applies Atomic's per-weapon ammunition capacities");
    player.GetMutableState().AddAmmo(Duke3DAmmo::Shells, 999);
    Require(player.GetState().GetAmmo(Duke3DAmmo::Shells) == 50,
            "weapon and CON ammo grants respect their Atomic maximum");
    player.GetMutableState().SetArmor(45);
    player.GetMutableState().AddArmor(20);
    Require(player.GetState().GetArmor() == 65,
            "Atomic armour awards cap at MAXPLAYERHEALTH rather than STARTARMORHEALTH");
    player.GetMutableState().AddHealth(100);
    Require(player.GetState().GetHealth() == 150,
            "Atomic MAXPLAYERHEALTH caps CON and pickup health awards");
    player.GetMutableState().StartNewGame();
    Require(player.GetState().GetHealth() == 150 &&
                player.GetState().GetStartingArmor() == 50 &&
                player.GetState().GetArmor() == 50 &&
                player.GetState().GetMaximumAmmo(Duke3DAmmo::Shells) == 50 &&
                player.GetState().GetAmmo(Duke3DAmmo::Shells) == 0,
            "starting a new game applies STARTARMORHEALTH, preserves limits and resets ammo");
    Duke3DPlayerState respawnLimits;
    respawnLimits.SetMaximumHealth(150);
    respawnLimits.SetStartingArmor(50);
    respawnLimits.PrepareRespawn();
    Require(respawnLimits.GetHealth() == 150,
            "Atomic respawn restores the configured MAXPLAYERHEALTH value");
    player.GetMutableState().SetArmor(0);
    player.Damage(50, Duke3DDamageType::Generic);
    Require(player.GetState().GetHealth() == 100,
            "the startup maximum test leaves the existing runtime fixture at its original health");
    Require(actors.IsActor(static_cast<std::size_t>(actorIndex)),
            "CON actor tile is recognized as an actor");
    Require(actors.IsActor(static_cast<std::size_t>(fallingConActorIndex)),
            "CON actor fall fixture is registered before its script starts");
    Require(!actors.IsFalling(static_cast<std::size_t>(fallingConActorIndex)),
            "script-controlled actors do not fall until their CON program executes fall");
    Require(actors.IsActor(static_cast<std::size_t>(respawnActorIndex)),
            "the respawn test actor is registered from its CON definition");
    Require(actors.IsActor(static_cast<std::size_t>(ownerTileActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(seeTargetActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(notMovingActorIndex)),
            "the owner-tile, visibility and movement test actors are registered");
    Require(actors.IsActor(static_cast<std::size_t>(stayPutActorIndex)) &&
                actors.IsBadGuy(static_cast<std::size_t>(stayPutActorIndex)),
            "symbolic enemystayput is retained as an enemy actor type");
    Require(actors.IsActor(static_cast<std::size_t>(rotfixedActorIndex)) &&
                !actors.IsBadGuy(static_cast<std::size_t>(rotfixedActorIndex)),
            "rotfixed useractors keep the original non-enemy actor classification");
    Require(actors.IsActor(static_cast<std::size_t>(holoInventoryActorIndex)),
            "HoloDuke inventory condition actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(bulletNearActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(bulletAwayActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(squishedActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(paletteSquishedActorIndex)),
            "projectile dodge and squish test actors are registered");
    Require(actors.IsBadGuy(static_cast<std::size_t>(respawnOptionActorIndex)),
            "useractor enemy type is classified for ifrespawn");
    Require(actors.IsActor(static_cast<std::size_t>(respawnInventoryActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(respawnItemActorIndex)),
            "inventory and ordinary pickup tiles can host independent ifrespawn fixtures");
    Require(actors.IsActor(static_cast<std::size_t>(hitSpaceActorIndex)),
            "ifhitspace fixture actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(ceilingSpaceActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(floorSpaceActorIndex)),
            "ceiling-space and floor-space condition actors are registered");
    Require(actors.IsActor(static_cast<std::size_t>(endGamePlayerActorIndex)),
            "ifp end-game condition actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(crouchConditionActorIndex)),
            "ifp crouch condition actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(soundOnceFirstActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(soundOnceSecondActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(soundSourceActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(soundStopActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(globalSoundActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(mikeSoundActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(soundOwnerConditionActorIndex)),
            "sound command fixture actors are registered");
    BuildSprite *mikeSoundSprite = imports.sprites->Get(
        static_cast<std::size_t>(mikeSoundActorIndex));
    Require(mikeSoundSprite != nullptr,
            "mikesnd fixture actor has a live sprite");
    mikeSoundSprite->yVelocity = 42;
    Require(actors.IsActor(static_cast<std::size_t>(quoteActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(missingQuoteActorIndex)),
            "quote command fixture actors are registered");
    Require(actors.IsActor(static_cast<std::size_t>(breakableActorIndex)),
            "CON breakable prop actor is registered with its weapon-hit script");
    Require(actors.IsActor(static_cast<std::size_t>(addWeaponActorIndex)),
            "CON addweapon fixture actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(dodgeMoveActorIndex)),
            "CON dodgebullet actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(furthestDirectionActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(fleeEnemyActorIndex)),
            "CON furthestdir and fleeenemy actors are registered");
    Require(actors.IsActor(static_cast<std::size_t>(facePlayerActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(facePlayerSlowActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(facePlayerSmartActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(spinActorIndex)),
            "CON face_player, face_player_slow, face_player_smart and spin actors are registered");
    Require(actors.IsActor(static_cast<std::size_t>(scubaActorIndex)),
            "CON scuba addinventory actor is registered");
    Require(actors.IsActor(static_cast<std::size_t>(firstAidActorIndex)),
            "CON first-aid addinventory actor is registered");

    runtime.FixedUpdate(1.0 / 26.0);
    const BuildSprite *dodgingActor = imports.sprites->Get(
        static_cast<std::size_t>(dodgeMoveActorIndex));
    Require(dodgingActor && (dodgingActor->angle == 512 || dodgingActor->angle == 1536),
            "Atomic dodgebullet turns away from a weapon travelling toward the actor");

    const BuildSprite *facePlayerBefore = imports.sprites->Get(
        static_cast<std::size_t>(facePlayerActorIndex));
    const BuildSprite *facePlayerSlowBefore = imports.sprites->Get(
        static_cast<std::size_t>(facePlayerSlowActorIndex));
    const BuildSprite *facePlayerSmartBefore = imports.sprites->Get(
        static_cast<std::size_t>(facePlayerSmartActorIndex));
    const BuildSprite *spinBefore = imports.sprites->Get(
        static_cast<std::size_t>(spinActorIndex));
    Require(facePlayerBefore && facePlayerSlowBefore &&
                facePlayerSmartBefore && spinBefore,
            "Atomic movement turn fixtures are available before the first tic");
    const auto expectedQuarterTurn = [&imports](const BuildSprite &source,
                                                 const BuildVector3 &target)
    {
        const std::int32_t goal = imports.geometry->GetAngle(
            static_cast<std::int32_t>(target.x - source.position.x),
            static_cast<std::int32_t>(target.y - source.position.y)) & 2047;
        std::int32_t difference = (goal - source.angle) & 2047;
        if (difference > 1023) difference -= 2048;
        const std::int32_t step = difference >= 0
            ? difference / 4 : -((-difference + 3) / 4);
        return (source.angle + (step > -8 && step < 0 ? 0 : step)) & 2047;
    };
    const std::int32_t expectedFacePlayerAngle = expectedQuarterTurn(
        *facePlayerBefore, world.camera.position);
    const std::int32_t expectedFacePlayerSlowAngle = (
        facePlayerSlowBefore->angle +
        (imports.geometry->GetAngle(
            static_cast<std::int32_t>(world.camera.position.x - facePlayerSlowBefore->position.x),
            static_cast<std::int32_t>(world.camera.position.y - facePlayerSlowBefore->position.y)) == facePlayerSlowBefore->angle
            ? 0
            : ((((imports.geometry->GetAngle(
                static_cast<std::int32_t>(world.camera.position.x - facePlayerSlowBefore->position.x),
                static_cast<std::int32_t>(world.camera.position.y - facePlayerSlowBefore->position.y)) -
                facePlayerSlowBefore->angle) & 2047) > 1023) ? -32 : 32))) & 2047;
    const BuildVector3 playerVelocity = player.GetHorizontalVelocity();
    const std::int32_t expectedFacePlayerSmartAngle = expectedQuarterTurn(
        *facePlayerSmartBefore,
        { world.camera.position.x + playerVelocity.x / 768.0,
          world.camera.position.y + playerVelocity.y / 768.0,
          world.camera.position.z });
    const std::int32_t expectedSpinAngle = (spinBefore->angle +
        static_cast<std::int32_t>(std::floor(
            std::sin(8.0 * 6.28318530717958647692 / 2048.0) * 256.0))) & 2047;
    Require(facePlayerActorIndex >= 0 && facePlayerSlowActorIndex >= 0,
            "Atomic movement turn actor indexes are valid");
    Require(imports.sprites->Get(static_cast<std::size_t>(facePlayerActorIndex))->angle ==
                expectedFacePlayerAngle &&
                imports.sprites->Get(static_cast<std::size_t>(facePlayerSlowActorIndex))->angle ==
                expectedFacePlayerSlowAngle &&
                imports.sprites->Get(static_cast<std::size_t>(facePlayerSmartActorIndex))->angle ==
                expectedFacePlayerSmartAngle &&
                imports.sprites->Get(static_cast<std::size_t>(spinActorIndex))->angle ==
                expectedSpinAngle,
            "Atomic face_player, face_player_slow, face_player_smart and spin use their original turn steps");

    for (int tic = 0; tic < 63; ++tic)
        runtime.FixedUpdate(1.0 / 26.0);
    const BuildSprite *furthestDirectionActor = imports.sprites->Get(
        static_cast<std::size_t>(furthestDirectionActorIndex));
    const BuildSprite *fleeEnemyActor = imports.sprites->Get(
        static_cast<std::size_t>(fleeEnemyActorIndex));
    Require(furthestDirectionActor && fleeEnemyActor &&
                furthestDirectionActor->angle == 1024 && fleeEnemyActor->angle == 1024 &&
                furthestDirectionActor->position.x < 3500.0 &&
                fleeEnemyActor->position.x < 3500.0,
            "Atomic furthestdir and fleeenemy choose the longer of the two opposite paths");
    Require(furthestDirectionActor->owner == player.GetPlayerSpriteIndex() &&
                fleeEnemyActor->owner == -1,
            "furthestdir records the player as owner while fleeenemy leaves ownership unchanged");
    Require(actors.ApplyDamage(static_cast<std::size_t>(breakableActorIndex), 40),
            "weapon damage reaches the script-controlled breakable prop");
    Require(actors.IsActor(static_cast<std::size_t>(breakableActorIndex)) &&
                actors.GetHealth(static_cast<std::size_t>(breakableActorIndex)) == 0,
            "a lethal hit leaves the prop available for its Atomic ifhitweapon script");
    const std::size_t breakableEffectStart = world.sprites.size();
    runtime.FixedUpdate(1.0 / 26.0);
    Require(!actors.IsActor(static_cast<std::size_t>(breakableActorIndex)),
            "the breakable prop runs its CON killit command after the weapon hit");
    const BuildSprite *removedBreakable = imports.sprites->Get(
        static_cast<std::size_t>(breakableActorIndex));
    Require(removedBreakable && removedBreakable->texture == -1 &&
                (removedBreakable->flags & 0x8000u) != 0,
            "CON killit keeps the removed actor hidden instead of writing back its stale sprite state");
    const std::size_t breakableDebrisCount = static_cast<std::size_t>(std::count_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(breakableEffectStart),
        world.sprites.end(),
        [breakableActorIndex](const BuildSprite &candidate)
        {
            return candidate.status == 5 && candidate.owner == breakableActorIndex &&
                candidate.texture >= 310 && candidate.texture <= 312;
        }));
    Require(breakableDebrisCount == 2,
            "Atomic ifhitweapon creates the requested debris before removing the prop");

    const auto setWeaponMode = [&runtime](std::int32_t mode)
    {
        std::map<std::string, std::int32_t> variables = runtime.GetVariables();
        variables["TEST_WEAPON_MODE"] = mode;
        return runtime.RestoreVariables(variables);
    };
    const std::int32_t shotgunAmmoBeforeScript = player.GetState().GetAmmo(Duke3DAmmo::Shells);
    Require(setWeaponMode(1), "CON addweapon test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(player.GetState().OwnsWeapon(Duke3DWeapon::Shotgun) &&
                player.GetState().GetCurrentWeapon() == Duke3DWeapon::Shotgun &&
                player.GetState().GetAmmo(Duke3DAmmo::Shells) == shotgunAmmoBeforeScript + 15,
            "CON addweapon unlocks, gives ammo and selects the requested weapon");
    Require(setWeaponMode(0), "CON addweapon test mode is disabled");
    player.GetMutableState().UnlockWeapon(Duke3DWeapon::RPG);
    Require(player.GetMutableState().SelectWeapon(Duke3DWeapon::RPG),
            "the tossweapon test selects the owned RPG");

    const BuildSprite *tossPlayerSpriteRef = imports.sprites->Get(
        static_cast<std::size_t>(player.GetPlayerSpriteIndex()));
    Require(tossPlayerSpriteRef != nullptr, "tossweapon test has a local player sprite");
    const BuildSprite tossPlayerSprite = *tossPlayerSpriteRef;
    BuildSprite tossWeaponActor;
    tossWeaponActor.position = { tossPlayerSprite.position.x + 128.0,
                                 tossPlayerSprite.position.y,
                                 tossPlayerSprite.position.z };
    tossWeaponActor.sector = tossPlayerSprite.sector;
    tossWeaponActor.status = 1;
    tossWeaponActor.texture = 146;
    tossWeaponActor.extra = 50;
    tossWeaponActor.xRepeat = 16;
    tossWeaponActor.yRepeat = 32;
    tossWeaponActor.yVelocity = 0;
    const std::int32_t tossWeaponActorIndex = imports.sprites->Create(tossWeaponActor);
    Require(tossWeaponActorIndex >= 0 &&
                actors.TrackActorSprite(static_cast<std::size_t>(tossWeaponActorIndex)),
            "tossweapon test actor is registered for player zero through yvel");

    const std::size_t tossWeaponSpriteStart = world.sprites.size();
    const std::int32_t playerSpriteIndex = player.GetPlayerSpriteIndex();
    std::int32_t spawnedRpgDropIndex = -1;
    std::int32_t spawnedRpgExplosionIndex = -1;
    const auto inspectTossWeaponResults = [&]()
    {
        for (std::size_t index = tossWeaponSpriteStart; index < world.sprites.size(); ++index)
        {
            const BuildSprite &candidate = world.sprites[index];
            if (candidate.owner != playerSpriteIndex) continue;
            if (candidate.texture == rpgPickupTile && candidate.status == 1 &&
                spawnedRpgDropIndex < 0)
                spawnedRpgDropIndex = static_cast<std::int32_t>(index);
            else if (candidate.texture == 360 && candidate.status == 5 &&
                     spawnedRpgExplosionIndex < 0)
                spawnedRpgExplosionIndex = static_cast<std::int32_t>(index);
        }
    };
    for (int attempt = 0; attempt < 64 && spawnedRpgDropIndex < 0; ++attempt)
    {
        std::map<std::string, std::int32_t> tossWeaponMode = runtime.GetVariables();
        tossWeaponMode["TEST_TOSSWEAPON_MODE"] = 1;
        Require(runtime.RestoreVariables(tossWeaponMode),
                "CON tossweapon drop test mode is enabled");
        runtime.FixedUpdate(1.0 / 26.0);
        inspectTossWeaponResults();
    }
    Require(spawnedRpgDropIndex >= 0,
            "Atomic tossweapon creates the CON-defined RPG pickup alternative");
    Require(actors.IsActor(static_cast<std::size_t>(spawnedRpgDropIndex)) &&
                !actors.IsFalling(static_cast<std::size_t>(spawnedRpgDropIndex)),
            "a newly tossed RPG is registered but waits for the next actor tic");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.IsFalling(static_cast<std::size_t>(spawnedRpgDropIndex)),
            "the dropped RPG executes its CON fall command on the next actor tic");
    for (int attempt = 0; attempt < 64 && spawnedRpgExplosionIndex < 0; ++attempt)
    {
        std::map<std::string, std::int32_t> tossWeaponMode = runtime.GetVariables();
        tossWeaponMode["TEST_TOSSWEAPON_MODE"] = 1;
        Require(runtime.RestoreVariables(tossWeaponMode),
                "CON tossweapon explosion test mode is enabled");
        runtime.FixedUpdate(1.0 / 26.0);
        inspectTossWeaponResults();
    }
    Require(spawnedRpgExplosionIndex >= 0,
            "Atomic tossweapon creates the RPG explosion alternative");
    const BuildSprite *spawnedRpgExplosion = imports.sprites->Get(
        static_cast<std::size_t>(spawnedRpgExplosionIndex));
    const double tossExplosionFloor = imports.geometry->GetFloorZ(
        tossPlayerSprite.sector, tossPlayerSprite.position.x, tossPlayerSprite.position.y);
    Require(spawnedRpgExplosion &&
                std::abs(spawnedRpgExplosion->position.z -
                    std::min(tossPlayerSprite.position.z, tossExplosionFloor - 12.0 * 256.0)) < 0.01 &&
                spawnedRpgExplosion->xRepeat == 48 && spawnedRpgExplosion->yRepeat == 48 &&
                spawnedRpgExplosion->shade == -127 &&
                (spawnedRpgExplosion->flags & 128u) != 0 &&
                spawnedRpgExplosion->clipDistance == 0,
            "tossweapon clamps RPG explosions above the floor and uses Atomic explosion presentation");
    const BuildSprite *spawnedRpgDrop = imports.sprites->Get(
        static_cast<std::size_t>(spawnedRpgDropIndex));
    Require(spawnedRpgDrop && spawnedRpgDrop->sector == tossPlayerSprite.sector &&
                spawnedRpgDrop->position.x == tossPlayerSprite.position.x &&
                spawnedRpgDrop->position.y == tossPlayerSprite.position.y &&
                std::abs(spawnedRpgDrop->position.z -
                    (tossPlayerSprite.position.z - 32.0 * 256.0)) < 0.01 &&
                spawnedRpgDrop->xRepeat == 32 && spawnedRpgDrop->yRepeat == 32 &&
                (spawnedRpgDrop->flags & ~4u) == 0 &&
                spawnedRpgDrop->clipDistance == 0,
            "tossweapon preserves the original RPG pickup size, cstat and clip distance");

    const double droppedRpgFloor = imports.geometry->GetFloorZ(
        spawnedRpgDrop->sector, spawnedRpgDrop->position.x, spawnedRpgDrop->position.y);
    const std::int32_t rocketsBeforeTossPickup =
        player.GetState().GetAmmo(Duke3DAmmo::Rockets);
    for (int tic = 0; tic < 120; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *landedRpgDrop = imports.sprites->Get(
        static_cast<std::size_t>(spawnedRpgDropIndex));
    Require(landedRpgDrop && landedRpgDrop->zVelocity == 0 &&
                std::abs(landedRpgDrop->position.z - droppedRpgFloor) <= 1024.0,
            "the CON-defined dropped RPG falls and settles through loose-sprite gravity");
    std::size_t collectedTossedRpgs = 0;
    for (int tic = 0; tic < 6; ++tic)
        collectedTossedRpgs += tossedPickups.FixedUpdate(player, 1.0 / 26.0);
    Require(collectedTossedRpgs == 1 && landedRpgDrop->texture == -1 &&
                player.GetState().OwnsWeapon(Duke3DWeapon::RPG) &&
                player.GetState().GetCurrentWeapon() == Duke3DWeapon::RPG &&
                player.GetState().GetAmmo(Duke3DAmmo::Rockets) ==
                    rocketsBeforeTossPickup + 5,
            "the landed CON-defined RPG is collected for Atomic ammo through the normal pickup path");

    BuildSprite pipeBombPickup;
    pipeBombPickup.position = {
        world.camera.position.x + 96.0,
        world.camera.position.y,
        world.camera.position.z + 40.0 * 256.0
    };
    pipeBombPickup.sector = world.camera.sector;
    pipeBombPickup.status = 2;
    pipeBombPickup.clipDistance = 0;
    pipeBombPickup.texture = static_cast<std::int16_t>(
        runtime.GetDefineValue("HEAVYHBOMB"));
    pipeBombPickup.shade = -17;
    pipeBombPickup.xRepeat = 9;
    pipeBombPickup.yRepeat = 9;
    pipeBombPickup.yVelocity = 4;
    pipeBombPickup.flags = 257u;
    pipeBombPickup.owner = -1;
    placeRuntimePipeBombOnFloor(pipeBombPickup);
    const std::int32_t pipeBombPickupIndex = imports.sprites->Create(pipeBombPickup);
    Require(pipeBombPickupIndex >= 0 && pipeBombPickup.texture == 362,
            "native status-two HEAVYHBOMB is available for its dedicated actor regression");
    std::size_t genericPipeBombCollections = 0;
    for (int tic = 0; tic < 6; ++tic)
        genericPipeBombCollections += tossedPickups.FixedUpdate(player, 1.0 / 26.0);
    const BuildSprite *unhandledPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(pipeBombPickupIndex));
    Require(genericPipeBombCollections == 0 && unhandledPipeBomb &&
                unhandledPipeBomb->texture == pipeBombPickup.texture,
            "HEAVYHBOMB is not consumed through generic weapon pickup rules");

    player.GetMutableState().UnlockWeapon(Duke3DWeapon::Shrinker);
    Require(player.GetMutableState().SelectWeapon(Duke3DWeapon::Expander),
            "the Atomic Grow weapon slot is selectable after unlocking the Shrinker");
    const std::size_t expanderDropStart = world.sprites.size();
    for (int attempt = 0; attempt < 64; ++attempt)
    {
        std::map<std::string, std::int32_t> expanderTossMode = runtime.GetVariables();
        expanderTossMode["TEST_TOSSWEAPON_MODE"] = 1;
        Require(runtime.RestoreVariables(expanderTossMode),
                "CON Expander toss test mode is enabled");
        runtime.FixedUpdate(1.0 / 26.0);
    }
    const auto spawnedExpanderDrop = std::find_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(expanderDropStart),
        world.sprites.end(),
        [playerSpriteIndex = player.GetPlayerSpriteIndex()](const BuildSprite &candidate)
        {
            return candidate.owner == playerSpriteIndex && candidate.texture == 361 &&
                candidate.status == 1;
        });
    Require(spawnedExpanderDrop != world.sprites.end(),
            "Atomic Grow weapon slot 11 drops the shared Shrinker/Expander pickup sprite");

    player.GetMutableState().UnlockWeapon(Duke3DWeapon::PipeBomb);
    Require(player.GetMutableState().SelectWeapon(Duke3DWeapon::PipeBomb),
            "the pipe-bomb slot can be selected for its tossweapon spawn test");
    const std::size_t pipeBombDropStart = world.sprites.size();
    std::int32_t spawnedPipeBombDropIndex = -1;
    const std::int32_t heavyBombTile = runtime.GetDefineValue("HEAVYHBOMB");
    for (int attempt = 0; attempt < 64 && spawnedPipeBombDropIndex < 0; ++attempt)
    {
        std::map<std::string, std::int32_t> pipeBombTossMode = runtime.GetVariables();
        pipeBombTossMode["TEST_TOSSWEAPON_MODE"] = 1;
        Require(runtime.RestoreVariables(pipeBombTossMode),
                "CON pipe-bomb toss test mode is enabled");
        runtime.FixedUpdate(1.0 / 26.0);
        for (std::size_t index = pipeBombDropStart; index < world.sprites.size(); ++index)
        {
            const BuildSprite &candidate = world.sprites[index];
            if (candidate.owner == player.GetPlayerSpriteIndex() &&
                candidate.texture == heavyBombTile && candidate.status == 2)
            {
                spawnedPipeBombDropIndex = static_cast<std::int32_t>(index);
                break;
            }
        }
    }
    Require(spawnedPipeBombDropIndex >= 0,
            "tossweapon creates the native HEAVYHBOMB actor for the pipe-bomb slot");
    const BuildSprite *spawnedPipeBombDrop = imports.sprites->Get(
        static_cast<std::size_t>(spawnedPipeBombDropIndex));
    Require(spawnedPipeBombDrop &&
                spawnedPipeBombDrop->position.x == tossPlayerSprite.position.x &&
                spawnedPipeBombDrop->position.y == tossPlayerSprite.position.y &&
                spawnedPipeBombDrop->position.z == tossPlayerSprite.position.z &&
                spawnedPipeBombDrop->xRepeat == 9 && spawnedPipeBombDrop->yRepeat == 9 &&
                spawnedPipeBombDrop->yVelocity == 4 && spawnedPipeBombDrop->shade == -17 &&
                spawnedPipeBombDrop->flags == 257u &&
                spawnedPipeBombDrop->clipDistance == 0,
            "tossweapon uses Atomic's native HEAVYHBOMB spawn position, size and actor fields");

    const std::size_t pipeBombExplosionStart = world.sprites.size();
    std::int32_t spawnedPipeBombExplosionIndex = -1;
    for (int attempt = 0; attempt < 64 && spawnedPipeBombExplosionIndex < 0; ++attempt)
    {
        std::map<std::string, std::int32_t> pipeBombExplosionMode = runtime.GetVariables();
        pipeBombExplosionMode["TEST_TOSSWEAPON_MODE"] = 1;
        Require(runtime.RestoreVariables(pipeBombExplosionMode),
                "CON pipe-bomb explosion test mode is enabled");
        runtime.FixedUpdate(1.0 / 26.0);
        for (std::size_t index = pipeBombExplosionStart;
             index < world.sprites.size(); ++index)
        {
            const BuildSprite &candidate = world.sprites[index];
            if (candidate.owner == player.GetPlayerSpriteIndex() &&
                candidate.texture == 360 && candidate.status == 5)
            {
                spawnedPipeBombExplosionIndex = static_cast<std::int32_t>(index);
                break;
            }
        }
    }
    Require(spawnedPipeBombExplosionIndex >= 0,
            "Atomic tossweapon creates the pipe-bomb explosion alternative");
    const BuildSprite *spawnedPipeBombExplosion = imports.sprites->Get(
        static_cast<std::size_t>(spawnedPipeBombExplosionIndex));
    const double pipeBombExplosionFloor = imports.geometry->GetFloorZ(
        tossPlayerSprite.sector, tossPlayerSprite.position.x, tossPlayerSprite.position.y);
    Require(spawnedPipeBombExplosion &&
                std::abs(spawnedPipeBombExplosion->position.z -
                    std::min(tossPlayerSprite.position.z,
                             pipeBombExplosionFloor - 12.0 * 256.0)) < 0.01 &&
                spawnedPipeBombExplosion->xRepeat == 48 &&
                spawnedPipeBombExplosion->yRepeat == 48 &&
                spawnedPipeBombExplosion->shade == -127 &&
                (spawnedPipeBombExplosion->flags & 128u) != 0 &&
                spawnedPipeBombExplosion->clipDistance == 0,
            "pipe-bomb tossweapon explosion uses the same Atomic floor and presentation rules");
    player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol);

    const auto setScubaMode = [&runtime](std::int32_t mode)
    {
        std::map<std::string, std::int32_t> variables = runtime.GetVariables();
        variables["TEST_SCUBA_MODE"] = mode;
        return runtime.RestoreVariables(variables);
    };
    Require(setScubaMode(1), "CON scuba inventory test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(std::abs(player.GetState().GetScubaRemaining() * 26.0 - 6400.0) < 0.01,
            "Atomic addinventory preserves the full 6400-tic AIRTANK supply");
    Require(setScubaMode(0), "CON scuba inventory test mode is disabled");
    player.GetMutableState().SetScubaRemaining(0.0);

    const auto setFirstAidMode = [&runtime](std::int32_t mode)
    {
        std::map<std::string, std::int32_t> variables = runtime.GetVariables();
        variables["TEST_FIRSTAID_MODE"] = mode;
        return runtime.RestoreVariables(variables);
    };
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 20);
    Require(setFirstAidMode(1), "CON first-aid inventory test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 75,
            "Atomic addinventory 9 assigns FIRSTAID_AMOUNT instead of adding a charge");
    Require(setFirstAidMode(2), "CON first-aid clearing mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 0,
            "Atomic addinventory 9 can clear the first-aid reserve");
    Require(setFirstAidMode(0), "CON first-aid test mode is disabled");

    const auto setSoundMode = [&runtime](std::int32_t mode)
    {
        std::map<std::string, std::int32_t> variables = runtime.GetVariables();
        variables["TEST_SOUND_MODE"] = mode;
        return runtime.RestoreVariables(variables);
    };

    Require(setSoundMode(1), "soundonce test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                !sounds.HasActiveVoiceForOwner(soundOnceSecondActorIndex) &&
                sounds.HasActiveNumberedSound(42),
            "soundonce blocks a second actor while the numbered sound is already active");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(!sounds.HasActiveVoiceForOwner(soundOnceSecondActorIndex),
            "soundonce stays suppressed while any voice with that number is active");
    Require(sounds.StopNumbered(42), "the active soundonce voice can be stopped");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                !sounds.HasActiveVoiceForOwner(soundOnceSecondActorIndex),
            "soundonce can play again after the previous numbered voice ends");
    sounds.StopAllSounds();

    Require(setSoundMode(2), "ordinary sound test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundSourceActorIndex),
            "sound attaches the numbered voice to its calling actor");
    Require(setSoundMode(3), "stopsound test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(!sounds.HasActiveNumberedSound(42),
            "stopsound stops the latest numbered voice even when another actor owns it");
    sounds.StopAllSounds();

    Require(setSoundMode(4), "globalsound test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(player.GetPlayerSpriteIndex()),
            "globalsound attaches its numbered voice to the player sprite");
    sounds.StopAllSounds();

    const BuildSprite *mikeSoundSource = imports.sprites->Get(
        static_cast<std::size_t>(soundSourceActorIndex));
    Require(mikeSoundSource && sounds.PlayNumberedAt(
                42, mikeSoundSource->position, mikeSoundSource->sector, {},
                false, soundSourceActorIndex) > 0,
            "mikesnd test begins with the numbered sound owned by another actor");
    Require(setSoundMode(6), "mikesnd test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundSourceActorIndex) &&
                !sounds.HasActiveVoiceForOwner(mikeSoundActorIndex),
            "mikesnd waits while another actor occupies the numbered SoundOwner slots");
    Require(sounds.StopNumberedFromOwner(42, soundSourceActorIndex),
            "the other actor requests a stop for its numbered sound");
    Require(sounds.HasActiveSpriteNumberedSound(42),
            "stopenvsound keeps its SoundOwner count until the mixer callback arrives");
    Require(imports.audio != nullptr,
            "mikesnd test has access to the engine audio update");
    imports.audio->Update();
    Require(!sounds.HasActiveSpriteNumberedSound(42),
            "the mixer completion callback releases the stopped SoundOwner slot");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(mikeSoundActorIndex) &&
                sounds.HasActiveSpriteNumberedSound(42),
            "mikesnd plays the sound from sprite yvel after the owner count reaches zero");
    sounds.StopAllSounds();
    Require(setSoundMode(0), "mikesnd test mode is disabled");

    const BuildSprite *otherSoundOwner = imports.sprites->Get(
        static_cast<std::size_t>(soundOnceFirstActorIndex));
    Require(otherSoundOwner && sounds.PlayNumberedAt(
                42, otherSoundOwner->position, otherSoundOwner->sector, {},
                false, soundOnceFirstActorIndex) > 0,
            "a different actor starts a numbered sound before ifnosounds is evaluated");
    Require(setSoundMode(5), "ifnosounds owner test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex) &&
                !sounds.HasFirstSpriteOwnerForActor(soundOwnerConditionActorIndex) &&
                actors.GetHealth(static_cast<std::size_t>(soundOwnerConditionActorIndex)) == 29,
            "ifnosounds checks the first SoundOwner slot and ignores a later owner");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(soundOwnerConditionActorIndex)) == 29 &&
                sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex),
            "the first owner's SoundOwner slot remains first while the later actor repeats its sound");
    Require(sounds.StopNumberedFromOwner(42, soundOwnerConditionActorIndex) &&
                sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                !sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex),
            "stopping a later owner's voice leaves the first owner slot unchanged");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(soundOwnerConditionActorIndex)) == 29 &&
                sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex),
            "the later owner can restart while the original first slot remains");

    Require(sounds.StopNumberedFromOwner(42, soundOnceFirstActorIndex) &&
                !sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex) &&
                sounds.HasActiveSpriteNumberedSound(42),
            "a non-final SoundOwner completion clears the last slot but leaves slot zero unchanged");
    Require(sounds.StopLatestSpriteNumbered(42) &&
                sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                !sounds.HasActiveSpriteNumberedSound(42) &&
                !sounds.HasFirstSpriteOwnerForActor(soundOnceFirstActorIndex),
            "stopsound follows the final slot even when it still names an ended voice");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(soundOwnerConditionActorIndex)) == 29 &&
                sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasFirstSpriteOwnerForActor(soundOwnerConditionActorIndex) &&
                sounds.HasActiveSpriteNumberedSound(42),
            "the calling actor becomes the new first owner after the old SoundOwner count reaches zero");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(soundOwnerConditionActorIndex)) == 13 &&
                sounds.HasFirstSpriteOwnerForActor(soundOwnerConditionActorIndex),
            "ifnosounds becomes false when the caller owns SoundOwner slot zero");

    Require(setSoundMode(1), "soundonce is re-enabled after the owner slots were emptied");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(sounds.HasActiveVoiceForOwner(soundOwnerConditionActorIndex) &&
                sounds.HasActiveVoiceForOwner(soundOnceFirstActorIndex) &&
                !sounds.HasActiveVoiceForOwner(soundOnceSecondActorIndex) &&
                sounds.HasActiveSpriteNumberedSound(42),
            "soundonce follows the zero SoundOwner count even while an orphaned mixer voice is still audible");
    sounds.StopAllSounds();
    Require(setSoundMode(0), "numbered sound test actors are returned to idle");

    const auto setQuoteMode = [&runtime](std::int32_t mode)
    {
        std::map<std::string, std::int32_t> variables = runtime.GetVariables();
        variables["TEST_QUOTE_MODE"] = mode;
        return runtime.RestoreVariables(variables);
    };
    Require(setQuoteMode(5), "defined quote test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "TEST QUOTE",
            "quote resolves the requested definequote text instead of displaying its numeric ID");
    Require(setQuoteMode(7), "protected kill quote test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "KILL PRIORITY",
            "CON quote 115 displays the original kill-priority message");
    Require(setQuoteMode(8), "ordinary quote attempts to replace the protected kill quote");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "KILL PRIORITY",
            "ordinary CON quotes cannot replace active quote 115");
    Require(setQuoteMode(9), "protected death quote test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "DEATH PRIORITY",
            "quote 116 can replace quote 115 while both use the protected priority");
    Require(setQuoteMode(10), "ordinary quote attempts to replace the protected death quote");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "DEATH PRIORITY",
            "ordinary CON quotes cannot replace active quote 116");
    runtime.ClearQuotePriority();
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "TEST QUOTE",
            "ordinary CON quotes can replace the protected quote after its display timer expires");
    runtime.SetMessage("Keep this message");
    Require(setQuoteMode(6), "missing quote test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "Keep this message",
            "an undefined quote ID does not replace the current message with a number");
    Require(setQuoteMode(0), "quote test actors are returned to idle");
    const std::uint32_t messageSerialBeforeDisable = runtime.GetMessageSerial();
    runtime.SetMessagesEnabled(false);
    Require(setQuoteMode(5), "disabled CON quote test mode is enabled");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(runtime.GetMessage() == "Keep this message" &&
                runtime.GetMessageSerial() == messageSerialBeforeDisable,
            "disabled FTA messages ignore CON quote commands");
    runtime.SetMessage("This quote is suppressed");
    Require(runtime.GetMessage() == "Keep this message" &&
                runtime.GetMessageSerial() == messageSerialBeforeDisable,
            "disabled FTA messages ignore ordinary message requests");
    runtime.SetMessage("MESSAGES: OFF", true);
    Require(runtime.GetMessage() == "MESSAGES: OFF" &&
                runtime.GetMessageSerial() == messageSerialBeforeDisable + 1,
            "the F8 disabled confirmation can bypass the message filter");
    runtime.SetMessagesEnabled(true);
    runtime.SetMessage("MESSAGES: ON");
    Require(runtime.AreMessagesEnabled() && runtime.GetMessage() == "MESSAGES: ON",
            "reenabling FTA messages restores normal CON quote delivery");
    runtime.SetMessage("Pluto is running");

    player.Damage(10, Duke3DDamageType::Generic);
    runtime.SetMonstersOff(true);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(player.GetState().GetHealth() == 95,
            "addphealth restores player health using the native player state");
    BuildInputEvent jumpForCrouchTest;
    jumpForCrouchTest.type = BuildInputEventType::KeyDown;
    jumpForCrouchTest.key = BuildKey::Space;
    player.HandleInput(jumpForCrouchTest);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(crouchConditionActorIndex)) == 13,
            "Atomic ifp bit 8 does not treat jump input as crouching");
    BuildInputEvent jumpForCrouchRelease = jumpForCrouchTest;
    jumpForCrouchRelease.type = BuildInputEventType::KeyUp;
    player.HandleInput(jumpForCrouchRelease);
    BuildInputEvent crouchForConditionTest;
    crouchForConditionTest.type = BuildInputEventType::KeyDown;
    crouchForConditionTest.key = BuildKey::LeftControl;
    player.HandleInput(crouchForConditionTest);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(crouchConditionActorIndex)) == 29,
            "Atomic ifp bit 8 matches grounded crouch input");
    BuildInputEvent crouchForConditionRelease = crouchForConditionTest;
    crouchForConditionRelease.type = BuildInputEventType::KeyUp;
    player.HandleInput(crouchForConditionRelease);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(crouchConditionActorIndex)) == 13,
            "Atomic ifp bit 8 stops matching after crouch input is released");
    runtime.SetRespawnOptions(true, false, false);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(respawnOptionActorIndex)) == 29,
            "ifrespawn selects the respawn-monsters option for enemy actor types");
    runtime.SetRespawnOptions(false, false, false);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(respawnOptionActorIndex)) == 13,
            "ifrespawn returns false when the relevant respawn option is disabled");

    runtime.SetRespawnOptions(false, false, true);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(respawnInventoryActorIndex)) == 29 &&
                actors.GetHealth(static_cast<std::size_t>(respawnItemActorIndex)) == 13,
            "Atomic inventory() tiles use respawn_inventory while ordinary items do not");
    runtime.SetRespawnOptions(false, true, false);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(respawnInventoryActorIndex)) == 13 &&
                actors.GetHealth(static_cast<std::size_t>(respawnItemActorIndex)) == 29,
            "non-inventory tiles use respawn_items independently of respawn_inventory");
    runtime.SetRespawnOptions(false, false, false);

    world.sectors[0].ceilingPalette = 0;
    world.sectors[0].ceilingTexture = 500;
    world.sectors[0].floorTexture = 501;
    world.sectors[0].ceilingFlags = 1;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(ceilingSpaceActorIndex)) == 29 &&
                actors.GetHealth(static_cast<std::size_t>(floorSpaceActorIndex)) == 13,
            "ifinspace requires ceiling parallax, zero ceiling palette and an Atomic space sky tile");
    world.sectors[0].ceilingTexture = 1;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(ceilingSpaceActorIndex)) == 13,
            "ifinspace rejects ceiling parallax when the ceiling texture is not a space sky");

    world.sectors[0].ceilingFlags = 0;
    world.sectors[0].floorFlags = 1;
    world.sectors[0].floorTexture = 501;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(floorSpaceActorIndex)) == 29,
            "ifinouterspace requires floor parallax and an Atomic space sky tile");
    world.sectors[0].ceilingPalette = 1;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(floorSpaceActorIndex)) == 13,
            "ifinouterspace rejects a space floor when the ceiling palette is nonzero");
    world.sectors[0].ceilingPalette = 0;
    world.sectors[0].floorFlags = 0;
    world.sectors[0].floorTexture = 0;

    player.SetEndGameTimer(2);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(endGamePlayerActorIndex)) == 13,
            "ifp bit 16384 is false while endofgame has a remaining countdown");
    player.FixedUpdate(1.0 / 26.0);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(endGamePlayerActorIndex)) == 13,
            "ifp bit 16384 remains false until the end-game countdown expires");
    player.FixedUpdate(1.0 / 26.0);
    Require(player.ConsumeEndGameRequest(),
            "ifp test consumes the end-of-game request after the final tic");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(endGamePlayerActorIndex)) == 29,
            "ifp bit 16384 becomes true when the end-game countdown is zero");

    BuildInputEvent useDown;
    useDown.type = BuildInputEventType::KeyDown;
    useDown.key = BuildKey::E;
    player.HandleInput(useDown);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(hitSpaceActorIndex)) == 29,
            "ifhitspace follows the held open/use action");
    BuildInputEvent useUp;
    useUp.type = BuildInputEventType::KeyUp;
    useUp.key = BuildKey::E;
    player.HandleInput(useUp);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(hitSpaceActorIndex)) == 13,
            "ifhitspace clears when the open/use action is released");

    BuildDmoInput dmoUse;
    dmoUse.bits = 1u << 29;
    player.ApplyLegacyDmoTic(dmoUse);
    Require(player.IsUseHeld(),
            "legacy DMO bit twenty-nine maps to the held CON use action");
    dmoUse.bits = 0;
    player.ApplyLegacyDmoTic(dmoUse);
    Require(!player.IsUseHeld(),
            "legacy DMO release clears the CON use action");

    const BuildSprite *respawnMarkerAfterUse = imports.sprites->Get(
        static_cast<std::size_t>(respawnMarkerIndex));
    bool transporterStarCreated = false;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite *candidate = imports.sprites->Get(index);
        if (candidate && candidate->status == 0 && candidate->texture == 201 &&
            candidate->owner == respawnMarkerIndex &&
            std::abs(candidate->position.z - (respawnMarker.position.z - 32.0 * 256.0)) < 1.0)
            transporterStarCreated = true;
    }
    Require(!transporterStarCreated && respawnMarkerAfterUse &&
                respawnMarkerAfterUse->extra != 54,
            "monsters_off prevents respawnhitag from consuming markers or creating transporter stars");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Bullets) == 58 &&
                player.GetState().OwnsWeapon(Duke3DWeapon::Shotgun) &&
                player.GetState().GetAmmo(Duke3DAmmo::Shells) == 5,
            "addammo and addweapon update ammunition and weapon ownership");
    Require(actors.GetHealth(static_cast<std::size_t>(actorIndex)) == 19,
            "Atomic action frames and ifactioncount advance before the actor script runs");
    Require(actors.GetHealth(static_cast<std::size_t>(closeShooterIndex)) == 29,
            "ifcanshoottarget succeeds at the 1024-unit findplayer limit despite a blocker");
    Require(actors.GetHealth(static_cast<std::size_t>(edgeShooterIndex)) == 13,
            "the original Manhattan findplayer distance prevents a false short-range shortcut");
    Require(actors.GetHealth(static_cast<std::size_t>(playerDistanceLessIndex)) == 13,
            "ifpdistl uses the original Manhattan and vertical findplayer distance");
    Require(actors.GetHealth(static_cast<std::size_t>(playerDistanceGreaterIndex)) == 29,
            "ifpdistg uses the same original findplayer distance");
    Require(actors.GetHealth(static_cast<std::size_t>(ownerTileActorIndex)) == 29,
            "ifwasweapon compares the original owner sprite tile, not the AI name");
    Require(actors.GetHealth(static_cast<std::size_t>(seeTargetActorIndex)) == 28,
            "ifcanseetarget traces from the actor's randomized source height to the player");
    Require(actors.GetHealth(static_cast<std::size_t>(bulletNearActorIndex)) == 29 &&
                actors.GetHealth(static_cast<std::size_t>(bulletAwayActorIndex)) == 13,
            "ifbulletnear only reacts to a status-four weapon travelling toward the actor along its facing direction");
    const BuildSprite *dodgingActor = imports.sprites->Get(
        static_cast<std::size_t>(bulletNearActorIndex));
    const BuildSprite *nonDodgingActor = imports.sprites->Get(
        static_cast<std::size_t>(bulletAwayActorIndex));
    Require(dodgingActor && dodgingActor->angle != 0 &&
                nonDodgingActor && nonDodgingActor->angle == 0,
            "ifbulletnear applies the original randomized 512-to-1536 degree dodge turn");
    Require(actors.GetHealth(static_cast<std::size_t>(variableActorIndex)) == 18 &&
                actors.GetHealth(static_cast<std::size_t>(stayPutActorIndex)) == 18,
            "gamevars, per-actor variables, array commands and variable conditions execute");
    Require(actors.GetHealth(static_cast<std::size_t>(holoInventoryActorIndex)) == 30 &&
                player.GetState().GetHoloDukeAmount() == 52,
            "ifpinventory uses Atomic's not-equal comparison for the stored HoloDuke timer");
    const std::size_t spritesBeforeEffects = world.sprites.size();
    Require(runtime.RestoreVariables({ { "TEST_EFFECTS_START", 1 } }),
            "test enables original CON effect commands");
    runtime.FixedUpdate(1.0 / 26.0);
    const auto countEffects = [&world, spritesBeforeEffects](
        std::int32_t tile, std::int16_t status)
    {
        return static_cast<std::size_t>(std::count_if(
            world.sprites.begin() + static_cast<std::ptrdiff_t>(spritesBeforeEffects),
            world.sprites.end(),
            [tile, status](const BuildSprite &candidate)
            {
                return candidate.texture == tile && candidate.status == status;
            }));
    };
    Require(countEffects(300, 5) == 2 &&
                countEffects(310, 5) + countEffects(311, 5) +
                    countEffects(312, 5) == 2,
            "CON debris creates status-five fragments with the blimp scrap tile exception");
    Require(countEffects(320, 5) == 2 && countEffects(330, 5) == 2 &&
                countEffects(331, 5) == 2 && countEffects(332, 5) == 2 &&
                countEffects(341, 5) + countEffects(342, 5) == 2,
            "CON guts, money, mail, paper and glass commands create status-five sprites");
    Require(player.GetTipTimer() == 26 && player.IsPstomping(),
            "CON tip and pstomp start their original player action timers");
    bool foundBlimpWeaponMapping = false;
    for (std::size_t index = spritesBeforeEffects; index < world.sprites.size(); ++index)
    {
        const BuildSprite &candidate = world.sprites[index];
        if (candidate.status == 5 && candidate.texture == 300 &&
            (candidate.yVelocity == 350 || candidate.yVelocity == 351))
            foundBlimpWeaponMapping = true;
    }
    Require(foundBlimpWeaponMapping,
            "blimp scrap stores the matching original weapon/ammo sprite tile in yvel");
    Require(player.GetState().GetSteroidsRemaining() == 2.0,
            "addinventory stores steroids as the original timer duration for ifpinventory");
    Require(std::abs(player.GetPaletteFlashAlpha() - (154.0f / 256.0f)) < 0.001f &&
                player.GetPaletteFlashRed() == 5 &&
                player.GetPaletteFlashGreen() == 64 &&
                player.GetPaletteFlashBlue() == 5,
            "palfrom retains its timer fade amount and raw RGB tint bytes");
    player.FixedUpdate(1.0 / 26.0);
    Require(std::abs(player.GetPaletteFlashAlpha() - (153.0f / 256.0f)) < 0.001f,
            "the palfrom timer drops by exactly one unit on a 26 Hz player tic");
    BuildViewSystem *view = engine.GetExports().view;
    const std::size_t pendingOverlays = view->GetPendingOverlayCount();
    Require(imports.view->DrawColorOverlay(0.0f, 0.0f, 640.0f, 480.0f,
                                           20, 128, 20, 0.5f) &&
                view->GetPendingOverlayCount() == pendingOverlays + 1,
            "the game view accepts a blended full-screen palette overlay");
    view->ClearOverlay();
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 13,
            "ifcanshoottarget checks the positive angle ray, not only the center ray");
    Require(actors.GetHealth(static_cast<std::size_t>(largeShooterIndex)) == 13,
            "large enemies use the longer original hitscan distance threshold");
    Require(actors.GetHealth(static_cast<std::size_t>(ordinaryLargeActorIndex)) == 29,
            "a tall non-enemy actor keeps the standard hitscan threshold");

    BuildSprite *mutableSideBlocker = imports.sprites->Get(
        static_cast<std::size_t>(sideBlockerIndex));
    Require(mutableSideBlocker != nullptr, "offset-ray blocker remains available");
    mutableSideBlocker->flags = static_cast<std::uint16_t>(
        mutableSideBlocker->flags | 0x8000u);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 29,
            "the small enemy can shoot when all three rays have a clear range");

    BuildSprite matchingTile;
    matchingTile.position = {
        3000.0, 0.0, shooterZ - 42.0 * 256.0 + 2048.0
    };
    matchingTile.sector = 0;
    matchingTile.status = 1;
    matchingTile.texture = 101;
    matchingTile.flags = 1;
    matchingTile.xRepeat = 16;
    matchingTile.yRepeat = 32;
    const std::int32_t matchingTileIndex = imports.sprites->Create(matchingTile);
    Require(matchingTileIndex >= 0, "same-tile hitscan obstruction is created");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 13,
            "ifcanshoottarget rejects a hitscan that strikes the same actor tile");
    BuildSprite *mutableMatchingTile = imports.sprites->Get(
        static_cast<std::size_t>(matchingTileIndex));
    Require(mutableMatchingTile != nullptr, "same-tile obstruction remains available");
    mutableMatchingTile->flags = static_cast<std::uint16_t>(
        mutableMatchingTile->flags | 0x8000u);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 29,
            "hiding the same-tile obstruction restores the clear hitscan result");

    BuildSprite *mutableLargeShooter = imports.sprites->Get(
        static_cast<std::size_t>(largeShooterIndex));
    Require(mutableLargeShooter != nullptr, "large test enemy remains available");
    mutableLargeShooter->position = { 500.0, 1000.0, shooterZ };
    mutableLargeShooter->angle = 0;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(largeShooterIndex)) == 29,
            "large enemies can shoot when the forward and both offset rays exceed 3084 units");

    BuildSprite *mutableSmallShooter = imports.sprites->Get(
        static_cast<std::size_t>(smallShooterIndex));
    Require(mutableSmallShooter != nullptr, "small test enemy remains available");
    mutableSmallShooter->position = { 4000.0, 0.0, shooterZ };
    world.walls[1].flags = 17;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 29,
            "the original one-sided-wall hit exception still returns true");
    world.walls[1].flags = 0;

    // The right-angle retry can encounter the sentinel too. The center and
    // left rays still clear the 768-unit threshold, so this must remain true.
    mutableSmallShooter->position = { 3000.0, 4060.0, shooterZ };
    mutableSmallShooter->angle = 0;
    world.walls[2].flags = 17;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(smallShooterIndex)) == 29,
            "a one-sided wall on the positive-angle retry returns the original distant-hit sentinel");
    world.walls[2].flags = 0;

    runtime.FixedUpdate(1.0 / 26.0);
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(notMovingActorIndex)) == 29,
            "ifnotmoving detects a movesprite wall or sprite collision through the original result bits");

    const std::int32_t originalCeilingZ = world.sectors[0].ceilingZ;
    world.sectors[0].ceilingZ = world.sectors[0].floorZ - 11 * 256;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(squishedActorIndex)) == 29 &&
                actors.GetHealth(static_cast<std::size_t>(paletteSquishedActorIndex)) == 13,
            "ifsquished uses the twelve-unit clearance and the original palette-one exception");
    world.sectors[0].lotag = 23;
    runtime.FixedUpdate(1.0 / 26.0);
    Require(actors.GetHealth(static_cast<std::size_t>(squishedActorIndex)) == 13,
            "ifsquished ignores crushing sectors with lotag 23");
    world.sectors[0].lotag = 0;
    world.sectors[0].ceilingZ = originalCeilingZ;

    Require(actors.ApplyDamage(static_cast<std::size_t>(actorIndex), 17) &&
                actors.IsActor(static_cast<std::size_t>(actorIndex)) &&
                actors.GetHealth(static_cast<std::size_t>(actorIndex)) == 0,
            "script-controlled actors remain available while their death state runs");
    const std::vector<Duke3DActorSaveState> actorDeathSave = actors.CaptureSaveState();
    Require(actors.RestoreSaveState(actorDeathSave),
            "a zero-health CON death state can be restored from actor save data");
    runtime.FixedUpdate(1.0 / 26.0);
    Require(!actors.IsActor(static_cast<std::size_t>(actorIndex)) &&
                actors.GetKillCount() == 1,
            "the CON ifdead branch runs killit and records exactly one actor kill");

    Require(runtime.RestoreVariables({ { "TEST_START_FALL", 1 } }),
            "test enables the scripted actor fall after the other CON fixtures run");
    runtime.FixedUpdate(1.0 / 26.0);
    const BuildSprite *fallingConAfterFirstTic = imports.sprites->Get(
        static_cast<std::size_t>(fallingConActorIndex));
    Require(fallingConAfterFirstTic &&
                fallingConAfterFirstTic->zVelocity == 320 &&
                std::abs(fallingConAfterFirstTic->position.z - 4416.0) < 1.0,
            "CON fall uses gamestartup gravitationalconstant on the shared 26 Hz actor clock");
    for (int tic = 0; tic < 100; ++tic)
        runtime.FixedUpdate(1.0 / 26.0);
    const BuildSprite *landedConActor = imports.sprites->Get(
        static_cast<std::size_t>(fallingConActorIndex));
    Require(landedConActor &&
                std::abs(landedConActor->position.z - (8192.0 - 1.0 * 256.0)) < 1.0 &&
                landedConActor->zVelocity == 0,
            "CON-controlled actors use the same fall and floor landing rules as native actors");

    runtime.SetMonstersOff(false);
    runtime.FixedUpdate(1.0 / 26.0);
    const BuildSprite *respawnMarkerAfterEnable = imports.sprites->Get(
        static_cast<std::size_t>(respawnMarkerIndex));
    bool respawnStarAfterEnable = false;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite *candidate = imports.sprites->Get(index);
        if (candidate && candidate->status == 0 && candidate->texture == 201 &&
            candidate->owner == respawnMarkerIndex)
            respawnStarAfterEnable = true;
    }
    Require(respawnStarAfterEnable && respawnMarkerAfterEnable &&
                respawnMarkerAfterEnable->extra == 54,
            "reenabling monsters restores the original respawnhitag marker scan");

    actors.SetMonstersOff(true);
    actors.BuildActorsFromMap();
    Require(!actors.IsActor(static_cast<std::size_t>(stayPutActorIndex)) &&
                actors.IsActor(static_cast<std::size_t>(rotfixedActorIndex)) &&
                !actors.IsBadGuy(static_cast<std::size_t>(rotfixedActorIndex)),
            "monsters_off filters CON enemy actor types but keeps rotfixed non-enemy actors");

    for (std::size_t index = spritesBeforeEffects; index < world.sprites.size(); ++index)
    {
        BuildSprite *effectSprite = imports.sprites->Get(index);
        if (effectSprite && effectSprite->status == 5 && effectSprite->texture == 300)
            effectSprite->xVelocity = 0;
    }
    for (int tic = 0; tic < 400; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const std::size_t droppedWeaponCount = static_cast<std::size_t>(std::count_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(spritesBeforeEffects),
        world.sprites.end(),
        [](const BuildSprite &candidate)
        {
            return candidate.status == 1 &&
                (candidate.texture == 350 || candidate.texture == 351);
        }));
    Require(droppedWeaponCount == 2,
            "landed BLIMP scrap releases the two matching weapon sprites after its fall");
    const std::size_t visibleGlassCount = static_cast<std::size_t>(std::count_if(
        world.sprites.begin() + static_cast<std::ptrdiff_t>(spritesBeforeEffects),
        world.sprites.end(),
        [](const BuildSprite &candidate)
        {
            return candidate.status == 5 &&
                (candidate.texture == 341 || candidate.texture == 342);
        }));
    Require(visibleGlassCount == 0,
            "status-five glass completes its three bounces and is removed");
    runtime.UnbindGameplaySystems();
    heavyBombWeapons.Shutdown();
    tossedPickups.Shutdown();
    actors.Shutdown();

    std::string cachedUserCon;
    Require(runtime.GetConFileText("USER.CON", cachedUserCon) &&
                cachedUserCon.find("definesound TEST_SOUND TEST.WAV") != std::string::npos,
            "sound metadata remains readable from generated Pluto modules after loose CON files are deleted");
    Require(runtime.RestoreVariables({ { "quest_stage", 7 } }) &&
                runtime.GetVariables().at("quest_stage") == 7,
            "integer game variables are stored in the Pluto global table");

    sounds.Shutdown();
    runtime.Shutdown();

    Duke3DPlutoRuntime secondRuntime;
    Require(secondRuntime.Initialize(imports, player, interactions, &error),
            "a later launch loads generated Pluto modules without original loose CON files");
    std::string secondCachedUserCon;
    Require(secondRuntime.GetConFileText("USER.CON", secondCachedUserCon) &&
                secondCachedUserCon.find("definesound TEST_SOUND TEST.WAV") != std::string::npos,
            "the generated CON cache survives a second runtime initialization");
    secondRuntime.Shutdown();

    interactions.Shutdown();
    player.Shutdown();

    // A failed include must leave the source in place for the next startup.
    fileSystem->DeleteFile(Duke3DConCompiler::ManifestPath);
    fileSystem->DeleteFile("Scripts/CON/GAME.pluto");
    fileSystem->DeleteFile("Scripts/CON/defs.pluto");
    fileSystem->DeleteFile("Scripts/CON/user.pluto");
    Require(fileSystem->WriteFile("GAME.CON", toBytes("include missing.con\n")),
            "malformed include fixture is written");
    Duke3DConCompiler compiler;
    Require(!compiler.Convert(imports, &error),
            "CON import rejects a missing include");
    Require(fileSystem->ReadFile("GAME.CON", originalSource),
            "failed conversion does not delete original CON files");

    for (FileBackup &backup : backups)
    {
        fileSystem->DeleteFile(backup.path);
        if (backup.existed)
            fileSystem->WriteFile(backup.path, backup.data);
    }
    engine.Shutdown();
}


static void TestWorldSimulation()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for world simulation test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.sectors[0].lotag = 5;
    world.sectors[0].hitag = 7;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "world simulation player initializes");
    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "world interaction system initializes");
    Duke3DWorldSimulation simulation;
    Require(simulation.Initialize(imports, player, interactions),
            "world simulation initializes");

    Require(simulation.RegisterHazard(5, 7, 5, 0.1),
            "hazard rule is accepted");
    simulation.FixedUpdate(1.0 / 60.0);
    Require(player.GetState().GetHealth() == 95,
            "hazard damages the player when entering its sector");
    simulation.FixedUpdate(0.05);
    Require(player.GetState().GetHealth() == 95,
            "hazard waits for its damage interval");
    simulation.FixedUpdate(0.05);
    Require(player.GetState().GetHealth() == 90,
            "hazard applies damage again after its interval");

    Require(simulation.RegisterTransporter(60, 0, { 900.0, 900.0, -1500.0 }, 0, 512),
            "transporter rule is accepted");
    Require(simulation.ActivateByTag(60, 0), "transporter activates by tag");
    Require(world.camera.position.x == 900.0 && world.camera.position.y == 900.0,
            "transporter moves the camera to its destination");
    Require(world.camera.angle == 512, "transporter updates the viewing angle");

    const std::int32_t originalWallX = world.walls[0].x;
    Require(simulation.RegisterWallMover(70, 0, 0, 1024.0, 0.0, 1024.0),
            "moving wall rule is accepted");
    Require(simulation.ActivateByTag(70, 0), "moving wall starts from a tag");
    simulation.FixedUpdate(0.1);
    Require(world.walls[0].x > originalWallX,
            "moving wall changes its two end points over time");

    const Duke3DWorldSimulation::SaveState saved = simulation.CaptureSaveState();
    Require(simulation.ValidateSaveState(saved), "world simulation accepts its own save state");
    Duke3DWorldSimulation::SaveState invalid = saved;
    invalid.wallMotions[0].progress = 2.0;
    Require(!simulation.ValidateSaveState(invalid),
            "world simulation rejects motion progress outside its range");

    simulation.Shutdown();
    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}


static void TestWorldObjectsAndKeycards()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for world object test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    world.tiles.resize(6);
    world.tiles[3].width = 64;
    world.tiles[3].height = 128;
    world.tiles[5].width = 64;
    world.tiles[5].height = 128;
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
    Require(keycardIndex >= 0, "keycard pickup sprite is created");

    BuildSprite breakable;
    breakable.position = { 900.0, 900.0, 8192.0 };
    breakable.sector = 0;
    breakable.status = 1;
    breakable.texture = 3;
    breakable.xRepeat = 16;
    breakable.yRepeat = 16;
    const std::int32_t breakableIndex = imports.sprites->Create(breakable);
    Require(breakableIndex >= 0, "breakable map sprite is created");

    BuildSprite brokenTileProp = breakable;
    brokenTileProp.position.x = 1000.0;
    brokenTileProp.texture = 7;
    const std::int32_t brokenTilePropIndex = imports.sprites->Create(brokenTileProp);
    Require(brokenTilePropIndex >= 0, "breakable with a replacement tile is created");

    BuildSprite projectileBreakable = breakable;
    projectileBreakable.position = { 850.0, 0.0, -1000.0 };
    projectileBreakable.flags = 1;
    projectileBreakable.xRepeat = 64;
    projectileBreakable.yRepeat = 64;
    const std::int32_t projectileBreakableIndex =
        imports.sprites->Create(projectileBreakable);
    Require(projectileBreakableIndex >= 0,
            "blocking breakable prop is created in the enemy projectile path");

    BuildSprite barrel;
    barrel.position = { 1200.0, 900.0, -1536.0 };
    barrel.sector = 0;
    barrel.status = 1;
    barrel.texture = 5;
    barrel.xRepeat = 16;
    barrel.yRepeat = 16;
    const std::int32_t barrelIndex = engine.GetImports().sprites->Create(barrel);
    Require(barrelIndex >= 0, "first explosive barrel sprite is created");
    BuildSprite nearbyBarrel = barrel;
    nearbyBarrel.position.x = 1400.0;
    const std::int32_t nearbyBarrelIndex = engine.GetImports().sprites->Create(nearbyBarrel);
    Require(nearbyBarrelIndex >= 0, "second explosive barrel sprite is created");

    BuildSprite projectileBarrel = barrel;
    projectileBarrel.position = { 800.0, 0.0, -1000.0 };
    projectileBarrel.flags = 1;
    projectileBarrel.xRepeat = 64;
    projectileBarrel.yRepeat = 64;
    const std::int32_t projectileBarrelIndex =
        engine.GetImports().sprites->Create(projectileBarrel);
    Require(projectileBarrelIndex >= 0,
            "blocking explosive barrel is created behind the breakable prop");

    BuildSprite barrelTarget;
    barrelTarget.position = { 1300.0, 900.0, 8192.0 };
    barrelTarget.sector = 0;
    barrelTarget.status = 1;
    barrelTarget.texture = 6;
    barrelTarget.xRepeat = 16;
    barrelTarget.yRepeat = 16;
    const std::int32_t targetIndex = engine.GetImports().sprites->Create(barrelTarget);
    Require(targetIndex >= 0, "actor target is placed beside the barrels");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for world object test");
    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "world object interactions initialize");
    Require(interactions.RegisterRule(20, 0, true, -4096.0, 1200.0),
            "target sector interaction is registered");
    Duke3DWorldSimulation simulation;
    Require(simulation.Initialize(imports, player, interactions),
            "world simulation initializes for world objects");
    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "world object actor service initializes");
    Duke3DActorDefinition blastTarget;
    blastTarget.tile = 6;
    blastTarget.health = 100;
    blastTarget.moveSpeed = 0.0;
    blastTarget.attackType = Duke3DActorAttackType::Passive;
    Require(actors.RegisterDefinition(blastTarget), "barrel blast target definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "barrel blast target actor is registered");
    Duke3DWorldObjectSystem objects;
    Require(objects.Initialize(imports, player, simulation, actors),
            "world object system initializes");

    Require(objects.RegisterLockedDoor(10, 1, Duke3DKeycard::Red, 20, 0),
            "red keycard door rule is accepted");
    Require(objects.RegisterSwitch(30, 1, 20, 0, true),
            "one-use switch rule is accepted");
    Require(objects.RegisterBreakableTile(3, 35, -1),
            "breakable tile rule finds the map sprite");
    Require(objects.RegisterBreakableTile(7, 20, 8),
            "broken-tile prop rule finds its map sprite");
    Require(objects.RegisterExplosiveTile(5, 20, 80, 512.0),
            "explosive tile rule finds map barrels");
    actors.SetWorldObjectSystem(&objects);

    BuildSprite projectileEnemy;
    projectileEnemy.position = { 1100.0, 0.0, 8192.0 };
    projectileEnemy.sector = 0;
    projectileEnemy.status = 1;
    projectileEnemy.texture = 10;
    projectileEnemy.flags = 1;
    projectileEnemy.xRepeat = 16;
    projectileEnemy.yRepeat = 32;
    projectileEnemy.clipDistance = 32;
    const std::int32_t projectileEnemyIndex = imports.sprites->Create(projectileEnemy);
    Require(projectileEnemyIndex >= 0, "enemy that fires at the blocking prop is created");
    Duke3DActorDefinition projectileEnemyDefinition;
    projectileEnemyDefinition.tile = 10;
    projectileEnemyDefinition.health = 50;
    projectileEnemyDefinition.moveSpeed = 0.0;
    projectileEnemyDefinition.contactDamage = 0;
    projectileEnemyDefinition.attackRange = 2048.0;
    projectileEnemyDefinition.collisionRadius = 64.0;
    projectileEnemyDefinition.detectionRange = 4096.0;
    projectileEnemyDefinition.attackInterval = 0.25;
    projectileEnemyDefinition.painDuration = 0.0;
    projectileEnemyDefinition.attackType = Duke3DActorAttackType::Ranged;
    projectileEnemyDefinition.projectileSpeed = 50000.0;
    projectileEnemyDefinition.projectileDamage = 40;
    Require(actors.RegisterDefinition(projectileEnemyDefinition),
            "enemy projectile definition is accepted");
    Require(actors.TrackActorSprite(static_cast<std::size_t>(projectileEnemyIndex)),
            "enemy projectile source is registered");

    for (int tic = 0; tic < 20; ++tic)
        actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *projectileProp =
        imports.sprites->Get(static_cast<std::size_t>(projectileBreakableIndex));
    const BuildSprite *projectileExplosive =
        imports.sprites->Get(static_cast<std::size_t>(projectileBarrelIndex));
    Require(projectileProp && (projectileProp->flags & 0x8000u) != 0,
            "enemy projectile damage destroys and hides a configured breakable prop");
    Require(projectileExplosive && (projectileExplosive->flags & 0x8000u) != 0,
            "the next enemy projectile detonates the explosive barrel behind the breakable");
    Require(player.GetState().GetHealth() == 100,
            "the breakable and explosive props absorb enemy projectiles before they reach the player");

    const Duke3DWorldObjectSystem::SaveState intactState = objects.CaptureSaveState();

    Duke3DPickupSystem pickups;
    Require(pickups.Initialize(imports), "keycard pickup system initializes");
    const auto advanceKeycardPickupTics = [&pickups, &player]()
    {
        std::size_t collected = 0;
        for (int tic = 0; tic < 6; ++tic)
            collected += pickups.FixedUpdate(player, 1.0 / 26.0);
        return collected;
    };
    Duke3DPickupDefinition keyDefinition;
    keyDefinition.tile = 4;
    keyDefinition.kind = Duke3DPickupKind::Keycard;
    keyDefinition.item = static_cast<std::int32_t>(Duke3DKeycard::Red);
    Require(pickups.RegisterDefinition(keyDefinition), "red keycard pickup rule is accepted");

    std::string message;
    Require(objects.ActivateByTag(10, 1, &message),
            "locked door handles use without its key");
    Require(message.find("red keycard") != std::string::npos,
            "locked door explains which key is missing");
    Require(advanceKeycardPickupTics() == 1, "player collects the red keycard pickup after six actor tics");
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red),
            "collected keycard is added to player state");
    Require(objects.ActivateByTag(10, 1, &message),
            "red keycard opens the linked door");
    Require(interactions.HasActiveMotion(), "keycard door starts its target sector");

    Require(objects.ActivateByTag(30, 1, &message), "one-use switch activates");
    Require(message == "Switch activated.", "switch reports successful use");
    Require(objects.ActivateByTag(30, 1, &message), "used switch still handles another use");
    Require(message.find("already been used") != std::string::npos,
            "one-use switch cannot trigger twice");

    Require(objects.ApplyDamage(static_cast<std::size_t>(breakableIndex), 20),
            "first weapon hit damages the breakable");
    Require(objects.ApplyDamage(static_cast<std::size_t>(breakableIndex), 20),
            "second weapon hit destroys the breakable");
    Require((imports.sprites->Get(static_cast<std::size_t>(breakableIndex))->flags & 0x8000u) != 0,
            "destroyed breakable sprite is hidden");
    Require(objects.ApplyDamage(static_cast<std::size_t>(brokenTilePropIndex), 20),
            "weapon hit breaks a prop that uses a replacement tile");
    Require(imports.sprites->Get(static_cast<std::size_t>(brokenTilePropIndex))->texture == 8,
            "broken prop switches to its configured replacement tile");
    Require(objects.ApplyDamage(static_cast<std::size_t>(barrelIndex), 25),
            "weapon hit detonates an explosive barrel");
    const auto *firstBarrel = imports.sprites->Get(static_cast<std::size_t>(barrelIndex));
    const auto *secondBarrel = imports.sprites->Get(static_cast<std::size_t>(nearbyBarrelIndex));
    Require((firstBarrel->flags & 0x8000u) != 0 && (secondBarrel->flags & 0x8000u) != 0,
            "barrel explosion triggers a nearby barrel chain reaction");
    Require(actors.GetHealth(static_cast<std::size_t>(targetIndex)) < 100,
            "barrel blast damages actors within its radius");

    const Duke3DWorldObjectSystem::SaveState saved = objects.CaptureSaveState();
    Require(objects.ValidateSaveState(saved), "world object system accepts its save state");
    auto invalid = saved;
    invalid.breakables[0].health = 10;
    Require(!objects.ValidateSaveState(invalid),
            "world object system rejects inconsistent destroyed state");

    Require(objects.RestoreSaveState(intactState),
            "loading an intact save restores the original prop and barrel sprites");
    const BuildSprite *restoredBreakable =
        imports.sprites->Get(static_cast<std::size_t>(breakableIndex));
    const BuildSprite *restoredBrokenTileProp =
        imports.sprites->Get(static_cast<std::size_t>(brokenTilePropIndex));
    const BuildSprite *restoredBarrel =
        imports.sprites->Get(static_cast<std::size_t>(barrelIndex));
    const BuildSprite *restoredNearbyBarrel =
        imports.sprites->Get(static_cast<std::size_t>(nearbyBarrelIndex));
    Require(restoredBreakable && restoredBreakable->texture == 3 &&
                (restoredBreakable->flags & 0x8000u) == 0 &&
                restoredBrokenTileProp && restoredBrokenTileProp->texture == 7 &&
                (restoredBrokenTileProp->flags & 0x8000u) == 0 &&
                restoredBarrel && restoredBarrel->texture == 5 &&
                (restoredBarrel->flags & 0x8000u) == 0 &&
                restoredNearbyBarrel && restoredNearbyBarrel->texture == 5 &&
                (restoredNearbyBarrel->flags & 0x8000u) == 0,
            "intact save restores original textures and visibility for all configured props");

    Require(objects.RestoreSaveState(saved),
            "loading a destroyed save reapplies breakable and explosive sprite states");
    restoredBreakable = imports.sprites->Get(static_cast<std::size_t>(breakableIndex));
    restoredBrokenTileProp = imports.sprites->Get(static_cast<std::size_t>(brokenTilePropIndex));
    restoredBarrel = imports.sprites->Get(static_cast<std::size_t>(barrelIndex));
    restoredNearbyBarrel = imports.sprites->Get(static_cast<std::size_t>(nearbyBarrelIndex));
    Require(restoredBreakable && (restoredBreakable->flags & 0x8000u) != 0 &&
                restoredBrokenTileProp && restoredBrokenTileProp->texture == 8 &&
                restoredBarrel && (restoredBarrel->flags & 0x8000u) != 0 &&
                restoredNearbyBarrel && (restoredNearbyBarrel->flags & 0x8000u) != 0,
            "destroyed save restores hidden props, replacement tiles and chain-detonated barrels");

    objects.Shutdown();
    actors.Shutdown();
    pickups.Shutdown();
    simulation.Shutdown();
    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestExplosiveBlastThroughPortals()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for portal blast test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);

    BuildSector adjacent = world.sectors[0];
    adjacent.firstWall = 4;
    adjacent.wallCount = 4;
    world.sectors.push_back(adjacent);
    world.walls.push_back(BuildWall{ 4096, -4096, 5 });
    world.walls.push_back(BuildWall{ 12288, -4096, 6 });
    world.walls.push_back(BuildWall{ 12288, 4096, 7 });
    world.walls.push_back(BuildWall{ 4096, 4096, 4 });
    world.walls[1].nextSector = 1;
    world.walls[7].nextSector = 0;

    world.camera.position = { 5000.0, 0.0, -1536.0 };
    world.camera.sector = 1;
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildSprite source;
    source.position = { 3500.0, 0.0, -1536.0 };
    source.sector = 0;
    source.status = 1;
    source.texture = 5;
    source.xRepeat = 16;
    source.yRepeat = 16;
    const std::int32_t sourceIndex = imports.sprites->Create(source);
    Require(sourceIndex >= 0, "source barrel is created in the first sector");

    BuildSprite remoteBarrel = source;
    remoteBarrel.position = { 4600.0, 1200.0, -1536.0 };
    remoteBarrel.sector = 1;
    remoteBarrel.texture = 6;
    const std::int32_t remoteBarrelIndex = imports.sprites->Create(remoteBarrel);
    Require(remoteBarrelIndex >= 0, "chain barrel is created across the open portal");

    BuildSprite remoteBreakable = source;
    remoteBreakable.position = { 4600.0, -1200.0, -1536.0 };
    remoteBreakable.sector = 1;
    remoteBreakable.texture = 9;
    const std::int32_t remoteBreakableIndex = imports.sprites->Create(remoteBreakable);
    Require(remoteBreakableIndex >= 0, "breakable prop is placed across the open portal");

    BuildSprite blockedBreakable = remoteBreakable;
    blockedBreakable.position = { 4600.0, -2200.0, -1536.0 };
    blockedBreakable.texture = 10;
    const std::int32_t blockedBreakableIndex = imports.sprites->Create(blockedBreakable);
    Require(blockedBreakableIndex >= 0, "breakable prop is placed behind the masked portal");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes in the adjacent sector");
    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "world interactions initialize");
    Duke3DWorldSimulation simulation;
    Require(simulation.Initialize(imports, player, interactions),
            "world simulation initializes for portal blast test");
    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for portal blast test");
    Duke3DWorldObjectSystem objects;
    Require(objects.Initialize(imports, player, simulation, actors),
            "world object system initializes for portal blast test");

    Require(objects.RegisterExplosiveTile(5, 10, 100, 2000.0),
            "source barrel rule is registered");
    Require(objects.RegisterExplosiveTile(6, 10, 100, 2000.0),
            "remote barrel rule is registered");
    Require(objects.RegisterBreakableTile(9, 10),
            "remote breakable rule is registered");
    Require(objects.RegisterBreakableTile(10, 10),
            "blocked breakable rule is registered");
    Require(imports.geometry->CanSee(source.position, 0, world.camera.position, 1),
            "the two sectors are visible through their open portal");

    Require(objects.ApplyDamage(static_cast<std::size_t>(sourceIndex), 10),
            "weapon damage detonates the source barrel");
    const BuildSprite *sourceSprite =
        imports.sprites->Get(static_cast<std::size_t>(sourceIndex));
    const BuildSprite *remoteSprite =
        imports.sprites->Get(static_cast<std::size_t>(remoteBarrelIndex));
    const BuildSprite *remoteBreakableSprite =
        imports.sprites->Get(static_cast<std::size_t>(remoteBreakableIndex));
    Require(sourceSprite && (sourceSprite->flags & 0x8000u) != 0 &&
                remoteSprite && (remoteSprite->flags & 0x8000u) != 0,
            "an explosion chain crosses an open portal into the adjacent sector");
    Require(remoteBreakableSprite &&
                (remoteBreakableSprite->flags & 0x8000u) != 0,
            "barrel blast damage destroys a breakable prop across an open portal");
    Require(player.GetState().GetHealth() < 100,
            "an explosion damages the player across an open portal");

    player.GetMutableState().StartNewGame();
    world.walls[1].flags = static_cast<std::uint16_t>(world.walls[1].flags | 32u);
    Require(!imports.geometry->CanSee(source.position, 0, world.camera.position, 1),
            "a masked portal blocks visibility between the sectors");

    BuildSprite blockedSource = source;
    blockedSource.position = { 3500.0, -1200.0, -1536.0 };
    blockedSource.texture = 7;
    const std::int32_t blockedSourceIndex = imports.sprites->Create(blockedSource);
    Require(blockedSourceIndex >= 0, "blocked source barrel is created");
    BuildSprite blockedChain = remoteBarrel;
    blockedChain.position = { 4600.0, -1200.0, -1536.0 };
    blockedChain.texture = 8;
    const std::int32_t blockedChainIndex = imports.sprites->Create(blockedChain);
    Require(blockedChainIndex >= 0, "blocked chain barrel is created in the other sector");

    Require(objects.RegisterExplosiveTile(7, 10, 100, 2000.0),
            "blocked source barrel rule is registered");
    Require(objects.RegisterExplosiveTile(8, 10, 100, 2000.0),
            "blocked chain barrel rule is registered");
    Require(objects.ApplyDamage(static_cast<std::size_t>(blockedSourceIndex), 10),
            "weapon damage detonates the source barrel behind a masked portal");
    const BuildSprite *blockedChainSprite =
        imports.sprites->Get(static_cast<std::size_t>(blockedChainIndex));
    const BuildSprite *blockedBreakableSprite =
        imports.sprites->Get(static_cast<std::size_t>(blockedBreakableIndex));
    Require(blockedChainSprite && (blockedChainSprite->flags & 0x8000u) == 0,
            "a masked portal stops the explosive chain reaction");
    Require(blockedBreakableSprite &&
                (blockedBreakableSprite->flags & 0x8000u) == 0,
            "a masked portal also stops barrel blast damage to breakable props");
    Require(player.GetState().GetHealth() == 100,
            "a masked portal stops blast damage from reaching the player");

    objects.Shutdown();
    actors.Shutdown();
    simulation.Shutdown();
    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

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
    Require(episode.LoadFromText(source, &error), "episode definition parses");
    Require(episode.GetLevelCount() == 3, "episode stores all configured levels and bonus routes");
    Require(episode.GetStartMap() == "E1L1.MAP", "episode selects its configured start map");
    episode.BeginLevel("e1l1.map");
    Require(episode.GetCurrentLevel() && episode.GetCurrentLevel()->title == "The First Stage",
            "episode finds level information without case differences");
    episode.FixedUpdate(5.0);
    episode.AddKill();
    episode.AddPickup();
    episode.AddSecret();
    Require(episode.GetStats().elapsedSeconds == 1.0,
            "episode timer clamps a large single update");
    Require(episode.GetStats().kills == 1 && episode.GetStats().pickups == 1 &&
                episode.GetStats().secrets == 1,
            "episode tracks player performance");

    Require(episode.TryExit(100, 0), "normal exit starts intermission");
    Require(episode.GetStage() == Duke3DEpisodeSystem::Stage::Intermission,
            "normal exit changes the episode stage");
    Require(episode.Continue(), "intermission can continue to the next map");
    std::string nextMap;
    Require(episode.ConsumeTransition(nextMap) && nextMap == "E1L2.MAP",
            "normal exit selects the next map");

    episode.BeginLevel("E1L1.MAP");
    Require(episode.TryExit(101, 42), "secret exit accepts its wildcard hitag");
    Require(episode.GetStats().secrets == 1, "secret exit records a discovered secret");
    Require(episode.Continue(), "secret exit continues to its secret map");
    Require(episode.ConsumeTransition(nextMap) && nextMap == "SECRET.MAP",
            "secret exit selects the secret map");

    episode.BeginLevel("E1L1.MAP");
    Require(episode.TryExit(102, 0), "explicit route exit is accepted");
    Require(episode.Continue() && episode.ConsumeTransition(nextMap) &&
                nextMap == "BONUS.MAP",
            "explicit exit target overrides the default level route");

    episode.BeginLevel("E1L2.MAP");
    Require(episode.TryExit(100, 0), "last level exit starts intermission");
    Require(!episode.Continue() && episode.GetStage() == Duke3DEpisodeSystem::Stage::Complete,
            "episode ends when the last level has no next map");

    episode.BeginLevel("E1L1.MAP");
    episode.EndGame();
    Require(episode.GetStage() == Duke3DEpisodeSystem::Stage::Complete &&
                !episode.Continue() && !episode.ConsumeTransition(nextMap),
            "Atomic endofgame completes the episode without queuing a map transition");

    Require(!episode.LoadFromText("start MISSING.MAP\nlevel E1L1.MAP \"Bad\" 20 - -\n", &error),
            "episode rejects a start map with no level entry");
}


static void TestPlayerSettingsControls()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for player settings test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);
    BuildGameImports imports = MakeGameImports(engine.GetImports());

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for settings test");
    player.SetMovementOptions(false, 4.0, false);
    BuildInputEvent look;
    look.type = BuildInputEventType::MouseMoved;
    look.deltaX = 1;
    player.HandleInput(look);
    player.FixedUpdate(1.0 / 60.0);
    Require(world.camera.angle == 4,
            "mouse sensitivity changes horizontal look speed");

    const BuildVector3 start = world.camera.position;
    BuildInputEvent move;
    move.type = BuildInputEventType::KeyDown;
    move.key = BuildKey::W;
    player.HandleInput(move);
    player.FixedUpdate(1.0 / 60.0);
    const double walkDistance = std::hypot(world.camera.position.x - start.x,
                                           world.camera.position.y - start.y);
    player.HandleInput(BuildInputEvent{ BuildInputEventType::KeyUp, 0, BuildKey::W });
    Require(player.TeleportTo(start, 0, 0), "player returns to its test start point");
    player.SetMovementOptions(true, 2.0, false);
    player.HandleInput(move);
    player.FixedUpdate(1.0 / 30.0);
    const double runDistance = std::hypot(world.camera.position.x - start.x,
                                          world.camera.position.y - start.y);
    Require(runDistance > walkDistance,
            "always-run setting increases movement speed without holding shift");

    player.Shutdown();
    engine.Shutdown();
}

static void TestParentalLockWallFiltering()
{
    BuildWorld world;
    world.walls.resize(5);
    world.walls[0].texture = 1280;
    world.walls[1].texture = 1289;
    world.walls[2].texture = 1298;
    world.walls[3].texture = 1293;
    world.walls[4].texture = 268;

    Duke3DParentalLockSystem parentalLock;
    parentalLock.Apply(world, true);
    Require(world.walls[0].texture == 1293 &&
                world.walls[1].texture == 268 &&
                world.walls[2].texture == 268 &&
                world.walls[3].texture == 1293 &&
                world.walls[4].texture == 268,
            "Adult Mode substitutes only the three interactive female-picture wall tiles");
    parentalLock.Apply(world, true);
    Require(world.walls[0].texture == 1293 &&
                world.walls[1].texture == 268 &&
                world.walls[2].texture == 268,
            "applying the Adult Mode wall filter repeatedly is idempotent");
    parentalLock.Apply(world, false);
    Require(world.walls[0].texture == 1280 &&
                world.walls[1].texture == 1289 &&
                world.walls[2].texture == 1298 &&
                world.walls[3].texture == 1293 &&
                world.walls[4].texture == 268,
            "unlocking restores original wall tiles and preserves pre-censored artwork");

    parentalLock.Apply(world, true);
    parentalLock.Reset();
    world.walls.clear();
    world.walls.resize(1);
    world.walls[0].texture = 1289;
    parentalLock.Apply(world, true);
    parentalLock.Apply(world, false);
    Require(world.walls[0].texture == 1289,
            "resetting the wall filter between maps prevents stale wall-index restoration");
}

static void TestGameFlowAndMenu()
{
    Duke3DGameFlow flow;
    flow.Reset();
    Require(flow.TogglePause() && flow.GetState() == Duke3DGameFlow::State::Paused,
            "game flow can pause from play");
    Require(flow.TogglePause() && flow.GetState() == Duke3DGameFlow::State::Playing,
            "game flow can resume from pause");

    flow.FixedUpdate(1.0 / 60.0, 0, 3);
    Require(flow.GetState() == Duke3DGameFlow::State::Dying,
            "zero health starts the death flow");
    for (int index = 0; index < 8; ++index)
        flow.FixedUpdate(0.25, 0, 3);
    Require(flow.ConsumeRespawnRequest(), "death flow requests a respawn when lives remain");
    flow.CompleteRespawn();
    Require(flow.GetState() == Duke3DGameFlow::State::Playing,
            "completed respawn returns to play");

    flow.FixedUpdate(1.0 / 60.0, 0, 1);
    for (int index = 0; index < 8; ++index)
        flow.FixedUpdate(0.25, 0, 1);
    Require(flow.GetState() == Duke3DGameFlow::State::GameOver,
            "last death enters game over");

    Duke3DSettings settings;
    std::string error;
    Require(settings.LoadFromText(
        "mouse_sensitivity 3.5\ninvert_mouse 1\nalways_run 1\n"
        "detail_high 0\nshadows_enabled 0\nscreen_tilting 2\n"
        "screen_size 48\nbrightness 40\nsound_enabled 0\nmusic_enabled 0\n"
        "sound_volume 128\nmusic_volume 96\nduke_talk_enabled 0\n"
        "ambience_enabled 0\nreverse_stereo 1\nparental_lock 1\nmonsters_off 1\n"
        "respawn_monsters 1\nrespawn_items 0\nrespawn_inventory 1\n"
        "messages_enabled 0\nparental_password hunter2\n", &error),
        "player and audio/video settings parse");
    Require(settings.mouseSensitivity == 3.5 && settings.invertMouse && settings.alwaysRun &&
                !settings.detailHigh && !settings.shadowsEnabled &&
                settings.screenTilting == 2 && settings.screenSize == 48 &&
                settings.brightness == 40 && !settings.soundEnabled &&
                !settings.musicEnabled && settings.soundVolume == 128 &&
                settings.musicVolume == 96 && !settings.dukeTalkEnabled &&
                !settings.ambienceEnabled && settings.reverseStereo &&
                settings.parentalLock && settings.monstersOff &&
                settings.respawnMonsters && !settings.respawnItems &&
                settings.respawnInventory && !settings.messagesEnabled &&
                settings.parentalPassword == "hunter2",
            "all original Options and Sounds controls and parental password load into runtime settings");
    const std::string savedSettings = settings.ToText();
    Require(savedSettings.find("parental_password hunter2\n") != std::string::npos &&
                savedSettings.find("parental_password hunter2\\n") == std::string::npos,
            "parental password serialization writes a single newline terminator");
    Duke3DSettings loadedSettings;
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
                loadedSettings.monstersOff == settings.monstersOff &&
                loadedSettings.respawnMonsters == settings.respawnMonsters &&
                loadedSettings.respawnItems == settings.respawnItems &&
                loadedSettings.respawnInventory == settings.respawnInventory &&
                loadedSettings.messagesEnabled == settings.messagesEnabled &&
                loadedSettings.parentalPassword == settings.parentalPassword &&
                !loadedSettings.recordingDemo,
            "all persistent audio/video settings round trip without persisting live recording state");
    Duke3DSettings parentalSettings;
    parentalSettings.parentalLock = true;
    Require(parentalSettings.SubmitParentalPassword("") ==
                Duke3DSettings::ParentalPasswordResult::Empty,
            "empty parental passwords are rejected");
    Require(parentalSettings.SubmitParentalPassword("bad password") ==
                Duke3DSettings::ParentalPasswordResult::Invalid &&
                parentalSettings.SubmitParentalPassword(std::string(20, 'x')) ==
                Duke3DSettings::ParentalPasswordResult::Invalid,
            "password setup rejects spaces and values longer than nineteen characters");
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Stored &&
                parentalSettings.parentalLock &&
                parentalSettings.parentalPassword == "hunter2",
            "first-time password setup stores the password without disabling an active lock");
    Require(parentalSettings.SubmitParentalPassword("wrong") ==
                Duke3DSettings::ParentalPasswordResult::Incorrect &&
                parentalSettings.parentalLock &&
                parentalSettings.parentalPassword == "hunter2",
            "a wrong password leaves Adult Mode locked and preserves the saved password");
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the correct password unlocks Adult Mode");
    parentalSettings.parentalLock = true;
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the existing password can re-unlock a re-locked game");
    Require(parentalSettings.SubmitParentalPassword("newpass") ==
                Duke3DSettings::ParentalPasswordResult::Stored &&
                parentalSettings.parentalPassword == "newpass" &&
                !parentalSettings.parentalLock,
            "an unlocked game can change its existing password");
    parentalSettings.parentalLock = true;
    Require(parentalSettings.SubmitParentalPassword("hunter2") ==
                Duke3DSettings::ParentalPasswordResult::Incorrect &&
                parentalSettings.parentalLock,
            "the previous password no longer unlocks Adult Mode after a password change");
    Require(parentalSettings.SubmitParentalPassword("newpass") ==
                Duke3DSettings::ParentalPasswordResult::Unlocked &&
                !parentalSettings.parentalLock,
            "the replacement password unlocks Adult Mode");
    Duke3DSettings persistedParentalSettings;
    Require(persistedParentalSettings.LoadFromText(parentalSettings.ToText(), &error) &&
                persistedParentalSettings.parentalPassword == "newpass" &&
                !persistedParentalSettings.parentalLock,
            "password changes and unlock state persist through DUKE3D.CFG");

    Require(!loadedSettings.LoadFromText("mouse_sensitivity 99\n", &error) &&
                !loadedSettings.LoadFromText("screen_size 65\n", &error) &&
                !loadedSettings.LoadFromText("brightness 64\n", &error) &&
                !loadedSettings.LoadFromText("screen_tilting 3\n", &error) &&
                !loadedSettings.LoadFromText("sound_volume 300\n", &error) &&
                !loadedSettings.LoadFromText("monsters_off 2\n", &error) &&
                !loadedSettings.LoadFromText("parental_password " + std::string(20, 'x') + "\n", &error),
            "settings reject values outside their safe ranges, including oversized parental passwords");

    Duke3DMenuSystem menu;
    menu.SetSharewareEdition(true);
    menu.SetEpisodes({
        { "L.A. MELTDOWN", "E1L1.MAP" },
        { "LUNAR APOCALYPSE", "E2L1.MAP" },
        { "SHRAPNEL CITY", "E3L1.MAP" },
        { "THE BIRTH", "E4L1.MAP" }
    });
    menu.OpenMain(false);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "game starts at the main menu");

    menu.StartIntro();
    Require(menu.IsIntroActive(), "the title intro can be started");
    menu.Update(7.0);
    Require(menu.IsIntroActive(), "the intro continues into the title-card sequence");
    menu.Update(8.2);
    Require(!menu.IsIntroActive(), "the title intro ends after its complete sequence");
    const std::uint32_t introEvents = menu.ConsumeEvents();
    Require((introEvents & Duke3DMenuSystem::IntroExplosionFirstSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroExplosionSecondSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroExplosionFinalSound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroFlyBySound) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroFinishSound) != 0,
            "the title reveal schedules the original timed sound cues");
    Require((introEvents & Duke3DMenuSystem::IntroDrealmsPalette) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroTitlePalette) != 0 &&
                (introEvents & Duke3DMenuSystem::IntroRestorePalette) != 0,
            "the title intro switches and restores the original palettes");

    BuildInputEvent enter;
    enter.type = BuildInputEventType::KeyDown;
    enter.key = BuildKey::Enter;
    menu.StartIntro();
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                !menu.IsIntroActive() &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "pressing a key skips the intro without activating a menu item");
    const std::uint32_t skipEvents = menu.ConsumeEvents();
    Require((skipEvents & Duke3DMenuSystem::IntroFinishSound) != 0 &&
                (skipEvents & Duke3DMenuSystem::IntroRestorePalette) != 0,
            "skipping the title intro queues its sound and palette restoration");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "new game opens the episode list");
    BuildInputEvent down;
    down.type = BuildInputEventType::KeyDown;
    down.key = BuildKey::Down;
    menu.HandleInput(down);
    Require(menu.GetSelectedEpisodeMap() == "E2L1.MAP",
            "episode menu keeps the selected map");
    menu.HandleInput(enter);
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
    Require(menuRenderAssets.Initialize(menuRenderImports),
            "the skill-menu rendering fixture initializes its assets");
    menuRenderWorld.tiles.resize(3300);
    const auto addMenuTestTile = [&menuRenderWorld](std::size_t index,
                                                        std::uint32_t width = 1,
                                                        std::uint32_t height = 1)
    {
        BuildTile tile;
        tile.width = width;
        tile.height = height;
        tile.pixels.resize(static_cast<std::size_t>(width) * height);
        menuRenderWorld.tiles[index] = std::move(tile);
    };
    addMenuTestTile(2456, 320, 200);
    addMenuTestTile(2457);
    addMenuTestTile(3281, 320, 200);
    for (std::size_t index = 2929; index <= 3022; ++index)
        addMenuTestTile(index);
    for (std::size_t index = 3270; index < 3274; ++index)
        addMenuTestTile(index);

    RecordingGameView difficultyView;
    Duke3DSettings renderSettings;
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    const auto drewTile = [&difficultyView](std::uint32_t tile)
    {
        return std::find(difficultyView.drawnTiles.begin(),
                         difficultyView.drawnTiles.end(), tile) !=
               difficultyView.drawnTiles.end();
    };
    Require(drewTile(2456) && drewTile(2457),
            "the skill menu draws its metal panel and heading bar");
    const auto panelDraw = std::find_if(difficultyView.tileDraws.begin(),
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
    Require(panelDraw != difficultyView.tileDraws.end() &&
                panelDraw->centerX - panelDraw->width * 0.5f <= 0.01f &&
                panelDraw->centerY - panelDraw->height * 0.5f <= 0.01f &&
                panelDraw->centerX + panelDraw->width * 0.5f >= 639.99f &&
                panelDraw->centerY + panelDraw->height * 0.5f >= 479.99f,
            "the metal menu background covers the full viewport without side bars");
    Require(drewTile(2955),
            "the skill menu draws the first difficulty label");
    Require(std::none_of(difficultyView.drawnTiles.begin(),
                         difficultyView.drawnTiles.end(),
                         [](std::uint32_t tile)
                         {
                             return tile >= 3270 && tile < 3274;
                         }),
            "the skill menu does not draw How to Order artwork");

    menu.OpenLoading("L.A. MELTDOWN");
    difficultyView.drawnTiles.clear();
    difficultyView.tileDraws.clear();
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    const auto loadingDraw = std::find_if(difficultyView.tileDraws.begin(),
        difficultyView.tileDraws.end(),
        [](const RecordingGameView::TileDraw &draw) { return draw.tile == 3281; });
    Require(loadingDraw != difficultyView.tileDraws.end() &&
                loadingDraw->centerX == 320.0f && loadingDraw->centerY == 240.0f &&
                loadingDraw->width == 640.0f && loadingDraw->height == 480.0f,
            "the loading screen uses the full-screen LOADSCREEN art");
    Require(drewTile(2944),
            "the loading screen displays the ENTERING label with the original font");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Loading,
            "the loading screen cannot be dismissed while a map transition is pending");

    menu.OpenLoading("LOADING...", true);
    difficultyView.drawnTiles.clear();
    difficultyView.tileDraws.clear();
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    Require(drewTile(3281) && drewTile(2951),
            "the demo/save loading screen displays LOADSCREEN and LOADING text");

    // Shareware does not include the later LOADSCREEN ART tile. Its loading
    // state must use the existing metal panel rather than an ordering card.
    menuRenderWorld.tiles[3281] = {};
    menu.OpenLoading("L.A. MELTDOWN");
    difficultyView.drawnTiles.clear();
    difficultyView.tileDraws.clear();
    menu.Render(difficultyView, &menuRenderAssets, 640, 480, renderSettings);
    Require(drewTile(2456) && !drewTile(3270) && !drewTile(3281),
            "shareware loading uses the metal panel when LOADSCREEN is not part of its ART set");

    menu.OpenMain(false);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "the main menu can be reopened after dismissing the loading screen");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Difficulty,
            "episode selection is still available after the loading screen is dismissed");
    menu.HandleInput(down);
    menu.ConsumeEvents();
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::StartNewGame &&
                menu.GetSelectedDifficulty() == 2,
            "skill selection starts a new game at the chosen difficulty");
    const std::uint32_t skillEvents = menu.ConsumeEvents();
    Require((skillEvents & Duke3DMenuSystem::SkillVoiceHard) != 0 &&
                (skillEvents & Duke3DMenuSystem::MenuConfirmSound) == 0,
            "the third skill queues Duke's original voice line instead of the generic confirm sound");

    menu.OpenMain(false);
    menu.HandleInput(down);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Options opens from the original main menu");
    BuildInputEvent optionsHomeForTest;
    optionsHomeForTest.type = BuildInputEventType::KeyDown;
    optionsHomeForTest.key = BuildKey::Home;
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleDetail,
            "the first original Options row toggles Detail");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleShadows,
            "the second original Options row toggles Shadows");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::CycleScreenTilting,
            "the third original Options row cycles Screen Tilting");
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
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::ScreenSizeDown &&
                menu.HandleInput(right) == Duke3DMenuSystem::Action::ScreenSizeUp,
            "the original screen-size widget responds to Left and Right");
    menu.HandleInput(down);
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::BrightnessDown,
            "the original brightness widget responds to Left");
    menu.HandleInput(down);
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::SensitivityDown &&
                menu.HandleInput(right) == Duke3DMenuSystem::Action::SensitivityUp,
            "the original mouse-sensitivity widget responds to Left and Right");

    menu.HandleInput(optionsEscape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from the ten-row Options page to its parent");

    menu.HandleInput(down);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Options can be reopened");
    menu.HandleInput(optionsEscape);
    menu.OpenMain(false);
    menu.HandleInput(down);
    menu.HandleInput(enter);
    menu.HandleInput(optionsHome);
    for (int index = 0; index < 7; ++index) menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Sounds,
            "the Sounds row opens the original seven-row submenu");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleSound,
            "the Sounds submenu toggles sound effects");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleMusic,
            "the Sounds submenu toggles music");
    menu.HandleInput(down);
    Require(menu.HandleInput(left) == Duke3DMenuSystem::Action::SoundVolumeDown,
            "the original sound-volume slider responds to Left");
    menu.HandleInput(down);
    Require(menu.HandleInput(right) == Duke3DMenuSystem::Action::MusicVolumeUp,
            "the original music-volume slider responds to Right");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleDukeTalk,
            "the Sounds submenu toggles Duke Talk");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleAmbience,
            "the Sounds submenu toggles Ambience");
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleReverseStereo,
            "the Sounds submenu toggles Flip Stereo");
    menu.HandleInput(optionsEscape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Escape returns from Sounds to Options");

    menu.HandleInput(optionsHome);
    for (int index = 0; index < 8; ++index) menu.HandleInput(down);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "the Parental Lock row opens its dedicated page");
    menu.SetParentalLockState(false, false);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleParentalLock,
            "Adult Mode can be enabled before a password has been configured");
    menu.SetParentalLockState(true, false);
    menu.HandleInput(down);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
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
    Require(menu.HandleInput(passwordText) == Duke3DMenuSystem::Action::None &&
                menu.GetPasswordInput() == "hunter2",
            "password text input accepts printable characters and stops at the NUL terminator");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SubmitParentalPassword,
            "Enter submits first-time parental password setup");
    menu.FinishPasswordEntry();
    menu.SetParentalLockState(true, true);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "password setup returns to the Adult Mode page");
    menu.HandleInput(optionsHome);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalPassword,
            "turning Adult Mode off with a password configured requests the password challenge");
    passwordText.text[0] = 'w';
    passwordText.text[1] = 'r';
    passwordText.text[2] = 'o';
    passwordText.text[3] = 'n';
    passwordText.text[4] = 'g';
    passwordText.text[5] = '\0';
    Require(menu.HandleInput(passwordText) == Duke3DMenuSystem::Action::None &&
                menu.GetPasswordInput() == "wrong",
            "password challenge accepts a candidate for verification");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SubmitParentalPassword,
            "password challenge submits the candidate for game-side verification");
    menu.FinishPasswordEntry();
    menu.SetParentalLockState(true, true);
    menu.HandleInput(optionsHome);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalPassword,
            "Adult Mode remains locked until the candidate has been verified");
    menu.HandleInput(optionsEscape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ParentalLock,
            "Escape cancels password entry without leaving the Parental Lock page");
    menu.HandleInput(optionsEscape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Options,
            "Escape returns from Parental Lock to Options");

    menu.HandleInput(optionsHome);
    menu.HandleInput(optionsEnd);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::ToggleRecording,
            "the tenth Options row exposes demo recording");
    menu.HandleInput(optionsEscape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape exits the original Options page without an extra Back row");

    BuildInputEvent escape;
    escape.type = BuildInputEventType::KeyDown;
    escape.key = BuildKey::Escape;

    menu.OpenMain(false);
    for (int index = 0; index < 3; ++index) menu.HandleInput(down);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::HowToOrder,
            "the shareware main menu opens its original How to Order pages");
    const std::uint32_t navigationEvents = menu.ConsumeEvents();
    Require((navigationEvents & Duke3DMenuSystem::MenuMoveSound) != 0 &&
                (navigationEvents & Duke3DMenuSystem::MenuConfirmSound) != 0,
            "menu navigation and confirmation queue stock UI sounds");
    menu.HandleInput(down);
    Require(menu.GetContentPage() == 1,
            "How to Order advances through the original ART title cards");
    menu.HandleInput(escape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from How to Order to the main menu");

    Duke3DMenuSystem registeredMenu;
    registeredMenu.SetSharewareEdition(false);
    registeredMenu.SetEpisodes({ { "Episode 1", "E1L1.MAP" } });
    registeredMenu.OpenMain(false);
    for (int index = 0; index < 3; ++index) registeredMenu.HandleInput(down);
    registeredMenu.HandleInput(enter);
    Require(registeredMenu.GetScreen() == Duke3DMenuSystem::Screen::Help,
            "registered editions show Help instead of How to Order");
    Require(registeredMenu.GetContentPage() == 0,
            "the registered Help screen starts on the original story page");
    registeredMenu.HandleInput(down);
    Require(registeredMenu.GetContentPage() == 1,
            "the registered Help screen advances to the original control page");
    registeredMenu.HandleInput(enter);
    Require(registeredMenu.GetContentPage() == 0,
            "the original Help pages wrap when advanced");
    registeredMenu.HandleInput(escape);
    Require(registeredMenu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from the original Help pages to the main menu");

    Duke3DMenuSystem atomicMenu;
    atomicMenu.SetSharewareEdition(false);
    atomicMenu.SetEpisodes({
        { "L.A. MELTDOWN", "E1L1.MAP" },
        { "LUNAR APOCALYPSE", "E2L1.MAP" },
        { "SHRAPNEL CITY", "E3L1.MAP" },
        { "THE BIRTH", "E4L1.MAP" }
    });
    atomicMenu.OpenMain(false);
    atomicMenu.HandleInput(enter);
    BuildInputEvent lastEpisode;
    lastEpisode.type = BuildInputEventType::KeyDown;
    lastEpisode.key = BuildKey::End;
    atomicMenu.HandleInput(lastEpisode);
    Require(atomicMenu.GetSelectedEpisodeMap() == "E4L1.MAP",
            "Atomic episode selection exposes the fourth episode when its map is available");

    menu.OpenMain(false);
    for (int index = 0; index < 4; ++index) menu.HandleInput(down);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Credits &&
                menu.GetContentPage() == 0,
            "the Credits entry opens the first original credits page");
    menu.HandleInput(down);
    Require(menu.GetContentPage() == 1,
            "credits navigation advances through the original ART pages");
    menu.HandleInput(down);
    Require(menu.GetContentPage() == 2,
            "credits navigation reaches the final original ART page");
    menu.HandleInput(down);
    Require(menu.GetContentPage() == 0,
            "credits navigation wraps to the first original ART page");
    menu.HandleInput(escape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape returns from Credits to the main menu");

    BuildInputEvent end;
    end.type = BuildInputEventType::KeyDown;
    end.key = BuildKey::End;
    menu.OpenMain(false);
    menu.HandleInput(end);
    menu.HandleInput(enter);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::ConfirmQuit,
            "quit opens the original yes/no confirmation prompt");
    BuildInputEvent keyN;
    keyN.type = BuildInputEventType::KeyDown;
    keyN.key = BuildKey::N;
    Require(menu.HandleInput(keyN) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "N declines the quit prompt and returns to the main menu");

    menu.OpenMain(false);
    menu.HandleInput(end);
    menu.HandleInput(enter);
    Require(menu.HandleInput(escape) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Main,
            "Escape declines the quit prompt");

    menu.OpenMain(false);
    menu.HandleInput(end);
    menu.HandleInput(enter);
    BuildInputEvent keyY;
    keyY.type = BuildInputEventType::KeyDown;
    keyY.key = BuildKey::Y;
    Require(menu.HandleInput(keyY) == Duke3DMenuSystem::Action::Quit,
            "Y confirms the quit prompt");

    menu.OpenMain(false);
    menu.HandleInput(end);
    menu.HandleInput(enter);
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::Quit,
            "Enter confirms the quit prompt");

    menu.OpenMain(false);
    menu.HandleInput(down);
    Require((menu.ConsumeEvents() & Duke3DMenuSystem::MenuMoveSound) != 0,
            "moving the menu cursor queues the original selection sound");
    menu.OpenPause();
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::ConfirmAbort,
            "in-game New Game asks to abort the current game first");
    Require(menu.HandleInput(keyN) == Duke3DMenuSystem::Action::Resume,
            "N on the abort prompt closes the in-game menu");
    menu.OpenPause();
    menu.HandleInput(enter);
    Require(menu.HandleInput(keyY) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::Episode,
            "confirming the abort prompt opens episode selection");
    menu.HandleInput(escape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Pause,
            "backing out of episode selection returns to the in-game menu");
    menu.HandleInput(down);
    Require(menu.GetSelection() == 1, "in-game menu moves from New Game to Save Game");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::None &&
                menu.GetScreen() == Duke3DMenuSystem::Screen::SaveGame,
            "the second in-game menu action opens the Save Game slot screen");
    Require(menu.HandleInput(enter) == Duke3DMenuSystem::Action::SaveSlot,
            "the first Save Game slot returns the save action");
    menu.HandleInput(escape);
    Require(menu.GetScreen() == Duke3DMenuSystem::Screen::Pause,
            "backing out of Save Game returns to the in-game menu");
    Require(menu.HandleInput(escape) == Duke3DMenuSystem::Action::Resume,
            "escape resumes gameplay from the in-game menu");
}

static void TestEnemyProjectiles()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for enemy projectile test");
    BuildWorld &world = engine.GetWorld();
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
    Require(enemyIndex >= 0, "ranged enemy sprite is created");

    BuildSprite blocker;
    blocker.position = { 600.0, 0.0, -1000.0 };
    blocker.sector = 0;
    blocker.status = 1;
    blocker.texture = 1;
    blocker.flags = 1;
    blocker.xRepeat = 64;
    blocker.yRepeat = 64;
    blocker.clipDistance = 32;
    const std::int32_t blockerIndex = imports.sprites->Create(blocker);
    Require(blockerIndex >= 0, "blocking sprite is created between the enemy and player");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for enemy projectile test");
    Duke3DActorSystem actors;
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
    ranged.projectileSpeed = 12000.0;
    ranged.projectileDamage = 9;
    Require(actors.RegisterDefinition(ranged), "ranged enemy definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "ranged enemy is registered");
    const std::vector<Duke3DActorSaveState> initialActorState = actors.CaptureSaveState();

    for (int frame = 0; frame < 40; ++frame)
        actors.FixedUpdate(1.0 / 60.0, player);

    Require(player.GetState().GetHealth() == 100,
            "a blocking sprite stops an enemy projectile before it reaches the player");
    Require(actors.GetState(static_cast<std::size_t>(enemyIndex)) == Duke3DActorState::Attack,
            "ranged enemy enters its attack state");

    BuildSprite *blockingSprite = imports.sprites->Get(
        static_cast<std::size_t>(blockerIndex));
    Require(blockingSprite != nullptr, "blocking sprite remains available for the open-path test");
    blockingSprite->flags = static_cast<std::uint16_t>(blockingSprite->flags | 0x8000u);
    blockingSprite->xRepeat = 0;
    blockingSprite->yRepeat = 0;

    actors.ResetTransientState();
    Require(actors.RestoreSaveState(initialActorState),
            "enemy returns to its initial state for the unobstructed projectile test");
    player.GetMutableState().StartNewGame();
    for (int frame = 0; frame < 40; ++frame)
        actors.FixedUpdate(1.0 / 60.0, player);
    const std::int32_t healthAtSixtyUpdates = player.GetState().GetHealth();
    Require(healthAtSixtyUpdates < 100,
            "an unobstructed enemy projectile can hit and damage the player");

    actors.ResetTransientState();
    Require(actors.RestoreSaveState(initialActorState),
            "enemy returns to its initial state for the 30 Hz projectile comparison");
    player.GetMutableState().StartNewGame();
    for (int frame = 0; frame < 20; ++frame)
        actors.FixedUpdate(1.0 / 30.0, player);
    Require(player.GetState().GetHealth() == healthAtSixtyUpdates,
            "enemy projectile damage is identical after equal elapsed time at 30 and 60 updates per second");

    BuildSprite *endpointBlocker = imports.sprites->Get(
        static_cast<std::size_t>(blockerIndex));
    Require(endpointBlocker != nullptr,
            "blocking sprite remains available for the segment endpoint test");
    endpointBlocker->position = { 150.0, 0.0, -1536.0 };
    endpointBlocker->flags = 1u;
    endpointBlocker->xRepeat = 64;
    endpointBlocker->yRepeat = 64;
    endpointBlocker->clipDistance = 32;
    actors.ResetTransientState();
    Require(actors.RestoreSaveState(initialActorState),
            "enemy returns to its initial state for the segment endpoint test");
    player.GetMutableState().StartNewGame();
    for (int frame = 0; frame < 40; ++frame)
        actors.FixedUpdate(1.0 / 60.0, player);
    Require(player.GetState().GetHealth() == 100,
            "a blocker is hit before player contact when the projectile segment ends inside the hit sphere");

    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}


static void TestWeaponVisualDefinitions()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for weapon visual test");
    BuildWorld &world = engine.GetWorld();
    BuildTestRoom(world);

    const std::filesystem::path contentDirectory =
        std::filesystem::temp_directory_path() / "duke3d_weapon_visual_tests";
    std::filesystem::create_directories(contentDirectory);
    engine.GetImports().platform->SetGameContentDirectory(contentDirectory);
    {
        std::ofstream definitions(contentDirectory / "DUKE3D.WEAPONS", std::ios::trunc);
        definitions << "pistol 50 51 -1 -1 pistol_test\n";
        definitions << "rpg 52 53 54 55 rpg_test\n";
        Require(definitions.good(), "weapon visual test definitions are written");
    }

    for (std::size_t tileIndex = 50; tileIndex <= 55; ++tileIndex)
    {
        BuildTile tile;
        tile.width = 32;
        tile.height = 64;
        tile.pixels.resize(32u * 64u, 1);
        Require(engine.GetExports().assets->StoreTile(tileIndex, std::move(tile)),
                "weapon view tile is stored");
    }

    BuildGameImports imports = MakeGameImports(engine.GetImports());
    Duke3DPlayerController player;
    Require(player.Initialize(imports), "weapon visual player initializes");
    Require(player.GetMutableState().SelectWeapon(Duke3DWeapon::Pistol),
            "pistol can be selected for weapon visual validation");
    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "weapon visual actor system initializes");
    Duke3DWeaponSystem weapons;
    Require(weapons.Initialize(imports, player, actors),
            "weapon system reads configured view definitions");
    Require(weapons.GetHudTile() == 50, "idle weapon tile is selected from configuration");

    BuildInputEvent press;
    press.type = BuildInputEventType::MouseButtonDown;
    press.mouseButton = 1;
    weapons.HandleInput(press);
    weapons.FixedUpdate(0.01);
    Require(weapons.GetHudTile() == 51, "firing switches to the configured fire tile");
    Require(weapons.GetHudRecoil() > 0.0f, "firing starts the weapon recoil animation");

    weapons.ResetTransientState();
    player.GetMutableState().UnlockWeapon(Duke3DWeapon::RPG);
    player.GetMutableState().AddAmmo(Duke3DAmmo::Rockets, 1);
    BuildInputEvent selectRpg;
    selectRpg.type = BuildInputEventType::KeyDown;
    selectRpg.key = BuildKey::Digit5;
    weapons.HandleInput(selectRpg);
    weapons.FixedUpdate(0.1);
    weapons.FixedUpdate(0.1);
    weapons.HandleInput(press);
    weapons.FixedUpdate(0.01);
    Require(weapons.GetActiveProjectileCount() == 1,
            "configured RPG projectile is launched");
    Require(world.sprites.size() == 2,
            "projectile visuals are appended after the player sprite");
    Require(world.sprites.back().texture == 54 && world.sprites.back().extra ==
                std::numeric_limits<std::int16_t>::min(),
            "projectile visual uses the configured tile and transient marker");

    BuildInputEvent release;
    release.type = BuildInputEventType::MouseButtonUp;
    release.mouseButton = 1;
    weapons.HandleInput(release);
    weapons.Shutdown();
    actors.Shutdown();
    player.Shutdown();
    engine.Shutdown();
    std::error_code error;
    std::filesystem::remove_all(contentDirectory, error);
}

static void TestAtomicDmoFiles()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for Atomic DMO test");
    const BuildGameImports imports = MakeGameImports(engine.GetImports());

    BuildDmoHeader header;
    Require(BuildDemoSystem::MakeHeaderForMap("E1L1.MAP", 2, header),
            "stock episode map produces an Atomic DMO header");
    Require(header.volumeNumber == 0 && header.levelNumber == 0 &&
                header.playerSkill == 2 && header.boardName.empty(),
            "stock map metadata uses the original volume and level fields");
    BuildDmoHeader secretLevelHeader;
    Require(BuildDemoSystem::MakeHeaderForMap("E4L11.MAP", 3, secretLevelHeader) &&
                secretLevelHeader.volumeNumber == 3 &&
                secretLevelHeader.levelNumber == 10 &&
                secretLevelHeader.boardName.empty(),
            "two-digit secret levels use original DMO volume and level fields");

    BuildDemoSystem *dmo = imports.demos;
    Require(dmo != nullptr && dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "game imports expose the initialized engine-owned demo service");
    std::string error;
    Require(dmo->BeginRecording(header, &error), "Atomic DMO recording starts");
    const std::filesystem::path emptyPath =
        std::filesystem::temp_directory_path() / "duke3d_empty.DMO";
    Require(!dmo->EndRecording(emptyPath.string(), &error) &&
                dmo->GetMode() == BuildDemoSystem::Mode::Recording,
            "empty recordings are rejected without writing an invalid DMO file");
    dmo->Stop();
    Require(!BuildDemoSystem::MakeHeaderForMap("E1L1.MAP", 4, secretLevelHeader),
            "DMO header rejects unsupported difficulty values");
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
        Require(dmo->RecordFrame(input), "Atomic DMO accepts each bounded input record");
    }

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "duke3d_atomic_v1_5_test.DMO";
    Require(dmo->EndRecording(path.string(), &error),
            "Atomic DMO recording writes a native DMO file");
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "Atomic DMO returns to idle after writing");

    std::vector<std::uint8_t> bytes;
    Require(imports.fileSystem->ReadFile(path.string(), bytes) &&
                bytes.size() > 675 + FrameCount * BuildDemoSystem::RecordSize / 2,
            "written DMO has a full header and compressed record payload");
    const std::uint32_t ticCount = static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
    Require(ticCount == FrameCount && bytes[4] == BuildDemoSystem::AtomicVersion,
            "DMO header contains the original 32-bit tic count and version 117");
    Require(bytes[5] == 0 && bytes[6] == 0 && bytes[7] == 2 &&
                bytes[10] == 1 && bytes[11] == 0 && bytes[546] == 0,
            "DMO header stores episode, level, skill, single-player count and empty stock board name");

    Require(dmo->BeginPlayback(path.string(), &error),
            "Atomic DMO reader opens a file produced by the native writer");
    Require(dmo->GetHeader().playerCount == 1 &&
                dmo->GetStartingMap() == "E1L1.MAP" &&
                dmo->GetFrameCount() == FrameCount,
            "DMO reader restores the stock map metadata and exact frame count");
    for (std::size_t frame = 0; frame < FrameCount; ++frame)
    {
        BuildDmoInput input;
        Require(dmo->ConsumeFrame(input), "DMO playback supplies every frame");
        Require(input.angle == static_cast<std::int8_t>(static_cast<int>(frame % 80) - 40) &&
                    input.horizon == static_cast<std::int8_t>(static_cast<int>(frame % 40) - 20) &&
                    input.forward == (frame % 2 == 0 ? 1200 : -1200) &&
                    input.sideways == static_cast<std::int16_t>(static_cast<int>(frame % 200) - 100) &&
                    input.bits == (1u << static_cast<unsigned int>(frame % 32)),
                "DMO reader restores the exact 10-byte input record");
    }
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle,
            "DMO playback returns to idle after the last tic");

    Require(dmo->BeginRecording(header, &error),
            "Atomic DMO time-sampled recording starts");
    BuildDmoInput fixedRateInput;
    fixedRateInput.angle = 16;
    fixedRateInput.horizon = -4;
    fixedRateInput.forward = 40;
    fixedRateInput.sideways = -12;
    fixedRateInput.bits = 1u << 5;
    for (int index = 0; index < 60; ++index)
        Require(dmo->RecordTimeStep(1.0 / 60.0, fixedRateInput),
                "60 Hz engine updates can be accumulated into 26 Hz DMO tics");
    Require(dmo->GetFrameCount() == 26,
            "one second of 60 Hz simulation produces exactly 26 original DMO tics");
    const std::filesystem::path sampledPath =
        std::filesystem::temp_directory_path() / "duke3d_atomic_sampled.DMO";
    Require(dmo->EndRecording(sampledPath.string(), &error),
            "time-sampled DMO recording is written");
    Require(dmo->BeginPlayback(sampledPath.string(), &error),
            "time-sampled DMO playback is opened");
    for (int index = 0; index < 60; ++index)
    {
        BuildDmoInput input;
        Require(dmo->AdvancePlaybackTime(1.0 / 60.0, input),
                "60 Hz playback clock supplies the current 26 Hz DMO tic");
        Require(input.angle == 16 && input.horizon == -4 &&
                    input.forward == 40 && input.sideways == -12 &&
                    input.bits == (1u << 5),
                "time-sampled playback preserves the current DMO tic until its 26 Hz boundary");
    }
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle &&
                dmo->GetPlaybackPosition() == 26,
            "one second of 60 Hz playback consumes exactly 26 DMO tics");

    BuildDmoHeader sharewareHeader = header;
    sharewareHeader.version = BuildDemoSystem::SharewareVersion;
    Require(dmo->BeginRecording(sharewareHeader, &error),
            "shareware version-28 DMO recording starts");
    BuildDmoInput sharewareInput;
    sharewareInput.forward = 40;
    sharewareInput.bits = 1u << 2;
    Require(dmo->RecordFrame(sharewareInput),
            "shareware DMO accepts a single input record");
    const std::filesystem::path sharewarePath =
        std::filesystem::temp_directory_path() / "duke3d_shareware_v28.DMO";
    Require(dmo->EndRecording(sharewarePath.string(), &error),
            "shareware version-28 DMO file is written");
    Require(dmo->BeginPlayback(sharewarePath.string(), &error) &&
                dmo->GetHeader().version == BuildDemoSystem::SharewareVersion,
            "DMO reader supports the original VOLUMEONE version byte 28");
    Require(BuildDemoSystem::IsSupportedVersion(BuildDemoSystem::EarlierSharewareVersion) &&
                BuildDemoSystem::IsSupportedVersion(BuildDemoSystem::EarlierAtomicVersion) &&
                !BuildDemoSystem::IsSupportedVersion(29),
            "earlier version bytes 27 and 116 stay readable and others are rejected");
    BuildDmoInput sharewareRead;
    Require(dmo->ConsumeFrame(sharewareRead) && sharewareRead.forward == 40 &&
                sharewareRead.bits == (1u << 2),
            "shareware DMO preserves its input record");
    dmo->Stop();

    std::vector<std::uint8_t> incompatible = bytes;
    incompatible[4] = 0;
    const std::filesystem::path incompatiblePath =
        std::filesystem::temp_directory_path() / "duke3d_old_version.DMO";
    Require(imports.fileSystem->WriteFile(incompatiblePath.string(), incompatible),
            "incompatible DMO fixture is written");
    Require(!dmo->BeginPlayback(incompatiblePath.string(), &error) && !error.empty(),
            "an Atomic file with its version byte cleared is not misread as a 1.0/1.1 demo");

    std::vector<std::uint8_t> truncated(bytes.begin(), bytes.begin() + 100);
    const std::filesystem::path truncatedPath =
        std::filesystem::temp_directory_path() / "duke3d_truncated.DMO";
    Require(imports.fileSystem->WriteFile(truncatedPath.string(), truncated),
            "truncated DMO fixture is written");
    Require(!dmo->BeginPlayback(truncatedPath.string(), &error),
            "Atomic DMO reader rejects a truncated header");

    std::error_code removeError;
    std::filesystem::remove(path, removeError);
    std::filesystem::remove(emptyPath, removeError);
    std::filesystem::remove(incompatiblePath, removeError);
    std::filesystem::remove(truncatedPath, removeError);
    std::filesystem::remove(sampledPath, removeError);
    std::filesystem::remove(sharewarePath, removeError);
    engine.Shutdown();
}

// Input block produced with the 1.0/1.1 LZW layout: 180 records of ten bytes,
// stored as byte deltas. The pseudo-random content grows the dictionary past
// the 512 and 1024 entry marks so both code-width changes are exercised.
static std::vector<std::uint8_t> LegacyDmoFixtureBody()
{
    static const char Hex[] =
    "6906080702068f0c68fa976100a4097f00a08a37c11fa27e90da050220024385021c0400d0088040bc6afcb06dd4080b"
    "1fb500c4f889a46041c9bf5103447ac8e782c0a27d22b3b4fbf2ef1e00508a220040e6c1843f2b00c0d87907a05f3e43"
    "0384181069861e237d370288fc500f818040373732a9c021c0b1022287dcdb1360803e9119d83510c0484096723e0038"
    "b040839f2d01a736080310661e9c7ffefe8934e0c01701058937ce53508f5f37981b0bf1ab35e095db8d89d0890090e7"
    "80480203ea08c0d36fd92d04007ef49ba20f13bf1a49f001a830c1838075a531eb8b4440944800880e28d8b753a42b03"
    "5efee500abb15f394b005641d638a4003f02c20c00636701c01f0dc7f855020084823a0094ea2510702fe54671f74205"
    "e0a21d00040156fc334e561b3d93003b02f093d1468e2c20883f6ef0374e3d0c0890c900118493153008ac01c004fabc"
    "f3416277c403053fe528a8112008c46100062902200f00ebf873843f22e5d14018019073d646c16493c33fe84c07000d"
    "09d4f18f00045c43450500ec72c13fff94a04f0aacac038018fc7842c02ec68112cf3ffa6c4080486c4cd0cb01f80ca8"
    "d116078c00801e376e440336b60070449b0048710020f994030003c11c554402f60860c43ff4fca00a002dc0f3c63f8b"
    "f423521024e0e580991bf5b30f12fff0509f462ad82385012a5ca6912f0544f3cf13c69d904f3e0134e00f0fe64d044f"
    "12fe80410031819803402709c483208c4fd003610ec619e0410e02a4918f4894c4934c3f3a18470606a40ca040aa00bc"
    "914d3bfaac1300256cbc3a440455fcd342006c50120b003340108a00a3880a8010eb9822803f30064201320104c21f12"
    "e30c03800dfcad53c20efd2c62dc35fac4508013046061870c82a2c3073fb4fc838a22ce0090053f740ca044a51b2963"
    "c133fd40c1df2c04b83240377b8ed38e33fbb022d5460ddc438a0057e4ab4903501060cc009c1c1305007734b0423f25"
    "fc43460eaf00d0c43a37f823caca1ab542c11b039801232c0af000002bfc81b14e2d024403e30d0e980200317b6a004f"
    "19fc5c004030aaf001c0191750aa8d3f3f58410800466433ce006b8bd482001300200c9d1a6561003a0370611c10fa44"
    "b38f03fcc140401905e8009c468b30800800e7e443411e7b00508c3e0e04b04101ec1c520800920440473f045c0e0021"
    "1768e18f187bcad10e06fe9cb3671afb1460003fc5c303c131ff24b1e72ae6d000c032fe60320110003cb04001ff9884"
    "463bc00010c9015bf8b3c3a623fd638d00d4f047883bade0070e8c130a0bf0020003909e3d503080397846238df0073e"
    "f227940abc0100b95000270ad08900e0601d9100403212e0087ebc46240f08802a04103d91c42101f000003bbed5096e"
    "8cc21f75289e0b14200a029ca1784848400af211097fac43114800801aecc1800178c30015b0032e04378f730ce00f45"
    "02020910a18f53c02816eca047004c00a32be82319f1cb971a3690800250803fa26847085272001fe8030f0098470490"
    "46067d80c775f348c727f6e10418398200659bc4d700c08202a00200af80910403100002c048050a781634f6b48004d4"
    "020020f08704eee180bc78c30bfc38873fdc91001965e20223f8473060e48501d42000d2d8533de8c18c0104813f04b0"
    "0753a0513c38f8c39176300e303e50817faca0009b58800600300573f020005ad04719ea11ac7a2c600a0108c7fd0030"
    "027b100300d8d8d3160aa08b01ec624f6c880736fc21837c996002b818c00d7ca4111a142009fae0c73f2ae00a140000"
    "05f89004007c118075482124ab30403902f00c696d6415fed02017c46987748cae1a8a0cc30810b38b7d026003e54842"
    "3fe8513c62ec4352b9e8871faee0060070a2028930000f0a20885424f41e04b0813eccc11f8f21c1007113893de40102"
    "7ec8c08100d0c700b24000c98984050d58435f8ac70675d08100bd2100027600801afcc31dfc40203ff0510c00680004"
    "02a19f4806600f1cf2813f58d0071900c08792e6621e6410c037f63402080cb50b8a944401fc3388002d61ac8bc8c710"
    "fe118b7e74a0166c0d0a390000896fad401f7d28401e8ab7b713e8e305e2fc47006665877aaa85001f10272f0c80ce4e"
    "f0830b1b38c3a328909222008014e5c80400b6c08f25ec0316fc01c1039450805994741edcb8037199278273100014fc"
    "59c33b1cd10f60f0c71d1130403f4491187c9000006b40872108208bc420801b0068c302aaf10fee88a40ff8a84200dc"
    "619c3d200086c528529100";
    std::vector<std::uint8_t> body;
    const auto nibble = [](char c) -> std::uint8_t
    { return static_cast<std::uint8_t>(c <= '9' ? c - '0' : c - 'a' + 10); };
    for (std::size_t index = 0; index + 1 < sizeof(Hex) - 1; index += 2)
        body.push_back(static_cast<std::uint8_t>((nibble(Hex[index]) << 4) | nibble(Hex[index + 1])));
    return body;
}

static void TestAutomapDiscovery()
{
    // Three sectors in a row: 0 - 1 - 2, joined by portal walls.
    BuildWorld world;
    for (int index = 0; index < 3; ++index)
    {
        BuildSector sector;
        sector.firstWall = static_cast<std::uint32_t>(index * 2);
        sector.wallCount = 2;
        sector.ceilingZ = -8192;
        sector.floorZ = 0;
        world.sectors.push_back(sector);
    }
    world.walls.resize(6);
    for (std::uint32_t wall = 0; wall < 6; ++wall)
        world.walls[wall].point2 = wall ^ 1u;
    // Wall 1 <-> 2 joins sectors 0 and 1; wall 3 <-> 4 joins sectors 1 and 2.
    world.walls[1].nextWall = 2; world.walls[1].nextSector = 1;
    world.walls[2].nextWall = 1; world.walls[2].nextSector = 0;
    world.walls[3].nextWall = 4; world.walls[3].nextSector = 2;
    world.walls[4].nextWall = 3; world.walls[4].nextSector = 1;
    world.sprites.resize(2);
    world.sprites[0].sector = 0;
    world.sprites[1].sector = 2;

    Duke3DAutomapDiscovery discovery;
    discovery.Update(world, 0);
    Require(discovery.IsSectorSeen(0) && discovery.IsSectorSeen(1) && !discovery.IsSectorSeen(2),
            "Automap discovery should reveal the player's sector and its open neighbors only");
    Require(world.automapWallVisibility.size() == 6 && world.automapWallVisibility[4] == 1 &&
            world.automapWallVisibility[5] == 0,
            "Automap discovery should publish wall visibility for revealed sectors");
    Require(world.automapSpriteVisibility[0] == 1 && world.automapSpriteVisibility[1] == 0,
            "Automap discovery should hide sprites in unexplored sectors");

    discovery.Update(world, 1);
    Require(discovery.IsSectorSeen(2), "Walking into sector 1 should reveal sector 2");

    // A blocking flag or the hidden lotag keeps a neighbor unrevealed.
    Duke3DAutomapDiscovery blocked;
    world.walls[1].flags = 1;
    blocked.Update(world, 0);
    Require(!blocked.IsSectorSeen(1), "Blocking portal walls should not reveal the neighbor");
    world.walls[1].flags = 0;
    world.sectors[1].lotag = 32767;
    blocked.Reset();
    blocked.Update(world, 0);
    Require(!blocked.IsSectorSeen(1), "Sectors with lotag 32767 should not be revealed");
    world.sectors[1].lotag = 0;

    discovery.Reset();
    discovery.RevealAll(world);
    Require(discovery.IsSectorSeen(2) && world.automapWallVisibility[5] == 1,
            "RevealAll should show the whole map");
}

static void TestLegacyDmoFiles()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for legacy DMO test");
    const BuildGameImports imports = MakeGameImports(engine.GetImports());
    BuildDemoSystem *dmo = imports.demos;
    Require(dmo != nullptr, "game imports expose the demo service for legacy DMO test");

    const auto makeFile = [](std::uint32_t tics, std::vector<std::uint8_t> body)
    {
        std::vector<std::uint8_t> file = {
            static_cast<std::uint8_t>(tics & 0xffu), static_cast<std::uint8_t>((tics >> 8) & 0xffu),
            static_cast<std::uint8_t>((tics >> 16) & 0xffu), static_cast<std::uint8_t>((tics >> 24) & 0xffu),
            0, 1, 2, 1, 0 };
        file.insert(file.end(), body.begin(), body.end());
        return file;
    };
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "duke3d_legacy.DMO";
    std::string error;
    Require(imports.fileSystem->WriteFile(path.string(), makeFile(180, LegacyDmoFixtureBody())),
            "legacy DMO fixture is written");
    Require(dmo->BeginPlayback(path.string(), &error), "1.0/1.1 DMO playback opens");
    Require(dmo->GetHeader().version == BuildDemoSystem::LegacyVersion &&
                dmo->GetHeader().volumeNumber == 0 && dmo->GetHeader().levelNumber == 1 &&
                dmo->GetHeader().playerSkill == 2 && dmo->GetHeader().playerCount == 1 &&
                dmo->GetStartingMap() == "E1L2.MAP" && dmo->GetFrameCount() == 180,
            "legacy header supplies episode, level, skill and tic count");

    BuildDmoInput input;
    for (std::size_t index = 0; index < 180; ++index)
    {
        Require(dmo->ConsumeFrame(input), "legacy DMO supplies every recorded tic");
        if (index == 0)
            Require(input.angle == -113 && input.horizon == 6 && input.forward == -102 &&
                        input.sideways == 793 && input.bits == 8328080u,
                    "legacy DMO first record keeps its ten-byte field layout");
        if (index == 7)
            Require(input.angle == -104 && input.horizon == -12 && input.forward == 322 &&
                        input.sideways == -898 && input.bits == 1149632u,
                    "legacy DMO delta decoding reproduces a mid-stream record");
        if (index == 179)
            Require(input.angle == 69 && input.horizon == 4 && input.forward == 345 &&
                        input.sideways == -384 && input.bits == 32u,
                    "legacy DMO final record is intact");
    }
    Require(dmo->GetMode() == BuildDemoSystem::Mode::Idle, "legacy playback ends after its last tic");
    dmo->Stop();

    Require(dmo->BeginPlayback(path.string(), &error) && dmo->GetTicsPerSecond() == 30.0,
            "legacy playback runs at its own input rate");
    std::vector<BuildDmoInput> due;
    Require(dmo->TakePlaybackTics(0.01, due) && due.empty(),
            "no tic is handed out before its time");
    Require(dmo->TakePlaybackTics(0.07, due) && due.size() == 2 &&
                dmo->GetMode() == BuildDemoSystem::Mode::Playback,
            "whole tics are handed out as time accumulates");
    Require(dmo->TakePlaybackTics(0.5, due) && due.size() == 15,
            "a long step is delivered in order without losing tics");
    std::size_t delivered = 17;
    while (dmo->GetMode() == BuildDemoSystem::Mode::Playback)
    {
        Require(dmo->TakePlaybackTics(0.5, due), "playback continues until the last tic");
        delivered += due.size();
    }
    Require(delivered == 180 && !dmo->TakePlaybackTics(0.5, due),
            "playback ends exactly after the final tic");
    dmo->Stop();

    BuildDmoHeader legacyHeader;
    legacyHeader.version = BuildDemoSystem::LegacyVersion;
    Require(!dmo->BeginRecording(legacyHeader, &error),
            "the 1.0/1.1 layout is playback only");

    Require(imports.fileSystem->WriteFile(path.string(), makeFile(181, LegacyDmoFixtureBody())) &&
                !dmo->BeginPlayback(path.string(), &error),
            "legacy DMO with more tics than its blocks hold is rejected");
    std::vector<std::uint8_t> shortBody = LegacyDmoFixtureBody();
    shortBody.resize(shortBody.size() - 40);
    Require(imports.fileSystem->WriteFile(path.string(), makeFile(180, shortBody)) &&
                !dmo->BeginPlayback(path.string(), &error),
            "truncated legacy DMO block is rejected");
    std::vector<std::uint8_t> trailing = LegacyDmoFixtureBody();
    trailing.push_back(0);
    Require(imports.fileSystem->WriteFile(path.string(), makeFile(180, trailing)) &&
                !dmo->BeginPlayback(path.string(), &error),
            "legacy DMO with trailing bytes is rejected");

    std::error_code removeError;
    std::filesystem::remove(path, removeError);
    engine.Shutdown();
}

static void TestSaveSlots()
{
    std::string path;
    Require(Duke3DSaveSlots::GetPath(1, path) && path == "Saves/SLOT1.SAV",
            "first save slot has a fixed safe path");
    Require(Duke3DSaveSlots::GetPath(8, path) && path == "Saves/SLOT8.SAV",
            "last save slot has a fixed safe path");
    Require(!Duke3DSaveSlots::GetPath(0, path) &&
                !Duke3DSaveSlots::GetPath(9, path),
            "save slots reject numbers outside the supported range");
}

static void TestSaveAndLoad()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for save test");

    BuildWorld &world = engine.GetWorld();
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
    Require(enemyIndex >= 0, "save test enemy sprite is created");

    Duke3DActorSystem actors;
    Require(actors.Initialize(imports), "actor system initializes for save test");
    Duke3DActorDefinition definition;
    definition.tile = 10;
    definition.health = 40;
    Require(actors.RegisterDefinition(definition), "save test actor definition is accepted");
    Require(actors.BuildActorsFromMap() == 1, "save test actor is registered");

    Duke3DPlayerController player;
    Require(player.Initialize(imports), "player initializes for save test");
    player.Damage(20);
    player.GetMutableState().AddArmor(15);
    player.GetMutableState().AddAmmo(Duke3DAmmo::Shells, 9);
    player.GetMutableState().SetMaximumHealth(150);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 120);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Steroids, 1);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Jetpack, 1);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::ScubaGear, 1);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::NightVision, 1);
    player.GetMutableState().SetHoloDukeAmount(1234);
    Require(player.GetMutableState().SetHoloDukeOn(true),
            "save test activates the HoloDuke before saving");
    player.GetMutableState().AddInventory(Duke3DInventoryItem::ProtectiveBoots, 1);
    player.GetMutableState().AddKeycard(Duke3DKeycard::Red);
    player.GetMutableState().SetLives(2);
    player.GetMutableState().AddScore(400);
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Steroids),
            "save test activates steroids");
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::Jetpack),
            "save test activates jetpack");
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ScubaGear),
            "save test activates scuba gear");
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::NightVision),
            "save test activates night vision");
    Require(player.GetMutableState().UseInventoryItem(Duke3DInventoryItem::ProtectiveBoots),
            "save test activates protective boots");
    Duke3DPlayerState::SaveData physicsSaveData = player.GetState().CaptureSaveData();
    physicsSaveData.airTicksRemaining = 123;
    physicsSaveData.drowningDamageAccumulator = 128;
    physicsSaveData.jetpackStartupTic = 7;
    physicsSaveData.fallDamageRandomSeed = 0x8badf00du;
    Require(player.GetMutableState().RestoreSaveData(physicsSaveData),
            "save test configures non-default traversal counters");
    Require(actors.ApplyEffect(static_cast<std::size_t>(enemyIndex),
                Duke3DActorEffect::Shrunk, 8.0),
            "save test applies an actor condition");
    Require(actors.ApplyRadiusKnockback(static_cast<std::size_t>(enemyIndex), 512, 160),
            "save test gives the actor a pending radial blast impulse");

    Duke3DPickupSystem pickups;
    Require(pickups.Initialize(imports), "pickup system initializes for save test");
    pickups.RestoreCollectedCount(3);

    Duke3DWorldInteraction interactions;
    Require(interactions.Initialize(imports), "interactions initialize for save test");
    Require(interactions.RegisterRule(5, 2, true, -4096.0, 1200.0),
            "save test interaction rule is accepted");
    Require(interactions.ActivateByTag(5, 2), "save test starts a moving surface");
    interactions.FixedUpdate(0.1);

    Duke3DWorldSimulation worldSimulation;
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
    Require(savedBarrelIndex >= 0, "save test explosive sprite is created");
    BuildSprite savedBreakable;
    savedBreakable.position = { 3400.0, 3000.0, 8192.0 };
    savedBreakable.sector = 0;
    savedBreakable.status = 1;
    savedBreakable.texture = 12;
    savedBreakable.xRepeat = 16;
    savedBreakable.yRepeat = 16;
    const std::int32_t savedBreakableIndex = imports.sprites->Create(savedBreakable);
    Require(savedBreakableIndex >= 0, "save test breakable sprite is created");
    Duke3DWorldObjectSystem worldObjects;
    Require(worldObjects.Initialize(imports, player, worldSimulation, actors),
            "world object system initializes for save test");
    Require(worldObjects.RegisterExplosiveTile(11, 30, 75, 256.0),
            "save test explosive barrel rule is registered");
    Require(worldObjects.RegisterBreakableTile(12, 40, 13),
            "save test breakable rule is registered");

    Duke3DWeaponSystem weapons;
    Require(weapons.Initialize(imports, player, actors, &worldObjects),
            "weapon system initializes for save test");
    weapons.SetHeavyBombPickupTile(362);
    Require(weapons.SetHeavyBombRespawnOptions(true, 768, 1405, 3190, 3200, 3210, 1630),
            "save test enables map-owned pipe-bomb respawn");

    BuildSprite savedRespawningPipeBomb;
    savedRespawningPipeBomb.position = { 3800.0, 3000.0, -1536.0 };
    savedRespawningPipeBomb.sector = 0;
    savedRespawningPipeBomb.status = 2;
    savedRespawningPipeBomb.texture = 362;
    savedRespawningPipeBomb.flags = 0x8000u;
    savedRespawningPipeBomb.clipDistance = 0;
    savedRespawningPipeBomb.xRepeat = 9;
    savedRespawningPipeBomb.yRepeat = 9;
    const std::int32_t savedRespawningPipeBombIndex =
        imports.sprites->Create(savedRespawningPipeBomb);
    Require(savedRespawningPipeBombIndex >= 0,
            "save test creates a hidden map-owned HEAVYHBOMB");
    BuildSprite *savedRespawningPipeBombSprite = imports.sprites->Get(
        static_cast<std::size_t>(savedRespawningPipeBombIndex));
    Require(savedRespawningPipeBombSprite != nullptr,
            "save test can access the hidden map-owned HEAVYHBOMB");
    savedRespawningPipeBombSprite->owner =
        static_cast<std::int16_t>(savedRespawningPipeBombIndex);
    Require(weapons.RestoreHeavyBombRespawnSaveState({
                { static_cast<std::size_t>(savedRespawningPipeBombIndex), 321 } }),
            "save test sets a remaining item-respawn countdown");

    Require(worldSimulation.RegisterWallMover(5, 2, 1, 1024.0, 0.0, 512.0),
            "save test moving wall rule is accepted");
    Require(worldSimulation.ActivateByTag(5, 2), "save test starts a moving wall");
    worldSimulation.FixedUpdate(0.1);

    Duke3DPlutoRuntime scripts;
    const std::string scriptSource =
        "event map_start\n"
        "    set quest_stage 17\n"
        "end\n";
    std::string error;
    Require(scripts.LoadFromText(imports, player, interactions, scriptSource, &error),
            "save test script parses");
    scripts.TriggerMapStart();

    Duke3DActorDefinition transporterStarDefinition;
    transporterStarDefinition.tile = 1630;
    transporterStarDefinition.scriptControlled = true;
    Require(actors.RegisterDefinition(transporterStarDefinition),
            "save test registers the CON transporter-star actor");
    BuildSprite transientTransporterStar;
    transientTransporterStar.position = { 128.0, 128.0, 0.0 };
    transientTransporterStar.sector = 0;
    transientTransporterStar.status = 5;
    transientTransporterStar.texture = 1630;
    transientTransporterStar.flags = 130u;
    transientTransporterStar.extra = std::numeric_limits<std::int16_t>::min();
    transientTransporterStar.xRepeat = 48;
    transientTransporterStar.yRepeat = 64;
    const std::int32_t transientTransporterStarIndex =
        imports.sprites->Create(transientTransporterStar);
    Require(transientTransporterStarIndex >= 0 &&
                actors.TrackActorSprite(static_cast<std::size_t>(
                    transientTransporterStarIndex), true),
            "save test registers a transient CON transporter-star actor");

    BuildSprite transientProjectile;
    transientProjectile.position = { 128.0, 128.0, 0.0 };
    transientProjectile.sector = 0;
    transientProjectile.status = 96;
    transientProjectile.texture = 123;
    transientProjectile.extra = std::numeric_limits<std::int16_t>::min();
    Require(imports.sprites->Create(transientProjectile) >= 0,
            "transient projectile sprite is appended after map sprites");

    Duke3DEpisodeSystem episode;
    const std::string episodeText =
        "start SAVE-TEST.MAP\n"
        "level SAVE-TEST.MAP \"Save Test\" 120 NEXT.MAP -\n";
    Require(episode.LoadFromText(episodeText, &error), "save test episode definition parses");
    episode.BeginLevel(world.mapName);
    for (int second = 0; second < 12; ++second) episode.FixedUpdate(1.0);
    episode.AddKill();

    Duke3DSaveSystem saveSystem;
    const std::filesystem::path savePath = "Duke3D_SaveLoad_Test.sav";
    Require(saveSystem.Save(imports, player.GetState(), actors, interactions,
                            pickups, scripts, worldSimulation, worldObjects, episode,
                            weapons, savePath.string(), &error),
            "game state is saved");
    Require(actors.ApplyRadiusKnockback(static_cast<std::size_t>(enemyIndex), 1024, 400),
            "save test changes the actor's live knockback after writing the save");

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
        player.GetState().GetDrowningDamageAccumulator();
    const std::uint8_t savedJetpackStartup = player.GetState().GetJetpackStartupTic();
    const std::uint32_t savedFallDamageSeed =
        player.GetState().GetFallDamageRandomSeed();
    const std::int32_t savedHoloDukeAmount =
        player.GetState().GetHoloDukeAmount();
    const bool savedHoloDukeOn = player.GetState().IsHoloDukeOn();

    player.GetMutableState().Damage(50);
    player.GetMutableState().UpdateTimedEffects(20.0);
    player.GetMutableState().AddInventory(Duke3DInventoryItem::Medkit, 5);
    world.camera.position.x = 1800.0;
    world.sectors[0].ceilingZ = -7000;
    world.walls[1].x += 256;
    imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->position.x = 2400.0;
    actors.ApplyDamage(static_cast<std::size_t>(enemyIndex), 10);
    Require(worldObjects.ApplyDamage(static_cast<std::size_t>(savedBarrelIndex), 30),
            "save test detonates the explosive barrel after saving");
    Require((imports.sprites->Get(static_cast<std::size_t>(savedBarrelIndex))->flags & 0x8000u) != 0,
            "save test hides the detonated barrel before loading");
    Require(worldObjects.ApplyDamage(static_cast<std::size_t>(savedBreakableIndex), 40),
            "save test breaks a configured prop after saving");
    Require(imports.sprites->Get(static_cast<std::size_t>(savedBreakableIndex))->texture == 13,
            "save test changes the breakable's visible tile before loading");
    pickups.RestoreCollectedCount(0);
    scripts.RestoreVariables({ { "quest_stage", 99 } });

    Require(weapons.RestoreHeavyBombRespawnSaveState({
                { static_cast<std::size_t>(savedRespawningPipeBombIndex), 100 } }),
            "save test changes the live HEAVYHBOMB respawn countdown before loading");
    const bool loaded = saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                                        pickups, scripts, worldSimulation, worldObjects, episode,
                                        weapons, savePath.string(), &error);
    if (!loaded) std::cerr << "Save load error: " << error << '\n';
    Require(loaded, "game state is loaded");
    Require(player.GetState().GetHealth() == 80, "load restores player health");
    Require(player.GetState().GetArmor() == 15, "load restores player armor");
    Require(player.GetState().GetAmmo(Duke3DAmmo::Shells) == 9,
            "load restores ammunition");
    Require(player.GetState().GetInventoryCount(Duke3DInventoryItem::Medkit) == 120,
            "load restores first-aid health points above the old item-count limit");
    Require(player.GetState().HasSteroidsActive() &&
                player.GetState().GetSteroidsRemaining() == savedSteroidsTime,
            "load restores timed inventory effects");
    Require(player.GetState().HasJetpackActive(),
            "load restores the active jetpack");
    Require(player.GetState().GetScubaRemaining() == savedScubaTime &&
                player.GetState().GetNightVisionRemaining() == savedNightVisionTime &&
                player.GetState().GetBootsRemaining() == savedBootsTime,
            "load restores scuba, night vision and protective boot timers");
    Require(player.GetState().GetAirTicksRemaining() == savedAirTicks &&
                player.GetState().GetDrowningDamageAccumulator() == savedDrowningAccumulator &&
                player.GetState().GetJetpackStartupTic() == savedJetpackStartup &&
                player.GetState().GetFallDamageRandomSeed() == savedFallDamageSeed,
            "load restores oxygen, drowning progress, jetpack startup and fall-damage random state");
    Require(player.GetState().GetHoloDukeAmount() == savedHoloDukeAmount,
            "load restores the raw HoloDuke inventory timer");
    Require(player.GetState().IsHoloDukeOn() == savedHoloDukeOn,
            "load restores whether the HoloDuke hologram is active");
    const Duke3DWorldObjectSystem::SaveState loadedObjectState =
        worldObjects.CaptureSaveState();
    const BuildSprite *loadedBreakable =
        imports.sprites->Get(static_cast<std::size_t>(savedBreakableIndex));
    const BuildSprite *loadedBarrel =
        imports.sprites->Get(static_cast<std::size_t>(savedBarrelIndex));
    Require(loadedObjectState.explosives.size() == 1 &&
                loadedObjectState.explosives[0].health == 30 &&
                !loadedObjectState.explosives[0].exploded,
            "load restores the explosive barrel's intact health");
    Require(loadedBarrel && loadedBarrel->texture == 11 &&
                (loadedBarrel->flags & 0x8000u) == 0,
            "load restores the barrel sprite after an explosion hid it");
    Require(loadedObjectState.breakables.size() == 1 &&
                loadedObjectState.breakables[0].health == 40 &&
                !loadedObjectState.breakables[0].destroyed &&
                loadedBreakable && loadedBreakable->texture == 12 &&
                (loadedBreakable->flags & 0x8000u) == 0,
            "load restores breakable health and its original visible tile");
    Require(player.GetState().HasKeycard(Duke3DKeycard::Red),
            "load restores collected keycards");
    Require(player.GetState().GetLives() == 2 && player.GetState().GetScore() == 400,
            "load restores lives and score");
    Require(world.camera.position.x == savedCameraX, "load restores the player camera");
    Require(world.sectors[0].ceilingZ == savedCeiling, "load restores sector surface positions");
    Require(world.walls[1].x == savedWallX, "load restores moving wall positions");
    Require(worldSimulation.GetActiveWallMoverCount() == 1,
            "load restores moving wall motion progress");
    Require(world.sprites.size() == 5,
            "save data excludes transient projectiles but keeps map, barrel, breakable, player and pipe-bomb sprites");
    Require(imports.sprites->Get(static_cast<std::size_t>(enemyIndex))->position.x == savedEnemyX,
            "load restores map sprite positions");
    Require(actors.GetHealth(static_cast<std::size_t>(enemyIndex)) == savedActorHealth,
            "load restores actor health");
    Require(actors.GetEffect(static_cast<std::size_t>(enemyIndex)) == Duke3DActorEffect::Shrunk,
            "load restores actor status effects");
    Require(!actors.IsActor(static_cast<std::size_t>(transientTransporterStarIndex)),
            "load drops the transient transporter-star actor instead of keeping a stale sprite reference");
    const auto restoredActorStates = actors.CaptureSaveState();
    const auto restoredEnemyState = std::find_if(
        restoredActorStates.begin(), restoredActorStates.end(),
        [enemyIndex](const Duke3DActorSaveState &entry)
        {
            return entry.spriteIndex == static_cast<std::size_t>(enemyIndex);
        });
    Require(restoredEnemyState != restoredActorStates.end() &&
                restoredEnemyState->knockbackVelocity == 160 &&
                restoredEnemyState->knockbackAngle == 512,
            "load restores the saved actor radial impulse and direction");
    const double restoredEnemyY = imports.sprites->Get(
        static_cast<std::size_t>(enemyIndex))->position.y;
    actors.FixedUpdate(1.0 / 26.0, player);
    const BuildSprite *knockedBackRestoredEnemy = imports.sprites->Get(
        static_cast<std::size_t>(enemyIndex));
    Require(knockedBackRestoredEnemy &&
                knockedBackRestoredEnemy->position.y >= restoredEnemyY + 150.0,
            "the restored actor continues its saved blast impulse after loading");

    const auto restoredRespawnTimers = weapons.CaptureHeavyBombRespawnSaveState();
    const BuildSprite *restoredRespawningPipeBomb = imports.sprites->Get(
        static_cast<std::size_t>(savedRespawningPipeBombIndex));
    Require(restoredRespawnTimers.size() == 1 &&
                restoredRespawnTimers[0].spriteIndex ==
                    static_cast<std::size_t>(savedRespawningPipeBombIndex) &&
                restoredRespawnTimers[0].ticsRemaining == 321 &&
                restoredRespawningPipeBomb &&
                restoredRespawningPipeBomb->texture == 362 &&
                (restoredRespawningPipeBomb->flags & 0x8000u) != 0,
            "load restores both the hidden map pipe bomb and its remaining respawn countdown");
    Require(pickups.GetCollectedCount() == 3, "load restores the pickup count");
    Require(scripts.GetVariables().at("quest_stage") == 17,
            "load restores script variables");
    Require(episode.GetStats().elapsedSeconds == 12.0 && episode.GetStats().kills == 1,
            "load restores episode time and kill count");
    Require(interactions.HasActiveMotion(), "load restores moving sector state");

    const std::int32_t healthBeforeWrongMapLoad = player.GetState().GetHealth();
    world.mapName = "another-map.map";
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             pickups, scripts, worldSimulation, worldObjects, episode, weapons,
                             savePath.string(), &error),
            "load rejects a save from another map");
    Require(player.GetState().GetHealth() == healthBeforeWrongMapLoad,
            "rejected map load does not change player state");
    world.mapName = "save-test.map";

    const std::int16_t originalWallTexture = world.walls[0].texture;
    world.walls[0].texture = static_cast<std::int16_t>(originalWallTexture + 1);
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             pickups, scripts, worldSimulation, worldObjects, episode, weapons,
                             savePath.string(), &error),
            "load rejects a save when the map layout changed");
    world.walls[0].texture = originalWallTexture;

    std::vector<std::uint8_t> damagedSave;
    Require(imports.fileSystem->ReadFile(savePath, damagedSave) && damagedSave.size() > 16,
            "saved data can be read for corruption test");
    damagedSave[12] ^= 0x40u;
    Require(imports.fileSystem->WriteFile(savePath, damagedSave),
            "damaged save test data can be written");
    const std::int32_t healthBeforeDamagedLoad = player.GetState().GetHealth();
    Require(!saveSystem.Load(imports, player.GetMutableState(), actors, interactions,
                             pickups, scripts, worldSimulation, worldObjects, episode, weapons,
                             savePath.string(), &error),
            "load rejects a save with a broken check value");
    Require(player.GetState().GetHealth() == healthBeforeDamagedLoad,
            "rejected damaged load does not change player state");

    std::error_code removeError;
    std::filesystem::remove(savePath, removeError);
    scripts.Shutdown();
    weapons.Shutdown();
    worldObjects.Shutdown();
    worldSimulation.Shutdown();
    interactions.Shutdown();
    pickups.Shutdown();
    player.Shutdown();
    actors.Shutdown();
    engine.Shutdown();
}

static void TestSpawnRules()
{
    BuildSprite start;
    start.texture = Duke3DSpawnRules::PlayerStartTile;
    Require(Duke3DSpawnRules::IsExcludedFromSinglePlayer(start), "player start sprites are not drawn");

    BuildSprite pickup;
    pickup.texture = 41;
    Require(!Duke3DSpawnRules::IsExcludedFromSinglePlayer(pickup), "plain pickups are kept");
    pickup.palette = 1;
    Require(Duke3DSpawnRules::IsExcludedFromSinglePlayer(pickup), "palette-marked pickups are multiplayer only");

    BuildSprite card;
    card.texture = 60;
    card.palette = 21;
    Require(!Duke3DSpawnRules::IsExcludedFromSinglePlayer(card), "keycard palette selects a color");

    BuildSprite enemy;
    enemy.texture = 1680;
    enemy.lotag = 2;
    Require(Duke3DSpawnRules::IsAboveSkill(enemy, 1), "enemy above the chosen skill is dropped");
    Require(!Duke3DSpawnRules::IsAboveSkill(enemy, 2), "enemy at the chosen skill stays");

    enemy.flags = 0x0101u;
    Duke3DSpawnRules::Remove(enemy);
    Require((enemy.flags & 0x8000u) != 0 && (enemy.flags & 0x0101u) == 0,
            "removed sprites are hidden and non-blocking");
}

static void TestMapEventVehicle()
{
    BuildEngine engine;
    Require(engine.ConfigureRenderer(nullptr), "headless test engine disables rendering");
    Require(engine.Initialize(), "engine initializes for map event test");
    BuildWorld &world = engine.GetWorld();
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
    Require(vehicleIndex >= 0, "crashing vehicle sprite is created");

    Duke3DMapEventSystem events;
    Require(events.Initialize(imports, nullptr), "map events initialize");
    Require(events.GetVehicleCount() == 1, "map events find the vehicle");

    for (int i = 0; i < 60; ++i) events.FixedUpdate(1.0 / 30.0);
    const BuildSprite &flying = world.sprites[static_cast<std::size_t>(vehicleIndex)];
    Require(flying.position.x > 1000.0, "vehicle advances along its heading");
    Require(flying.position.z > -20000.0 + 60 * 300, "vehicle sinks while flying");
    Require((flying.flags & 0x8000u) == 0, "vehicle is visible while flying");

    for (int i = 0; i < 30 * 9; ++i) events.FixedUpdate(1.0 / 30.0);
    Require((world.sprites[static_cast<std::size_t>(vehicleIndex)].flags & 0x8000u) != 0,
            "vehicle disappears after its final explosion");
    Require(events.GetShakeTicks() > 0 || world.sprites.size() > 1,
            "the crash produces an explosion effect");

    BuildCamera camera;
    const double startZ = camera.position.z;
    events.ApplyCameraShake(camera);
    Require(events.GetShakeTicks() == 0 || camera.position.z != startZ,
            "camera shake offsets the view while active");
    events.Shutdown();
}

static void TestDuke3DSoundDefinitionMetadata()
{
    Duke3DSoundBank::NumberedSound definition;
    bool hasMetadata = false;
    std::string error;

    std::istringstream valid("-120 240 200 29 -64");
    Require(Duke3DSoundBank::ParseMetadataFields(valid, definition, hasMetadata, &error),
            "sound definitions accept complete pitch, priority, flag and distance metadata");
    Require(hasMetadata && definition.pitchMin == -120 && definition.pitchMax == 240 &&
            definition.priority == 200 && definition.flags == 29 &&
            definition.volumeAdjustment == -64,
            "sound definition metadata keeps every original field");

    std::istringstream absent;
    Require(Duke3DSoundBank::ParseMetadataFields(absent, definition, hasMetadata, &error) &&
            !hasMetadata,
            "sound aliases can omit optional manifest metadata");

    std::istringstream invalid("-120 240 256 1 0");
    Require(!Duke3DSoundBank::ParseMetadataFields(invalid, definition, hasMetadata, &error) &&
            !error.empty(),
            "sound definitions reject priorities outside the original byte range");

    Require(Duke3DSoundBank::LoopFlag == 1 &&
            Duke3DSoundBank::ReservedFlag == 2 &&
            Duke3DSoundBank::PlayerVoiceFlag == 4 &&
            Duke3DSoundBank::ParentalLockFlag == 8 &&
            Duke3DSoundBank::GlobalFlag == 16 &&
            Duke3DSoundBank::DukeTagFlag == 128,
            "sound flags retain their original bit values");
}

static void AppendSoundTestU32(std::vector<std::uint8_t> &data, std::uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8)
        data.push_back(static_cast<std::uint8_t>((value >> shift) & 0xff));
}

static void AppendSoundTestU16(std::vector<std::uint8_t> &data, std::uint16_t value)
{
    data.push_back(static_cast<std::uint8_t>(value & 0xff));
    data.push_back(static_cast<std::uint8_t>(value >> 8));
}

static void AppendSoundTestText(std::vector<std::uint8_t> &data, const std::string &value)
{
    data.insert(data.end(), value.begin(), value.end());
}

static std::vector<std::uint8_t> MakeSoundTestWav()
{
    std::vector<std::uint8_t> pcm(8000 * 2, 0);
    for (std::size_t frame = 0; frame < 8000; ++frame)
    {
        const std::int16_t sample = static_cast<std::int16_t>((frame % 80) * 500 - 20000);
        pcm[frame * 2] = static_cast<std::uint8_t>(sample & 0xff);
        pcm[frame * 2 + 1] = static_cast<std::uint8_t>(
            (static_cast<std::uint16_t>(sample) >> 8) & 0xff);
    }

    std::vector<std::uint8_t> wav;
    AppendSoundTestText(wav, "RIFF");
    AppendSoundTestU32(wav, static_cast<std::uint32_t>(36 + pcm.size()));
    AppendSoundTestText(wav, "WAVEfmt ");
    AppendSoundTestU32(wav, 16);
    AppendSoundTestU16(wav, 1);
    AppendSoundTestU16(wav, 1);
    AppendSoundTestU32(wav, 8000);
    AppendSoundTestU32(wav, 16000);
    AppendSoundTestU16(wav, 2);
    AppendSoundTestU16(wav, 16);
    AppendSoundTestText(wav, "data");
    AppendSoundTestU32(wav, static_cast<std::uint32_t>(pcm.size()));
    wav.insert(wav.end(), pcm.begin(), pcm.end());
    return wav;
}

static void TestDuke3DSoundBankPlayback()
{
    auto engine = std::make_unique<BuildEngine>();
    Require(engine->ConfigureRenderer(nullptr), "sound bank test disables the renderer");
    Require(engine->Initialize(), "engine initializes for sound bank tests");
    BuildTestRoom(engine->GetWorld());
    BuildGameImports imports = MakeGameImports(engine->GetImports());

    BuildFileSystem *fileSystem = imports.fileSystem;
    Require(fileSystem != nullptr, "sound bank receives the engine file system");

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
    definitions << "define TEST_HIGH_PRIORITY 116\n"
                << "define DUKE_TAG_TEST 117\n";
    userSounds << "definesound TEST_HIGH_PRIORITY TEST.WAV 0 0 255 0 0\n"
               << "definesound DUKE_TAG_TEST TEST.WAV 0 0 10 128 0\n";

    const auto bytes = [](const std::string &value)
    {
        return std::vector<std::uint8_t>(value.begin(), value.end());
    };
    Require(fileSystem->WriteFile("DUKE3D.SOUNDS", bytes(manifest.str())) &&
            fileSystem->WriteFile("DEFS.CON", bytes(definitions.str())) &&
            fileSystem->WriteFile("USER.CON", bytes(userSounds.str())) &&
            fileSystem->WriteFile("TEST.WAV", MakeSoundTestWav()),
            "sound bank test writes temporary sound, alias and definition assets");

    const std::uint32_t originalMaximumVoices = imports.audio->GetMaximumVoices();
    Duke3DSoundBank sounds;
    std::string error;
    const bool initialized = sounds.Initialize(imports, &error);
    Require(initialized, error.empty() ?
        "sound bank initializes from temporary assets" : error.c_str());
    Require(imports.audio->GetMaximumVoices() == Duke3DSoundBank::DefaultMaximumVoices,
            "Duke3D applies its original eight-voice effects limit");

    const Duke3DSoundBank::NumberedSound *pistol = sounds.FindNumberedSound(2);
    const Duke3DSoundBank::NumberedSound *pistolAlias =
        sounds.FindAliasDefinition("pistol_fire");
    Require(pistol && pistolAlias && pistol->priority == 123 &&
            pistol->pitchMin == -120 && pistol->pitchMax == 120 &&
            pistol->flags == Duke3DSoundBank::GlobalFlag &&
            pistol->volumeAdjustment == -64 &&
            pistolAlias->number == 2 && pistolAlias->priority == 123,
            "legacy numbered and alias definitions preserve pitch, priority, flags and distance offset");

    const Duke3DSoundBank::NumberedSound *custom =
        sounds.FindAliasDefinition("custom_metadata");
    Require(custom && custom->pitchMin == -50 && custom->pitchMax == 50 &&
            custom->priority == 150 && custom->volumeAdjustment == 24,
            "explicit sound manifest metadata overrides legacy defaults");

    const BuildVoiceHandle directVoice = sounds.PlayNumbered(2);
    Require(directVoice > 0,
            "numbered sounds can use the direct non-positional playback path");

    const BuildVoiceHandle firstOwnedVoice = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 42);
    const BuildVoiceHandle positional = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 42);
    Require(firstOwnedVoice > 0 && positional > 0 &&
            !imports.audio->IsActive(firstOwnedVoice),
            "a positioned sound replaces its previous voice from the same source owner");
    Require(sounds.UpdateVoicePosition(positional,
        { 1536.0, 512.0, -1536.0 }, 0),
        "active positional aliases update their pan and distance");
    Require(sounds.HasActiveNumberedSound(2) &&
                sounds.HasActiveSpriteNumberedSound(2),
            "the sound bank distinguishes an active sprite voice from a direct voice");
    Require(sounds.StopLatestSpriteNumbered(2) &&
                !imports.audio->IsActive(positional) &&
                imports.audio->IsActive(directVoice),
            "CON stopsound stops the latest sprite voice without stopping direct sound() playback");
    Require(!sounds.HasActiveSpriteNumberedSound(2) &&
                sounds.HasActiveNumberedSound(2),
            "direct mixer voices do not count toward Atomic's Sound[num].num");
    sounds.StopVoice(directVoice);

    const BuildVoiceHandle directDukeTagVoice = sounds.PlayNumbered(117);
    std::array<BuildVoiceHandle, 5> spriteDukeTagVoices{};
    for (std::size_t index = 0; index < spriteDukeTagVoices.size(); ++index)
    {
        spriteDukeTagVoices[index] = sounds.PlayNumberedAt(117,
            { 1024.0 + static_cast<double>(index * 64), 512.0, -1536.0 },
            0, {}, false, static_cast<std::int32_t>(44 + index));
    }
    const bool allDukeTagVoicesActive = std::all_of(
        spriteDukeTagVoices.begin(), spriteDukeTagVoices.end(),
        [&imports](BuildVoiceHandle handle)
        {
            return handle > 0 && imports.audio->IsActive(handle);
        });
    Require(directDukeTagVoice > 0 && allDukeTagVoicesActive &&
                !sounds.HasActiveSpriteNumberedSound(117) &&
                !sounds.HasActiveVoiceForOwner(44) &&
                sounds.HasActiveNumberedSound(117),
            "DukeTag xyzsound calls use direct playback without creating SoundOwner entries");
    Require(!sounds.StopLatestSpriteNumbered(117) &&
                imports.audio->IsActive(directDukeTagVoice) && allDukeTagVoicesActive,
            "CON stopsound cannot stop DukeTag voices that Atomic never records as sprite-owned");
    sounds.StopVoice(directDukeTagVoice);
    for (BuildVoiceHandle handle : spriteDukeTagVoices)
        sounds.StopVoice(handle);

    const BuildVoiceHandle oldestVoice = sounds.PlayAt(
        "pistol_fire", { 1024.0, 512.0, -1536.0 }, 0, {}, 70);
    const BuildVoiceHandle middleVoice = sounds.PlayAt(
        "pistol_fire", { 1088.0, 512.0, -1536.0 }, 0, {}, 71);
    const BuildVoiceHandle newestVoice = sounds.PlayAt(
        "pistol_fire", { 1152.0, 512.0, -1536.0 }, 0, {}, 72);
    const BuildVoiceHandle replacementVoice = sounds.PlayAt(
        "pistol_fire", { 1216.0, 512.0, -1536.0 }, 0, {}, 73);
    Require(oldestVoice > 0 && middleVoice > 0 && newestVoice > 0 &&
            replacementVoice > 0 &&
            imports.audio->IsActive(oldestVoice) &&
            !imports.audio->IsActive(middleVoice) &&
            !imports.audio->IsActive(newestVoice) &&
            imports.audio->IsActive(replacementVoice),
            "new positional owners replace the most recent voice once two are active");
    sounds.StopVoice(oldestVoice);
    sounds.StopVoice(middleVoice);
    sounds.StopVoice(replacementVoice);

    sounds.SetVoicesEnabled(false);
    Require(sounds.PlayNumbered(4) == 0,
            "the voice option blocks definitions marked as player voice");
    sounds.SetVoicesEnabled(true);
    const BuildVoiceHandle playerVoice = sounds.PlayAt(
        "player_pain", { 1024.0, 512.0, -1536.0 }, 0);
    Require(playerVoice > 0 && sounds.PlayNumberedAt(4,
                { 1536.0, 512.0, -1536.0 }, 0) == 0,
            "positioned player voices share one active voice channel");
    sounds.StopVoice(playerVoice);

    sounds.SetParentalLock(true);
    Require(sounds.PlayNumbered(5) == 0,
            "parental lock blocks definitions carrying the parental-lock flag");
    sounds.SetParentalLock(false);

    sounds.SetAmbienceEnabled(false);
    const BuildVoiceHandle directWhenAmbienceDisabled = sounds.PlayNumbered(6);
    Require(directWhenAmbienceDisabled > 0,
            "the map-emitter flag does not mute ordinary direct sound playback");
    Require(sounds.PlayNumberedAt(6, { 1024.0, 512.0, -1536.0 },
                0, {}, true, 91) == 0,
            "the ambience setting blocks map-emitter playback");
    sounds.StopVoice(directWhenAmbienceDisabled);
    sounds.SetAmbienceEnabled(true);

    const BuildVoiceHandle directAmbientVoice = sounds.PlayNumbered(6);
    Require(directAmbientVoice > 0,
            "ambient sound definitions can also use direct sound() playback");

    std::array<BuildVoiceHandle, 4> ambientVoices{};
    for (std::size_t index = 0; index < ambientVoices.size(); ++index)
    {
        ambientVoices[index] = sounds.PlayNumberedAt(6,
            { 1024.0 + static_cast<double>(index * 64), 512.0, -1536.0 },
            0, {}, true, static_cast<std::int32_t>(index + 1));
        Require(ambientVoices[index] > 0,
                "ambient-compatible sounds can overlap up to the four-voice limit");
    }
    Require(sounds.PlayNumberedAt(6, { 1536.0, 512.0, -1536.0 },
                0, {}, true, 5) == 0,
            "ambient-compatible sounds stop at the four-instance limit");
    Require(imports.audio->IsActive(directAmbientVoice),
            "direct sound() playback does not consume a positional ambient slot");

    sounds.StopAllSounds();
    const BuildVoiceHandle loop = sounds.PlayNumberedAt(
        7, { 1024.0, 512.0, -1536.0 }, 0, {}, false, 100);
    Require(loop > 0 && sounds.PlayNumberedAt(
                7, { 1088.0, 512.0, -1536.0 }, 0, {}, false, 101) == 0,
            "positioned loop definitions do not start duplicate instances");
    sounds.StopAllSounds();

    BuildSprite musicAndSfx;
    musicAndSfx.position = { 1024.0, 512.0, -1536.0 };
    musicAndSfx.sector = 0;
    musicAndSfx.texture = Duke3DMapEventSystem::AmbientMarkerTile;
    musicAndSfx.lotag = 8;
    musicAndSfx.hitag = 9;
    engine->GetWorld().sprites.push_back(musicAndSfx);

    Duke3DMapEventSystem mapEvents;
    Require(mapEvents.Initialize(imports, &sounds) &&
            mapEvents.GetEmitterCount() == 1,
            "MUSICANDSFX marker is registered from its map sprite");
    mapEvents.OnSectorActivated(0);
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "first sector activation starts the lotag sound");
    mapEvents.OnSectorActivated(0);
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "second activation plays hitag and stops the looped lotag voice");
    mapEvents.OnSectorActivated(0);
    Require(imports.audio->GetActiveVoiceCount() == 1,
            "third activation plays lotag and stops the previous hitag voice");
    mapEvents.Shutdown();
    sounds.StopAllSounds();

    const std::vector<std::uint8_t> externalWav = MakeSoundTestWav();
    const BuildSoundId externalSound = imports.audio->LoadSound(
        externalWav.data(), externalWav.size(), &error);
    Require(externalSound >= 0, "an unrelated engine-owned sound can be loaded");
    const BuildVoiceHandle externalVoice = imports.audio->Play(externalSound);
    const BuildVoiceHandle managedVoice = sounds.PlayNumbered(7);
    Require(externalVoice > 0 && managedVoice > 0,
            "managed and unrelated engine voices can play at the same time");
    sounds.StopAllSounds();
    Require(imports.audio->IsActive(externalVoice) &&
            !imports.audio->IsActive(managedVoice),
            "Duke3D stop-all stops only voices owned by the sound bank");
    imports.audio->Stop(externalVoice);
    imports.audio->UnloadSound(externalSound);

    std::vector<BuildVoiceHandle> lowPriorityVoices;
    lowPriorityVoices.reserve(Duke3DSoundBank::DefaultMaximumVoices);
    for (int number = 100; number < 104; ++number)
    {
        for (int instance = 0; instance < 2; ++instance)
        {
            const BuildVoiceHandle handle = sounds.PlayNumbered(number);
            Require(handle > 0, "normal-priority sounds use available mixer voices");
            lowPriorityVoices.push_back(handle);
        }
    }
    Require(imports.audio->GetActiveVoiceCount() == Duke3DSoundBank::DefaultMaximumVoices,
            "the test fills every Duke3D mixer voice with low-priority sounds");
    const BuildVoiceHandle highPriority = sounds.PlayNumbered(116);
    Require(highPriority > 0 && imports.audio->IsActive(highPriority),
            "a higher-priority sound can acquire a voice from a full mixer");
    Require(std::any_of(lowPriorityVoices.begin(), lowPriorityVoices.end(),
        [&imports](BuildVoiceHandle handle) { return !imports.audio->IsActive(handle); }),
        "a high-priority sound replaces a lower-priority active voice");

    sounds.Shutdown();
    Require(imports.audio->GetMaximumVoices() == originalMaximumVoices,
            "sound bank restores the engine's previous mixer voice limit");
    for (const FileBackup &backup : backups)
    {
        if (backup.existed)
            Require(fileSystem->WriteFile(backup.path, backup.data),
                    "original sound test asset is restored");
        else
            Require(fileSystem->DeleteFile(backup.path),
                    "temporary sound test asset is removed");
    }
    engine->Shutdown();
}

int RunDuke3DGameplayTests()
{
    TestDuke3DSoundDefinitionMetadata();
    TestDuke3DSoundBankPlayback();
    TestMapEventVehicle();
    TestSpawnRules();
    TestDuke3DQuoteHud();
    TestPlayerState();
    TestPlayerActionTimers();
    TestHoloDukeDecoy();
    TestPlayerMovement();
    TestPlayerSpecialTraversalPhysics();
    TestPlayerFallReactions();
    TestPlayerCollisionAndGeometry();
    TestTraversalRules();
    TestActorsWeaponsAndPickups();
    TestActorStateMachine();
    TestBossDifficultyThreshold();
    TestBuiltInActorTileMappings();
    TestRewardScatterCollision();
    TestWeaponAndInventoryFramework();
    TestTaggedWorldInteraction();
    TestPlutoRuntime();
    TestWorldSimulation();
    TestWorldObjectsAndKeycards();
    TestExplosiveBlastThroughPortals();
    TestEpisodeProgression();
    TestPlayerSettingsControls();
    TestParentalLockWallFiltering();
    TestGameFlowAndMenu();
    TestEnemyProjectiles();
    TestWeaponVisualDefinitions();
    TestAtomicDmoFiles();
    TestLegacyDmoFiles();
    TestAutomapDiscovery();
    TestSaveSlots();
    TestSaveAndLoad();
    std::cout << "Duke3D gameplay tests passed\n";
    return EXIT_SUCCESS;
}
