#include "EditorUi.h"
#include "EditorGizmos.h"
#include "../Engine/Assets/BuildArtManager.h"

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
    static BuildRayHit HitScanMap(BuildGeometry &geometry, const BuildWorld &world,
                                  const BuildVector3 &origin, const BuildVector3 &direction,
                                  double maximumDistance, bool testSprites)
    {
        BuildRayHit nearest;
        for (std::size_t sector = 0; sector < world.sectors.size(); ++sector)
        {
            const BuildRayHit candidate = geometry.HitScan(origin,
                static_cast<std::int32_t>(sector), direction, maximumDistance, testSprites);
            if (candidate.hit && (!nearest.hit || candidate.distance < nearest.distance))
                nearest = candidate;
        }
        return nearest;
    }

    static std::array<BuildVector3, 4> SpriteQuad(
        const BuildCamera &camera, const BuildSprite &sprite, const BuildTile &tile)
    {
        const double width = static_cast<double>(tile.width) * sprite.xRepeat / 4096.0;
        const double height = static_cast<double>(tile.height) * sprite.yRepeat / 4096.0;
        const double halfWidth = width * 0.5;
        const double halfHeight = height * 0.5;
        const std::int8_t animationXOffset = static_cast<std::int8_t>((tile.animation >> 8u) & 255u);
        const std::int8_t animationYOffset = static_cast<std::int8_t>((tile.animation >> 16u) & 255u);
        const double xOffset = static_cast<double>(animationXOffset + sprite.xOffset) *
            sprite.xRepeat / 4096.0;
        const double yOffset = static_cast<double>(animationYOffset + sprite.yOffset) *
            sprite.yRepeat / 4096.0;
        BuildVector3 center{
            sprite.position.x / 1024.0,
            -sprite.position.z / 16384.0,
            sprite.position.y / 1024.0
        };
        std::array<BuildVector3, 4> corners{};

        const int alignment = sprite.flags & 48u;
        if (alignment == 32)
        {
            const double angle = static_cast<double>(sprite.angle & 2047) *
                (2.0 * EditorThreeDPi / 2048.0);
            const double rightX = std::cos(angle);
            const double rightZ = std::sin(angle);
            const double forwardX = -std::sin(angle);
            const double forwardZ = std::cos(angle);
            center.x += rightX * xOffset + forwardX * yOffset;
            center.z += rightZ * xOffset + forwardZ * yOffset;
            corners = {{
                { center.x - rightX * halfWidth - forwardX * halfHeight, center.y,
                  center.z - rightZ * halfWidth - forwardZ * halfHeight },
                { center.x + rightX * halfWidth - forwardX * halfHeight, center.y,
                  center.z + rightZ * halfWidth - forwardZ * halfHeight },
                { center.x + rightX * halfWidth + forwardX * halfHeight, center.y,
                  center.z + rightZ * halfWidth + forwardZ * halfHeight },
                { center.x - rightX * halfWidth + forwardX * halfHeight, center.y,
                  center.z - rightZ * halfWidth + forwardZ * halfHeight }
            }};
        } else
        {
            const double angle = static_cast<double>(
                (alignment == 16 ? sprite.angle : camera.angle) & 2047) *
                (2.0 * EditorThreeDPi / 2048.0);
            const double rightX = -std::sin(angle);
            const double rightZ = std::cos(angle);
            center.x += rightX * xOffset;
            center.z += rightZ * xOffset;
            center.y += yOffset;
            const double centerY = (sprite.flags & 128u) != 0
                ? center.y : center.y + halfHeight;
            corners = {{
                { center.x - rightX * halfWidth, centerY + halfHeight, center.z - rightZ * halfWidth },
                { center.x + rightX * halfWidth, centerY + halfHeight, center.z + rightZ * halfWidth },
                { center.x + rightX * halfWidth, centerY - halfHeight, center.z + rightZ * halfWidth },
                { center.x - rightX * halfWidth, centerY - halfHeight, center.z - rightZ * halfWidth }
            }};
        }

        for (BuildVector3 &corner : corners)
        {
            const double glY = corner.y;
            const double glZ = corner.z;
            corner = { corner.x * 1024.0, glZ * 1024.0, -glY * 16384.0 };
        }
        return corners;
    }


};

