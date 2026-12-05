#include "Duke3DAutomapDiscovery.h"

// Wall flag bits that keep a doorway out of the original's reveal rule: blocking,
// hitscan blocking and the masking and one-way bits.
static constexpr std::uint16_t HiddenPortalWallFlags = 0x0071;
// Sectors with this lotag are never revealed through a neighbor.
static constexpr std::int16_t HiddenSectorLotag = 32767;

void Duke3DAutomapDiscovery::Reset() noexcept
{
    seenSectors_.clear();
    dirty_ = true;
}

void Duke3DAutomapDiscovery::Update(BuildWorld &world, std::int32_t playerSector)
{
    if (seenSectors_.size() != world.sectors.size())
    {
        seenSectors_.assign(world.sectors.size(), 0);
        dirty_ = true;
    }

    const auto mark = [&](std::size_t sector)
    {
        if (seenSectors_[sector] == 0)
        {
            seenSectors_[sector] = 1;
            dirty_ = true;
        }
    };

    if (playerSector >= 0 && static_cast<std::size_t>(playerSector) < world.sectors.size())
    {
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(playerSector)];
        mark(static_cast<std::size_t>(playerSector));
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        for (std::uint64_t index = sector.firstWall; index < end && index < world.walls.size(); ++index)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
            if (wall.nextSector < 0 ||
                static_cast<std::size_t>(wall.nextSector) >= world.sectors.size()) continue;
            if (wall.flags & HiddenPortalWallFlags) continue;
            if (wall.nextWall >= 0 && static_cast<std::size_t>(wall.nextWall) < world.walls.size() &&
                (world.walls[static_cast<std::size_t>(wall.nextWall)].flags & HiddenPortalWallFlags))
                continue;
            const BuildSector &neighbor = world.sectors[static_cast<std::size_t>(wall.nextSector)];
            if (neighbor.lotag == HiddenSectorLotag) continue;
            if (neighbor.ceilingZ >= neighbor.floorZ) continue;
            mark(static_cast<std::size_t>(wall.nextSector));
        }
    }

    PublishVisibility(world);
}

void Duke3DAutomapDiscovery::RevealAll(BuildWorld &world)
{
    seenSectors_.assign(world.sectors.size(), 1);
    dirty_ = true;
    PublishVisibility(world);
}

void Duke3DAutomapDiscovery::PublishVisibility(BuildWorld &world)
{
    // Sprites can move between sectors, so their list is refreshed every call.
    world.automapSpriteVisibility.assign(world.sprites.size(), 0);
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const std::int32_t sector = world.sprites[index].sector;
        if (sector >= 0 && IsSectorSeen(static_cast<std::size_t>(sector)))
            world.automapSpriteVisibility[index] = 1;
    }

    if (!dirty_ && world.automapWallVisibility.size() == world.walls.size()) return;
    dirty_ = false;
    world.automapWallVisibility.assign(world.walls.size(), 0);
    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        if (!IsSectorSeen(sectorIndex)) continue;
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        for (std::uint64_t index = sector.firstWall; index < end && index < world.walls.size(); ++index)
        {
            const std::size_t wallIndex = static_cast<std::size_t>(index);
            world.automapWallVisibility[wallIndex] = 1;
            // The automap draws each portal once, from the lower-numbered wall,
            // so the partner must be visible too.
            const std::int32_t partner = world.walls[wallIndex].nextWall;
            if (partner >= 0 && static_cast<std::size_t>(partner) < world.walls.size())
                world.automapWallVisibility[static_cast<std::size_t>(partner)] = 1;
        }
    }
}
