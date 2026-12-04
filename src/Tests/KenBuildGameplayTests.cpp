/**
 * @file KenBuildGameplayTests.cpp
 * @brief Tests the main KenBuild player and interaction rules.
 */
#include "Core/BuildEngine.h"
#include "Games/KenBuild/Gameplay/KenBuildInteractionSystem.h"
#include "Games/KenBuild/Gameplay/KenBuildPlayerController.h"
#include "Games/KenBuild/Gameplay/KenBuildSound.h"
#include "Games/KenBuild/KenBuildTiles.h"
#include "SDK/BuildGame.h"

#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

/**
 * @brief Runs the make game imports test and checks its expected result.
 */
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
    imports.audio = engine.audio;
    imports.console = engine.console;
    return imports;
}

/**
 * @brief Runs the test pickups and respawn test and checks its expected result.
 */
static void TestPickupsAndRespawn()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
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

/**
 * @brief Runs the test door tag test and checks its expected result.
 */
static void TestDoorTag(std::int16_t tag,
                        std::int32_t closedCeiling,
                        std::int32_t closedFloor,
                        std::int32_t neighborCeiling,
                        std::int32_t neighborFloor,
                        std::int32_t expectedCeiling,
                        std::int32_t expectedFloor)
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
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


/**
 * @brief Runs the append i32 test and checks its expected result.
 */
static void AppendI32(std::vector<std::uint8_t> &data, std::int32_t value)
{
    for (int i = 0; i < 4; ++i) data.push_back(static_cast<std::uint8_t>((static_cast<std::uint32_t>(value) >> (8 * i)) & 0xFFu));
}

/**
 * @brief Runs the append name test and checks its expected result.
 */
static void AppendName(std::vector<std::uint8_t> &data, const std::string &name)
{
    for (std::size_t i = 0; i < 16; ++i) data.push_back(i < name.size() ? static_cast<std::uint8_t>(name[i]) : static_cast<std::uint8_t>(' '));
}

// A bank in the original WAVES.KWV layout, names space padded like the real one.
static std::vector<std::uint8_t> MakeBank(const std::vector<std::pair<std::string, std::vector<std::uint8_t>>> &entries)
{
    std::vector<std::uint8_t> data;
    AppendI32(data, 0);
    AppendI32(data, static_cast<std::int32_t>(entries.size()));
    for (const auto &entry : entries)
    {
        AppendName(data, entry.first);
        AppendI32(data, static_cast<std::int32_t>(entry.second.size()));
        AppendI32(data, 0);
        AppendI32(data, 0);
        AppendI32(data, 0);
    }
    for (const auto &entry : entries) data.insert(data.end(), entry.second.begin(), entry.second.end());
    return data;
}

/**
 * @brief Runs the test sound bank test and checks its expected result.
 */
static void TestSoundBank()
{
    const std::vector<std::uint8_t> bank = MakeBank({{"Blank", {}}, {"getstuff.wav", {128, 200, 60, 128}}, {"SWITCH.WAV", {1, 2, 3}}});
    std::vector<KenBuildSound::Wave> waves;
    assert(KenBuildSound::ParseBank(bank.data(), bank.size(), waves));
    assert(waves.size() == 3);
    assert(waves[0].name == "BLANK" && waves[0].samples.empty());
    assert(waves[1].name == "GETSTUFF.WAV"); // upper case, padding removed
    assert((waves[1].samples == std::vector<std::uint8_t>{128, 200, 60, 128}));
    assert((waves[2].samples == std::vector<std::uint8_t>{1, 2, 3}));

    // Every truncation is rejected rather than read past the end.
    for (std::size_t length = 0; length < bank.size(); ++length)
        assert(!KenBuildSound::ParseBank(bank.data(), length, waves));

    std::vector<std::uint8_t> broken = bank;
    broken[0] = 1; // unknown version
    assert(!KenBuildSound::ParseBank(broken.data(), broken.size(), waves));
    broken = bank;
    broken[4] = 0xFF; broken[5] = 0xFF; broken[6] = 0xFF; broken[7] = 0x7F; // absurd count
    assert(!KenBuildSound::ParseBank(broken.data(), broken.size(), waves));
    broken = bank;
    broken[8 + 16 + 3] = 0x80; // negative length for the first entry
    assert(!KenBuildSound::ParseBank(broken.data(), broken.size(), waves));
    broken = bank;
    broken[8 + 16 + 3] = 0x40; // 1 GiB length, far past the data
    assert(!KenBuildSound::ParseBank(broken.data(), broken.size(), waves));
    assert(!KenBuildSound::ParseBank(nullptr, 0, waves));
}

