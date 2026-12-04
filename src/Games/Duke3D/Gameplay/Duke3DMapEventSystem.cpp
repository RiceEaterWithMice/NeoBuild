/**
 * @file Duke3DMapEventSystem.cpp
 * @brief Processes events and tags attached to the current map.
 */
#include "Duke3DMapEventSystem.h"
#include "Duke3DSoundBank.h"
#include "Duke3DSpawnRules.h"

#include <Audio/BuildAudio.h>
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr double TickSeconds = 1.0 / 30.0;
constexpr double Pi = 3.14159265358979323846;
constexpr std::int32_t ReverbLow = 1000;
constexpr std::int32_t ReverbHigh = 2000;
constexpr std::int32_t VehicleLifetimeTicks = 26 * 8;
constexpr std::int32_t VehicleSoundTick = 4;
constexpr std::int32_t VehicleFlashInterval = 4;
constexpr std::int32_t ShakeDurationTicks = 16;
constexpr std::int32_t ExplosionSound = 9;
constexpr std::int32_t WarAmbienceSound = 232;
constexpr double FlashSeconds = 0.7;
constexpr std::size_t MaximumFlashes = 24;

/**
 * @brief Handles build angle radians for this part of Duke3D.
 * @param angle Direction in Build's angle units.
 * @return The build angle radians value.
 */
double BuildAngleRadians(std::int32_t angle) noexcept
{
    return static_cast<double>(angle & 2047) * (2.0 * Pi / 2048.0);
}
}

bool Duke3DMapEventSystem::Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds)
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    Shutdown();
    if (!imports.world || !imports.sprites) return false;
    imports_ = &imports;
    sounds_ = sounds;
    /**
     * @brief Handles build emitters for this part of Duke3D.
     * @return The build emitters value.
     */
    BuildEmitters();
    /**
     * @brief Handles build vehicles for this part of Duke3D.
     * @return The build vehicles value.
     */
    BuildVehicles();
    return true;
}

void Duke3DMapEventSystem::Shutdown() noexcept
{
    if (imports_ && imports_->audio)
    {
        for (const Emitter &emitter : emitters_)
            if (emitter.voice != 0 && sounds_) sounds_->StopVoice(emitter.voice);
        if (reverbActive_) imports_->audio->SetReverb(0);
    }
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    emitters_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    vehicles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    flashes_.clear();
    tickAccumulator_ = 0.0;
    shakeTicks_ = 0;
    reverbActive_ = false;
    imports_ = nullptr;
    sounds_ = nullptr;
}

void Duke3DMapEventSystem::BuildEmitters()
{
    const BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite &sprite = world.sprites[index];
        if (sprite.texture != AmbientMarkerTile || sprite.sector < 0 ||
            static_cast<std::size_t>(sprite.sector) >= world.sectors.size() ||
            Duke3DSpawnRules::IsMultiplayerOnlyMarker(sprite))
            continue;

        Emitter emitter;
        emitter.sprite = index;
        emitter.sound = sprite.lotag;
        emitter.alternateSound = sprite.hitag;
        emitter.radius = std::max<std::int32_t>(sprite.hitag, 0);
        if (sprite.lotag >= ReverbLow && sprite.lotag < ReverbHigh)
        {
            emitter.mode = EmitterMode::Reverb;
        /**
         * @brief Handles if for this part of Duke3D.
         * @return The if value.
         */
        } else if (sprite.lotag >= 0 && sprite.lotag < ReverbLow)
        {
            // MUSICANDSFX uses lotag and hitag as a pair of sound numbers.
            emitter.mode = EmitterMode::SoundMarker;
        } else
        {
            continue;
        }
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @param emitter The emitter value used by this operation.
         * @return The push_back value.
         */
        emitters_.push_back(emitter);
    }
}

void Duke3DMapEventSystem::BuildVehicles()
{
    const BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite &sprite = world.sprites[index];
        if (sprite.texture != CrashingVehicleTile || sprite.sector < 0) continue;
        Vehicle vehicle;
        vehicle.sprite = index;
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @param vehicle The vehicle value used by this operation.
         * @return The push_back value.
         */
        vehicles_.push_back(vehicle);
    }
}