void EditorUi::PlaceDroppedTile(int tile, ImVec2 origin, ImVec2 size)
{
    if (tile < 0 || static_cast<std::size_t>(tile) >= BuildMaxTiles || size.x <= 0.0f || size.y <= 0.0f)
        return;

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    if (!threeDMode_)
    {
        const double mapX = ToMapX(mouse.x, origin.x, size.x);
        const double mapY = ToMapY(mouse.y, origin.y, size.y);
        const std::int32_t x = EditorDocument::Snap(
            static_cast<std::int32_t>(std::lround(mapX)), snap_ ? grid_ : 1);
        const std::int32_t y = EditorDocument::Snap(
            static_cast<std::int32_t>(std::lround(mapY)), snap_ ? grid_ : 1);
        doc_.BeginEdit();
        const std::int32_t sprite = doc_.AddSprite(x, y, static_cast<std::int16_t>(tile));
        if (sprite < 0)
        {
            doc_.DiscardEdit();
            Post("Drop the tile inside a sector");
        } else
        {
            Post("Created sprite " + std::to_string(sprite) + " from tile " + std::to_string(tile));
        }
        return;
    }

    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    if (!geometry) return;
    const double aspect = static_cast<double>(size.x) / size.y;
    const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
    const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
    const double tanVertical = tanHorizontal / aspect;
    const double ndcX = 2.0 * (static_cast<double>(mouse.x - origin.x) / size.x) - 1.0;
    const double ndcY = 1.0 - 2.0 * (static_cast<double>(mouse.y - origin.y) / size.y);
    const double horizonShift =
        1.0 - 2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0;
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        (2.0 * EditorThreeDPi / 2048.0);
    const BuildVector3 direction{
        std::cos(yaw) - std::sin(yaw) * ndcX * tanHorizontal,
        std::sin(yaw) + std::cos(yaw) * ndcX * tanHorizontal,
        (horizonShift - ndcY) * tanVertical * 16.0
    };
    const BuildRayHit hit = EditorThreeDViewUtilities::HitScanMap(
        *geometry, doc_.World(), editorCamera3D_.position, direction,
        std::max(1000000.0, editorCamera3D_.farClipPlane), false);
    if (!hit.hit || hit.type != BuildRayHit::Type::Floor)
    {
        Post("Drop tiles onto a visible floor in 3D mode");
        return;
    }

    doc_.BeginEdit();
    const std::int32_t sprite = doc_.AddSprite(
        static_cast<std::int32_t>(std::lround(hit.position.x)),
        static_cast<std::int32_t>(std::lround(hit.position.y)),
        static_cast<std::int16_t>(tile));
    if (sprite < 0)
    {
        doc_.DiscardEdit();
        Post("The 3D drop position is outside a sector");
    } else
    {
        doc_.World().sprites[static_cast<std::size_t>(sprite)].position.z = hit.position.z;
        doc_.MarkModified();
        Post("Created sprite " + std::to_string(sprite) + " from tile " + std::to_string(tile));
    }
}
std::int32_t EditorUi::PickThreeDSprite(ImVec2 mouse, ImVec2 origin, ImVec2 size,
                                        double &viewDepth) const
{
    viewDepth = std::numeric_limits<double>::max();
    const BuildWorld &world = doc_.World();
    BuildArtManager *art = doc_.Engine().GetExports().art;
    if (!art || size.x <= 0.0f || size.y <= 0.0f) return -1;

    const double aspect = static_cast<double>(size.x) / size.y;
    const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
    const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
    const double tanVertical = tanHorizontal / aspect;
    const double ndcX = 2.0 * (static_cast<double>(mouse.x - origin.x) / size.x) - 1.0;
    const double ndcY = 1.0 - 2.0 * (static_cast<double>(mouse.y - origin.y) / size.y);
    const double horizonShift =
        1.0 - 2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0;
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        (2.0 * EditorThreeDPi / 2048.0);
    const double cosineYaw = std::cos(yaw);
    const double sineYaw = std::sin(yaw);

    const BuildVector3 rayOrigin{
        editorCamera3D_.position.x / 1024.0,
        -editorCamera3D_.position.z / 16384.0,
        editorCamera3D_.position.y / 1024.0
    };
    const BuildVector3 rayDirection{
        cosineYaw - sineYaw * ndcX * tanHorizontal,
        (ndcY - horizonShift) * tanVertical,
        sineYaw + cosineYaw * ndcX * tanHorizontal
    };
    const auto toRenderSpace = [](const BuildVector3 &point)
    {
        return BuildVector3{ point.x / 1024.0, -point.z / 16384.0, point.y / 1024.0 };
    };
    const auto subtract = [](const BuildVector3 &first, const BuildVector3 &second)
    {
        return BuildVector3{ first.x - second.x, first.y - second.y, first.z - second.z };
    };
    const auto dot = [](const BuildVector3 &first, const BuildVector3 &second)
    {
        return first.x * second.x + first.y * second.y + first.z * second.z;
    };
    const auto cross = [](const BuildVector3 &first, const BuildVector3 &second)
    {
        return BuildVector3{
            first.y * second.z - first.z * second.y,
            first.z * second.x - first.x * second.z,
            first.x * second.y - first.y * second.x
        };
    };

    const double nearPlane = std::clamp(editorCamera3D_.nearClipPlane, 0.001, 1000.0);
    const double farPlane = std::clamp(editorCamera3D_.farClipPlane,
        nearPlane + 1.0, 10000000.0);
    double bestDepth = farPlane;
    std::int32_t bestSprite = -1;

    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite &sprite = world.sprites[index];
        if (sprite.sector < 0 || static_cast<std::size_t>(sprite.sector) >= world.sectors.size() ||
            sprite.texture < 0 || sprite.xRepeat == 0 || sprite.yRepeat == 0 ||
            (sprite.flags & 0x8000u) != 0 ||
            static_cast<std::size_t>(sprite.texture) >= world.tiles.size())
            continue;

        const std::size_t tileIndex = art->GetAnimatedTile(
            static_cast<std::size_t>(sprite.texture), world.animationClock);
        if (tileIndex >= world.tiles.size()) continue;
        const BuildTile &tile = world.tiles[tileIndex];
        if (tile.width == 0 || tile.height == 0) continue;

        const std::array<BuildVector3, 4> corners =
            EditorThreeDViewUtilities::SpriteQuad(editorCamera3D_, sprite, tile);
        const BuildVector3 first = toRenderSpace(corners[0]);
        const BuildVector3 edgeU = subtract(toRenderSpace(corners[1]), first);
        const BuildVector3 edgeV = subtract(toRenderSpace(corners[3]), first);
        const BuildVector3 normal = cross(edgeU, edgeV);
        const double denominator = dot(normal, rayDirection);
        if (std::abs(denominator) <= 1.0e-10)
        {
            continue;
        }

        const double depth = dot(normal, subtract(first, rayOrigin)) / denominator;
        if (depth <= nearPlane || depth >= bestDepth || depth > farPlane)
        {
            continue;
        }

        const BuildVector3 hit = {
            rayOrigin.x + rayDirection.x * depth,
            rayOrigin.y + rayDirection.y * depth,
            rayOrigin.z + rayDirection.z * depth
        };
        const BuildVector3 relative = subtract(hit, first);
        const double uu = dot(edgeU, edgeU);
        const double uv = dot(edgeU, edgeV);
        const double vv = dot(edgeV, edgeV);
        const double determinant = uu * vv - uv * uv;
        if (std::abs(determinant) <= 1.0e-12) continue;
        const double du = dot(relative, edgeU);
        const double dv = dot(relative, edgeV);
        const double u = (du * vv - dv * uv) / determinant;
        const double v = (dv * uu - du * uv) / determinant;
        if (u < -1.0e-6 || u > 1.0 + 1.0e-6 ||
            v < -1.0e-6 || v > 1.0 + 1.0e-6)
            continue;

        bestDepth = depth;
        bestSprite = static_cast<std::int32_t>(index);
    }

    viewDepth = bestDepth;
    return bestSprite;
}

