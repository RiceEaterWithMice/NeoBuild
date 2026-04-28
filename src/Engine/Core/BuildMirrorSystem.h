#pragma once

#include "BuildExport.h"

#include "BuildModule.h"

#include <cstdint>
#include <vector>

struct BuildMirrorSurface
{
    std::uint64_t id = 0;
    std::int32_t wall = -1;
    float reflectivity = 1.0f;
    float resolutionScale = 1.0f;
    bool enabled = true;
    bool doubleSided = false;
};

class BUILD_ENGINE_API BuildMirrorSystem final : public BuildModule
{
public:
    bool AddSurface(std::int32_t wallIndex, std::uint64_t &surfaceId,
                    float reflectivity = 1.0f, float resolutionScale = 1.0f,
                    bool doubleSided = false);
    bool RemoveSurface(std::uint64_t surfaceId) noexcept;
    bool SetEnabled(std::uint64_t surfaceId, bool enabled) noexcept;
    bool SetReflectivity(std::uint64_t surfaceId, float reflectivity) noexcept;
    bool SetResolutionScale(std::uint64_t surfaceId, float resolutionScale) noexcept;
    void Clear() noexcept;

    const std::vector<BuildMirrorSurface> &GetSurfaces() const noexcept;
    const BuildMirrorSurface *FindSurface(std::uint64_t surfaceId) const noexcept;
    bool IsMirrorWall(std::int32_t wallIndex) const noexcept;

private:
    std::vector<BuildMirrorSurface> surfaces_;
    std::uint64_t nextSurfaceId_ = 1;
};
