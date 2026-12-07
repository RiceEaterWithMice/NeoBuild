#include "Duke3DActorSystem.h"

#include "Duke3DDataFile.h"
#include "Duke3DSpawnRules.h"
#include "Duke3DPlayerController.h"
#include "Duke3DWorldObjectSystem.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>
#include <Audio/BuildAudio.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>

namespace
{
constexpr double MovementClipHeight = 4.0 * 256.0;
constexpr std::uint32_t ActorClipMask = 0x00010001u;
constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;
constexpr std::int16_t TransientSpriteExtra = INT16_MIN;
constexpr double ShrunkMoveScale = 0.5;
constexpr double ExpandedDamageScale = 1.5;
constexpr std::int16_t ProjectileSpriteStatus = 98;
constexpr std::int16_t ImpactSpriteStatus = 99;
constexpr double PlayerProjectileRadius = 160.0;
constexpr double ActorPhysicsTicSeconds = 1.0 / 26.0;
constexpr std::int32_t ActorMaximumFallSpeed = 6144;
constexpr std::int32_t ActorWaterFallSpeed = 3144;
constexpr double ActorFloorClearance = 1.0 * 256.0;
constexpr double ActorZRangeDistance = 127.0;

bool ParseAttackType(const std::string &name, Duke3DActorAttackType &type)
{
    if (name == "melee") type = Duke3DActorAttackType::Melee;
    else if (name == "ranged") type = Duke3DActorAttackType::Ranged;
    else if (name == "passive") type = Duke3DActorAttackType::Passive;
    else return false;
    return true;
}

bool ParseActorRole(const std::string &name, Duke3DActorRole &role)
{
    if (name == "chaser") role = Duke3DActorRole::Chaser;
    else if (name == "guard") role = Duke3DActorRole::Guard;
    else if (name == "patrol") role = Duke3DActorRole::Patrol;
    else if (name == "boss") role = Duke3DActorRole::Boss;
    else return false;
    return true;
}
}

bool Duke3DActorSystem::Initialize(const BuildGameImports &imports, Duke3DSoundBank *sounds)
{
    if (!imports.world || !imports.geometry || !imports.sprites)
        return false;

    imports_ = &imports;
    sounds_ = sounds;
    worldObjects_ = nullptr;
    actors_.clear();
    projectiles_.clear();
    impacts_.clear();
    transientEffects_.clear();
    definitions_.clear();
    actorTicAccumulator_ = 0.0;
    killCount_ = 0;
    difficulty_ = 1;
    gravityConstant_ = 176;

    // These are the standard actor tile numbers, with simple rules so maps
    // can be played without first writing a separate actor list.
    const auto addActors = [this](const int *tiles, std::size_t count,
        std::int32_t health, double speed, std::int32_t contactDamage,
        double attackRange, double radius, Duke3DActorAttackType attackType,
        double projectileSpeed, std::int32_t projectileDamage,
        Duke3DActorRole role = Duke3DActorRole::Chaser,
        bool receivesRadialKnockback = true)
    {
        for (std::size_t index = 0; index < count; ++index)
        {
            Duke3DActorDefinition definition;
            definition.tile = tiles[index];
            definition.badGuy = true;
            definition.health = health;
            definition.moveSpeed = speed;
            definition.contactDamage = contactDamage;
            definition.attackRange = attackRange;
            definition.collisionRadius = radius;
            definition.attackType = attackType;
            definition.projectileSpeed = projectileSpeed;
            definition.projectileDamage = projectileDamage;
            definition.role = role;
            definition.receivesRadialKnockback = receivesRadialKnockback;
            definition.attackInterval = 1.0;
            definition.detectionRange = 4096.0;
            RegisterDefinition(definition);
        }
    };

    const int sharkTiles[] = { 1550 };
    const int lizardTiles[] = { 1680, 1681, 1682, 1715, 1725, 1741, 1742, 1744 };
    const int octabrainTiles[] = { 1820, 1821 };
    const int droneTiles[] = { 1880 };
    const int commanderTiles[] = { 1920, 1921 };
    const int reconTiles[] = { 1960 };
    const int tankTiles[] = { 1975 };
    const int pigcopTiles[] = { 2000, 2001, 2045 };
    const int rotateGunTiles[] = { 2360 };
    const int lizmanTiles[] = { 2120, 2121, 2150, 2160, 2165 };
    const int bossOneTiles[] = { 2630, 2631, 2660, 2670 };
    const int bossTwoTiles[] = { 2710 };
    const int bossThreeTiles[] = { 2760 };
    const int beastTiles[] = { 4610, 4611, 4690 };
    const int bossFourTiles[] = { 4740, 4741 };

    addActors(sharkTiles, std::size(sharkTiles), 60, 90.0, 10, 112.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 10);
    addActors(lizardTiles, std::size(lizardTiles), 35, 70.0, 8, 96.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 8);
    addActors(octabrainTiles, std::size(octabrainTiles), 100, 45.0, 10, 760.0, 112.0,
              Duke3DActorAttackType::Ranged, 620.0, 10);
    addActors(droneTiles, std::size(droneTiles), 40, 115.0, 8, 640.0, 64.0,
              Duke3DActorAttackType::Ranged, 780.0, 8);
    addActors(commanderTiles, std::size(commanderTiles), 120, 55.0, 12, 900.0, 112.0,
              Duke3DActorAttackType::Ranged, 560.0, 12);
    addActors(reconTiles, std::size(reconTiles), 100, 65.0, 10, 1024.0, 128.0,
              Duke3DActorAttackType::Ranged, 720.0, 12, Duke3DActorRole::Guard, false);
    addActors(tankTiles, std::size(tankTiles), 250, 28.0, 18, 1200.0, 192.0,
              Duke3DActorAttackType::Ranged, 520.0, 22, Duke3DActorRole::Boss, false);
    addActors(pigcopTiles, std::size(pigcopTiles), 80, 60.0, 10, 760.0, 112.0,
              Duke3DActorAttackType::Ranged, 640.0, 10);
    addActors(lizmanTiles, std::size(lizmanTiles), 90, 85.0, 12, 112.0, 112.0,
              Duke3DActorAttackType::Melee, 0.0, 12);
    addActors(bossOneTiles, std::size(bossOneTiles), 350, 40.0, 25, 820.0, 160.0,
              Duke3DActorAttackType::Ranged, 500.0, 20, Duke3DActorRole::Boss);
    addActors(bossTwoTiles, std::size(bossTwoTiles), 450, 45.0, 25, 900.0, 160.0,
              Duke3DActorAttackType::Ranged, 520.0, 22, Duke3DActorRole::Boss);
    addActors(bossThreeTiles, std::size(bossThreeTiles), 550, 48.0, 30, 960.0, 176.0,
              Duke3DActorAttackType::Ranged, 540.0, 24, Duke3DActorRole::Boss);
    addActors(beastTiles, std::size(beastTiles), 75, 105.0, 14, 112.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 14);
    addActors(bossFourTiles, std::size(bossFourTiles), 650, 52.0, 32, 1024.0, 176.0,
              Duke3DActorAttackType::Ranged, 580.0, 28, Duke3DActorRole::Boss);
    addActors(rotateGunTiles, std::size(rotateGunTiles), 120, 0.0, 0, 1100.0, 96.0,
              Duke3DActorAttackType::Ranged, 650.0, 12, Duke3DActorRole::Guard, false);

    std::string definitionText;
    if (Duke3DReadTextFile(imports, "DUKE3D.ACTORS", definitionText))
    {
        std::istringstream input(definitionText);
        std::string line;
        std::size_t lineNumber = 0;

        while (std::getline(input, line))
        {
            ++lineNumber;
            const std::size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);

            std::istringstream row(line);
            Duke3DActorDefinition definition;
            definition.badGuy = true;
            if (!(row >> definition.tile)) continue;
            if (!(row >> definition.health >> definition.moveSpeed >>
                  definition.contactDamage >> definition.attackRange >>
                  definition.collisionRadius))
            {
                std::cerr << "Duke3D: invalid actor definition at line "
                          << lineNumber << '\n';
                continue;
            }

            // Extra columns are optional so older definition files keep working.
            row >> definition.detectionRange >> definition.attackInterval;
            std::string attackType;
            if (row >> attackType && !ParseAttackType(attackType, definition.attackType))
            {
                std::cerr << "Duke3D: unknown actor attack type at line "
                          << lineNumber << '\n';
                continue;
            }
            row >> definition.painDuration;
            row >> definition.projectileSpeed >> definition.projectileDamage >>
                definition.projectileTile >> definition.impactTile;
            std::string roleName;
            if (row >> roleName && !ParseActorRole(roleName, definition.role))
            {
                std::cerr << "Duke3D: unknown actor role at line "
                          << lineNumber << '\n';
                continue;
            }
            row >> definition.patrolRadius;

            if (!RegisterDefinition(definition))
                std::cerr << "Duke3D: ignored invalid actor definition at line "
                          << lineNumber << '\n';
        }
    }

    BuildActorsFromMap();
    SetDifficulty(difficulty_);
    return true;
}

void Duke3DActorSystem::Shutdown() noexcept
{
    imports_ = nullptr;
    sounds_ = nullptr;
    worldObjects_ = nullptr;
    definitions_.clear();
    actors_.clear();
    projectiles_.clear();
    impacts_.clear();
    transientEffects_.clear();
    actorTicAccumulator_ = 0.0;
    killCount_ = 0;
}

void Duke3DActorSystem::SetDifficulty(std::uint8_t difficulty) noexcept
{
    static constexpr double HealthScale[] = { 0.75, 1.0, 1.25, 1.5 };
    difficulty_ = std::min<std::uint8_t>(difficulty, 3);
    const double scale = HealthScale[difficulty_];

    for (Actor &actor : actors_)
    {
        const BuildSprite *sprite = imports_ && imports_->sprites
            ? imports_->sprites->Get(actor.spriteIndex) : nullptr;
        const Duke3DActorDefinition *definition = sprite
            ? FindDefinition(sprite->texture) : nullptr;
        if (!definition) continue;
        actor.maximumHealth = std::max(1, static_cast<std::int32_t>(
            std::lround(static_cast<double>(definition->health) * scale)));
        if (actor.alive) actor.health = actor.maximumHealth;
    }
}

