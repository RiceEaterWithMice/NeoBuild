/**
 * @file BuildOpenGLRenderer.cpp
 * @brief Draws the engine world and overlays with the OpenGL renderer.
 */
#include "BuildOpenGLRenderer.h"
#include "BuildSurfaceTextureMapping.h"
#include "BuildWallTextureMapping.h"
#include "BuildPortalWallSpanGeometry.h"

#include "../Assets/BuildAssetManager.h"
#include "../Assets/BuildArtManager.h"
#include "../Assets/BuildPaletteManager.h"
#include "../Core/BuildWorld.h"
#include "../Core/BuildMirrorSystem.h"
#include "../Geometry/BuildGeometry.h"
#include "../Geometry/BuildPortalVisibility.h"
#include "../Systems/BuildConsole.h"
#include "../Systems/BuildVoxelSystem.h"
#include "../Resources/BuildVoxel.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "BuildGLCore.h"

#if defined(BUILD_ENGINE_HAS_GLU)
#if defined(__APPLE__)
#include <OpenGL/glu.h>
typedef void (*_GLUfuncptr)(void);
#elif defined(_WIN32)
#include <GL/glu.h>
typedef void (CALLBACK *_GLUfuncptr)(void);
#else
#include <GL/glu.h>
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <limits>
#include <string>
#include <utility>
#include <vector>

static constexpr double BuildGLPi = 3.1415926535897932384626433832795;
static constexpr double BuildGLXYScale = 1.0 / 1024.0;
static constexpr double BuildGLZScale = 1.0 / 16384.0;

/**
 * @brief Stores or manages the build gl point2 data used by this part of the project.
 */
struct BuildGLPoint2
{
    double x = 0.0;
    double y = 0.0;
};

/**
 * @brief Handles build gl to world for this part of NeoBuild.
 * @param position Position in world coordinates.
 * @return The build gl to world value.
 */
static BuildVector3 BuildGLToWorld(const BuildVector3 &position) noexcept
{
    return {
        position.x * BuildGLXYScale,
        -position.z * BuildGLZScale,
        position.y * BuildGLXYScale
    };
}

/**
 * @brief Handles build gl cross for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param c The c value used by this operation.
 * @return The build gl cross value.
 */
static double BuildGLCross(const BuildGLPoint2 &a, const BuildGLPoint2 &b,
                           const BuildGLPoint2 &c) noexcept
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

/**
 * @brief Handles build gl polygon area for this part of NeoBuild.
 * @param points The points value used by this operation.
 * @return The build gl polygon area value.
 */
static double BuildGLPolygonArea(const std::vector<BuildGLPoint2> &points) noexcept
{
    double area = 0.0;
    for (std::size_t index = 0; index < points.size(); ++index)
    {
        const BuildGLPoint2 &current = points[index];
        const BuildGLPoint2 &next = points[(index + 1) % points.size()];
        area += current.x * next.y - next.x * current.y;
    }
    return area * 0.5;
}

/**
 * @brief Handles build gl point in triangle for this part of NeoBuild.
 * @param point The point value used by this operation.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param c The c value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildGLPointInTriangle(const BuildGLPoint2 &point,
                                   const BuildGLPoint2 &a,
                                   const BuildGLPoint2 &b,
                                   const BuildGLPoint2 &c) noexcept
{
    constexpr double epsilon = 1.0e-8;
    const double ab = BuildGLCross(a, b, point);
    const double bc = BuildGLCross(b, c, point);
    const double ca = BuildGLCross(c, a, point);
    const bool hasNegative = ab < -epsilon || bc < -epsilon || ca < -epsilon;
    const bool hasPositive = ab > epsilon || bc > epsilon || ca > epsilon;
    return !(hasNegative && hasPositive);
}

/**
 * @brief Handles build gl triangulate for this part of NeoBuild.
 * @param points The points value used by this operation.
 * @return The build gl triangulate value.
 */
static std::vector<std::array<std::size_t, 3>> BuildGLTriangulate(
    const std::vector<BuildGLPoint2> &points)
{
    std::vector<std::array<std::size_t, 3>> triangles;
    if (points.size() < 3) return triangles;
    if (points.size() == 3)
    {
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        triangles.push_back({ 0, 1, 2 });
        return triangles;
    }

    /**
     * @brief Handles polygon for this part of NeoBuild.
     * @return The polygon value.
     */
    std::vector<std::size_t> polygon(points.size());
    for (std::size_t index = 0; index < polygon.size(); ++index)
        polygon[index] = index;
    const bool counterClockwise = BuildGLPolygonArea(points) > 0.0;

    std::size_t safety = 0;
    while (polygon.size() > 3 && safety++ < points.size() * points.size())
    {
        bool clipped = false;
        for (std::size_t index = 0; index < polygon.size(); ++index)
        {
            const std::size_t previous = polygon[(index + polygon.size() - 1) % polygon.size()];
            const std::size_t current = polygon[index];
            const std::size_t next = polygon[(index + 1) % polygon.size()];
            const double cross = BuildGLCross(points[previous], points[current], points[next]);
            if ((counterClockwise && cross <= 1.0e-8) || (!counterClockwise && cross >= -1.0e-8))
                continue;

            bool containsPoint = false;
            for (const std::size_t candidate : polygon)
            {
                if (candidate == previous || candidate == current || candidate == next) continue;
                if (BuildGLPointInTriangle(points[candidate], points[previous], points[current], points[next]))
                {
                    containsPoint = true;
                    break;
                }
            }
            if (containsPoint) continue;

            if (counterClockwise) triangles.push_back({ previous, current, next });
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            else triangles.push_back({ next, current, previous });
            /**
             * @brief Handles erase for this part of NeoBuild.
             * @return The erase value.
             */
            polygon.erase(polygon.begin() + static_cast<std::ptrdiff_t>(index));
            clipped = true;
            break;
        }
        if (!clipped) break;
    }

    if (polygon.size() == 3)
    {
        if (counterClockwise) triangles.push_back({ polygon[0], polygon[1], polygon[2] });
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        else triangles.push_back({ polygon[2], polygon[1], polygon[0] });
    }
    return triangles;
}

#if defined(BUILD_ENGINE_HAS_GLU)
/**
 * @brief Stores or manages the build gl tess vertex data used by this part of the project.
 */
struct BuildGLTessVertex
{
    GLdouble position[3]{};
    GLdouble texture[2]{};
};

/**
 * @brief Stores or manages the build gl tess context data used by this part of the project.
 */
struct BuildGLTessContext
{
    BuildGLCore *gl = nullptr;
    std::deque<BuildGLTessVertex> vertices;
};

/**
 * @brief Handles build gl tess begin for this part of NeoBuild.
 * @param primitive The primitive value used by this operation.
 * @param polygonData The polygon data value used by this operation.
 */
static void CALLBACK BuildGLTessBegin(GLenum primitive, void *polygonData)
{
    static_cast<BuildGLTessContext *>(polygonData)->gl->Begin(primitive);
}

/**
 * @brief Handles build gl tess vertex callback for this part of NeoBuild.
 * @param vertexData The vertex data value used by this operation.
 * @param polygonData The polygon data value used by this operation.
 */
static void CALLBACK BuildGLTessVertexCallback(void *vertexData, void *polygonData)
{
    BuildGLCore *gl = static_cast<BuildGLTessContext *>(polygonData)->gl;
    const auto *vertex = static_cast<const BuildGLTessVertex *>(vertexData);
    /**
     * @brief Handles tex coord2d for this part of NeoBuild.
     * @param texture The texture value used by this operation.
     * @return The tex coord2d value.
     */
    gl->TexCoord2d(vertex->texture[0], vertex->texture[1]);
    /**
     * @brief Handles vertex3d for this part of NeoBuild.
     * @param position Position in world coordinates.
     * @return The vertex3d value.
     */
    gl->Vertex3d(vertex->position[0], vertex->position[1], vertex->position[2]);
}

/**
 * @brief Handles build gl tess end for this part of NeoBuild.
 * @param polygonData The polygon data value used by this operation.
 */
static void CALLBACK BuildGLTessEnd(void *polygonData)
{
    static_cast<BuildGLTessContext *>(polygonData)->gl->End();
}

/**
 * @brief Handles build gl tess combine for this part of NeoBuild.
 * @param coordinates The coordinates value used by this operation.
 * @param vertexData The vertex data value used by this operation.
 * @param weights The weights value used by this operation.
 * @param output The output value used by this operation.
 * @param polygonData The polygon data value used by this operation.
 */
static void CALLBACK BuildGLTessCombine(GLdouble coordinates[3], void *vertexData[4],
                                        GLfloat weights[4], void **output, void *polygonData)
{
    auto *context = static_cast<BuildGLTessContext *>(polygonData);
    /**
     * @brief Handles emplace_back for this part of NeoBuild.
     * @return The emplace_back value.
     */
    context->vertices.emplace_back();
    BuildGLTessVertex &vertex = context->vertices.back();
    std::copy_n(coordinates, 3, vertex.position);

    for (std::size_t source = 0; source < 4; ++source)
    {
        if (!vertexData[source]) continue;
        const auto *input = static_cast<const BuildGLTessVertex *>(vertexData[source]);
        for (std::size_t axis = 0; axis < 2; ++axis)
            vertex.texture[axis] += input->texture[axis] * weights[source];
    }
    *output = &vertex;
}
#endif

/**
 * @brief Handles build gl collect sector contours for this part of NeoBuild.
 * @param world Map and world data used by this operation.
 * @param sector Map sector used by this query.
 * @return The build gl collect sector contours value.
 */
static std::vector<std::vector<BuildGLPoint2>> BuildGLCollectSectorContours(
    const BuildWorld &world, const BuildSector &sector)
{
    std::vector<std::vector<BuildGLPoint2>> contours;
    const std::uint64_t first = sector.firstWall;
    const std::uint64_t end = first + sector.wallCount;
    if (end > world.walls.size()) return contours;

    /**
     * @brief Handles visited for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> visited(static_cast<std::size_t>(sector.wallCount), false);
    for (std::uint64_t start = first; start < end; ++start)
    {
        const std::size_t localStart = static_cast<std::size_t>(start - first);
        if (visited[localStart]) continue;
        std::vector<BuildGLPoint2> contour;
        std::uint64_t current = start;
        for (std::uint64_t count = 0; count < sector.wallCount; ++count)
        {
            if (current < first || current >= end) break;
            const std::size_t local = static_cast<std::size_t>(current - first);
            if (visited[local] && current != start) break;
            visited[local] = true;
            const BuildWall &wall = world.walls[static_cast<std::size_t>(current)];
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            contour.push_back({ static_cast<double>(wall.x), static_cast<double>(wall.y) });
            if (wall.point2 == start) break;
            current = wall.point2;
        }

        std::vector<BuildGLPoint2> clean;
        /**
         * @brief Handles reserve for this part of NeoBuild.
         * @return The reserve value.
         */
        clean.reserve(contour.size());
        for (const BuildGLPoint2 &point : contour)
        {
            if (!clean.empty() && std::abs(clean.back().x - point.x) < 1.0e-8 &&
                std::abs(clean.back().y - point.y) < 1.0e-8)
                continue;
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param point The point value used by this operation.
             * @return The push_back value.
             */
            clean.push_back(point);
        }
        if (clean.size() >= 2 &&
            std::abs(clean.front().x - clean.back().x) < 1.0e-8 &&
            std::abs(clean.front().y - clean.back().y) < 1.0e-8)
            /**
             * @brief Handles pop_back for this part of NeoBuild.
             * @return The pop_back value.
             */
            clean.pop_back();
        if (clean.size() >= 3 && std::abs(BuildGLPolygonArea(clean)) > 1.0e-8)
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            contours.push_back(std::move(clean));
    }
    return contours;
}

/**
 * @brief Handles build gl shade for this part of NeoBuild.
 * @param shade The shade value used by this operation.
 * @return The build gl shade value.
 */
static float BuildGLShade(std::int8_t shade) noexcept
{
    return std::clamp(1.0f - static_cast<float>(shade) / 64.0f, 0.18f, 1.25f);
}

/**
 * @brief Handles build gl shade multiplier for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param shade The shade value used by this operation.
 * @return The build gl shade multiplier value.
 */
static float BuildGLShadeMultiplier(const BuildEngineImports *imports,
                                    std::int8_t shade) noexcept
{
    if (imports && imports->palette && imports->palette->HasShadeTables() && shade >= 0)
        return 1.0f;
    return BuildGLShade(shade);
}

/**
 * @brief Handles build gl animated tile for this part of NeoBuild.
 * @param imports Engine services supplied when the game module starts.
 * @param world Map and world data used by this operation.
 * @param tileIndex The tile index value used by this operation.
 * @return The build gl animated tile value.
 */
static std::size_t BuildGLAnimatedTile(const BuildEngineImports *imports,
                                       const BuildWorld &world, std::size_t tileIndex) noexcept
{
    if (!imports || !imports->art) return tileIndex;
    return imports->art->GetAnimatedTile(tileIndex, world.animationClock);
}

BuildOpenGLRenderer::BuildOpenGLRenderer() = default;

/**
 * @brief Handles ~build open gl renderer for this part of NeoBuild.
 * @return The ~build open gl renderer value.
 */
BuildOpenGLRenderer::~BuildOpenGLRenderer() = default;

bool BuildOpenGLRenderer::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    if (!imports.world || !imports.assets || !imports.palette || !imports.geometry)
    {
        BuildModule::Shutdown();
        return false;
    }
    gl_ = std::make_unique<BuildGLCore>();
    std::string error;
    if (!gl_->Initialize(&error))
    {
        if (imports.console)
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @param error Receives a readable explanation if the operation fails.
             * @return The add log value.
             */
            imports.console->AddLog("OpenGL renderer: " + error);
        /**
         * @brief Handles reset for this part of NeoBuild.
         * @return The reset value.
         */
        gl_.reset();
        BuildModule::Shutdown();
        return false;
    }
    viewport_ = imports.world->viewport;
    resourceRevision_ = imports.world->resourceRevision;
    return true;
}

void BuildOpenGLRenderer::Shutdown() noexcept
{
    // GL resources must be released while the host context is current. If the
    // caller shuts down after destroying the context, there is no safe GL call.
    // The host should call Shutdown() before releasing its context.
    std::vector<unsigned int> handles;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    handles.reserve(textures_.size() + mirrorTextures_.size());
    for (const auto &entry : textures_) handles.push_back(entry.second);
    for (const auto &entry : mirrorTextures_)
        if (entry.second.handle != 0) handles.push_back(entry.second.handle);
    if (gl_ && !handles.empty())
        /**
         * @brief Handles delete textures for this part of NeoBuild.
         * @return The delete textures value.
         */
        gl_->DeleteTextures(static_cast<GLsizei>(handles.size()), handles.data());
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    textures_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    mirrorTextures_.clear();
    if (gl_)
    {
        /**
         * @brief Releases this object's resources and clears its active state.
         * @return The shutdown value.
         */
        gl_->Shutdown();
        /**
         * @brief Handles reset for this part of NeoBuild.
         * @return The reset value.
         */
        gl_.reset();
    }
    frameActive_ = false;
    BuildModule::Shutdown();
}

bool BuildOpenGLRenderer::Resize(const BuildViewport &viewport)
{
    if (viewport.width == 0 || viewport.height == 0) return false;
    viewport_ = viewport;
    return true;
}

