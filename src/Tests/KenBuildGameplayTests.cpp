#include "Core/BuildEngine.h"
#include "Games/KenBuild/Gameplay/KenBuildInteractionSystem.h"
#include "Games/KenBuild/Gameplay/KenBuildPlayerController.h"
#include "Games/KenBuild/KenBuildTiles.h"
#include "SDK/BuildGame.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

static BuildGameImports MakeGameImports(const BuildEngineImports &engine)
{
    BuildGameImports imports;
    imports.world = engine.world;
    imports.fileSystem = engine.fileSystem;
    imports.compression = engine.compression;
    imports.assets = engine.assets;
    imports.art = engine.art;
    imports.maps = engine.maps;
    imports.palette = engine.palette;
    imports.geometry = engine.geometry;
    imports.portalVisibility = engine.portalVisibility;
    imports.sprites = engine.sprites;
    imports.mirrors = engine.mirrors;
    imports.voxels = engine.voxels;
    imports.view = engine.view;
    imports.cache = engine.cache;
    imports.timer = engine.timer;
    imports.input = engine.input;
    imports.network = engine.network;
    return imports;
}

static BuildSprite CreatePlayerSprite(BuildSpriteSystem &sprites, std::int16_t sector)
{
    BuildSprite player;
    player.sector = sector;
    player.status = KenBuildPlayerStatus::Player;
    player.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
    player.position = { 0.0, 0.0, 0.0 };
    const std::int32_t index = sprites.Create(player);
    assert(index >= 0);
    return player;
}