void Duke3DMapEventSystem::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world) return;

    /**
     * @brief Updates emitters using the elapsed time.
     * @return The update emitters value.
     */
    UpdateEmitters();
    /**
     * @brief Updates flashes using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @return The update flashes value.
     */
    UpdateFlashes(deltaSeconds);

    tickAccumulator_ = std::min(tickAccumulator_ + deltaSeconds, 0.25);
    while (tickAccumulator_ >= TickSeconds)
    {
        tickAccumulator_ -= TickSeconds;
        /**
         * @brief Updates vehicles using the elapsed time.
         * @return The update vehicles value.
         */
        UpdateVehicles();
        if (shakeTicks_ > 0) --shakeTicks_;
    }
}

void Duke3DMapEventSystem::FinishVehicleSequences() noexcept
{
    if (!imports_ || !imports_->world) return;
    for (const Vehicle &vehicle : vehicles_) Hide(vehicle.sprite);
}

double Duke3DMapEventSystem::DistanceToPlayer(const BuildSprite &sprite) const noexcept
{
    const BuildVector3 &player = imports_->world->camera.position;
    const double dx = sprite.position.x - player.x;
    const double dy = sprite.position.y - player.y;
    const double dz = (sprite.position.z - player.z) / 16.0;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void Duke3DMapEventSystem::OnSectorActivated(std::int32_t sectorIndex)
{
    if (!imports_ || !imports_->world || !sounds_ || sectorIndex < 0 ||
        static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return;

    BuildWorld &world = *imports_->world;
    const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
    for (Emitter &emitter : emitters_)
    {
        if (emitter.mode != EmitterMode::SoundMarker ||
            emitter.sprite >= world.sprites.size())
            continue;

        const BuildSprite &sprite = world.sprites[emitter.sprite];
        if (sprite.sector != sectorIndex) continue;

        const Duke3DSoundBank::NumberedSound *definition =
            /**
             * @brief Finds numbered sound using the supplied value.
             * @param sound Sound effect to play.
             * @return The find numbered sound value.
             */
            sounds_->FindNumberedSound(emitter.sound);
        const std::int32_t flags = definition ? definition->flags : 0;

        if (!emitter.activated)
        {
            // The original callsound() skips the first sound when bit 16 is set.
            emitter.voice = 0;
            emitter.activeSound = 0;
            if ((flags & Duke3DSoundBank::GlobalFlag) == 0 && emitter.sound > 0)
            {
                emitter.voice = sounds_->PlayNumberedAt(emitter.sound,
                    sprite.position, sprite.sector, {}, true,
                    static_cast<std::int32_t>(emitter.sprite), emitter.radius);
                emitter.activeSound = emitter.sound;
            }

            if (emitter.alternateSound > 0 &&
                emitter.alternateSound < 450 &&
                emitter.alternateSound != emitter.sound)
                /**
                 * @brief Handles stop numbered for this part of Duke3D.
                 * @param alternateSound The alternate sound value used by this operation.
                 * @return The stop numbered value.
                 */
                sounds_->StopNumbered(emitter.alternateSound);

            // Sector lotag 22 uses the first half of callsound() on every activation.
            if ((sector.lotag & 0xff) != 22) emitter.activated = true;
            continue;
        }

        // The original only completes the second half when hitag is a sound ID.
        if (emitter.alternateSound < 0 || emitter.alternateSound >= 450)
            continue;

        if (emitter.alternateSound > 0)
        {
            emitter.voice = sounds_->PlayNumberedAt(emitter.alternateSound,
                sprite.position, sprite.sector, {}, true,
                static_cast<std::int32_t>(emitter.sprite), emitter.radius);
            emitter.activeSound = emitter.alternateSound;
        } else
        {
            emitter.activeSound = 0;
            emitter.voice = 0;
        }

        if ((flags & Duke3DSoundBank::LoopFlag) != 0 ||
            (emitter.alternateSound > 0 &&
             emitter.alternateSound != emitter.sound))
            /**
             * @brief Handles stop numbered for this part of Duke3D.
             * @param sound Sound effect to play.
             * @return The stop numbered value.
             */
            sounds_->StopNumbered(emitter.sound);

        emitter.activated = false;
    }
}

void Duke3DMapEventSystem::OnTagActivated(std::int16_t lotag, std::int16_t hitag)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;

    const BuildWorld &world = *imports_->world;
    std::vector<std::int32_t> sectors;
    const auto addSector = [&sectors, &world](std::int32_t sector)
    {
        if (sector < 0 || static_cast<std::size_t>(sector) >= world.sectors.size())
            return;
        if (std::find(sectors.begin(), sectors.end(), sector) == sectors.end())
            /**
             * @brief Handles push_back for this part of Duke3D.
             * @param sector Index of the map sector for this position.
             * @return The push_back value.
             */
            sectors.push_back(sector);
    };

    for (std::size_t index = 0; index < world.sectors.size(); ++index)
    {
        const BuildSector &sector = world.sectors[index];
        if (sector.lotag == lotag && (hitag == -1 || sector.hitag == hitag))
            /**
             * @brief Handles add sector for this part of Duke3D.
             * @return The add sector value.
             */
            addSector(static_cast<std::int32_t>(index));
    }

    for (std::size_t index = 0; index < world.walls.size(); ++index)
    {
        const BuildWall &wall = world.walls[index];
        if (wall.lotag != lotag || (hitag != -1 && wall.hitag != hitag)) continue;
        /**
         * @brief Handles add sector for this part of Duke3D.
         * @return The add sector value.
         */
        addSector(imports_->geometry->FindSectorOfWall(static_cast<std::int32_t>(index)));
    }

    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.lotag != lotag || (hitag != -1 && sprite.hitag != hitag)) continue;
        /**
         * @brief Handles add sector for this part of Duke3D.
         * @param sector Index of the map sector for this position.
         * @return The add sector value.
         */
        addSector(sprite.sector);
    }

    for (const std::int32_t sector : sectors) OnSectorActivated(sector);
}