bool BuildOpenGLRenderer::ConfigureCamera(const BuildCamera &camera, bool reflected)
{
    const double aspect = viewport_.aspect > 0.0
        ? viewport_.aspect
        : static_cast<double>(viewport_.width) / static_cast<double>(viewport_.height);
    const double horizontalFov = std::clamp(camera.fieldOfView, 30.0, 140.0);
    const double verticalFov = 2.0 * std::atan(std::tan(horizontalFov * BuildGLPi / 360.0) / aspect);
    const double nearPlane = std::clamp(camera.nearClipPlane, 0.001, 1000.0);
    const double farPlane = std::clamp(camera.farClipPlane, nearPlane + 1.0, 10000000.0);
    const double halfHeight = std::tan(verticalFov * 0.5) * nearPlane;
    const double halfWidth = halfHeight * aspect;
    const double horizon = static_cast<double>(std::clamp(camera.horizon, 0, 200)) / 200.0;
    const double frustumTop = halfHeight * 2.0 * horizon;
    const double frustumBottom = frustumTop - halfHeight * 2.0;

    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_PROJECTION The bgl_projection value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_PROJECTION);
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();
    /**
     * @brief Handles frustum for this part of NeoBuild.
     * @param halfWidth The half width value used by this operation.
     * @param halfWidth The half width value used by this operation.
     * @param frustumBottom The frustum bottom value used by this operation.
     * @param frustumTop The frustum top value used by this operation.
     * @param nearPlane The near plane value used by this operation.
     * @param farPlane The far plane value used by this operation.
     * @return The frustum value.
     */
    gl_->Frustum(-halfWidth, halfWidth, frustumBottom, frustumTop, nearPlane, farPlane);

    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();
    // ReflectCameraAcrossWall already reflects both camera position and yaw.
    // A second model-view reflection would undo the horizontal mirror image.
    (void)reflected;
    const double angle = static_cast<double>(camera.angle & 2047) * (360.0 / 2048.0);
    /**
     * @brief Handles rotated for this part of NeoBuild.
     * @param angle The angle value used by this operation.
     * @return The rotated value.
     */
    gl_->Rotated(90.0 + angle, 0.0, 1.0, 0.0);
    /**
     * @brief Handles rotated for this part of NeoBuild.
     * @param rollDegrees The roll degrees value used by this operation.
     * @return The rotated value.
     */
    gl_->Rotated(camera.rollDegrees, 0.0, 0.0, 1.0);
    const BuildVector3 cameraPosition = BuildGLToWorld(camera.position);
    /**
     * @brief Handles translated for this part of NeoBuild.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param z The z value used by this operation.
     * @return The translated value.
     */
    gl_->Translated(-cameraPosition.x, -cameraPosition.y, -cameraPosition.z);

    /**
     * @brief Handles color4f for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The color4f value.
     */
    gl_->Color4f(1.0f, 1.0f, 1.0f, 1.0f);
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::BeginFrame(const BuildWorld &world, const BuildCamera &camera)
{
    if (!IsInitialized() || viewport_.width == 0 || viewport_.height == 0)
        return false;
    if (resourceRevision_ != world.resourceRevision)
    {
        /**
         * @brief Handles invalidate textures for this part of NeoBuild.
         * @return The invalidate textures value.
         */
        InvalidateTextures();
        resourceRevision_ = world.resourceRevision;
    }

    /**
     * @brief Handles reset state for this part of NeoBuild.
     * @return The reset state value.
     */
    gl_->ResetState();
    // World textures use nearest filtering in high-detail mode and bilinear
    // filtering otherwise. Sky, mirrors and overlays override this locally.
    /**
     * @brief Sets the sampler to the value supplied by the caller.
     * @param LinearRepeat The linear repeat value used by this operation.
     * @return The set sampler value.
     */
    gl_->SetSampler(world.detailHigh ? BuildGLCore::Sampler::NearestRepeat
                                     : BuildGLCore::Sampler::LinearRepeat);
    viewportOffsetX_ = static_cast<std::int32_t>(viewport_.x);
    viewportOffsetY_ = static_cast<std::int32_t>(viewport_.y);
    /**
     * @brief Handles viewport for this part of NeoBuild.
     * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
     * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
     * @return The viewport value.
     */
    gl_->Viewport(viewportOffsetX_, viewportOffsetY_,
                  static_cast<GLsizei>(viewport_.width),
                  static_cast<GLsizei>(viewport_.height));
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_SCISSOR_TEST);
    /**
     * @brief Handles scissor for this part of NeoBuild.
     * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
     * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
     * @return The scissor value.
     */
    gl_->Scissor(viewportOffsetX_, viewportOffsetY_,
                 static_cast<GLsizei>(viewport_.width),
                 static_cast<GLsizei>(viewport_.height));
    /**
     * @brief Clears color and removes its previous state.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The clear color value.
     */
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @param GL_DEPTH_BUFFER_BIT The gl_depth_buffer_bit value used by this operation.
     * @return The clear value.
     */
    gl_->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth func for this part of NeoBuild.
     * @param GL_LEQUAL The gl_lequal value used by this operation.
     * @return The depth func value.
     */
    gl_->DepthFunc(GL_LEQUAL);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_CULL_FACE The gl_cull_face value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_CULL_FACE);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_TEXTURE_2D);
    activeCamera_ = camera;
    reflectedView_ = false;
    frameActive_ = ConfigureCamera(camera, false);
    return frameActive_;
}

bool BuildOpenGLRenderer::BindTile(std::size_t tileIndex, std::uint8_t paletteIndex,
                                    std::int8_t shade)
{
    if (!imports_ || !imports_->assets || !imports_->world || tileIndex >= BuildMaxTiles)
        return false;

    const BuildTile *tile = imports_->assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0 || tile->pixels.empty() ||
        static_cast<std::uint64_t>(tile->width) * tile->height != tile->pixels.size())
        return false;

    const bool useShadeTables = imports_->palette && imports_->palette->HasShadeTables();
    const std::uint16_t shadeCount = useShadeTables ? imports_->palette->GetShadeCount() : 0;
    const std::uint8_t shadeLevel = useShadeTables
        ? static_cast<std::uint8_t>(std::clamp<int>(shade, 0,
            static_cast<int>(shadeCount) - 1)) : 0;
    const std::uint64_t key = (static_cast<std::uint64_t>(tileIndex) << 16u) |
        (static_cast<std::uint64_t>(paletteIndex) << 8u) | shadeLevel;
    const auto existing = textures_.find(key);
    if (existing != textures_.end())
    {
        /**
         * @brief Handles bind texture for this part of NeoBuild.
         * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
         * @param second The second value used by this operation.
         * @return The bind texture value.
         */
        gl_->BindTexture(GL_TEXTURE_2D, existing->second);
        return true;
    }

    const std::size_t pixelCount = static_cast<std::size_t>(tile->width) * tile->height;
    /**
     * @brief Handles rgba for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The rgba value.
     */
    std::vector<std::uint8_t> rgba(pixelCount * 4u, 255);
    const std::array<std::uint8_t, 768> *palette = imports_->palette->GetLookup(paletteIndex);
    const std::array<std::uint8_t, 768> &basePalette = palette
        ? *palette : imports_->world->palette;

    // ART pixels are stored column-major: x * height + y.
    for (std::size_t y = 0; y < tile->height; ++y)
    {
        for (std::size_t x = 0; x < tile->width; ++x)
        {
            const std::uint8_t index = tile->pixels[x * tile->height + y];
            const std::size_t destination = (y * tile->width + x) * 4u;
            if (index == 255)
            {
                rgba[destination + 0] = 0;
                rgba[destination + 1] = 0;
                rgba[destination + 2] = 0;
                rgba[destination + 3] = 0;
                continue;
            }

            const std::uint8_t shadedIndex = useShadeTables
                /**
                 * @brief Returns the current shade color.
                 * @param shadeLevel The shade level value used by this operation.
                 * @param index Index of the item to read or update.
                 * @return The get shade color value.
                 */
                ? imports_->palette->GetShadeColor(shadeLevel, index) : index;
            const std::size_t colorOffset = static_cast<std::size_t>(shadedIndex) * 3u;
            for (std::size_t channel = 0; channel < 3; ++channel)
            {
                const unsigned int component = basePalette[colorOffset + channel];
                rgba[destination + channel] = static_cast<std::uint8_t>(
                    component <= 63u ? component * 4u : component);
            }
            rgba[destination + 3] = 255;
        }
    }

    unsigned int texture = 0;
    /**
     * @brief Handles gen textures for this part of NeoBuild.
     * @param texture The texture value used by this operation.
     * @return The gen textures value.
     */
    gl_->GenTextures(1, &texture);
    if (texture == 0) return false;
    /**
     * @brief Handles bind texture for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The bind texture value.
     */
    gl_->BindTexture(GL_TEXTURE_2D, texture);
    /**
     * @brief Handles pixel storei for this part of NeoBuild.
     * @param GL_UNPACK_ALIGNMENT The gl_unpack_alignment value used by this operation.
     * @return The pixel storei value.
     */
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    /**
     * @brief Handles tex image2 d for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @param GL_RGBA The gl_rgba value used by this operation.
     * @return The tex image2 d value.
     */
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 static_cast<GLsizei>(tile->width), static_cast<GLsizei>(tile->height),
                 /**
                  * @brief Handles data for this part of NeoBuild.
                  * @return The data value.
                  */
                 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    if (gl_->GetError() != GL_NO_ERROR)
    {
        /**
         * @brief Handles delete textures for this part of NeoBuild.
         * @param texture The texture value used by this operation.
         * @return The delete textures value.
         */
        gl_->DeleteTextures(1, &texture);
        return false;
    }
    /**
     * @brief Handles emplace for this part of NeoBuild.
     * @param key The key value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The emplace value.
     */
    textures_.emplace(key, texture);
    return true;
}

void BuildOpenGLRenderer::DrawWallSpan(
    const BuildWall &textureWall, std::size_t tileIndex, std::uint8_t paletteIndex,
    std::int8_t shade, bool maskedPass, double alpha,
    double x1, double y1, double x2, double y2,
    double top1, double top2, double bottom1, double bottom2,
    double referenceTop1, double referenceTop2,
    double referenceBottom1, double referenceBottom2)
{
    if (tileIndex >= BuildMaxTiles ||
        (bottom1 <= top1 && bottom2 <= top2) || !BindTile(tileIndex, paletteIndex, shade))
        return;

    const BuildTile *tile = imports_ && imports_->assets
        /**
         * @brief Returns the current tile.
         * @param tileIndex The tile index value used by this operation.
         * @return The get tile value.
         */
        ? imports_->assets->GetTile(tileIndex) : nullptr;
    if (!tile || tile->width == 0 || tile->height == 0) return;

    const double tileWidth = static_cast<double>(tile->width);
    const double tileHeight = static_cast<double>(tile->height);
    const BuildWallTextureCoordinates textureCoordinates = BuildWallTextureMapping::Map(
        textureWall, top1, top2, bottom1, bottom2,
        referenceTop1, referenceTop2, referenceBottom1, referenceBottom2,
        tileWidth, tileHeight);
    const double u0 = textureCoordinates.u0;
    const double u1 = textureCoordinates.u1;
    const double vTop1 = textureCoordinates.vTop1;
    const double vTop2 = textureCoordinates.vTop2;
    const double vBottom1 = textureCoordinates.vBottom1;
    const double vBottom2 = textureCoordinates.vBottom2;

    const bool forcefield = maskedPass && (textureWall.flags & 32u) != 0;
    const bool translucent = maskedPass &&
        (((textureWall.flags & 128u) != 0) || forcefield);
    if (maskedPass)
    {
        /**
         * @brief Handles enable for this part of NeoBuild.
         * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
         * @return The enable value.
         */
        gl_->Enable(BGL_ALPHA_TEST);
        /**
         * @brief Handles alpha func for this part of NeoBuild.
         * @param GL_GREATER The gl_greater value used by this operation.
         * @param f The f value used by this operation.
         * @return The alpha func value.
         */
        gl_->AlphaFunc(GL_GREATER, 0.05f);
    }
    else
    {
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(BGL_ALPHA_TEST);
    }

    if (translucent)
    {
        /**
         * @brief Handles enable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The enable value.
         */
        gl_->Enable(GL_BLEND);
        /**
         * @brief Handles blend func for this part of NeoBuild.
         * @param GL_SRC_ALPHA The gl_src_alpha value used by this operation.
         * @param GL_ONE_MINUS_SRC_ALPHA The gl_one_minus_src_alpha value used by this operation.
         * @return The blend func value.
         */
        gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        /**
         * @brief Handles depth mask for this part of NeoBuild.
         * @param GL_FALSE The gl_false value used by this operation.
         * @return The depth mask value.
         */
        gl_->DepthMask(GL_FALSE);
    }
    else
    {
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(GL_BLEND);
        /**
         * @brief Handles depth mask for this part of NeoBuild.
         * @param GL_TRUE The gl_true value used by this operation.
         * @return The depth mask value.
         */
        gl_->DepthMask(GL_TRUE);
    }

    const float brightness = BuildGLShadeMultiplier(imports_, shade);
    const float opacity = translucent ? static_cast<float>(std::clamp(alpha, 0.0, 1.0)) : 1.0f;
    /**
     * @brief Handles color4f for this part of NeoBuild.
     * @param brightness The brightness value used by this operation.
     * @param brightness The brightness value used by this operation.
     * @param brightness The brightness value used by this operation.
     * @param opacity The opacity value used by this operation.
     * @return The color4f value.
     */
    gl_->Color4f(brightness, brightness, brightness, opacity);

    const BuildVector3 a = BuildGLToWorld({ x1, y1, top1 });
    const BuildVector3 b = BuildGLToWorld({ x2, y2, top2 });
    const BuildVector3 c = BuildGLToWorld({ x2, y2, bottom2 });
    const BuildVector3 d = BuildGLToWorld({ x1, y1, bottom1 });
    /**
     * @brief Handles begin for this part of NeoBuild.
     * @param GL_QUADS The gl_quads value used by this operation.
     * @return The begin value.
     */
    gl_->Begin(GL_QUADS);
    /**
     * @brief Handles tex coord2d for this part of NeoBuild.
     * @param u0 The u0 value used by this operation.
     * @param vTop1 The v top1 value used by this operation.
     * @return The tex coord2d value.
     */
    gl_->TexCoord2d(u0, vTop1); gl_->Vertex3d(a.x, a.y, a.z);
    /**
     * @brief Handles tex coord2d for this part of NeoBuild.
     * @param u1 The u1 value used by this operation.
     * @param vTop2 The v top2 value used by this operation.
     * @return The tex coord2d value.
     */
    gl_->TexCoord2d(u1, vTop2); gl_->Vertex3d(b.x, b.y, b.z);
    /**
     * @brief Handles tex coord2d for this part of NeoBuild.
     * @param u1 The u1 value used by this operation.
     * @param vBottom2 The v bottom2 value used by this operation.
     * @return The tex coord2d value.
     */
    gl_->TexCoord2d(u1, vBottom2); gl_->Vertex3d(c.x, c.y, c.z);
    /**
     * @brief Handles tex coord2d for this part of NeoBuild.
     * @param u0 The u0 value used by this operation.
     * @param vBottom1 The v bottom1 value used by this operation.
     * @return The tex coord2d value.
     */
    gl_->TexCoord2d(u0, vBottom1); gl_->Vertex3d(d.x, d.y, d.z);
    /**
     * @brief Handles end for this part of NeoBuild.
     * @return The end value.
     */
    gl_->End();

    if (translucent)
    {
        /**
         * @brief Handles depth mask for this part of NeoBuild.
         * @param GL_TRUE The gl_true value used by this operation.
         * @return The depth mask value.
         */
        gl_->DepthMask(GL_TRUE);
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(GL_BLEND);
    }
}

