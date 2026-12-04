#include "Duke3DMapEventSystem.h"
#include "Duke3DSoundBank.h"
#include "Duke3DSpawnRules.h"

#include <Audio/BuildAudio.h>
#include <Core/BuildWorld.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>

namespace
{
constexpr double TickSeconds = 1.0 / 30.0;
constexpr double Pi = 3.14159265358979323846;
constexpr std::int32_t LoopFlag = Duke3DSoundBank::LoopFlag;
constexpr std::int32_t SectorRandomFlag = Duke3DSoundBank::GlobalFlag;
constexpr std::int32_t ReverbLow = 1000;
constexpr std::int32_t ReverbHigh = 2000;
constexpr std::int32_t MaximumSoundNumber = 999;
constexpr std::int32_t VehicleLifetimeTicks = 26 * 8;
constexpr std::int32_t VehicleSoundTick = 4;
constexpr std::int32_t VehicleFlashInterval = 4;
constexpr std::int32_t ShakeDurationTicks = 16;
constexpr std::int32_t ExplosionSound = 9;
constexpr std::int32_t WarAmbienceSound = 232;
constexpr double FlashSeconds = 0.7;
constexpr double RandomSoundBaseCooldown = 40.0;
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
        emitter.radius = std::max<std::int32_t>(sprite.hitag, 0);
        if (sprite.lotag >= ReverbLow && sprite.lotag < ReverbHigh)
        {
            emitter.mode = EmitterMode::Reverb;
        } else if (sprite.lotag >= 0 && sprite.lotag <= MaximumSoundNumber && sounds_)
        {
            const Duke3DSoundBank::NumberedSound *sound = sounds_->FindNumberedSound(sprite.lotag);
            if (!sound) continue;
            emitter.rangeAmbient = (sound->flags & Duke3DSoundBank::MapEmitterFlag) != 0;
            emitter.sectorRandom = (sound->flags & SectorRandomFlag) != 0;
            if (!emitter.rangeAmbient && !emitter.sectorRandom) continue;
            emitter.mode = EmitterMode::Sound;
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

    UpdateEmitters(deltaSeconds);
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

void Duke3DMapEventSystem::UpdateEmitters(double deltaSeconds)
{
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
            emitter.inside = false;
            continue;
        }

        const Duke3DSoundBank::NumberedSound *definition =
            sounds_->FindNumberedSound(emitter.sound);
        if (!definition) continue;

        // Bit 2 marks sounds that MUSICANDSFX plays inside the marker radius.
        // The sound's loop bit decides whether it loops or plays once on entry.
        if (emitter.rangeAmbient)
        {
            const bool near = distance < emitter.radius;
            if (near && !emitter.inside)
            {
                BuildVoiceParams params;
                params.loop = (definition->flags & LoopFlag) != 0;
                emitter.voice = sounds_->PlayNumberedAt(emitter.sound,
                    sprite.position, sprite.sector, params, true,
                    static_cast<std::int32_t>(emitter.sprite), emitter.radius);
                emitter.inside = emitter.voice != 0;
            } else if (!near && emitter.inside)
            {
                if (emitter.voice != 0) sounds_->StopVoice(emitter.voice);
                emitter.voice = 0;
                emitter.inside = false;
            }

            if (near && emitter.voice != 0 && audio->IsActive(emitter.voice))
                sounds_->UpdateVoicePosition(emitter.voice, sprite.position,
                    sprite.sector, emitter.radius);
            else if (near && emitter.inside &&
                     (definition->flags & LoopFlag) != 0)
            {
                emitter.voice = 0;
                emitter.inside = false;
            }
        }

        // Bit 16 makes MUSICANDSFX play a random, centered sound in its sector.
        if (emitter.sectorRandom)
        {
            emitter.cooldown = std::max(emitter.cooldown - deltaSeconds, 0.0);
            const bool inSector = world.camera.sector == sprite.sector;
            if (inSector && emitter.cooldown <= 0.0)
            {
                const std::int32_t variants = std::max<std::int32_t>(sprite.hitag, 0) + 1;
                const std::int32_t number = emitter.sound +
                    static_cast<std::int32_t>(NextRandom() % static_cast<std::uint32_t>(variants));
                const double randomDelay = static_cast<double>(
                    NextRandom() % static_cast<std::uint32_t>(26 * 40)) / 26.0;
                emitter.cooldown = RandomSoundBaseCooldown + randomDelay;
                sounds_->PlayNumbered(number, {}, true);
            }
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

std::uint32_t Duke3DMapEventSystem::NextRandom() noexcept
{
    random_ = random_ * 1664525u + 1013904223u;
    return random_ >> 8;
}
