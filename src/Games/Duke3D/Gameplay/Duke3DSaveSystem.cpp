#include "Duke3DSaveSystem.h"

#include "Duke3DActorSystem.h"
#include "Duke3DPlutoRuntime.h"
#include "Duke3DPickupSystem.h"
#include "Duke3DWorldInteraction.h"
#include "Duke3DWorldSimulation.h"
#include "Duke3DWorldObjectSystem.h"
#include "Duke3DEpisodeSystem.h"
#include "Duke3DWeaponSystem.h"

#include <Core/BuildWorld.h>
#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cctype>
#include <utility>
#include <limits>
#include <map>
#include <vector>

namespace
{
constexpr std::uint32_t SaveVersion = 13;
constexpr std::size_t MaximumSaveSize = 32u * 1024u * 1024u;
constexpr std::uint32_t MaximumVariableCount = 64;
constexpr std::uint32_t MaximumActorCount = 4096;
constexpr std::uint32_t MaximumMotionCount = static_cast<std::uint32_t>(BuildMaxSectors * 2u);

class ByteWriter final
{
public:
    void U8(std::uint8_t value) { bytes_.push_back(value); }
    void U16(std::uint16_t value)
    {
        U8(static_cast<std::uint8_t>(value));
        U8(static_cast<std::uint8_t>(value >> 8));
    }
    void U32(std::uint32_t value)
    {
        for (unsigned shift = 0; shift < 32; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void U64(std::uint64_t value)
    {
        for (unsigned shift = 0; shift < 64; shift += 8)
            U8(static_cast<std::uint8_t>(value >> shift));
    }
    void I32(std::int32_t value) { U32(static_cast<std::uint32_t>(value)); }
    void Double(double value)
    {
        std::uint64_t bits = 0;
        static_assert(sizeof(bits) == sizeof(value), "Save format expects 64-bit doubles");
        std::memcpy(&bits, &value, sizeof(bits));
        U64(bits);
    }
    bool String(const std::string &value)
    {
        if (value.size() > 1024) return false;
        U32(static_cast<std::uint32_t>(value.size()));
        bytes_.insert(bytes_.end(), value.begin(), value.end());
        return true;
    }
    const std::vector<std::uint8_t> &Bytes() const noexcept { return bytes_; }
    std::vector<std::uint8_t> Take() { return std::move(bytes_); }

private:
    std::vector<std::uint8_t> bytes_;
};

class ByteReader final
{
public:
    explicit ByteReader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}

    bool U8(std::uint8_t &value)
    {
        if (position_ >= bytes_.size()) return false;
        value = bytes_[position_++];
        return true;
    }
    bool U16(std::uint16_t &value)
    {
        std::uint8_t low = 0, high = 0;
        if (!U8(low) || !U8(high)) return false;
        value = static_cast<std::uint16_t>(low | (static_cast<std::uint16_t>(high) << 8));
        return true;
    }
    bool U32(std::uint32_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
        {
            std::uint8_t byte = 0;
            if (!U8(byte)) return false;
            value |= static_cast<std::uint32_t>(byte) << shift;
        }
        return true;
    }
    bool U64(std::uint64_t &value)
    {
        value = 0;
        for (unsigned shift = 0; shift < 64; shift += 8)
        {
            std::uint8_t byte = 0;
            if (!U8(byte)) return false;
            value |= static_cast<std::uint64_t>(byte) << shift;
        }
        return true;
    }
    bool I32(std::int32_t &value)
    {
        std::uint32_t raw = 0;
        if (!U32(raw)) return false;
        value = static_cast<std::int32_t>(raw);
        return true;
    }
    bool Double(double &value)
    {
        std::uint64_t bits = 0;
        if (!U64(bits)) return false;
        std::memcpy(&value, &bits, sizeof(value));
        return std::isfinite(value);
    }
    bool String(std::string &value, std::size_t maximum = 1024)
    {
        std::uint32_t size = 0;
        if (!U32(size) || size > maximum || size > Remaining()) return false;
        value.assign(reinterpret_cast<const char *>(bytes_.data() + position_), size);
        position_ += size;
        return true;
    }
    std::size_t Remaining() const noexcept { return bytes_.size() - position_; }
    bool Finished() const noexcept { return position_ == bytes_.size(); }

private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t position_ = 0;
};

std::uint64_t HashBytes(const std::uint8_t *data, std::size_t size) noexcept
{
    std::uint64_t hash = 14695981039346656037ull;
    for (std::size_t index = 0; index < size; ++index)
    {
        hash ^= data[index];
        hash *= 1099511628211ull;
    }
    return hash;
}

std::uint64_t GetMapLayoutHash(const BuildWorld &world)
{
    ByteWriter layout;
    layout.I32(world.mapVersion);
    layout.U32(static_cast<std::uint32_t>(world.sectors.size()));
    for (const BuildSector &sector : world.sectors)
    {
        layout.U32(sector.firstWall);
        layout.U32(sector.wallCount);
        layout.I32(sector.ceilingTexture);
        layout.I32(sector.floorTexture);
        layout.I32(sector.lotag);
        layout.I32(sector.hitag);
    }
    layout.U32(static_cast<std::uint32_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {
        layout.U32(wall.point2);
        layout.I32(wall.nextWall);
        layout.I32(wall.nextSector);
        layout.U16(wall.flags);
        layout.I32(wall.texture);
        layout.I32(wall.overTexture);
        layout.I32(wall.lotag);
        layout.I32(wall.hitag);
    }
    return HashBytes(layout.Bytes().data(), layout.Bytes().size());
}

void WriteSprite(ByteWriter &writer, const BuildSprite &sprite)
{
    writer.Double(sprite.position.x);
    writer.Double(sprite.position.y);
    writer.Double(sprite.position.z);
    writer.I32(sprite.sector);
    writer.I32(sprite.status);
    writer.I32(sprite.texture);
    writer.U16(sprite.flags);
    writer.U8(sprite.palette);
    writer.I32(sprite.shade);
    writer.U8(sprite.clipDistance);
    writer.U8(sprite.xRepeat);
    writer.U8(sprite.yRepeat);
    writer.I32(sprite.xOffset);
    writer.I32(sprite.yOffset);
    writer.I32(sprite.angle);
    writer.I32(sprite.owner);
    writer.I32(sprite.xVelocity);
    writer.I32(sprite.yVelocity);
    writer.I32(sprite.zVelocity);
    writer.I32(sprite.lotag);
    writer.I32(sprite.hitag);
    writer.I32(sprite.extra);
    writer.I32(sprite.voxelAsset);
    writer.Double(sprite.voxelScale);
}

bool ReadSprite(ByteReader &reader, BuildSprite &sprite)
{
    std::int32_t sector = 0, status = 0, texture = 0, shade = 0;
    std::int32_t xOffset = 0, yOffset = 0, angle = 0, owner = 0;
    std::int32_t xVelocity = 0, yVelocity = 0, zVelocity = 0;
    std::int32_t lotag = 0, hitag = 0, extra = 0, voxelAsset = 0;
    if (!reader.Double(sprite.position.x) || !reader.Double(sprite.position.y) ||
        !reader.Double(sprite.position.z) || !reader.I32(sector) ||
        !reader.I32(status) || !reader.I32(texture) || !reader.U16(sprite.flags) ||
        !reader.U8(sprite.palette) || !reader.I32(shade) ||
        !reader.U8(sprite.clipDistance) || !reader.U8(sprite.xRepeat) ||
        !reader.U8(sprite.yRepeat) || !reader.I32(xOffset) ||
        !reader.I32(yOffset) || !reader.I32(angle) || !reader.I32(owner) ||
        !reader.I32(xVelocity) || !reader.I32(yVelocity) ||
        !reader.I32(zVelocity) || !reader.I32(lotag) || !reader.I32(hitag) ||
        !reader.I32(extra) || !reader.I32(voxelAsset) ||
        !reader.Double(sprite.voxelScale))
        return false;

    if (sector < INT16_MIN || sector > INT16_MAX || status < INT16_MIN || status > INT16_MAX ||
        texture < INT16_MIN || texture > INT16_MAX || shade < INT8_MIN || shade > INT8_MAX ||
        xOffset < INT8_MIN || xOffset > INT8_MAX || yOffset < INT8_MIN || yOffset > INT8_MAX ||
        angle < INT16_MIN || angle > INT16_MAX || owner < INT16_MIN || owner > INT16_MAX ||
        xVelocity < INT16_MIN || xVelocity > INT16_MAX || yVelocity < INT16_MIN || yVelocity > INT16_MAX ||
        zVelocity < INT16_MIN || zVelocity > INT16_MAX || lotag < INT16_MIN || lotag > INT16_MAX ||
        hitag < INT16_MIN || hitag > INT16_MAX || extra < INT16_MIN || extra > INT16_MAX ||
        !std::isfinite(sprite.voxelScale))
        return false;

    sprite.sector = static_cast<std::int16_t>(sector);
    sprite.status = static_cast<std::int16_t>(status);
    sprite.texture = static_cast<std::int16_t>(texture);
    sprite.shade = static_cast<std::int8_t>(shade);
    sprite.xOffset = static_cast<std::int8_t>(xOffset);
    sprite.yOffset = static_cast<std::int8_t>(yOffset);
    sprite.angle = static_cast<std::int16_t>(angle);
    sprite.owner = static_cast<std::int16_t>(owner);
    sprite.xVelocity = static_cast<std::int16_t>(xVelocity);
    sprite.yVelocity = static_cast<std::int16_t>(yVelocity);
    sprite.zVelocity = static_cast<std::int16_t>(zVelocity);
    sprite.lotag = static_cast<std::int16_t>(lotag);
    sprite.hitag = static_cast<std::int16_t>(hitag);
    sprite.extra = static_cast<std::int16_t>(extra);
    sprite.voxelAsset = voxelAsset;
    return true;
}

bool GetPersistentSpriteCount(const BuildWorld &world, std::uint32_t &count)
{
    constexpr std::int16_t TransientSpriteExtra = INT16_MIN;
    count = 0;
    bool foundTransient = false;
    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.extra == TransientSpriteExtra)
        {
            foundTransient = true;
            continue;
        }
        // Runtime sprites are appended after the map's original sprite list.
        // Refuse unexpected ordering rather than dropping a real map sprite.
        if (foundTransient) return false;
        ++count;
    }
    return true;
}

bool Fail(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
}
}

