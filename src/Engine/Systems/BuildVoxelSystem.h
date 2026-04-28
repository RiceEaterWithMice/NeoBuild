#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Resources/BuildVoxel.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class BUILD_ENGINE_API BuildVoxelSystem final : public BuildModule
{
public:
    std::int32_t Load(const std::filesystem::path &path, std::string *error = nullptr);
    std::int32_t LoadData(std::string name, const std::vector<std::uint8_t> &data,
                          std::string *error = nullptr);
    bool Remove(std::int32_t assetId) noexcept;
    void Clear() noexcept;

    const BuildVoxelAsset *GetAsset(std::int32_t assetId) const noexcept;
    const BuildVoxelMesh *GetMesh(std::int32_t assetId, std::size_t mipLevel = 0) const noexcept;
    std::size_t GetAssetCount() const noexcept;

private:
    BuildVoxelLoader loader_;
    BuildVoxelMeshBuilder meshBuilder_;
    std::unordered_map<std::int32_t, BuildVoxelAsset> assets_;
    std::int32_t nextAssetId_ = 0;
};
