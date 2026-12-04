/**
 * @file KenBuildGame.cpp
 * @brief Implements the KenBuild game module lifecycle, map startup, gameplay updates and rendering.
 */
#include "KenBuildGame.h"

#include "KenBuildTiles.h"
#include <Core/BuildWorld.h>
#include <Assets/BuildAssetManager.h>
#include <Assets/BuildArtManager.h>
#include <Assets/BuildMapManager.h>
#include <Assets/BuildPaletteManager.h>
#include <Geometry/BuildSpriteSystem.h>
#include <Resources/BuildFileSystem.h>
#include <Systems/BuildVoxelSystem.h>
#include <View/BuildViewSystem.h>
#include <Core/BuildMirrorSystem.h>

#include <iostream>
#include <string>

static constexpr const char *KenBuildGameVersion = "0.1.0";
static constexpr std::int32_t KenBuildEyeHeight = 32 * 256;

bool KenBuildGame::Initialize(const BuildGameImports &imports)
{
    if (initialized_ || !imports.world || !imports.fileSystem || !imports.assets ||
        !imports.art || !imports.maps || !imports.palette || !imports.geometry ||
        !imports.sprites || !imports.view || !imports.input)
        return false;

    imports_ = &imports;
    BuildWorld &world = *imports.world;

    world.Reset();

    if (!LoadGameResources())
    {

        Shutdown();
        return false;
    }
    if (!CreatePlayer())
    {
        std::cerr << "KenBuild: unable to create the player sprite\n";

        Shutdown();
        return false;
    }


    LoadOptionalVoxelAssets();
    if (!player_.Initialize(imports, playerSprite_))
    {
        std::cerr << "KenBuild: unable to initialize the player controller\n";

        Shutdown();
        return false;
    }
    if (!interactions_.Initialize(imports, player_))
    {
        std::cerr << "KenBuild: unable to initialize the interaction system\n";

        Shutdown();
        return false;
    }

    // Sound is optional: without WAVES.KWV or an audio device the game is silent.
    const std::size_t soundCount = sound_.Initialize(imports);

    interactions_.SetSound(&sound_);
    if (soundCount == 0) std::cout << "KenBuild: no sound effects loaded (waves.kwv missing or audio unavailable)\n";

    world.camera.horizon = 100;
    world.camera.fieldOfView = 90.0;

    imports.view->SetCamera(world.camera);
    showAutomap_ = false;
    initialized_ = true;

    std::cout << "KenBuild " << KenBuildGameVersion << " initialized: "
              << world.mapName << " (" << world.sectors.size() << " sectors, "

              << world.walls.size() << " walls)\n";
    return true;
}

bool KenBuildGame::LoadGameResources()
{
    if (!imports_) return false;

    // The original startup sequence mounts stuff.dat before initializing the
    // engine and then loads the base ART archives and default board.
    if (!imports_->fileSystem->MountGroupArchive("stuff.dat"))
        std::cout << "KenBuild: stuff.dat not found as a loose archive; continuing with loose assets\n";


    imports_->assets->LoadTables("tables.dat");

    imports_->palette->LoadPaletteData("palette.dat");

    imports_->palette->LoadLookupPalettes("lookup.dat");

    imports_->palette->SetBrightness(15);

    if (!imports_->art->LoadArchives("tiles000.art"))
    {
        std::cerr << "KenBuild: unable to load tiles000.art\n"
                  << "Place the original KenBuild data files in Games/KenBuild/Data.\n";
        return false;
    }

    if (!imports_->maps->Load("nukeland.map"))
    {
        std::cerr << "KenBuild: unable to load nukeland.map\n"
                  << "The original default board is required in Games/KenBuild/Data.\n";
        return false;
    }

    BuildWorld &world = *imports_->world;
    world.parallaxTileOffsets[0] = 0;
    world.parallaxTileOffsets[1] = 0;
    world.parallaxTileBits = 1;
    world.camera.horizon = 100;
    world.camera.fieldOfView = 90.0;
    return true;
}

