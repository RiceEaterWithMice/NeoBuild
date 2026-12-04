/**
 * @file BuildVoxelSystem.h
 * @brief Adds loaded voxel models to the world and manages their use.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Resources/BuildVoxel.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief Adds loaded voxel models to the world and manages their use.
 */
class BUILD_ENGINE_API BuildVoxelSystem final : public BuildModule
{
public:
    /**
     * @brief Loads the requested data and reports whether it was successful.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The load value.
     */
    std::int32_t Load(const std::filesystem::path &path, std::string *error = nullptr);
    /**
     * @brief Loads data from the configured game data.
     * @param name Name of the item to find.
     * @param data Data buffer used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The load data value.
     */
    std::int32_t LoadData(std::string name, const std::vector<std::uint8_t> &data,
                          std::string *error = nullptr);
    /**
     * @brief Handles remove for this object.
     * @param assetId The asset id value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Remove(std::int32_t assetId) noexcept;
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;

    /**
     * @brief Returns the current asset.
     * @param assetId The asset id value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildVoxelAsset *GetAsset(std::int32_t assetId) const noexcept;
    /**
     * @brief Returns the current mesh.
     * @param assetId The asset id value used by this operation.
     * @param mipLevel The mip level value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildVoxelMesh *GetMesh(std::int32_t assetId, std::size_t mipLevel = 0) const noexcept;
    /**
     * @brief Returns the current asset count.
     * @return The asset count value.
     */
    std::size_t GetAssetCount() const noexcept;

private:
    BuildVoxelLoader loader_;
    BuildVoxelMeshBuilder meshBuilder_;
    std::unordered_map<std::int32_t, BuildVoxelAsset> assets_;
    std::int32_t nextAssetId_ = 0;
};