bool Duke3DActorSystem::RegisterDefinition(const Duke3DActorDefinition &definition)
{
    if (definition.tile < 0 || definition.health <= 0 ||
        !std::isfinite(definition.moveSpeed) || definition.moveSpeed < 0.0 ||
        definition.contactDamage < 0 ||
        !std::isfinite(definition.attackRange) || definition.attackRange < 0.0 ||
        !std::isfinite(definition.collisionRadius) || definition.collisionRadius <= 0.0 ||
        !std::isfinite(definition.detectionRange) ||
        definition.detectionRange < definition.attackRange ||
        !std::isfinite(definition.attackInterval) || definition.attackInterval <= 0.0 ||
        !std::isfinite(definition.painDuration) || definition.painDuration < 0.0 ||
        !std::isfinite(definition.patrolRadius) || definition.patrolRadius < 0.0 ||
        !std::isfinite(definition.projectileSpeed) || definition.projectileSpeed < 0.0 ||
        definition.projectileDamage < 0 || definition.projectileTile < -1 ||
        definition.impactTile < -1 ||
        definition.projectileTile > INT16_MAX || definition.impactTile > INT16_MAX)
        return false;

    Duke3DActorDefinition registeredDefinition = definition;
    const auto existing = definitions_.find(definition.tile);
    if (existing != definitions_.end())
        registeredDefinition.badGuy = registeredDefinition.badGuy || existing->second.badGuy;
    definitions_[definition.tile] = registeredDefinition;
    return true;
}

std::size_t Duke3DActorSystem::BuildActorsFromMap()
{
    if (!imports_ || !imports_->world) return 0;

    actors_.clear();
    actorTicAccumulator_ = 0.0;
    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
        TrackActorSprite(index);
    return actors_.size();
}

bool Duke3DActorSystem::TrackActorSprite(std::size_t spriteIndex,
                                            bool preserveSpriteProperties)
{
    if (!imports_ || !imports_->sprites) return false;
    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite || sprite->sector < 0 || FindActor(spriteIndex)) return false;

    const Duke3DActorDefinition *definition = FindDefinition(sprite->texture);
    if (!definition || (sprite->flags & HiddenSpriteFlag) != 0) return false;
    if (monstersOff_ && definition->badGuy)
    {
        Duke3DSpawnRules::Remove(*sprite);
        return false;
    }
    if (Duke3DSpawnRules::IsAboveSkill(*sprite, spawnSkill_))
    {
        Duke3DSpawnRules::Remove(*sprite);
        return false;
    }

    if (!preserveSpriteProperties)
    {
        sprite->flags = static_cast<std::uint16_t>(sprite->flags | 1u);
        if (sprite->xRepeat == 0) sprite->xRepeat = 16;
        if (sprite->yRepeat == 0) sprite->yRepeat = 32;
        if (sprite->clipDistance == 0) sprite->clipDistance = 32;
    }

    Actor actor;
    actor.spriteIndex = spriteIndex;
    actor.health = definition->health;
    actor.maximumHealth = definition->health;
    if (sprite->extra < 0)
        sprite->extra = static_cast<std::int16_t>(std::clamp(
            actor.health, 0, static_cast<std::int32_t>(INT16_MAX)));
    actor.homePosition = sprite->position;
    actor.patrolOutbound = true;
    actor.falling = !definition->scriptControlled;
    if (sprite->extra > 0)
        actor.health = std::min(actor.health, static_cast<std::int32_t>(sprite->extra));
    actors_.push_back(actor);
    return true;
}

bool Duke3DActorSystem::SetHealth(std::size_t spriteIndex,
                                  std::int32_t health) noexcept
{
    if (health < 0) return false;
    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive) return false;
    actor->maximumHealth = std::max(actor->maximumHealth, health);
    actor->health = health;
    if (imports_ && imports_->sprites)
    {
        if (BuildSprite *sprite = imports_->sprites->Get(spriteIndex))
            sprite->extra = static_cast<std::int16_t>(
                std::clamp(actor->health, 0, static_cast<std::int32_t>(INT16_MAX)));
    }
    if (actor->health == 0)
    {
        actor->state = Duke3DActorState::Dead;
        actor->stateTimer = 0.0;
        const BuildSprite *sprite = imports_ && imports_->sprites
            ? imports_->sprites->Get(spriteIndex) : nullptr;
        const Duke3DActorDefinition *definition = sprite
            ? FindDefinition(sprite->texture) : nullptr;
        if (!definition || !definition->scriptControlled)
            return Kill(spriteIndex);
    }
    return true;
}

bool Duke3DActorSystem::Kill(std::size_t spriteIndex) noexcept
{
    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive) return false;

    const BuildSprite *sprite = imports_ && imports_->sprites
        ? imports_->sprites->Get(spriteIndex) : nullptr;
    const BuildVector3 soundPosition = sprite ? sprite->position : BuildVector3{};
    const std::int32_t soundSector = sprite ? sprite->sector : -1;
    actor->health = 0;
    if (imports_ && imports_->sprites)
    {
        if (BuildSprite *sprite = imports_->sprites->Get(spriteIndex))
            sprite->extra = 0;
    }
    actor->alive = false;
    actor->state = Duke3DActorState::Dead;
    actor->stateTimer = 0.0;
    actor->effect = Duke3DActorEffect::None;
    actor->effectRemaining = 0.0;
    RemoveActorFromWorld(*actor);
    ++killCount_;
    if (sounds_ && sprite)
        sounds_->PlayAt("enemy_death", soundPosition, soundSector, {},
                        static_cast<std::int32_t>(spriteIndex));
    return true;
}

bool Duke3DActorSystem::ApplyDamage(std::size_t spriteIndex,
                                    std::int32_t amount) noexcept
{
    if (amount <= 0) return false;

    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive || actor->health <= 0) return false;

    const BuildSprite *sprite = imports_ && imports_->sprites
        ? imports_->sprites->Get(spriteIndex) : nullptr;
    const Duke3DActorDefinition *definition = sprite
        ? FindDefinition(sprite->texture) : nullptr;
    const BuildVector3 soundPosition = sprite ? sprite->position : BuildVector3{};
    const std::int32_t soundSector = sprite ? sprite->sector : -1;
    double scaledAmount = static_cast<double>(amount);
    if (actor->effect == Duke3DActorEffect::Expanded)
        scaledAmount *= ExpandedDamageScale;

    const std::int32_t finalDamage = static_cast<std::int32_t>(std::min<double>(
        static_cast<double>(INT32_MAX), std::ceil(scaledAmount)));
    actor->health = std::max(0, actor->health - finalDamage);
    if (imports_ && imports_->sprites)
    {
        if (BuildSprite *mutableSprite = imports_->sprites->Get(spriteIndex))
            mutableSprite->extra = static_cast<std::int16_t>(
                std::clamp(actor->health, 0, static_cast<std::int32_t>(INT16_MAX)));
    }
    if (actor->health == 0)
    {
        actor->state = Duke3DActorState::Dead;
        actor->stateTimer = 0.0;
        actor->effect = Duke3DActorEffect::None;
        actor->effectRemaining = 0.0;
        if (!definition || !definition->scriptControlled)
            return Kill(spriteIndex);
        return true;
    }

    actor->state = Duke3DActorState::Pain;
    actor->stateTimer = definition ? definition->painDuration : 0.2;
    if (sounds_ && sprite)
        sounds_->PlayAt("enemy_pain", soundPosition, soundSector, {},
                        static_cast<std::int32_t>(spriteIndex));
    return true;
}

bool Duke3DActorSystem::ApplyEffect(std::size_t spriteIndex,
                                    Duke3DActorEffect effect,
                                    double durationSeconds) noexcept
{
    if (!std::isfinite(durationSeconds) || durationSeconds <= 0.0 ||
        effect == Duke3DActorEffect::None)
        return false;

    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive) return false;

    actor->effect = effect;
    actor->effectRemaining = std::min(durationSeconds, 120.0);
    if (effect == Duke3DActorEffect::Frozen)
    {
        actor->state = Duke3DActorState::Pain;
        actor->stateTimer = actor->effectRemaining;
    }
    return true;
}

bool Duke3DActorSystem::HasLivingActorWithinRadius(const BuildVector3 &position,
                                                    std::int32_t sector,
                                                    double radius) const noexcept
{
    if (!imports_ || !imports_->sprites || !imports_->geometry || radius <= 0.0)
        return false;

    const double radiusSquared = radius * radius;
    for (const Actor &actor : actors_)
    {
        if (!actor.alive) continue;
        const BuildSprite *sprite = imports_->sprites->Get(actor.spriteIndex);
        if (!sprite || sprite->sector < 0) continue;

        const double dx = sprite->position.x - position.x;
        const double dy = sprite->position.y - position.y;
        const double actorEyeZ = sprite->position.z - 38.0 * 256.0;
        const double dz = actorEyeZ - position.z;
        if (dx * dx + dy * dy + dz * dz > radiusSquared) continue;
        if (sector >= 0 && !imports_->geometry->CanSee(
                position, sector,
                { sprite->position.x, sprite->position.y, actorEyeZ }, sprite->sector))
            continue;
        return true;
    }
    return false;
}

bool Duke3DActorSystem::ApplyRadiusKnockback(std::size_t spriteIndex,
                                             std::int32_t angle,
                                             std::int32_t velocity) noexcept
{
    if (velocity <= 0) return false;
    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive) return false;

    const BuildSprite *sprite = imports_ && imports_->sprites
        ? imports_->sprites->Get(spriteIndex) : nullptr;
    const Duke3DActorDefinition *definition = sprite
        ? FindDefinition(sprite->texture) : nullptr;
    if (!definition || definition->role == Duke3DActorRole::Boss ||
        !definition->receivesRadialKnockback)
        return false;

    const std::int32_t currentVelocity = std::max(0, actor->knockbackVelocity);
    const std::int32_t addedVelocity = std::min(
        static_cast<std::int32_t>(INT16_MAX), velocity);
    actor->knockbackVelocity = std::min(
        static_cast<std::int32_t>(INT16_MAX), currentVelocity + addedVelocity);
    actor->knockbackAngle = angle & 2047;
    return actor->knockbackVelocity > 0;
}

void Duke3DActorSystem::ApplyRadiusDamage(const BuildVector3 &position,
                                          std::int32_t sector,
                                          double radius,
                                          std::int32_t damage) noexcept
{
    ApplyRadiusDamage(position, sector, radius, damage, damage, damage, damage);
}

void Duke3DActorSystem::ApplyRadiusDamage(const BuildVector3 &position,
                                          std::int32_t sector,
                                          double radius,
                                          std::int32_t damage1,
                                          std::int32_t damage2,
                                          std::int32_t damage3,
                                          std::int32_t damage4) noexcept
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry ||
        !std::isfinite(radius) || radius <= 0.0)
        return;

    for (Actor &actor : actors_)
    {
        if (!actor.alive) continue;
        BuildSprite *sprite = imports_->sprites->Get(actor.spriteIndex);
        if (!sprite || sprite->sector < 0) continue;

        const BuildVector3 target{
            sprite->position.x,
            sprite->position.y,
            sprite->position.z - 38.0 * 256.0
        };
        const double dx = target.x - position.x;
        const double dy = target.y - position.y;
        const double dz = target.z - position.z;
        const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (distance >= radius) continue;

        if (sector >= 0 && !imports_->geometry->CanSee(
                position, sector, target, sprite->sector))
            continue;

        std::int32_t lower = damage1;
        std::int32_t upper = damage2;
        if (distance < radius / 3.0)
        {
            lower = damage3;
            upper = damage4;
        } else if (distance < radius * 2.0 / 3.0)
        {
            lower = damage2;
            upper = damage3;
        }

        lower = std::max(0, lower);
        upper = std::max(lower, upper);
        const std::int32_t amount = upper == lower
            ? lower
            : std::uniform_int_distribution<std::int32_t>(
                lower, upper - 1)(random_);
        if (amount > 0) ApplyDamage(actor.spriteIndex, amount);
    }
}