bool Duke3DSaveSystem::GetMapName(const BuildGameImports &imports,
                                  const std::string &path,
                                  std::string &mapName,
                                  std::string *error) const
{
    if (!imports.fileSystem || path.empty())
        return Fail(error, "save path or engine file service is not available");

    std::vector<std::uint8_t> bytes;
    if (!imports.fileSystem->ReadFile(path, bytes) ||
        bytes.size() < 16 || bytes.size() > MaximumSaveSize)
        return Fail(error, "save file could not be read");

    std::uint64_t storedChecksum = 0;
    for (unsigned index = 0; index < 8; ++index)
        storedChecksum |= static_cast<std::uint64_t>(
            bytes[bytes.size() - 8 + index]) << (index * 8);
    if (storedChecksum != HashBytes(bytes.data(), bytes.size() - 8))
        return Fail(error, "save file check failed; the file may be damaged");

    bytes.resize(bytes.size() - 8);
    ByteReader reader(bytes);
    std::uint8_t signature[4]{};
    std::uint32_t version = 0;
    for (std::uint8_t &byte : signature)
        if (!reader.U8(byte)) return Fail(error, "save file header is incomplete");
    if (signature[0] != 'D' || signature[1] != '3' ||
        signature[2] != 'S' || signature[3] != 'V' ||
        !reader.U32(version) || (version < 7 || version > SaveVersion))
        return Fail(error, "save file format is not supported");

    std::int32_t mapVersion = 0;
    std::uint32_t wallCount = 0;
    std::uint64_t layoutHash = 0;
    if (!reader.String(mapName, 64) || mapName.empty() ||
        !reader.I32(mapVersion) || !reader.U32(wallCount) ||
        !reader.U64(layoutHash))
        return Fail(error, "save file map information is invalid");

    for (unsigned char character : mapName)
        if (!std::isalnum(character) && character != '_' &&
            character != '-' && character != '.')
            return Fail(error, "save file map name is invalid");

    if (error) error->clear();
    return true;
}