void BuildOpenGLRenderer::DrawParallaxSky(const BuildWorld &world)
{
    if (!imports_ || !imports_->portalVisibility || world.sectors.empty()) return;

    const auto hasParallaxSurface = [](const BuildSector &candidate)
    {
        return ((candidate.ceilingFlags | candidate.floorFlags) & 1u) != 0;
    };
    std::int32_t selectedSector = activeCamera_.sector;
    const auto &visibleStates = imports_->portalVisibility->GetSectorStates();
    if (selectedSector < 0 || static_cast<std::size_t>(selectedSector) >= world.sectors.size() ||
        static_cast<std::size_t>(selectedSector) >= visibleStates.size() ||
        !visibleStates[static_cast<std::size_t>(selectedSector)].visible ||
        /**
         * @brief Handles has parallax surface for this part of NeoBuild.
         * @param sectors The sectors value used by this operation.
         * @return The has parallax surface value.
         */
        !hasParallaxSurface(world.sectors[static_cast<std::size_t>(selectedSector)]))
    {
        selectedSector = -1;
        for (std::size_t index = 0; index < world.sectors.size() && index < visibleStates.size(); ++index)
        {
            if (visibleStates[index].visible && hasParallaxSurface(world.sectors[index]))
            {
                selectedSector = static_cast<std::int32_t>(index);
                break;
            }
        }
    }
    if (selectedSector < 0 || static_cast<std::size_t>(selectedSector) >= world.sectors.size()) return;

    const BuildSector &sector = world.sectors[static_cast<std::size_t>(selectedSector)];
    const bool ceiling = (sector.ceilingFlags & 1u) != 0;
    const bool floor = (sector.floorFlags & 1u) != 0;
    if (!ceiling && !floor) return;

    const std::int16_t sourceTexture = ceiling ? sector.ceilingTexture : sector.floorTexture;
    const std::int8_t skyShade = ceiling ? sector.ceilingShade : sector.floorShade;
    const std::uint8_t skyPalette = ceiling ? sector.ceilingPalette : sector.floorPalette;
    const std::uint16_t skyFlags = ceiling ? sector.ceilingFlags : sector.floorFlags;
    const std::uint8_t xPan = ceiling ? sector.ceilingXPan : sector.floorXPan;
    const std::uint8_t yPan = ceiling ? sector.ceilingYPan : sector.floorYPan;
    const std::size_t baseTile = sourceTexture >= 0
        ? static_cast<std::size_t>(sourceTexture) : 0u;
    if (baseTile >= world.tiles.size()) return;

    const int skyBits = std::clamp(static_cast<int>(world.parallaxTileBits), 0, 8);
    const int tileCount = 1 << skyBits;
    const auto tileForSlot = [&](int slot)
    {
        const int normalizedSlot = tileCount > 1 ? slot & (tileCount - 1) : 0;
        const std::int64_t candidate = static_cast<std::int64_t>(baseTile) +
            world.parallaxTileOffsets[static_cast<std::size_t>(normalizedSlot)];
        const std::size_t tile = candidate >= 0 && static_cast<std::uint64_t>(candidate) < world.tiles.size()
            ? static_cast<std::size_t>(candidate) : baseTile;
        return BuildGLAnimatedTile(imports_, world, tile);
    };

    const std::size_t firstTileIndex = tileForSlot(0);
    const BuildTile *firstTile = imports_->assets->GetTile(firstTileIndex);
    const double firstTileWidth = firstTile && firstTile->width > 0 ? firstTile->width : 64.0;
    const double firstTileHeight = firstTile && firstTile->height > 0 ? firstTile->height : 64.0;
    const double screenWidth = static_cast<double>(viewport_.width);
    const double screenHeight = static_cast<double>(viewport_.height);
    const double horizontalFov = std::clamp(activeCamera_.fieldOfView, 45.0, 140.0) *
        (BuildGLPi / 180.0);
    const double tangentHalfFov = std::tan(horizontalFov * 0.5);
    const double yaw = static_cast<double>(activeCamera_.angle & 2047) * (2.0 * BuildGLPi / 2048.0);
    const double xPanTiles = static_cast<double>(xPan) / std::max(1.0, firstTileWidth);
    const auto positiveModulo = [](double value, double modulus)
    {
        if (modulus <= 0.0) return 0.0;
        value = std::fmod(value, modulus);
        return value < 0.0 ? value + modulus : value;
    };
    const auto skyPositionForX = [&](double screenX)
    {
        const double ndc = (screenX / screenWidth) * 2.0 - 1.0;
        const double columnAngle = yaw + std::atan(ndc * tangentHalfFov);
        return positiveModulo((columnAngle / (2.0 * BuildGLPi)) * tileCount + xPanTiles,
                              static_cast<double>(tileCount));
    };

    // Texels are kept square: one screen pixel covers as many tile rows as it
    // covers tile columns at the center of the view. parallaxYScale of 65536 is
    // the square case, and other values stretch the sky vertically.
    constexpr double virtualHeight = 200.0;
    const double columnsPerRadian = (firstTileWidth * tileCount) / (2.0 * BuildGLPi);
    const double radiansPerPixel = 2.0 * tangentHalfFov / screenWidth;
    const double yScale = std::clamp(static_cast<double>(world.parallaxYScale) / 65536.0,
                                     0.125, 8.0);
    const double rowsPerPixel = columnsPerRadian * radiansPerPixel * yScale;
    const double horizonY = static_cast<double>(activeCamera_.horizon) * screenHeight / virtualHeight;
    const double yPanPixels = static_cast<double>(yPan) +
        static_cast<double>(world.parallaxYOffset) / 65536.0 * firstTileHeight;
    double v0 = ((0.0 - horizonY) * rowsPerPixel +
                 firstTileHeight * 0.5 + yPanPixels) / firstTileHeight;
    double v1 = ((screenHeight - horizonY) * rowsPerPixel +
                 firstTileHeight * 0.5 + yPanPixels) / firstTileHeight;
    if ((skyFlags & 32u) != 0)
    {
        v0 = -v0;
        v1 = -v1;
    }

    /**
     * @brief Handles push state for this part of NeoBuild.
     * @return The push state value.
     */
    gl_->PushState();
    // Sky tiles are stretched several times over, so smooth them to avoid tall
    // blocky texels.
    /**
     * @brief Sets the sampler to the value supplied by the caller.
     * @param LinearRepeat The linear repeat value used by this operation.
     * @return The set sampler value.
     */
    gl_->SetSampler(BuildGLCore::Sampler::LinearRepeat);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_FALSE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_BLEND);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_TEXTURE_2D);
    /**
     * @brief Handles color4f for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @return The color4f value.
     */
    gl_->Color4f(BuildGLShadeMultiplier(imports_, skyShade),
              /**
               * @brief Handles build gl shade multiplier for this part of NeoBuild.
               * @param imports_ The imports_ value used by this operation.
               * @param skyShade The sky shade value used by this operation.
               * @return The build gl shade multiplier value.
               */
              BuildGLShadeMultiplier(imports_, skyShade),
              /**
               * @brief Handles build gl shade multiplier for this part of NeoBuild.
               * @param imports_ The imports_ value used by this operation.
               * @param skyShade The sky shade value used by this operation.
               * @return The build gl shade multiplier value.
               */
              BuildGLShadeMultiplier(imports_, skyShade), 1.0f);

    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_PROJECTION The bgl_projection value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_PROJECTION);
    /**
     * @brief Handles push matrix for this part of NeoBuild.
     * @return The push matrix value.
     */
    gl_->PushMatrix();
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();
    /**
     * @brief Handles ortho for this part of NeoBuild.
     * @param screenWidth The screen width value used by this operation.
     * @param screenHeight The screen height value used by this operation.
     * @return The ortho value.
     */
    gl_->Ortho(0.0, screenWidth, screenHeight, 0.0, -1.0, 1.0);
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles push matrix for this part of NeoBuild.
     * @return The push matrix value.
     */
    gl_->PushMatrix();
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();

    std::size_t boundTile = std::numeric_limits<std::size_t>::max();
    bool batchActive = false;
    for (std::int32_t x = 0; x < static_cast<std::int32_t>(viewport_.width); ++x)
    {
        const double p0 = skyPositionForX(static_cast<double>(x));
        const double p1 = skyPositionForX(static_cast<double>(x + 1));
        const double midpoint = skyPositionForX(static_cast<double>(x) + 0.5);
        const int baseSlot = static_cast<int>(std::floor(midpoint));
        const std::size_t tileIndex = tileForSlot(baseSlot);
        if (tileIndex != boundTile)
        {
            if (batchActive)
            {
                /**
                 * @brief Handles end for this part of NeoBuild.
                 * @return The end value.
                 */
                gl_->End();
                batchActive = false;
            }
            if (!BindTile(tileIndex, skyPalette, skyShade))
            {
                boundTile = std::numeric_limits<std::size_t>::max();
                continue;
            }
            boundTile = tileIndex;
            // Sky tiles are stretched several times over, so smooth them to avoid
            // tall blocky texels. They are never used as wall or floor textures.
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            batchActive = true;
        }
        if (!batchActive) continue;

        float u0 = static_cast<float>(p0 - std::floor(midpoint));
        float u1 = static_cast<float>(p1 - std::floor(midpoint));
        u0 = std::clamp(u0, 0.0f, 1.0f);
        u1 = std::clamp(u1, 0.0f, 1.0f);
        if ((skyFlags & 16u) != 0)
        {
            u0 = 1.0f - u0;
            u1 = 1.0f - u1;
        }
        /**
         * @brief Handles tex coord2f for this part of NeoBuild.
         * @param u0 The u0 value used by this operation.
         * @return The tex coord2f value.
         */
        gl_->TexCoord2f(u0, static_cast<float>(v0)); gl_->Vertex2f(static_cast<float>(x), 0.0f);
        /**
         * @brief Handles tex coord2f for this part of NeoBuild.
         * @param u1 The u1 value used by this operation.
         * @return The tex coord2f value.
         */
        gl_->TexCoord2f(u1, static_cast<float>(v0)); gl_->Vertex2f(static_cast<float>(x + 1), 0.0f);
        /**
         * @brief Handles tex coord2f for this part of NeoBuild.
         * @param u1 The u1 value used by this operation.
         * @return The tex coord2f value.
         */
        gl_->TexCoord2f(u1, static_cast<float>(v1)); gl_->Vertex2f(static_cast<float>(x + 1), static_cast<float>(screenHeight));
        /**
         * @brief Handles tex coord2f for this part of NeoBuild.
         * @param u0 The u0 value used by this operation.
         * @return The tex coord2f value.
         */
        gl_->TexCoord2f(u0, static_cast<float>(v1)); gl_->Vertex2f(static_cast<float>(x), static_cast<float>(screenHeight));
    }
    if (batchActive) gl_->End();

    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles pop matrix for this part of NeoBuild.
     * @return The pop matrix value.
     */
    gl_->PopMatrix();
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_PROJECTION The bgl_projection value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_PROJECTION);
    /**
     * @brief Handles pop matrix for this part of NeoBuild.
     * @return The pop matrix value.
     */
    gl_->PopMatrix();
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles pop state for this part of NeoBuild.
     * @return The pop state value.
     */
    gl_->PopState();
}

void BuildOpenGLRenderer::DrawSectorSurface(std::size_t sectorIndex, bool ceiling)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;
    const BuildWorld &world = *imports_->world;
    if (sectorIndex >= world.sectors.size()) return;
    const BuildSector &sector = world.sectors[sectorIndex];
    if (sector.wallCount < 3 ||
        static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount > world.walls.size())
        return;

    const std::uint16_t surfaceFlags = ceiling ? sector.ceilingFlags : sector.floorFlags;
    if ((surfaceFlags & 1u) != 0) return;

    const std::vector<std::vector<BuildGLPoint2>> contours =
        /**
         * @brief Handles build gl collect sector contours for this part of NeoBuild.
         * @param world Map and world data used by this operation.
         * @param sector Map sector used by this query.
         * @return The build gl collect sector contours value.
         */
        BuildGLCollectSectorContours(world, sector);
    if (contours.empty()) return;

    const std::int16_t texture = ceiling ? sector.ceilingTexture : sector.floorTexture;
    const std::uint8_t palette = ceiling ? sector.ceilingPalette : sector.floorPalette;
    const std::int8_t shade = ceiling ? sector.ceilingShade : sector.floorShade;
    const std::size_t baseTile = texture >= 0 ? static_cast<std::size_t>(texture) : BuildMaxTiles;
    const std::size_t tileIndex = baseTile < BuildMaxTiles
        /**
         * @brief Handles build gl animated tile for this part of NeoBuild.
         * @param imports_ The imports_ value used by this operation.
         * @param world Map and world data used by this operation.
         * @param baseTile The base tile value used by this operation.
         * @return The build gl animated tile value.
         */
        ? BuildGLAnimatedTile(imports_, world, baseTile) : baseTile;
    const bool textured = tileIndex < BuildMaxTiles && BindTile(tileIndex, palette, shade);
    const BuildTile *surfaceTile = textured ? imports_->assets->GetTile(tileIndex) : nullptr;
    const double textureWidth = surfaceTile && surfaceTile->width > 0
        ? static_cast<double>(surfaceTile->width) : 64.0;
    const double textureHeight = surfaceTile && surfaceTile->height > 0
        ? static_cast<double>(surfaceTile->height) : 64.0;
    if (textured) gl_->Enable(GL_TEXTURE_2D);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The disable value.
     */
    else gl_->Disable(GL_TEXTURE_2D);
    const float brightness = BuildGLShade(shade);
    /**
     * @brief Handles color4f for this part of NeoBuild.
     * @param brightness The brightness value used by this operation.
     * @param brightness The brightness value used by this operation.
     * @param brightness The brightness value used by this operation.
     * @param f The f value used by this operation.
     * @return The color4f value.
     */
    gl_->Color4f(brightness, brightness, brightness, 1.0f);

#if defined(BUILD_ENGINE_HAS_GLU)
    if (contours.size() > 1)
    {
        GLUtesselator *tessellator = gluNewTess();
        if (tessellator)
        {
            BuildGLTessContext context;
            context.gl = gl_.get();
            /**
             * @brief Handles glu tess property for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param GLU_TESS_WINDING_RULE The glu_tess_winding_rule value used by this operation.
             * @param GLU_TESS_WINDING_ODD The glu_tess_winding_odd value used by this operation.
             * @return The glu tess property value.
             */
            gluTessProperty(tessellator, GLU_TESS_WINDING_RULE, GLU_TESS_WINDING_ODD);
            /**
             * @brief Handles glu tess normal for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @return The glu tess normal value.
             */
            gluTessNormal(tessellator, 0.0, 1.0, 0.0);
            /**
             * @brief Handles glu tess callback for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param GLU_TESS_BEGIN_DATA The glu_tess_begin_data value used by this operation.
             * @return The glu tess callback value.
             */
            gluTessCallback(tessellator, GLU_TESS_BEGIN_DATA,
                reinterpret_cast<_GLUfuncptr>(BuildGLTessBegin));
            /**
             * @brief Handles glu tess callback for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param GLU_TESS_VERTEX_DATA The glu_tess_vertex_data value used by this operation.
             * @return The glu tess callback value.
             */
            gluTessCallback(tessellator, GLU_TESS_VERTEX_DATA,
                reinterpret_cast<_GLUfuncptr>(BuildGLTessVertexCallback));
            /**
             * @brief Handles glu tess callback for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param GLU_TESS_END_DATA The glu_tess_end_data value used by this operation.
             * @return The glu tess callback value.
             */
            gluTessCallback(tessellator, GLU_TESS_END_DATA,
                reinterpret_cast<_GLUfuncptr>(BuildGLTessEnd));
            /**
             * @brief Handles glu tess callback for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param GLU_TESS_COMBINE_DATA The glu_tess_combine_data value used by this operation.
             * @return The glu tess callback value.
             */
            gluTessCallback(tessellator, GLU_TESS_COMBINE_DATA,
                reinterpret_cast<_GLUfuncptr>(BuildGLTessCombine));

            /**
             * @brief Handles glu tess begin polygon for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @param context Graphics context used for rendering.
             * @return The glu tess begin polygon value.
             */
            gluTessBeginPolygon(tessellator, &context);
            for (const auto &contour : contours)
            {
                /**
                 * @brief Handles glu tess begin contour for this part of NeoBuild.
                 * @param tessellator The tessellator value used by this operation.
                 * @return The glu tess begin contour value.
                 */
                gluTessBeginContour(tessellator);
                for (const BuildGLPoint2 &point : contour)
                {
                    /**
                     * @brief Handles emplace_back for this part of NeoBuild.
                     * @return The emplace_back value.
                     */
                    context.vertices.emplace_back();
                    BuildGLTessVertex &vertex = context.vertices.back();
                    const double z = ceiling
                        /**
                         * @brief Returns the current ceiling z.
                         * @param x The x value used by this operation.
                         * @param y The y value used by this operation.
                         * @return The get ceiling z value.
                         */
                        ? imports_->geometry->GetCeilingZ(static_cast<std::int32_t>(sectorIndex), point.x, point.y)
                        /**
                         * @brief Returns the current floor z.
                         * @param x The x value used by this operation.
                         * @param y The y value used by this operation.
                         * @return The get floor z value.
                         */
                        : imports_->geometry->GetFloorZ(static_cast<std::int32_t>(sectorIndex), point.x, point.y);
                    const BuildVector3 position = BuildGLToWorld({ point.x, point.y, z });
                    vertex.position[0] = position.x;
                    vertex.position[1] = position.y;
                    vertex.position[2] = position.z;
                    const BuildSurfaceTextureCoordinate textureCoordinate =
                        BuildSurfaceTextureMapping::Map(world, sector, ceiling,
                            point.x, point.y, textureWidth, textureHeight);
                    vertex.texture[0] = textureCoordinate.u;
                    vertex.texture[1] = textureCoordinate.v;
                    /**
                     * @brief Handles glu tess vertex for this part of NeoBuild.
                     * @param tessellator The tessellator value used by this operation.
                     * @param position Position in world coordinates.
                     * @param vertex The vertex value used by this operation.
                     * @return The glu tess vertex value.
                     */
                    gluTessVertex(tessellator, vertex.position, &vertex);
                }
                /**
                 * @brief Handles glu tess end contour for this part of NeoBuild.
                 * @param tessellator The tessellator value used by this operation.
                 * @return The glu tess end contour value.
                 */
                gluTessEndContour(tessellator);
            }
            /**
             * @brief Handles glu tess end polygon for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @return The glu tess end polygon value.
             */
            gluTessEndPolygon(tessellator);
            /**
             * @brief Handles glu delete tess for this part of NeoBuild.
             * @param tessellator The tessellator value used by this operation.
             * @return The glu delete tess value.
             */
            gluDeleteTess(tessellator);
            return;
        }
    }