void Duke3DActorSystem::AddKillCount(std::int32_t amount) noexcept
{
    if (amount <= 0) return;
    const std::size_t increment = static_cast<std::size_t>(amount);
    const std::size_t maximum = std::numeric_limits<std::size_t>::max();
    killCount_ = increment > maximum - killCount_
        ? maximum : killCount_ + increment;
}

std::int32_t Duke3DActorSystem::AddTransientEffect(
    const BuildSprite &source, TransientEffectKind kind)
{
    if (!imports_ || !imports_->sprites || !imports_->world ||
        source.sector < 0 ||
        static_cast<std::size_t>(source.sector) >= imports_->world->sectors.size() ||
        source.texture < 0)
        return -1;

    BuildSprite effect = source;
    effect.status = 5;
    effect.extra = TransientSpriteExtra;
    const std::int32_t spriteIndex = imports_->sprites->Create(effect);
    if (spriteIndex < 0) return -1;

    TransientEffect tracked;
    tracked.actor.spriteIndex = static_cast<std::size_t>(spriteIndex);
    tracked.kind = kind;
    tracked.actor.health = 1;
    tracked.actor.maximumHealth = 1;
    tracked.actor.falling = true;
    tracked.actor.homePosition = effect.position;
    transientEffects_.push_back(tracked);
    return spriteIndex;
}

std::size_t Duke3DActorSystem::SpawnPipeBombScrap(
    std::size_t sourceSprite, std::int32_t scrapTile, std::int32_t count,
    std::mt19937 &random)
{
    if (!imports_ || !imports_->sprites || !imports_->world ||
        scrapTile < 0 || scrapTile > INT16_MAX - 15 || count <= 0)
        return 0;

    const BuildSprite *source = imports_->sprites->Get(sourceSprite);
    if (!source || source->sector < 0 ||
        static_cast<std::size_t>(source->sector) >= imports_->world->sectors.size())
        return 0;
    const BuildSprite sourceState = *source;
    const std::int16_t owner = static_cast<std::int16_t>(
        std::min<std::size_t>(sourceSprite, static_cast<std::size_t>(INT16_MAX)));

    std::size_t created = 0;
    const std::int32_t amount = std::clamp(count, 0, 512);
    for (std::int32_t index = 0; index < amount; ++index)
    {
        // Keep the RANDOMSCRAP random calls in the same field order as Atomic:
        // x, y, z, tile, angle, x velocity, then z velocity.
        BuildSprite fragment;
        fragment.position.x = sourceState.position.x +
            static_cast<double>(random() & 255u) - 128.0;
        fragment.position.y = sourceState.position.y +
            static_cast<double>(random() & 255u) - 128.0;
        fragment.position.z = sourceState.position.z - 8.0 * 256.0 -
            static_cast<double>(random() & 8191u);
        fragment.sector = sourceState.sector;
        fragment.texture = static_cast<std::int16_t>(
            scrapTile + static_cast<std::int32_t>(random() & 15u));
        fragment.shade = -8;
        fragment.clipDistance = 32;
        fragment.xRepeat = 48;
        fragment.yRepeat = 48;
        fragment.angle = static_cast<std::int16_t>(random() & 2047u);
        fragment.xVelocity = static_cast<std::int16_t>(64u + (random() & 63u));
        fragment.zVelocity = static_cast<std::int16_t>(
            -512 - static_cast<std::int32_t>(random() & 2047u));
        fragment.owner = owner;
        fragment.flags = 0;
        if (AddTransientEffect(fragment, TransientEffectKind::Scrap) >= 0)
            ++created;
    }
    return created;
}

std::size_t Duke3DActorSystem::SpawnDebris(std::size_t sourceSprite,
                                           std::int32_t tile,
                                           std::int32_t count,
                                           std::int32_t blimpTile,
                                           std::int32_t scrapTile,
                                           const std::array<std::int32_t, 15> &weaponTiles,
                                           std::int32_t scrapRangeStart,
                                           std::int32_t scrapRangeEnd)
{
    if (!imports_ || !imports_->sprites || tile < 0 || count <= 0)
        return 0;
    const BuildSprite *source = imports_->sprites->Get(sourceSprite);
    if (!source) return 0;
    const BuildSprite sourceState = *source;

    const std::int32_t amount = std::clamp(count, 0, 512);
    std::size_t created = 0;
    for (std::int32_t index = amount - 1; index >= 0; --index)
    {
        const bool blimpScrap = sourceState.texture == blimpTile &&
            tile == scrapTile && blimpTile >= 0 && scrapTile >= 0;
        const std::int32_t fragmentTile = tile +
            (blimpScrap ? 0 : static_cast<std::int32_t>(random_() % 3u));

        BuildSprite fragment;
        fragment.position = {
            sourceState.position.x + static_cast<double>(random_() & 255u) - 128.0,
            sourceState.position.y + static_cast<double>(random_() & 255u) - 128.0,
            sourceState.position.z - 8.0 * 256.0 - static_cast<double>(random_() & 8191u)
        };
        fragment.sector = sourceState.sector;
        fragment.texture = static_cast<std::int16_t>(std::clamp(
            fragmentTile, 0, static_cast<std::int32_t>(INT16_MAX)));
        fragment.shade = sourceState.shade;
        fragment.palette = sourceState.palette;
        fragment.xRepeat = static_cast<std::uint8_t>(32u + (random_() & 15u));
        fragment.yRepeat = static_cast<std::uint8_t>(32u + (random_() & 15u));
        fragment.angle = static_cast<std::int16_t>(random_() & 2047u);
        fragment.xVelocity = static_cast<std::int16_t>(32u + (random_() & 127u));
        fragment.zVelocity = static_cast<std::int16_t>(
            -static_cast<std::int32_t>(random_() & 2047u));
        fragment.owner = static_cast<std::int16_t>(std::min<std::size_t>(
            sourceSprite, static_cast<std::size_t>(INT16_MAX)));
        const std::int32_t debrisTile = blimpScrap
            ? weaponTiles[static_cast<std::size_t>(index) % 14u] : -1;
        fragment.yVelocity = static_cast<std::int16_t>(std::clamp(
            debrisTile, -1, static_cast<std::int32_t>(INT16_MAX)));
        const bool scrapFragment = scrapRangeStart >= 0 &&
            fragmentTile >= scrapRangeStart && fragmentTile <= scrapRangeEnd;
        const TransientEffectKind kind = scrapFragment
            ? TransientEffectKind::Scrap : TransientEffectKind::Stationary;
        if (AddTransientEffect(fragment, kind) >= 0) ++created;
    }
    return created;
}

std::size_t Duke3DActorSystem::SpawnGuts(std::size_t sourceSprite,
                                         std::int32_t tile,
                                         std::int32_t count,
                                         std::size_t playerSprite,
                                         std::int32_t commanderTile,
                                         std::int32_t smallGibTile)
{
    if (!imports_ || !imports_->sprites || !imports_->geometry ||
        tile < 0 || count <= 0)
        return 0;
    const BuildSprite *source = imports_->sprites->Get(sourceSprite);
    if (!source) return 0;
    const BuildSprite sourceState = *source;
    if (sourceState.sector < 0) return 0;

    const Duke3DActorDefinition *definition = FindDefinition(sourceState.texture);
    const bool badGuy = definition && definition->badGuy;
    const std::uint8_t repeat = badGuy && sourceState.xRepeat < 16 ? 8 : 32;
    const double floorZ = imports_->geometry->GetFloorZ(
        sourceState.sector, sourceState.position.x, sourceState.position.y);
    double originZ = std::min(sourceState.position.z - 8.0 * 256.0,
                              floorZ - 8.0 * 256.0);
    if (sourceState.texture == commanderTile && commanderTile >= 0)
        originZ -= 24.0 * 256.0;
    const std::uint8_t palette = badGuy && sourceState.palette == 6 ? 6 : 0;
    const std::size_t owner = std::min<std::size_t>(
        playerSprite, static_cast<std::size_t>(INT16_MAX));

    std::size_t created = 0;
    const std::int32_t amount = std::clamp(count, 0, 512);
    for (std::int32_t index = 0; index < amount; ++index)
    {
        const std::int16_t angle = static_cast<std::int16_t>(random_() & 2047u);
        const double x = sourceState.position.x +
            static_cast<double>(random_() & 255u) - 128.0;
        const double y = sourceState.position.y +
            static_cast<double>(random_() & 255u) - 128.0;
        const double z = originZ - static_cast<double>(random_() & 8191u);
        const std::int16_t xVelocity = static_cast<std::int16_t>(
            48u + (random_() & 31u));
        const std::int16_t zVelocity = static_cast<std::int16_t>(
            -512 - static_cast<std::int32_t>(random_() & 2047u));

        BuildSprite gib;
        gib.position = { x, y, z };
        gib.sector = sourceState.sector;
        gib.texture = static_cast<std::int16_t>(std::clamp(
            tile, 0, static_cast<std::int32_t>(INT16_MAX)));
        gib.shade = -32;
        gib.palette = palette;
        gib.xRepeat = repeat;
        gib.yRepeat = repeat;
        if (gib.texture == smallGibTile && smallGibTile >= 0)
        {
            gib.xRepeat >>= 2;
            gib.yRepeat >>= 2;
        }
        gib.angle = angle;
        gib.xVelocity = xVelocity;
        gib.zVelocity = zVelocity;
        gib.owner = static_cast<std::int16_t>(owner);
        if (AddTransientEffect(gib, TransientEffectKind::Gibs) >= 0) ++created;
    }
    return created;
}

std::size_t Duke3DActorSystem::SpawnScatter(std::size_t sourceSprite,
                                            std::int32_t tile,
                                            std::int32_t count)
{
    if (!imports_ || !imports_->sprites || tile < 0 || count <= 0)
        return 0;
    const BuildSprite *source = imports_->sprites->Get(sourceSprite);
    if (!source) return 0;
    const BuildSprite sourceState = *source;

    std::size_t created = 0;
    const std::int32_t amount = std::clamp(count, 0, 512);
    for (std::int32_t index = 0; index < amount; ++index)
    {
        BuildSprite item;
        item.position = {
            sourceState.position.x,
            sourceState.position.y,
            sourceState.position.z - static_cast<double>(random_() % (47u * 256u))
        };
        item.sector = sourceState.sector;
        item.texture = static_cast<std::int16_t>(std::clamp(
            tile, 0, static_cast<std::int32_t>(INT16_MAX)));
        item.shade = -32;
        item.xRepeat = 8;
        item.yRepeat = 8;
        item.angle = static_cast<std::int16_t>(random_() & 2047u);
        item.flags = static_cast<std::uint16_t>(random_() & 12u);
        item.owner = 0;
        if (AddTransientEffect(item, TransientEffectKind::Scatter) >= 0) ++created;
    }
    return created;
}

