/**
 * @file KenBuildInteractionSystem.cpp
 * @brief Handles the objects and switches the KenBuild player can use.
 */
#include "KenBuildInteractionSystem.h"

#include "KenBuildPlayerController.h"
#include "KenBuildSound.h"
#include "../KenBuildTiles.h"
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Systems/BuildInputSystem.h>
#include <Assets/BuildAssetManager.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

static constexpr double KenBuildTimerRate = 280.0;
static constexpr double KenBuildTicksPerFrame = 3.0;
static constexpr double KenBuildTickSeconds = KenBuildTicksPerFrame / KenBuildTimerRate;
static constexpr std::int32_t KenBuildSpriteRespawning = 11;
static constexpr std::int32_t KenBuildSpriteNoRespawn = 12;
static constexpr std::uint16_t KenBuildInvisibleFlag = 0x8000u;

bool KenBuildInteractionSystem::Initialize(const BuildGameImports &imports,
                                           KenBuildPlayerController &player)
{
    if (!imports.world || !imports.geometry || !imports.input || !imports.assets)
        return false;

    imports_ = &imports;
    player_ = &player;
    usePressed_ = false;
    fountainWall_ = -1;
    fountainClock_ = 0;
    previousSector_ = imports.world->camera.sector;
    tickAccumulator_ = 0.0;
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    doors_.clear();
    return true;
}

void KenBuildInteractionSystem::Shutdown() noexcept
{
    if (imports_ && imports_->world && fountainWall_ >= 0 &&
        static_cast<std::size_t>(fountainWall_) < imports_->world->walls.size())
    {
        BuildWall &wall = imports_->world->walls[static_cast<std::size_t>(fountainWall_)];
        if (wall.overTexture == KenBuildTiles::UseWaterFountain)
            wall.overTexture = static_cast<std::int16_t>(KenBuildTiles::WaterFountain);
        /**
         * @brief Handles if for this part of the game.
         * @param texture The texture value used by this operation.
         * @return The if value.
         */
        else if (wall.texture == KenBuildTiles::UseWaterFountain)
            wall.texture = static_cast<std::int16_t>(KenBuildTiles::WaterFountain);
    }

    imports_ = nullptr;
    player_ = nullptr;
    usePressed_ = false;
    fountainWall_ = -1;
    fountainClock_ = 0;
    previousSector_ = -1;
    tickAccumulator_ = 0.0;
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    doors_.clear();
}

void KenBuildInteractionSystem::HandleInput(const BuildInputEvent &event) noexcept
{
    if (event.type == BuildInputEventType::KeyDown &&
        event.key == BuildKey::Space && !event.repeat)
        usePressed_ = true;
}

void KenBuildInteractionSystem::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->input || !player_ ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The isfinite value.
         */
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    tickAccumulator_ = std::min(tickAccumulator_ + deltaSeconds, 0.25);
    while (tickAccumulator_ >= KenBuildTickSeconds)
    {
        /**
         * @brief Handles run ken build tick for this part of the game.
         * @return The run ken build tick value.
         */
        RunKenBuildTick();
        tickAccumulator_ -= KenBuildTickSeconds;
    }
}

void KenBuildInteractionSystem::RunKenBuildTick()
{
    BuildWorld &world = *imports_->world;
    const std::int32_t currentSector = world.camera.sector;
    if (currentSector != previousSector_ && currentSector >= 0 &&
        static_cast<std::size_t>(currentSector) < world.sectors.size())
    {
        BuildSector &sector = world.sectors[static_cast<std::size_t>(currentSector)];
        if ((sector.lotag == KenBuildSectorTags::OneShotTrigger ||
             sector.lotag == KenBuildSectorTags::RepeatableTrigger) && sector.hitag != 0)
        {
            const std::int16_t hitag = sector.hitag;
            /**
             * @brief Handles activate sector hitag for this part of the game.
             * @param hitag The hitag value used by this operation.
             * @return The activate sector hitag value.
             */
            ActivateSectorHitag(hitag);
            if (sector.lotag == KenBuildSectorTags::OneShotTrigger)
            {
                sector.lotag = 0;
                sector.hitag = 0;
            }
        }
        previousSector_ = currentSector;
    }

    /**
     * @brief Updates water fountain using the elapsed time.
     * @return The update water fountain value.
     */
    UpdateWaterFountain();
    if (usePressed_)
    {
        /**
         * @brief Handles use target for this part of the game.
         * @return The use target value.
         */
        UseTarget();
        usePressed_ = false;
    }

    /**
     * @brief Updates pickups using the elapsed time.
     * @return The update pickups value.
     */
    UpdatePickups();
    /**
     * @brief Updates respawning pickups using the elapsed time.
     * @return The update respawning pickups value.
     */
    UpdateRespawningPickups();
    /**
     * @brief Updates door animations using the elapsed time.
     * @return The update door animations value.
     */
    UpdateDoorAnimations();
}

