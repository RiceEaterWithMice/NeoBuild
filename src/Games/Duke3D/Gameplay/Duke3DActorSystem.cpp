/**
 * @file Duke3DActorSystem.cpp
 * @brief Updates actors that move and interact in the Duke3D world.
 */
#include "Duke3DActorSystem.h"

#include "Duke3DDataFile.h"
#include "Duke3DSpawnRules.h"
#include "Duke3DPlayerController.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>
#include <Audio/BuildAudio.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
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

/**
 * @brief Handles parse attack type for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param type Damage or event type to apply.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseAttackType(const std::string &name, Duke3DActorAttackType &type)
{
    if (name == "melee") type = Duke3DActorAttackType::Melee;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "ranged") type = Duke3DActorAttackType::Ranged;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "passive") type = Duke3DActorAttackType::Passive;
    else return false;
    return true;
}

/**
 * @brief Handles parse actor role for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param role The role value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseActorRole(const std::string &name, Duke3DActorRole &role)
{
    if (name == "chaser") role = Duke3DActorRole::Chaser;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "guard") role = Duke3DActorRole::Guard;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
    else if (name == "patrol") role = Duke3DActorRole::Patrol;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param name The name value used by this operation.
     * @return The if value.
     */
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
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    actors_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    projectiles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    impacts_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    definitions_.clear();
    killCount_ = 0;
    difficulty_ = 1;

    // These are the standard actor tile numbers, with simple rules so maps
    // can be played without first writing a separate actor list.
    const auto addActors = [this](const int *tiles, std::size_t count,
        std::int32_t health, double speed, std::int32_t contactDamage,
        double attackRange, double radius, Duke3DActorAttackType attackType,
        double projectileSpeed, std::int32_t projectileDamage,
        Duke3DActorRole role = Duke3DActorRole::Chaser)
    {
        for (std::size_t index = 0; index < count; ++index)
        {
            Duke3DActorDefinition definition;
            definition.tile = tiles[index];
            definition.health = health;
            definition.moveSpeed = speed;
            definition.contactDamage = contactDamage;
            definition.attackRange = attackRange;
            definition.collisionRadius = radius;
            definition.attackType = attackType;
            definition.projectileSpeed = projectileSpeed;
            definition.projectileDamage = projectileDamage;
            definition.role = role;
            definition.attackInterval = 1.0;
            definition.detectionRange = 4096.0;
            /**
             * @brief Handles register definition for this part of Duke3D.
             * @param definition The definition value used by this operation.
             * @return The register definition value.
             */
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

    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param sharkTiles The shark tiles value used by this operation.
     * @param Melee The melee value used by this operation.
     * @return The add actors value.
     */
    addActors(sharkTiles, std::size(sharkTiles), 60, 90.0, 10, 112.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 10);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param lizardTiles The lizard tiles value used by this operation.
     * @param Melee The melee value used by this operation.
     * @return The add actors value.
     */
    addActors(lizardTiles, std::size(lizardTiles), 35, 70.0, 8, 96.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 8);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param octabrainTiles The octabrain tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @return The add actors value.
     */
    addActors(octabrainTiles, std::size(octabrainTiles), 100, 45.0, 10, 760.0, 112.0,
              Duke3DActorAttackType::Ranged, 620.0, 10);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param droneTiles The drone tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @return The add actors value.
     */
    addActors(droneTiles, std::size(droneTiles), 40, 115.0, 8, 640.0, 64.0,
              Duke3DActorAttackType::Ranged, 780.0, 8);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param commanderTiles The commander tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @return The add actors value.
     */
    addActors(commanderTiles, std::size(commanderTiles), 120, 55.0, 12, 900.0, 112.0,
              Duke3DActorAttackType::Ranged, 560.0, 12);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param reconTiles The recon tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Guard The guard value used by this operation.
     * @return The add actors value.
     */
    addActors(reconTiles, std::size(reconTiles), 100, 65.0, 10, 1024.0, 128.0,
              Duke3DActorAttackType::Ranged, 720.0, 12, Duke3DActorRole::Guard);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param tankTiles The tank tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Boss The boss value used by this operation.
     * @return The add actors value.
     */
    addActors(tankTiles, std::size(tankTiles), 250, 28.0, 18, 1200.0, 192.0,
              Duke3DActorAttackType::Ranged, 520.0, 22, Duke3DActorRole::Boss);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param pigcopTiles The pigcop tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @return The add actors value.
     */
    addActors(pigcopTiles, std::size(pigcopTiles), 80, 60.0, 10, 760.0, 112.0,
              Duke3DActorAttackType::Ranged, 640.0, 10);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param lizmanTiles The lizman tiles value used by this operation.
     * @param Melee The melee value used by this operation.
     * @return The add actors value.
     */
    addActors(lizmanTiles, std::size(lizmanTiles), 90, 85.0, 12, 112.0, 112.0,
              Duke3DActorAttackType::Melee, 0.0, 12);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param bossOneTiles The boss one tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Boss The boss value used by this operation.
     * @return The add actors value.
     */
    addActors(bossOneTiles, std::size(bossOneTiles), 350, 40.0, 25, 820.0, 160.0,
              Duke3DActorAttackType::Ranged, 500.0, 20, Duke3DActorRole::Boss);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param bossTwoTiles The boss two tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Boss The boss value used by this operation.
     * @return The add actors value.
     */
    addActors(bossTwoTiles, std::size(bossTwoTiles), 450, 45.0, 25, 900.0, 160.0,
              Duke3DActorAttackType::Ranged, 520.0, 22, Duke3DActorRole::Boss);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param bossThreeTiles The boss three tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Boss The boss value used by this operation.
     * @return The add actors value.
     */
    addActors(bossThreeTiles, std::size(bossThreeTiles), 550, 48.0, 30, 960.0, 176.0,
              Duke3DActorAttackType::Ranged, 540.0, 24, Duke3DActorRole::Boss);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param beastTiles The beast tiles value used by this operation.
     * @param Melee The melee value used by this operation.
     * @return The add actors value.
     */
    addActors(beastTiles, std::size(beastTiles), 75, 105.0, 14, 112.0, 96.0,
              Duke3DActorAttackType::Melee, 0.0, 14);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param bossFourTiles The boss four tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Boss The boss value used by this operation.
     * @return The add actors value.
     */
    addActors(bossFourTiles, std::size(bossFourTiles), 650, 52.0, 32, 1024.0, 176.0,
              Duke3DActorAttackType::Ranged, 580.0, 28, Duke3DActorRole::Boss);
    /**
     * @brief Handles add actors for this part of Duke3D.
     * @param rotateGunTiles The rotate gun tiles value used by this operation.
     * @param Ranged The ranged value used by this operation.
     * @param Guard The guard value used by this operation.
     * @return The add actors value.
     */
    addActors(rotateGunTiles, std::size(rotateGunTiles), 120, 0.0, 0, 1100.0, 96.0,
              Duke3DActorAttackType::Ranged, 650.0, 12, Duke3DActorRole::Guard);

    std::string definitionText;
    if (Duke3DReadTextFile(imports, "DUKE3D.ACTORS", definitionText))
    {
        /**
         * @brief Handles input for this part of Duke3D.
         * @param definitionText The definition text value used by this operation.
         * @return The input value.
         */
        std::istringstream input(definitionText);
        std::string line;
        std::size_t lineNumber = 0;

        while (std::getline(input, line))
        {
            ++lineNumber;
            const std::size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);

            /**
             * @brief Handles row for this part of Duke3D.
             * @param line The line value used by this operation.
             * @return The row value.
             */
            std::istringstream row(line);
            Duke3DActorDefinition definition;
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

    /**
     * @brief Handles build actors from map for this part of Duke3D.
     * @return The build actors from map value.
     */
    BuildActorsFromMap();
    /**
     * @brief Sets the difficulty to the value supplied by the caller.
     * @param difficulty_ The difficulty_ value used by this operation.
     * @return The set difficulty value.
     */
    SetDifficulty(difficulty_);
    return true;
}

void Duke3DActorSystem::Shutdown() noexcept
{
    imports_ = nullptr;
    sounds_ = nullptr;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    definitions_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    actors_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    projectiles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    impacts_.clear();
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
            /**
             * @brief Handles get for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The get value.
             */
            ? imports_->sprites->Get(actor.spriteIndex) : nullptr;
        const Duke3DActorDefinition *definition = sprite
            /**
             * @brief Finds definition using the supplied value.
             * @param texture The texture value used by this operation.
             * @return The find definition value.
             */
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
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param detectionRange The detection range value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(definition.detectionRange) ||
        definition.detectionRange < definition.attackRange ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param attackInterval The attack interval value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(definition.attackInterval) || definition.attackInterval <= 0.0 ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param painDuration The pain duration value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(definition.painDuration) || definition.painDuration < 0.0 ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param patrolRadius The patrol radius value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(definition.patrolRadius) || definition.patrolRadius < 0.0 ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param projectileSpeed The projectile speed value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(definition.projectileSpeed) || definition.projectileSpeed < 0.0 ||
        definition.projectileDamage < 0 || definition.projectileTile < -1 ||
        definition.impactTile < -1 ||
        definition.projectileTile > INT16_MAX || definition.impactTile > INT16_MAX)
        return false;

    definitions_[definition.tile] = definition;
    return true;
}

std::size_t Duke3DActorSystem::BuildActorsFromMap()
{
    if (!imports_ || !imports_->world) return 0;

    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    actors_.clear();
    BuildWorld &world = *imports_->world;
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        BuildSprite &sprite = world.sprites[index];
        const Duke3DActorDefinition *definition = FindDefinition(sprite.texture);
        if (!definition || sprite.sector < 0 ||
            (sprite.flags & HiddenSpriteFlag) != 0)
            continue;
        if (Duke3DSpawnRules::IsAboveSkill(sprite, spawnSkill_))
        {
            Duke3DSpawnRules::Remove(sprite);
            continue;
        }

        // Mark configured actors as hittable by the engine's ray tests.
        sprite.flags = static_cast<std::uint16_t>(sprite.flags | 1u);
        if (sprite.xRepeat == 0) sprite.xRepeat = 16;
        if (sprite.yRepeat == 0) sprite.yRepeat = 32;
        if (sprite.clipDistance == 0) sprite.clipDistance = 32;

        Actor actor;
        actor.spriteIndex = index;
        actor.health = definition->health;
        actor.maximumHealth = definition->health;
        actor.homePosition = sprite.position;
        actor.patrolOutbound = true;
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @param actor Actor to create or update.
         * @return The push_back value.
         */
        actors_.push_back(actor);
    }

    return actors_.size();
}

