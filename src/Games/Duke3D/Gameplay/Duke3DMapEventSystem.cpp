/**
 * @file Duke3DMapEventSystem.cpp
 * @brief Builds and updates map sound emitters, vehicles, sector effects and tag-triggered events.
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

double BuildAngleRadians(std::int32_t angle) noexcept
{
    return static_cast<double>(angle & 2047) * (2.0 * Pi / 2048.0);
}
}

bool Duke3DMapEventSystem::Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds)
{

    Shutdown();
    if (!imports.world || !imports.sprites) return false;
    imports_ = &imports;
    sounds_ = sounds;

    BuildEmitters();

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

    emitters_.clear();

    vehicles_.clear();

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

        } else if (sprite.lotag >= 0 && sprite.lotag < ReverbLow)
        {
            // MUSICANDSFX uses lotag and hitag as a pair of sound numbers.
            emitter.mode = EmitterMode::SoundMarker;
        } else
        {
            continue;
        }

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

        vehicles_.push_back(vehicle);
    }
}

void Duke3DMapEventSystem::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world) return;


    UpdateEmitters();

    UpdateFlashes(deltaSeconds);

    tickAccumulator_ = std::min(tickAccumulator_ + deltaSeconds, 0.25);
    while (tickAccumulator_ >= TickSeconds)
    {
        tickAccumulator_ -= TickSeconds;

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

            sectors.push_back(sector);
    };

    for (std::size_t index = 0; index < world.sectors.size(); ++index)
    {
        const BuildSector &sector = world.sectors[index];
        if (sector.lotag == lotag && (hitag == -1 || sector.hitag == hitag))

            addSector(static_cast<std::int32_t>(index));
    }

    for (std::size_t index = 0; index < world.walls.size(); ++index)
    {
        const BuildWall &wall = world.walls[index];
        if (wall.lotag != lotag || (hitag != -1 && wall.hitag != hitag)) continue;

        addSector(imports_->geometry->FindSectorOfWall(static_cast<std::int32_t>(index)));
    }

    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.lotag != lotag || (hitag != -1 && sprite.hitag != hitag)) continue;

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

            sounds_->PlayNumberedAt(WarAmbienceSound, sprite.position,
                sprite.sector, {}, true, static_cast<std::int32_t>(vehicle.sprite));

        if (vehicle.tick > VehicleLifetimeTicks)
        {
            if (sounds_) sounds_->PlayNumberedAt(ExplosionSound,
                sprite.position, sprite.sector, {}, false,
                static_cast<std::int32_t>(vehicle.sprite));

            SpawnFlash(sprite.position, sprite.sector);
            shakeTicks_ = ShakeDurationTicks;

            Hide(vehicle.sprite);

        } else if (vehicle.tick % VehicleFlashInterval == 0)
        {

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

    flashes_.push_back({ static_cast<std::size_t>(index), FlashSeconds });
}

void Duke3DMapEventSystem::UpdateFlashes(double deltaSeconds)
{
    for (std::size_t i = 0; i < flashes_.size();)
    {
        flashes_[i].remaining -= deltaSeconds;
        if (flashes_[i].remaining <= 0.0)
        {

            Hide(flashes_[i].sprite);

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

