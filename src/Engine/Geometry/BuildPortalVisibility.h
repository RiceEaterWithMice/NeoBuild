/**
 * @file BuildPortalVisibility.h
 * @brief Defines the sector traversal that finds walls visible from a camera.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

/**
 * @brief Stores a horizontal screen interval that remains visible through a sector portal.
 */

struct BuildPortalInterval
{
    std::int32_t top = 0;
    std::int32_t bottom = 0;
};

/**
 * @brief Stores the visible intervals for one column of the rendered view.
 */

struct BuildPortalColumn
{
    std::vector<BuildPortalInterval> intervals;
};

/**
 * @brief Tracks whether a sector has been visited and which wall spans remain visible.
 */

struct BuildPortalSectorState
{
    bool visible = false;
    std::vector<BuildPortalColumn> columns;
};

/**
 * @brief Stores the screen rectangle used to clip drawing to a visible sector region.
 */

struct BuildPortalScissor
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
};

// Build-style per-column portal visibility. Each column can contain multiple
// disjoint vertical intervals, so overlapping entrances do not accidentally
// widen a portal into the space between two openings.
/**
 * @brief Traverses connected sectors from the camera and records the visible wall spans and clip rectangles.
 */

class BUILD_ENGINE_API BuildPortalVisibility final : public BuildModule
{
public:
    /**
     * @brief Connects portal visibility to the world geometry used by the renderer.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases the visibility buffers and cached portal traversal data.
     */

    void Shutdown() noexcept override;

    /**
     * @brief Finds the sectors and wall spans visible from the supplied camera.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Scan(const BuildCamera &camera, const BuildViewport &viewport);
    // Makes every map sector available to editor rendering without portal culling.
    /**
     * @brief Builds visibility data for every sector so the editor can draw the whole map.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ScanAll(const BuildViewport &viewport);
    const std::vector<BuildPortalSectorState> &GetSectorStates() const noexcept;
    const BuildPortalSectorState *GetSectorState(std::size_t sector) const noexcept;
    const std::vector<BuildPortalScissor> &GetScissorRectangles(std::size_t sector) const noexcept;

private:
    static bool AddInterval(BuildPortalColumn &column, BuildPortalInterval interval);
    bool ProjectPortal(std::size_t sector, const BuildWall &wall,
                       const BuildCamera &camera, const BuildViewport &viewport,
                       double nearPlane, std::int32_t &x0, std::int32_t &x1,
                       std::array<double, 4> &currentCeiling,
                       std::array<double, 4> &currentFloor,
                       std::array<double, 4> &nextCeiling,
                       std::array<double, 4> &nextFloor) const;
    bool IsPortalCloseToCamera(const BuildWall &wall, const BuildCamera &camera) const noexcept;
    void BuildScissorRectangles();

    std::vector<BuildPortalSectorState> sectorStates_;
    std::vector<std::vector<BuildPortalScissor>> scissorRectangles_;
    std::uint32_t scannedWidth_ = 0;
    std::uint32_t scannedHeight_ = 0;
};
