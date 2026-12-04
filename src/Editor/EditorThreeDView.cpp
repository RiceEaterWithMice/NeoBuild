#include "EditorUi.h"
#include "EditorGizmos.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

static constexpr double EditorThreeDPi = 3.14159265358979323846;

class EditorThreeDViewUtilities final
{
public:
    static double DistanceSquaredToSegment(const BuildVector2 &point,
                                            const BuildVector2 &start,
                                            const BuildVector2 &end) noexcept
    {
        const double dx = end.x - start.x;
        const double dy = end.y - start.y;
        const double lengthSquared = dx * dx + dy * dy;
        const double amount = lengthSquared > 1.0e-9
            ? std::clamp(((point.x - start.x) * dx + (point.y - start.y) * dy) /
                lengthSquared, 0.0, 1.0) : 0.0;
        const double nearestX = start.x + dx * amount;
        const double nearestY = start.y + dy * amount;
        const double deltaX = point.x - nearestX;
        const double deltaY = point.y - nearestY;
        return deltaX * deltaX + deltaY * deltaY;
    }

    static bool FindInteriorPoint(const BuildWorld &world, BuildGeometry &geometry,
                                  std::int32_t sectorIndex, BuildVector2 &result,
                                  double &clearanceSquared)
    {
        if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= world.sectors.size())
            return false;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (sector.wallCount < 3 || end > world.walls.size()) return false;

