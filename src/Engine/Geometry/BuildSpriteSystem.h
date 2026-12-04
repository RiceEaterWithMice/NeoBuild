/**
 * @file BuildSpriteSystem.h
 * @brief Defines sprite creation, removal and lookup in the shared BUILD map.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstddef>
#include <cstdint>

/**
 * @brief Manages the sprites stored in BuildWorld and keeps their sector and status indexes in sync.
 */

class BUILD_ENGINE_API BuildSpriteSystem : public BuildModule
{
public:
    /**
     * @brief Adds a sprite to BuildWorld and returns the new sprite index.
     * @param sprite Sprite being moved or checked.
     */

    std::int32_t Create(const BuildSprite &sprite);
    /**
     * @brief Removes a sprite and updates the world sprite indexes.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Destroy(std::size_t index) noexcept;
    /**
     * @brief Moves the sprite into the requested sector and updates the sector's sprite list.
     * @param sector Map sector used by this query.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetSector(std::size_t index, std::int16_t sector) noexcept;
    /**
     * @brief Changes the sprite status used to group it during game updates.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetStatus(std::size_t index, std::int16_t status) noexcept;
    /**
     * @brief Attaches a loaded voxel model to the sprite instead of its ART tile.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetVoxelAsset(std::size_t index, std::int32_t assetId,
                       double worldUnitsPerVoxel = 32.0) noexcept;
    /**
     * @brief Removes the voxel model reference from the sprite.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ClearVoxelAsset(std::size_t index) noexcept;
    BuildSprite *Get(std::size_t index) noexcept;
    const BuildSprite *Get(std::size_t index) const noexcept;
};
