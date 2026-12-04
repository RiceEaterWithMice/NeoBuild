/**
 * @file EditorThreeDView.cpp
 * @brief Draws the map editor's 3D view and handles its camera controls.
 */
#include "EditorUi.h"
#include "EditorGizmos.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

static constexpr double EditorThreeDPi = 3.14159265358979323846;

/**
 * @brief Stores or manages the editor three d view utilities data used by this part of the project.
 */
class EditorThreeDViewUtilities final
{
public:
    static BuildRayHit HitScanMap(BuildGeometry &geometry, const BuildWorld &world,
                                  const BuildVector3 &origin, const BuildVector3 &direction,
                                  double maximumDistance)
    {
        BuildRayHit nearest;
        for (std::size_t sector = 0; sector < world.sectors.size(); ++sector)
        {
            const BuildRayHit candidate = geometry.HitScan(origin,
                static_cast<std::int32_t>(sector), direction, maximumDistance, true);
            if (candidate.hit && (!nearest.hit || candidate.distance < nearest.distance))
                nearest = candidate;
        }
        return nearest;
    }
};

void EditorUi::SetThreeDMode(bool enabled)
{
    threeDMode_ = enabled;
    if (threeDMode_ && !threeDViewInitialized_)
        /**
         * @brief Handles initialize three d view for this part of NeoBuild.
         * @return The initialize three d view value.
         */
        InitializeThreeDView();
}

void EditorUi::InitializeThreeDView()
{
    if (threeDViewInitialized_) return;
    const BuildWorld &world = doc_.World();
    editorCamera3D_ = world.camera;
    editorCamera3D_.sector = -1;
    threeDGridZ_ = 0.0;

    if (!world.sectors.empty() && !world.walls.empty())
    {
        double minimumX = world.walls.front().x;
        double maximumX = minimumX;
        double minimumY = world.walls.front().y;
        double maximumY = minimumY;
        for (const BuildWall &wall : world.walls)
        {
            minimumX = std::min(minimumX, static_cast<double>(wall.x));
            maximumX = std::max(maximumX, static_cast<double>(wall.x));
            minimumY = std::min(minimumY, static_cast<double>(wall.y));
            maximumY = std::max(maximumY, static_cast<double>(wall.y));
        }

        double minimumCeiling = std::numeric_limits<double>::max();
        double maximumFloor = std::numeric_limits<double>::lowest();
        for (const BuildSector &sector : world.sectors)
        {
            minimumCeiling = std::min(minimumCeiling, static_cast<double>(sector.ceilingZ));
            maximumFloor = std::max(maximumFloor, static_cast<double>(sector.floorZ));
        }

        const double centerX = (minimumX + maximumX) * 0.5;
        const double centerY = (minimumY + maximumY) * 0.5;
        const double extent = std::max({ maximumX - minimumX, maximumY - minimumY,
            maximumFloor - minimumCeiling, 4096.0 });
        editorCamera3D_.position = {
            centerX - extent * 0.75,
            centerY - extent * 0.75,
            minimumCeiling - extent * 0.35
        };
        const double directionX = centerX - editorCamera3D_.position.x;
        const double directionY = centerY - editorCamera3D_.position.y;
        const double angle = std::atan2(directionY, directionX);
        editorCamera3D_.angle = static_cast<std::int32_t>(std::lround(
            angle * 2048.0 / (2.0 * EditorThreeDPi))) & 2047;
        editorCamera3D_.horizon = 20;
        editorCamera3D_.farClipPlane = std::clamp(extent * 8.0, 10000.0, 10000000.0);
        threeDGridZ_ = maximumFloor + 64.0;
    }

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

    /**
     * @brief Stores or manages the camera point data used by this part of the project.
     */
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
    if (!showGrid_) return;

    const double spacing = std::max(1, grid_);
    const double extent = spacing * 24.0;
    const double left = std::floor((editorCamera3D_.position.x - extent) / spacing) * spacing;
    const double right = std::ceil((editorCamera3D_.position.x + extent) / spacing) * spacing;
    const double top = std::floor((editorCamera3D_.position.y - extent) / spacing) * spacing;
    const double bottom = std::ceil((editorCamera3D_.position.y + extent) / spacing) * spacing;

    const auto drawGridLine = [&](const BuildVector2 &start, const BuildVector2 &end, bool major)
    {
        const ImU32 color = major ? IM_COL32(105, 120, 140, 150) :
            /**
             * @brief Handles im_col32 for this part of NeoBuild.
             * @return The im_col32 value.
             */
            IM_COL32(65, 78, 96, 90);
        const float thickness = major ? 1.4f : 1.0f;
        ImVec2 screenA;
        ImVec2 screenB;
        if (ProjectThreeDLine(start.x, start.y, threeDGridZ_,
            end.x, end.y, threeDGridZ_, origin, size, screenA, screenB))
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @param screenA The screen a value used by this operation.
             * @param screenB The screen b value used by this operation.
             * @param color The color value used by this operation.
             * @param thickness The thickness value used by this operation.
             * @return The add line value.
             */
            drawList->AddLine(screenA, screenB, color, thickness);
    };

    for (double x = left; x <= right; x += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(x), spacing * 8.0)) < 0.5;
        /**
         * @brief Handles draw grid line for this part of NeoBuild.
         * @param major The major value used by this operation.
         * @return The draw grid line value.
         */
        drawGridLine({ x, top }, { x, bottom }, major);
    }
    for (double y = top; y <= bottom; y += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(y), spacing * 8.0)) < 0.5;
        /**
         * @brief Handles draw grid line for this part of NeoBuild.
         * @param major The major value used by this operation.
         * @return The draw grid line value.
         */
        drawGridLine({ left, y }, { right, y }, major);
    }

    /**
     * @brief Handles center for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The center value.
     */
    const ImVec2 center(origin.x + size.x * 0.5f, origin.y + size.y * 0.5f);
    /**
     * @brief Handles add line for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @return The add line value.
     */
    drawList->AddLine(ImVec2(center.x - 7.0f, center.y),
        /**
         * @brief Handles im vec2 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param y The y value used by this operation.
         * @return The im vec2 value.
         */
        ImVec2(center.x + 7.0f, center.y), IM_COL32(255, 220, 90, 255), 1.5f);
    /**
     * @brief Handles add line for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @return The add line value.
     */
    drawList->AddLine(ImVec2(center.x, center.y - 7.0f),
        /**
         * @brief Handles im vec2 for this part of NeoBuild.
         * @param x The x value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec2 value.
         */
        ImVec2(center.x, center.y + 7.0f), IM_COL32(255, 220, 90, 255), 1.5f);
}