/**
 * @brief Runs the test sound playback test and checks its expected result.
 */
static void TestSoundPlayback()
{
    namespace fs = std::filesystem;
    const fs::path directory = fs::temp_directory_path() / "build_engine_kenbuild_sound";
    fs::create_directories(directory);
    const std::vector<std::uint8_t> bank = MakeBank({{"GETSTUFF.WAV", std::vector<std::uint8_t>(2000, 160)}, {"UPDOWNDR.WAV", std::vector<std::uint8_t>(2000, 90)}});
    {
        std::ofstream file(directory / "waves.kwv", std::ios::binary);
        file.write(reinterpret_cast<const char *>(bank.data()), static_cast<std::streamsize>(bank.size()));
    }
    const fs::path previous = fs::current_path();
    fs::current_path(directory);

    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    BuildGameImports imports = MakeGameImports(engine.GetImports());
    assert(imports.audio != nullptr);

    KenBuildSound sound;
    assert(sound.Initialize(imports) == 2);
    assert(sound.IsAvailable());
    assert(sound.Has("getstuff.wav") && sound.Has("GETSTUFF") && !sound.Has("nothing.wav"));

    BuildWorld &world = *imports.world;
    world.camera = {};
    world.camera.position = { 0.0, 0.0, 0.0 };

    assert(imports.audio->GetActiveVoiceCount() == 0);
    sound.Play("nothing.wav", 4096, 256, 0.0, 0.0);
    assert(imports.audio->GetActiveVoiceCount() == 0);
    sound.Play("getstuff.wav", 4096, 0, 0.0, 0.0);     // silent request
    sound.Play("getstuff.wav", 4096, 256, 99999.0, 0.0); // beyond audible range
    assert(imports.audio->GetActiveVoiceCount() == 0);
    sound.Play("getstuff.wav", 4096, 256, 100.0, 0.0);
    assert(imports.audio->GetActiveVoiceCount() == 1);
    sound.PlayLocal("updowndr.wav", 4096 + 64, 256);
    assert(imports.audio->GetActiveVoiceCount() == 2);

    // Left/right placement: a source on the viewer's right (+y while facing +x).
    std::int32_t volume = 0, left = 0, right = 0;
    BuildAudio::ComputePan3D(512, 10, volume, left, right);
    assert(right > left);

    // Rendering the mixer must not fail for these voices.
    std::vector<float> buffer(2 * 512);
    imports.audio->Render(buffer.data(), 512);

    sound.Shutdown();
    assert(!sound.IsAvailable());
    engine.Shutdown();

    fs::current_path(previous);
    fs::remove_all(directory);
}

/**
 * @brief Runs the test pickup sound test and checks its expected result.
 */