void EditorUi::DrawThreeDSelection(ImDrawList *drawList, ImVec2 origin, ImVec2 size)
{
    if (!drawList || size.x <= 0.0f || size.y <= 0.0f) return;
    const BuildWorld &world = doc_.World();
    const EditorSelection &selection = doc_.Selection();
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    BuildArtManager *art = doc_.Engine().GetExports().art;
    if (!geometry) return;

    const auto drawEdge = [&](double x1, double y1, double z1,
                              double x2, double y2, double z2,
                              ImU32 color, float thickness)
    {
        ImVec2 screenA;
        ImVec2 screenB;
        if (ProjectThreeDLine(x1, y1, z1, x2, y2, z2, origin, size, screenA, screenB))
            drawList->AddLine(screenA, screenB, color, thickness);
    };

    if (selection.sector >= 0 &&
        static_cast<std::size_t>(selection.sector) < world.sectors.size() &&
        selection.surface != EditorSelection::Surface::None)
    {
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(selection.sector)];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (end <= world.walls.size())
        {
            const ImU32 color = IM_COL32(255, 218, 92, 255);
            for (std::uint64_t index = sector.firstWall; index < end; ++index)
            {
                const BuildWall &wall = world.walls[static_cast<std::size_t>(index)];
                if (wall.point2 >= world.walls.size()) continue;
                const BuildWall &next = world.walls[wall.point2];
                const auto surfaceZ = [&](double x, double y)
                {
                    return selection.surface == EditorSelection::Surface::Floor
                        ? geometry->GetFloorZ(selection.sector, x, y)
                        : geometry->GetCeilingZ(selection.sector, x, y);
                };
                drawEdge(wall.x, wall.y, surfaceZ(wall.x, wall.y),
                    next.x, next.y, surfaceZ(next.x, next.y), color, 3.0f);
            }
        }
    }

    if (selection.wall >= 0 && static_cast<std::size_t>(selection.wall) < world.walls.size())
    {
        const BuildWall &wall = world.walls[static_cast<std::size_t>(selection.wall)];
        if (wall.point2 < world.walls.size())
        {
            const std::int32_t sector = doc_.SectorOfWall(selection.wall);
            if (sector >= 0)
            {
                const BuildWall &next = world.walls[wall.point2];
                const double top1 = geometry->GetCeilingZ(sector, wall.x, wall.y);
                const double top2 = geometry->GetCeilingZ(sector, next.x, next.y);
                const double bottom1 = geometry->GetFloorZ(sector, wall.x, wall.y);
                const double bottom2 = geometry->GetFloorZ(sector, next.x, next.y);
                const ImU32 color = IM_COL32(255, 150, 72, 255);
                drawEdge(wall.x, wall.y, top1, next.x, next.y, top2, color, 3.0f);
                drawEdge(next.x, next.y, top2, next.x, next.y, bottom2, color, 3.0f);
                drawEdge(next.x, next.y, bottom2, wall.x, wall.y, bottom1, color, 3.0f);
                drawEdge(wall.x, wall.y, bottom1, wall.x, wall.y, top1, color, 3.0f);
            }
        }
    }

    if (!selection.sprites.empty() && art)
    {
        const ImU32 color = IM_COL32(100, 235, 145, 255);
        for (const std::int32_t index : selection.sprites)
        {
            if (index < 0 || static_cast<std::size_t>(index) >= world.sprites.size()) continue;
            const BuildSprite &sprite = world.sprites[static_cast<std::size_t>(index)];
            if (sprite.texture < 0 || static_cast<std::size_t>(sprite.texture) >= world.tiles.size()) continue;
            const std::size_t tileIndex = art->GetAnimatedTile(
                static_cast<std::size_t>(sprite.texture), world.animationClock);
            if (tileIndex >= world.tiles.size()) continue;
            const BuildTile &tile = world.tiles[tileIndex];
            if (tile.width == 0 || tile.height == 0) continue;
            const std::array<BuildVector3, 4> corners =
                EditorThreeDViewUtilities::SpriteQuad(editorCamera3D_, sprite, tile);
            for (std::size_t edge = 0; edge < corners.size(); ++edge)
            {
                const BuildVector3 &first = corners[edge];
                const BuildVector3 &second = corners[(edge + 1u) % corners.size()];
                drawEdge(first.x, first.y, first.z, second.x, second.y, second.z, color, 2.5f);
            }
        }
    }
}