std::size_t Duke3DActorSystem::SpawnSpriteGlass(std::size_t sourceSprite,
                                                std::int32_t glassTile,
                                                std::int32_t count)
{
    if (!imports_ || !imports_->sprites || glassTile < 0 || count <= 0)
        return 0;
    const BuildSprite *source = imports_->sprites->Get(sourceSprite);
    if (!source) return 0;
    const BuildSprite sourceState = *source;

    std::size_t created = 0;
    const std::int32_t amount = std::clamp(count, 0, 512);
    for (std::int32_t index = amount; index > 0; --index)
    {
        const std::int16_t angle = static_cast<std::int16_t>(random_() & 2047u);
        const double z = sourceState.position.z -
            static_cast<double>((random_() & 16u) << 8);
        const std::int8_t shade = static_cast<std::int8_t>(random_() & 15u);
        const std::int16_t xVelocity = static_cast<std::int16_t>(
            32u + (random_() & 63u));
        const std::int16_t zVelocity = static_cast<std::int16_t>(
            -512 - static_cast<std::int32_t>(random_() & 2047u));

        BuildSprite fragment;
        fragment.position = { sourceState.position.x, sourceState.position.y, z };
        fragment.sector = sourceState.sector;
        fragment.texture = static_cast<std::int16_t>(std::clamp(
            glassTile + (index % 3), 0, static_cast<std::int32_t>(INT16_MAX)));
        fragment.shade = shade;
        fragment.palette = sourceState.palette;
        fragment.xRepeat = 36;
        fragment.yRepeat = 36;
        fragment.angle = angle;
        fragment.xVelocity = xVelocity;
        fragment.zVelocity = zVelocity;
        fragment.owner = static_cast<std::int16_t>(std::min<std::size_t>(
            sourceSprite, static_cast<std::size_t>(INT16_MAX)));
        if (AddTransientEffect(fragment, TransientEffectKind::Glass) >= 0) ++created;
    }
    return created;
}

bool Duke3DActorSystem::ApplyPstompHit(std::size_t targetSprite,
                                                   std::size_t playerSprite,
                                                   std::int32_t jibsTile,
                                                   std::int32_t bloodPoolTile,
                                                   std::int32_t fecesTile,
                                                   std::int32_t nukeBarrelTile,
                                                   std::int32_t tireTile)
{
    if (!imports_ || !imports_->sprites) return false;
    const BuildSprite *target = imports_->sprites->Get(targetSprite);
    const BuildSprite *player = imports_->sprites->Get(playerSprite);
    if (!target || !player || target->sector < 0 || player->sector < 0)
        return false;

    const double dx = target->position.x - player->position.x;
    const double dy = target->position.y - player->position.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    if (distance >= 1400.0) return false;

    const BuildSprite targetCopy = *target;
    SpawnGuts(targetSprite, jibsTile, 7, playerSprite);
    if (bloodPoolTile >= 0)
    {
        BuildSprite bloodPool;
        bloodPool.position = targetCopy.position;
        bloodPool.sector = targetCopy.sector;
        bloodPool.status = 1;
        bloodPool.texture = static_cast<std::int16_t>(std::min(
            bloodPoolTile, static_cast<std::int32_t>(INT16_MAX)));
        bloodPool.shade = targetCopy.shade;
        if (targetCopy.palette == 1)
            bloodPool.palette = 1;
        else if (targetCopy.palette != 6 &&
                 targetCopy.texture != nukeBarrelTile &&
                 targetCopy.texture != tireTile)
            bloodPool.palette = targetCopy.texture == fecesTile ? 7 : 2;
        else
            bloodPool.palette = 0;
        bloodPool.xRepeat = 1;
        bloodPool.yRepeat = 1;
        bloodPool.owner = static_cast<std::int16_t>(std::min<std::size_t>(
            targetSprite, static_cast<std::size_t>(INT16_MAX)));
        AddTransientEffect(bloodPool, TransientEffectKind::BloodPool);
    }

    const Duke3DActorDefinition *definition = FindDefinition(targetCopy.texture);
    if (Actor *actor = FindActor(targetSprite))
    {
        if (actor->alive)
        {
            actor->health = 0;
            actor->alive = false;
            actor->state = Duke3DActorState::Dead;
            actor->stateTimer = 0.0;
            actor->effect = Duke3DActorEffect::None;
            actor->effectRemaining = 0.0;
            if (definition && definition->badGuy) ++killCount_;
            if (BuildSprite *sprite = imports_->sprites->Get(targetSprite))
                sprite->extra = 0;
            RemoveActorFromWorld(*actor);
        }
    } else
    {
        if (BuildSprite *sprite = imports_->sprites->Get(targetSprite))
        {
            sprite->texture = -1;
            sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
            sprite->extra = 0;
        }
        if (definition && definition->badGuy) ++killCount_;
    }

    if (sounds_)
        sounds_->PlayAt("squished", targetCopy.position, targetCopy.sector, {},
                        static_cast<std::int32_t>(targetSprite));
    return true;
}