void KenBuildInteractionSystem::UpdateWaterFountain()
{
    const bool usingKey = imports_->input->IsKeyDown(BuildKey::Space);
    BuildWorld &world = *imports_->world;
    std::int32_t candidateWall = -1;

    if (usingKey && world.camera.sector >= 0)
    {
        const BuildNearTagResult target = imports_->geometry->FindNearTag(
            world.camera.position, world.camera.sector, world.camera.angle, 1024.0, 0x02u);
        if (target.wall >= 0 && static_cast<std::size_t>(target.wall) < world.walls.size())
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(target.wall)];
            if (wall.lotag == KenBuildWallTags::WaterFountain &&
                (wall.overTexture == KenBuildTiles::WaterFountain ||
                 wall.texture == KenBuildTiles::WaterFountain ||
                 wall.overTexture == KenBuildTiles::UseWaterFountain ||
                 wall.texture == KenBuildTiles::UseWaterFountain))
                candidateWall = target.wall;
        }
    }

    if (candidateWall != fountainWall_)
    {
        if (fountainWall_ >= 0 && static_cast<std::size_t>(fountainWall_) < world.walls.size())
        {
            BuildWall &previous = world.walls[static_cast<std::size_t>(fountainWall_)];
            if (previous.overTexture == KenBuildTiles::UseWaterFountain)
                previous.overTexture = static_cast<std::int16_t>(KenBuildTiles::WaterFountain);
            /**
             * @brief Handles if for this part of the game.
             * @param texture The texture value used by this operation.
             * @return The if value.
             */
            else if (previous.texture == KenBuildTiles::UseWaterFountain)
                previous.texture = static_cast<std::int16_t>(KenBuildTiles::WaterFountain);
        }
        fountainWall_ = candidateWall;
        fountainClock_ = 0;
    }

    if (fountainWall_ < 0) return;
    BuildWall &wall = world.walls[static_cast<std::size_t>(fountainWall_)];
    if (wall.overTexture == KenBuildTiles::WaterFountain)
        wall.overTexture = static_cast<std::int16_t>(KenBuildTiles::UseWaterFountain);
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    else if (wall.texture == KenBuildTiles::WaterFountain)
        wall.texture = static_cast<std::int16_t>(KenBuildTiles::UseWaterFountain);

    fountainClock_ -= static_cast<std::int32_t>(KenBuildTicksPerFrame);
    while (fountainClock_ < 0)
    {
        fountainClock_ += 120;
        /**
         * @brief Handles heal for this part of the game.
         * @return The heal value.
         */
        player_->Heal(2);
    }
}

void KenBuildInteractionSystem::SayAt(const char *name, std::int32_t frequency, std::int32_t volume, double x, double y)
{
    if (sound_) sound_->Play(name, frequency, volume, x, y);
}