static void TestPickupSound()
{
    namespace fs = std::filesystem;
    const fs::path directory = fs::temp_directory_path() / "build_engine_kenbuild_pickup_sound";
    fs::create_directories(directory);
    const std::vector<std::uint8_t> bank = MakeBank({{"GETSTUFF.WAV", std::vector<std::uint8_t>(4000, 160)}});
    {
        std::ofstream file(directory / "waves.kwv", std::ios::binary);
        file.write(reinterpret_cast<const char *>(bank.data()), static_cast<std::streamsize>(bank.size()));
    }
    const fs::path previous = fs::current_path();
    fs::current_path(directory);

    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    BuildGameImports imports = MakeGameImports(engine.GetImports());
    BuildWorld &world = *imports.world;
    world.sectors.assign(1, BuildSector{});
    world.sectors[0].floorZ = 4096;
    world.sectors[0].ceilingZ = -4096;
    world.camera = {};
    world.camera.sector = 0;

    BuildTile tile;
    tile.width = 1;
    tile.height = 1;
    tile.pixels = { 1 };
    assert(imports.assets->StoreTile(KenBuildTiles::Coin, tile));

    BuildSprite playerSprite;
    playerSprite.sector = 0;
    playerSprite.status = KenBuildPlayerStatus::Player;
    playerSprite.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
    const std::int32_t playerIndex = imports.sprites->Create(playerSprite);
    BuildSprite coin;
    coin.position = { 100.0, 0.0, 128.0 };
    coin.sector = 0;
    coin.status = 0;
    coin.texture = static_cast<std::int16_t>(KenBuildTiles::Coin);
    assert(imports.sprites->Create(coin) >= 0);

    KenBuildPlayerController player;
    assert(player.Initialize(imports, playerIndex));
    KenBuildInteractionSystem interactions;
    assert(interactions.Initialize(imports, player));
    KenBuildSound sound;
    assert(sound.Initialize(imports) == 1);
    interactions.SetSound(&sound);

    interactions.FixedUpdate(3.0 / 280.0);
    assert(player.GetHealth() == 105);
    assert(imports.audio->GetActiveVoiceCount() == 1); // the pickup sound

    // The pickup is invisible now, so a second tick plays nothing new.
    interactions.FixedUpdate(3.0 / 280.0);
    assert(imports.audio->GetActiveVoiceCount() == 1);

    interactions.SetSound(nullptr);
    sound.Shutdown();
    interactions.Shutdown();
    player.Shutdown();
    engine.Shutdown();
    fs::current_path(previous);
    fs::remove_all(directory);
}

// A walled 20000x20000 room centred on the origin with one sector, a player sprite and a
// controller whose tables are filled the way tables.dat would.
struct MovementRoom
{
    BuildEngine engine;
    BuildGameImports imports;
    KenBuildPlayerController player;

    void Build()
    {
        assert(engine.ConfigureRenderer(nullptr));
        assert(engine.Initialize());
        imports = MakeGameImports(engine.GetImports());
        BuildWorld &world = *imports.world;
        for (std::size_t i = 0; i < world.sineTable.size(); ++i)
            world.sineTable[i] = static_cast<std::int16_t>(std::lround(
                16384.0 * std::sin(static_cast<double>(i) * 3.14159265358979323846 / 1024.0)));
        world.sectors.assign(1, BuildSector{});
        world.sectors[0].firstWall = 0;
        world.sectors[0].wallCount = 4;
        world.sectors[0].ceilingZ = -65536;
        world.sectors[0].floorZ = 65536;
        world.walls.assign(4, BuildWall{});
        const std::int32_t xs[4] = { -10000, 10000, 10000, -10000 };
        const std::int32_t ys[4] = { -10000, -10000, 10000, 10000 };
        for (std::size_t i = 0; i < 4; ++i)
        {
            world.walls[i].x = xs[i];
            world.walls[i].y = ys[i];
            world.walls[i].point2 = static_cast<std::uint16_t>((i + 1) % 4);
            world.walls[i].nextSector = -1;
        }
        world.camera = {};
        world.camera.sector = 0;
        world.camera.angle = 0;
        world.camera.position = { 0.0, 0.0, 0.0 };

        BuildSprite playerSprite;
        playerSprite.sector = 0;
        playerSprite.status = KenBuildPlayerStatus::Player;
        playerSprite.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
        const std::int32_t index = imports.sprites->Create(playerSprite);
        assert(index >= 0);
        assert(player.Initialize(imports, index));
    }

    void Key(BuildKey key, bool down)
    {
        BuildInputEvent event;
        event.type = down ? BuildInputEventType::KeyDown : BuildInputEventType::KeyUp;
        event.key = key;
        imports.input->ProcessEvent(event);
    }

    ~MovementRoom()
    {
        player.Shutdown();
        engine.Shutdown();
    }
};

/**
 * @brief Runs the test idle does not turn test and checks its expected result.
 */
