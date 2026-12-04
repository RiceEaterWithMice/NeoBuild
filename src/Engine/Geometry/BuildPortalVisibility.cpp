/**
 * @file BuildPortalVisibility.cpp
 * @brief Finds the walls and sectors visible from the current camera.
 */
#include "BuildPortalVisibility.h"

#include "BuildGeometry.h"
#include "../Core/BuildWorld.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <utility>

static constexpr double BuildPortalPi = 3.1415926535897932384626433832795;
static constexpr double BuildPortalZScale = 1.0 / 16.0;
static constexpr double BuildPortalNearDistance = 64.0;

/**
 * @brief Handles build portal lerp for this part of NeoBuild.
 * @param first The first value used by this operation.
 * @param second The second value used by this operation.
 * @param amount Amount to apply.
 * @return The build portal lerp value.
 */
static double BuildPortalLerp(double first, double second, double amount) noexcept
{
    return first + (second - first) * amount;
}

/**
 * @brief Handles build portal clamp screen top for this part of NeoBuild.
 * @param value Value to set or check.
 * @param height Height in pixels.
 * @return The build portal clamp screen top value.
 */
static std::int32_t BuildPortalClampScreenTop(double value, std::uint32_t height) noexcept
{
    return static_cast<std::int32_t>(std::clamp(
        std::floor(value), 0.0, static_cast<double>(height)));
}

/**
 * @brief Handles build portal clamp screen bottom for this part of NeoBuild.
 * @param value Value to set or check.
 * @param height Height in pixels.
 * @return The build portal clamp screen bottom value.
 */
static std::int32_t BuildPortalClampScreenBottom(double value, std::uint32_t height) noexcept
{
    return static_cast<std::int32_t>(std::clamp(
        std::ceil(value), 0.0, static_cast<double>(height)));
}

bool BuildPortalVisibility::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    if (!imports.world || !imports.geometry)
    {
        BuildModule::Shutdown();
        return false;
    }
    return true;
}

void BuildPortalVisibility::Shutdown() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    sectorStates_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    scissorRectangles_.clear();
    scannedWidth_ = 0;
    scannedHeight_ = 0;
    BuildModule::Shutdown();
}

bool BuildPortalVisibility::AddInterval(BuildPortalColumn &column,
                                        BuildPortalInterval interval)
{
    if (interval.bottom <= interval.top) return false;

    std::vector<BuildPortalInterval> &intervals = column.intervals;
    auto first = std::lower_bound(intervals.begin(), intervals.end(), interval.top,
        [](const BuildPortalInterval &current, std::int32_t top)
        {
            return current.bottom < top;
        });

    if (first != intervals.end() && first->top <= interval.top &&
        first->bottom >= interval.bottom)
        return false;

    std::int32_t mergedTop = interval.top;
    std::int32_t mergedBottom = interval.bottom;
    auto last = first;
    while (last != intervals.end() && last->top <= mergedBottom)
    {
        mergedTop = std::min(mergedTop, last->top);
        mergedBottom = std::max(mergedBottom, last->bottom);
        ++last;
    }

    if (first == last)
    {
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @param first The first value used by this operation.
         * @return The insert value.
         */
        intervals.insert(first, { mergedTop, mergedBottom });
    } else
    {
        *first = { mergedTop, mergedBottom };
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @param last The last value used by this operation.
         * @return The erase value.
         */
        intervals.erase(first + 1, last);
    }
    return true;
}

bool BuildPortalVisibility::IsPortalCloseToCamera(const BuildWall &wall,
                                                  const BuildCamera &camera) const noexcept
{
    if (!imports_ || !imports_->world || wall.point2 >= imports_->world->walls.size()) return false;
    const BuildWall &next = imports_->world->walls[wall.point2];
    const double x0 = static_cast<double>(wall.x) - camera.position.x;
    const double y0 = static_cast<double>(wall.y) - camera.position.y;
    const double x1 = static_cast<double>(next.x) - camera.position.x;
    const double y1 = static_cast<double>(next.y) - camera.position.y;
    const double dx = x1 - x0;
    const double dy = y1 - y0;
    const double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared <= 1.0) return false;

    const double projection = -(x0 * dx + y0 * dy) / lengthSquared;
    if (projection < -0.25 || projection > 1.25) return false;
    const double cross = x0 * y1 - x1 * y0;
    return cross * cross <= lengthSquared * BuildPortalNearDistance * BuildPortalNearDistance;
}