#endif

    // Ear clipping is deterministic for the usual single-contour BUILD sector.
    // If GLU is unavailable, retain the largest contour as the outer boundary;
    // nested holes require the GLU-enabled backend and are reported in the port notes.
    const auto largest = std::max_element(contours.begin(), contours.end(),
        [](const auto &left, const auto &right)
        {
            return std::abs(BuildGLPolygonArea(left)) < std::abs(BuildGLPolygonArea(right));
        });
    const std::vector<BuildGLPoint2> &points = *largest;
    const auto triangles = BuildGLTriangulate(points);
    if (triangles.empty()) return;

    /**
     * @brief Handles begin for this part of NeoBuild.
     * @param GL_TRIANGLES The gl_triangles value used by this operation.
     * @return The begin value.
     */
    gl_->Begin(GL_TRIANGLES);
    for (const auto &triangle : triangles)
    {
        std::array<std::size_t, 3> order = triangle;
        if (ceiling) std::swap(order[1], order[2]);
        for (const std::size_t index : order)
        {
            const BuildGLPoint2 &point = points[index];
            const double z = ceiling
                /**
                 * @brief Returns the current ceiling z.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The get ceiling z value.
                 */
                ? imports_->geometry->GetCeilingZ(static_cast<std::int32_t>(sectorIndex), point.x, point.y)
                /**
                 * @brief Returns the current floor z.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The get floor z value.
                 */
                : imports_->geometry->GetFloorZ(static_cast<std::int32_t>(sectorIndex), point.x, point.y);
            const BuildSurfaceTextureCoordinate textureCoordinate =
                BuildSurfaceTextureMapping::Map(world, sector, ceiling,
                    point.x, point.y, textureWidth, textureHeight);
            /**
             * @brief Handles tex coord2d for this part of NeoBuild.
             * @param u The u value used by this operation.
             * @param v The v value used by this operation.
             * @return The tex coord2d value.
             */
            gl_->TexCoord2d(textureCoordinate.u, textureCoordinate.v);
            const BuildVector3 vertex = BuildGLToWorld({ point.x, point.y, z });
            /**
             * @brief Handles vertex3d for this part of NeoBuild.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param z The z value used by this operation.
             * @return The vertex3d value.
             */
            gl_->Vertex3d(vertex.x, vertex.y, vertex.z);
        }
    }
    /**
     * @brief Handles end for this part of NeoBuild.
     * @return The end value.
     */
    gl_->End();
}

void BuildOpenGLRenderer::DrawSectorWalls(std::size_t sectorIndex)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;
    const BuildWorld &world = *imports_->world;
    if (sectorIndex >= world.sectors.size()) return;
    const BuildSector &sector = world.sectors[sectorIndex];
    const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
    if (end > world.walls.size()) return;

    for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
    {
        const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
        const bool registeredMirror = imports_->mirrors &&
            /**
             * @brief Checks whether mirror wall is true.
             * @return The is mirror wall value.
             */
            imports_->mirrors->IsMirrorWall(static_cast<std::int32_t>(wallIndex));
        const bool mirrorWall = registeredMirror &&
            (!reflectedView_ || static_cast<std::int32_t>(wallIndex) == activeMirrorWall_);
        if (wall.point2 >= world.walls.size()) continue;
        const BuildWall &next = world.walls[wall.point2];
        const double x1 = wall.x;
        const double y1 = wall.y;
        const double x2 = next.x;
        const double y2 = next.y;
        const double ceiling1 = imports_->geometry->GetCeilingZ(static_cast<std::int32_t>(sectorIndex), x1, y1);
        const double ceiling2 = imports_->geometry->GetCeilingZ(static_cast<std::int32_t>(sectorIndex), x2, y2);
        const double floor1 = imports_->geometry->GetFloorZ(static_cast<std::int32_t>(sectorIndex), x1, y1);
        const double floor2 = imports_->geometry->GetFloorZ(static_cast<std::int32_t>(sectorIndex), x2, y2);
        const std::size_t tile = wall.texture >= 0
            /**
             * @brief Handles build gl animated tile for this part of NeoBuild.
             * @param imports_ The imports_ value used by this operation.
             * @param world Map and world data used by this operation.
             * @return The build gl animated tile value.
             */
            ? BuildGLAnimatedTile(imports_, world, static_cast<std::size_t>(wall.texture)) : BuildMaxTiles;
        if (!mirrorWall && tile >= BuildMaxTiles) continue;

        const bool hasNeighbor = wall.nextSector >= 0 &&
            static_cast<std::size_t>(wall.nextSector) < world.sectors.size();
        if (!hasNeighbor)
        {
            if (!mirrorWall && tile < BuildMaxTiles)
                /**
                 * @brief Draws wall span using the supplied position and size.
                 * @param wall The wall value used by this operation.
                 * @param tile ART tile index.
                 * @param palette Palette index.
                 * @param shade The shade value used by this operation.
                 * @param false The false value used by this operation.
                 * @param x1 The x1 value used by this operation.
                 * @param y1 The y1 value used by this operation.
                 * @param x2 The x2 value used by this operation.
                 * @param y2 The y2 value used by this operation.
                 * @param ceiling1 The ceiling1 value used by this operation.
                 * @param ceiling2 The ceiling2 value used by this operation.
                 * @param floor1 The floor1 value used by this operation.
                 * @param floor2 The floor2 value used by this operation.
                 * @param ceiling1 The ceiling1 value used by this operation.
                 * @param ceiling2 The ceiling2 value used by this operation.
                 * @param floor1 The floor1 value used by this operation.
                 * @param floor2 The floor2 value used by this operation.
                 * @return The draw wall span value.
                 */
                DrawWallSpan(wall, tile, wall.palette, wall.shade, false, 1.0,
                             x1, y1, x2, y2, ceiling1, ceiling2, floor1, floor2,
                             ceiling1, ceiling2, floor1, floor2);
            continue;
        }

        const bool hasPairedWall = wall.nextWall >= 0 &&
            static_cast<std::size_t>(wall.nextWall) < world.walls.size() &&
            static_cast<std::size_t>(wall.nextWall) != static_cast<std::size_t>(wallIndex) &&
            world.walls[static_cast<std::size_t>(wall.nextWall)].nextWall ==
                static_cast<std::int32_t>(wallIndex);
        if (hasPairedWall &&
            /**
             * @brief Checks whether camera on wall side is true.
             * @param wall The wall value used by this operation.
             * @param next The next value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @return The is camera on wall side value.
             */
            !BuildPortalWallSpanGeometry::IsCameraOnWallSide(
                wall, next, activeCamera_.position.x, activeCamera_.position.y,
                static_cast<std::size_t>(wallIndex), static_cast<std::size_t>(wall.nextWall)))
            continue;

        const double neighborCeiling1 = imports_->geometry->GetCeilingZ(wall.nextSector, x1, y1);
        const double neighborCeiling2 = imports_->geometry->GetCeilingZ(wall.nextSector, x2, y2);
        const double neighborFloor1 = imports_->geometry->GetFloorZ(wall.nextSector, x1, y1);
        const double neighborFloor2 = imports_->geometry->GetFloorZ(wall.nextSector, x2, y2);
        const BuildSector &neighbor = world.sectors[static_cast<std::size_t>(wall.nextSector)];
        const bool skyCeilingPortal = (sector.ceilingFlags & 1u) != 0 &&
            (neighbor.ceilingFlags & 1u) != 0;
        const bool skyFloorPortal = (sector.floorFlags & 1u) != 0 &&
            (neighbor.floorFlags & 1u) != 0;

        const BuildPortalWallSpan upperSpan = BuildPortalWallSpanGeometry::Create(
            ceiling1, ceiling2, neighborCeiling1, neighborCeiling2);
        if (tile < BuildMaxTiles && !skyCeilingPortal && upperSpan.visible)
        {
            /**
             * @brief Draws wall span using the supplied position and size.
             * @param wall The wall value used by this operation.
             * @param tile ART tile index.
             * @param palette Palette index.
             * @param shade The shade value used by this operation.
             * @param false The false value used by this operation.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @param top1 The top1 value used by this operation.
             * @param top2 The top2 value used by this operation.
             * @param bottom1 The bottom1 value used by this operation.
             * @param bottom2 The bottom2 value used by this operation.
             * @param neighborCeiling1 The neighbor ceiling1 value used by this operation.
             * @param neighborCeiling2 The neighbor ceiling2 value used by this operation.
             * @param ceiling1 The ceiling1 value used by this operation.
             * @param ceiling2 The ceiling2 value used by this operation.
             * @return The draw wall span value.
             */
            DrawWallSpan(wall, tile, wall.palette, wall.shade, false, 1.0,
                         x1, y1, x2, y2,
                         upperSpan.top1, upperSpan.top2,
                         upperSpan.bottom1, upperSpan.bottom2,
                         neighborCeiling1, neighborCeiling2, ceiling1, ceiling2);
        }

        const BuildPortalWallSpan lowerSpan = BuildPortalWallSpanGeometry::Create(
            floor1, floor2, neighborFloor1, neighborFloor2);
        if (!skyFloorPortal && lowerSpan.visible)
        {
            BuildWall mappingWall = wall;
            std::size_t lowerTile = tile;
            std::uint8_t lowerPalette = wall.palette;
            std::int8_t lowerShade = wall.shade;
            if ((wall.flags & 2u) != 0 && wall.nextWall >= 0 &&
                static_cast<std::size_t>(wall.nextWall) < world.walls.size())
            {
                const BuildWall &opposite = world.walls[static_cast<std::size_t>(wall.nextWall)];
                if (opposite.texture >= 0)
                    lowerTile = BuildGLAnimatedTile(imports_, world, static_cast<std::size_t>(opposite.texture));
                lowerPalette = opposite.palette;
                lowerShade = opposite.shade;
                mappingWall.xPan = opposite.xPan;
                mappingWall.yPan = opposite.yPan;
                mappingWall.flags = static_cast<std::uint16_t>((wall.flags & 8u) |
                    (opposite.flags & (4u | 256u)));
            }
            if (lowerTile < BuildMaxTiles)
            {
                /**
                 * @brief Draws wall span using the supplied position and size.
                 * @param mappingWall The mapping wall value used by this operation.
                 * @param lowerTile The lower tile value used by this operation.
                 * @param lowerPalette The lower palette value used by this operation.
                 * @param lowerShade The lower shade value used by this operation.
                 * @param false The false value used by this operation.
                 * @param x1 The x1 value used by this operation.
                 * @param y1 The y1 value used by this operation.
                 * @param x2 The x2 value used by this operation.
                 * @param y2 The y2 value used by this operation.
                 * @param top1 The top1 value used by this operation.
                 * @param top2 The top2 value used by this operation.
                 * @param bottom1 The bottom1 value used by this operation.
                 * @param bottom2 The bottom2 value used by this operation.
                 * @param neighborFloor1 The neighbor floor1 value used by this operation.
                 * @param neighborFloor2 The neighbor floor2 value used by this operation.
                 * @param ceiling1 The ceiling1 value used by this operation.
                 * @param ceiling2 The ceiling2 value used by this operation.
                 * @return The draw wall span value.
                 */
                DrawWallSpan(mappingWall, lowerTile, lowerPalette, lowerShade, false, 1.0,
                             x1, y1, x2, y2,
                             lowerSpan.top1, lowerSpan.top2,
                             lowerSpan.bottom1, lowerSpan.bottom2,
                             neighborFloor1, neighborFloor2, ceiling1, ceiling2);
            }
        }
    }
}

void BuildOpenGLRenderer::DrawMaskedWalls(const BuildWorld &world)
{
    if (!imports_ || !imports_->geometry || !imports_->portalVisibility) return;

    /**
     * @brief Stores or manages the masked wall draw data used by this part of the project.
     */
    struct MaskedWallDraw
    {
        BuildWall textureWall;
        std::size_t tile = 0;
        std::uint8_t palette = 0;
        std::int8_t shade = 0;
        std::size_t sector = 0;
        double distanceSquared = 0.0;
        double x1 = 0.0;
        double y1 = 0.0;
        double x2 = 0.0;
        double y2 = 0.0;
        double top1 = 0.0;
        double top2 = 0.0;
        double bottom1 = 0.0;
        double bottom2 = 0.0;
        double referenceTop1 = 0.0;
        double referenceTop2 = 0.0;
        double referenceBottom1 = 0.0;
        double referenceBottom2 = 0.0;
        double alpha = 0.66;
    };

    const auto validTile = [&](std::int16_t texture)
    {
        if (texture < 0) return false;
        const BuildTile *tile = imports_->assets->GetTile(static_cast<std::size_t>(texture));
        return tile && tile->width > 0 && tile->height > 0 && !tile->pixels.empty();
    };
    const auto cameraOnWallSide = [&](const BuildWall &wall)
    {
        if (wall.point2 >= world.walls.size()) return false;
        const BuildWall &next = world.walls[wall.point2];
        const double dx = static_cast<double>(next.x) - wall.x;
        const double dy = static_cast<double>(next.y) - wall.y;
        return dx * (activeCamera_.position.y - wall.y) -
            dy * (activeCamera_.position.x - wall.x) >= 0.0;
    };
    const auto ownerSector = [&](std::size_t wallIndex)
    {
        for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
        {
            const BuildSector &sector = world.sectors[sectorIndex];
            const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
            if (wallIndex >= sector.firstWall && wallIndex < end)
                return static_cast<std::int32_t>(sectorIndex);
        }
        return -1;
    };

    /**
     * @brief Handles processed for this part of NeoBuild.
     * @return The processed value.
     */
    std::vector<std::uint8_t> processed(world.walls.size(), 0);
    std::vector<MaskedWallDraw> drawList;
    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildPortalSectorState *state = imports_->portalVisibility->GetSectorState(sectorIndex);
        if (!state || !state->visible) continue;
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (end > world.walls.size()) continue;

        for (std::uint64_t wallIndex64 = sector.firstWall; wallIndex64 < end; ++wallIndex64)
        {
            const std::size_t wallIndex = static_cast<std::size_t>(wallIndex64);
            if (processed[wallIndex] != 0) continue;
            const BuildWall &sourceWall = world.walls[wallIndex];
            if (imports_->mirrors &&
                /**
                 * @brief Checks whether mirror wall is true.
                 * @return The is mirror wall value.
                 */
                imports_->mirrors->IsMirrorWall(static_cast<std::int32_t>(wallIndex)) &&
                (!reflectedView_ || static_cast<std::int32_t>(wallIndex) == activeMirrorWall_))
                continue;
            if ((sourceWall.flags & 48u) == 0 || sourceWall.point2 >= world.walls.size() ||
                sourceWall.nextSector < 0 || static_cast<std::size_t>(sourceWall.nextSector) >= world.sectors.size())
                continue;

            std::size_t drawWallIndex = wallIndex;
            const BuildWall *pairedWall = nullptr;
            if (sourceWall.nextWall >= 0 && static_cast<std::size_t>(sourceWall.nextWall) < world.walls.size())
            {
                const std::size_t nextWallIndex = static_cast<std::size_t>(sourceWall.nextWall);
                const BuildWall &candidate = world.walls[nextWallIndex];
                if ((candidate.flags & 48u) != 0)
                {
                    pairedWall = &candidate;
                    processed[nextWallIndex] = 1;
                    const bool thisSide = cameraOnWallSide(sourceWall);
                    const bool otherSide = cameraOnWallSide(candidate);
                    if ((!thisSide && otherSide) ||
                        (thisSide == otherSide && nextWallIndex < wallIndex))
                        drawWallIndex = nextWallIndex;
                }
            }
            processed[wallIndex] = 1;

            const BuildWall &wall = world.walls[drawWallIndex];
            const std::int32_t drawSector = ownerSector(drawWallIndex);
            if (drawSector < 0) continue;
            const std::size_t drawSectorIndex = static_cast<std::size_t>(drawSector);
            const BuildPortalSectorState *drawState = imports_->portalVisibility->GetSectorState(drawSectorIndex);
            if (!drawState || !drawState->visible || wall.nextSector < 0 ||
                static_cast<std::size_t>(wall.nextSector) >= world.sectors.size())
                continue;

            const BuildWall *textureWall = &wall;
            std::int16_t texture = wall.overTexture;
            std::uint8_t palette = wall.palette;
            if (pairedWall && validTile(pairedWall->overTexture) &&
                (!validTile(texture) || (texture == 0 && pairedWall->overTexture != 0)))
            {
                textureWall = pairedWall;
                texture = pairedWall->overTexture;
                palette = pairedWall->palette;
            }
            if (!validTile(texture)) continue;

            BuildWall mappingWall = *textureWall;
            mappingWall.flags = static_cast<std::uint16_t>(mappingWall.flags |
                (wall.flags & (16u | 32u | 128u | 512u)));

            const BuildWall &endWall = world.walls[wall.point2];
            const double x1 = wall.x;
            const double y1 = wall.y;
            const double x2 = endWall.x;
            const double y2 = endWall.y;
            const double ceiling1 = imports_->geometry->GetCeilingZ(drawSector, x1, y1);
            const double ceiling2 = imports_->geometry->GetCeilingZ(drawSector, x2, y2);
            const double floor1 = imports_->geometry->GetFloorZ(drawSector, x1, y1);
            const double floor2 = imports_->geometry->GetFloorZ(drawSector, x2, y2);
            const double neighborCeiling1 = imports_->geometry->GetCeilingZ(wall.nextSector, x1, y1);
            const double neighborCeiling2 = imports_->geometry->GetCeilingZ(wall.nextSector, x2, y2);
            const double neighborFloor1 = imports_->geometry->GetFloorZ(wall.nextSector, x1, y1);
            const double neighborFloor2 = imports_->geometry->GetFloorZ(wall.nextSector, x2, y2);

            MaskedWallDraw draw;
            draw.textureWall = mappingWall;
            draw.tile = BuildGLAnimatedTile(imports_, world, static_cast<std::size_t>(texture));
            draw.palette = palette;
            draw.shade = static_cast<std::int8_t>(std::clamp(
                static_cast<int>(sector.floorShade) + static_cast<int>(textureWall->shade), -128, 127));
            draw.sector = drawSectorIndex;
            draw.x1 = x1; draw.y1 = y1; draw.x2 = x2; draw.y2 = y2;
            draw.top1 = std::max(ceiling1, neighborCeiling1);
            draw.top2 = std::max(ceiling2, neighborCeiling2);
            draw.bottom1 = std::min(floor1, neighborFloor1);
            draw.bottom2 = std::min(floor2, neighborFloor2);
            draw.referenceTop1 = draw.top1; draw.referenceTop2 = draw.top2;
            draw.referenceBottom1 = draw.bottom1; draw.referenceBottom2 = draw.bottom2;
            const double middleX = (x1 + x2) * 0.5 - activeCamera_.position.x;
            const double middleY = (y1 + y2) * 0.5 - activeCamera_.position.y;
            draw.distanceSquared = middleX * middleX + middleY * middleY;
            draw.alpha = (mappingWall.flags & 512u) != 0 ? 0.33 : 0.66;
            if ((draw.bottom1 > draw.top1 || draw.bottom2 > draw.top2) && draw.tile < BuildMaxTiles)
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                drawList.push_back(std::move(draw));
        }
    }

    std::sort(drawList.begin(), drawList.end(), [](const MaskedWallDraw &left, const MaskedWallDraw &right)
    {
        return left.distanceSquared > right.distanceSquared;
    });

    for (const MaskedWallDraw &draw : drawList)
    {
        const auto &clips = imports_->portalVisibility->GetScissorRectangles(draw.sector);
        for (const BuildPortalScissor &clip : clips)
        {
            if (clip.width <= 0 || clip.height <= 0) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(clip.x, clip.y, clip.width, clip.height);
            /**
             * @brief Draws wall span using the supplied position and size.
             * @param textureWall The texture wall value used by this operation.
             * @param tile ART tile index.
             * @param palette Palette index.
             * @param shade The shade value used by this operation.
             * @param true The true value used by this operation.
             * @param alpha The alpha value used by this operation.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @param top1 The top1 value used by this operation.
             * @param top2 The top2 value used by this operation.
             * @param bottom1 The bottom1 value used by this operation.
             * @param bottom2 The bottom2 value used by this operation.
             * @param referenceTop1 The reference top1 value used by this operation.
             * @param referenceTop2 The reference top2 value used by this operation.
             * @param referenceBottom1 The reference bottom1 value used by this operation.
             * @param referenceBottom2 The reference bottom2 value used by this operation.
             * @return The draw wall span value.
             */
            DrawWallSpan(draw.textureWall, draw.tile, draw.palette, draw.shade, true,
                         draw.alpha, draw.x1, draw.y1, draw.x2, draw.y2,
                         draw.top1, draw.top2, draw.bottom1, draw.bottom2,
                         draw.referenceTop1, draw.referenceTop2,
                         draw.referenceBottom1, draw.referenceBottom2);
        }
    }
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_TRUE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_BLEND);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
}