void EditorUi::HandleThreeDViewportInput(ImVec2 origin, ImVec2 size, bool hovered)
{
    if (size.x <= 0.0f || size.y <= 0.0f) return;
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!geometry) return;

    EditorGizmos::BeginFrame();

    EditorGizmos::DrawView(editorCamera3D_, origin, size);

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
                        /**
                         * @brief Starts edit.
                         * @return The begin edit value.
                         */
                        doc_.BeginEdit();
                        gizmoEditStarted_ = true;
                    }
                    sprite = edited;
                    sprite.sector = static_cast<std::int16_t>(sector);
                    /**
                     * @brief Handles mark modified for this part of NeoBuild.
                     * @return The mark modified value.
                     */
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
        editorCamera3D_ = candidate;
    }

    if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return;
    if (tool_ == Tool::DrawSector)
    {
        /**
         * @brief Handles post for this part of NeoBuild.
         * @return The post value.
         */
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
    const BuildRayHit hit = EditorThreeDViewUtilities::HitScanMap(
        *geometry, doc_.World(), editorCamera3D_.position, direction,
        std::max(1000000.0, editorCamera3D_.farClipPlane));
    if (tool_ == Tool::AddSprite)
    {
        if (!hit.hit || hit.type != BuildRayHit::Type::Floor)
        {
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Place sprites on a visible floor");
            return;
        }
        /**
         * @brief Starts edit.
         * @return The begin edit value.
         */
        doc_.BeginEdit();
        const std::int32_t sprite = doc_.AddSprite(
            static_cast<std::int32_t>(std::lround(hit.position.x)),
            static_cast<std::int32_t>(std::lround(hit.position.y)),
            static_cast<std::int16_t>(currentTile_));
        if (sprite < 0) doc_.DiscardEdit();
        else
        {
            /**
             * @brief Handles world for this part of NeoBuild.
             * @return The world value.
             */
            doc_.World().sprites[static_cast<std::size_t>(sprite)].position.z = hit.position.z;
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Created sprite " + std::to_string(sprite));
        }
        return;
    }
    if (tool_ == Tool::PlayerStart)
    {
        if (!hit.hit || hit.sector < 0 ||
            (hit.type != BuildRayHit::Type::Floor && hit.type != BuildRayHit::Type::Ceiling))
        {
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Set the player start on a visible sector surface");
            return;
        }
        /**
         * @brief Starts edit.
         * @return The begin edit value.
         */
        doc_.BeginEdit();
        /**
         * @brief Sets the player start to the value supplied by the caller.
         * @param playerAngle_ The player angle_ value used by this operation.
         * @return The set player start value.
         */
        doc_.SetPlayerStart(
            static_cast<std::int32_t>(std::lround(hit.position.x)),
            static_cast<std::int32_t>(std::lround(hit.position.y)), playerAngle_);
        /**
         * @brief Handles mark modified for this part of NeoBuild.
         * @return The mark modified value.
         */
        doc_.MarkModified();
        return;
    }

    if (!io.KeyShift) selection.Clear();
    if (!hit.hit) return;
    if (hit.sprite >= 0)
    {
        /**
         * @brief Handles insert for this part of NeoBuild.
         * @param sprite The sprite value used by this operation.
         * @return The insert value.
         */
        selection.sprites.insert(hit.sprite);
        selection.sector = hit.sector;
    /**
     * @brief Handles if for this part of NeoBuild.
     * @return The if value.
     */
    } else if (hit.wall >= 0)
    {
        selection.wall = hit.wall;
        selection.sector = hit.sector;
    } else
    {
        selection.sector = hit.sector;
    }
}