bool Duke3DActorSystem::ApplyDamage(std::size_t spriteIndex,
                                    std::int32_t amount) noexcept
{
    if (amount <= 0) return false;

    Actor *actor = FindActor(spriteIndex);
    if (!actor || !actor->alive) return false;

    const BuildSprite *sprite = imports_ && imports_->sprites
        /**
         * @brief Handles get for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The get value.
         */
        ? imports_->sprites->Get(spriteIndex) : nullptr;
    const Duke3DActorDefinition *definition = sprite
        /**
         * @brief Finds definition using the supplied value.
         * @param texture The texture value used by this operation.
         * @return The find definition value.
         */
        ? FindDefinition(sprite->texture) : nullptr;
    const BuildVector3 soundPosition = sprite ? sprite->position : BuildVector3{};
    const std::int32_t soundSector = sprite ? sprite->sector : -1;
    double scaledAmount = static_cast<double>(amount);
    if (actor->effect == Duke3DActorEffect::Expanded)
        scaledAmount *= ExpandedDamageScale;

    const std::int32_t finalDamage = static_cast<std::int32_t>(std::min<double>(
        static_cast<double>(INT32_MAX), std::ceil(scaledAmount)));
    actor->health = std::max(0, actor->health - finalDamage);
    if (actor->health == 0)
    {
        actor->alive = false;
        actor->state = Duke3DActorState::Dead;
        actor->stateTimer = 0.0;
        actor->effect = Duke3DActorEffect::None;
        actor->effectRemaining = 0.0;
        RemoveActorFromWorld(*actor);
        ++killCount_;
        if (sounds_ && sprite)
            /**
             * @brief Handles play at for this part of Duke3D.
             * @param soundPosition The sound position value used by this operation.
             * @param soundSector The sound sector value used by this operation.
             * @return The play at value.
             */
            sounds_->PlayAt("enemy_death", soundPosition, soundSector, {}, static_cast<std::int32_t>(spriteIndex));
    } else
    {
        actor->state = Duke3DActorState::Pain;
        actor->stateTimer = definition ? definition->painDuration : 0.2;
        if (sounds_ && sprite)
            /**
             * @brief Handles play at for this part of Duke3D.
             * @param soundPosition The sound position value used by this operation.
             * @param soundSector The sound sector value used by this operation.
             * @return The play at value.
             */
            sounds_->PlayAt("enemy_pain", soundPosition, soundSector, {}, static_cast<std::int32_t>(spriteIndex));
    }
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

void Duke3DActorSystem::ApplyRadiusDamage(const BuildVector3 &position,
                                          std::int32_t sector,
                                          double radius,
                                          std::int32_t damage) noexcept
{
    if (!imports_ || !imports_->world || radius <= 0.0 || damage <= 0)
        return;

    const double radiusSquared = radius * radius;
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
        const double distanceSquared = dx * dx + dy * dy + dz * dz;
        if (distanceSquared > radiusSquared) continue;

        if (sector >= 0 && !imports_->geometry->CanSee(
                position, sector, target, sprite->sector))
            continue;

        const double distance = std::sqrt(distanceSquared);
        const double scale = std::max(0.0, 1.0 - distance / radius);
        const std::int32_t scaledDamage = std::max(1, static_cast<std::int32_t>(
            std::lround(static_cast<double>(damage) * scale)));
        /**
         * @brief Applies damage to the current object or world.
         * @param spriteIndex The sprite index value used by this operation.
         * @param scaledDamage The scaled damage value used by this operation.
         * @return The apply damage value.
         */
        ApplyDamage(actor.spriteIndex, scaledDamage);
    }
}