static void TestIdleDoesNotTurn()
{
    MovementRoom room;
    room.Build();
    for (int frame = 0; frame < 600; ++frame) room.player.FixedUpdate(1.0 / 60.0);
    assert(room.imports.world->camera.angle == 0);

    // Losing focus drops held keys; the key-up goes to another window.
    room.Key(BuildKey::Left, true);
    room.player.FixedUpdate(1.0 / 60.0);
    assert(room.imports.world->camera.angle != 0);
    BuildInputEvent lost;
    lost.type = BuildInputEventType::FocusLost;
    room.imports.input->ProcessEvent(lost);
    assert(!room.imports.input->IsKeyDown(BuildKey::Left));
    for (int frame = 0; frame < 30; ++frame) room.player.FixedUpdate(1.0 / 60.0);
    const std::int32_t settled = room.imports.world->camera.angle;
    for (int frame = 0; frame < 30; ++frame) room.player.FixedUpdate(1.0 / 60.0);
    assert(room.imports.world->camera.angle == settled);
}

/**
 * @brief Runs the test walls contain running test and checks its expected result.
 */
static void TestWallsContainRunning()
{
    MovementRoom room;
    room.Build();
    BuildWorld &world = *room.imports.world;
    room.Key(BuildKey::Up, true);
    room.Key(BuildKey::LeftShift, true);
    for (int frame = 0; frame < 6000; ++frame)
    {
        // Sweep the heading so every wall and corner is approached.
        if (frame % 90 == 0) room.Key(BuildKey::Right, true);
        if (frame % 90 == 20) room.Key(BuildKey::Right, false);
        room.player.FixedUpdate(1.0 / 60.0);
        const BuildCamera &camera = world.camera;
        assert(camera.sector == 0);
        assert(std::abs(camera.position.x) < 10000.0 && std::abs(camera.position.y) < 10000.0);
        assert(room.imports.geometry->FindSector({ camera.position.x, camera.position.y }, 0) == 0);
    }
}

/**
 * @brief Runs the test interpolated camera test and checks its expected result.
 */
static void TestInterpolatedCamera()
{
    MovementRoom room;
    room.Build();
    constexpr double fixedStep = 1.0 / 60.0;
    room.Key(BuildKey::Up, true);
    for (int frame = 0; frame < 30; ++frame) room.player.FixedUpdate(fixedStep); // reach full speed

    double previous = room.player.GetInterpolatedCamera(0.0).position.x;
    double smallest = 1.0e9;
    double largest = 0.0;
    for (int frame = 0; frame < 60; ++frame)
    {
        room.player.FixedUpdate(fixedStep);
        const BuildCamera shown = room.player.GetInterpolatedCamera(0.0);
        const double step = shown.position.x - previous;
        assert(step > 0.0);
        smallest = std::min(smallest, step);
        largest = std::max(largest, step);
        previous = shown.position.x;
        // Never ahead of the simulation.
        assert(shown.position.x <= room.imports.world->camera.position.x + 1.0e-9);
    }
    // The 1/60 s step feeds the 3/280 s gameplay tick one or two times per frame, so raw
    // positions advance unevenly; the blended camera must not.
    assert(largest < smallest * 1.25);

    // A scripted jump (teleporter) is shown immediately rather than swept across the map.
    room.imports.world->camera.position.x += 6000.0;
    assert(room.player.GetInterpolatedCamera(0.0).position.x == room.imports.world->camera.position.x);
}

/**
 * @brief Runs the run ken build gameplay tests test and checks its expected result.
 */
int RunKenBuildGameplayTests()
{
    TestPickupsAndRespawn();
    TestIdleDoesNotTurn();
    TestWallsContainRunning();
    TestInterpolatedCamera();
    TestSoundBank();
    TestSoundPlayback();
    TestPickupSound();

    TestDoorTag(KenBuildSectorTags::Door, 1000, 1000, 200, 3000, 994, 1000);
    TestDoorTag(KenBuildSectorTags::FloorDoor, 500, 500, 0, 1500, 500, 506);
    TestDoorTag(KenBuildSectorTags::CeilingAndFloorDoor, 500, 500, 100, 1200, 494, 506);

    std::cout << "KenBuild gameplay tests passed\n";
    return 0;
}