void KenBuildInteractionSystem::SayAtSector(const char *name, std::int32_t frequency, std::int32_t volume, std::size_t sectorIndex)
{
    if (!sound_) return;
    const BuildWorld &world = *imports_->world;
    if (sectorIndex >= world.sectors.size()) return;
    // The original played door sounds at the average of the sector's wall points.
    const BuildSector &sector = world.sectors[sectorIndex];
    double x = 0.0;
    double y = 0.0;
    std::uint32_t count = 0;
    for (std::uint32_t i = 0; i < sector.wallCount && sector.firstWall + i < world.walls.size(); ++i, ++count)
    {
        x += world.walls[sector.firstWall + i].x;
        y += world.walls[sector.firstWall + i].y;
    }
    if (count == 0) return;
    /**
     * @brief Handles play for this part of the game.
     * @param name The name value used by this operation.
     * @param frequency The frequency value used by this operation.
     * @param volume The volume value used by this operation.
     * @param count The count value used by this operation.
     * @param count The count value used by this operation.
     * @return The play value.
     */
    sound_->Play(name, frequency, volume, x / count, y / count);
}

void KenBuildInteractionSystem::SayPickup(const BuildSprite &sprite)
{
    if (!sound_) return;
    // Pitch and volume follow the original pickup table: small items are loud
    // and near the recorded pitch, weapons are pitched down.
    std::int32_t frequency = 4096 + sound_->Jitter(127) - 64;
    std::int32_t volume = 256;
    switch (sprite.texture)
    {
        case KenBuildTiles::Coin:
            volume = 192;
            break;
        case KenBuildTiles::GiftBox:
            frequency = 4096 + sound_->Jitter(127) + 256 - ((sprite.xRepeat * sprite.yRepeat) >> 4);
            volume = 208;
            break;
        case KenBuildTiles::Cannon:
        case KenBuildTiles::Launcher:
        case KenBuildTiles::GrabCannon:
            frequency = 3584 + sound_->Jitter(127) - 64;
            break;
        default:
            break;
    }
    /**
     * @brief Handles play for this part of the game.
     * @param frequency The frequency value used by this operation.
     * @param volume The volume value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The play value.
     */
    sound_->Play("getstuff.wav", frequency, volume, sprite.position.x, sprite.position.y);
}

void KenBuildInteractionSystem::UseTarget()
{
    BuildWorld &world = *imports_->world;
    if (world.camera.sector < 0) return;

    const BuildNearTagResult target = imports_->geometry->FindNearTag(
        world.camera.position, world.camera.sector, world.camera.angle, 1024.0, 0x07u);
    if (!target.found) return;

    if (target.wall >= 0 && static_cast<std::size_t>(target.wall) < world.walls.size())
    {
        BuildWall &wall = world.walls[static_cast<std::size_t>(target.wall)];
        if (wall.lotag == KenBuildWallTags::Switch)
        {
            /**
             * @brief Handles activate sector hitag for this part of the game.
             * @param hitag The hitag value used by this operation.
             * @return The activate sector hitag value.
             */
            ActivateSectorHitag(wall.hitag);
            if (sound_) SayAt("switch.wav", 4096 + sound_->Jitter(255) - 128, 256, wall.x, wall.y);
            bool oneShot = false;
            /**
             * @brief Handles toggle switch texture for this part of the game.
             * @param overTexture The over texture value used by this operation.
             * @param oneShot The one shot value used by this operation.
             * @return The toggle switch texture value.
             */
            ToggleSwitchTexture(wall.overTexture, oneShot);
            if (oneShot)
            {
                wall.lotag = 0;
                wall.hitag = 0;
            }
        }
        return;
    }

    if (target.sprite >= 0 && static_cast<std::size_t>(target.sprite) < world.sprites.size())
    {
        BuildSprite &sprite = world.sprites[static_cast<std::size_t>(target.sprite)];
        if (sprite.lotag == 1 && sprite.texture == KenBuildTiles::Al)
        {
            sprite.texture = static_cast<std::int16_t>(KenBuildTiles::EvilAl);
            sprite.flags = static_cast<std::uint16_t>(sprite.flags | 2u);
            sprite.xRepeat = 38;
            sprite.yRepeat = 38;
            sprite.status = 10;
            return;
        }
        if (sprite.lotag == 4)
        {
            /**
             * @brief Handles activate sector hitag for this part of the game.
             * @param hitag The hitag value used by this operation.
             * @return The activate sector hitag value.
             */
            ActivateSectorHitag(sprite.hitag);
            if (sound_) SayAt("switch.wav", 4096 + sound_->Jitter(255) - 128, 256, sprite.position.x, sprite.position.y);
            bool oneShot = false;
            /**
             * @brief Handles toggle switch texture for this part of the game.
             * @param texture The texture value used by this operation.
             * @param oneShot The one shot value used by this operation.
             * @return The toggle switch texture value.
             */
            ToggleSwitchTexture(sprite.texture, oneShot);
            if (oneShot)
            {
                sprite.lotag = 0;
                sprite.hitag = 0;
            }
        }
        return;
    }

    // KenBuild permits a direct sector operation when the sector is unlinked
    // (hitag zero). Linked sectors are activated through matching switches.
    if (target.sector >= 0 && static_cast<std::size_t>(target.sector) < world.sectors.size())
    {
        BuildSector &sector = world.sectors[static_cast<std::size_t>(target.sector)];
        if (sector.hitag == 0)
            /**
             * @brief Handles operate sector for this part of the game.
             * @return The operate sector value.
             */
            OperateSector(static_cast<std::size_t>(target.sector));
    }
}