void Duke3DActorSystem::FixedUpdate(double deltaSeconds,
                                    Duke3DPlayerController &player)
{
    if (!imports_ || !imports_->world || !imports_->geometry || deltaSeconds <= 0.0)
        return;

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    for (Actor &actor : actors_)
        if (actor.alive) UpdateActor(actor, step, player);
    /**
     * @brief Updates projectiles using the elapsed time.
     * @param step The step value used by this operation.
     * @param player Player state used by this system.
     * @return The update projectiles value.
     */
    UpdateProjectiles(step, player);
}

bool Duke3DActorSystem::IsActor(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor && actor->alive;
}

std::int32_t Duke3DActorSystem::GetHealth(std::size_t spriteIndex) const noexcept
{
    const Actor *actor = FindActor(spriteIndex);
    return actor ? actor->health : 0;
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
        [](const Actor &actor) { return actor.alive; }));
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
    for (const Projectile &projectile : projectiles_)
        /**
         * @brief Handles hide projectile sprite for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The hide projectile sprite value.
         */
        HideProjectileSprite(projectile.spriteIndex);
    for (const ImpactEffect &impact : impacts_)
        /**
         * @brief Handles hide projectile sprite for this part of Duke3D.
         * @param spriteIndex The sprite index value used by this operation.
         * @return The hide projectile sprite value.
         */
        HideProjectileSprite(impact.spriteIndex);
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    projectiles_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    impacts_.clear();
}