        double minX = world.walls[sector.firstWall].x;
        double maxX = minX;
        double minY = world.walls[sector.firstWall].y;
        double maxY = minY;
        for (std::uint64_t index = sector.firstWall; index < end; ++index)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
            minX = std::min(minX, static_cast<double>(wall.x));
            maxX = std::max(maxX, static_cast<double>(wall.x));
            minY = std::min(minY, static_cast<double>(wall.y));
            maxY = std::max(maxY, static_cast<double>(wall.y));
        }
        if (maxX - minX < 1.0 || maxY - minY < 1.0) return false;

        bool found = false;
        clearanceSquared = -1.0;

        BuildVector2 vertexAverage{};
        for (std::uint64_t index = sector.firstWall; index < end; ++index)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
            vertexAverage.x += wall.x;
            vertexAverage.y += wall.y;
        }
        vertexAverage.x /= static_cast<double>(sector.wallCount);
        vertexAverage.y /= static_cast<double>(sector.wallCount);
        if (geometry.IsInsideSector(sectorIndex, vertexAverage))
        {
            result = vertexAverage;
            found = true;
            clearanceSquared = 0.0;
        }

        const BuildWall &firstWall = world.walls[sector.firstWall];
        for (std::uint64_t index = sector.firstWall + 1; index + 1 < end; ++index)
        {
            const BuildWall &secondWall = world.walls[static_cast<std::size_t>(index)];
            const BuildWall &thirdWall = world.walls[static_cast<std::size_t>(index + 1)];
            const BuildVector2 triangleCenter{
                (static_cast<double>(firstWall.x) + secondWall.x + thirdWall.x) / 3.0,
                (static_cast<double>(firstWall.y) + secondWall.y + thirdWall.y) / 3.0
            };
            if (geometry.IsInsideSector(sectorIndex, triangleCenter) && !found)
            {
                result = triangleCenter;
                found = true;
                clearanceSquared = 0.0;
            }
        }

        constexpr int SampleCount = 72;
        for (int y = 1; y < SampleCount; ++y)
        {
            for (int x = 1; x < SampleCount; ++x)
            {
                const BuildVector2 candidate{
                    minX + (maxX - minX) * static_cast<double>(x) / SampleCount,
                    minY + (maxY - minY) * static_cast<double>(y) / SampleCount
                };
                if (!geometry.IsInsideSector(sectorIndex, candidate)) continue;

                double nearestWallSquared = std::numeric_limits<double>::max();
                for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
                {
                    const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
                    if (wall.point2 >= world.walls.size()) continue;
                    const BuildWall &next = world.walls[wall.point2];
                    nearestWallSquared = std::min(nearestWallSquared,
                        DistanceSquaredToSegment(candidate,
                            { static_cast<double>(wall.x), static_cast<double>(wall.y) },
                            { static_cast<double>(next.x), static_cast<double>(next.y) }));
                }
                if (nearestWallSquared > clearanceSquared)
                {
                    clearanceSquared = nearestWallSquared;
                    result = candidate;
                    found = true;
                }
            }
        }
        return found;
    }

    static bool FindBestInteriorPoint(const BuildWorld &world, BuildGeometry &geometry,
                                      std::int32_t &sector, BuildVector2 &position)
    {
        double bestClearanceSquared = -1.0;
        bool found = false;
        for (std::size_t index = 0; index < world.sectors.size(); ++index)
        {
            BuildVector2 candidate;
            double clearanceSquared = 0.0;
            if (!FindInteriorPoint(world, geometry, static_cast<std::int32_t>(index),
                                   candidate, clearanceSquared))
                continue;
            if (!found || clearanceSquared > bestClearanceSquared)
            {
                found = true;
                bestClearanceSquared = clearanceSquared;
                sector = static_cast<std::int32_t>(index);
                position = candidate;
            }
        }
        return found;
    }

    static bool ClampCameraHeight(BuildGeometry &geometry, BuildCamera &camera) noexcept
    {
        const std::int32_t sector = geometry.FindSector(
            { camera.position.x, camera.position.y }, camera.sector);
        if (sector < 0) return false;
        camera.sector = sector;
        const double ceiling = geometry.GetCeilingZ(
            sector, camera.position.x, camera.position.y);
        const double floor = geometry.GetFloorZ(
            sector, camera.position.x, camera.position.y);
        constexpr double Clearance = 128.0;
        if (floor - ceiling <= Clearance * 2.0)
            camera.position.z = (ceiling + floor) * 0.5;
        else
            camera.position.z = std::clamp(camera.position.z,
                ceiling + Clearance, floor - Clearance);
        return true;
    }

    static bool ConstrainCameraMove(BuildGeometry &geometry, const BuildCamera &start,
                                    BuildCamera &candidate) noexcept
    {
        const std::int32_t startSector = geometry.FindSector(
            { start.position.x, start.position.y }, start.sector);
        if (startSector < 0) return false;

        const BuildVector2 delta{
            candidate.position.x - start.position.x,
            candidate.position.y - start.position.y
        };
        const BuildMoveResult moved = geometry.ClipMove(
            start.position, startSector, delta, 64.0, 128.0, 128.0);
        std::int32_t sector = moved.sector;
        if (sector < 0)
            sector = geometry.FindSector({ moved.position.x, moved.position.y }, startSector);
        if (sector < 0) return false;

        candidate.position.x = moved.position.x;
        candidate.position.y = moved.position.y;
        candidate.sector = sector;
        return ClampCameraHeight(geometry, candidate);
    }

    static std::vector<std::pair<BuildVector2, BuildVector2>> ClipLineToSector(
        const BuildWorld &world, BuildGeometry &geometry, std::int32_t sectorIndex,
        const BuildVector2 &start, const BuildVector2 &end)
    {
        std::vector<std::pair<BuildVector2, BuildVector2>> segments;
        if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= world.sectors.size())
            return segments;

        const BuildSector &sector = world.sectors[static_cast<std::size_t>(sectorIndex)];
        const std::uint64_t endWall = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (sector.wallCount < 3 || endWall > world.walls.size()) return segments;

        const BuildVector2 direction{ end.x - start.x, end.y - start.y };
        const auto cross = [](const BuildVector2 &a, const BuildVector2 &b)
        {
            return a.x * b.y - a.y * b.x;
        };

        std::vector<double> intersections{ 0.0, 1.0 };
        intersections.reserve(static_cast<std::size_t>(sector.wallCount) + 2u);
        constexpr double Epsilon = 1.0e-8;
        for (std::uint64_t wallIndex = sector.firstWall; wallIndex < endWall; ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            const BuildVector2 wallStart{
                static_cast<double>(wall.x), static_cast<double>(wall.y) };
            const BuildVector2 wallDirection{
                static_cast<double>(next.x) - wall.x,
                static_cast<double>(next.y) - wall.y };
            const BuildVector2 offset{
                wallStart.x - start.x, wallStart.y - start.y };
            const double denominator = cross(direction, wallDirection);
            if (std::fabs(denominator) <= Epsilon) continue;

            const double amount = cross(offset, wallDirection) / denominator;
            const double wallAmount = cross(offset, direction) / denominator;
            if (amount > Epsilon && amount < 1.0 - Epsilon &&
                wallAmount >= -Epsilon && wallAmount <= 1.0 + Epsilon)
                intersections.push_back(amount);
        }

        std::sort(intersections.begin(), intersections.end());
        intersections.erase(std::unique(intersections.begin(), intersections.end(),
            [=](double left, double right) { return std::fabs(left - right) <= Epsilon; }),
            intersections.end());

        for (std::size_t index = 1; index < intersections.size(); ++index)
        {
            const double first = intersections[index - 1];
            const double second = intersections[index];
            if (second - first <= Epsilon) continue;
            const double middle = (first + second) * 0.5;
            const BuildVector2 midpoint{
                start.x + direction.x * middle,
                start.y + direction.y * middle
            };
            if (!geometry.IsInsideSector(sectorIndex, midpoint)) continue;

            segments.push_back({
                { start.x + direction.x * first, start.y + direction.y * first },
                { start.x + direction.x * second, start.y + direction.y * second }
            });
        }
        return segments;
    }
};

