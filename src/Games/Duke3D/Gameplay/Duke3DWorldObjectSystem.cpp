#include "Duke3DWorldObjectSystem.h"

#include "Duke3DDataFile.h"
#include "Duke3DPlayerController.h"
#include "Duke3DActorSystem.h"
#include "Duke3DWorldSimulation.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <climits>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
constexpr std::uint16_t HiddenSpriteFlag = 0x8000u;

bool ParseKeycard(const std::string &name, Duke3DKeycard &key)
{
    if (name == "red") key = Duke3DKeycard::Red;
    else if (name == "blue") key = Duke3DKeycard::Blue;
    else if (name == "yellow") key = Duke3DKeycard::Yellow;
    else return false;
    return true;
}
}

bool Duke3DWorldObjectSystem::Initialize(const BuildGameImports &imports,
                                         Duke3DPlayerController &player,
                                         Duke3DWorldSimulation &worldSimulation,
                                         Duke3DActorSystem &actors)
{
    if (!imports.world || !imports.sprites) return false;

    imports_ = &imports;
    player_ = &player;
    worldSimulation_ = &worldSimulation;
    actors_ = &actors;
    lockedDoors_.clear();
    switches_.clear();
    breakables_.clear();
    explosives_.clear();

    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.OBJECTS", source)) return true;

    std::istringstream input(source);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream row(line);
        std::string type;
        if (!(row >> type)) continue;

        if (type == "locked_door")
        {
            std::int32_t lotag = 0, hitag = 0, targetLotag = 0, targetHitag = -1;
            std::string keyName;
            Duke3DKeycard key;
            if (!(row >> lotag >> hitag >> keyName >> targetLotag >> targetHitag) ||
                !ParseKeycard(keyName, key) || lotag < INT16_MIN || lotag > INT16_MAX ||
                hitag < INT16_MIN || hitag > INT16_MAX || targetLotag < INT16_MIN ||
                targetLotag > INT16_MAX || targetHitag < -1 || targetHitag > INT16_MAX ||
                !RegisterLockedDoor(static_cast<std::int16_t>(lotag),
                    static_cast<std::int16_t>(hitag), key,
                    static_cast<std::int16_t>(targetLotag),
                    static_cast<std::int16_t>(targetHitag)))
                std::cerr << "Duke3D: ignored invalid locked door at line " << lineNumber << '\n';
        } else if (type == "switch")
        {
            std::int32_t lotag = 0, hitag = 0, targetLotag = 0, targetHitag = -1;
            std::string mode;
            if (!(row >> lotag >> hitag >> targetLotag >> targetHitag >> mode) ||
                lotag < INT16_MIN || lotag > INT16_MAX || hitag < INT16_MIN ||
                hitag > INT16_MAX || targetLotag < INT16_MIN || targetLotag > INT16_MAX ||
                targetHitag < -1 || targetHitag > INT16_MAX ||
                (mode != "once" && mode != "toggle") ||
                !RegisterSwitch(static_cast<std::int16_t>(lotag),
                    static_cast<std::int16_t>(hitag),
                    static_cast<std::int16_t>(targetLotag),
                    static_cast<std::int16_t>(targetHitag), mode == "once"))
                std::cerr << "Duke3D: ignored invalid switch at line " << lineNumber << '\n';
        } else if (type == "breakable")
        {
            std::int32_t tile = -1, health = 0, brokenTile = -1;
            if (!(row >> tile >> health))
            {
                std::cerr << "Duke3D: ignored invalid breakable at line " << lineNumber << '\n';
                continue;
            }
            if (!(row >> brokenTile)) brokenTile = -1;
            if (!RegisterBreakableTile(tile, health, brokenTile))
                std::cerr << "Duke3D: ignored invalid breakable at line " << lineNumber << '\n';
        } else if (type == "explosive")
        {
            std::int32_t tile = -1, health = 0, damage = 0;
            double radius = 0.0;
            if (!(row >> tile >> health >> damage >> radius) ||
                !RegisterExplosiveTile(tile, health, damage, radius))
                std::cerr << "Duke3D: ignored invalid explosive at line " << lineNumber << '\n';
        } else
        {
            std::cerr << "Duke3D: unknown world object at line " << lineNumber << '\n';
        }
    }
    return true;
}

void Duke3DWorldObjectSystem::Shutdown() noexcept
{
    imports_ = nullptr;
    player_ = nullptr;
    worldSimulation_ = nullptr;
    actors_ = nullptr;
    lockedDoors_.clear();
    switches_.clear();
    breakables_.clear();
    explosives_.clear();
}