void Duke3DActorSystem::UpdateTransientEffects(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->sprites ||
        !imports_->geometry || deltaSeconds <= 0.0)
        return;

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    const auto &sine = imports_->world->sineTable;

    const auto hideEffect = [this](TransientEffect &effect, BuildSprite &sprite)
    {
        sprite.texture = -1;
        sprite.flags = static_cast<std::uint16_t>(sprite.flags | HiddenSpriteFlag);
        sprite.xRepeat = 0;
        sprite.yRepeat = 0;
        effect.actor.alive = false;
    };

    const auto moveSector = [this](BuildSprite &sprite)
    {
        const std::int32_t sector = imports_->geometry->FindSector(
            { sprite.position.x, sprite.position.y }, sprite.sector);
        if (sector < 0 ||
            static_cast<std::size_t>(sector) >= imports_->world->sectors.size())
            return false;
        sprite.sector = static_cast<std::int16_t>(sector);
        return true;
    };

    const auto moveHorizontally = [this, &sine](BuildSprite &sprite)
    {
        const std::int32_t angle = sprite.angle & 2047;
        const std::int64_t moveX =
            static_cast<std::int64_t>(sprite.xVelocity) *
            sine[static_cast<std::size_t>((angle + 512) & 2047)] / 16384;
        const std::int64_t moveY =
            static_cast<std::int64_t>(sprite.xVelocity) *
            sine[static_cast<std::size_t>(angle)] / 16384;
        if (moveX == 0 && moveY == 0) return;

        const BuildMoveResult moved = imports_->geometry->ClipMove(
            sprite.position, sprite.sector,
            { static_cast<double>(moveX), static_cast<double>(moveY) },
            std::max(8.0, static_cast<double>(sprite.clipDistance) * 2.0),
            4.0 * 256.0, 4.0 * 256.0, 0x00010001u);
        sprite.position = moved.position;
        sprite.sector = static_cast<std::int16_t>(moved.sector);
    };

    for (TransientEffect &effect : transientEffects_)
    {
        BuildSprite *sprite = imports_->sprites->Get(effect.actor.spriteIndex);
        if (!sprite || sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
            sprite->sector < 0 ||
            static_cast<std::size_t>(sprite->sector) >= imports_->world->sectors.size())
        {
            effect.actor.alive = false;
            continue;
        }

        effect.horizontalTicAccumulator += step;
        while (effect.horizontalTicAccumulator + 1.0e-9 >= ActorPhysicsTicSeconds &&
               effect.actor.alive)
        {
            effect.horizontalTicAccumulator -= ActorPhysicsTicSeconds;
            if (sprite->sector < 0 ||
                static_cast<std::size_t>(sprite->sector) >= imports_->world->sectors.size())
            {
                hideEffect(effect, *sprite);
                break;
            }

            BuildSector &sector =
                imports_->world->sectors[static_cast<std::size_t>(sprite->sector)];
            const double floorZ = imports_->geometry->GetFloorZ(
                sprite->sector, sprite->position.x, sprite->position.y);
            const double ceilingZ = imports_->geometry->GetCeilingZ(
                sprite->sector, sprite->position.x, sprite->position.y);
            if (!std::isfinite(floorZ) || !std::isfinite(ceilingZ) ||
                floorZ <= ceilingZ)
            {
                hideEffect(effect, *sprite);
                break;
            }

            switch (effect.kind)
            {
            case TransientEffectKind::Gibs:
            {
                std::int32_t &animationFrame = effect.temporaryData[0];
                std::int32_t &animationClock = effect.temporaryData[1];
                std::int32_t &landed = effect.temporaryData[2];
                std::int32_t &lifeTics = effect.temporaryData[5];

                if (sprite->xVelocity > 0)
                    --sprite->xVelocity;
                if (lifeTics < 30 * 10)
                    ++lifeTics;
                else
                {
                    hideEffect(effect, *sprite);
                    break;
                }

                const double floorLimit = floorZ - 2.0 * 256.0;
                if (sprite->position.z < floorLimit)
                {
                    if (animationClock < 2)
                        ++animationClock;
                    else if (sector.lotag != 2)
                    {
                        animationClock = 0;
                        const bool dukePiece = sprite->texture == dukeLegTile_ ||
                            sprite->texture == dukeTorsoTile_ ||
                            sprite->texture == dukeGunTile_;
                        const std::int32_t lastFrame = dukePiece ? 6 : 2;
                        animationFrame = animationFrame >= lastFrame
                            ? 0 : animationFrame + 1;
                    }

                    if (sprite->zVelocity < ActorMaximumFallSpeed)
                    {
                        if (sector.lotag == 2)
                        {
                            if (sprite->zVelocity < 1024)
                                sprite->zVelocity = static_cast<std::int16_t>(
                                    sprite->zVelocity + 48);
                            else
                                sprite->zVelocity = 1024;
                        } else
                        {
                            sprite->zVelocity = static_cast<std::int16_t>(
                                std::min(ActorMaximumFallSpeed,
                                    static_cast<std::int32_t>(sprite->zVelocity) +
                                    gravityConstant_ - 50));
                        }
                    }

                    moveHorizontally(*sprite);
                    sprite->position.z += sprite->zVelocity;
                    if (!moveSector(*sprite))
                        hideEffect(effect, *sprite);
                } else
                {
                    if (landed == 0)
                    {
                        if ((sector.floorFlags & 2u) != 0)
                        {
                            hideEffect(effect, *sprite);
                            break;
                        }
                        landed = 1;
                    }

                    const double currentFloor = imports_->geometry->GetFloorZ(
                        sprite->sector, sprite->position.x, sprite->position.y);
                    sprite->position.z = currentFloor - 2.0 * 256.0;
                    sprite->xVelocity = 0;
                    if (gibSixTile_ >= 0 && sprite->texture == gibSixTile_)
                    {
                        ++animationClock;
                        if ((animationClock & 3) == 0 && animationFrame < 7)
                            ++animationFrame;
                        if (animationClock > 20)
                            hideEffect(effect, *sprite);
                    } else if (gibSixTile_ >= 0)
                    {
                        sprite->texture = static_cast<std::int16_t>(gibSixTile_);
                        animationFrame = 0;
                        animationClock = 0;
                    }
                }
                break;
            }

            case TransientEffectKind::Glass:
            {
                std::int32_t &bounceCount = effect.temporaryData[0];
                const double floorLimit = floorZ - ActorFloorClearance;
                std::int32_t gravity = gravityConstant_;
                if (IsFloorSpace(sector))
                    gravity = 0;
                else if (IsCeilingSpace(sector) || sector.lotag == 2)
                    gravity /= 6;

                if (sprite->position.z < floorLimit)
                {
                    if (sprite->zVelocity < ActorMaximumFallSpeed)
                        sprite->zVelocity = static_cast<std::int16_t>(
                            std::min(ActorMaximumFallSpeed,
                                static_cast<std::int32_t>(sprite->zVelocity) + gravity));
                    else
                        sprite->zVelocity = static_cast<std::int16_t>(ActorMaximumFallSpeed);
                    sprite->position.z += sprite->zVelocity;
                }

                if (sprite->position.z >= floorLimit)
                {
                    sprite->position.z = floorLimit;
                    if (bounceCount < 3)
                    {
                        sprite->zVelocity = static_cast<std::int16_t>(
                            -((3 - bounceCount) << 8) -
                            static_cast<std::int32_t>(random_() & 511u));
                        if (sector.lotag == 2) sprite->zVelocity >>= 1;
                        sprite->xRepeat >>= 1;
                        sprite->yRepeat >>= 1;
                        ++bounceCount;
                    } else
                    {
                        hideEffect(effect, *sprite);
                        break;
                    }
                }

                if (sprite->xVelocity > 0)
                    sprite->xVelocity = static_cast<std::int16_t>(
                        std::max(0, static_cast<int>(sprite->xVelocity) - 2));
                else
                    sprite->xVelocity = 0;
                sprite->flags = static_cast<std::uint16_t>(
                    (sprite->flags & ~0x000cu) |
                    ((static_cast<std::uint16_t>(sprite->xVelocity) & 3u) << 2));
                moveHorizontally(*sprite);
                if (!moveSector(*sprite)) hideEffect(effect, *sprite);
                break;
            }

            case TransientEffectKind::Stationary:
                break;

            case TransientEffectKind::Scrap:
            {
                std::int32_t &animationFrame = effect.temporaryData[0];
                std::int32_t &animationClock = effect.temporaryData[1];
                if (sprite->xVelocity > 0)
                    --sprite->xVelocity;
                const double floorLimit = floorZ - 2.0 * 256.0;
                if (sprite->position.z < floorLimit)
                {
                    if (animationClock < 1)
                        ++animationClock;
                    else
                    {
                        animationClock = 0;
                        animationFrame = (animationFrame + 1) & 7;
                    }
                    if (sprite->zVelocity < 4096)
                        sprite->zVelocity = static_cast<std::int16_t>(
                            std::min(4096, static_cast<int>(sprite->zVelocity) +
                                gravityConstant_ - 50));
                    moveHorizontally(*sprite);
                    sprite->position.z += sprite->zVelocity;
                    if (!moveSector(*sprite))
                        hideEffect(effect, *sprite);
                } else
                {
                    sprite->position.z = floorLimit;
                    const BuildSprite droppedSource = *sprite;
                    const bool dropsWeapon = droppedSource.yVelocity > 0;
                    hideEffect(effect, *sprite);
                    if (dropsWeapon && imports_->sprites)
                    {
                        BuildSprite dropped;
                        dropped.position = droppedSource.position;
                        dropped.position.z -= 32.0 * 256.0;
                        dropped.sector = droppedSource.sector;
                        dropped.status = 1;
                        dropped.texture = droppedSource.yVelocity;
                        dropped.shade = -17;
                        dropped.xRepeat = 32;
                        dropped.yRepeat = 32;
                        dropped.zVelocity = -1024;
                        dropped.flags = static_cast<std::uint16_t>(random_() & 4u);
                        dropped.owner = static_cast<std::int16_t>(std::min<std::size_t>(
                            effect.actor.spriteIndex, static_cast<std::size_t>(INT16_MAX)));
                        const std::int32_t droppedIndex = imports_->sprites->Create(dropped);
                        if (droppedIndex >= 0)
                        {
                            if (BuildSprite *created = imports_->sprites->Get(
                                    static_cast<std::size_t>(droppedIndex)))
                                created->hitag = created->lotag = 0;
                        }
                    }
                }
                break;
            }

            case TransientEffectKind::Scatter:
            {
                std::int32_t &phase = effect.temporaryData[0];
                sprite->xVelocity = static_cast<std::int16_t>(
                    static_cast<std::int32_t>(random_() & 7u) +
                    (sine[static_cast<std::size_t>(phase & 2047)] >> 9));
                phase += static_cast<std::int32_t>(random_() & 63u);
                if ((phase & 2047) > 512 && (phase & 2047) < 1596)
                {
                    const std::int32_t limit = sector.lotag == 2 ? 64 : 144;
                    if (sprite->zVelocity < limit)
                        sprite->zVelocity = static_cast<std::int16_t>(
                            static_cast<std::int32_t>(sprite->zVelocity) +
                            (gravityConstant_ >> 5) +
                            static_cast<std::int32_t>(random_() & 7u));
                }

                moveHorizontally(*sprite);
                sprite->position.z += sprite->zVelocity;
                if (!moveSector(*sprite))
                {
                    hideEffect(effect, *sprite);
                    break;
                }

                const double currentFloor = imports_->geometry->GetFloorZ(
                    sprite->sector, sprite->position.x, sprite->position.y);
                if (sprite->position.z > currentFloor)
                {
                    sprite->position.z = currentFloor;
                    sprite->zVelocity = 0;
                    bool nearBloodPool = false;
                    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
                    {
                        const BuildSprite *candidate = imports_->sprites->Get(index);
                        if (bloodPoolTile_ < 0 || !candidate ||
                            candidate->texture != bloodPoolTile_ ||
                            candidate->sector != sprite->sector)
                            continue;
                        const double dx = candidate->position.x - sprite->position.x;
                        const double dy = candidate->position.y - sprite->position.y;
                        if (std::sqrt(dx * dx + dy * dy) < 348.0)
                        {
                            nearBloodPool = true;
                            break;
                        }
                    }
                    if (nearBloodPool) sprite->palette = 2;
                }
                break;
            }

            case TransientEffectKind::BloodPool:
            {
                std::int32_t &initialized = effect.temporaryData[0];
                std::int32_t &growTics = effect.temporaryData[2];
                const double floorLimit = floorZ - ActorFloorClearance;
                std::int32_t gravity = gravityConstant_;
                if (IsFloorSpace(sector))
                    gravity = 0;
                else if (IsCeilingSpace(sector) || sector.lotag == 2)
                    gravity /= 6;

                if (initialized == 0)
                {
                    initialized = 1;
                    if ((sector.floorFlags & 2u) != 0)
                    {
                        hideEffect(effect, *sprite);
                        break;
                    }
                }

                if (sprite->position.z < floorLimit)
                {
                    if (sprite->zVelocity < ActorMaximumFallSpeed)
                        sprite->zVelocity = static_cast<std::int16_t>(
                            std::min(ActorMaximumFallSpeed,
                                static_cast<int>(sprite->zVelocity) + gravity));
                    sprite->position.z += sprite->zVelocity;
                }
                if (sprite->position.z >= floorLimit)
                {
                    sprite->position.z = floorLimit;
                    sprite->zVelocity = 0;
                }
                if (growTics < 32)
                {
                    ++growTics;
                    if (sprite->xRepeat < 32 && sprite->yRepeat < 32)
                    {
                        const std::int32_t growX = static_cast<std::int32_t>(random_() & 3u);
                        const std::int32_t growY = static_cast<std::int32_t>(random_() & 3u);
                        sprite->xRepeat = static_cast<std::uint8_t>(
                            std::min(32, static_cast<int>(sprite->xRepeat) + growX));
                        sprite->yRepeat = static_cast<std::uint8_t>(
                            std::min(32, static_cast<int>(sprite->yRepeat) + growY));
                    }
                    if (growTics == 32)
                    {
                        sprite->xRepeat = static_cast<std::uint8_t>(
                            sprite->xRepeat > 6 ? sprite->xRepeat - 6 : 0);
                        sprite->yRepeat = static_cast<std::uint8_t>(
                            sprite->yRepeat > 6 ? sprite->yRepeat - 6 : 0);
                    }
                }
                break;
            }
            }
        }
    }

    transientEffects_.erase(std::remove_if(transientEffects_.begin(),
        transientEffects_.end(),
        [](const TransientEffect &effect) { return !effect.actor.alive; }),
        transientEffects_.end());
}

void Duke3DActorSystem::FixedUpdate(double deltaSeconds,
                                    Duke3DPlayerController &player)
{
    if (!imports_ || !imports_->world || !imports_->geometry ||
        !imports_->sprites || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    actorTicAccumulator_ += std::clamp(deltaSeconds, 0.0, 0.1);
    while (actorTicAccumulator_ + 1.0e-9 >= ActorPhysicsTicSeconds)
    {
        actorTicAccumulator_ -= ActorPhysicsTicSeconds;

        // Keep AI, enemy shots and temporary effects on the same game clock.
        for (Actor &actor : actors_)
            if (actor.alive)
                UpdateActor(actor, ActorPhysicsTicSeconds, player);
        UpdateTransientEffects(ActorPhysicsTicSeconds);

        // Dropped weapons and loose pickups are ordinary status-1 sprites, not
        // CON actors. Give any such sprite with vertical speed the same gravity
        // update as an actor, while leaving the player and registered actors alone.
        const std::int32_t playerSpriteIndex = player.GetPlayerSpriteIndex();
        for (std::size_t spriteIndex = 0;
             spriteIndex < imports_->world->sprites.size(); ++spriteIndex)
        {
            if (static_cast<std::int32_t>(spriteIndex) == playerSpriteIndex ||
                FindActor(spriteIndex))
                continue;

            BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
            if (!sprite || sprite->status != 1 || sprite->texture < 0 ||
                sprite->zVelocity == 0 || sprite->xRepeat == 0 || sprite->yRepeat == 0 ||
                (sprite->flags & HiddenSpriteFlag) != 0)
                continue;

            Actor looseSprite;
            looseSprite.spriteIndex = spriteIndex;
            looseSprite.falling = true;
            UpdateVerticalMovement(looseSprite, *sprite, ActorPhysicsTicSeconds);
        }

        UpdateProjectiles(ActorPhysicsTicSeconds, player);
    }
}

bool Duke3DActorSystem::IsActor(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor && actor->alive;
}

bool Duke3DActorSystem::IsBadGuy(std::size_t spriteIndex) const noexcept
{
    if (!imports_ || !imports_->sprites) return false;

    const BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    const Duke3DActorDefinition *definition = sprite
        ? FindDefinition(sprite->texture) : nullptr;
    return definition && definition->badGuy;
}

bool Duke3DActorSystem::IsScriptControlledActor(
    std::size_t spriteIndex) const noexcept
{
    if (!imports_ || !imports_->sprites) return false;
    const BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return false;
    const Duke3DActorDefinition *definition = FindDefinition(sprite->texture);
    return definition && definition->scriptControlled;
}

std::int32_t Duke3DActorSystem::GetHealth(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor ? actor->health : 0;
}

std::int32_t Duke3DActorSystem::GetRadialKnockbackVelocity(
    std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor && actor->alive ? actor->knockbackVelocity : 0;
}

Duke3DActorState Duke3DActorSystem::GetState(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor ? actor->state : Duke3DActorState::Dead;
}

Duke3DActorEffect Duke3DActorSystem::GetEffect(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor ? actor->effect : Duke3DActorEffect::None;
}

std::size_t Duke3DActorSystem::GetLivingActorCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(actors_.begin(), actors_.end(),
        [](const Actor &actor) { return actor.alive && actor.health > 0; }));
}