void EditorUi::SetThreeDMode(bool enabled)
{
    threeDMode_ = enabled;
    if (threeDMode_ && !threeDViewInitialized_)
        InitializeThreeDView();
}

void EditorUi::InitializeThreeDView()
{
    if (threeDViewInitialized_) return;
    BuildWorld &world = doc_.World();
    editorCamera3D_ = world.camera;
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;

    if (geometry && !world.sectors.empty())
    {
        editorCamera3D_.sector = geometry->FindSector(
            { editorCamera3D_.position.x, editorCamera3D_.position.y },
            editorCamera3D_.sector);
        if (editorCamera3D_.sector < 0)
        {
            std::int32_t startSector = -1;
            BuildVector2 startPosition;
            if (EditorThreeDViewUtilities::FindBestInteriorPoint(
                world, *geometry, startSector, startPosition))
            {
                editorCamera3D_.position.x = startPosition.x;
                editorCamera3D_.position.y = startPosition.y;
                editorCamera3D_.sector = startSector;
            }
        }

        if (editorCamera3D_.sector >= 0)
        {
            const double ceiling = geometry->GetCeilingZ(
                editorCamera3D_.sector,
                editorCamera3D_.position.x, editorCamera3D_.position.y);
            const double floor = geometry->GetFloorZ(
                editorCamera3D_.sector,
                editorCamera3D_.position.x, editorCamera3D_.position.y);
            if (editorCamera3D_.position.z <= ceiling ||
                editorCamera3D_.position.z >= floor)
                editorCamera3D_.position.z = (ceiling + floor) * 0.5;
            EditorThreeDViewUtilities::ClampCameraHeight(*geometry, editorCamera3D_);
        }
    }

    editorCamera3D_.horizon = 100;
    editorCamera3D_.fieldOfView = 90.0;
    editorCamera3D_.nearClipPlane = std::clamp(editorCamera3D_.nearClipPlane, 0.001, 1000.0);
    editorCamera3D_.farClipPlane = std::clamp(editorCamera3D_.farClipPlane,
        editorCamera3D_.nearClipPlane + 1.0, 10000000.0);
    threeDViewInitialized_ = true;
}