void BuildOpenGLRenderer::SetScissor(std::int32_t x, std::int32_t y,
                                     std::int32_t width, std::int32_t height)
{
    if (width <= 0 || height <= 0) return;
    /**
     * @brief Handles scissor for this part of NeoBuild.
     * @param x The x value used by this operation.
     * @param height Height in pixels.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return The scissor value.
     */
    gl_->Scissor(viewportOffsetX_ + x,
              viewportOffsetY_ + static_cast<GLint>(viewport_.height) - y - height,
              width, height);
}

void BuildOpenGLRenderer::DrawSpriteShadows(const BuildWorld &world)
{
    if (!world.shadowsEnabled || !imports_ || !imports_->geometry ||
        !imports_->portalVisibility)
        return;

    /**
     * @brief Handles push state for this part of NeoBuild.
     * @return The push state value.
     */
    gl_->PushState();
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_FALSE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_TEXTURE_2D);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_BLEND);
    /**
     * @brief Handles blend func for this part of NeoBuild.
     * @param GL_SRC_ALPHA The gl_src_alpha value used by this operation.
     * @param GL_ONE_MINUS_SRC_ALPHA The gl_one_minus_src_alpha value used by this operation.
     * @return The blend func value.
     */
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    /**
     * @brief Handles color4f for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The color4f value.
     */
    gl_->Color4f(0.0f, 0.0f, 0.0f, 0.28f);

    constexpr double Tau = 6.28318530717958647692;
    for (const BuildSprite &sprite : world.sprites)
    {
        if (sprite.sector < 0 ||
            static_cast<std::size_t>(sprite.sector) >= world.sectors.size() ||
            (sprite.texture < 0 && sprite.voxelAsset < 0) ||
            sprite.xRepeat == 0 || sprite.yRepeat == 0 ||
            (sprite.flags & 0x8000u) != 0)
            continue;

        const std::size_t sector = static_cast<std::size_t>(sprite.sector);
        const BuildPortalSectorState *state =
            /**
             * @brief Returns the current sector state.
             * @param sector Map sector used by this query.
             * @return The get sector state value.
             */
            imports_->portalVisibility->GetSectorState(sector);
        if (!state || !state->visible) continue;
        const auto &clips = imports_->portalVisibility->GetScissorRectangles(sector);
        if (clips.empty()) continue;

        const double floorZ = imports_->geometry->GetFloorZ(
            sprite.sector, sprite.position.x, sprite.position.y);
        const BuildVector3 center = BuildGLToWorld(
            { sprite.position.x, sprite.position.y, floorZ - 8.0 });
        const double radiusX = std::max(24.0, static_cast<double>(sprite.xRepeat) * 7.0) *
            BuildGLXYScale;
        const double radiusZ = std::max(18.0, static_cast<double>(sprite.yRepeat) * 2.0) *
            BuildGLXYScale;

        for (const BuildPortalScissor &clip : clips)
        {
            if (clip.width <= 0 || clip.height <= 0) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(clip.x, clip.y, clip.width, clip.height);
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_TRIANGLE_FAN The gl_triangle_fan value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_TRIANGLE_FAN);
            /**
             * @brief Handles vertex3d for this part of NeoBuild.
             * @param x The x value used by this operation.
             * @param z The z value used by this operation.
             * @return The vertex3d value.
             */
            gl_->Vertex3d(center.x, center.y + 0.0002, center.z);
            for (int point = 0; point <= 16; ++point)
            {
                const double angle = Tau * static_cast<double>(point) / 16.0;
                /**
                 * @brief Handles vertex3d for this part of NeoBuild.
                 * @param radiusX The radius x value used by this operation.
                 * @param radiusZ The radius z value used by this operation.
                 * @return The vertex3d value.
                 */
                gl_->Vertex3d(center.x + std::cos(angle) * radiusX,
                           center.y + 0.0002,
                           center.z + std::sin(angle) * radiusZ);
            }
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
        }
    }
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles pop state for this part of NeoBuild.
     * @return The pop state value.
     */
    gl_->PopState();
}

void BuildOpenGLRenderer::DrawSprites(const BuildWorld &world)
{
    if (!imports_ || !imports_->portalVisibility) return;

    /**
     * @brief Stores or manages the sprite draw data used by this part of the project.
     */
    struct SpriteDraw
    {
        std::size_t index = 0;
        double distanceSquared = 0.0;
    };

    std::vector<SpriteDraw> drawList;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    drawList.reserve(world.sprites.size());
    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite &sprite = world.sprites[index];
        const bool voxelSprite = sprite.voxelAsset >= 0;
        if (sprite.sector < 0 || static_cast<std::size_t>(sprite.sector) >= world.sectors.size() ||
            (!voxelSprite && (sprite.texture < 0 || sprite.xRepeat == 0 || sprite.yRepeat == 0)) ||
            (voxelSprite && (!imports_->voxels || !imports_->voxels->GetAsset(sprite.voxelAsset) ||
                             /**
                              * @brief Handles isfinite for this part of NeoBuild.
                              * @param voxelScale The voxel scale value used by this operation.
                              * @return The isfinite value.
                              */
                             !std::isfinite(sprite.voxelScale) || sprite.voxelScale <= 0.0)) ||
            (sprite.flags & 0x8000u) != 0)
            continue;

        const BuildPortalSectorState *sectorState = imports_->portalVisibility->GetSectorState(
            static_cast<std::size_t>(sprite.sector));
        if (!sectorState || !sectorState->visible) continue;

        const double dx = sprite.position.x - activeCamera_.position.x;
        const double dy = sprite.position.y - activeCamera_.position.y;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        drawList.push_back({ index, dx * dx + dy * dy });
    }
    std::sort(drawList.begin(), drawList.end(), [](const SpriteDraw &a, const SpriteDraw &b)
    {
        return a.distanceSquared > b.distanceSquared;
    });

    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(BGL_ALPHA_TEST);
    /**
     * @brief Handles alpha func for this part of NeoBuild.
     * @param GL_GREATER The gl_greater value used by this operation.
     * @param f The f value used by this operation.
     * @return The alpha func value.
     */
    gl_->AlphaFunc(GL_GREATER, 0.05f);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_BLEND);
    /**
     * @brief Handles blend func for this part of NeoBuild.
     * @param GL_SRC_ALPHA The gl_src_alpha value used by this operation.
     * @param GL_ONE_MINUS_SRC_ALPHA The gl_one_minus_src_alpha value used by this operation.
     * @return The blend func value.
     */
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_FALSE);

    for (const SpriteDraw &draw : drawList)
    {
        const BuildSprite &sprite = world.sprites[draw.index];
        const auto &clips = imports_->portalVisibility->GetScissorRectangles(
            static_cast<std::size_t>(sprite.sector));
        if (clips.empty()) continue;
        if (sprite.voxelAsset >= 0)
        {
            for (const BuildPortalScissor &clip : clips)
            {
                if (clip.width <= 0 || clip.height <= 0) continue;
                /**
                 * @brief Handles enable for this part of NeoBuild.
                 * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
                 * @return The enable value.
                 */
                gl_->Enable(GL_SCISSOR_TEST);
                /**
                 * @brief Sets the scissor to the value supplied by the caller.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @param width Width in pixels.
                 * @param height Height in pixels.
                 * @return The set scissor value.
                 */
                SetScissor(clip.x, clip.y, clip.width, clip.height);
                /**
                 * @brief Draws voxel sprite using the supplied position and size.
                 * @param world Map and world data used by this operation.
                 * @param sprite The sprite value used by this operation.
                 * @return The draw voxel sprite value.
                 */
                DrawVoxelSprite(world, sprite);
            }
            continue;
        }

        const std::size_t tileIndex = BuildGLAnimatedTile(imports_, world, static_cast<std::size_t>(sprite.texture));
        if (!BindTile(tileIndex, sprite.palette, sprite.shade)) continue;
        const BuildTile *tile = imports_->assets->GetTile(tileIndex);
        if (!tile) continue;

        const double width = static_cast<double>(tile->width) * sprite.xRepeat / 4096.0;
        const double height = static_cast<double>(tile->height) * sprite.yRepeat / 4096.0;
        BuildVector3 center = BuildGLToWorld(sprite.position);
        const int alignment = sprite.flags & 48;
        const bool flipX = (sprite.flags & 4u) != 0;
        const bool flipY = (sprite.flags & 8u) != 0;
        const std::int8_t animationXOffset = static_cast<std::int8_t>((tile->animation >> 8u) & 255u);
        const std::int8_t animationYOffset = static_cast<std::int8_t>((tile->animation >> 16u) & 255u);
        const double xOffset = static_cast<double>(animationXOffset + sprite.xOffset) *
            (flipX ? -1.0 : 1.0) * sprite.xRepeat / 4096.0;
        const double yOffset = static_cast<double>(animationYOffset + sprite.yOffset) *
            (flipY ? -1.0 : 1.0) * sprite.yRepeat / 4096.0;
        const float u0 = flipX ? 1.0f : 0.0f;
        const float u1 = flipX ? 0.0f : 1.0f;
        const float v0 = flipY ? 1.0f : 0.0f;
        const float v1 = flipY ? 0.0f : 1.0f;
        const bool translucent = (sprite.flags & 2u) != 0;
        const float shade = BuildGLShadeMultiplier(imports_, sprite.shade);
        /**
         * @brief Handles color4f for this part of NeoBuild.
         * @param shade The shade value used by this operation.
         * @param shade The shade value used by this operation.
         * @param shade The shade value used by this operation.
         * @param f The f value used by this operation.
         * @return The color4f value.
         */
        gl_->Color4f(shade, shade, shade, translucent ? 0.55f : 1.0f);

        if (alignment == 32)
        {
            const double angle = static_cast<double>(sprite.angle & 2047) * (2.0 * BuildGLPi / 2048.0);
            const double rightX = std::cos(angle);
            const double rightZ = std::sin(angle);
            const double forwardX = -std::sin(angle);
            const double forwardZ = std::cos(angle);
            center.x += rightX * xOffset + forwardX * yOffset;
            center.z += rightZ * xOffset + forwardZ * yOffset;
        }
        else
        {
            const double angle = alignment == 16
                ? static_cast<double>(sprite.angle & 2047) * (2.0 * BuildGLPi / 2048.0)
                : static_cast<double>(activeCamera_.angle & 2047) * (2.0 * BuildGLPi / 2048.0);
            const double rightX = -std::sin(angle);
            const double rightZ = std::cos(angle);
            center.x += rightX * xOffset;
            center.z += rightZ * xOffset;
            center.y += yOffset;
        }

        for (const BuildPortalScissor &clip : clips)
        {
            if (clip.width <= 0 || clip.height <= 0) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(clip.x, clip.y, clip.width, clip.height);

            if (alignment == 32)
            {
                const double angle = static_cast<double>(sprite.angle & 2047) * (2.0 * BuildGLPi / 2048.0);
                const double rightX = std::cos(angle);
                const double rightZ = std::sin(angle);
                const double forwardX = -std::sin(angle);
                const double forwardZ = std::cos(angle);
                const double halfWidth = width * 0.5;
                const double halfDepth = height * 0.5;
                /**
                 * @brief Handles begin for this part of NeoBuild.
                 * @param GL_QUADS The gl_quads value used by this operation.
                 * @return The begin value.
                 */
                gl_->Begin(GL_QUADS);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u0 The u0 value used by this operation.
                 * @param v0 The v0 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u0, v0); gl_->Vertex3d(center.x - rightX * halfWidth - forwardX * halfDepth, center.y, center.z - rightZ * halfWidth - forwardZ * halfDepth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u1 The u1 value used by this operation.
                 * @param v0 The v0 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u1, v0); gl_->Vertex3d(center.x + rightX * halfWidth - forwardX * halfDepth, center.y, center.z + rightZ * halfWidth - forwardZ * halfDepth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u1 The u1 value used by this operation.
                 * @param v1 The v1 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u1, v1); gl_->Vertex3d(center.x + rightX * halfWidth + forwardX * halfDepth, center.y, center.z + rightZ * halfWidth + forwardZ * halfDepth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u0 The u0 value used by this operation.
                 * @param v1 The v1 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u0, v1); gl_->Vertex3d(center.x - rightX * halfWidth + forwardX * halfDepth, center.y, center.z - rightZ * halfWidth + forwardZ * halfDepth);
                /**
                 * @brief Handles end for this part of NeoBuild.
                 * @return The end value.
                 */
                gl_->End();
            }
            else
            {
                const double angle = alignment == 16
                    ? static_cast<double>(sprite.angle & 2047) * (2.0 * BuildGLPi / 2048.0)
                    : static_cast<double>(activeCamera_.angle & 2047) * (2.0 * BuildGLPi / 2048.0);
                const double rightX = -std::sin(angle);
                const double rightZ = std::cos(angle);
                const double halfWidth = width * 0.5;
                const double halfHeight = height * 0.5;
                const double centerY = (sprite.flags & 128u) != 0 ? center.y : center.y + halfHeight;
                /**
                 * @brief Handles begin for this part of NeoBuild.
                 * @param GL_QUADS The gl_quads value used by this operation.
                 * @return The begin value.
                 */
                gl_->Begin(GL_QUADS);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u0 The u0 value used by this operation.
                 * @param v0 The v0 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u0, v0); gl_->Vertex3d(center.x - rightX * halfWidth, centerY + halfHeight, center.z - rightZ * halfWidth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u1 The u1 value used by this operation.
                 * @param v0 The v0 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u1, v0); gl_->Vertex3d(center.x + rightX * halfWidth, centerY + halfHeight, center.z + rightZ * halfWidth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u1 The u1 value used by this operation.
                 * @param v1 The v1 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u1, v1); gl_->Vertex3d(center.x + rightX * halfWidth, centerY - halfHeight, center.z + rightZ * halfWidth);
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u0 The u0 value used by this operation.
                 * @param v1 The v1 value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(u0, v1); gl_->Vertex3d(center.x - rightX * halfWidth, centerY - halfHeight, center.z - rightZ * halfWidth);
                /**
                 * @brief Handles end for this part of NeoBuild.
                 * @return The end value.
                 */
                gl_->End();
            }
        }
    }

    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_TRUE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_BLEND);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
}