bool Duke3DWorldObjectSystem::RegisterLockedDoor(std::int16_t lotag,
                                                std::int16_t hitag,
                                                Duke3DKeycard key,
                                                std::int16_t targetLotag,
                                                std::int16_t targetHitag)
{
    if (lotag == 0 || targetLotag == 0 ||
        static_cast<std::size_t>(key) >= static_cast<std::size_t>(Duke3DKeycard::Count))
        return false;
    lockedDoors_.push_back({ lotag, hitag, targetLotag, targetHitag, key });
    return true;
}

bool Duke3DWorldObjectSystem::RegisterSwitch(std::int16_t lotag,
                                             std::int16_t hitag,
                                             std::int16_t targetLotag,
                                             std::int16_t targetHitag,
                                             bool oneShot)
{
    if (lotag == 0 || targetLotag == 0) return false;
    switches_.push_back({ lotag, hitag, targetLotag, targetHitag, oneShot, false });
    return true;
}

bool Duke3DWorldObjectSystem::RegisterBreakableTile(std::int32_t tile,
                                                    std::int32_t health,
                                                    std::int32_t brokenTile)
{
    if (!imports_ || !imports_->world || tile < 0 || tile > INT16_MAX ||
        health <= 0 || health > 100000 || brokenTile < -1 || brokenTile > INT16_MAX)
        return false;

    bool found = false;
    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
    {
        const BuildSprite &sprite = imports_->world->sprites[index];
        if (sprite.texture != tile || sprite.status < 0 ||
            (sprite.flags & HiddenSpriteFlag) != 0)
            continue;
        breakables_.push_back({ index, health, brokenTile, false,
            sprite.texture, sprite.flags });
        if (BuildSprite *registered = imports_->sprites->Get(index);
            registered && registered->extra < 0)
            registered->extra = static_cast<std::int16_t>(
                std::min(health, static_cast<std::int32_t>(INT16_MAX)));
        found = true;
    }
    return found;
}

bool Duke3DWorldObjectSystem::RegisterExplosiveTile(std::int32_t tile,
                                                    std::int32_t health,
                                                    std::int32_t damage,
                                                    double radius)
{
    if (!imports_ || !imports_->world || tile < 0 || tile > INT16_MAX ||
        health <= 0 || health > 100000 || damage <= 0 || damage > 100000 ||
        !std::isfinite(radius) || radius < 16.0 || radius > 32768.0)
        return false;

    bool found = false;
    for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
    {
        const BuildSprite &sprite = imports_->world->sprites[index];
        if (sprite.texture != tile || sprite.status < 0 ||
            (sprite.flags & HiddenSpriteFlag) != 0)
            continue;
        explosives_.push_back({ index, health, damage, radius, false,
            sprite.texture, sprite.flags });
        if (BuildSprite *registered = imports_->sprites->Get(index);
            registered && registered->extra < 0)
            registered->extra = static_cast<std::int16_t>(
                std::min(health, static_cast<std::int32_t>(INT16_MAX)));
        found = true;
    }
    return found;
}

bool Duke3DWorldObjectSystem::ActivateByTag(std::int16_t lotag,
                                            std::int16_t hitag,
                                            std::string *message)
{
    if (!player_ || !worldSimulation_) return false;

    for (const LockedDoor &door : lockedDoors_)
    {
        if (door.lotag != lotag || (hitag != -1 && door.hitag != hitag)) continue;
        if (!player_->GetState().HasKeycard(door.key))
        {
            if (message)
            {
                const char *name = door.key == Duke3DKeycard::Red ? "red" :
                    (door.key == Duke3DKeycard::Blue ? "blue" : "yellow");
                *message = std::string("This door needs the ") + name + " keycard.";
            }
            return true;
        }
        return worldSimulation_->ActivateByTag(door.targetLotag, door.targetHitag);
    }

    for (Switch &entry : switches_)
    {
        if (entry.lotag != lotag || (hitag != -1 && entry.hitag != hitag)) continue;
        if (entry.oneShot && entry.used)
        {
            if (message) *message = "This switch has already been used.";
            return true;
        }
        if (!worldSimulation_->ActivateByTag(entry.targetLotag, entry.targetHitag))
        {
            if (message) *message = "The switch has no active target.";
            return true;
        }
        if (entry.oneShot) entry.used = true;
        if (message) *message = "Switch activated.";
        return true;
    }
    return false;
}