bool EditorUi::ProjectThreeDLine(double x1, double y1, double z1,
                                  double x2, double y2, double z2,
                                  ImVec2 origin, ImVec2 size,
                                  ImVec2 &screenA, ImVec2 &screenB) const noexcept
{
    if (size.x <= 0.0f || size.y <= 0.0f) return false;
    const double aspect = static_cast<double>(size.x) / size.y;
    const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
    const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
    const double tanVertical = tanHorizontal / aspect;
    const double horizonOffset =
        2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0 - 1.0;
    const double pitch = std::atan(horizonOffset * tanVertical);
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        2.0 * EditorThreeDPi / 2048.0;
    const double cosineYaw = std::cos(yaw);
    const double sineYaw = std::sin(yaw);
    const double cosinePitch = std::cos(pitch);
    const double sinePitch = std::sin(pitch);

    struct CameraPoint
    {
        double right = 0.0;
        double up = 0.0;
        double depth = 0.0;
    };
    const auto toCamera = [&](double x, double y, double z)
    {
        const double relativeX = (x - editorCamera3D_.position.x) / 1024.0;
        const double relativeY = (y - editorCamera3D_.position.y) / 1024.0;
        const double relativeZ = (z - editorCamera3D_.position.z) / 16384.0;
        return CameraPoint{
            -sineYaw * relativeX + cosineYaw * relativeY,
            -cosineYaw * sinePitch * relativeX - sineYaw * sinePitch * relativeY -
                cosinePitch * relativeZ,
            cosineYaw * cosinePitch * relativeX + sineYaw * cosinePitch * relativeY -
                sinePitch * relativeZ
        };
    };

    const CameraPoint first = toCamera(x1, y1, z1);
    const CameraPoint second = toCamera(x2, y2, z2);
    const double nearPlane = std::clamp(editorCamera3D_.nearClipPlane, 0.001, 1000.0);
    const double farPlane = std::clamp(editorCamera3D_.farClipPlane,
        nearPlane + 1.0, 10000000.0);
    double firstAmount = 0.0;
    double secondAmount = 1.0;

    if (first.depth < nearPlane && second.depth < nearPlane) return false;
    if (first.depth < nearPlane)
        firstAmount = std::max(firstAmount,
            (nearPlane - first.depth) / (second.depth - first.depth));
    if (second.depth < nearPlane)
        secondAmount = std::min(secondAmount,
            (nearPlane - first.depth) / (second.depth - first.depth));

    if (first.depth > farPlane && second.depth > farPlane) return false;
    if (first.depth > farPlane)
        firstAmount = std::max(firstAmount,
            (farPlane - first.depth) / (second.depth - first.depth));
    if (second.depth > farPlane)
        secondAmount = std::min(secondAmount,
            (farPlane - first.depth) / (second.depth - first.depth));
    if (firstAmount > secondAmount) return false;

    const auto interpolate = [&](double amount)
    {
        return CameraPoint{
            first.right + (second.right - first.right) * amount,
            first.up + (second.up - first.up) * amount,
            first.depth + (second.depth - first.depth) * amount
        };
    };
    const CameraPoint clippedA = interpolate(firstAmount);
    const CameraPoint clippedB = interpolate(secondAmount);
    if (clippedA.depth <= 0.0 || clippedB.depth <= 0.0) return false;

    const auto project = [&](const CameraPoint &point, ImVec2 &screen)
    {
        const double ndcX = point.right / (point.depth * tanHorizontal);
        const double ndcY = point.up / (point.depth * tanVertical);
        screen.x = origin.x + static_cast<float>((ndcX + 1.0) * 0.5 * size.x);
        screen.y = origin.y + static_cast<float>((1.0 - ndcY) * 0.5 * size.y);
        return std::isfinite(screen.x) && std::isfinite(screen.y);
    };
    return project(clippedA, screenA) && project(clippedB, screenB);
}

void EditorUi::DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size)
{
    const BuildWorld &world = doc_.World();
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!showGrid_ || !geometry || world.sectors.empty()) return;

    const std::int32_t sector = geometry->FindSector(
        { editorCamera3D_.position.x, editorCamera3D_.position.y },
        editorCamera3D_.sector);
    if (sector < 0) return;

    const double spacing = std::max(1, grid_);
    const double extent = spacing * 24.0;
    const double left = std::floor((editorCamera3D_.position.x - extent) / spacing) * spacing;
    const double right = std::ceil((editorCamera3D_.position.x + extent) / spacing) * spacing;
    const double top = std::floor((editorCamera3D_.position.y - extent) / spacing) * spacing;
    const double bottom = std::ceil((editorCamera3D_.position.y + extent) / spacing) * spacing;

    const auto drawGridLine = [&](const BuildVector2 &start, const BuildVector2 &end, bool major)
    {
        const ImU32 color = major ? IM_COL32(105, 120, 140, 175) :
            IM_COL32(65, 78, 96, 120);
        const float thickness = major ? 1.4f : 1.0f;
        const auto segments = EditorThreeDViewUtilities::ClipLineToSector(
            world, *geometry, sector, start, end);
        for (const auto &segment : segments)
        {
            const double startZ = geometry->GetFloorZ(sector,
                segment.first.x, segment.first.y);
            const double endZ = geometry->GetFloorZ(sector,
                segment.second.x, segment.second.y);
            ImVec2 screenA;
            ImVec2 screenB;
            if (ProjectThreeDLine(segment.first.x, segment.first.y, startZ,
                segment.second.x, segment.second.y, endZ,
                origin, size, screenA, screenB))
                drawList->AddLine(screenA, screenB, color, thickness);
        }
    };

    for (double x = left; x <= right; x += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(x), spacing * 8.0)) < 0.5;
        drawGridLine({ x, top }, { x, bottom }, major);
    }
    for (double y = top; y <= bottom; y += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(y), spacing * 8.0)) < 0.5;
        drawGridLine({ left, y }, { right, y }, major);
    }

    const ImVec2 center(origin.x + size.x * 0.5f, origin.y + size.y * 0.5f);
    drawList->AddLine(ImVec2(center.x - 7.0f, center.y),
        ImVec2(center.x + 7.0f, center.y), IM_COL32(255, 220, 90, 255), 1.5f);
    drawList->AddLine(ImVec2(center.x, center.y - 7.0f),
        ImVec2(center.x, center.y + 7.0f), IM_COL32(255, 220, 90, 255), 1.5f);
}