std::size_t Duke3DActorSystem::GetKillCount() const noexcept
{
    return killCount_;
}

std::size_t Duke3DActorSystem::GetActiveProjectileCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return projectile.active; }));
}

void Duke3DActorSystem::ResetTransientState() noexcept
{
    actorTicAccumulator_ = 0.0;
    for (Actor &actor : actors_)
        actor.verticalTicAccumulator = 0.0;
    for (const Projectile &projectile : projectiles_)
        HideProjectileSprite(projectile.spriteIndex);
    for (const ImpactEffect &impact : impacts_)
        HideProjectileSprite(impact.spriteIndex);
    for (const TransientEffect &effect : transientEffects_)
    {
        BuildSprite *sprite = imports_ && imports_->sprites
            ? imports_->sprites->Get(effect.actor.spriteIndex) : nullptr;
        if (sprite)
        {
            sprite->xRepeat = 0;
            sprite->yRepeat = 0;
        }
    }
    projectiles_.clear();
    impacts_.clear();
    transientEffects_.clear();
}

std::vector<Duke3DActorSaveState> Duke3DActorSystem::CaptureSaveState() const
{
    std::vector<Duke3DActorSaveState> state;
    state.reserve(actors_.size());
    for (const Actor &actor : actors_)
    {
        const BuildSprite *sprite = imports_ && imports_->sprites
            ? imports_->sprites->Get(actor.spriteIndex) : nullptr;
        // The save file stores map sprites and leaves short-lived visual actors out.
        if (!sprite || sprite->extra == INT16_MIN) continue;

        state.push_back({ actor.spriteIndex, actor.health, actor.attackCooldown,
            actor.stateTimer, actor.effectRemaining, actor.state, actor.effect,
            actor.alive, actor.knockbackVelocity, actor.knockbackAngle });
    }
    return state;
}

bool Duke3DActorSystem::RestoreSaveState(
    const std::vector<Duke3DActorSaveState> &state) noexcept
{
    // The saved sprite list omits transient effects. Remove their actor records
    // before matching the persistent actors that remain in the loaded world.
    if (!imports_ || !imports_->sprites) return false;
    actors_.erase(std::remove_if(actors_.begin(), actors_.end(),
        [this](const Actor &actor)
        {
            const BuildSprite *sprite = imports_->sprites->Get(actor.spriteIndex);
            return !sprite || sprite->extra == INT16_MIN;
        }), actors_.end());

    if (state.size() != actors_.size()) return false;
    for (std::size_t index = 0; index < state.size(); ++index)
    {
        const Duke3DActorSaveState &saved = state[index];
        const BuildSprite *savedSprite = imports_->sprites->Get(saved.spriteIndex);
        const Duke3DActorDefinition *savedDefinition = savedSprite
            ? FindDefinition(savedSprite->texture) : nullptr;
        const bool scriptDeathState = saved.alive && saved.health == 0 &&
            saved.state == Duke3DActorState::Dead &&
            savedDefinition && savedDefinition->scriptControlled;
        if (saved.spriteIndex != actors_[index].spriteIndex || saved.health < 0 ||
            (saved.alive && saved.health == 0 && !scriptDeathState) ||
            (!saved.alive && saved.health != 0) ||
            !std::isfinite(saved.attackCooldown) || saved.attackCooldown < 0.0 ||
            !std::isfinite(saved.stateTimer) || saved.stateTimer < 0.0 ||
            !std::isfinite(saved.effectRemaining) || saved.effectRemaining < 0.0 ||
            static_cast<std::uint8_t>(saved.state) > static_cast<std::uint8_t>(Duke3DActorState::Dead) ||
            static_cast<std::uint8_t>(saved.effect) > static_cast<std::uint8_t>(Duke3DActorEffect::Expanded) ||
            (saved.alive && saved.state == Duke3DActorState::Dead && !scriptDeathState) ||
            (!saved.alive && saved.state != Duke3DActorState::Dead) ||
            (saved.effect == Duke3DActorEffect::None && saved.effectRemaining != 0.0) ||
            (saved.effect != Duke3DActorEffect::None && saved.effectRemaining <= 0.0) ||
            saved.knockbackVelocity < 0 || saved.knockbackVelocity > INT16_MAX ||
            saved.knockbackAngle < 0 || saved.knockbackAngle > 2047)
            return false;
    }

    killCount_ = 0;
    for (std::size_t index = 0; index < state.size(); ++index)
    {
        Actor &actor = actors_[index];
        actor.health = state[index].health;
        actor.attackCooldown = state[index].attackCooldown;
        actor.stateTimer = state[index].stateTimer;
        actor.effectRemaining = state[index].effectRemaining;
        actor.verticalTicAccumulator = 0.0;
        actor.state = state[index].state;
        actor.effect = state[index].effect;
        actor.alive = state[index].alive;
        actor.knockbackVelocity = state[index].knockbackVelocity;
        actor.knockbackAngle = state[index].knockbackAngle;
        if (!actor.alive) ++killCount_;
    }
    return true;
}

const Duke3DActorDefinition *Duke3DActorSystem::FindDefinition(
    std::int32_t tile) const noexcept
{
    const auto found = definitions_.find(tile);
    return found == definitions_.end() ? nullptr : &found->second;
}

Duke3DActorSystem::Actor *Duke3DActorSystem::FindActor(std::size_t spriteIndex) noexcept
{
    const auto found = std::find_if(actors_.begin(), actors_.end(),
        [spriteIndex](const Actor &actor) { return actor.spriteIndex == spriteIndex; });
    return found == actors_.end() ? nullptr : &*found;
}

const Duke3DActorSystem::Actor *Duke3DActorSystem::FindActor(
    std::size_t spriteIndex) const noexcept
{
    const auto found = std::find_if(actors_.begin(), actors_.end(),
        [spriteIndex](const Actor &actor) { return actor.spriteIndex == spriteIndex; });
    return found == actors_.end() ? nullptr : &*found;
}

bool Duke3DActorSystem::IsFloorSpace(const BuildSector &sector) const noexcept
{
    if ((sector.floorFlags & 1u) == 0 || sector.ceilingPalette != 0)
        return false;
    return (moonSkyTile_ >= 0 && sector.floorTexture == moonSkyTile_) ||
        (bigOrbitTile_ >= 0 && sector.floorTexture == bigOrbitTile_);
}

bool Duke3DActorSystem::IsCeilingSpace(const BuildSector &sector) const noexcept
{
    if ((sector.ceilingFlags & 1u) == 0 || sector.ceilingPalette != 0)
        return false;
    return (moonSkyTile_ >= 0 && sector.ceilingTexture == moonSkyTile_) ||
        (bigOrbitTile_ >= 0 && sector.ceilingTexture == bigOrbitTile_);
}

void Duke3DActorSystem::UpdateVerticalMovement(Actor &actor, BuildSprite &sprite,
                                                    double deltaSeconds) noexcept
{
    if (!imports_ || !imports_->geometry || !imports_->world ||
        sprite.sector < 0 ||
        static_cast<std::size_t>(sprite.sector) >= imports_->world->sectors.size())
        return;

    actor.verticalTicAccumulator += deltaSeconds;
    while (actor.verticalTicAccumulator + 1.0e-9 >= ActorPhysicsTicSeconds)
    {
        actor.verticalTicAccumulator -= ActorPhysicsTicSeconds;
        const BuildVector3 rangePosition{
            sprite.position.x, sprite.position.y,
            sprite.position.z - ActorFloorClearance
        };
        BuildVerticalRange range;
        const bool usesSpriteZRange = sprite.status == 1 || sprite.status == 10 ||
            sprite.status == 2 || sprite.status == 6;
        if (usesSpriteZRange)
        {
            range = imports_->geometry->GetZRange(
                rangePosition, sprite.sector, ActorZRangeDistance, ActorClipMask);
        } else
        {
            range.floorZ = imports_->geometry->GetFloorZ(
                sprite.sector, sprite.position.x, sprite.position.y);
            range.ceilingZ = imports_->geometry->GetCeilingZ(
                sprite.sector, sprite.position.x, sprite.position.y);
        }
        if (!std::isfinite(range.floorZ) || !std::isfinite(range.ceilingZ) ||
            range.floorZ < range.ceilingZ)
        {
            sprite.zVelocity = 0;
            actor.falling = false;
            continue;
        }

        const BuildSector &sector =
            imports_->world->sectors[static_cast<std::size_t>(sprite.sector)];
        std::int32_t gravity = gravityConstant_;
        if (IsFloorSpace(sector))
            gravity = 0;
        else if (IsCeilingSpace(sector) || sector.lotag == 2)
            gravity = gravityConstant_ / 6;

        const double floorLimit = range.floorZ - ActorFloorClearance;
        if (sprite.position.z < floorLimit)
        {
            if (sector.lotag == 2 && sprite.zVelocity > 3122)
                sprite.zVelocity = static_cast<std::int16_t>(ActorWaterFallSpeed);

            if (sprite.zVelocity < ActorMaximumFallSpeed)
                sprite.zVelocity = static_cast<std::int16_t>(
                    static_cast<std::int32_t>(sprite.zVelocity) + gravity);
            else
                sprite.zVelocity = static_cast<std::int16_t>(ActorMaximumFallSpeed);
            sprite.position.z += sprite.zVelocity;
        }

        if (sprite.position.z >= floorLimit)
        {
            sprite.position.z = floorLimit;
            sprite.zVelocity = 0;
            actor.falling = false;
        } else
        {
            actor.falling = true;
        }
    }
}

void Duke3DActorSystem::SetFalling(std::size_t spriteIndex, bool falling) noexcept
{
    Actor *actor = FindActor(spriteIndex);
    if (actor) actor->falling = falling;
}

