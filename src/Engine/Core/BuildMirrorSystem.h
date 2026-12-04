/**
 * @file BuildMirrorSystem.h
 * @brief Defines the mirror surfaces that the renderer reflects across tagged map walls.
 */
#pragma once

#include "BuildExport.h"

#include "BuildModule.h"

#include <cstdint>
#include <vector>

/**
 * @brief Stores the wall used as a mirror and the reflectivity and resolution settings for its surface.
 */

struct BuildMirrorSurface
{
    std::uint64_t id = 0;
    std::int32_t wall = -1;
    float reflectivity = 1.0f;
    float resolutionScale = 1.0f;
    bool enabled = true;
    bool doubleSided = false;
};

/**
 * @brief Tracks mirror-tagged walls and supplies the renderer with their reflection settings.
 */

class BUILD_ENGINE_API BuildMirrorSystem final : public BuildModule
{
public:
    /**
     * @brief Registers a mirror wall and returns the ID used to update its reflection settings.
     * @return true when the operation succeeds; otherwise false.
     */

    bool AddSurface(std::int32_t wallIndex, std::uint64_t &surfaceId,
                    float reflectivity = 1.0f, float resolutionScale = 1.0f,
                    bool doubleSided = false);
    /**
     * @brief Removes a mirror surface from the renderer's active list.
     * @return true when the operation succeeds; otherwise false.
     */

    bool RemoveSurface(std::uint64_t surfaceId) noexcept;
    /**
     * @brief Turns one mirror surface on or off.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetEnabled(std::uint64_t surfaceId, bool enabled) noexcept;
    /**
     * @brief Sets how strongly the mirror surface reflects the rendered scene.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetReflectivity(std::uint64_t surfaceId, float reflectivity) noexcept;
    /**
     * @brief Sets the texture scale used when rendering a mirror surface.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetResolutionScale(std::uint64_t surfaceId, float resolutionScale) noexcept;
    void Clear() noexcept;

    const std::vector<BuildMirrorSurface> &GetSurfaces() const noexcept;
    const BuildMirrorSurface *FindSurface(std::uint64_t surfaceId) const noexcept;
    bool IsMirrorWall(std::int32_t wallIndex) const noexcept;

private:
    std::vector<BuildMirrorSurface> surfaces_;
    std::uint64_t nextSurfaceId_ = 1;
};