bool BuildPortalVisibility::ProjectPortal(
    std::size_t sectorIndex, const BuildWall &wall, const BuildCamera &camera,
    const BuildViewport &viewport, double nearPlane, std::int32_t &x0,
    std::int32_t &x1, std::array<double, 4> &currentCeiling,
    std::array<double, 4> &currentFloor, std::array<double, 4> &nextCeiling,
    std::array<double, 4> &nextFloor) const
{
    if (!imports_ || !imports_->world || !imports_->geometry ||
        sectorIndex >= imports_->world->sectors.size() || wall.point2 >= imports_->world->walls.size() ||
        wall.nextSector < 0 || static_cast<std::size_t>(wall.nextSector) >= imports_->world->sectors.size())
        return false;

    const BuildWorld &world = *imports_->world;
    const BuildWall &nextWall = world.walls[wall.point2];
    const double angle = static_cast<double>(camera.angle & 2047) * (2.0 * BuildPortalPi / 2048.0);
    const double cosine = std::cos(angle);
    const double sine = std::sin(angle);

    const auto toView = [&](double x, double y)
    {
        const double dx = x - camera.position.x;
        const double dy = y - camera.position.y;
        return BuildVector2{ dy * cosine - dx * sine, dx * cosine + dy * sine };
    };

    double mapX0 = wall.x;
    double mapY0 = wall.y;
    double mapX1 = nextWall.x;
    double mapY1 = nextWall.y;
    BuildVector2 view0 = toView(mapX0, mapY0);
    BuildVector2 view1 = toView(mapX1, mapY1);
    if (view0.y <= nearPlane && view1.y <= nearPlane) return false;

    if (view0.y <= nearPlane)
    {
        const double amount = (nearPlane - view0.y) / (view1.y - view0.y);
        mapX0 = BuildPortalLerp(mapX0, mapX1, amount);
        mapY0 = BuildPortalLerp(mapY0, mapY1, amount);
        view0.x = BuildPortalLerp(view0.x, view1.x, amount);
        view0.y = nearPlane;
    }
    if (view1.y <= nearPlane)
    {
        const double amount = (nearPlane - view1.y) / (view0.y - view1.y);
        mapX1 = BuildPortalLerp(mapX1, mapX0, amount);
        mapY1 = BuildPortalLerp(mapY1, mapY0, amount);
        view1.x = BuildPortalLerp(view1.x, view0.x, amount);
        view1.y = nearPlane;
    }

    const double horizontalFov = std::clamp(camera.fieldOfView, 30.0, 140.0) *
        (BuildPortalPi / 180.0);
    const double aspect = viewport.aspect > 0.0
        ? viewport.aspect
        : static_cast<double>(viewport.width) / std::max(1u, viewport.height);
    const double verticalFov = 2.0 * std::atan(std::tan(horizontalFov * 0.5) / aspect);
    const double focalX = static_cast<double>(viewport.width) /
        (2.0 * std::tan(horizontalFov * 0.5));
    const double focalY = static_cast<double>(viewport.height) /
        (2.0 * std::tan(verticalFov * 0.5));
    const double centerX = static_cast<double>(viewport.width) * 0.5;
    double screenX0 = centerX + view0.x * focalX / view0.y;
    double screenX1 = centerX + view1.x * focalX / view1.y;
    const bool reverse = screenX1 < screenX0;
    if (std::abs(screenX1 - screenX0) < 1.0e-6) return false;
    if (reverse)
    {
        std::swap(view0, view1);
        std::swap(mapX0, mapX1);
        std::swap(mapY0, mapY1);
        std::swap(screenX0, screenX1);
    }

    const double horizon = static_cast<double>(camera.horizon) *
        static_cast<double>(viewport.height) / 200.0;
    const auto projectY = [&](double z, double depth)
    {
        const double relativeZ = (z - camera.position.z) * BuildPortalZScale;
        return horizon + relativeZ * focalY / std::max(1.0, depth);
    };

    x0 = static_cast<std::int32_t>(std::floor(screenX0));
    x1 = static_cast<std::int32_t>(std::ceil(screenX1));
    if (x1 < 0 || x0 >= static_cast<std::int32_t>(viewport.width) || x1 <= x0)
        return false;

    const std::int32_t x0Clamped = std::max(0, x0);
    const std::int32_t x1Clamped = std::min(static_cast<std::int32_t>(viewport.width) - 1, x1);
    // The near-plane intersection is fractional. Keep it fractional when
    // evaluating sloped surfaces so the portal edge matches the rendered wall.
    const double currentCeiling0 = imports_->geometry->GetCeilingZ(
        static_cast<std::int32_t>(sectorIndex), mapX0, mapY0);
    const double currentCeiling1 = imports_->geometry->GetCeilingZ(
        static_cast<std::int32_t>(sectorIndex), mapX1, mapY1);
    const double currentFloor0 = imports_->geometry->GetFloorZ(
        static_cast<std::int32_t>(sectorIndex), mapX0, mapY0);
    const double currentFloor1 = imports_->geometry->GetFloorZ(
        static_cast<std::int32_t>(sectorIndex), mapX1, mapY1);
    const double neighborCeiling0 = imports_->geometry->GetCeilingZ(
        wall.nextSector, mapX0, mapY0);
    const double neighborCeiling1 = imports_->geometry->GetCeilingZ(
        wall.nextSector, mapX1, mapY1);
    const double neighborFloor0 = imports_->geometry->GetFloorZ(
        wall.nextSector, mapX0, mapY0);
    const double neighborFloor1 = imports_->geometry->GetFloorZ(
        wall.nextSector, mapX1, mapY1);

    currentCeiling = { projectY(currentCeiling0, view0.y), projectY(currentCeiling1, view1.y),
                       screenX0, screenX1 };
    currentFloor = { projectY(currentFloor0, view0.y), projectY(currentFloor1, view1.y),
                     screenX0, screenX1 };
    nextCeiling = { projectY(neighborCeiling0, view0.y), projectY(neighborCeiling1, view1.y),
                    screenX0, screenX1 };
    nextFloor = { projectY(neighborFloor0, view0.y), projectY(neighborFloor1, view1.y),
                  screenX0, screenX1 };
    x0 = x0Clamped;
    x1 = x1Clamped;
    return true;
}