void BuildOpenGLRenderer::DrawVoxelSprite(const BuildWorld &world, const BuildSprite &sprite)
{
    if (!imports_ || !imports_->voxels) return;
    const BuildVoxelAsset *asset = imports_->voxels->GetAsset(sprite.voxelAsset);
    if (!asset || asset->mipLevels.empty() || asset->meshes.empty()) return;

    const double dx = sprite.position.x - activeCamera_.position.x;
    const double dy = sprite.position.y - activeCamera_.position.y;
    const double distance = std::hypot(dx, dy);
    std::size_t mipLevel = 0;
    while (mipLevel + 1u < asset->mipLevels.size() &&
           distance > 4096.0 * static_cast<double>(1u << mipLevel))
        ++mipLevel;
    const BuildVoxelMesh *mesh = imports_->voxels->GetMesh(sprite.voxelAsset, mipLevel);
    if (!mesh || mesh->quads.empty()) return;

    const double angle = static_cast<double>(sprite.angle & 2047) *
        (2.0 * BuildGLPi / 2048.0);
    const double cosine = std::cos(angle);
    const double sine = std::sin(angle);
    const double scale = sprite.voxelScale;
    const float shade = BuildGLShade(sprite.shade);
    const bool translucent = (sprite.flags & 2u) != 0;
    const float alpha = translucent ? 0.55f : 1.0f;

    /**
     * @brief Handles push state for this part of NeoBuild.
     * @return The push state value.
     */
    gl_->PushState();
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_TEXTURE_2D);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_TRUE);
    if (translucent)
    {
        /**
         * @brief Handles enable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The enable value.
         */
        gl_->Enable(GL_BLEND);
        /**
         * @brief Handles blend func for this part of NeoBuild.
         * @param GL_SRC_ALPHA The gl_src_alpha value used by this operation.
         * @param GL_ONE_MINUS_SRC_ALPHA The gl_one_minus_src_alpha value used by this operation.
         * @return The blend func value.
         */
        gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(GL_BLEND);
    }

    /**
     * @brief Handles begin for this part of NeoBuild.
     * @param GL_QUADS The gl_quads value used by this operation.
     * @return The begin value.
     */
    gl_->Begin(GL_QUADS);
    for (const BuildVoxelQuad &quad : mesh->quads)
    {
        float faceShade = 0.82f;
        switch (quad.face)
        {
        case BuildVoxelFace::Top: faceShade = 1.0f; break;
        case BuildVoxelFace::Bottom: faceShade = 0.58f; break;
        case BuildVoxelFace::PositiveX: faceShade = 0.78f; break;
        case BuildVoxelFace::NegativeX: faceShade = 0.72f; break;
        case BuildVoxelFace::PositiveY: faceShade = 0.90f; break;
        case BuildVoxelFace::NegativeY: faceShade = 0.66f; break;
        }

        const std::size_t colorOffset = static_cast<std::size_t>(quad.colorIndex) * 3u;
        std::array<std::uint8_t, 3> color = {
            asset->palette[colorOffset + 0u],
            asset->palette[colorOffset + 1u],
            asset->palette[colorOffset + 2u]
        };

        bool usedLookup = false;
        if (sprite.palette != 0 && imports_->palette)
        {
            const std::uint8_t baseIndex = imports_->palette->FindNearestColor(
                color[0], color[1], color[2]);
            if (const auto *lookup = imports_->palette->GetLookup(sprite.palette))
            {
                const std::size_t lookupOffset = static_cast<std::size_t>(baseIndex) * 3u;
                color = { (*lookup)[lookupOffset], (*lookup)[lookupOffset + 1u],
                          (*lookup)[lookupOffset + 2u] };
                usedLookup = true;
            }
        }
        if (!usedLookup)
        {
            const std::size_t brightnessOffset =
                static_cast<std::size_t>(world.brightnessLevel) * 64u;
            for (std::uint8_t &component : color)
                component = world.brightnessTable[brightnessOffset +
                    std::min<std::size_t>(component, 63u)];
        }

        const float red = static_cast<float>(color[0]) * (1.0f / 63.0f) * shade * faceShade;
        const float green = static_cast<float>(color[1]) * (1.0f / 63.0f) * shade * faceShade;
        const float blue = static_cast<float>(color[2]) * (1.0f / 63.0f) * shade * faceShade;
        /**
         * @brief Handles color4f for this part of NeoBuild.
         * @param alpha The alpha value used by this operation.
         * @return The color4f value.
         */
        gl_->Color4f(std::clamp(red, 0.0f, 1.0f), std::clamp(green, 0.0f, 1.0f),
                  std::clamp(blue, 0.0f, 1.0f), alpha);

        for (const BuildVoxelVertex &vertex : quad.vertices)
        {
            const double localX = static_cast<double>(vertex.x) * scale;
            const double localY = static_cast<double>(vertex.y) * scale;
            const double localZ = static_cast<double>(vertex.z) * scale;
            const double worldX = sprite.position.x + localX * cosine - localY * sine;
            const double worldY = sprite.position.y + localX * sine + localY * cosine;
            const BuildVector3 position = BuildGLToWorld({ worldX, worldY,
                sprite.position.z + localZ });
            /**
             * @brief Handles vertex3d for this part of NeoBuild.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param z The z value used by this operation.
             * @return The vertex3d value.
             */
            gl_->Vertex3d(position.x, position.y, position.z);
        }
    }
    /**
     * @brief Handles end for this part of NeoBuild.
     * @return The end value.
     */
    gl_->End();
    /**
     * @brief Handles pop state for this part of NeoBuild.
     * @return The pop state value.
     */
    gl_->PopState();
    (void)world;
}