bool Duke3DSaveSystem::Save(const BuildGameImports &imports,
                            const Duke3DPlayerState &player,
                            const Duke3DActorSystem &actors,
                            const Duke3DWorldInteraction &interactions,
                            const Duke3DPickupSystem &pickups,
                            const Duke3DPlutoRuntime &scripts,
                            const Duke3DWorldSimulation &worldSimulation,
                            const Duke3DWorldObjectSystem &worldObjects,
                            const Duke3DEpisodeSystem &episode,
                            const Duke3DWeaponSystem &weapons,
                            const std::string &path,
                            std::string *error) const
{
    if (!imports.fileSystem || !imports.world || path.empty())
        return Fail(error, "save path or engine file service is not available");
    const BuildWorld &world = *imports.world;
    if (world.sectors.size() > BuildMaxSectors || world.sprites.size() > BuildMaxSprites)
        return Fail(error, "current map is too large to save");
    std::uint32_t persistentSpriteCount = 0;
    if (!GetPersistentSpriteCount(world, persistentSpriteCount))
        return Fail(error, "runtime sprites are not grouped after map sprites");

    ByteWriter writer;
    writer.U8('D'); writer.U8('3'); writer.U8('S'); writer.U8('V');
    writer.U32(SaveVersion);
    if (!writer.String(world.mapName)) return Fail(error, "map name is too long");
    writer.I32(world.mapVersion);
    writer.U32(static_cast<std::uint32_t>(world.walls.size()));
    writer.U64(GetMapLayoutHash(world));

    writer.Double(world.camera.position.x);
    writer.Double(world.camera.position.y);
    writer.Double(world.camera.position.z);
    writer.I32(world.camera.angle);
    writer.I32(world.camera.horizon);
    writer.I32(world.camera.sector);
    writer.Double(world.camera.fieldOfView);

    const Duke3DPlayerState::SaveData playerData = player.CaptureSaveData();
    writer.I32(playerData.health);
    writer.I32(playerData.armor);
    writer.U8(static_cast<std::uint8_t>(playerData.currentWeapon));
    for (std::int32_t ammo : playerData.ammunition) writer.I32(ammo);
    for (bool owned : playerData.ownedWeapons) writer.U8(owned ? 1 : 0);
    for (std::int32_t count : playerData.inventory) writer.I32(count);
    for (bool keycard : playerData.keycards) writer.U8(keycard ? 1 : 0);
    writer.I32(playerData.lives);
    writer.I32(playerData.score);
    writer.Double(playerData.steroidsRemaining);
    writer.Double(playerData.jetpackRemaining);
    writer.Double(playerData.scubaRemaining);
    writer.Double(playerData.nightVisionRemaining);
    writer.Double(playerData.bootsRemaining);
    writer.I32(playerData.airTicksRemaining);
    writer.I32(playerData.drowningDamageAccumulator);
    writer.U8(playerData.jetpackStartupTic);
    writer.U32(playerData.fallDamageRandomSeed);
    writer.I32(playerData.holoDukeAmount);
    writer.U8(playerData.holoDukeOn ? 1 : 0);

    writer.U32(static_cast<std::uint32_t>(world.sectors.size()));
    for (const BuildSector &sector : world.sectors)
    {
        writer.I32(sector.ceilingZ);
        writer.I32(sector.floorZ);
    }

    writer.U32(static_cast<std::uint32_t>(world.walls.size()));
    for (const BuildWall &wall : world.walls)
    {
        writer.I32(wall.x);
        writer.I32(wall.y);
    }

    writer.U32(persistentSpriteCount);
    for (std::size_t index = 0; index < persistentSpriteCount; ++index)
        WriteSprite(writer, world.sprites[index]);
    writer.U32(static_cast<std::uint32_t>(pickups.GetCollectedCount()));

    const std::vector<Duke3DActorSaveState> actorState = actors.CaptureSaveState();
    writer.U32(static_cast<std::uint32_t>(actorState.size()));
    for (const Duke3DActorSaveState &actor : actorState)
    {
        writer.U32(static_cast<std::uint32_t>(actor.spriteIndex));
        writer.I32(actor.health);
        writer.Double(actor.attackCooldown);
        writer.Double(actor.stateTimer);
        writer.Double(actor.effectRemaining);
        writer.U8(static_cast<std::uint8_t>(actor.state));
        writer.U8(static_cast<std::uint8_t>(actor.effect));
        writer.U8(actor.alive ? 1 : 0);
        writer.I32(actor.knockbackVelocity);
        writer.I32(actor.knockbackAngle);
    }

    const auto motionState = interactions.CaptureSaveState();
    writer.U32(static_cast<std::uint32_t>(motionState.size()));
    for (const auto &motion : motionState)
    {
        writer.I32(motion.sector);
        writer.U8(motion.ceiling ? 1 : 0);
        writer.Double(motion.closedPosition);
        writer.Double(motion.openPosition);
        writer.Double(motion.targetPosition);
        writer.Double(motion.speed);
    }

    const Duke3DWorldSimulation::SaveState worldState = worldSimulation.CaptureSaveState();
    writer.U32(static_cast<std::uint32_t>(worldState.wallMotions.size()));
    for (const auto &motion : worldState.wallMotions)
    {
        writer.U32(motion.ruleIndex);
        writer.Double(motion.progress);
        writer.Double(motion.targetProgress);
    }
    writer.U32(static_cast<std::uint32_t>(worldState.hazardCooldowns.size()));
    for (double cooldown : worldState.hazardCooldowns) writer.Double(cooldown);

    const Duke3DWorldObjectSystem::SaveState objectState = worldObjects.CaptureSaveState();
    writer.U32(static_cast<std::uint32_t>(objectState.breakables.size()));
    for (const Duke3DBreakableSaveState &breakable : objectState.breakables)
    {
        writer.U32(breakable.spriteIndex);
        writer.I32(breakable.health);
        writer.U8(breakable.destroyed ? 1 : 0);
    }
    writer.U32(static_cast<std::uint32_t>(objectState.explosives.size()));
    for (const Duke3DExplosiveSaveState &explosive : objectState.explosives)
    {
        writer.U32(explosive.spriteIndex);
        writer.I32(explosive.health);
        writer.U8(explosive.exploded ? 1 : 0);
    }
    writer.U32(static_cast<std::uint32_t>(objectState.usedSwitches.size()));
    for (bool used : objectState.usedSwitches) writer.U8(used ? 1 : 0);

    const auto heavyBombRespawnState = weapons.CaptureHeavyBombRespawnSaveState();
    if (heavyBombRespawnState.size() > BuildMaxSprites ||
        !weapons.ValidateHeavyBombRespawnSaveState(heavyBombRespawnState, world.sprites))
        return Fail(error, "pipe-bomb respawn state does not match the current map sprites");
    writer.U32(static_cast<std::uint32_t>(heavyBombRespawnState.size()));
    for (const Duke3DHeavyBombRespawnSaveState &respawn : heavyBombRespawnState)
    {
        writer.U32(static_cast<std::uint32_t>(respawn.spriteIndex));
        writer.I32(respawn.ticsRemaining);
    }

    const Duke3DEpisodeSystem::SaveState episodeState = episode.CaptureSaveState();
    if (!writer.String(episodeState.mapName)) return Fail(error, "episode map name is too long");
    writer.Double(episodeState.stats.elapsedSeconds);
    writer.U32(episodeState.stats.kills);
    writer.U32(episodeState.stats.pickups);
    writer.U32(episodeState.stats.secrets);

    const auto &variables = scripts.GetVariables();
    if (variables.size() > MaximumVariableCount)
        return Fail(error, "too many script variables to save");
    writer.U32(static_cast<std::uint32_t>(variables.size()));
    for (const auto &variable : variables)
    {
        if (!writer.String(variable.first)) return Fail(error, "script variable name is too long");
        writer.I32(variable.second);
    }

    const std::uint64_t checksum = HashBytes(writer.Bytes().data(), writer.Bytes().size());
    writer.U64(checksum);
    std::vector<std::uint8_t> bytes = writer.Take();
    if (bytes.size() > MaximumSaveSize)
        return Fail(error, "save file is larger than the allowed limit");
    if (!imports.fileSystem->WriteFile(path, bytes))
        return Fail(error, "engine could not write the save file");
    if (error) error->clear();
    return true;
}