bool BuildPortalVisibility::ScanAll(const BuildViewport &viewport)
{
    if (!imports_ || !imports_->world || viewport.width == 0 || viewport.height == 0)
        return false;

    scannedWidth_ = viewport.width;
    scannedHeight_ = viewport.height;
    const BuildPortalScissor fullViewport{
        0, 0, static_cast<std::int32_t>(viewport.width),
        static_cast<std::int32_t>(viewport.height)
    };
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    sectorStates_.resize(imports_->world->sectors.size());
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    scissorRectangles_.resize(imports_->world->sectors.size());
    for (std::size_t index = 0; index < sectorStates_.size(); ++index)
    {
        BuildPortalSectorState &state = sectorStates_[index];
        state.visible = true;
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        state.columns.clear();
        std::vector<BuildPortalScissor> &rectangles = scissorRectangles_[index];
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        rectangles.clear();
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param fullViewport The full viewport value used by this operation.
         * @return The push_back value.
         */
        rectangles.push_back(fullViewport);
    }
    return true;
}

bool BuildPortalVisibility::Scan(const BuildCamera &camera, const BuildViewport &viewport)
{
    if (!imports_ || !imports_->world || !imports_->geometry ||
        viewport.width == 0 || viewport.height == 0)
        return false;

    const BuildWorld &world = *imports_->world;
    scannedWidth_ = viewport.width;
    scannedHeight_ = viewport.height;
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    sectorStates_.resize(world.sectors.size());
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    scissorRectangles_.resize(world.sectors.size());
    for (BuildPortalSectorState &state : sectorStates_)
    {
        state.visible = false;
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param width Width in pixels.
         * @return The resize value.
         */
        state.columns.resize(viewport.width);
        for (BuildPortalColumn &column : state.columns)
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            column.intervals.clear();
    }
    for (auto &rectangles : scissorRectangles_)
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        rectangles.clear();

    std::int32_t startSector = camera.sector;
    if (startSector < 0 || static_cast<std::size_t>(startSector) >= world.sectors.size())
        startSector = imports_->geometry->FindSector({ camera.position.x, camera.position.y });
    const BuildPortalInterval fullScreen{ 0, static_cast<std::int32_t>(viewport.height) };
    if (startSector < 0 || static_cast<std::size_t>(startSector) >= world.sectors.size())
    {
        for (BuildPortalSectorState &state : sectorStates_)
        {
            state.visible = true;
            for (BuildPortalColumn &column : state.columns)
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param fullScreen The full screen value used by this operation.
                 * @return The push_back value.
                 */
                column.intervals.push_back(fullScreen);
        }
        /**
         * @brief Handles build scissor rectangles for this part of NeoBuild.
         * @return The build scissor rectangles value.
         */
        BuildScissorRectangles();
        return true;
    }

    for (BuildPortalColumn &column : sectorStates_[static_cast<std::size_t>(startSector)].columns)
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param fullScreen The full screen value used by this operation.
         * @return The push_back value.
         */
        column.intervals.push_back(fullScreen);
    sectorStates_[static_cast<std::size_t>(startSector)].visible = true;

    std::deque<std::int32_t> queue;
    /**
     * @brief Handles queued for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> queued(world.sectors.size(), false);
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param startSector The start sector value used by this operation.
     * @return The push_back value.
     */
    queue.push_back(startSector);
    queued[static_cast<std::size_t>(startSector)] = true;

    const double nearPlane = BuildPortalNearDistance;
    std::size_t iterations = 0;
    const std::size_t iterationLimit = std::max<std::size_t>(world.sectors.size() * 16u, 1024u);
    while (!queue.empty() && iterations++ < iterationLimit)
    {
        const std::int32_t sectorIndex = queue.front();
        /**
         * @brief Handles pop_front for this part of NeoBuild.
         * @return The pop_front value.
         */
        queue.pop_front();
        queued[static_cast<std::size_t>(sectorIndex)] = false;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (end > world.walls.size()) continue;
        const BuildPortalSectorState &parent = sectorStates_[static_cast<std::size_t>(sectorIndex)];

        for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.nextSector < 0 || static_cast<std::size_t>(wall.nextSector) >= world.sectors.size() ||
                wall.point2 >= world.walls.size())
                continue;
            const std::size_t nextWallIndex = wall.nextWall >= 0 &&
                static_cast<std::size_t>(wall.nextWall) < world.walls.size()
                ? static_cast<std::size_t>(wall.nextWall) : 0u;
            const bool maskedPair = (wall.flags & 16u) != 0 ||
                (wall.nextWall >= 0 && static_cast<std::size_t>(wall.nextWall) < world.walls.size() &&
                 (world.walls[nextWallIndex].flags & 16u) != 0);
            if ((wall.flags & 32u) != 0 && !maskedPair) continue;

            BuildPortalSectorState &child = sectorStates_[static_cast<std::size_t>(wall.nextSector)];
            bool changed = false;
            if (IsPortalCloseToCamera(wall, camera))
            {
                for (std::size_t x = 0; x < parent.columns.size(); ++x)
                    for (const BuildPortalInterval &interval : parent.columns[x].intervals)
                        changed = AddInterval(child.columns[x], interval) || changed;
            }
            else
            {
                std::int32_t x0 = 0;
                std::int32_t x1 = -1;
                std::array<double, 4> currentCeiling{};
                std::array<double, 4> currentFloor{};
                std::array<double, 4> nextCeiling{};
                std::array<double, 4> nextFloor{};
                if (!ProjectPortal(static_cast<std::size_t>(sectorIndex), wall, camera, viewport,
                                   nearPlane, x0, x1, currentCeiling, currentFloor,
                                   nextCeiling, nextFloor))
                    continue;

                for (std::int32_t x = x0; x <= x1; ++x)
                {
                    const double amount = (static_cast<double>(x) - currentCeiling[2]) /
                        (currentCeiling[3] - currentCeiling[2]);
                    // Keep the portal clip conservative so fractional edge pixels
                    // are not discarded as the camera moves.
                    const std::int32_t top = BuildPortalClampScreenTop(std::max(
                        /**
                         * @brief Handles build portal lerp for this part of NeoBuild.
                         * @param currentCeiling The current ceiling value used by this operation.
                         * @param currentCeiling The current ceiling value used by this operation.
                         * @param amount Amount to apply.
                         * @return The build portal lerp value.
                         */
                        BuildPortalLerp(currentCeiling[0], currentCeiling[1], amount),
                        /**
                         * @brief Handles build portal lerp for this part of NeoBuild.
                         * @param nextCeiling The next ceiling value used by this operation.
                         * @param nextCeiling The next ceiling value used by this operation.
                         * @param amount Amount to apply.
                         * @return The build portal lerp value.
                         */
                        BuildPortalLerp(nextCeiling[0], nextCeiling[1], amount)), viewport.height);
                    const std::int32_t bottom = BuildPortalClampScreenBottom(std::min(
                        /**
                         * @brief Handles build portal lerp for this part of NeoBuild.
                         * @param currentFloor The current floor value used by this operation.
                         * @param currentFloor The current floor value used by this operation.
                         * @param amount Amount to apply.
                         * @return The build portal lerp value.
                         */
                        BuildPortalLerp(currentFloor[0], currentFloor[1], amount),
                        /**
                         * @brief Handles build portal lerp for this part of NeoBuild.
                         * @param nextFloor The next floor value used by this operation.
                         * @param nextFloor The next floor value used by this operation.
                         * @param amount Amount to apply.
                         * @return The build portal lerp value.
                         */
                        BuildPortalLerp(nextFloor[0], nextFloor[1], amount)), viewport.height);
                    if (bottom <= top) continue;
                    for (const BuildPortalInterval &parentInterval :
                         parent.columns[static_cast<std::size_t>(x)].intervals)
                    {
                        const BuildPortalInterval opening{
                            std::max(top, parentInterval.top),
                            std::min(bottom, parentInterval.bottom)
                        };
                        changed = AddInterval(child.columns[static_cast<std::size_t>(x)], opening) || changed;
                    }
                }
            }

            if (changed)
            {
                child.visible = true;
                if (!queued[static_cast<std::size_t>(wall.nextSector)])
                {
                    /**
                     * @brief Handles push_back for this part of NeoBuild.
                     * @param nextSector The next sector value used by this operation.
                     * @return The push_back value.
                     */
                    queue.push_back(wall.nextSector);
                    queued[static_cast<std::size_t>(wall.nextSector)] = true;
                }
            }
        }
    }

    /**
     * @brief Handles build scissor rectangles for this part of NeoBuild.
     * @return The build scissor rectangles value.
     */
    BuildScissorRectangles();
    return true;
}