void EditorUi::SetThreeDMode(bool enabled)
{
    threeDMode_ = enabled;
    if (threeDMode_ && !threeDViewInitialized_)
        InitializeThreeDView();
}

void EditorUi::InitializeThreeDView()
{
    if (threeDViewInitialized_) return;
    const BuildWorld &world = doc_.World();
    BuildGeometry *geometry = doc_.Engine().GetExports().geometry;
    const double savedNearClip = editorCamera3D_.nearClipPlane;
    const double savedFarClip = editorCamera3D_.farClipPlane;
    editorCamera3D_ = world.camera;
    editorCamera3D_.nearClipPlane = savedNearClip;
    editorCamera3D_.farClipPlane = savedFarClip;
    editorCamera3D_.sector = -1;
    threeDGridZ_ = 0.0;
    threeDViewAspect_ = 0.0;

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
        for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
        {
            const BuildSector &sector = world.sectors[sectorIndex];
            const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
            if (end > world.walls.size()) continue;
            for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
            {
                const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
                const double ceiling = geometry
                    ? geometry->GetCeilingZ(static_cast<std::int32_t>(sectorIndex), wall.x, wall.y)
                    : static_cast<double>(sector.ceilingZ);
                const double floor = geometry
                    ? geometry->GetFloorZ(static_cast<std::int32_t>(sectorIndex), wall.x, wall.y)
                    : static_cast<double>(sector.floorZ);
                minimumCeiling = std::min(minimumCeiling, ceiling);
                maximumFloor = std::max(maximumFloor, floor);
            }
        }

        if (minimumCeiling == std::numeric_limits<double>::max())
        {
            minimumCeiling = world.sectors.front().ceilingZ;
            maximumFloor = world.sectors.front().floorZ;
        }

        const double centerX = (minimumX + maximumX) * 0.5;
        const double centerY = (minimumY + maximumY) * 0.5;
        const double centerZ = (minimumCeiling + maximumFloor) * 0.5;
        const double spanX = std::max(maximumX - minimumX, 4096.0);
        const double spanY = std::max(maximumY - minimumY, 4096.0);
        const double heightInMapUnits = std::max(0.0, maximumFloor - minimumCeiling) / 16.0;
        const double extent = std::max({ spanX, spanY, heightInMapUnits, 4096.0 });
        const double distance = extent * 0.72;
        const double yaw = EditorThreeDPi * 0.25;
        constexpr double pitch = 25.0 * EditorThreeDPi / 180.0;

        editorCamera3D_.position = {
            centerX - std::cos(yaw) * distance,
            centerY - std::sin(yaw) * distance,
            centerZ - distance * 16.0 * std::tan(pitch)
        };
        editorCamera3D_.angle = static_cast<std::int32_t>(std::lround(
            yaw * 2048.0 / (2.0 * EditorThreeDPi))) & 2047;
        editorCamera3D_.horizon = 100;

        const double horizontalDistance = distance / 1024.0;
        const double verticalDistance = distance * std::tan(pitch) / 1024.0;
        const double cameraDistance = std::hypot(horizontalDistance, verticalDistance);
        const double mapDiagonal = std::hypot(spanX, spanY) / 1024.0;
        if (!cameraClipSettingsLoaded_)
            editorCamera3D_.farClipPlane = std::clamp(
                (cameraDistance + mapDiagonal) * 4.0, 10000.0, 10000000.0);

        const double gridPadding = 2.0 * std::max(1, grid_);
        threeDGridMinimumX_ = minimumX - gridPadding;
        threeDGridMaximumX_ = maximumX + gridPadding;
        threeDGridMinimumY_ = minimumY - gridPadding;
        threeDGridMaximumY_ = maximumY + gridPadding;
        threeDGridZ_ = maximumFloor + 64.0;
        threeDZoomStep_ = std::max(extent * 0.08, 1024.0);
    } else
    {
        const double fallbackExtent = std::max(1, grid_) * 24.0;
        threeDGridMinimumX_ = editorCamera3D_.position.x - fallbackExtent;
        threeDGridMaximumX_ = editorCamera3D_.position.x + fallbackExtent;
        threeDGridMinimumY_ = editorCamera3D_.position.y - fallbackExtent;
        threeDGridMaximumY_ = editorCamera3D_.position.y + fallbackExtent;
        threeDGridZ_ = editorCamera3D_.position.z + 16384.0 * 2.0;
        threeDZoomStep_ = std::max(1, grid_) * 8.0;
    }

    editorCamera3D_.fieldOfView = 90.0;
    editorCamera3D_.nearClipPlane = std::clamp(editorCamera3D_.nearClipPlane, 0.001, 1000.0);
    editorCamera3D_.farClipPlane = std::clamp(editorCamera3D_.farClipPlane,
        editorCamera3D_.nearClipPlane + 1.0, 10000000.0);
    if (threeDViewportBounds_[2] > 0.0f && threeDViewportBounds_[3] > 0.0f)
        UpdateThreeDViewAspect(
            static_cast<double>(threeDViewportBounds_[2]) / threeDViewportBounds_[3]);
    threeDViewInitialized_ = true;
}