void KenBuildInteractionSystem::ToggleSwitchTexture(std::int16_t &texture, bool &oneShot)
{
    if (texture == KenBuildTiles::Switch1On)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::GiftBox);
        oneShot = true;
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    } else if (texture == KenBuildTiles::GiftBox)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::Switch1On);
        oneShot = true;
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    } else if (texture == KenBuildTiles::Switch2On)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::Switch2Off);
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    } else if (texture == KenBuildTiles::Switch2Off)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::Switch2On);
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    } else if (texture == KenBuildTiles::Switch3Off)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::Switch3On);
    /**
     * @brief Handles if for this part of the game.
     * @param texture The texture value used by this operation.
     * @return The if value.
     */
    } else if (texture == KenBuildTiles::Switch3On)
    {
        texture = static_cast<std::int16_t>(KenBuildTiles::Switch3Off);
    }
}

void KenBuildInteractionSystem::ActivateSectorHitag(std::int16_t hitag)
{
    if (!imports_ || !imports_->world || hitag == 0) return;
    BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sectors.size(); ++index)
    {
        if (world.sectors[index].hitag == hitag)
            /**
             * @brief Handles operate sector for this part of the game.
             * @param index Index of the requested item.
             * @return The operate sector value.
             */
            OperateSector(index);
    }
}

void KenBuildInteractionSystem::OperateSector(std::size_t sectorIndex)
{
    BuildWorld &world = *imports_->world;
    if (sectorIndex >= world.sectors.size()) return;

    BuildSector &sector = world.sectors[sectorIndex];
    if (sector.lotag != KenBuildSectorTags::Door &&
        sector.lotag != KenBuildSectorTags::FloorDoor &&
        sector.lotag != KenBuildSectorTags::CeilingAndFloorDoor)
        return;

    auto animation = std::find_if(doors_.begin(), doors_.end(), [sectorIndex](const DoorAnimation &door)
    {
        return door.sector == sectorIndex;
    });

    if (animation == doors_.end())
    {
        DoorAnimation door;
        door.sector = sectorIndex;
        door.closedCeiling = static_cast<double>(sector.ceilingZ);
        door.closedFloor = static_cast<double>(sector.floorZ);
        door.openCeiling = door.closedCeiling;
        door.openFloor = door.closedFloor;
        const bool closedAtSamePlane = std::abs(door.closedCeiling - door.closedFloor) < 1.0;
        door.isOpen = !closedAtSamePlane;

        const std::int16_t tag = sector.lotag;
        if (tag == KenBuildSectorTags::CeilingAndFloorDoor && !closedAtSamePlane)
        {
            const double midpoint = (door.closedCeiling + door.closedFloor) * 0.5;
            door.closedCeiling = midpoint;
            door.closedFloor = midpoint;
        }

        if (tag == KenBuildSectorTags::Door || tag == KenBuildSectorTags::CeilingAndFloorDoor)
        {
            if (closedAtSamePlane)
            {
                const std::int32_t neighbor = imports_->geometry->NextSectorNeighborZ(
                    static_cast<std::int32_t>(sectorIndex), sector.floorZ, false, false);
                if (neighbor < 0) return;
                door.openCeiling = static_cast<double>(world.sectors[static_cast<std::size_t>(neighbor)].ceilingZ);
            /**
             * @brief Handles if for this part of the game.
             * @param tag The tag value used by this operation.
             * @return The if value.
             */
            } else if (tag == KenBuildSectorTags::Door)
            {
                door.closedCeiling = door.closedFloor;
            }
        }

        if (tag == KenBuildSectorTags::FloorDoor || tag == KenBuildSectorTags::CeilingAndFloorDoor)
        {
            if (closedAtSamePlane)
            {
                const std::int32_t neighbor = imports_->geometry->NextSectorNeighborZ(
                    static_cast<std::int32_t>(sectorIndex), sector.ceilingZ, true, true);
                if (neighbor < 0) return;
                door.openFloor = static_cast<double>(world.sectors[static_cast<std::size_t>(neighbor)].floorZ);
            /**
             * @brief Handles if for this part of the game.
             * @param tag The tag value used by this operation.
             * @return The if value.
             */
            } else if (tag == KenBuildSectorTags::FloorDoor)
            {
                door.closedFloor = door.closedCeiling;
            }
        }

        animation = doors_.insert(doors_.end(), door);
    }

    DoorAnimation &door = *animation;
    door.targetOpen = door.animating ? !door.targetOpen : !door.isOpen;
    door.targetCeiling = door.targetOpen ? door.openCeiling : door.closedCeiling;
    door.targetFloor = door.targetOpen ? door.openFloor : door.closedFloor;
    door.animating = true;
    if (sound_) SayAtSector("updowndr.wav", 4096 + sound_->Jitter(255) - 128, 256, sectorIndex);
}

