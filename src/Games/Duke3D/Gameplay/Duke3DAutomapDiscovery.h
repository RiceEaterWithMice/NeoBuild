#pragma once

#include <Core/BuildWorld.h>

#include <cstdint>
#include <vector>

// Tracks which sectors the player has seen so the automap only draws explored
// parts of the level. Each update marks the player's sector and the sectors
// directly open to it, which is how the original reveals the map.
class Duke3DAutomapDiscovery final
{
public:
    void Reset() noexcept;

    // Marks sectors from the player's position and writes the wall and sprite
    // visibility lists the automap reads.
    void Update(BuildWorld &world, std::int32_t playerSector);

    // Marks every sector as seen (the original show-all-map cheat).
    void RevealAll(BuildWorld &world);

    bool IsSectorSeen(std::size_t sector) const noexcept
    {
        return sector < seenSectors_.size() && seenSectors_[sector] != 0;
    }

private:
    void PublishVisibility(BuildWorld &world);

    std::vector<std::uint8_t> seenSectors_;
    bool dirty_ = true;
};
