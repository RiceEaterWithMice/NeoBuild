/**
 * @file BuildArtManager.h
 * @brief Defines ART archive loading and tile animation lookups.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <filesystem>
#include <vector>

/**
 * @brief Loads ART v1 archives and supplies tile dimensions, pixels and animation frames.
 */

class BUILD_ENGINE_API BuildArtManager : public BuildModule
{
public:
    /**
     * @brief Loads the ART archives found beside the configured game data.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadArchives(const std::filesystem::path &firstArchive = "tiles000.art");
    /**
     * @brief Reads one ART archive and adds its tile images and animation data to the world.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadArchive(const std::filesystem::path &archivePath, std::uint16_t archiveIndex = 0);
    void Clear() noexcept;
    /**
     * @brief Calculates the frame offset for an animated ART tile at the supplied animation clock.
     */

    std::int32_t GetAnimationOffset(std::size_t tileIndex, std::uint64_t clock) const noexcept;
    // Returns the frame index even when that frame is intentionally empty.
    /**
     * @brief Returns the ART tile that should be shown for the current animation clock.
     */

    std::size_t GetAnimatedTile(std::size_t tileIndex, std::uint64_t clock) const noexcept;

private:
    bool DecodeArchive(const std::vector<std::uint8_t> &data, std::uint16_t archiveIndex);
};
