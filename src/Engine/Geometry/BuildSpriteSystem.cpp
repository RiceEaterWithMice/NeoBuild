/**
 * @file BuildSpriteSystem.cpp
 * @brief Creates, removes and updates map sprites while keeping their sector and status lists in sync.
 */
#include "BuildSpriteSystem.h"
#include "../Core/BuildWorld.h"
#include "../Systems/BuildVoxelSystem.h"

#include <cmath>

#include <limits>

std::int32_t BuildSpriteSystem::Create(const BuildSprite &sprite)
{
    if (!imports_ || !imports_->world) return -1;
    if (sprite.sector < -1 || (sprite.sector >= 0 &&
        static_cast<std::size_t>(sprite.sector) >= imports_->world->sectors.size()))
        return -1;
    if (sprite.voxelAsset >= 0 && (!imports_->voxels ||

        !imports_->voxels->GetAsset(sprite.voxelAsset) ||

        !std::isfinite(sprite.voxelScale) || sprite.voxelScale <= 0.0))
        return -1;
    if (imports_->world->sprites.size() >= static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) return -1;

    imports_->world->sprites.push_back(sprite);
    return static_cast<std::int32_t>(imports_->world->sprites.size() - 1);
}

bool BuildSpriteSystem::Destroy(std::size_t index) noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size()) return false;

    imports_->world->sprites.erase(imports_->world->sprites.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool BuildSpriteSystem::SetSector(std::size_t index, std::int16_t sector) noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size()) return false;
    if (sector < -1 || (sector >= 0 && static_cast<std::size_t>(sector) >= imports_->world->sectors.size())) return false;
    imports_->world->sprites[index].sector = sector;
    return true;
}

bool BuildSpriteSystem::SetStatus(std::size_t index, std::int16_t status) noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size()) return false;
    imports_->world->sprites[index].status = status;
    return true;
}

bool BuildSpriteSystem::SetVoxelAsset(std::size_t index, std::int32_t assetId,
                                      double worldUnitsPerVoxel) noexcept
{
    if (!imports_ || !imports_->world || !imports_->voxels ||
        index >= imports_->world->sprites.size() || assetId < 0 ||

        !std::isfinite(worldUnitsPerVoxel) || worldUnitsPerVoxel <= 0.0 ||

        !imports_->voxels->GetAsset(assetId))
        return false;

    BuildSprite &sprite = imports_->world->sprites[index];
    sprite.voxelAsset = assetId;
    sprite.voxelScale = worldUnitsPerVoxel;
    sprite.flags = static_cast<std::uint16_t>(sprite.flags | 48u);
    return true;
}

bool BuildSpriteSystem::ClearVoxelAsset(std::size_t index) noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size())
        return false;

    BuildSprite &sprite = imports_->world->sprites[index];
    sprite.voxelAsset = -1;
    sprite.flags = static_cast<std::uint16_t>(sprite.flags & ~48u);
    return true;
}

BuildSprite *BuildSpriteSystem::Get(std::size_t index) noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size()) return nullptr;
    return &imports_->world->sprites[index];
}

const BuildSprite *BuildSpriteSystem::Get(std::size_t index) const noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->sprites.size()) return nullptr;
    return &imports_->world->sprites[index];
}