bool Duke3DWorldObjectSystem::ApplyDamage(std::size_t spriteIndex,
                                          std::int32_t damage) noexcept
{
    if (!imports_ || !imports_->sprites || damage <= 0) return false;

    const auto explosive = std::find_if(explosives_.begin(), explosives_.end(),
        [spriteIndex](const Explosive &entry) { return entry.spriteIndex == spriteIndex; });
    if (explosive != explosives_.end())
    {
        if (explosive->exploded) return true;
        explosive->health = std::max(0, explosive->health - damage);
        if (explosive->health == 0)
            DetonateExplosive(static_cast<std::size_t>(explosive - explosives_.begin()));
        return true;
    }

    const auto found = std::find_if(breakables_.begin(), breakables_.end(),
        [spriteIndex](const Breakable &entry) { return entry.spriteIndex == spriteIndex; });
    if (found == breakables_.end() || found->destroyed) return false;

    found->health = std::max(0, found->health - damage);
    if (found->health > 0) return true;

    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return false;
    found->destroyed = true;
    if (found->brokenTile >= 0)
        sprite->texture = static_cast<std::int16_t>(found->brokenTile);
    else
        sprite->flags = static_cast<std::uint16_t>(sprite->flags | HiddenSpriteFlag);
    return true;
}

void Duke3DWorldObjectSystem::DetonateExplosive(std::size_t explosiveIndex) noexcept
{
    if (!imports_ || !imports_->sprites || !imports_->geometry ||
        explosiveIndex >= explosives_.size())
        return;

    // Use a queue so a chain reaction cannot call itself forever.
    std::deque<std::size_t> pending;
    pending.push_back(explosiveIndex);
    while (!pending.empty())
    {
        const std::size_t index = pending.front();
        pending.pop_front();
        if (index >= explosives_.size()) continue;
        Explosive &source = explosives_[index];
        if (source.exploded) continue;

        BuildSprite *sourceSprite = imports_->sprites->Get(source.spriteIndex);
        if (!sourceSprite) continue;
        source.exploded = true;
        source.health = 0;
        const BuildVector3 origin = sourceSprite->position;
        const std::int32_t sector = sourceSprite->sector;
        const double radius = source.radius;
        const std::int32_t damage = source.damage;
        sourceSprite->flags = static_cast<std::uint16_t>(sourceSprite->flags | HiddenSpriteFlag);

        if (actors_) actors_->ApplyRadiusDamage(origin, sector, radius, damage);

        // Blast damage also reaches configured breakable props through open portals.
        for (const Breakable &breakable : breakables_)
        {
            if (breakable.destroyed) continue;
            BuildSprite *targetSprite = imports_->sprites->Get(breakable.spriteIndex);
            if (!targetSprite || targetSprite->sector < 0 ||
                (targetSprite->flags & HiddenSpriteFlag) != 0)
                continue;

            const BuildVector3 targetPosition = targetSprite->position;
            const double dx = targetPosition.x - origin.x;
            const double dy = targetPosition.y - origin.y;
            const double dz = (targetPosition.z - origin.z) * 0.25;
            if (dx * dx + dy * dy + dz * dz > radius * radius)
                continue;
            if (!imports_->geometry->CanSee(
                    origin, sector, targetPosition, targetSprite->sector))
                continue;

            ApplyDamage(breakable.spriteIndex, damage);
        }

        if (player_ && imports_->world)
        {
            const BuildCamera &camera = imports_->world->camera;
            const BuildVector3 playerPosition = camera.position;
            const double dx = playerPosition.x - origin.x;
            const double dy = playerPosition.y - origin.y;
            const double dz = (playerPosition.z - origin.z) * 0.25;
            const double distanceSquared = dx * dx + dy * dy + dz * dz;
            if (distanceSquared <= radius * radius &&
                imports_->geometry->CanSee(origin, sector, playerPosition, camera.sector))
            {
                const double distance = std::sqrt(distanceSquared);
                const double scale = std::clamp(1.0 - distance / radius, 0.0, 1.0);
                const std::int32_t dealt = std::max(1,
                    static_cast<std::int32_t>(std::lround(damage * scale)));
                player_->Damage(dealt, Duke3DDamageType::Explosion);
            }
        }

        for (std::size_t otherIndex = 0; otherIndex < explosives_.size(); ++otherIndex)
        {
            if (otherIndex == index || explosives_[otherIndex].exploded) continue;
            BuildSprite *otherSprite = imports_->sprites->Get(explosives_[otherIndex].spriteIndex);
            if (!otherSprite || otherSprite->sector < 0) continue;

            const BuildVector3 otherPosition = otherSprite->position;
            const double otherX = otherPosition.x - origin.x;
            const double otherY = otherPosition.y - origin.y;
            const double otherZ = (otherPosition.z - origin.z) * 0.25;
            if (otherX * otherX + otherY * otherY + otherZ * otherZ <= radius * radius &&
                imports_->geometry->CanSee(origin, sector, otherPosition, otherSprite->sector))
            {
                explosives_[otherIndex].health = 0;
                pending.push_back(otherIndex);
            }
        }
    }
}

