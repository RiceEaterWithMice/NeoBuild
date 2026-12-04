/**
 * @file BuildMirrorSystem.h
 * @brief Finds and updates the mirror surfaces used while drawing the world.
 */
#pragma once

#include "BuildExport.h"

#include "BuildModule.h"

#include <cstdint>
#include <vector>

/**
 * @brief Stores the build mirror surface data used by this part of NeoBuild.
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
 * @brief Finds and updates the mirror surfaces used while drawing the world.
 */
class BUILD_ENGINE_API BuildMirrorSystem final : public BuildModule
{
public:
    /**
     * @brief Adds surface to the collection managed by this object.
     * @param wallIndex The wall index value used by this operation.
     * @param surfaceId The surface id value used by this operation.
     * @param reflectivity The reflectivity value used by this operation.
     * @param resolutionScale The resolution scale value used by this operation.
     * @param doubleSided The double sided value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool AddSurface(std::int32_t wallIndex, std::uint64_t &surfaceId,
                    float reflectivity = 1.0f, float resolutionScale = 1.0f,
                    bool doubleSided = false);
    /**
     * @brief Removes surface from the collection managed by this object.
     * @param surfaceId The surface id value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RemoveSurface(std::uint64_t surfaceId) noexcept;
    /**
     * @brief Sets the enabled to the value supplied by the caller.
     * @param surfaceId The surface id value used by this operation.
     * @param enabled The enabled value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetEnabled(std::uint64_t surfaceId, bool enabled) noexcept;
    /**
     * @brief Sets the reflectivity to the value supplied by the caller.
     * @param surfaceId The surface id value used by this operation.
     * @param reflectivity The reflectivity value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetReflectivity(std::uint64_t surfaceId, float reflectivity) noexcept;
    /**
     * @brief Sets the resolution scale to the value supplied by the caller.
     * @param surfaceId The surface id value used by this operation.
     * @param resolutionScale The resolution scale value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetResolutionScale(std::uint64_t surfaceId, float resolutionScale) noexcept;
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;

    /**
     * @brief Returns the current surfaces.
     * @return Reference to the current surfaces.
     */
    const std::vector<BuildMirrorSurface> &GetSurfaces() const noexcept;
    /**
     * @brief Finds surface using the supplied value.
     * @param surfaceId The surface id value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildMirrorSurface *FindSurface(std::uint64_t surfaceId) const noexcept;
    /**
     * @brief Checks whether mirror wall is true.
     * @param wallIndex The wall index value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsMirrorWall(std::int32_t wallIndex) const noexcept;

private:
    std::vector<BuildMirrorSurface> surfaces_;
    std::uint64_t nextSurfaceId_ = 1;
};