bool Duke3DActorSystem::IsFalling(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor && actor->falling;
}

void Duke3DActorSystem::UpdateScriptActorVerticalMovement(
    std::size_t spriteIndex, double deltaSeconds, bool falling)
{
    Actor *actor = FindActor(spriteIndex);
    if (!actor || !imports_ || !imports_->sprites ||
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    actor->falling = actor->falling || falling;
    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return;
    if (actor->falling || sprite->zVelocity != 0)
        UpdateVerticalMovement(*actor, *sprite, deltaSeconds);
}

void Duke3DActorSystem::UpdateActor(Actor &actor, double deltaSeconds,
                                    Duke3DPlayerController &player)
{
    BuildSprite *sprite = imports_->sprites->Get(actor.spriteIndex);
    if (!sprite) return;

    const Duke3DActorDefinition *definition = FindDefinition(sprite->texture);
    if (!definition) return;

    actor.attackCooldown = std::max(0.0, actor.attackCooldown - deltaSeconds);
    actor.stateTimer = std::max(0.0, actor.stateTimer - deltaSeconds);
    actor.effectRemaining = std::max(0.0, actor.effectRemaining - deltaSeconds);
    if (actor.effectRemaining <= 0.0)
        actor.effect = Duke3DActorEffect::None;

    if (actor.effect == Duke3DActorEffect::Frozen)
        return;

    if (!definition->scriptControlled)
        UpdateVerticalMovement(actor, *sprite, deltaSeconds);

    // Atomic keeps radius-blast momentum separate from the actor's facing
    // angle. Apply that impulse before AI or CON logic can change direction.
    if (actor.knockbackVelocity > 0 && sprite->sector >= 0 &&
        static_cast<std::size_t>(sprite->sector) < imports_->world->sectors.size())
    {
        const std::int32_t angle = actor.knockbackAngle & 2047;
        const std::int64_t xProduct =
            static_cast<std::int64_t>(actor.knockbackVelocity) *
            imports_->world->sineTable[static_cast<std::size_t>((angle + 512) & 2047)];
        const std::int64_t yProduct =
            static_cast<std::int64_t>(actor.knockbackVelocity) *
            imports_->world->sineTable[static_cast<std::size_t>(angle)];
        const auto arithmeticShift14 = [](std::int64_t value)
        {
            return value >= 0 ? value / 16384
                : -(((-value) + 16383) / 16384);
        };
        const BuildVector2 impulse{
            static_cast<double>(arithmeticShift14(xProduct)),
            static_cast<double>(arithmeticShift14(yProduct))
        };
        if (impulse.x != 0.0 || impulse.y != 0.0)
        {
            const BuildMoveResult moved = imports_->geometry->ClipMove(
                sprite->position, sprite->sector, impulse,
                definition->collisionRadius, MovementClipHeight,
                MovementClipHeight, ActorClipMask,
                static_cast<std::int32_t>(actor.spriteIndex));
            sprite->position = moved.position;
            if (moved.sector >= 0 &&
                static_cast<std::size_t>(moved.sector) < imports_->world->sectors.size())
                sprite->sector = static_cast<std::int16_t>(moved.sector);
        }

        const bool underwater = sprite->sector >= 0 &&
            static_cast<std::size_t>(sprite->sector) < imports_->world->sectors.size() &&
            imports_->world->sectors[static_cast<std::size_t>(sprite->sector)].lotag == 2;
        const std::int32_t friction = underwater ? 10 : 5;
        actor.knockbackVelocity = std::max(0, actor.knockbackVelocity - friction);
    } else if (actor.knockbackVelocity > 0)
        actor.knockbackVelocity = 0;

    if (definition->scriptControlled)
        return;

    if (actor.state == Duke3DActorState::Pain && actor.stateTimer > 0.0)
        return;

    const BuildCamera &camera = imports_->world->camera;
    const BuildVector3 actorEye{
        sprite->position.x,
        sprite->position.y,
        sprite->position.z - 38.0 * 256.0
    };
    BuildVector3 targetPosition = camera.position;
    std::int32_t targetSector = camera.sector;
    const BuildSprite *holoDuke = player.GetHoloDukeSprite();
    if (holoDuke && holoDuke->sector >= 0 &&
        imports_->geometry->CanSee(
            holoDuke->position, holoDuke->sector, actorEye, sprite->sector))
    {
        targetPosition = holoDuke->position;
        targetSector = holoDuke->sector;
    }

    const double dx = targetPosition.x - sprite->position.x;
    const double dy = targetPosition.y - sprite->position.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    const bool canSeePlayer = imports_->geometry->CanSee(
        actorEye, sprite->sector, targetPosition, targetSector);

    if (definition->attackType == Duke3DActorAttackType::Passive)
    {
        actor.state = Duke3DActorState::Dormant;
        return;
    }

    const bool targetDetected = canSeePlayer && distance <= definition->detectionRange;
    if (!targetDetected)
    {
        actor.state = Duke3DActorState::Dormant;
        if (definition->role == Duke3DActorRole::Patrol && definition->patrolRadius > 0.0 &&
            definition->moveSpeed > 0.0)
        {
            const double legX = actor.homePosition.x + definition->patrolRadius;
            const double targetX = actor.patrolOutbound ? legX : actor.homePosition.x;
            const double targetY = actor.homePosition.y;
            const double patrolDx = targetX - sprite->position.x;
            const double patrolDy = targetY - sprite->position.y;
            const double patrolDistance = std::sqrt(patrolDx * patrolDx + patrolDy * patrolDy);
            if (patrolDistance < 48.0)
                actor.patrolOutbound = !actor.patrolOutbound;
            else if (patrolDistance > 1.0)
            {
                const double speed = definition->moveSpeed * 0.35 * deltaSeconds;
                const BuildMoveResult moved = imports_->geometry->ClipMove(
                    sprite->position, sprite->sector,
                    { patrolDx / patrolDistance * speed, patrolDy / patrolDistance * speed },
                    definition->collisionRadius, MovementClipHeight,
                    MovementClipHeight, ActorClipMask);
                sprite->position = moved.position;
                sprite->sector = static_cast<std::int16_t>(moved.sector);
                sprite->angle = static_cast<std::int16_t>(imports_->geometry->GetAngle(
                    static_cast<std::int32_t>(patrolDx), static_cast<std::int32_t>(patrolDy)) & 2047);
            }
        } else if (definition->role == Duke3DActorRole::Guard)
        {
            const double homeDx = actor.homePosition.x - sprite->position.x;
            const double homeDy = actor.homePosition.y - sprite->position.y;
            const double homeDistance = std::sqrt(homeDx * homeDx + homeDy * homeDy);
            if (homeDistance > 64.0 && definition->moveSpeed > 0.0)
            {
                const double speed = definition->moveSpeed * deltaSeconds;
                const BuildMoveResult moved = imports_->geometry->ClipMove(
                    sprite->position, sprite->sector,
                    { homeDx / homeDistance * speed, homeDy / homeDistance * speed },
                    definition->collisionRadius, MovementClipHeight,
                    MovementClipHeight, ActorClipMask);
                sprite->position = moved.position;
                sprite->sector = static_cast<std::int16_t>(moved.sector);
            }
        }
        return;
    }

    if (actor.state == Duke3DActorState::Dormant)
    {
        actor.state = Duke3DActorState::Alert;
        actor.stateTimer = 0.15;
        return;
    }
    if (actor.state == Duke3DActorState::Alert)
    {
        if (actor.stateTimer > 0.0) return;
        actor.state = Duke3DActorState::Chase;
    }

    if (distance <= definition->attackRange)
    {
        actor.state = Duke3DActorState::Attack;
        if (actor.attackCooldown <= 0.0)
        {
            if (definition->attackType == Duke3DActorAttackType::Ranged &&
                definition->projectileSpeed > 0.0)
            {
                LaunchProjectile(actor, *sprite, *definition, targetPosition);
                const bool enragedBoss = definition->role == Duke3DActorRole::Boss &&
                    actor.health <= actor.maximumHealth / 2;
                actor.attackCooldown = definition->attackInterval *
                    (enragedBoss ? 0.65 : 1.0);
            } else if (definition->contactDamage > 0)
            {
                static constexpr double DamageScale[] = { 0.65, 1.0, 1.25, 1.5 };
                const std::int32_t damage = std::max(1, static_cast<std::int32_t>(
                    std::lround(definition->contactDamage * DamageScale[difficulty_])));
                if (holoDuke)
                    player.DestroyHoloDuke();
                else
                {
                    player.Damage(damage, Duke3DDamageType::Melee);
                    if (sounds_) sounds_->Play("player_pain");
                }
                actor.attackCooldown = definition->attackInterval;
            }
        }
        return;
    }

    actor.state = Duke3DActorState::Chase;
    if (definition->moveSpeed <= 0.0 || distance <= 1.0)
        return;

    double speed = definition->moveSpeed;
    if (actor.effect == Duke3DActorEffect::Shrunk)
        speed *= ShrunkMoveScale;

    const double moveX = dx / distance * speed * deltaSeconds;
    const double moveY = dy / distance * speed * deltaSeconds;
    const BuildMoveResult moved = imports_->geometry->ClipMove(
        sprite->position, sprite->sector, { moveX, moveY },
        definition->collisionRadius, MovementClipHeight,
        MovementClipHeight, ActorClipMask);
    sprite->position = moved.position;
    sprite->sector = static_cast<std::int16_t>(moved.sector);
    sprite->angle = static_cast<std::int16_t>(imports_->geometry->GetAngle(
        static_cast<std::int32_t>(dx), static_cast<std::int32_t>(dy)) & 2047);
}

bool Duke3DActorSystem::LaunchScriptProjectile(std::size_t spriteIndex,
                                                       std::int32_t tile,
                                                       std::int32_t damage,
                                                       double speed)
{
    if (!imports_ || !imports_->sprites || tile < 0 || damage <= 0 ||
        !std::isfinite(speed) || speed <= 0.0)
        return false;
    const BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite || sprite->sector < 0) return false;

    constexpr double TwoPi = 6.28318530717958647692;
    const double radians = static_cast<double>(sprite->angle & 2047) *
        TwoPi / 2048.0;
    const BuildVector3 origin{
        sprite->position.x,
        sprite->position.y,
        sprite->position.z - 38.0 * 256.0
    };
    const BuildVector3 direction{ std::cos(radians), std::sin(radians), 0.0 };

    Projectile projectile;
    projectile.position = {
        origin.x + direction.x * 96.0,
        origin.y + direction.y * 96.0,
        origin.z
    };
    projectile.velocity = {
        direction.x * speed,
        direction.y * speed,
        direction.z * speed
    };
    projectile.sector = sprite->sector;
    projectile.ownerSprite = spriteIndex;
    projectile.damage = damage;
    projectile.impactTile = -1;
    projectile.spriteIndex = AcquireProjectileSprite(
        tile, projectile.position, projectile.sector);
    projectiles_.push_back(projectile);
    return true;
}