void EditorUi::HandleThreeDViewportInput(ImVec2 origin, ImVec2 size, bool hovered)
{
    if (size.x <= 0.0f || size.y <= 0.0f) return;
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!geometry) return;

    EditorGizmos::BeginFrame();

    const BuildCamera previousCamera = editorCamera3D_;
    const bool viewGizmoChanged = EditorGizmos::DrawView(editorCamera3D_, origin, size);
    if (viewGizmoChanged)
    {
        BuildCamera candidate = editorCamera3D_;
        if (EditorThreeDViewUtilities::ConstrainCameraMove(
            *geometry, previousCamera, candidate))
            editorCamera3D_ = candidate;
        else
        {
            editorCamera3D_.position = previousCamera.position;
            editorCamera3D_.sector = previousCamera.sector;
        }
    }

    EditorSelection &selection = doc_.Selection();
    if (selection.sprites.size() == 1)
    {
        const std::int32_t spriteIndex = *selection.sprites.begin();
        if (spriteIndex >= 0 &&
            static_cast<std::size_t>(spriteIndex) < doc_.World().sprites.size())
        {
            BuildSprite &sprite = doc_.World().sprites[static_cast<std::size_t>(spriteIndex)];
            const BuildSprite original = sprite;
            const EditorGizmos::Operation operation =
                threeDGizmoOperation_ == 1 ? EditorGizmos::Operation::Rotate :
                threeDGizmoOperation_ == 2 ? EditorGizmos::Operation::Scale :
                EditorGizmos::Operation::Translate;
            if (EditorGizmos::DrawSprite(doc_.World(), editorCamera3D_, sprite,
                origin, size, operation))
            {
                const BuildSprite edited = sprite;
                const std::int32_t sector = geometry->FindSector(
                    { edited.position.x, edited.position.y }, original.sector);
                if (sector >= 0)
                {
                    if (!gizmoEditStarted_)
                    {
                        sprite = original;
                        doc_.BeginEdit();
                        gizmoEditStarted_ = true;
                    }
                    sprite = edited;
                    sprite.sector = static_cast<std::int16_t>(sector);
                    doc_.MarkModified();
                } else
                {
                    sprite = original;
                }
            }
        }
    }
    if (gizmoEditStarted_ && !EditorGizmos::IsSpriteUsing())
        gizmoEditStarted_ = false;

    const bool gizmoCapturedMouse = EditorGizmos::IsViewUsing() ||
        EditorGizmos::IsViewOver() || EditorGizmos::IsSpriteUsing() ||
        EditorGizmos::IsSpriteOver();
    if (gizmoCapturedMouse || !hovered) return;

    ImGuiIO &io = ImGui::GetIO();
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f))
    {
        editorCamera3D_.angle =
            (editorCamera3D_.angle + static_cast<std::int32_t>(std::lround(io.MouseDelta.x * 3.0f))) & 2047;
        editorCamera3D_.horizon = std::clamp(
            editorCamera3D_.horizon - static_cast<std::int32_t>(std::lround(io.MouseDelta.y * 0.6f)),
            0, 200);
    }

    if (!io.WantTextInput)
    {
        const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
            (2.0 * EditorThreeDPi / 2048.0);
        double forward = (ImGui::IsKeyDown(ImGuiKey_W) ? 1.0 : 0.0) -
            (ImGui::IsKeyDown(ImGuiKey_S) ? 1.0 : 0.0);
        double strafe = (ImGui::IsKeyDown(ImGuiKey_D) ? 1.0 : 0.0) -
            (ImGui::IsKeyDown(ImGuiKey_A) ? 1.0 : 0.0);
        const double vertical = (ImGui::IsKeyDown(ImGuiKey_E) ? -1.0 : 0.0) +
            (ImGui::IsKeyDown(ImGuiKey_Q) ? 1.0 : 0.0);
        const double horizontalLength = std::hypot(forward, strafe);
        if (horizontalLength > 1.0)
        {
            forward /= horizontalLength;
            strafe /= horizontalLength;
        }

        const double speed = 8192.0 * std::clamp(
            static_cast<double>(io.DeltaTime), 0.0, 0.1) * (io.KeyShift ? 3.0 : 1.0);
        BuildCamera candidate = editorCamera3D_;
        candidate.position.x +=
            (std::cos(yaw) * forward - std::sin(yaw) * strafe) * speed;
        candidate.position.y +=
            (std::sin(yaw) * forward + std::cos(yaw) * strafe) * speed;
        candidate.position.z += vertical * speed;
        if (EditorThreeDViewUtilities::ConstrainCameraMove(
            *geometry, editorCamera3D_, candidate))
            editorCamera3D_ = candidate;
    }

    if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return;
    if (tool_ == Tool::DrawSector)
    {
        Post("Sector drawing is available in 2D mode");
        return;
    }

    const double aspect = static_cast<double>(size.x) / size.y;
    const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
    const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
    const double tanVertical = tanHorizontal / aspect;
    const double ndcX = 2.0 * (static_cast<double>(io.MousePos.x - origin.x) / size.x) - 1.0;
    const double ndcY = 1.0 - 2.0 * (static_cast<double>(io.MousePos.y - origin.y) / size.y);
    const double horizonOffset =
        2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0 - 1.0;
    const double pitch = std::atan(horizonOffset * tanVertical);
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        (2.0 * EditorThreeDPi / 2048.0);
    const double cosineYaw = std::cos(yaw);
    const double sineYaw = std::sin(yaw);
    const double cosinePitch = std::cos(pitch);
    const double sinePitch = std::sin(pitch);
    const BuildVector3 forward{ cosineYaw * cosinePitch, sineYaw * cosinePitch, -sinePitch };
    const BuildVector3 right{ -sineYaw, cosineYaw, 0.0 };
    const BuildVector3 up{ -cosineYaw * sinePitch, -sineYaw * sinePitch, -cosinePitch };
    const BuildVector3 direction{
        forward.x + right.x * ndcX * tanHorizontal + up.x * ndcY * tanVertical,
        forward.y + right.y * ndcX * tanHorizontal + up.y * ndcY * tanVertical,
        forward.z + up.z * ndcY * tanVertical
    };
    const std::int32_t startSector = geometry->FindSector(
        { editorCamera3D_.position.x, editorCamera3D_.position.y },
        editorCamera3D_.sector);
    if (startSector < 0)
    {
        Post("No valid sector is under the 3D camera");
        return;
    }

    const BuildRayHit hit = geometry->HitScan(editorCamera3D_.position,
        startSector, direction, 1000000.0, true);
    if (tool_ == Tool::AddSprite)
    {
        if (!hit.hit || hit.type != BuildRayHit::Type::Floor)
        {
            Post("Place sprites on a visible floor");
            return;
        }
        doc_.BeginEdit();
        const std::int32_t sprite = doc_.AddSprite(
            static_cast<std::int32_t>(std::lround(hit.position.x)),
            static_cast<std::int32_t>(std::lround(hit.position.y)),
            static_cast<std::int16_t>(currentTile_));
        if (sprite < 0) doc_.DiscardEdit();
        else
        {
            doc_.World().sprites[static_cast<std::size_t>(sprite)].position.z = hit.position.z;
            doc_.MarkModified();
            Post("Created sprite " + std::to_string(sprite));
        }
        return;
    }
    if (tool_ == Tool::PlayerStart)
    {
        if (!hit.hit || hit.sector < 0 ||
            (hit.type != BuildRayHit::Type::Floor && hit.type != BuildRayHit::Type::Ceiling))
        {
            Post("Set the player start on a visible sector surface");
            return;
        }
        doc_.BeginEdit();
        doc_.SetPlayerStart(
            static_cast<std::int32_t>(std::lround(hit.position.x)),
            static_cast<std::int32_t>(std::lround(hit.position.y)), playerAngle_);
        doc_.MarkModified();
        return;
    }

    if (!io.KeyShift) selection.Clear();
    if (!hit.hit) return;
    if (hit.sprite >= 0)
    {
        selection.sprites.insert(hit.sprite);
        selection.sector = hit.sector;
    } else if (hit.wall >= 0)
    {
        selection.wall = hit.wall;
        selection.sector = hit.sector;
    } else
    {
        selection.sector = hit.sector;
    }
}

