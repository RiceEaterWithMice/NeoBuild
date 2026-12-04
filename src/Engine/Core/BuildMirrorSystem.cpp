/**
 * @file BuildMirrorSystem.cpp
 * @brief Finds and updates mirror surfaces used while drawing the world.
 */
#include "BuildMirrorSystem.h"

#include "BuildWorld.h"
#include "../Geometry/BuildGeometry.h"

#include <algorithm>
#include <cmath>
#include <limits>

bool BuildMirrorSystem::AddSurface(std::int32_t wallIndex, std::uint64_t &surfaceId,
                                   float reflectivity, float resolutionScale,
                                   bool doubleSided)
{
    if (!imports_ || !imports_->world || !imports_->geometry || wallIndex < 0 ||
        static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size() ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param reflectivity The reflectivity value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(reflectivity) || !std::isfinite(resolutionScale))
        return false;

    const BuildWall &wall = imports_->world->walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= imports_->world->walls.size() ||
        wall.point2 == static_cast<std::uint32_t>(wallIndex) ||
        /**
         * @brief Finds sector of wall using the supplied value.
         * @param wallIndex The wall index value used by this operation.
         * @return The find sector of wall value.
         */
        imports_->geometry->FindSectorOfWall(wallIndex) < 0)
        return false;
    const BuildWall &next = imports_->world->walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    if (dx * dx + dy * dy <= 1.0e-12) return false;
    if (std::any_of(surfaces_.begin(), surfaces_.end(),
        [wallIndex](const BuildMirrorSurface &surface) { return surface.wall == wallIndex; }))
        return false;
    if (nextSurfaceId_ == 0 || nextSurfaceId_ == std::numeric_limits<std::uint64_t>::max())
        return false;

    BuildMirrorSurface surface;
    surface.id = nextSurfaceId_++;
    surface.wall = wallIndex;
    surface.reflectivity = std::clamp(reflectivity, 0.0f, 1.0f);
    surface.resolutionScale = std::clamp(resolutionScale, 0.25f, 1.0f);
    surface.doubleSided = doubleSided;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param surface The surface value used by this operation.
     * @return The push_back value.
     */
    surfaces_.push_back(surface);
    surfaceId = surface.id;
    return true;
}

bool BuildMirrorSystem::RemoveSurface(std::uint64_t surfaceId) noexcept
{
    const auto found = std::find_if(surfaces_.begin(), surfaces_.end(),
        [surfaceId](const BuildMirrorSurface &surface) { return surface.id == surfaceId; });
    if (found == surfaces_.end()) return false;
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param found The found value used by this operation.
     * @return The erase value.
     */
    surfaces_.erase(found);
    return true;
}

bool BuildMirrorSystem::SetEnabled(std::uint64_t surfaceId, bool enabled) noexcept
{
    const auto found = std::find_if(surfaces_.begin(), surfaces_.end(),
        [surfaceId](const BuildMirrorSurface &surface) { return surface.id == surfaceId; });
    if (found == surfaces_.end()) return false;
    found->enabled = enabled;
    return true;
}

bool BuildMirrorSystem::SetReflectivity(std::uint64_t surfaceId, float reflectivity) noexcept
{
    if (!std::isfinite(reflectivity)) return false;
    const auto found = std::find_if(surfaces_.begin(), surfaces_.end(),
        [surfaceId](const BuildMirrorSurface &surface) { return surface.id == surfaceId; });
    if (found == surfaces_.end()) return false;
    found->reflectivity = std::clamp(reflectivity, 0.0f, 1.0f);
    return true;
}

bool BuildMirrorSystem::SetResolutionScale(std::uint64_t surfaceId, float resolutionScale) noexcept
{
    if (!std::isfinite(resolutionScale)) return false;
    const auto found = std::find_if(surfaces_.begin(), surfaces_.end(),
        [surfaceId](const BuildMirrorSurface &surface) { return surface.id == surfaceId; });
    if (found == surfaces_.end()) return false;
    found->resolutionScale = std::clamp(resolutionScale, 0.25f, 1.0f);
    return true;
}

void BuildMirrorSystem::Clear() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    surfaces_.clear();
}

/**
 * @brief Returns the current surfaces.
 * @return The get surfaces value.
 */
const std::vector<BuildMirrorSurface> &BuildMirrorSystem::GetSurfaces() const noexcept
{
    return surfaces_;
}

/**
 * @brief Finds surface using the supplied value.
 * @param surfaceId The surface id value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const BuildMirrorSurface *BuildMirrorSystem::FindSurface(std::uint64_t surfaceId) const noexcept
{
    const auto found = std::find_if(surfaces_.begin(), surfaces_.end(),
        [surfaceId](const BuildMirrorSurface &surface) { return surface.id == surfaceId; });
    return found == surfaces_.end() ? nullptr : &*found;
}

bool BuildMirrorSystem::IsMirrorWall(std::int32_t wallIndex) const noexcept
{
    return std::any_of(surfaces_.begin(), surfaces_.end(),
        [wallIndex](const BuildMirrorSurface &surface)
        {
            return surface.enabled && surface.wall == wallIndex;
        });
}