bool Duke3DActorSystem::HasProjectileWithinRadius(
    const BuildVector3 &position, double radius) const noexcept
{
    if (radius <= 0.0) return false;
    const double radiusSquared = radius * radius;
    return std::any_of(projectiles_.begin(), projectiles_.end(),
        [&position, radiusSquared](const Projectile &projectile)
        {
            if (!projectile.active) return false;
            const double x = projectile.position.x - position.x;
            const double y = projectile.position.y - position.y;
            const double z = projectile.position.z - position.z;
            return x * x + y * y + z * z <= radiusSquared;
        });
}

void Duke3DActorSystem::LaunchProjectile(const Actor &actor,
                                            const BuildSprite &sprite,
                                            const Duke3DActorDefinition &definition,
                                            const BuildVector3 &targetPosition)
{
    const BuildVector3 origin{
        sprite.position.x,
        sprite.position.y,
        sprite.position.z - 38.0 * 256.0
    };
    const double dx = targetPosition.x - origin.x;
    const double dy = targetPosition.y - origin.y;
    const double dz = targetPosition.z - origin.z;
    const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (length <= 1.0) return;

    const BuildVector3 direction{ dx / length, dy / length, dz / length };
    Projectile projectile;
    const double spawnDistance = std::max(96.0, definition.collisionRadius + 32.0);
    projectile.position = {
        origin.x + direction.x * spawnDistance,
        origin.y + direction.y * spawnDistance,
        origin.z + direction.z * spawnDistance
    };
    projectile.velocity = {
        direction.x * definition.projectileSpeed,
        direction.y * definition.projectileSpeed,
        direction.z * definition.projectileSpeed
    };
    projectile.sector = sprite.sector;
    projectile.ownerSprite = actor.spriteIndex;
    const bool enragedBoss = definition.role == Duke3DActorRole::Boss &&
        actor.health <= actor.maximumHealth / 2;
    static constexpr double DamageScale[] = { 0.65, 1.0, 1.25, 1.5 };
    const std::int32_t baseDamage = static_cast<std::int32_t>(
        std::ceil(definition.projectileDamage * DamageScale[difficulty_]));
    projectile.damage = enragedBoss
        ? static_cast<std::int32_t>(std::ceil(baseDamage * 1.5))
        : baseDamage;
    projectile.impactTile = definition.impactTile;
    if (sounds_)
        sounds_->PlayAt("enemy_fire", sprite.position, sprite.sector, {},
            static_cast<std::int32_t>(actor.spriteIndex));
    if (definition.projectileTile >= 0)
        projectile.spriteIndex = AcquireProjectileSprite(definition.projectileTile,
            projectile.position, projectile.sector);
    projectiles_.push_back(projectile);
}

void Duke3DActorSystem::UpdateProjectiles(double deltaSeconds,
                                          Duke3DPlayerController &player)
{
    for (Projectile &projectile : projectiles_)
    {
        if (!projectile.active) continue;
        const BuildSprite *holoDuke = player.GetHoloDukeSprite();
        const BuildVector3 playerPosition = holoDuke
            ? holoDuke->position : imports_->world->camera.position;
        projectile.age += deltaSeconds;
        if (projectile.age > 8.0)
        {
            projectile.active = false;
            HideProjectileSprite(projectile.spriteIndex);
            continue;
        }

        const BuildVector3 movement{
            projectile.velocity.x * deltaSeconds,
            projectile.velocity.y * deltaSeconds,
            projectile.velocity.z * deltaSeconds
        };
        const double distance = std::sqrt(movement.x * movement.x +
            movement.y * movement.y + movement.z * movement.z);
        if (distance <= 0.001) continue;
        const BuildVector3 direction{
            movement.x / distance, movement.y / distance, movement.z / distance
        };

        const double segmentLengthSquared = movement.x * movement.x +
            movement.y * movement.y + movement.z * movement.z;
        const double relativeX = projectile.position.x - playerPosition.x;
        const double relativeY = projectile.position.y - playerPosition.y;
        const double relativeZ = projectile.position.z - playerPosition.z;
        const double playerRadiusSquared =
            PlayerProjectileRadius * PlayerProjectileRadius;
        const double startDistanceSquared = relativeX * relativeX +
            relativeY * relativeY + relativeZ * relativeZ;
        double playerImpactT = 0.0;
        bool hitPlayer = startDistanceSquared <= playerRadiusSquared;

        // Find where the full movement segment first enters the player's hit sphere.
        if (!hitPlayer)
        {
            const double linearTerm = 2.0 * (relativeX * movement.x +
                relativeY * movement.y + relativeZ * movement.z);
            const double constantTerm = startDistanceSquared - playerRadiusSquared;
            const double discriminant = linearTerm * linearTerm -
                4.0 * segmentLengthSquared * constantTerm;
            if (discriminant >= 0.0)
            {
                const double entryT = (-linearTerm - std::sqrt(discriminant)) /
                    (2.0 * segmentLengthSquared);
                if (entryT >= 0.0 && entryT <= 1.0)
                {
                    playerImpactT = entryT;
                    hitPlayer = true;
                }
            }
        }

        const BuildRayHit hit = imports_->geometry->HitScan(
            projectile.position, projectile.sector, direction, distance, true, ActorClipMask);
        const double playerImpactDistance = distance * playerImpactT;
        // A wall or blocking sprite must stop a shot before it can reach the player.
        const bool playerHitFirst = hitPlayer &&
            (!hit.hit || playerImpactDistance < hit.distance);
        bool impacted = false;
        BuildVector3 impactPosition = projectile.position;
        std::int32_t impactSector = projectile.sector;
        if (playerHitFirst)
        {
            if (holoDuke)
                player.DestroyHoloDuke();
            else
            {
                player.Damage(projectile.damage, Duke3DDamageType::Projectile);
                if (sounds_) sounds_->Play("player_pain");
            }
            impactPosition = {
                projectile.position.x + movement.x * playerImpactT,
                projectile.position.y + movement.y * playerImpactT,
                projectile.position.z + movement.z * playerImpactT
            };
            impacted = true;
        } else if (hit.hit)
        {
            impactPosition = hit.position;
            impactSector = hit.sector;
            if (hit.type == BuildRayHit::Type::Sprite && hit.sprite >= 0 &&
                static_cast<std::size_t>(hit.sprite) != projectile.ownerSprite)
            {
                const std::size_t hitSprite = static_cast<std::size_t>(hit.sprite);
                if (!ApplyDamage(hitSprite, projectile.damage) && worldObjects_)
                    worldObjects_->ApplyDamage(hitSprite, projectile.damage);
            }
            impacted = true;
        }

        if (impacted)
        {
            projectile.active = false;
            if (sounds_)
                sounds_->PlayAt("enemy_impact", impactPosition, impactSector, {},
                    static_cast<std::int32_t>(projectile.ownerSprite));
            if (projectile.spriteIndex >= 0 && projectile.impactTile >= 0)
            {
                BuildSprite *visual = imports_->sprites->Get(
                    static_cast<std::size_t>(projectile.spriteIndex));
                if (visual)
                {
                    visual->position = impactPosition;
                    visual->sector = static_cast<std::int16_t>(impactSector);
                    visual->texture = static_cast<std::int16_t>(projectile.impactTile);
                    visual->status = ImpactSpriteStatus;
                    impacts_.push_back({ projectile.spriteIndex, 0.18 });
                }
            } else
            {
                HideProjectileSprite(projectile.spriteIndex);
            }
            continue;
        }

        projectile.position.x += movement.x;
        projectile.position.y += movement.y;
        projectile.position.z += movement.z;
        const std::int32_t nextSector = imports_->geometry->FindSector(
            { projectile.position.x, projectile.position.y }, projectile.sector);
        if (nextSector < 0)
        {
            projectile.active = false;
            HideProjectileSprite(projectile.spriteIndex);
            continue;
        }
        projectile.sector = nextSector;
        if (projectile.spriteIndex >= 0)
        {
            BuildSprite *visual = imports_->sprites->Get(
                static_cast<std::size_t>(projectile.spriteIndex));
            if (visual)
            {
                visual->position = projectile.position;
                visual->sector = static_cast<std::int16_t>(projectile.sector);
            }
        }
    }

    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return !projectile.active; }), projectiles_.end());

    for (ImpactEffect &impact : impacts_)
    {
        impact.remaining -= deltaSeconds;
        if (impact.remaining <= 0.0)
        {
            HideProjectileSprite(impact.spriteIndex);
            impact.spriteIndex = -1;
        }
    }
    impacts_.erase(std::remove_if(impacts_.begin(), impacts_.end(),
        [](const ImpactEffect &impact) { return impact.spriteIndex < 0; }), impacts_.end());
}

std::int32_t Duke3DActorSystem::AcquireProjectileSprite(
    std::int32_t tile, const BuildVector3 &position, std::int32_t sector)
{
    if (!imports_ || !imports_->world || !imports_->sprites || tile < 0 ||
        sector < 0 || static_cast<std::size_t>(sector) >= imports_->world->sectors.size())
        return -1;

    BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        BuildSprite &sprite = world.sprites[index];
        if (sprite.status != ProjectileSpriteStatus || sprite.texture >= 0 ||
            (sprite.flags & HiddenSpriteFlag) == 0)
            continue;
        sprite.position = position;
        sprite.sector = static_cast<std::int16_t>(sector);
        sprite.texture = static_cast<std::int16_t>(tile);
        sprite.flags = 0;
        sprite.extra = TransientSpriteExtra;
        sprite.xRepeat = 8;
        sprite.yRepeat = 8;
        return static_cast<std::int32_t>(index);
    }

    if (world.sprites.size() >= BuildMaxSprites) return -1;
    BuildSprite sprite;
    sprite.position = position;
    sprite.sector = static_cast<std::int16_t>(sector);
    sprite.status = ProjectileSpriteStatus;
    sprite.texture = static_cast<std::int16_t>(tile);
    sprite.extra = TransientSpriteExtra;
    sprite.xRepeat = 8;
    sprite.yRepeat = 8;
    return imports_->sprites->Create(sprite);
}

void Duke3DActorSystem::HideProjectileSprite(std::int32_t spriteIndex) noexcept
{
    if (spriteIndex < 0 || !imports_ || !imports_->sprites) return;
    BuildSprite *sprite = imports_->sprites->Get(static_cast<std::size_t>(spriteIndex));
    if (!sprite) return;
    sprite->texture = -1;
    sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
    sprite->extra = TransientSpriteExtra;
    if (sprite->status != ImpactSpriteStatus) sprite->status = ProjectileSpriteStatus;
}

void Duke3DActorSystem::RemoveActorFromWorld(Actor &actor) noexcept
{
    if (!imports_ || !imports_->sprites) return;
    BuildSprite *sprite = imports_->sprites->Get(actor.spriteIndex);
    if (!sprite) return;

    // Keep this sprite slot in place so other systems can keep their indexes.
    sprite->texture = -1;
    sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
}