bool Duke3DSaveSystem::Load(const BuildGameImports &imports,
                            Duke3DPlayerState &player,
                            Duke3DActorSystem &actors,
                            Duke3DWorldInteraction &interactions,
                            Duke3DPickupSystem &pickups,
                            Duke3DPlutoRuntime &scripts,
                            Duke3DWorldSimulation &worldSimulation,
                            Duke3DWorldObjectSystem &worldObjects,
                            Duke3DEpisodeSystem &episode,
                            Duke3DWeaponSystem &weapons,
                            const std::string &path,
                            std::string *error) const
{
    if (!imports.fileSystem || !imports.world || path.empty())
        return Fail(error, "save path or engine file service is not available");

    std::vector<std::uint8_t> bytes;
    if (!imports.fileSystem->ReadFile(path, bytes))
        return Fail(error, "save file could not be read");
    if (bytes.size() < 16 || bytes.size() > MaximumSaveSize)
        return Fail(error, "save file size is invalid");

    std::uint64_t storedChecksum = 0;
    for (unsigned index = 0; index < 8; ++index)
        storedChecksum |= static_cast<std::uint64_t>(bytes[bytes.size() - 8 + index]) << (index * 8);
    const std::uint64_t actualChecksum = HashBytes(bytes.data(), bytes.size() - 8);
    if (storedChecksum != actualChecksum)
        return Fail(error, "save file check failed; the file may be damaged");

    bytes.resize(bytes.size() - 8);
    ByteReader reader(bytes);
    std::uint8_t signature[4]{};
    std::uint32_t version = 0;
    for (std::uint8_t &byte : signature)
        if (!reader.U8(byte)) return Fail(error, "save file header is incomplete");
    if (signature[0] != 'D' || signature[1] != '3' || signature[2] != 'S' || signature[3] != 'V' ||
        !reader.U32(version) || (version < 7 || version > SaveVersion))
        return Fail(error, "save file format is not supported");

    std::string mapName;
    std::int32_t mapVersion = 0;
    std::uint32_t wallCount = 0;
    std::uint64_t mapLayoutHash = 0;
    if (!reader.String(mapName) || mapName != imports.world->mapName ||
        !reader.I32(mapVersion) || mapVersion != imports.world->mapVersion ||
        !reader.U32(wallCount) || wallCount != imports.world->walls.size() ||
        !reader.U64(mapLayoutHash) || mapLayoutHash != GetMapLayoutHash(*imports.world))
        return Fail(error, "save file belongs to a different map layout");

    BuildCamera camera;
    if (!reader.Double(camera.position.x) || !reader.Double(camera.position.y) ||
        !reader.Double(camera.position.z) || !reader.I32(camera.angle) ||
        !reader.I32(camera.horizon) || !reader.I32(camera.sector) ||
        !reader.Double(camera.fieldOfView))
        return Fail(error, "camera data is invalid");
    if (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= imports.world->sectors.size() ||
        camera.angle < 0 || camera.angle > 2047 || camera.horizon < 0 || camera.horizon > 200 ||
        camera.fieldOfView <= 1.0 || camera.fieldOfView >= 179.0)
        return Fail(error, "camera values are outside the allowed range");

    Duke3DPlayerState::SaveData playerData;
    std::uint8_t weapon = 0;
    if (!reader.I32(playerData.health) || !reader.I32(playerData.armor) || !reader.U8(weapon) ||
        weapon >= static_cast<std::uint8_t>(Duke3DWeapon::Count))
        return Fail(error, "player data is invalid");
    playerData.currentWeapon = static_cast<Duke3DWeapon>(weapon);
    for (std::int32_t &ammo : playerData.ammunition)
        if (!reader.I32(ammo)) return Fail(error, "player ammunition data is incomplete");
    for (bool &owned : playerData.ownedWeapons)
    {
        std::uint8_t value = 0;
        if (!reader.U8(value) || value > 1) return Fail(error, "weapon ownership data is invalid");
        owned = value != 0;
    }
    for (std::size_t index = 0; index < playerData.inventory.size(); ++index)
    {
        if (version < 11 &&
            index == static_cast<std::size_t>(Duke3DInventoryItem::HoloDuke))
            continue;
        if (!reader.I32(playerData.inventory[index]))
            return Fail(error, "inventory data is incomplete");
    }
    for (bool &keycard : playerData.keycards)
    {
        std::uint8_t value = 0;
        if (!reader.U8(value) || value > 1) return Fail(error, "keycard data is invalid");
        keycard = value != 0;
    }
    if (!reader.I32(playerData.lives) || !reader.I32(playerData.score))
        return Fail(error, "player progress data is incomplete");
    if (!reader.Double(playerData.steroidsRemaining) ||
        !reader.Double(playerData.jetpackRemaining) ||
        !reader.Double(playerData.scubaRemaining) ||
        !reader.Double(playerData.nightVisionRemaining) ||
        !reader.Double(playerData.bootsRemaining))
        return Fail(error, "inventory effect timers are incomplete");
    if (version >= 8 &&
        (!reader.I32(playerData.airTicksRemaining) ||
         !reader.I32(playerData.drowningDamageAccumulator) ||
         !reader.U8(playerData.jetpackStartupTic)))
        return Fail(error, "player traversal state is incomplete");
    if (version >= 9 && !reader.U32(playerData.fallDamageRandomSeed))
        return Fail(error, "fall-damage random state is incomplete");
    if (version >= 10 && !reader.I32(playerData.holoDukeAmount))
        return Fail(error, "HoloDuke inventory state is incomplete");
    if (version >= 11)
    {
        std::uint8_t holoDukeOn = 0;
        if (!reader.U8(holoDukeOn) || holoDukeOn > 1)
            return Fail(error, "HoloDuke active state is invalid");
        playerData.holoDukeOn = holoDukeOn != 0;
    }
    Duke3DPlayerState playerCheck;
    if (!playerCheck.RestoreSaveData(playerData))
        return Fail(error, "player values are outside the allowed range");

    std::uint32_t sectorCount = 0;
    if (!reader.U32(sectorCount) || sectorCount != imports.world->sectors.size())
        return Fail(error, "save file does not match the current map sectors");
    std::vector<std::array<std::int32_t, 2>> sectorState(sectorCount);
    for (auto &surface : sectorState)
        if (!reader.I32(surface[0]) || !reader.I32(surface[1]) || surface[0] >= surface[1])
            return Fail(error, "sector surface data is invalid");

    std::uint32_t savedWallCount = 0;
    if (!reader.U32(savedWallCount) || savedWallCount != imports.world->walls.size())
        return Fail(error, "save file does not match the current map walls");
    std::vector<std::array<std::int32_t, 2>> wallState(savedWallCount);
    for (auto &point : wallState)
        if (!reader.I32(point[0]) || !reader.I32(point[1]))
            return Fail(error, "wall position data is incomplete");

    std::uint32_t spriteCount = 0;
    std::uint32_t currentPersistentSpriteCount = 0;
    if (!GetPersistentSpriteCount(*imports.world, currentPersistentSpriteCount) ||
        !reader.U32(spriteCount) || spriteCount != currentPersistentSpriteCount ||
        spriteCount > BuildMaxSprites)
        return Fail(error, "save file does not match the current map sprites");
    std::vector<BuildSprite> spriteState(spriteCount);
    for (BuildSprite &sprite : spriteState)
    {
        if (!ReadSprite(reader, sprite)) return Fail(error, "sprite data is invalid");
        if (sprite.sector < -1 || (sprite.sector >= 0 &&
            static_cast<std::size_t>(sprite.sector) >= sectorCount))
            return Fail(error, "sprite points to a sector that does not exist");
    }
    std::uint32_t collectedPickupCount = 0;
    if (!reader.U32(collectedPickupCount) || collectedPickupCount > 1000000u)
        return Fail(error, "pickup count is invalid");

    std::uint32_t actorCount = 0;
    if (!reader.U32(actorCount) || actorCount > MaximumActorCount ||
        actorCount != actors.CaptureSaveState().size())
        return Fail(error, "save file actor list does not match the current map");
    std::vector<Duke3DActorSaveState> actorState(actorCount);
    for (Duke3DActorSaveState &actor : actorState)
    {
        std::uint32_t spriteIndex = 0;
        std::uint8_t state = 0;
        std::uint8_t effect = 0;
        std::uint8_t alive = 0;
        if (!reader.U32(spriteIndex) || !reader.I32(actor.health) ||
            !reader.Double(actor.attackCooldown) || !reader.Double(actor.stateTimer) ||
            !reader.Double(actor.effectRemaining) || !reader.U8(state) ||
            !reader.U8(effect) || !reader.U8(alive) || alive > 1 ||
            spriteIndex >= spriteCount || actor.health < 0 ||
            state > static_cast<std::uint8_t>(Duke3DActorState::Dead) ||
            effect > static_cast<std::uint8_t>(Duke3DActorEffect::Expanded) ||
            !std::isfinite(actor.attackCooldown) || actor.attackCooldown < 0.0 ||
            !std::isfinite(actor.stateTimer) || actor.stateTimer < 0.0 ||
            !std::isfinite(actor.effectRemaining) || actor.effectRemaining < 0.0 ||
            (effect == static_cast<std::uint8_t>(Duke3DActorEffect::None) &&
                actor.effectRemaining != 0.0) ||
            (effect != static_cast<std::uint8_t>(Duke3DActorEffect::None) &&
                actor.effectRemaining <= 0.0))
            return Fail(error, "actor data is invalid");

        const bool scriptDeathState = alive != 0 && actor.health == 0 &&
            state == static_cast<std::uint8_t>(Duke3DActorState::Dead) &&
            actors.IsScriptControlledActor(spriteIndex);
        if ((alive != 0 && actor.health == 0 && !scriptDeathState) ||
            (alive == 0 && actor.health != 0) ||
            (alive != 0 && state == static_cast<std::uint8_t>(Duke3DActorState::Dead) &&
                !scriptDeathState) ||
            (alive == 0 && state != static_cast<std::uint8_t>(Duke3DActorState::Dead)))
            return Fail(error, "actor data is invalid");
        if (version >= 13 &&
            (!reader.I32(actor.knockbackVelocity) ||
             !reader.I32(actor.knockbackAngle) ||
             actor.knockbackVelocity < 0 || actor.knockbackVelocity > INT16_MAX ||
             actor.knockbackAngle < 0 || actor.knockbackAngle > 2047))
            return Fail(error, "actor knockback data is invalid");

        actor.spriteIndex = spriteIndex;
        actor.state = static_cast<Duke3DActorState>(state);
        actor.effect = static_cast<Duke3DActorEffect>(effect);
        actor.alive = alive != 0;
    }
    const auto currentActors = actors.CaptureSaveState();
    for (std::size_t index = 0; index < actorState.size(); ++index)
        if (actorState[index].spriteIndex != currentActors[index].spriteIndex)
            return Fail(error, "save file actor order does not match this map");

    std::uint32_t motionCount = 0;
    if (!reader.U32(motionCount) || motionCount > MaximumMotionCount || motionCount > sectorCount)
        return Fail(error, "sector motion list is invalid");
    std::vector<Duke3DWorldInteraction::MotionSaveState> motionState(motionCount);
    for (auto &motion : motionState)
    {
        std::uint8_t ceiling = 0;
        if (!reader.I32(motion.sector) || !reader.U8(ceiling) || ceiling > 1 ||
            !reader.Double(motion.closedPosition) || !reader.Double(motion.openPosition) ||
            !reader.Double(motion.targetPosition) || !reader.Double(motion.speed) ||
            motion.sector < 0 || static_cast<std::size_t>(motion.sector) >= sectorCount ||
            motion.speed <= 0.0)
            return Fail(error, "sector motion data is invalid");
        motion.ceiling = ceiling != 0;
    }

    Duke3DWorldSimulation::SaveState worldState;
    std::uint32_t wallMotionCount = 0;
    if (!reader.U32(wallMotionCount) || wallMotionCount > 256u)
        return Fail(error, "moving wall state list is invalid");
    worldState.wallMotions.resize(wallMotionCount);
    for (auto &motion : worldState.wallMotions)
    {
        if (!reader.U32(motion.ruleIndex) || !reader.Double(motion.progress) ||
            !reader.Double(motion.targetProgress) || motion.progress < 0.0 ||
            motion.progress > 1.0 || (motion.targetProgress != 0.0 && motion.targetProgress != 1.0))
            return Fail(error, "moving wall state data is invalid");
    }
    std::uint32_t hazardCount = 0;
    if (!reader.U32(hazardCount) || hazardCount > 4096u)
        return Fail(error, "environment hazard state list is invalid");
    worldState.hazardCooldowns.resize(hazardCount);
    for (double &cooldown : worldState.hazardCooldowns)
        if (!reader.Double(cooldown) || cooldown < 0.0 || cooldown > 60.0)
            return Fail(error, "environment hazard timer is invalid");

    Duke3DWorldObjectSystem::SaveState objectState;
    std::uint32_t breakableCount = 0;
    if (!reader.U32(breakableCount) || breakableCount > BuildMaxSprites)
        return Fail(error, "breakable object list is invalid");
    objectState.breakables.resize(breakableCount);
    for (auto &breakable : objectState.breakables)
    {
        std::uint8_t destroyed = 0;
        if (!reader.U32(breakable.spriteIndex) || !reader.I32(breakable.health) ||
            !reader.U8(destroyed) || destroyed > 1)
            return Fail(error, "breakable object data is incomplete");
        breakable.destroyed = destroyed != 0;
    }
    std::uint32_t explosiveCount = 0;
    if (!reader.U32(explosiveCount) || explosiveCount > BuildMaxSprites)
        return Fail(error, "explosive object list is invalid");
    objectState.explosives.resize(explosiveCount);
    for (auto &explosive : objectState.explosives)
    {
        std::uint8_t exploded = 0;
        if (!reader.U32(explosive.spriteIndex) || !reader.I32(explosive.health) ||
            !reader.U8(exploded) || exploded > 1)
            return Fail(error, "explosive object data is incomplete");
        explosive.exploded = exploded != 0;
    }
    std::uint32_t switchCount = 0;
    if (!reader.U32(switchCount) || switchCount > 4096u)
        return Fail(error, "switch state list is invalid");
    objectState.usedSwitches.resize(switchCount);
    for (std::size_t index = 0; index < objectState.usedSwitches.size(); ++index)
    {
        std::uint8_t used = 0;
        if (!reader.U8(used) || used > 1) return Fail(error, "switch state is invalid");
        objectState.usedSwitches[index] = used != 0;
    }

    std::vector<Duke3DHeavyBombRespawnSaveState> heavyBombRespawnState;
    if (version >= 12)
    {
        std::uint32_t respawnCount = 0;
        if (!reader.U32(respawnCount) || respawnCount > BuildMaxSprites)
            return Fail(error, "pipe-bomb respawn timer list is invalid");
        heavyBombRespawnState.resize(respawnCount);
        for (Duke3DHeavyBombRespawnSaveState &respawn : heavyBombRespawnState)
        {
            std::uint32_t spriteIndex = 0;
            if (!reader.U32(spriteIndex) || !reader.I32(respawn.ticsRemaining) ||
                spriteIndex >= spriteCount || respawn.ticsRemaining <= 0 ||
                respawn.ticsRemaining > 32767)
                return Fail(error, "pipe-bomb respawn timer data is invalid");
            respawn.spriteIndex = spriteIndex;
        }
    }

    Duke3DEpisodeSystem::SaveState episodeState;
    if (!reader.String(episodeState.mapName, 64) ||
        !reader.Double(episodeState.stats.elapsedSeconds) ||
        !reader.U32(episodeState.stats.kills) ||
        !reader.U32(episodeState.stats.pickups) ||
        !reader.U32(episodeState.stats.secrets))
        return Fail(error, "episode progress data is incomplete");

    std::uint32_t variableCount = 0;
    if (!reader.U32(variableCount) || variableCount > MaximumVariableCount)
        return Fail(error, "script variable list is invalid");
    std::map<std::string, std::int32_t> variables;
    for (std::uint32_t index = 0; index < variableCount; ++index)
    {
        std::string name;
        std::int32_t value = 0;
        if (!reader.String(name, 32) || name.empty() || !reader.I32(value) ||
            !variables.emplace(name, value).second)
            return Fail(error, "script variable data is invalid");
        for (unsigned char character : name)
            if (!std::isalnum(character) && character != '_')
                return Fail(error, "script variable name is invalid");
    }
    if (!reader.Finished()) return Fail(error, "save file contains unexpected data");
    if (!worldSimulation.ValidateSaveState(worldState))
        return Fail(error, "world simulation state does not match this map configuration");
    if (!worldObjects.ValidateSaveState(objectState))
        return Fail(error, "world object state does not match this map configuration");
    if (!weapons.ValidateHeavyBombRespawnSaveState(heavyBombRespawnState, spriteState))
        return Fail(error, "pipe-bomb respawn state does not match the saved map sprites");
    if (!episode.ValidateSaveState(episodeState))
        return Fail(error, "episode progress does not match the current map");

    // All data has been checked. Apply it only after the full file is accepted.
    player.RestoreSaveData(playerData);
    imports.world->camera = camera;
    for (std::size_t index = 0; index < sectorState.size(); ++index)
    {
        imports.world->sectors[index].ceilingZ = sectorState[index][0];
        imports.world->sectors[index].floorZ = sectorState[index][1];
    }
    for (std::size_t index = 0; index < wallState.size(); ++index)
    {
        imports.world->walls[index].x = wallState[index][0];
        imports.world->walls[index].y = wallState[index][1];
    }
    imports.world->sprites = std::move(spriteState);
    pickups.RestoreCollectedCount(collectedPickupCount);
    if (!weapons.RestoreHeavyBombRespawnSaveState(heavyBombRespawnState))
        return Fail(error, "pipe-bomb respawn timers could not be restored");
    actors.RestoreSaveState(actorState);
    interactions.RestoreSaveState(motionState);
    if (!worldSimulation.RestoreSaveState(worldState))
        return Fail(error, "world simulation state does not match this map configuration");
    if (!worldObjects.RestoreSaveState(objectState))
        return Fail(error, "world object state does not match this map configuration");
    scripts.RestoreVariables(variables);
    episode.RestoreSaveState(episodeState);
    if (imports.view) imports.view->SetCamera(imports.world->camera);
    if (error) error->clear();
    return true;
}