void KenBuildInteractionSystem::UpdateDoorAnimations()
{
    BuildWorld &world = *imports_->world;
    for (DoorAnimation &animation : doors_)
    {
        if (!animation.animating || animation.sector >= world.sectors.size()) continue;

        BuildSector &sector = world.sectors[animation.sector];
        const auto approach = [speed = animation.speed](double current, double target)
        {
            if (current < target) return std::min(current + speed, target);
            if (current > target) return std::max(current - speed, target);
            return current;
        };

        sector.ceilingZ = static_cast<std::int32_t>(approach(sector.ceilingZ, animation.targetCeiling));
        sector.floorZ = static_cast<std::int32_t>(approach(sector.floorZ, animation.targetFloor));

        if (sector.ceilingZ == static_cast<std::int32_t>(animation.targetCeiling) &&
            sector.floorZ == static_cast<std::int32_t>(animation.targetFloor))
        {
            animation.isOpen = animation.targetOpen;
            animation.animating = false;
        }
    }
}

void KenBuildInteractionSystem::UpdatePickups()
{
    BuildWorld &world = *imports_->world;
    const std::int32_t currentSector = world.camera.sector;
    if (currentSector < 0 || static_cast<std::size_t>(currentSector) >= world.sectors.size()) return;

    /**
     * @brief Handles sectors to check for this part of the game.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> sectorsToCheck(world.sectors.size(), false);
    sectorsToCheck[static_cast<std::size_t>(currentSector)] = true;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(currentSector)];
    const std::uint64_t wallEnd = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    for (std::uint64_t wallIndex = sector.firstWall; wallIndex < wallEnd && wallIndex < world.walls.size(); ++wallIndex)
    {
        const std::int32_t neighbor = world.walls[static_cast<std::size_t>(wallIndex)].nextSector;
        if (neighbor >= 0 && static_cast<std::size_t>(neighbor) < sectorsToCheck.size())
            sectorsToCheck[static_cast<std::size_t>(neighbor)] = true;
    }

    const double playerX = world.camera.position.x;
    const double playerY = world.camera.position.y;
    const double playerZ = world.camera.position.z / 256.0;

    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        BuildSprite &sprite = world.sprites[index];
        if (sprite.status < 0 || sprite.sector < 0 ||
            (sprite.flags & KenBuildInvisibleFlag) != 0 ||
            static_cast<std::size_t>(sprite.sector) >= sectorsToCheck.size() ||
            !sectorsToCheck[static_cast<std::size_t>(sprite.sector)])
            continue;

        const double distance = std::abs(playerX - sprite.position.x) +
            std::abs(playerY - sprite.position.y);
        if (distance >= 512.0) continue;

        const BuildTile *tile = imports_->assets->GetTile(
            sprite.texture < 0 ? BuildMaxTiles : static_cast<std::size_t>(sprite.texture));
        const double tileHalfHeight = tile ? static_cast<double>(tile->height) * 0.5 : 0.0;
        const double spriteCenterZ = (sprite.position.z / 256.0) - tileHalfHeight;
        if (std::abs(playerZ - spriteCenterZ) > 40.0) continue;

        std::int32_t healthAmount = 0;
        std::int32_t respawnTicks = 0;
        const std::int32_t repeatSum = static_cast<std::int32_t>(sprite.xRepeat) + sprite.yRepeat;
        switch (sprite.texture)
        {
            case KenBuildTiles::Coin:
                healthAmount = 5;
                respawnTicks = 120 * 60;
                break;
            case KenBuildTiles::Diamonds:
                healthAmount = 15;
                respawnTicks = 120 * 120;
                break;
            case KenBuildTiles::CoinStack:
                healthAmount = 25;
                respawnTicks = 120 * 180;
                break;
            case KenBuildTiles::GiftBox:
                healthAmount = std::max((static_cast<std::int32_t>(sprite.xRepeat) * sprite.yRepeat) >> 8, 1);
                respawnTicks = 90 * repeatSum;
                break;
            case KenBuildTiles::Cannon:
                /**
                 * @brief Handles add bombs for this part of the game.
                 * @return The add bombs value.
                 */
                player_->AddBombs(repeatSum >> 1);
                respawnTicks = 60 * repeatSum;
                break;
            case KenBuildTiles::Launcher:
                /**
                 * @brief Handles add missiles for this part of the game.
                 * @return The add missiles value.
                 */
                player_->AddMissiles(repeatSum >> 1);
                respawnTicks = 90 * repeatSum;
                break;
            case KenBuildTiles::GrabCannon:
                /**
                 * @brief Handles add grabbers for this part of the game.
                 * @return The add grabbers value.
                 */
                player_->AddGrabbers(repeatSum >> 1);
                respawnTicks = 120 * repeatSum;
                break;
            case KenBuildTiles::Airplane:
                /**
                 * @brief Handles add flight time for this part of the game.
                 * @param repeatSum The repeat sum value used by this operation.
                 * @return The add flight time value.
                 */
                player_->AddFlightTime(60 * repeatSum);
                respawnTicks = 120 * repeatSum;
                break;
            default:
                continue;
        }

        if (healthAmount > 0) player_->Heal(healthAmount);
        /**
         * @brief Handles say pickup for this part of the game.
         * @param sprite Sprite being moved or checked.
         * @return The say pickup value.
         */
        SayPickup(sprite);
        if (sprite.status == KenBuildSpriteNoRespawn)
        {
            sprite.status = -1;
            sprite.sector = -1;
            sprite.flags = static_cast<std::uint16_t>(sprite.flags | KenBuildInvisibleFlag);
        } else
        {
            sprite.flags = static_cast<std::uint16_t>(sprite.flags | KenBuildInvisibleFlag);
            sprite.extra = static_cast<std::int16_t>(std::min(respawnTicks,
                static_cast<std::int32_t>(std::numeric_limits<std::int16_t>::max())));
            sprite.status = KenBuildSpriteRespawning;
        }
    }
}

void KenBuildInteractionSystem::UpdateRespawningPickups()
{
    BuildWorld &world = *imports_->world;
    for (BuildSprite &sprite : world.sprites)
    {
        if (sprite.status != KenBuildSpriteRespawning) continue;
        sprite.extra = static_cast<std::int16_t>(sprite.extra - 3);
        if (sprite.extra < 0)
        {
            sprite.flags = static_cast<std::uint16_t>(sprite.flags & ~KenBuildInvisibleFlag);
            sprite.extra = -1;
            sprite.status = 0;
        }
    }
}