void EditorUi::UpdateThreeDViewAspect(double aspect)
{
    if (aspect <= 0.0) return;
    const double tanVertical =
        std::tan(editorCamera3D_.fieldOfView * EditorThreeDPi / 360.0) / aspect;
    const double pitch = -25.0 * EditorThreeDPi / 180.0;
    editorCamera3D_.horizon = std::clamp(static_cast<std::int32_t>(std::lround(
        50.0 * (1.0 + std::tan(pitch) / tanVertical))), 0, 200);
    threeDViewAspect_ = aspect;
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
    const double horizonShift = 1.0 -
        2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0;
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        2.0 * EditorThreeDPi / 2048.0;
    const double cosineYaw = std::cos(yaw);
    const double sineYaw = std::sin(yaw);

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
            -relativeZ,
            cosineYaw * relativeX + sineYaw * relativeY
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
        const double ndcY = point.up / (point.depth * tanVertical) + horizonShift;
        screen.x = origin.x + static_cast<float>((ndcX + 1.0) * 0.5 * size.x);
        screen.y = origin.y + static_cast<float>((1.0 - ndcY) * 0.5 * size.y);
        return std::isfinite(screen.x) && std::isfinite(screen.y);
    };
    return project(clippedA, screenA) && project(clippedB, screenB);
}

