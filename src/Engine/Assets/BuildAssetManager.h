#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <filesystem>
#include <vector>

class BUILD_ENGINE_API BuildAssetManager : public BuildModule
{
public:
    bool ReadAsset(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const;
    bool LoadTables(const std::filesystem::path &path = "tables.dat");
    bool LoadTile(std::size_t tileIndex, const std::filesystem::path &path);
    bool StoreTile(std::size_t tileIndex, BuildTile tile);
    const BuildTile *GetTile(std::size_t tileIndex) const noexcept;
    bool CopyTileRegion(std::size_t sourceTile, std::int32_t sourceX, std::int32_t sourceY,
                        std::uint32_t width, std::uint32_t height, std::size_t destinationTile,
                        std::int32_t destinationX, std::int32_t destinationY);
    bool RotateSquareTile(std::size_t tileIndex);
    void Clear() noexcept;
};
