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
enum class BuildVoxelFace : std::uint8_t
{
    PositiveX = 1u << 0u,
    NegativeX = 1u << 1u,
    PositiveY = 1u << 2u,
    NegativeY = 1u << 3u,
    Top        = 1u << 4u,
    Bottom     = 1u << 5u
};

struct BuildVoxelSlab
{
    std::uint8_t top = 0;
    std::uint8_t faceVisibility = 0;
    std::vector<std::uint8_t> colors;
};

struct BuildVoxelColumn
{
    std::vector<BuildVoxelSlab> slabs;
};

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

struct BuildVoxelVertex
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct BuildVoxelQuad
{
    std::array<BuildVoxelVertex, 4> vertices{};
    std::uint8_t colorIndex = 0;
    BuildVoxelFace face = BuildVoxelFace::PositiveX;
};

struct BuildVoxelMesh
{
    std::vector<BuildVoxelQuad> quads;
};

struct BuildVoxelAsset
{
    std::string name;
    std::vector<BuildVoxelMipLevel> mipLevels;
    std::vector<BuildVoxelMesh> meshes;
    std::array<std::uint8_t, 768> palette{};
};

class BUILD_ENGINE_API BuildVoxelLoader final
{
public:
    bool Load(const std::vector<std::uint8_t> &data, BuildVoxelAsset &asset,
              std::string *error = nullptr) const;
};

class BUILD_ENGINE_API BuildVoxelMeshBuilder final
{
public:
    bool Build(const BuildVoxelMipLevel &level, BuildVoxelMesh &mesh) const;
};
