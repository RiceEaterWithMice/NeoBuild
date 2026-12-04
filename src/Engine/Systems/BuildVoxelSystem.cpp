/**
 * @file BuildVoxelSystem.cpp
 * @brief Adds loaded voxel models to the world and manages their use.
 */
#include "BuildVoxelSystem.h"

#include "../Assets/BuildAssetManager.h"
#include "../Core/BuildWorld.h"

#include <limits>
#include <utility>

std::int32_t BuildVoxelSystem::Load(const std::filesystem::path &path, std::string *error)
{
    if (!imports_ || !imports_->assets) return -1;
    std::vector<std::uint8_t> data;
    if (!imports_->assets->ReadAsset(path, data))
    {
        if (error) *error = "Unable to read voxel asset";
        return -1;
    }
    return LoadData(path.filename().string(), data, error);
}

std::int32_t BuildVoxelSystem::LoadData(std::string name,
                                        const std::vector<std::uint8_t> &data,
                                        std::string *error)
{
    if (nextAssetId_ == std::numeric_limits<std::int32_t>::max())
    {
        if (error) *error = "Voxel asset identifier space is exhausted";
        return -1;
    }

    BuildVoxelAsset asset;
    if (!loader_.Load(data, asset, error)) return -1;
    asset.name = std::move(name);
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    asset.meshes.resize(asset.mipLevels.size());
    for (std::size_t index = 0; index < asset.mipLevels.size(); ++index)
    {
        if (!meshBuilder_.Build(asset.mipLevels[index], asset.meshes[index]))
        {
            if (error) *error = "Unable to build voxel mesh";
            return -1;
        }
    }

    const std::int32_t assetId = nextAssetId_++;
    /**
     * @brief Handles emplace for this part of NeoBuild.
     * @param assetId The asset id value used by this operation.
     * @return The emplace value.
     */
    assets_.emplace(assetId, std::move(asset));
    return assetId;
}

bool BuildVoxelSystem::Remove(std::int32_t assetId) noexcept
{
    if (assets_.find(assetId) == assets_.end()) return false;
    if (imports_ && imports_->world)
    {
        for (const BuildSprite &sprite : imports_->world->sprites)
            if (sprite.voxelAsset == assetId) return false;
    }
    return assets_.erase(assetId) != 0;
}

void BuildVoxelSystem::Clear() noexcept
{
    if (imports_ && imports_->world)
    {
        for (BuildSprite &sprite : imports_->world->sprites)
        {
            sprite.voxelAsset = -1;
            sprite.flags = static_cast<std::uint16_t>(sprite.flags & ~48u);
        }
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    assets_.clear();
}

/**
 * @brief Returns the current asset.
 * @param assetId The asset id value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const BuildVoxelAsset *BuildVoxelSystem::GetAsset(std::int32_t assetId) const noexcept
{
    const auto found = assets_.find(assetId);
    return found == assets_.end() ? nullptr : &found->second;
}

/**
 * @brief Returns the current mesh.
 * @param assetId The asset id value used by this operation.
 * @param mipLevel The mip level value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const BuildVoxelMesh *BuildVoxelSystem::GetMesh(std::int32_t assetId,
                                                std::size_t mipLevel) const noexcept
{
    const BuildVoxelAsset *asset = GetAsset(assetId);
    if (!asset || mipLevel >= asset->meshes.size()) return nullptr;
    return &asset->meshes[mipLevel];
}

std::size_t BuildVoxelSystem::GetAssetCount() const noexcept
{
    return assets_.size();
}