void Duke3DMapEventSystem::UpdateEmitters()
{
    if (!imports_ || !imports_->world) return;

    BuildWorld &world = *imports_->world;
    BuildAudio *audio = imports_->audio;
    bool insideReverb = false;
    std::int32_t reverbAmount = 0;

    for (Emitter &emitter : emitters_)
    {
        if (emitter.sprite >= world.sprites.size()) continue;
        const BuildSprite &sprite = world.sprites[emitter.sprite];
        const double distance = DistanceToPlayer(sprite);

        if (emitter.mode == EmitterMode::Reverb)
        {
            if (distance < emitter.radius)
            {
                insideReverb = true;
                reverbAmount = std::max(reverbAmount, emitter.sound - ReverbLow);
            }
            continue;
        }

        if (!audio || !sounds_) continue;
        if (!sounds_->IsAmbienceEnabled() || !sounds_->IsSoundEnabled())
        {
            if (emitter.voice != 0) sounds_->StopVoice(emitter.voice);
            emitter.voice = 0;
            continue;
        }

        if (emitter.voice == 0 || !audio->IsActive(emitter.voice))
        {
            const bool completedVoice = emitter.voice != 0;
            emitter.voice = 0;
            if (completedVoice && emitter.activeSound >= 0 &&
                (sprite.sector >= 0 &&
                 static_cast<std::size_t>(sprite.sector) < world.sectors.size()) &&
                world.sectors[static_cast<std::size_t>(sprite.sector)].lotag < 3 &&
                sprite.lotag < 999)
            {
                const Duke3DSoundBank::NumberedSound *definition =
                    /**
                     * @brief Finds numbered sound using the supplied value.
                     * @param activeSound The active sound value used by this operation.
                     * @return The find numbered sound value.
                     */
                    sounds_->FindNumberedSound(emitter.activeSound);
                if (definition &&
                    (definition->flags & Duke3DSoundBank::GlobalFlag) == 0)
                    emitter.activated = false;
            }
            emitter.activeSound = 0;
            continue;
        }
    }

    if (audio && (insideReverb || reverbActive_))
    {
        /**
         * @brief Sets the reverb to the value supplied by the caller.
         * @return The set reverb value.
         */
        audio->SetReverb(insideReverb ? reverbAmount : 0);
        reverbActive_ = insideReverb;
    }
}

