/**
 * @file BuildPortalVisibility.h
 * @brief Finds the walls and sectors visible from the current camera.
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
 * @brief Stores the build portal interval data used by this part of NeoBuild.
 */
struct BuildPortalInterval
{
    std::int32_t top = 0;
    std::int32_t bottom = 0;
};

/**
 * @brief Stores the build portal column data used by this part of NeoBuild.
 */
struct BuildPortalColumn
{
    std::vector<BuildPortalInterval> intervals;
};

/**
 * @brief Stores the build portal sector state data used by this part of NeoBuild.
 */
struct BuildPortalSectorState
{
    bool visible = false;
    std::vector<BuildPortalColumn> columns;
};

/**
 * @brief Stores the build portal scissor data used by this part of NeoBuild.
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
 * @brief Finds the walls and sectors visible from the current camera.
 */
class BUILD_ENGINE_API BuildPortalVisibility final : public BuildModule
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports The imports value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Handles scan for this object.
     * @param camera Camera state to read or update.
     * @param viewport The viewport value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Scan(const BuildCamera &camera, const BuildViewport &viewport);
    // Makes every map sector available to editor rendering without portal culling.
    /**
     * @brief Handles scan all for this object.
     * @param viewport The viewport value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ScanAll(const BuildViewport &viewport);
    /**
     * @brief Returns the current sector states.
     * @return Reference to the current sector states.
     */
    const std::vector<BuildPortalSectorState> &GetSectorStates() const noexcept;
    /**
     * @brief Returns the current sector state.
     * @param sector Map sector used by this query.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildPortalSectorState *GetSectorState(std::size_t sector) const noexcept;
    /**
     * @brief Returns the current scissor rectangles.
     * @param sector Map sector used by this query.
     * @return Reference to the current scissor rectangles.
     */
    const std::vector<BuildPortalScissor> &GetScissorRectangles(std::size_t sector) const noexcept;

private:
    /**
     * @brief Handles add interval for this object.
     * @param column The column value used by this operation.
     * @param interval The interval value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool AddInterval(BuildPortalColumn &column, BuildPortalInterval interval);
    /**
     * @brief Handles project portal for this object.
     * @param sector Map sector used by this query.
     * @param wall Wall being checked or updated.
     * @param camera Camera state to read or update.
     * @param viewport The viewport value used by this operation.
     * @param nearPlane The near plane value used by this operation.
     * @param x0 The x0 value used by this operation.
     * @param x1 The x1 value used by this operation.
     * @param currentCeiling The current ceiling value used by this operation.
     * @param currentFloor The current floor value used by this operation.
     * @param nextCeiling The next ceiling value used by this operation.
     * @param nextFloor The next floor value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ProjectPortal(std::size_t sector, const BuildWall &wall,
                       const BuildCamera &camera, const BuildViewport &viewport,
                       double nearPlane, std::int32_t &x0, std::int32_t &x1,
                       std::array<double, 4> &currentCeiling,
                       std::array<double, 4> &currentFloor,
                       std::array<double, 4> &nextCeiling,
                       std::array<double, 4> &nextFloor) const;
    /**
     * @brief Checks whether portal close to camera is true.
     * @param wall Wall being checked or updated.
     * @param camera Camera state to read or update.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPortalCloseToCamera(const BuildWall &wall, const BuildCamera &camera) const noexcept;
    /**
     * @brief Handles build scissor rectangles for this object.
     */
    void BuildScissorRectangles();

    std::vector<BuildPortalSectorState> sectorStates_;
    std::vector<std::vector<BuildPortalScissor>> scissorRectangles_;
    std::uint32_t scannedWidth_ = 0;
    std::uint32_t scannedHeight_ = 0;
};