void BuildPortalVisibility::BuildScissorRectangles()
{
    /**
     * @brief Stores or manages the active rectangle data used by this part of the project.
     */
    struct ActiveRectangle
    {
        std::int32_t top = 0;
        std::int32_t bottom = 0;
        std::int32_t startX = 0;
    };

    const std::vector<BuildPortalInterval> empty;
    std::vector<ActiveRectangle> active;
    std::vector<ActiveRectangle> next;

    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    scissorRectangles_.resize(sectorStates_.size());
    for (std::size_t sector = 0; sector < sectorStates_.size(); ++sector)
    {
        const auto &columns = sectorStates_[sector].columns;
        auto &rectangles = scissorRectangles_[sector];
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        rectangles.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        active.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        next.clear();

        for (std::int32_t x = 0; x <= static_cast<std::int32_t>(scannedWidth_); ++x)
        {
            const auto &current = x < static_cast<std::int32_t>(scannedWidth_)
                ? columns[static_cast<std::size_t>(x)].intervals : empty;
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            next.clear();
            /**
             * @brief Handles reserve for this part of NeoBuild.
             * @return The reserve value.
             */
            next.reserve(active.size() + current.size());

            std::size_t activeIndex = 0;
            std::size_t currentIndex = 0;
            while (activeIndex < active.size() || currentIndex < current.size())
            {
                const bool takeActive = currentIndex >= current.size() ||
                    (activeIndex < active.size() &&
                     (active[activeIndex].top < current[currentIndex].top ||
                      (active[activeIndex].top == current[currentIndex].top &&
                       active[activeIndex].bottom < current[currentIndex].bottom)));
                const bool takeCurrent = activeIndex >= active.size() ||
                    (currentIndex < current.size() &&
                     (current[currentIndex].top < active[activeIndex].top ||
                      (current[currentIndex].top == active[activeIndex].top &&
                       current[currentIndex].bottom < active[activeIndex].bottom)));

                if (takeActive)
                {
                    const ActiveRectangle &finished = active[activeIndex++];
                    const std::int32_t width = x - finished.startX;
                    const std::int32_t height = finished.bottom - finished.top;
                    if (width > 0 && height > 0)
                        /**
                         * @brief Handles push_back for this part of NeoBuild.
                         * @return The push_back value.
                         */
                        rectangles.push_back({ finished.startX, finished.top, width, height });
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @param takeCurrent The take current value used by this operation.
                 * @return The if value.
                 */
                } else if (takeCurrent)
                {
                    const BuildPortalInterval &interval = current[currentIndex++];
                    /**
                     * @brief Handles push_back for this part of NeoBuild.
                     * @return The push_back value.
                     */
                    next.push_back({ interval.top, interval.bottom, x });
                } else
                {
                    /**
                     * @brief Handles push_back for this part of NeoBuild.
                     * @param active The active value used by this operation.
                     * @return The push_back value.
                     */
                    next.push_back(active[activeIndex++]);
                    ++currentIndex;
                }
            }
            /**
             * @brief Handles swap for this part of NeoBuild.
             * @param next The next value used by this operation.
             * @return The swap value.
             */
            active.swap(next);
        }
    }
}

/**
 * @brief Returns the current sector states.
 * @return The get sector states value.
 */
const std::vector<BuildPortalSectorState> &BuildPortalVisibility::GetSectorStates() const noexcept
{
    return sectorStates_;
}

/**
 * @brief Returns the current sector state.
 * @param sector Map sector used by this query.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const BuildPortalSectorState *BuildPortalVisibility::GetSectorState(std::size_t sector) const noexcept
{
    return sector < sectorStates_.size() ? &sectorStates_[sector] : nullptr;
}

/**
 * @brief Returns the current scissor rectangles.
 * @param sector Map sector used by this query.
 * @return The get scissor rectangles value.
 */
const std::vector<BuildPortalScissor> &BuildPortalVisibility::GetScissorRectangles(
    std::size_t sector) const noexcept
{
    static const std::vector<BuildPortalScissor> empty;
    return sector < scissorRectangles_.size() ? scissorRectangles_[sector] : empty;
}
