/**
 * @file BuildVoxel.h
 * @brief Defines the data stored in a BUILD voxel model.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// KVX stores one visibility mask per vertical slab. The file format defines
// the low six bits as exposed-face flags but does not assign named axes to
// those bits in its public format description. The following order is the
// current engine-side convention and must be checked against reference assets:
// +X, -X, +Y, -Y, top (lower Z), bottom (higher Z).
/**
 * @brief Lists the values used for build voxel face.
 */
enum class BuildVoxelFace : std::uint8_t
{
    PositiveX = 1u << 0u,
    NegativeX = 1u << 1u,
    PositiveY = 1u << 2u,
    NegativeY = 1u << 3u,
    Top        = 1u << 4u,
    Bottom     = 1u << 5u
};

/**
 * @brief Stores the build voxel slab data used by this part of NeoBuild.
 */
struct BuildVoxelSlab
{
    std::uint8_t top = 0;
    std::uint8_t faceVisibility = 0;
    std::vector<std::uint8_t> colors;
};

/**
 * @brief Stores the build voxel column data used by this part of NeoBuild.
 */
struct BuildVoxelColumn
{
    std::vector<BuildVoxelSlab> slabs;
};

/**
 * @brief Stores the build voxel mip level data used by this part of NeoBuild.
 */
struct BuildVoxelMipLevel
{
    std::uint32_t width = 0;
    std::uint32_t depth = 0;
    std::uint32_t height = 0;
    std::int32_t pivotX = 0;
    std::int32_t pivotY = 0;
    std::int32_t pivotZ = 0;
    std::vector<BuildVoxelColumn> columns;
};

/**
 * @brief Stores the build voxel vertex data used by this part of NeoBuild.
 */
struct BuildVoxelVertex
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

/**
 * @brief Stores the build voxel quad data used by this part of NeoBuild.
 */
struct BuildVoxelQuad
{
    std::array<BuildVoxelVertex, 4> vertices{};
    std::uint8_t colorIndex = 0;
    BuildVoxelFace face = BuildVoxelFace::PositiveX;
};

/**
 * @brief Stores the build voxel mesh data used by this part of NeoBuild.
 */
struct BuildVoxelMesh
{
    std::vector<BuildVoxelQuad> quads;
};

/**
 * @brief Stores the build voxel asset data used by this part of NeoBuild.
 */
struct BuildVoxelAsset
{
    std::string name;
    std::vector<BuildVoxelMipLevel> mipLevels;
    std::vector<BuildVoxelMesh> meshes;
    std::array<std::uint8_t, 768> palette{};
};

/**
 * @brief Provides the build voxel loader operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildVoxelLoader final
{
public:
    /**
     * @brief Loads the requested data and reports whether it was successful.
     * @param data Data buffer used by this operation.
     * @param asset The asset value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::vector<std::uint8_t> &data, BuildVoxelAsset &asset,
              std::string *error = nullptr) const;
};

/**
 * @brief Provides the build voxel mesh builder operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildVoxelMeshBuilder final
{
public:
    /**
     * @brief Handles build for this object.
     * @param level The level value used by this operation.
     * @param mesh The mesh value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Build(const BuildVoxelMipLevel &level, BuildVoxelMesh &mesh) const;
};