Duke3DWorldObjectSystem::SaveState Duke3DWorldObjectSystem::CaptureSaveState() const
{
    SaveState state;
    state.breakables.reserve(breakables_.size());
    for (const Breakable &entry : breakables_)
        state.breakables.push_back({ static_cast<std::uint32_t>(entry.spriteIndex),
            entry.health, entry.destroyed });
    state.explosives.reserve(explosives_.size());
    for (const Explosive &entry : explosives_)
        state.explosives.push_back({ static_cast<std::uint32_t>(entry.spriteIndex),
            entry.health, entry.exploded });
    state.usedSwitches.reserve(switches_.size());
    for (const Switch &entry : switches_) state.usedSwitches.push_back(entry.used);
    return state;
}

bool Duke3DWorldObjectSystem::ValidateSaveState(const SaveState &state) const noexcept
{
    if (state.breakables.size() != breakables_.size() ||
        state.explosives.size() != explosives_.size() ||
        state.usedSwitches.size() != switches_.size()) return false;
    for (std::size_t index = 0; index < state.breakables.size(); ++index)
    {
        const auto &saved = state.breakables[index];
        if (saved.spriteIndex != breakables_[index].spriteIndex || saved.health < 0 ||
            saved.health > 100000 || (saved.destroyed != (saved.health == 0)))
            return false;
    }
    for (std::size_t index = 0; index < state.explosives.size(); ++index)
    {
        const auto &saved = state.explosives[index];
        if (saved.spriteIndex != explosives_[index].spriteIndex || saved.health < 0 ||
            saved.health > 100000 || (saved.exploded != (saved.health == 0)))
            return false;
    }
    return true;
}

bool Duke3DWorldObjectSystem::RestoreSaveState(const SaveState &state) noexcept
{
    if (!ValidateSaveState(state) || !imports_ || !imports_->sprites) return false;

    // Check every saved sprite before changing any of the object state.
    for (const Breakable &entry : breakables_)
        if (!imports_->sprites->Get(entry.spriteIndex)) return false;
    for (const Explosive &entry : explosives_)
        if (!imports_->sprites->Get(entry.spriteIndex)) return false;

    for (std::size_t index = 0; index < breakables_.size(); ++index)
    {
        Breakable &entry = breakables_[index];
        entry.health = state.breakables[index].health;
        entry.destroyed = state.breakables[index].destroyed;

        BuildSprite *sprite = imports_->sprites->Get(entry.spriteIndex);
        sprite->texture = entry.originalTexture;
        sprite->flags = entry.originalFlags;
        if (entry.destroyed)
        {
            if (entry.brokenTile >= 0)
                sprite->texture = static_cast<std::int16_t>(entry.brokenTile);
            else
                sprite->flags = static_cast<std::uint16_t>(
                    sprite->flags | HiddenSpriteFlag);
        }
    }
    for (std::size_t index = 0; index < explosives_.size(); ++index)
    {
        Explosive &entry = explosives_[index];
        entry.health = state.explosives[index].health;
        entry.exploded = state.explosives[index].exploded;

        BuildSprite *sprite = imports_->sprites->Get(entry.spriteIndex);
        sprite->texture = entry.originalTexture;
        sprite->flags = entry.originalFlags;
        if (entry.exploded)
            sprite->flags = static_cast<std::uint16_t>(
                sprite->flags | HiddenSpriteFlag);
    }
    for (std::size_t index = 0; index < switches_.size(); ++index)
        switches_[index].used = state.usedSwitches[index];
    return true;
}

std::size_t Duke3DWorldObjectSystem::GetBreakableCount() const noexcept
{
    return breakables_.size();
}