bool BuildOpenGLRenderer::ConfigureMirrorClipPlane(const BuildWorld &world,
                                                     std::int32_t wallIndex,
                                                     const BuildCamera &sourceCamera)
{
    if (wallIndex < 0 || static_cast<std::size_t>(wallIndex) >= world.walls.size())
        return false;
    const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= world.walls.size()) return false;
    const BuildWall &next = world.walls[wall.point2];
    const double dx = static_cast<double>(next.x) - wall.x;
    const double dy = static_cast<double>(next.y) - wall.y;
    const double side = dx * (sourceCamera.position.y - wall.y) -
        dy * (sourceCamera.position.x - wall.x);
    if (std::abs(side) < 1.0e-8) return false;

    const double sign = side > 0.0 ? 1.0 : -1.0;
    const GLdouble plane[4] = {
        sign * -dy,
        0.0,
        sign * dx,
        sign * (dy * static_cast<double>(wall.x) - dx * static_cast<double>(wall.y)) /
            1024.0
    };
    /**
     * @brief Handles clip plane for this part of NeoBuild.
     * @param BGL_CLIP_PLANE0 The bgl_clip_plane0 value used by this operation.
     * @param plane The plane value used by this operation.
     * @return The clip plane value.
     */
    gl_->ClipPlane(BGL_CLIP_PLANE0, plane);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param BGL_CLIP_PLANE0 The bgl_clip_plane0 value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(BGL_CLIP_PLANE0);
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::RenderScene(const BuildWorld &world, const BuildCamera &camera,
                                      bool reflected, std::int32_t mirrorWall,
                                      bool allSectorsVisible)
{
    const BuildViewport fullViewport = viewport_;
    const std::int32_t fullOffsetX = viewportOffsetX_;
    const std::int32_t fullOffsetY = viewportOffsetY_;
    const double screenScale = allSectorsVisible ? 1.0 : 0.55 + 0.45 *
        (static_cast<double>(std::min<std::uint8_t>(world.screenSize, 64)) / 64.0);
    const std::uint32_t renderWidth = std::max(1u, static_cast<std::uint32_t>(
        std::lround(static_cast<double>(fullViewport.width) * screenScale)));
    const std::uint32_t renderHeight = std::max(1u, static_cast<std::uint32_t>(
        std::lround(static_cast<double>(fullViewport.height) * screenScale)));
    viewport_.width = renderWidth;
    viewport_.height = renderHeight;
    viewport_.aspect = static_cast<double>(renderWidth) / renderHeight;
    viewportOffsetX_ = fullOffsetX +
        static_cast<std::int32_t>((fullViewport.width - renderWidth) / 2u);
    viewportOffsetY_ = fullOffsetY +
        static_cast<std::int32_t>((fullViewport.height - renderHeight) / 2u);
    const auto restoreViewport = [this, &fullViewport, fullOffsetX, fullOffsetY]()
    {
        viewport_ = fullViewport;
        viewportOffsetX_ = fullOffsetX;
        viewportOffsetY_ = fullOffsetY;
        /**
         * @brief Handles viewport for this part of NeoBuild.
         * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
         * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
         * @return The viewport value.
         */
        gl_->Viewport(viewportOffsetX_, viewportOffsetY_,
                      static_cast<GLsizei>(viewport_.width),
                      static_cast<GLsizei>(viewport_.height));
    };

    activeCamera_ = camera;
    reflectedView_ = reflected;
    activeMirrorWall_ = mirrorWall;
    /**
     * @brief Handles viewport for this part of NeoBuild.
     * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
     * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
     * @return The viewport value.
     */
    gl_->Viewport(viewportOffsetX_, viewportOffsetY_,
                  static_cast<GLsizei>(viewport_.width),
                  static_cast<GLsizei>(viewport_.height));
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_SCISSOR_TEST);
    /**
     * @brief Handles scissor for this part of NeoBuild.
     * @param fullOffsetX The full offset x value used by this operation.
     * @param fullOffsetY The full offset y value used by this operation.
     * @return The scissor value.
     */
    gl_->Scissor(fullOffsetX, fullOffsetY,
                 static_cast<GLsizei>(fullViewport.width),
                 static_cast<GLsizei>(fullViewport.height));
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @param GL_DEPTH_BUFFER_BIT The gl_depth_buffer_bit value used by this operation.
     * @return The clear value.
     */
    gl_->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth func for this part of NeoBuild.
     * @param GL_LEQUAL The gl_lequal value used by this operation.
     * @return The depth func value.
     */
    gl_->DepthFunc(GL_LEQUAL);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_CULL_FACE The gl_cull_face value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_CULL_FACE);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_TEXTURE_2D);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_BLEND The gl_blend value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_BLEND);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_TRUE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);

    if (!ConfigureCamera(camera, reflected))
    {
        reflectedView_ = false;
        activeMirrorWall_ = -1;
        /**
         * @brief Handles restore viewport for this part of NeoBuild.
         * @return The restore viewport value.
         */
        restoreViewport();
        return false;
    }
    if (mirrorWall >= 0 && !ConfigureMirrorClipPlane(world, mirrorWall, world.camera))
    {
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param BGL_CLIP_PLANE0 The bgl_clip_plane0 value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(BGL_CLIP_PLANE0);
        reflectedView_ = false;
        activeMirrorWall_ = -1;
        /**
         * @brief Handles restore viewport for this part of NeoBuild.
         * @return The restore viewport value.
         */
        restoreViewport();
        return false;
    }

    const bool visibilityReady = allSectorsVisible
        /**
         * @brief Handles scan all for this part of NeoBuild.
         * @param viewport_ The viewport_ value used by this operation.
         * @return The scan all value.
         */
        ? imports_->portalVisibility->ScanAll(viewport_)
        /**
         * @brief Handles scan for this part of NeoBuild.
         * @param camera Camera state to read or update.
         * @param viewport_ The viewport_ value used by this operation.
         * @return The scan value.
         */
        : imports_->portalVisibility->Scan(camera, viewport_);
    if (!visibilityReady)
    {
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param BGL_CLIP_PLANE0 The bgl_clip_plane0 value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(BGL_CLIP_PLANE0);
        reflectedView_ = false;
        activeMirrorWall_ = -1;
        /**
         * @brief Handles restore viewport for this part of NeoBuild.
         * @return The restore viewport value.
         */
        restoreViewport();
        return false;
    }
    /**
     * @brief Draws parallax sky using the supplied position and size.
     * @param world Map and world data used by this operation.
     * @return The draw parallax sky value.
     */
    DrawParallaxSky(world);

    const auto &states = imports_->portalVisibility->GetSectorStates();
    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        if (sectorIndex >= states.size() || !states[sectorIndex].visible) continue;
        const auto &clips = imports_->portalVisibility->GetScissorRectangles(sectorIndex);
        for (const BuildPortalScissor &clip : clips)
        {
            if (clip.width <= 0 || clip.height <= 0) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(clip.x, clip.y, clip.width, clip.height);
            /**
             * @brief Draws sector surface using the supplied position and size.
             * @param sectorIndex The sector index value used by this operation.
             * @param true The true value used by this operation.
             * @return The draw sector surface value.
             */
            DrawSectorSurface(sectorIndex, true);
            /**
             * @brief Draws sector surface using the supplied position and size.
             * @param sectorIndex The sector index value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw sector surface value.
             */
            DrawSectorSurface(sectorIndex, false);
            /**
             * @brief Draws sector walls using the supplied position and size.
             * @param sectorIndex The sector index value used by this operation.
             * @return The draw sector walls value.
             */
            DrawSectorWalls(sectorIndex);
        }
    }

    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_SCISSOR_TEST);
    /**
     * @brief Handles scissor for this part of NeoBuild.
     * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
     * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
     * @return The scissor value.
     */
    gl_->Scissor(viewportOffsetX_, viewportOffsetY_,
                 static_cast<GLsizei>(viewport_.width),
                 static_cast<GLsizei>(viewport_.height));
    /**
     * @brief Draws masked walls using the supplied position and size.
     * @param world Map and world data used by this operation.
     * @return The draw masked walls value.
     */
    DrawMaskedWalls(world);
    /**
     * @brief Draws sprite shadows using the supplied position and size.
     * @param world Map and world data used by this operation.
     * @return The draw sprite shadows value.
     */
    DrawSpriteShadows(world);
    /**
     * @brief Draws sprites using the supplied position and size.
     * @param world Map and world data used by this operation.
     * @return The draw sprites value.
     */
    DrawSprites(world);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_CLIP_PLANE0 The bgl_clip_plane0 value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_CLIP_PLANE0);
    reflectedView_ = false;
    activeMirrorWall_ = -1;
    /**
     * @brief Handles restore viewport for this part of NeoBuild.
     * @return The restore viewport value.
     */
    restoreViewport();
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::EnsureMirrorTexture(std::uint64_t mirrorId,
                                               std::uint32_t width,
                                               std::uint32_t height)
{
    if (width == 0 || height == 0) return false;
    MirrorTexture &target = mirrorTextures_[mirrorId];
    if (target.handle == 0)
    {
        /**
         * @brief Handles gen textures for this part of NeoBuild.
         * @param handle The handle value used by this operation.
         * @return The gen textures value.
         */
        gl_->GenTextures(1, &target.handle);
        if (target.handle == 0) return false;
        /**
         * @brief Handles bind texture for this part of NeoBuild.
         * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
         * @param handle The handle value used by this operation.
         * @return The bind texture value.
         */
        gl_->BindTexture(GL_TEXTURE_2D, target.handle);
    }
    else
    {
        /**
         * @brief Handles bind texture for this part of NeoBuild.
         * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
         * @param handle The handle value used by this operation.
         * @return The bind texture value.
         */
        gl_->BindTexture(GL_TEXTURE_2D, target.handle);
    }

    if (target.width != width || target.height != height)
    {
        /**
         * @brief Handles tex image2 d for this part of NeoBuild.
         * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
         * @param GL_RGBA The gl_rgba value used by this operation.
         * @param GL_RGBA The gl_rgba value used by this operation.
         * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The tex image2 d value.
         */
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        target.width = width;
        target.height = height;
    }
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::BuildMirrorPositions(
    const BuildWorld &world, const BuildMirrorSurface &surface,
    std::int32_t &ownerSector, std::array<BuildVector3, 4> &positions) const
{
    if (!imports_ || !imports_->geometry || surface.wall < 0 ||
        static_cast<std::size_t>(surface.wall) >= world.walls.size())
        return false;
    const BuildWall &wall = world.walls[static_cast<std::size_t>(surface.wall)];
    if (wall.point2 >= world.walls.size()) return false;
    ownerSector = imports_->geometry->FindSectorOfWall(surface.wall);
    if (ownerSector < 0 || static_cast<std::size_t>(ownerSector) >= world.sectors.size()) return false;

    const BuildWall &next = world.walls[wall.point2];
    const double x1 = static_cast<double>(wall.x);
    const double y1 = static_cast<double>(wall.y);
    const double x2 = static_cast<double>(next.x);
    const double y2 = static_cast<double>(next.y);
    double top1 = imports_->geometry->GetCeilingZ(ownerSector, x1, y1);
    double top2 = imports_->geometry->GetCeilingZ(ownerSector, x2, y2);
    double bottom1 = imports_->geometry->GetFloorZ(ownerSector, x1, y1);
    double bottom2 = imports_->geometry->GetFloorZ(ownerSector, x2, y2);
    if (wall.nextSector >= 0 && static_cast<std::size_t>(wall.nextSector) < world.sectors.size())
    {
        top1 = std::max(top1, imports_->geometry->GetCeilingZ(wall.nextSector, x1, y1));
        top2 = std::max(top2, imports_->geometry->GetCeilingZ(wall.nextSector, x2, y2));
        bottom1 = std::min(bottom1, imports_->geometry->GetFloorZ(wall.nextSector, x1, y1));
        bottom2 = std::min(bottom2, imports_->geometry->GetFloorZ(wall.nextSector, x2, y2));
    }
    if (bottom1 <= top1 || bottom2 <= top2) return false;

    positions = {
        /**
         * @brief Handles build gl to world for this part of NeoBuild.
         * @return The build gl to world value.
         */
        BuildGLToWorld({ x1, y1, top1 }),
        /**
         * @brief Handles build gl to world for this part of NeoBuild.
         * @return The build gl to world value.
         */
        BuildGLToWorld({ x2, y2, top2 }),
        /**
         * @brief Handles build gl to world for this part of NeoBuild.
         * @return The build gl to world value.
         */
        BuildGLToWorld({ x2, y2, bottom2 }),
        /**
         * @brief Handles build gl to world for this part of NeoBuild.
         * @return The build gl to world value.
         */
        BuildGLToWorld({ x1, y1, bottom1 })
    };
    return true;
}

bool BuildOpenGLRenderer::ProjectMirrorPositions(
    const std::array<BuildVector3, 4> &positions,
    std::array<BuildOverlayVertex, 4> &projected) const
{
    std::array<GLdouble, 16> modelView{};
    std::array<GLdouble, 16> projection{};
    /**
     * @brief Returns the current doublev.
     * @param BGL_MODELVIEW_MATRIX The bgl_modelview_matrix value used by this operation.
     * @return The get doublev value.
     */
    gl_->GetDoublev(BGL_MODELVIEW_MATRIX, modelView.data());
    /**
     * @brief Returns the current doublev.
     * @param BGL_PROJECTION_MATRIX The bgl_projection_matrix value used by this operation.
     * @return The get doublev value.
     */
    gl_->GetDoublev(BGL_PROJECTION_MATRIX, projection.data());

    for (std::size_t index = 0; index < positions.size(); ++index)
    {
        const BuildVector3 &point = positions[index];
        const GLdouble eyeX = modelView[0] * point.x + modelView[4] * point.y +
            modelView[8] * point.z + modelView[12];
        const GLdouble eyeY = modelView[1] * point.x + modelView[5] * point.y +
            modelView[9] * point.z + modelView[13];
        const GLdouble eyeZ = modelView[2] * point.x + modelView[6] * point.y +
            modelView[10] * point.z + modelView[14];
        const GLdouble eyeW = modelView[3] * point.x + modelView[7] * point.y +
            modelView[11] * point.z + modelView[15];
        const GLdouble clipX = projection[0] * eyeX + projection[4] * eyeY +
            projection[8] * eyeZ + projection[12] * eyeW;
        const GLdouble clipY = projection[1] * eyeX + projection[5] * eyeY +
            projection[9] * eyeZ + projection[13] * eyeW;
        const GLdouble clipW = projection[3] * eyeX + projection[7] * eyeY +
            projection[11] * eyeZ + projection[15] * eyeW;
        if (clipW <= 1.0e-8) return false;

        const double u = std::clamp(clipX / clipW * 0.5 + 0.5, 0.0, 1.0);
        const double v = std::clamp(clipY / clipW * 0.5 + 0.5, 0.0, 1.0);
        projected[index].u = static_cast<float>(u);
        projected[index].v = static_cast<float>(v);
    }
    return true;
}

void BuildOpenGLRenderer::DrawMirrorSurfaces(const std::vector<MirrorDraw> &mirrors)
{
    if (!imports_ || !imports_->mirrors || !imports_->portalVisibility || mirrors.empty()) return;
    /**
     * @brief Handles push state for this part of NeoBuild.
     * @return The push state value.
     */
    gl_->PushState();
    /**
     * @brief Sets the sampler to the value supplied by the caller.
     * @param LinearClamp The linear clamp value used by this operation.
     * @return The set sampler value.
     */
    gl_->SetSampler(BuildGLCore::Sampler::LinearClamp);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_TRUE The gl_true value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_TRUE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(BGL_ALPHA_TEST);
    /**
     * @brief Handles enable for this part of NeoBuild.
     * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
     * @return The enable value.
     */
    gl_->Enable(GL_TEXTURE_2D);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_CULL_FACE The gl_cull_face value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_CULL_FACE);

    for (const MirrorDraw &mirror : mirrors)
    {
        const auto texture = mirrorTextures_.find(mirror.textureKey);
        if (texture == mirrorTextures_.end() || texture->second.handle == 0) continue;
        const auto &clips = imports_->portalVisibility->GetScissorRectangles(
            static_cast<std::size_t>(mirror.sector));
        /**
         * @brief Handles bind texture for this part of NeoBuild.
         * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
         * @param handle The handle value used by this operation.
         * @return The bind texture value.
         */
        gl_->BindTexture(GL_TEXTURE_2D, texture->second.handle);
        /**
         * @brief Handles disable for this part of NeoBuild.
         * @param GL_BLEND The gl_blend value used by this operation.
         * @return The disable value.
         */
        gl_->Disable(GL_BLEND);
        /**
         * @brief Handles color4f for this part of NeoBuild.
         * @param reflectivity The reflectivity value used by this operation.
         * @param reflectivity The reflectivity value used by this operation.
         * @param reflectivity The reflectivity value used by this operation.
         * @param f The f value used by this operation.
         * @return The color4f value.
         */
        gl_->Color4f(mirror.reflectivity, mirror.reflectivity,
                  mirror.reflectivity, 1.0f);

        for (const BuildPortalScissor &clip : clips)
        {
            if (clip.width <= 0 || clip.height <= 0) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(clip.x, clip.y, clip.width, clip.height);
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            for (std::size_t index = 0; index < mirror.positions.size(); ++index)
            {
                const BuildVector3 &position = mirror.positions[index];
                const BuildOverlayVertex &uv = mirror.projected[index];
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u The u value used by this operation.
                 * @param v The v value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(uv.u, uv.v);
                /**
                 * @brief Handles vertex3d for this part of NeoBuild.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @param z The z value used by this operation.
                 * @return The vertex3d value.
                 */
                gl_->Vertex3d(position.x, position.y, position.z);
            }
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
        }
    }

    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles pop state for this part of NeoBuild.
     * @return The pop state value.
     */
    gl_->PopState();
}

bool BuildOpenGLRenderer::RenderWorld(const BuildWorld &world)
{
    if (!frameActive_ || !imports_ || !imports_->geometry || !imports_->portalVisibility)
        return false;

    std::vector<MirrorDraw> mirrorDraws;
    std::vector<std::uint64_t> activeMirrorIds;
    if (imports_->mirrors && !imports_->mirrors->GetSurfaces().empty())
    {
        const BuildViewport originalViewport = viewport_;
        if (!imports_->portalVisibility->Scan(world.camera, originalViewport)) return false;
        const auto &sourceStates = imports_->portalVisibility->GetSectorStates();
        /**
         * @brief Handles original visibility for this part of NeoBuild.
         * @return The original visibility value.
         */
        std::vector<std::uint8_t> originalVisibility(sourceStates.size(), 0);
        for (std::size_t index = 0; index < sourceStates.size(); ++index)
            originalVisibility[index] = sourceStates[index].visible ? 1u : 0u;

        for (const BuildMirrorSurface &surface : imports_->mirrors->GetSurfaces())
        {
            if (!surface.enabled || surface.wall < 0 ||
                static_cast<std::size_t>(surface.wall) >= world.walls.size())
                continue;

            std::int32_t ownerSector = -1;
            std::array<BuildVector3, 4> positions{};
            if (!BuildMirrorPositions(world, surface, ownerSector, positions) ||
                static_cast<std::size_t>(ownerSector) >= originalVisibility.size() ||
                originalVisibility[static_cast<std::size_t>(ownerSector)] == 0)
                continue;

            const BuildWall &wall = world.walls[static_cast<std::size_t>(surface.wall)];
            const BuildWall &next = world.walls[wall.point2];
            const double side = (static_cast<double>(next.x) - wall.x) *
                (world.camera.position.y - wall.y) -
                (static_cast<double>(next.y) - wall.y) *
                (world.camera.position.x - wall.x);
            if (!surface.doubleSided && side <= 1.0e-8) continue;

            BuildMirrorCamera reflectedCamera;
            if (!imports_->geometry->ReflectCameraAcrossWall(world.camera, surface.wall,
                                                              reflectedCamera))
                continue;
            reflectedCamera.camera.sector = world.camera.sector;

            const std::uint32_t targetWidth = std::max(1u, static_cast<std::uint32_t>(
                std::lround(static_cast<double>(originalViewport.width) * surface.resolutionScale)));
            const std::uint32_t targetHeight = std::max(1u, static_cast<std::uint32_t>(
                std::lround(static_cast<double>(originalViewport.height) * surface.resolutionScale)));
            viewport_ = originalViewport;
            viewport_.width = targetWidth;
            viewport_.height = targetHeight;
            viewport_.aspect = static_cast<double>(targetWidth) / targetHeight;
            if (!EnsureMirrorTexture(surface.id, targetWidth, targetHeight))
                continue;
            if (!RenderScene(world, reflectedCamera.camera, true, surface.wall))
                continue;

            MirrorDraw draw;
            draw.id = surface.id;
            draw.textureKey = surface.id;
            draw.wall = surface.wall;
            draw.sector = ownerSector;
            draw.positions = positions;
            draw.reflectivity = surface.reflectivity;

            const auto texture = mirrorTextures_.find(surface.id);
            if (texture == mirrorTextures_.end() || texture->second.handle == 0) continue;
            /**
             * @brief Handles bind texture for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @param handle The handle value used by this operation.
             * @return The bind texture value.
             */
            gl_->BindTexture(GL_TEXTURE_2D, texture->second.handle);
            /**
             * @brief Handles copy tex sub image2 d for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
             * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
             * @return The copy tex sub image2 d value.
             */
            gl_->CopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                                viewportOffsetX_, viewportOffsetY_,
                                static_cast<GLsizei>(targetWidth),
                                static_cast<GLsizei>(targetHeight));
            if (gl_->GetError() != GL_NO_ERROR) continue;

            // The reflected render left the reflected camera matrices active.
            // Project the mirror polygon with the viewer's actual camera so its
            // texture coordinates line up with the mirror in the main pass.
            if (!ConfigureCamera(world.camera, false)) continue;
            if (!ProjectMirrorPositions(positions, draw.projected)) continue;
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            mirrorDraws.push_back(std::move(draw));
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param id The id value used by this operation.
             * @return The push_back value.
             */
            activeMirrorIds.push_back(surface.id);
        }

        viewport_ = originalViewport;
        if (!RenderScene(world, world.camera, false, -1)) return false;
        /**
         * @brief Draws mirror surfaces using the supplied position and size.
         * @param mirrorDraws The mirror draws value used by this operation.
         * @return The draw mirror surfaces value.
         */
        DrawMirrorSurfaces(mirrorDraws);

        for (auto texture = mirrorTextures_.begin(); texture != mirrorTextures_.end();)
        {
            if (std::find(activeMirrorIds.begin(), activeMirrorIds.end(), texture->first) == activeMirrorIds.end())
            {
                if (texture->second.handle != 0)
                    /**
                     * @brief Handles delete textures for this part of NeoBuild.
                     * @param handle The handle value used by this operation.
                     * @return The delete textures value.
                     */
                    gl_->DeleteTextures(1, &texture->second.handle);
                texture = mirrorTextures_.erase(texture);
            }
            else
            {
                ++texture;
            }
        }
    }
    else
    {
        if (!RenderScene(world, world.camera, false, -1)) return false;
        for (const auto &texture : mirrorTextures_)
            if (texture.second.handle != 0) gl_->DeleteTextures(1, &texture.second.handle);
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        mirrorTextures_.clear();
    }

    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::RenderEditorWorld(const BuildWorld &world)
{
    if (!frameActive_ || !imports_ || !imports_->geometry || !imports_->portalVisibility)
        return false;

    // Editor views draw every sector. This flag keeps mirror walls on their map textures.
    return RenderScene(world, world.camera, true, -1, true);
}