std::vector<Duke3DActorSaveState> Duke3DActorSystem::CaptureSaveState() const
{
    std::vector<Duke3DActorSaveState> state;
    /**
     * @brief Handles reserve for this part of Duke3D.
     * @return The reserve value.
     */
    state.reserve(actors_.size());
    for (const Actor &actor : actors_)
    {
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @return The push_back value.
         */
        state.push_back({ actor.spriteIndex, actor.health, actor.attackCooldown,
            actor.stateTimer, actor.effectRemaining, actor.state, actor.effect,
            actor.alive });
    }
    return state;
}

bool Duke3DActorSystem::RestoreSaveState(
    const std::vector<Duke3DActorSaveState> &state) noexcept
{
    if (state.size() != actors_.size()) return false;
    for (std::size_t index = 0; index < state.size(); ++index)
    {
        const Duke3DActorSaveState &saved = state[index];
        if (saved.spriteIndex != actors_[index].spriteIndex || saved.health < 0 ||
            (saved.alive && saved.health == 0) || (!saved.alive && saved.health != 0) ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param attackCooldown The attack cooldown value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(saved.attackCooldown) || saved.attackCooldown < 0.0 ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param stateTimer The state timer value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(saved.stateTimer) || saved.stateTimer < 0.0 ||
            /**
             * @brief Handles isfinite for this part of Duke3D.
             * @param effectRemaining The effect remaining value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(saved.effectRemaining) || saved.effectRemaining < 0.0 ||
            static_cast<std::uint8_t>(saved.state) > static_cast<std::uint8_t>(Duke3DActorState::Dead) ||
            static_cast<std::uint8_t>(saved.effect) > static_cast<std::uint8_t>(Duke3DActorEffect::Expanded) ||
            (saved.alive && saved.state == Duke3DActorState::Dead) ||
            (!saved.alive && saved.state != Duke3DActorState::Dead) ||
            (saved.effect == Duke3DActorEffect::None && saved.effectRemaining != 0.0) ||
            (saved.effect != Duke3DActorEffect::None && saved.effectRemaining <= 0.0))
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
        actor.state = state[index].state;
        actor.effect = state[index].effect;
        actor.alive = state[index].alive;
        if (!actor.alive) ++killCount_;
    }
    return true;
}

/**
 * @brief Finds definition using the supplied value.
 * @param tile ART tile index to draw or inspect.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const Duke3DActorDefinition *Duke3DActorSystem::FindDefinition(
    std::int32_t tile) const noexcept
{
    const auto found = definitions_.find(tile);
    return found == definitions_.end() ? nullptr : &found->second;
}

/**
 * @brief Finds actor using the supplied value.
 * @param spriteIndex The sprite index value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
Duke3DActorSystem::Actor *Duke3DActorSystem::FindActor(std::size_t spriteIndex) noexcept
{
    const auto found = std::find_if(actors_.begin(), actors_.end(),
        [spriteIndex](const Actor &actor) { return actor.spriteIndex == spriteIndex; });
    return found == actors_.end() ? nullptr : &*found;
}

/**
 * @brief Finds actor using the supplied value.
 * @param spriteIndex The sprite index value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const Duke3DActorSystem::Actor *Duke3DActorSystem::FindActor(
    std::size_t spriteIndex) const noexcept
{
    const auto found = std::find_if(actors_.begin(), actors_.end(),
        [spriteIndex](const Actor &actor) { return actor.spriteIndex == spriteIndex; });
    return found == actors_.end() ? nullptr : &*found;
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

    if (actor.state == Duke3DActorState::Pain && actor.stateTimer > 0.0)
        return;

    const BuildCamera &camera = imports_->world->camera;
    const double dx = camera.position.x - sprite->position.x;
    const double dy = camera.position.y - sprite->position.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    const BuildVector3 actorEye{
        sprite->position.x,
        sprite->position.y,
        sprite->position.z - 38.0 * 256.0
    };
    const bool canSeePlayer = imports_->geometry->CanSee(
        actorEye, sprite->sector, camera.position, camera.sector);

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
            /**
             * @brief Handles if for this part of Duke3D.
             * @return The if value.
             */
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
        /**
         * @brief Handles if for this part of Duke3D.
         * @param role The role value used by this operation.
         * @return The if value.
         */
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
                /**
                 * @brief Handles launch projectile for this part of Duke3D.
                 * @param actor Actor to create or update.
                 * @param sprite Sprite being moved or checked.
                 * @param definition The definition value used by this operation.
                 * @param camera Camera state to read or update.
                 * @return The launch projectile value.
                 */
                LaunchProjectile(actor, *sprite, *definition, camera);
                const bool enragedBoss = definition->role == Duke3DActorRole::Boss &&
                    actor.health * 2 <= definition->health;
                actor.attackCooldown = definition->attackInterval *
                    (enragedBoss ? 0.65 : 1.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @return The if value.
             */
            } else if (definition->contactDamage > 0)
            {
                static constexpr double DamageScale[] = { 0.65, 1.0, 1.25, 1.5 };
                const std::int32_t damage = std::max(1, static_cast<std::int32_t>(
                    std::lround(definition->contactDamage * DamageScale[difficulty_])));
                /**
                 * @brief Handles damage for this part of Duke3D.
                 * @param damage The damage value used by this operation.
                 * @param Melee The melee value used by this operation.
                 * @return The damage value.
                 */
                player.Damage(damage, Duke3DDamageType::Melee);
                if (sounds_) sounds_->Play("player_pain");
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

void Duke3DActorSystem::LaunchProjectile(const Actor &actor,
                                            const BuildSprite &sprite,
                                            const Duke3DActorDefinition &definition,
                                            const BuildCamera &camera)
{
    const BuildVector3 origin{
        sprite.position.x,
        sprite.position.y,
        sprite.position.z - 38.0 * 256.0
    };
    const double dx = camera.position.x - origin.x;
    const double dy = camera.position.y - origin.y;
    const double dz = camera.position.z - origin.z;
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
        actor.health * 2 <= definition.health;
    static constexpr double DamageScale[] = { 0.65, 1.0, 1.25, 1.5 };
    const std::int32_t baseDamage = static_cast<std::int32_t>(
        std::ceil(definition.projectileDamage * DamageScale[difficulty_]));
    projectile.damage = enragedBoss
        ? static_cast<std::int32_t>(std::ceil(baseDamage * 1.5))
        : baseDamage;
    projectile.impactTile = definition.impactTile;
    if (sounds_)
        /**
         * @brief Handles play at for this part of Duke3D.
         * @param position Destination position in world coordinates.
         * @param sector Index of the map sector for this position.
         * @return The play at value.
         */
        sounds_->PlayAt("enemy_fire", sprite.position, sprite.sector, {},
            static_cast<std::int32_t>(actor.spriteIndex));
    if (definition.projectileTile >= 0)
        projectile.spriteIndex = AcquireProjectileSprite(definition.projectileTile,
            projectile.position, projectile.sector);
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param projectile The projectile value used by this operation.
     * @return The push_back value.
     */
    projectiles_.push_back(projectile);
}

void Duke3DActorSystem::UpdateProjectiles(double deltaSeconds,
                                          Duke3DPlayerController &player)
{
    const BuildVector3 playerPosition = imports_->world->camera.position;
    for (Projectile &projectile : projectiles_)
    {
        if (!projectile.active) continue;
        projectile.age += deltaSeconds;
        if (projectile.age > 8.0)
        {
            projectile.active = false;
            /**
             * @brief Handles hide projectile sprite for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The hide projectile sprite value.
             */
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
        const double toPlayerX = playerPosition.x - projectile.position.x;
        const double toPlayerY = playerPosition.y - projectile.position.y;
        const double toPlayerZ = playerPosition.z - projectile.position.z;
        const double segmentT = std::clamp((toPlayerX * movement.x +
            toPlayerY * movement.y + toPlayerZ * movement.z) /
            segmentLengthSquared, 0.0, 1.0);
        const double nearestX = projectile.position.x + movement.x * segmentT;
        const double nearestY = projectile.position.y + movement.y * segmentT;
        const double nearestZ = projectile.position.z + movement.z * segmentT;
        const double playerDX = nearestX - playerPosition.x;
        const double playerDY = nearestY - playerPosition.y;
        const double playerDZ = nearestZ - playerPosition.z;
        const bool hitPlayer = playerDX * playerDX + playerDY * playerDY +
            playerDZ * playerDZ <= PlayerProjectileRadius * PlayerProjectileRadius;

        const BuildRayHit hit = imports_->geometry->HitScan(
            projectile.position, projectile.sector, direction, distance, true, ActorClipMask);
        bool impacted = false;
        BuildVector3 impactPosition = projectile.position;
        std::int32_t impactSector = projectile.sector;
        if (hitPlayer)
        {
            /**
             * @brief Handles damage for this part of Duke3D.
             * @param damage The damage value used by this operation.
             * @param Projectile The projectile value used by this operation.
             * @return The damage value.
             */
            player.Damage(projectile.damage, Duke3DDamageType::Projectile);
            if (sounds_) sounds_->Play("player_pain");
            impactPosition = { nearestX, nearestY, nearestZ };
            impacted = true;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param hit The hit value used by this operation.
         * @return The if value.
         */
        } else if (hit.hit)
        {
            impactPosition = hit.position;
            impactSector = hit.sector;
            if (hit.type == BuildRayHit::Type::Sprite && hit.sprite >= 0 &&
                static_cast<std::size_t>(hit.sprite) != projectile.ownerSprite)
                /**
                 * @brief Applies damage to the current object or world.
                 * @param damage The damage value used by this operation.
                 * @return The apply damage value.
                 */
                ApplyDamage(static_cast<std::size_t>(hit.sprite), projectile.damage);
            impacted = true;
        }

        if (impacted)
        {
            projectile.active = false;
            if (sounds_)
                /**
                 * @brief Handles play at for this part of Duke3D.
                 * @param impactPosition The impact position value used by this operation.
                 * @param impactSector The impact sector value used by this operation.
                 * @return The play at value.
                 */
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
                    /**
                     * @brief Handles push_back for this part of Duke3D.
                     * @return The push_back value.
                     */
                    impacts_.push_back({ projectile.spriteIndex, 0.18 });
                }
            } else
            {
                /**
                 * @brief Handles hide projectile sprite for this part of Duke3D.
                 * @param spriteIndex The sprite index value used by this operation.
                 * @return The hide projectile sprite value.
                 */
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
            /**
             * @brief Handles hide projectile sprite for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The hide projectile sprite value.
             */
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

    /**
     * @brief Handles erase for this part of Duke3D.
     * @return The erase value.
     */
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile &projectile) { return !projectile.active; }), projectiles_.end());

    for (ImpactEffect &impact : impacts_)
    {
        impact.remaining -= deltaSeconds;
        if (impact.remaining <= 0.0)
        {
            /**
             * @brief Handles hide projectile sprite for this part of Duke3D.
             * @param spriteIndex The sprite index value used by this operation.
             * @return The hide projectile sprite value.
             */
            HideProjectileSprite(impact.spriteIndex);
            impact.spriteIndex = -1;
        }
    }
    /**
     * @brief Handles erase for this part of Duke3D.
     * @return The erase value.
     */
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