static void TestPickupsAndRespawn()
{
    BuildEngine engine;
    assert(engine.Initialize());
    const BuildEngineImports &engineImports = engine.GetImports();
    BuildGameImports imports = MakeGameImports(engineImports);
    BuildWorld &world = *imports.world;

    world.sectors.assign(1, BuildSector{});
    world.sectors[0].floorZ = 4096;
    world.sectors[0].ceilingZ = -4096;
    world.camera = {};
    world.camera.sector = 0;
    world.camera.position = { 0.0, 0.0, 0.0 };

    BuildTile tile;
    tile.width = 1;
    tile.height = 1;
    tile.pixels = { 1 };
    assert(imports.assets->StoreTile(KenBuildTiles::Coin, tile));
    assert(imports.assets->StoreTile(KenBuildTiles::Cannon, tile));
    assert(imports.assets->StoreTile(KenBuildTiles::Diamonds, tile));

    BuildSprite playerSprite;
    playerSprite.sector = 0;
    playerSprite.status = KenBuildPlayerStatus::Player;
    playerSprite.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
    const std::int32_t playerIndex = imports.sprites->Create(playerSprite);
    assert(playerIndex >= 0);

    BuildSprite coin;
    coin.position = { 100.0, 0.0, 128.0 };
    coin.sector = 0;
    coin.status = 0;
    coin.texture = static_cast<std::int16_t>(KenBuildTiles::Coin);
    const std::int32_t coinIndex = imports.sprites->Create(coin);
    assert(coinIndex >= 0);

    BuildSprite cannon = coin;
    cannon.position.x = 120.0;
    cannon.texture = static_cast<std::int16_t>(KenBuildTiles::Cannon);
    cannon.xRepeat = 4;
    cannon.yRepeat = 4;
    const std::int32_t cannonIndex = imports.sprites->Create(cannon);
    assert(cannonIndex >= 0);

    BuildSprite permanentDiamond = coin;
    permanentDiamond.position.x = 140.0;
    permanentDiamond.texture = static_cast<std::int16_t>(KenBuildTiles::Diamonds);
    permanentDiamond.status = 12;
    const std::int32_t diamondIndex = imports.sprites->Create(permanentDiamond);
    assert(diamondIndex >= 0);

    KenBuildPlayerController player;
    assert(player.Initialize(imports, playerIndex));
    KenBuildInteractionSystem interactions;
    assert(interactions.Initialize(imports, player));

    constexpr double kenTick = 3.0 / 280.0;
    interactions.FixedUpdate(kenTick);

    assert(player.GetHealth() == 120);
    assert(player.GetBombs() == 4);

    const BuildSprite *coinAfterPickup = imports.sprites->Get(static_cast<std::size_t>(coinIndex));
    assert(coinAfterPickup && coinAfterPickup->status == 11);
    assert((coinAfterPickup->flags & 0x8000u) != 0);
    assert(coinAfterPickup->extra == (120 * 60) - 3);

    const BuildSprite *cannonAfterPickup = imports.sprites->Get(static_cast<std::size_t>(cannonIndex));
    assert(cannonAfterPickup && cannonAfterPickup->status == 11);
    assert(cannonAfterPickup->extra == (60 * 8) - 3);

    const BuildSprite *diamondAfterPickup = imports.sprites->Get(static_cast<std::size_t>(diamondIndex));
    assert(diamondAfterPickup && diamondAfterPickup->status == -1);
    assert(diamondAfterPickup->sector == -1);
    assert((diamondAfterPickup->flags & 0x8000u) != 0);

    interactions.FixedUpdate(kenTick);
    coinAfterPickup = imports.sprites->Get(static_cast<std::size_t>(coinIndex));
    assert(coinAfterPickup && coinAfterPickup->extra == (120 * 60) - 6);

    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

static void TestDoorTag(std::int16_t tag,
                        std::int32_t closedCeiling,
                        std::int32_t closedFloor,
                        std::int32_t neighborCeiling,
                        std::int32_t neighborFloor,
                        std::int32_t expectedCeiling,
                        std::int32_t expectedFloor)
{
    BuildEngine engine;
    assert(engine.Initialize());
    const BuildEngineImports &engineImports = engine.GetImports();
    BuildGameImports imports = MakeGameImports(engineImports);
    BuildWorld &world = *imports.world;

    world.sectors.assign(2, BuildSector{});
    world.walls.assign(2, BuildWall{});

    world.sectors[0].firstWall = 0;
    world.sectors[0].wallCount = 1;
    world.sectors[0].ceilingZ = closedCeiling;
    world.sectors[0].floorZ = closedFloor;
    world.sectors[0].lotag = tag;
    world.sectors[0].hitag = 55;

    world.sectors[1].firstWall = 1;
    world.sectors[1].wallCount = 1;
    world.sectors[1].ceilingZ = neighborCeiling;
    world.sectors[1].floorZ = neighborFloor;
    world.sectors[1].lotag = KenBuildSectorTags::OneShotTrigger;
    world.sectors[1].hitag = 55;

    world.walls[0].nextSector = 1;
    world.walls[1].nextSector = 0;
    world.camera = {};
    world.camera.sector = 0;

    BuildSprite playerSprite;
    playerSprite.sector = 0;
    playerSprite.status = KenBuildPlayerStatus::Player;
    playerSprite.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
    const std::int32_t playerIndex = imports.sprites->Create(playerSprite);
    assert(playerIndex >= 0);

    KenBuildPlayerController player;
    assert(player.Initialize(imports, playerIndex));
    KenBuildInteractionSystem interactions;
    assert(interactions.Initialize(imports, player));

    // Enter the one-shot trigger sector, which activates all matching hitag doors.
    world.camera.sector = 1;
    interactions.FixedUpdate(3.0 / 280.0);

    assert(world.sectors[0].ceilingZ == expectedCeiling);
    assert(world.sectors[0].floorZ == expectedFloor);
    assert(world.sectors[1].lotag == 0);
    assert(world.sectors[1].hitag == 0);

    // A moving door can be operated again to reverse its target direction.
    // Leave the trigger sector for one engine tick, then re-arm it and enter.
    world.camera.sector = 0;
    interactions.FixedUpdate(3.0 / 280.0);
    world.sectors[1].lotag = KenBuildSectorTags::OneShotTrigger;
    world.sectors[1].hitag = 55;
    world.camera.sector = 1;
    interactions.FixedUpdate(3.0 / 280.0);

    assert(world.sectors[0].ceilingZ == expectedCeiling);
    assert(world.sectors[0].floorZ == expectedFloor);

    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
}

int main()
{
    TestPickupsAndRespawn();

    TestDoorTag(KenBuildSectorTags::Door, 1000, 1000, 200, 3000, 994, 1000);
    TestDoorTag(KenBuildSectorTags::FloorDoor, 500, 500, 0, 1500, 500, 506);
    TestDoorTag(KenBuildSectorTags::CeilingAndFloorDoor, 500, 500, 100, 1200, 494, 506);

    std::cout << "KenBuild gameplay tests passed\n";
    return 0;
}