bool BuildOpenGLRenderer::RenderOverlays(
    const BuildWorld &world, const std::vector<BuildOverlayCommand> &commands)
{
    if (!frameActive_ || commands.empty()) return frameActive_;

    viewportOffsetX_ = static_cast<std::int32_t>(viewport_.x);
    viewportOffsetY_ = static_cast<std::int32_t>(viewport_.y);
    /**
     * @brief Handles viewport for this part of NeoBuild.
     * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
     * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
     * @return The viewport value.
     */
    gl_->Viewport(viewportOffsetX_, viewportOffsetY_,
                  static_cast<GLsizei>(viewport_.width),
                  static_cast<GLsizei>(viewport_.height));
    /**
     * @brief Handles push state for this part of NeoBuild.
     * @return The push state value.
     */
    gl_->PushState();
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_PROJECTION The bgl_projection value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_PROJECTION);
    /**
     * @brief Handles push matrix for this part of NeoBuild.
     * @return The push matrix value.
     */
    gl_->PushMatrix();
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();
    /**
     * @brief Handles ortho for this part of NeoBuild.
     * @return The ortho value.
     */
    gl_->Ortho(0.0, static_cast<double>(viewport_.width),
            static_cast<double>(viewport_.height), 0.0, -1.0, 1.0);
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles push matrix for this part of NeoBuild.
     * @return The push matrix value.
     */
    gl_->PushMatrix();
    /**
     * @brief Loads identity from the configured game data.
     * @return The load identity value.
     */
    gl_->LoadIdentity();

    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_DEPTH_TEST The gl_depth_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_DEPTH_TEST);
    /**
     * @brief Handles depth mask for this part of NeoBuild.
     * @param GL_FALSE The gl_false value used by this operation.
     * @return The depth mask value.
     */
    gl_->DepthMask(GL_FALSE);
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_CULL_FACE The gl_cull_face value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_CULL_FACE);

    for (const BuildOverlayCommand &command : commands)
    {
        if (command.hasClip && command.clipWidth > 0.0f && command.clipHeight > 0.0f)
        {
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            const int x = static_cast<int>(std::max(0.0f, command.clipX));
            const int y = static_cast<int>(std::max(0.0f, command.clipY));
            const int width = static_cast<int>(std::max(0.0f, command.clipWidth));
            const int height = static_cast<int>(std::max(0.0f, command.clipHeight));
            /**
             * @brief Sets the scissor to the value supplied by the caller.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The set scissor value.
             */
            SetScissor(x, y, width, height);
        }
        else
        {
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_SCISSOR_TEST);
            /**
             * @brief Handles scissor for this part of NeoBuild.
             * @param viewportOffsetX_ The viewport offset x_ value used by this operation.
             * @param viewportOffsetY_ The viewport offset y_ value used by this operation.
             * @return The scissor value.
             */
            gl_->Scissor(viewportOffsetX_, viewportOffsetY_,
                         static_cast<GLsizei>(viewport_.width),
                         static_cast<GLsizei>(viewport_.height));
        }

        if (command.type == BuildOverlayType::IndexedImage)
        {
            if (command.imageWidth == 0 || command.imageHeight == 0 ||
                static_cast<std::uint64_t>(command.imageWidth) * command.imageHeight !=
                    /**
                     * @brief Handles size for this part of NeoBuild.
                     * @return The size value.
                     */
                    command.imagePixels.size())
                continue;

            /**
             * @brief Handles rgba for this part of NeoBuild.
             * @param u The u value used by this operation.
             * @return The rgba value.
             */
            std::vector<std::uint8_t> rgba(command.imagePixels.size() * 4u);
            for (std::size_t pixel = 0; pixel < command.imagePixels.size(); ++pixel)
            {
                const std::size_t paletteOffset =
                    static_cast<std::size_t>(command.imagePixels[pixel]) * 3u;
                for (std::size_t channel = 0; channel < 3; ++channel)
                {
                    const unsigned int value = command.imagePalette[paletteOffset + channel];
                    rgba[pixel * 4u + channel] = static_cast<std::uint8_t>(
                        std::min(value <= 63u ? value * 4u : value, 255u));
                }
                rgba[pixel * 4u + 3u] = 255u;
            }

            GLuint imageTexture = 0;
            /**
             * @brief Handles gen textures for this part of NeoBuild.
             * @param imageTexture The image texture value used by this operation.
             * @return The gen textures value.
             */
            gl_->GenTextures(1, &imageTexture);
            if (imageTexture == 0) continue;
            /**
             * @brief Handles bind texture for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @param imageTexture The image texture value used by this operation.
             * @return The bind texture value.
             */
            gl_->BindTexture(GL_TEXTURE_2D, imageTexture);
            /**
             * @brief Sets the sampler to the value supplied by the caller.
             * @param NearestClamp The nearest clamp value used by this operation.
             * @return The set sampler value.
             */
            gl_->SetSampler(BuildGLCore::Sampler::NearestClamp);
            /**
             * @brief Handles pixel storei for this part of NeoBuild.
             * @param GL_UNPACK_ALIGNMENT The gl_unpack_alignment value used by this operation.
             * @return The pixel storei value.
             */
            gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
            /**
             * @brief Handles tex image2 d for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @param GL_RGBA The gl_rgba value used by this operation.
             * @param GL_RGBA The gl_rgba value used by this operation.
             * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
             * @return The tex image2 d value.
             */
            gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                static_cast<GLsizei>(command.imageWidth),
                static_cast<GLsizei>(command.imageHeight), 0,
                /**
                 * @brief Handles data for this part of NeoBuild.
                 * @return The data value.
                 */
                GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_TEXTURE_2D);
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(BGL_ALPHA_TEST);
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_BLEND The gl_blend value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_BLEND);
            /**
             * @brief Handles color4f for this part of NeoBuild.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @return The color4f value.
             */
            gl_->Color4f(1.0f, 1.0f, 1.0f, 1.0f);
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            for (const BuildOverlayVertex &vertex : command.vertices)
            {
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u The u value used by this operation.
                 * @param v The v value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(vertex.u, vertex.v);
                /**
                 * @brief Handles vertex2f for this part of NeoBuild.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The vertex2f value.
                 */
                gl_->Vertex2f(vertex.x, vertex.y);
            }
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_TEXTURE_2D);
            /**
             * @brief Handles delete textures for this part of NeoBuild.
             * @param imageTexture The image texture value used by this operation.
             * @return The delete textures value.
             */
            gl_->DeleteTextures(1, &imageTexture);
            /**
             * @brief Sets the sampler to the value supplied by the caller.
             * @param LinearRepeat The linear repeat value used by this operation.
             * @return The set sampler value.
             */
            gl_->SetSampler(world.detailHigh ? BuildGLCore::Sampler::NearestRepeat
                                             : BuildGLCore::Sampler::LinearRepeat);
            continue;
        }

        if (command.type == BuildOverlayType::Line)
        {
            const std::array<std::uint8_t, 768> *lookup = imports_ && imports_->palette
                /**
                 * @brief Returns the current lookup.
                 * @return The get lookup value.
                 */
                ? imports_->palette->GetLookup(0) : nullptr;
            const std::array<std::uint8_t, 768> &colors = lookup ? *lookup : world.palette;
            const std::size_t colorOffset = static_cast<std::size_t>(command.palette) * 3u;
            const auto channel = [&](std::size_t index)
            {
                const unsigned int value = colors[colorOffset + index];
                return static_cast<GLubyte>(value <= 63u ? value * 4u : value);
            };
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_TEXTURE_2D);
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_BLEND The gl_blend value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_BLEND);
            /**
             * @brief Handles color3ub for this part of NeoBuild.
             * @return The color3ub value.
             */
            gl_->Color3ub(channel(0), channel(1), channel(2));
            // Core profile has no wide lines, so a line is drawn as a thin quad.
            const float half = std::max(1.0f, command.vertices[1].u) * 0.5f;
            const float lx = command.vertices[1].x - command.vertices[0].x;
            const float ly = command.vertices[1].y - command.vertices[0].y;
            const float length = std::sqrt(lx * lx + ly * ly);
            if (length <= 0.0f) continue;
            const float nx = -ly / length * half;
            const float ny = lx / length * half;
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            /**
             * @brief Handles vertex2f for this part of NeoBuild.
             * @param nx The nx value used by this operation.
             * @param ny The ny value used by this operation.
             * @return The vertex2f value.
             */
            gl_->Vertex2f(command.vertices[0].x + nx, command.vertices[0].y + ny);
            /**
             * @brief Handles vertex2f for this part of NeoBuild.
             * @param nx The nx value used by this operation.
             * @param ny The ny value used by this operation.
             * @return The vertex2f value.
             */
            gl_->Vertex2f(command.vertices[1].x + nx, command.vertices[1].y + ny);
            /**
             * @brief Handles vertex2f for this part of NeoBuild.
             * @param nx The nx value used by this operation.
             * @param ny The ny value used by this operation.
             * @return The vertex2f value.
             */
            gl_->Vertex2f(command.vertices[1].x - nx, command.vertices[1].y - ny);
            /**
             * @brief Handles vertex2f for this part of NeoBuild.
             * @param nx The nx value used by this operation.
             * @param ny The ny value used by this operation.
             * @return The vertex2f value.
             */
            gl_->Vertex2f(command.vertices[0].x - nx, command.vertices[0].y - ny);
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
            continue;
        }

        if (command.type == BuildOverlayType::TileQuad)
        {
            if (!BindTile(command.tile, command.palette, command.shade)) continue;
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(GL_TEXTURE_2D);
            /**
             * @brief Handles enable for this part of NeoBuild.
             * @param BGL_ALPHA_TEST The bgl_alpha_test value used by this operation.
             * @return The enable value.
             */
            gl_->Enable(BGL_ALPHA_TEST);
            /**
             * @brief Handles alpha func for this part of NeoBuild.
             * @param GL_GREATER The gl_greater value used by this operation.
             * @param f The f value used by this operation.
             * @return The alpha func value.
             */
            gl_->AlphaFunc(GL_GREATER, 0.0f);
            if (command.translucent)
            {
                /**
                 * @brief Handles enable for this part of NeoBuild.
                 * @param GL_BLEND The gl_blend value used by this operation.
                 * @return The enable value.
                 */
                gl_->Enable(GL_BLEND);
                /**
                 * @brief Handles blend func for this part of NeoBuild.
                 * @param GL_SRC_ALPHA The gl_src_alpha value used by this operation.
                 * @param GL_ONE_MINUS_SRC_ALPHA The gl_one_minus_src_alpha value used by this operation.
                 * @return The blend func value.
                 */
                gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            }
            else
            {
                /**
                 * @brief Handles disable for this part of NeoBuild.
                 * @param GL_BLEND The gl_blend value used by this operation.
                 * @return The disable value.
                 */
                gl_->Disable(GL_BLEND);
            }
            const float shade = BuildGLShadeMultiplier(imports_, command.shade);
            /**
             * @brief Handles color4f for this part of NeoBuild.
             * @param shade The shade value used by this operation.
             * @param shade The shade value used by this operation.
             * @param shade The shade value used by this operation.
             * @param f The f value used by this operation.
             * @return The color4f value.
             */
            gl_->Color4f(shade, shade, shade, command.translucent ? 0.65f : 1.0f);
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            for (const BuildOverlayVertex &vertex : command.vertices)
            {
                /**
                 * @brief Handles tex coord2f for this part of NeoBuild.
                 * @param u The u value used by this operation.
                 * @param v The v value used by this operation.
                 * @return The tex coord2f value.
                 */
                gl_->TexCoord2f(vertex.u, vertex.v);
                /**
                 * @brief Handles vertex2f for this part of NeoBuild.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The vertex2f value.
                 */
                gl_->Vertex2f(vertex.x, vertex.y);
            }
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
            continue;
        }

        if (command.type == BuildOverlayType::Text)
        {
            const std::array<std::uint8_t, 768> *lookup = imports_ && imports_->palette
                /**
                 * @brief Returns the current lookup.
                 * @return The get lookup value.
                 */
                ? imports_->palette->GetLookup(0) : nullptr;
            const std::array<std::uint8_t, 768> &colors = lookup ? *lookup : world.palette;
            const std::size_t colorOffset = static_cast<std::size_t>(command.palette) * 3u;
            const auto channel = [&](std::size_t index)
            {
                const unsigned int value = colors[colorOffset + index];
                return static_cast<GLubyte>(value <= 63u ? value * 4u : value);
            };
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_TEXTURE_2D The gl_texture_2 d value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_TEXTURE_2D);
            /**
             * @brief Handles disable for this part of NeoBuild.
             * @param GL_BLEND The gl_blend value used by this operation.
             * @return The disable value.
             */
            gl_->Disable(GL_BLEND);
            /**
             * @brief Handles color3ub for this part of NeoBuild.
             * @return The color3ub value.
             */
            gl_->Color3ub(channel(0), channel(1), channel(2));
            const auto &font = command.smallFont ? world.smallTextFont : world.textFont;
            const float characterWidth = command.smallFont ? 4.0f : 8.0f;
            float x = command.vertices[0].x;
            const float y = command.vertices[0].y;
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @param GL_QUADS The gl_quads value used by this operation.
             * @return The begin value.
             */
            gl_->Begin(GL_QUADS);
            for (const unsigned char character : command.text)
            {
                const std::size_t glyphOffset = static_cast<std::size_t>(character) * 8u;
                for (std::size_t glyphY = 0; glyphY < 8u; ++glyphY)
                {
                    const std::uint8_t bits = font[glyphOffset + glyphY];
                    for (std::size_t glyphX = 0; glyphX < static_cast<std::size_t>(characterWidth); ++glyphX)
                    {
                        if ((bits & (1u << (7u - glyphX))) == 0) continue;
                        const float px = x + static_cast<float>(glyphX);
                        const float py = y + static_cast<float>(glyphY);
                        /**
                         * @brief Handles vertex2f for this part of NeoBuild.
                         * @param px The px value used by this operation.
                         * @param py The py value used by this operation.
                         * @return The vertex2f value.
                         */
                        gl_->Vertex2f(px, py);
                        /**
                         * @brief Handles vertex2f for this part of NeoBuild.
                         * @param f The f value used by this operation.
                         * @param py The py value used by this operation.
                         * @return The vertex2f value.
                         */
                        gl_->Vertex2f(px + 1.0f, py);
                        /**
                         * @brief Handles vertex2f for this part of NeoBuild.
                         * @param f The f value used by this operation.
                         * @param f The f value used by this operation.
                         * @return The vertex2f value.
                         */
                        gl_->Vertex2f(px + 1.0f, py + 1.0f);
                        /**
                         * @brief Handles vertex2f for this part of NeoBuild.
                         * @param px The px value used by this operation.
                         * @param f The f value used by this operation.
                         * @return The vertex2f value.
                         */
                        gl_->Vertex2f(px, py + 1.0f);
                    }
                }
                x += characterWidth;
            }
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
            gl_->End();
        }
    }

    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles pop matrix for this part of NeoBuild.
     * @return The pop matrix value.
     */
    gl_->PopMatrix();
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_PROJECTION The bgl_projection value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_PROJECTION);
    /**
     * @brief Handles pop matrix for this part of NeoBuild.
     * @return The pop matrix value.
     */
    gl_->PopMatrix();
    /**
     * @brief Handles matrix mode for this part of NeoBuild.
     * @param BGL_MODELVIEW The bgl_modelview value used by this operation.
     * @return The matrix mode value.
     */
    gl_->MatrixMode(BGL_MODELVIEW);
    /**
     * @brief Handles pop state for this part of NeoBuild.
     * @return The pop state value.
     */
    gl_->PopState();
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::ReadFrameRGBA(std::vector<std::uint8_t> &pixels)
{
    if (!IsInitialized() || viewport_.width == 0 || viewport_.height == 0)
        return false;
    const std::uint64_t pixelCount = static_cast<std::uint64_t>(viewport_.width) * viewport_.height;
    if (pixelCount > std::numeric_limits<std::size_t>::max() / 4u)
        return false;
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The resize value.
     */
    pixels.resize(static_cast<std::size_t>(pixelCount) * 4u);
    /**
     * @brief Handles pixel storei for this part of NeoBuild.
     * @param GL_PACK_ALIGNMENT The gl_pack_alignment value used by this operation.
     * @return The pixel storei value.
     */
    gl_->PixelStorei(GL_PACK_ALIGNMENT, 1);
    /**
     * @brief Handles read pixels for this part of NeoBuild.
     * @param GL_RGBA The gl_rgba value used by this operation.
     * @param GL_UNSIGNED_BYTE The gl_unsigned_byte value used by this operation.
     * @return The read pixels value.
     */
    gl_->ReadPixels(static_cast<GLint>(viewport_.x),
                    static_cast<GLint>(viewport_.y),
                    static_cast<GLsizei>(viewport_.width),
                    static_cast<GLsizei>(viewport_.height), GL_RGBA, GL_UNSIGNED_BYTE,
                    /**
                     * @brief Handles data for this part of NeoBuild.
                     * @return The data value.
                     */
                    pixels.data());
    return gl_->GetError() == GL_NO_ERROR;
}

bool BuildOpenGLRenderer::EndFrame()
{
    if (!frameActive_) return false;
    /**
     * @brief Handles disable for this part of NeoBuild.
     * @param GL_SCISSOR_TEST The gl_scissor_test value used by this operation.
     * @return The disable value.
     */
    gl_->Disable(GL_SCISSOR_TEST);
    /**
     * @brief Handles flush for this part of NeoBuild.
     * @return The flush value.
     */
    gl_->Flush();
    frameActive_ = false;
    return gl_->GetError() == GL_NO_ERROR;
}

void BuildOpenGLRenderer::InvalidateTextures() noexcept
{
    if (textures_.empty())
    {
        resourceRevision_ = imports_ && imports_->world ? imports_->world->resourceRevision : 0;
        return;
    }
    std::vector<unsigned int> handles;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    handles.reserve(textures_.size());
    for (const auto &entry : textures_) handles.push_back(entry.second);
    /**
     * @brief Handles delete textures for this part of NeoBuild.
     * @return The delete textures value.
     */
    gl_->DeleteTextures(static_cast<GLsizei>(handles.size()), handles.data());
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    textures_.clear();
    resourceRevision_ = imports_ && imports_->world ? imports_->world->resourceRevision : 0;
}