bool KenBuildGame::CreatePlayer()
{
    if (!imports_ || !imports_->world || !imports_->sprites) return false;

    const BuildCamera &camera = imports_->world->camera;
    if (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
    {
        std::cerr << "KenBuild: the map start position is not inside a valid sector\n";
        return false;
    }

    BuildSprite player;
    player.position = camera.position;
    player.position.z += KenBuildEyeHeight;
    player.flags = 1u + 256u;
    player.texture = static_cast<std::int16_t>(KenBuildTiles::Player);
    player.shade = 0;
    player.palette = 0;
    player.clipDistance = 32;
    player.xRepeat = 64;
    player.yRepeat = 64;
    player.angle = static_cast<std::int16_t>(camera.angle & 2047);
    player.owner = 4096;
    player.sector = static_cast<std::int16_t>(camera.sector);
    player.status = KenBuildPlayerStatus::Player;

    playerSprite_ = imports_->sprites->Create(player);
    return playerSprite_ >= 0;
}

void KenBuildGame::LoadOptionalVoxelAssets()
{
    if (!imports_ || !imports_->voxels || !imports_->world) return;

    std::string error;
    const std::int32_t playerVoxel = imports_->voxels->Load("voxel000.kvx", &error);
    if (playerVoxel >= 0 && playerSprite_ >= 0)

        imports_->sprites->SetVoxelAsset(static_cast<std::size_t>(playerSprite_), playerVoxel);


    error.clear();
    const std::int32_t monsterVoxel = imports_->voxels->Load("voxel001.kvx", &error);
    if (monsterVoxel < 0) return;

    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
    {
        BuildSprite &sprite = imports_->world->sprites[index];
        if (sprite.texture == KenBuildTiles::BrownMonster)

            imports_->sprites->SetVoxelAsset(index, monsterVoxel);
    }
}

void KenBuildGame::Shutdown() noexcept
{
    if (!imports_) return;


    interactions_.SetSound(nullptr);

    sound_.Shutdown();

    interactions_.Shutdown();

    player_.Shutdown();

    if (playerSprite_ >= 0 && imports_->sprites)
    {
        const std::size_t index = static_cast<std::size_t>(playerSprite_);
        if (imports_->world && index < imports_->world->sprites.size())

            imports_->sprites->ClearVoxelAsset(index);

        imports_->sprites->Destroy(index);
    }

    if (imports_->voxels) imports_->voxels->Clear();
    if (imports_->mirrors) imports_->mirrors->Clear();
    if (imports_->art) imports_->art->Clear();
    if (imports_->assets) imports_->assets->Clear();
    if (imports_->fileSystem) imports_->fileSystem->UnmountAll();
    if (imports_->world) imports_->world->Reset();

    imports_ = nullptr;
    playerSprite_ = -1;
    showAutomap_ = false;
    initialized_ = false;
}

void KenBuildGame::HandleInput(const BuildInputEvent &event)
{
    if (!imports_ || !initialized_) return;

    interactions_.HandleInput(event);

    if (event.type == BuildInputEventType::KeyDown && !event.repeat &&
        event.key == BuildKey::KeypadEnter)
        showAutomap_ = !showAutomap_;
}

void KenBuildGame::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !initialized_) return;

    player_.FixedUpdate(deltaSeconds);

    interactions_.FixedUpdate(deltaSeconds);

    imports_->view->SetCamera(imports_->world->camera);
}

void KenBuildGame::Update(double deltaSeconds)
{
    (void)deltaSeconds;
    if (!imports_ || !initialized_) return;
    ++imports_->world->animationClock;
}

void KenBuildGame::Render(const BuildGameFrameContext &context)
{
    if (!imports_ || !initialized_ || !context.engine) return;
    // The simulation camera stays on the gameplay tick; only this frame's drawing is blended.

    imports_->view->SetRenderCamera(player_.GetInterpolatedCamera(
        context.interpolation * context.fixedDeltaSeconds));
    hud_.Render(*imports_, player_, showAutomap_);
}

void KenBuildGame::OnResize(std::uint32_t width, std::uint32_t height)
{
    // The host owns viewport dimensions and updates the view before notifying
    // the game. KenBuild has no game-specific resize resources to rebuild.
    (void)width;
    (void)height;
}

static BuildGame *CreateKenBuildGame()
{
    return new KenBuildGame();
}

static void DestroyKenBuildGame(BuildGame *game)
{
    delete game;
}

static const BuildGameExports KenBuildGameExports = {
    BuildGameApiVersion,
    sizeof(BuildGameExports),
    "KenBuild",
    KenBuildGameVersion,
    &CreateKenBuildGame,
    &DestroyKenBuildGame
};

BUILD_GAME_ENTRY_POINT
{
    if (engineApiVersion != BuildGameApiVersion) return nullptr;
    return &KenBuildGameExports;
}
