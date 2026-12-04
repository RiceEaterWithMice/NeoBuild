#include "EditorUi.h"
#include "EditorGizmos.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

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

bool EditorUi::ProjectThreeDPoint(double x, double y, double z,
                                  ImVec2 origin, ImVec2 size, ImVec2 &screen) const noexcept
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

    const double relativeX = (x - editorCamera3D_.position.x) / 1024.0;
    const double relativeY = (y - editorCamera3D_.position.y) / 1024.0;
    const double relativeZ = (z - editorCamera3D_.position.z) / 16384.0;
    const double rightX = -sineYaw;
    const double rightY = cosineYaw;
    const double upX = -cosineYaw * sinePitch;
    const double upY = -sineYaw * sinePitch;
    const double upZ = -cosinePitch;
    const double forwardX = cosineYaw * cosinePitch;
    const double forwardY = sineYaw * cosinePitch;
    const double forwardZ = -sinePitch;

    const double eyeX = rightX * relativeX + rightY * relativeY;
    const double eyeY = upX * relativeX + upY * relativeY + upZ * relativeZ;
    const double depth = forwardX * relativeX + forwardY * relativeY + forwardZ * relativeZ;
    if (depth <= 0.01) return false;

    const double ndcX = eyeX / (depth * tanHorizontal);
    const double ndcY = eyeY / (depth * tanVertical);
    screen.x = origin.x + static_cast<float>((ndcX + 1.0) * 0.5 * size.x);
    screen.y = origin.y + static_cast<float>((1.0 - ndcY) * 0.5 * size.y);
    return std::isfinite(screen.x) && std::isfinite(screen.y);
}

void EditorUi::DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size)
{
    const BuildWorld &world = doc_.World();
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!showGrid_ || !geometry || world.sectors.empty()) return;

    const std::int32_t sector = geometry->FindSector(
        {editorCamera3D_.position.x, editorCamera3D_.position.y},
        editorCamera3D_.sector);
    if (sector < 0) return;
    const double spacing = std::max(1, grid_);
    const double extent = spacing * 24.0;
    const double left = std::floor((editorCamera3D_.position.x - extent) / spacing) * spacing;
    const double right = std::ceil((editorCamera3D_.position.x + extent) / spacing) * spacing;
    const double top = std::floor((editorCamera3D_.position.y - extent) / spacing) * spacing;
    const double bottom = std::ceil((editorCamera3D_.position.y + extent) / spacing) * spacing;

    for (double x = left; x <= right; x += spacing)
    {
        const double topZ = geometry->GetFloorZ(sector, x, top);
        const double bottomZ = geometry->GetFloorZ(sector, x, bottom);
        ImVec2 a, b;
        if (!ProjectThreeDPoint(x, top, topZ, origin, size, a) ||
            !ProjectThreeDPoint(x, bottom, bottomZ, origin, size, b))
            continue;
        const bool major = std::fabs(std::fmod(std::fabs(x), spacing * 8.0)) < 0.5;
        drawList->AddLine(a, b, major ? IM_COL32(82, 92, 108, 150) :
            IM_COL32(54, 62, 76, 105), major ? 1.4f : 1.0f);
    }
    for (double y = top; y <= bottom; y += spacing)
    {
        const double leftZ = geometry->GetFloorZ(sector, left, y);
        const double rightZ = geometry->GetFloorZ(sector, right, y);
        ImVec2 a, b;
        if (!ProjectThreeDPoint(left, y, leftZ, origin, size, a) ||
            !ProjectThreeDPoint(right, y, rightZ, origin, size, b))
            continue;
        const bool major = std::fabs(std::fmod(std::fabs(y), spacing * 8.0)) < 0.5;
        drawList->AddLine(a, b, major ? IM_COL32(82, 92, 108, 150) :
            IM_COL32(54, 62, 76, 105), major ? 1.4f : 1.0f);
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

