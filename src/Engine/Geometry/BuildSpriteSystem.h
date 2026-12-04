/**
 * @file BuildSpriteSystem.h
 * @brief Manages map sprites and the rules used to move and query them.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstddef>
#include <cstdint>

/**
 * @brief Manages map sprites and the rules used to move and query them.
 */
class BUILD_ENGINE_API BuildSpriteSystem : public BuildModule
{
public:
    /**
     * @brief Handles create for this object.
     * @param sprite Sprite being moved or checked.
     * @return The create value.
     */
    std::int32_t Create(const BuildSprite &sprite);
    /**
     * @brief Handles destroy for this object.
     * @param index The index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Destroy(std::size_t index) noexcept;
    /**
     * @brief Sets the sector to the value supplied by the caller.
     * @param index The index value used by this operation.
     * @param sector Map sector used by this query.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetSector(std::size_t index, std::int16_t sector) noexcept;
    /**
     * @brief Sets the status to the value supplied by the caller.
     * @param index The index value used by this operation.
     * @param status The status value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetStatus(std::size_t index, std::int16_t status) noexcept;
    /**
     * @brief Sets the voxel asset to the value supplied by the caller.
     * @param index The index value used by this operation.
     * @param assetId The asset id value used by this operation.
     * @param worldUnitsPerVoxel The world units per voxel value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetVoxelAsset(std::size_t index, std::int32_t assetId,
                       double worldUnitsPerVoxel = 32.0) noexcept;
    /**
     * @brief Clears voxel asset and removes its previous state.
     * @param index The index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ClearVoxelAsset(std::size_t index) noexcept;
    /**
     * @brief Handles get for this object.
     * @param index The index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    BuildSprite *Get(std::size_t index) noexcept;
    /**
     * @brief Handles get for this object.
     * @param index The index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildSprite *Get(std::size_t index) const noexcept;
};
