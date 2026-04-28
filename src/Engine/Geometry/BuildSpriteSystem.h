#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstddef>
#include <cstdint>

class BUILD_ENGINE_API BuildSpriteSystem : public BuildModule
{
public:
    std::int32_t Create(const BuildSprite &sprite);
    bool Destroy(std::size_t index) noexcept;
    bool SetSector(std::size_t index, std::int16_t sector) noexcept;
    bool SetStatus(std::size_t index, std::int16_t status) noexcept;
    bool SetVoxelAsset(std::size_t index, std::int32_t assetId,
                       double worldUnitsPerVoxel = 32.0) noexcept;
    bool ClearVoxelAsset(std::size_t index) noexcept;
    BuildSprite *Get(std::size_t index) noexcept;
    const BuildSprite *Get(std::size_t index) const noexcept;
};
