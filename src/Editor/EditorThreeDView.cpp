#include "EditorUi.h"

#include <algorithm>
#include <cmath>

static constexpr double EditorThreeDPi = 3.14159265358979323846;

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
            {editorCamera3D_.position.x, editorCamera3D_.position.y},
            editorCamera3D_.sector);
        if (editorCamera3D_.sector < 0 && !world.walls.empty())
        {
            double minX = world.walls.front().x;
            double maxX = minX;
            double minY = world.walls.front().y;
            double maxY = minY;
            for (const BuildWall &wall : world.walls)
            {
                minX = std::min(minX, static_cast<double>(wall.x));
                maxX = std::max(maxX, static_cast<double>(wall.x));
                minY = std::min(minY, static_cast<double>(wall.y));
                maxY = std::max(maxY, static_cast<double>(wall.y));
            }
            editorCamera3D_.position.x = (minX + maxX) * 0.5;
            editorCamera3D_.position.y = (minY + maxY) * 0.5;
            editorCamera3D_.sector = geometry->FindSector(
                {editorCamera3D_.position.x, editorCamera3D_.position.y}, -1);
        }
        if (editorCamera3D_.sector >= 0 &&
            static_cast<std::size_t>(editorCamera3D_.sector) < world.sectors.size())
        {
            const double ceilingZ = geometry->GetCeilingZ(
                editorCamera3D_.sector,
                editorCamera3D_.position.x, editorCamera3D_.position.y);
            const double floorZ = geometry->GetFloorZ(
                editorCamera3D_.sector,
                editorCamera3D_.position.x, editorCamera3D_.position.y);
            if (editorCamera3D_.position.z <= ceilingZ ||
                editorCamera3D_.position.z >= floorZ)
                editorCamera3D_.position.z = (ceilingZ + floorZ) * 0.5;
        }
    }

    editorCamera3D_.horizon = 100;
    editorCamera3D_.fieldOfView = 90.0;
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
    ImGuiIO &io = ImGui::GetIO();
    if (!hovered) return;
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!geometry) return;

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
        const double forward = (ImGui::IsKeyDown(ImGuiKey_W) ? 1.0 : 0.0) -
            (ImGui::IsKeyDown(ImGuiKey_S) ? 1.0 : 0.0);
        const double strafe = (ImGui::IsKeyDown(ImGuiKey_D) ? 1.0 : 0.0) -
            (ImGui::IsKeyDown(ImGuiKey_A) ? 1.0 : 0.0);
        const double vertical = (ImGui::IsKeyDown(ImGuiKey_E) ? -1.0 : 0.0) +
            (ImGui::IsKeyDown(ImGuiKey_Q) ? 1.0 : 0.0);
        const double speed = 8192.0 * std::clamp(static_cast<double>(io.DeltaTime), 0.0, 0.1) *
            (io.KeyShift ? 3.0 : 1.0);
        editorCamera3D_.position.x += (std::cos(yaw) * forward - std::sin(yaw) * strafe) * speed;
        editorCamera3D_.position.y += (std::sin(yaw) * forward + std::cos(yaw) * strafe) * speed;
        editorCamera3D_.position.z += vertical * speed;
        editorCamera3D_.sector = geometry->FindSector(
            {editorCamera3D_.position.x, editorCamera3D_.position.y},
            editorCamera3D_.sector);
    }

    if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || size.x <= 0.0f || size.y <= 0.0f)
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
    const BuildVector3 forward{cosineYaw * cosinePitch, sineYaw * cosinePitch, -sinePitch};
    const BuildVector3 right{-sineYaw, cosineYaw, 0.0};
    const BuildVector3 up{-cosineYaw * sinePitch, -sineYaw * sinePitch, -cosinePitch};
    const BuildVector3 direction{
        forward.x + right.x * ndcX * tanHorizontal + up.x * ndcY * tanVertical,
        forward.y + right.y * ndcX * tanHorizontal + up.y * ndcY * tanVertical,
        forward.z + up.z * ndcY * tanVertical
    };
    const std::int32_t startSector = geometry->FindSector(
        {editorCamera3D_.position.x, editorCamera3D_.position.y},
        editorCamera3D_.sector);
    if (startSector < 0)
    {
        Post("Move the 3D camera inside a sector before selecting geometry");
        return;
    }

    const BuildRayHit hit = geometry->HitScan(editorCamera3D_.position,
        startSector, direction, 1000000.0, true);
    EditorSelection &selection = doc_.Selection();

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
