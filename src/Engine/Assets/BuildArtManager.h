/**
 * @file BuildArtManager.h
 * @brief Handles build art manager as part of the shared engine.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <filesystem>
#include <vector>

/**
 * @brief Provides the build art manager operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildArtManager : public BuildModule
{
public:
    /**
     * @brief Loads archives from the configured game data.
     * @param firstArchive The first archive value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadArchives(const std::filesystem::path &firstArchive = "tiles000.art");
    /**
     * @brief Loads archive from the configured game data.
     * @param archivePath The archive path value used by this operation.
     * @param archiveIndex The archive index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadArchive(const std::filesystem::path &archivePath, std::uint16_t archiveIndex = 0);
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;
    /**
     * @brief Returns the current animation offset.
     * @param tileIndex The tile index value used by this operation.
     * @param clock The clock value used by this operation.
     * @return The animation offset value.
     */
    std::int32_t GetAnimationOffset(std::size_t tileIndex, std::uint64_t clock) const noexcept;
    // Returns the frame index even when that frame is intentionally empty.
    /**
     * @brief Returns the current animated tile.
     * @param tileIndex The tile index value used by this operation.
     * @param clock The clock value used by this operation.
     * @return The animated tile value.
     */
    std::size_t GetAnimatedTile(std::size_t tileIndex, std::uint64_t clock) const noexcept;

private:
    /**
     * @brief Handles decode archive for this object.
     * @param data Data buffer used by this operation.
     * @param archiveIndex The archive index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DecodeArchive(const std::vector<std::uint8_t> &data, std::uint16_t archiveIndex);
};