void Duke3DMapEventSystem::UpdateVehicles()
{
    BuildWorld &world = *imports_->world;
    for (Vehicle &vehicle : vehicles_)
    {
        if (vehicle.sprite >= world.sprites.size()) continue;
        BuildSprite &sprite = world.sprites[vehicle.sprite];
        if ((sprite.flags & Duke3DSpawnRules::HiddenFlag) != 0) continue;

        // The vehicle moves along its own heading while sinking.
        const double heading = BuildAngleRadians(sprite.angle);
        const double step = vehicle.velocity * 0.5;
        sprite.position.x += std::cos(heading) * step;
        sprite.position.y += std::sin(heading) * step;
        sprite.position.z += vehicle.fall;
        ++vehicle.tick;

        if (vehicle.tick == VehicleSoundTick && sounds_)
            /**
             * @brief Handles play numbered at for this part of Duke3D.
             * @param WarAmbienceSound The war ambience sound value used by this operation.
             * @param position Destination position in world coordinates.
             * @param sector Index of the map sector for this position.
             * @param true The true value used by this operation.
             * @return The play numbered at value.
             */
            sounds_->PlayNumberedAt(WarAmbienceSound, sprite.position,
                sprite.sector, {}, true, static_cast<std::int32_t>(vehicle.sprite));

        if (vehicle.tick > VehicleLifetimeTicks)
        {
            if (sounds_) sounds_->PlayNumberedAt(ExplosionSound,
                sprite.position, sprite.sector, {}, false,
                static_cast<std::int32_t>(vehicle.sprite));
            /**
             * @brief Handles spawn flash for this part of Duke3D.
             * @param position Destination position in world coordinates.
             * @param sector Index of the map sector for this position.
             * @return The spawn flash value.
             */
            SpawnFlash(sprite.position, sprite.sector);
            shakeTicks_ = ShakeDurationTicks;
            /**
             * @brief Handles hide for this part of Duke3D.
             * @param sprite Sprite being moved or checked.
             * @return The hide value.
             */
            Hide(vehicle.sprite);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param VehicleFlashInterval The vehicle flash interval value used by this operation.
         * @return The if value.
         */
        } else if (vehicle.tick % VehicleFlashInterval == 0)
        {
            /**
             * @brief Handles spawn flash for this part of Duke3D.
             * @param position Destination position in world coordinates.
             * @param sector Index of the map sector for this position.
             * @return The spawn flash value.
             */
            SpawnFlash(sprite.position, sprite.sector);
        }
    }
}

void Duke3DMapEventSystem::SpawnFlash(const BuildVector3 &position, std::int16_t sector)
{
    if (flashes_.size() >= MaximumFlashes || !imports_->sprites) return;

    BuildSprite flash;
    flash.position = position;
    flash.sector = sector;
    flash.texture = ExplosionTile;
    flash.flags = 0;
    flash.xRepeat = 48;
    flash.yRepeat = 48;
    flash.shade = -16;
    const std::int32_t index = imports_->sprites->Create(flash);
    if (index < 0) return;
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @return The push_back value.
     */
    flashes_.push_back({ static_cast<std::size_t>(index), FlashSeconds });
}

void Duke3DMapEventSystem::UpdateFlashes(double deltaSeconds)
{
    for (std::size_t i = 0; i < flashes_.size();)
    {
        flashes_[i].remaining -= deltaSeconds;
        if (flashes_[i].remaining <= 0.0)
        {
            /**
             * @brief Handles hide for this part of Duke3D.
             * @param sprite Sprite being moved or checked.
             * @return The hide value.
             */
            Hide(flashes_[i].sprite);
            /**
             * @brief Handles erase for this part of Duke3D.
             * @return The erase value.
             */
            flashes_.erase(flashes_.begin() + static_cast<std::ptrdiff_t>(i));
        } else
        {
            ++i;
        }
    }
}

void Duke3DMapEventSystem::Hide(std::size_t spriteIndex) noexcept
{
    BuildWorld &world = *imports_->world;
    if (spriteIndex < world.sprites.size())
        Duke3DSpawnRules::Remove(world.sprites[spriteIndex]);
}

void Duke3DMapEventSystem::ApplyCameraShake(BuildCamera &camera) const noexcept
{
    if (shakeTicks_ <= 0) return;
    camera.position.z += 256.0 - static_cast<double>((shakeTicks_ & 1) << 9);
    camera.angle = (camera.angle + ((2 - (shakeTicks_ & 2)) << 2)) & 2047;
}