void EditorUi::DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size)
{
    if (!showGrid_) return;

    const double baseSpacing = std::max(1, grid_);
    const double left = std::floor(threeDGridMinimumX_ / baseSpacing) * baseSpacing;
    const double right = std::ceil(threeDGridMaximumX_ / baseSpacing) * baseSpacing;
    const double top = std::floor(threeDGridMinimumY_ / baseSpacing) * baseSpacing;
    const double bottom = std::ceil(threeDGridMaximumY_ / baseSpacing) * baseSpacing;
    const double span = std::max(right - left, bottom - top);
    const double lineStride = std::max(1.0, std::ceil(span / (baseSpacing * 128.0)));
    const double spacing = baseSpacing * lineStride;

    const auto drawGridLine = [&](const BuildVector2 &start, const BuildVector2 &end,
                                  bool major, bool axis = false)
    {
        const ImU32 color = axis ? IM_COL32(190, 132, 82, 210) :
            major ? IM_COL32(105, 120, 140, 165) : IM_COL32(65, 78, 96, 105);
        const float thickness = axis ? 1.8f : major ? 1.4f : 1.0f;
        ImVec2 screenA;
        ImVec2 screenB;
        if (ProjectThreeDLine(start.x, start.y, threeDGridZ_,
            end.x, end.y, threeDGridZ_, origin, size, screenA, screenB))
            drawList->AddLine(screenA, screenB, color, thickness);
    };

    const double firstX = std::ceil(left / spacing) * spacing;
    const double firstY = std::ceil(top / spacing) * spacing;
    for (double x = firstX; x <= right; x += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(x), spacing * 8.0)) < 0.5;
        drawGridLine({ x, top }, { x, bottom }, major);
    }
    for (double y = firstY; y <= bottom; y += spacing)
    {
        const bool major = std::fabs(std::fmod(std::fabs(y), spacing * 8.0)) < 0.5;
        drawGridLine({ left, y }, { right, y }, major);
    }

    const double centerX = (left + right) * 0.5;
    const double centerY = (top + bottom) * 0.5;
    drawGridLine({ centerX, top }, { centerX, bottom }, true, true);
    drawGridLine({ left, centerY }, { right, centerY }, true, true);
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

    const bool hasSelectedSprite = selection.sprites.size() == 1 &&
        *selection.sprites.begin() >= 0 &&
        static_cast<std::size_t>(*selection.sprites.begin()) < doc_.World().sprites.size();
    const bool gizmoCapturedMouse = EditorGizmos::IsViewUsing() ||
        EditorGizmos::IsViewOver() ||
        (hasSelectedSprite && (EditorGizmos::IsSpriteUsing() || EditorGizmos::IsSpriteOver()));

    ImGuiIO &io = ImGui::GetIO();

    // Wheel zoom belongs to the viewport, even when the pointer is over a
    // selected sprite gizmo. Dragging and clicking still belong to the gizmo.
    if (hovered && std::fabs(io.MouseWheel) > 0.0f)
    {
        const double aspect = static_cast<double>(size.x) / size.y;
        const double tanVertical =
            std::tan(editorCamera3D_.fieldOfView * EditorThreeDPi / 360.0) / aspect;
        const double horizonOffset =
            2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0 - 1.0;
        const double pitch = std::atan(horizonOffset * tanVertical);
        const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
            (2.0 * EditorThreeDPi / 2048.0);
        const double distance = threeDZoomStep_ * cameraZoomSpeed_ * io.MouseWheel * (io.KeyShift ? 3.0 : 1.0);
        editorCamera3D_.position.x += std::cos(yaw) * std::cos(pitch) * distance;
        editorCamera3D_.position.y += std::sin(yaw) * std::cos(pitch) * distance;
        editorCamera3D_.position.z -= std::sin(pitch) * distance * 16.0;
    }

    if (gizmoCapturedMouse || !hovered) return;

    const float rightDragThresholdSquared = io.MouseDragThreshold * io.MouseDragThreshold;
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) &&
        io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Right] < rightDragThresholdSquared)
    {
        ImGui::OpenPopup("MapContextMenu");
    }

    if (ImGui::BeginPopup("MapContextMenu"))
    {
        const bool canPlayFromHere = gameActive_ && static_cast<bool>(playFromHere_);
        if (ImGui::MenuItem("Play from here", nullptr, false, canPlayFromHere))
        {
            const double aspect = static_cast<double>(size.x) / size.y;
            const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
            const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
            const double tanVertical = tanHorizontal / aspect;
            const double ndcX = 2.0 * (static_cast<double>(io.MousePos.x - origin.x) / size.x) - 1.0;
            const double ndcY = 1.0 - 2.0 * (static_cast<double>(io.MousePos.y - origin.y) / size.y);
            const double horizonShift =
                1.0 - 2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0;
            const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
                (2.0 * EditorThreeDPi / 2048.0);
            const BuildVector3 direction{
                std::cos(yaw) - std::sin(yaw) * ndcX * tanHorizontal,
                std::sin(yaw) + std::cos(yaw) * ndcX * tanHorizontal,
                (horizonShift - ndcY) * tanVertical * 16.0
            };
            const BuildRayHit hit = EditorThreeDViewUtilities::HitScanMap(
                *geometry, doc_.World(), editorCamera3D_.position, direction,
                std::max(1000000.0, editorCamera3D_.farClipPlane), false);
            if (hit.hit && hit.sector >= 0 &&
                (hit.type == BuildRayHit::Type::Floor || hit.type == BuildRayHit::Type::Ceiling))
            {
                doc_.BeginEdit();
                doc_.SetPlayerStart(
                    static_cast<std::int32_t>(std::lround(hit.position.x)),
                    static_cast<std::int32_t>(std::lround(hit.position.y)),
                    editorCamera3D_.angle);
                doc_.World().camera.position.z = hit.position.z +
                    (hit.type == BuildRayHit::Type::Ceiling ? 8192.0 : -8192.0);
                doc_.World().camera.sector = hit.sector;
                doc_.MarkModified();
                std::string error;
                if (!playFromHere_(&error))
                    Post(error.empty() ? "Could not start the edited map" : error);
            } else
                Post("Choose a visible floor or ceiling to start the game");
        }
        ImGui::EndPopup();
    }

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

        const double speed = cameraMoveSpeed_ * std::clamp(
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
        Post("Sector drawing is available in 2D mode");
        return;
    }

    const double aspect = static_cast<double>(size.x) / size.y;
    const double horizontalFov = std::clamp(editorCamera3D_.fieldOfView, 30.0, 140.0);
    const double tanHorizontal = std::tan(horizontalFov * EditorThreeDPi / 360.0);
    const double tanVertical = tanHorizontal / aspect;
    const double ndcX = 2.0 * (static_cast<double>(io.MousePos.x - origin.x) / size.x) - 1.0;
    const double ndcY = 1.0 - 2.0 * (static_cast<double>(io.MousePos.y - origin.y) / size.y);
    const double horizonShift =
        1.0 - 2.0 * static_cast<double>(std::clamp(editorCamera3D_.horizon, 0, 200)) / 200.0;
    const double yaw = static_cast<double>(editorCamera3D_.angle & 2047) *
        (2.0 * EditorThreeDPi / 2048.0);
    const double cosineYaw = std::cos(yaw);
    const double sineYaw = std::sin(yaw);
    const BuildVector3 direction{
        cosineYaw - sineYaw * ndcX * tanHorizontal,
        sineYaw + cosineYaw * ndcX * tanHorizontal,
        (horizonShift - ndcY) * tanVertical * 16.0
    };
    const BuildRayHit hit = EditorThreeDViewUtilities::HitScanMap(
        *geometry, doc_.World(), editorCamera3D_.position, direction,
        std::max(1000000.0, editorCamera3D_.farClipPlane), false);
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
    double spriteDepth = std::numeric_limits<double>::max();
    const std::int32_t spriteIndex = PickThreeDSprite(io.MousePos, origin, size, spriteDepth);
    const BuildVector3 rayDirection{
        cosineYaw - sineYaw * ndcX * tanHorizontal,
        (ndcY - horizonShift) * tanVertical,
        sineYaw + cosineYaw * ndcX * tanHorizontal
    };
    const BuildVector3 hitFromCamera{
        (hit.position.x - editorCamera3D_.position.x) / 1024.0,
        -(hit.position.z - editorCamera3D_.position.z) / 16384.0,
        (hit.position.y - editorCamera3D_.position.y) / 1024.0
    };
    const double rayLengthSquared =
        rayDirection.x * rayDirection.x +
        rayDirection.y * rayDirection.y +
        rayDirection.z * rayDirection.z;
    const double hitDepth = hit.hit && rayLengthSquared > 0.0
        ? (hitFromCamera.x * rayDirection.x +
           hitFromCamera.y * rayDirection.y +
           hitFromCamera.z * rayDirection.z) / rayLengthSquared
        : std::numeric_limits<double>::max();
    if (spriteIndex >= 0 && spriteDepth <= hitDepth + 0.01)
    {
        selection.sprites.insert(spriteIndex);
        selection.wall = -1;
        selection.sector = doc_.World().sprites[static_cast<std::size_t>(spriteIndex)].sector;
        selection.surface = EditorSelection::Surface::None;
        return;
    }
    if (!hit.hit) return;
    if (hit.sprite >= 0)
    {
        selection.sprites.insert(hit.sprite);
        selection.sector = hit.sector;
        selection.surface = EditorSelection::Surface::None;
    } else if (hit.wall >= 0)
    {
        selection.wall = hit.wall;
        selection.sector = hit.sector;
        selection.surface = EditorSelection::Surface::None;
    } else
    {
        selection.wall = -1;
        selection.sector = hit.sector;
        selection.surface = hit.type == BuildRayHit::Type::Floor
            ? EditorSelection::Surface::Floor
            : hit.type == BuildRayHit::Type::Ceiling
                ? EditorSelection::Surface::Ceiling : EditorSelection::Surface::None;
    }
}

