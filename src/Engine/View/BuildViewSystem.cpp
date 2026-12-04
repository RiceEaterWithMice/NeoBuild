/**
 * @file BuildViewSystem.cpp
 * @brief Manages the camera, viewport and drawing requests passed to the renderer.
 */
#include "BuildViewSystem.h"

#include "../Core/BuildWorld.h"
#include "../Renderer/BuildRenderer.h"
#include "../Systems/BuildTimer.h"
#include "../Systems/BuildDebugOverlay.h"
#include "../Platform/BuildPlatform.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

/**
 * @brief Stores or manages the build view utilities data used by this part of the project.
 */
class BuildViewUtilities final
{
public:
static constexpr double BuildViewPi = 3.1415926535897932384626433832795;

static bool ClipLine(float &x0, float &y0, float &x1, float &y1,
              float left, float top, float right, float bottom) noexcept
{
    constexpr int Left = 1;
    constexpr int Right = 2;
    constexpr int Top = 4;
    constexpr int Bottom = 8;
    const auto code = [=](float x, float y)
    {
        int result = 0;
        if (x < left) result |= Left;
        else if (x > right) result |= Right;
        if (y < top) result |= Top;
        else if (y > bottom) result |= Bottom;
        return result;
    };

    int code0 = code(x0, y0);
    int code1 = code(x1, y1);
    for (int iteration = 0; iteration < 16; ++iteration)
    {
        if ((code0 | code1) == 0) return true;
        if ((code0 & code1) != 0) return false;

        const int outside = code0 != 0 ? code0 : code1;
        float x = 0.0f;
        float y = 0.0f;
        if ((outside & Top) != 0)
        {
            if (std::abs(y1 - y0) < 1.0e-8f) return false;
            x = x0 + (x1 - x0) * (top - y0) / (y1 - y0);
            y = top;
        }
        else if ((outside & Bottom) != 0)
        {
            if (std::abs(y1 - y0) < 1.0e-8f) return false;
            x = x0 + (x1 - x0) * (bottom - y0) / (y1 - y0);
            y = bottom;
        }
        else if ((outside & Right) != 0)
        {
            if (std::abs(x1 - x0) < 1.0e-8f) return false;
            y = y0 + (y1 - y0) * (right - x0) / (x1 - x0);
            x = right;
        }
        else
        {
            if (std::abs(x1 - x0) < 1.0e-8f) return false;
            y = y0 + (y1 - y0) * (left - x0) / (x1 - x0);
            x = left;
        }

        if (outside == code0)
        {
            x0 = x;
            y0 = y;
            code0 = code(x0, y0);
        }
        else
        {
            x1 = x;
            y1 = y;
            code1 = code(x1, y1);
        }
    }
    return false;
}

static void AppendU16(std::ofstream &stream, std::uint16_t value)
{
    const std::array<char, 2> bytes = {
        static_cast<char>(value & 0xffu),
        static_cast<char>((value >> 8u) & 0xffu)
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

static void AppendU32(std::ofstream &stream, std::uint32_t value)
{
    const std::array<char, 4> bytes = {
        static_cast<char>(value & 0xffu),
        static_cast<char>((value >> 8u) & 0xffu),
        static_cast<char>((value >> 16u) & 0xffu),
        static_cast<char>((value >> 24u) & 0xffu)
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}
};

bool BuildViewSystem::SetViewport(std::uint32_t width, std::uint32_t height)
{
    return SetViewport(0, 0, width, height);
}

bool BuildViewSystem::SetViewport(std::uint32_t x, std::uint32_t y,
                                  std::uint32_t width, std::uint32_t height)
{
    if (!imports_ || !imports_->world || width == 0 || height == 0) return false;
    BuildViewport viewport;
    viewport.width = width;
    viewport.height = height;
    viewport.aspect = static_cast<double>(width) / static_cast<double>(height);
    viewport.x = x;
    viewport.y = y;
    imports_->world->viewport = viewport;
    return !imports_->renderer || imports_->renderer->Resize(viewport);
}

void BuildViewSystem::SetCamera(const BuildCamera &camera)
{
    camera_ = camera;
    if (imports_ && imports_->world) imports_->world->camera = camera;
}

void BuildViewSystem::SetRenderCamera(const BuildCamera &camera)
{
    renderCamera_ = camera;
    hasRenderCamera_ = true;
}

void BuildViewSystem::SetMouseCapture(bool captured)
{
    if (imports_ && imports_->platform)
        /**
         * @brief Sets the mouse capture to the value supplied by the caller.
         * @param captured The captured value used by this operation.
         * @return The set mouse capture value.
         */
        imports_->platform->SetMouseCapture(captured);
}

/**
 * @brief Returns the current camera.
 * @return The get camera value.
 */
const BuildCamera &BuildViewSystem::GetCamera() const noexcept
{
    return imports_ && imports_->world ? imports_->world->camera : camera_;
}

bool BuildViewSystem::RenderFrame()
{
    return RenderFrameInternal(false);
}

bool BuildViewSystem::RenderEditorFrame()
{
    return RenderFrameInternal(true);
}

bool BuildViewSystem::RenderFrameInternal(bool editorView)
{
    if (!imports_ || !imports_->world || !imports_->renderer) return false;
    BuildWorld &world = *imports_->world;

    // The renderer reads world.camera, so swap the override in for the frame and restore after.
    /**
     * @brief Stores or manages the camera override data used by this part of the project.
     */
    struct CameraOverride
    {
        BuildCamera &target;
        BuildCamera saved;
        bool active;
        CameraOverride(BuildCamera &camera, const BuildCamera &override, bool use)
            : target(camera), saved(camera), active(use)
        {
            if (active) target = override;
        }
        ~CameraOverride() { if (active) target = saved; }
    } cameraOverride(world.camera, renderCamera_, hasRenderCamera_);
    hasRenderCamera_ = false;

    if (!imports_->renderer->BeginFrame(world, world.camera)) return false;
    bool rendered = false;
    if (editorView)
    {
        BuildEditorRenderer *editorRenderer = dynamic_cast<BuildEditorRenderer *>(imports_->renderer);
        rendered = editorRenderer
            /**
             * @brief Handles render editor world for this part of NeoBuild.
             * @param world Map and world data used by this operation.
             * @return The render editor world value.
             */
            ? editorRenderer->RenderEditorWorld(world)
            /**
             * @brief Handles render world for this part of NeoBuild.
             * @param world Map and world data used by this operation.
             * @return The render world value.
             */
            : imports_->renderer->RenderWorld(world);
    } else
    {
        rendered = imports_->renderer->RenderWorld(world);
    }
    const bool overlays = rendered && imports_->renderer->RenderOverlays(world, overlayCommands_);
    const bool debugOverlay = overlays && (!imports_->debugOverlay || imports_->debugOverlay->RenderFrame());
    const bool ended = imports_->renderer->EndFrame();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    overlayCommands_.clear();
    if (!rendered || !overlays || !debugOverlay || !ended) return false;
    ++world.frameNumber;
    ++world.animationClock;
    if (imports_->timer) imports_->timer->Pump();
    return true;
}

bool BuildViewSystem::DrawLine(float x1, float y1, float x2, float y2,
                               std::uint8_t paletteColor, float lineWidth)
{
    if (!std::isfinite(x1) || !std::isfinite(y1) || !std::isfinite(x2) ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param y2 The y2 value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(y2) || !std::isfinite(lineWidth) || lineWidth <= 0.0f)
        return false;
    BuildOverlayCommand command;
    command.type = BuildOverlayType::Line;
    command.vertices[0] = { x1, y1, 0.0f, 0.0f };
    command.vertices[1] = { x2, y2, lineWidth, 0.0f };
    command.palette = paletteColor;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    overlayCommands_.push_back(std::move(command));
    return true;
}

bool BuildViewSystem::DrawText(float x, float y, std::string_view text,
                               std::uint8_t paletteColor, bool smallFont)
{
    if (!std::isfinite(x) || !std::isfinite(y) || text.empty()) return false;
    BuildOverlayCommand command;
    command.type = BuildOverlayType::Text;
    command.vertices[0].x = x;
    command.vertices[0].y = y;
    /**
     * @brief Handles assign for this part of NeoBuild.
     * @return The assign value.
     */
    command.text.assign(text.begin(), text.end());
    command.palette = paletteColor;
    command.smallFont = smallFont;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    overlayCommands_.push_back(std::move(command));
    return true;
}

bool BuildViewSystem::DrawRotatedTile(std::uint32_t tile, std::uint8_t palette,
                                      std::int8_t shade, float centerX, float centerY,
                                      float width, float height, float angleRadians,
                                      bool flipX, bool flipY, bool translucent)
{
    if (tile >= BuildMaxTiles || !std::isfinite(centerX) || !std::isfinite(centerY) ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param width Width in pixels.
         * @return The isfinite value.
         */
        !std::isfinite(width) || !std::isfinite(height) || !std::isfinite(angleRadians) ||
        width <= 0.0f || height <= 0.0f)
        return false;

    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;
    const float cosine = std::cos(angleRadians);
    const float sine = std::sin(angleRadians);
    const std::array<BuildVector2, 4> corners = {{
        { -halfWidth, -halfHeight }, { halfWidth, -halfHeight },
        { halfWidth, halfHeight }, { -halfWidth, halfHeight }
    }};
    const std::array<BuildVector2, 4> uv = {{
        { flipX ? 1.0 : 0.0, flipY ? 1.0 : 0.0 },
        { flipX ? 0.0 : 1.0, flipY ? 1.0 : 0.0 },
        { flipX ? 0.0 : 1.0, flipY ? 0.0 : 1.0 },
        { flipX ? 1.0 : 0.0, flipY ? 0.0 : 1.0 }
    }};

    BuildOverlayCommand command;
    command.type = BuildOverlayType::TileQuad;
    command.tile = tile;
    command.palette = palette;
    command.shade = shade;
    command.flipX = flipX;
    command.flipY = flipY;
    command.translucent = translucent;
    for (std::size_t index = 0; index < corners.size(); ++index)
    {
        const float x = static_cast<float>(corners[index].x);
        const float y = static_cast<float>(corners[index].y);
        command.vertices[index] = {
            centerX + x * cosine - y * sine,
            centerY + x * sine + y * cosine,
            static_cast<float>(uv[index].x),
            static_cast<float>(uv[index].y)
        };
    }
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    overlayCommands_.push_back(std::move(command));
    return true;
}

bool BuildViewSystem::DrawIndexedImage(const std::uint8_t *pixels,
                                                    std::size_t pixelCount,
                                                    std::uint32_t width,
                                                    std::uint32_t height,
                                                    const std::uint8_t *rgbPalette,
                                                    float centerX, float centerY,
                                                    float drawWidth, float drawHeight)
{
    if (!pixels || !rgbPalette || width == 0 || height == 0 ||
        static_cast<std::uint64_t>(width) * height != pixelCount ||
        pixelCount > 320u * 240u ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param centerX The center x value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(centerX) || !std::isfinite(centerY) ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param drawWidth The draw width value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(drawWidth) || !std::isfinite(drawHeight) ||
        drawWidth <= 0.0f || drawHeight <= 0.0f)
        return false;

    BuildOverlayCommand command;
    command.type = BuildOverlayType::IndexedImage;
    command.imageWidth = width;
    command.imageHeight = height;
    /**
     * @brief Handles assign for this part of NeoBuild.
     * @param pixels The pixels value used by this operation.
     * @param pixelCount The pixel count value used by this operation.
     * @return The assign value.
     */
    command.imagePixels.assign(pixels, pixels + pixelCount);
    std::copy_n(rgbPalette, command.imagePalette.size(), command.imagePalette.begin());

    const float left = centerX - drawWidth * 0.5f;
    const float top = centerY - drawHeight * 0.5f;
    const float right = centerX + drawWidth * 0.5f;
    const float bottom = centerY + drawHeight * 0.5f;
    command.vertices = {{
        { left, top, 0.0f, 0.0f },
        { right, top, 1.0f, 0.0f },
        { right, bottom, 1.0f, 1.0f },
        { left, bottom, 0.0f, 1.0f }
    }};
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    overlayCommands_.push_back(std::move(command));
    return true;
}

bool BuildViewSystem::AddClippedLine(float x1, float y1, float x2, float y2,
                                     const BuildAutomapOptions &clip, std::uint8_t color)
{
    const float right = clip.x + clip.width - 1.0f;
    const float bottom = clip.y + clip.height - 1.0f;
    if (clip.width <= 0.0f || clip.height <= 0.0f ||
        /**
         * @brief Handles clip line for this part of NeoBuild.
         * @param x1 The x1 value used by this operation.
         * @param y1 The y1 value used by this operation.
         * @param x2 The x2 value used by this operation.
         * @param y2 The y2 value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param right The right value used by this operation.
         * @param bottom The bottom value used by this operation.
         * @return The clip line value.
         */
        !BuildViewUtilities::ClipLine(x1, y1, x2, y2, clip.x, clip.y, right, bottom))
        return false;
    return DrawLine(x1, y1, x2, y2, color);
}

bool BuildViewSystem::DrawAutomap(const BuildAutomapOptions &options)
{
    if (!imports_ || !imports_->world || options.width <= 0.0f || options.height <= 0.0f ||
        options.scale <= 0.0 || !std::isfinite(options.scale) ||
        /**
         * @brief Handles isfinite for this part of NeoBuild.
         * @param centerX The center x value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(options.centerX) || !std::isfinite(options.centerY))
        return false;

    const BuildWorld &world = *imports_->world;
    const double angle = options.rotateWithCamera
        ? -static_cast<double>(world.camera.angle & 2047) * (2.0 * BuildViewUtilities::BuildViewPi / 2048.0)
        : -static_cast<double>(options.angle & 2047) * (2.0 * BuildViewUtilities::BuildViewPi / 2048.0);
    const double cosine = std::cos(angle);
    const double sine = std::sin(angle);
    const double centerX = options.centerX;
    const double centerY = options.centerY;
    const auto transform = [&](double x, double y)
    {
        const double dx = (x - centerX) * options.scale;
        const double dy = (y - centerY) * options.scale;
        return BuildVector2{
            static_cast<double>(options.x + options.width * 0.5f) + dx * cosine - dy * sine,
            static_cast<double>(options.y + options.height * 0.5f) - (dx * sine + dy * cosine)
        };
    };

    bool drewAnything = false;
    if (options.showGrid && options.gridSpacing > 0.0)
    {
        const double halfWorldWidth = options.width / (2.0 * options.scale);
        const double halfWorldHeight = options.height / (2.0 * options.scale);
        const double extent = std::max(halfWorldWidth, halfWorldHeight) * 1.5;
        const double step = options.gridSpacing;
        const double firstX = std::floor((centerX - extent) / step) * step;
        const double firstY = std::floor((centerY - extent) / step) * step;
        const std::size_t lineCount = static_cast<std::size_t>(std::min(200.0, std::ceil(extent * 2.0 / step) + 1.0));
        for (std::size_t index = 0; index < lineCount; ++index)
        {
            const double coordinateX = firstX + static_cast<double>(index) * step;
            const double coordinateY = firstY + static_cast<double>(index) * step;
            const BuildVector2 a = transform(coordinateX, centerY - extent);
            const BuildVector2 b = transform(coordinateX, centerY + extent);
            const BuildVector2 c = transform(centerX - extent, coordinateY);
            const BuildVector2 d = transform(centerX + extent, coordinateY);
            drewAnything = AddClippedLine(static_cast<float>(a.x), static_cast<float>(a.y),
                                          static_cast<float>(b.x), static_cast<float>(b.y),
                                          options, 8) || drewAnything;
            drewAnything = AddClippedLine(static_cast<float>(c.x), static_cast<float>(c.y),
                                          static_cast<float>(d.x), static_cast<float>(d.y),
                                          options, 8) || drewAnything;
        }
    }

    for (std::size_t sectorIndex = 0; sectorIndex < world.sectors.size(); ++sectorIndex)
    {
        const BuildSector &sector = world.sectors[sectorIndex];
        const std::uint64_t end = static_cast<std::uint64_t>(sector.firstWall) + sector.wallCount;
        if (end > world.walls.size()) continue;
        for (std::uint64_t wallIndex = sector.firstWall; wallIndex < end; ++wallIndex)
        {
            const BuildWall &wall = world.walls[static_cast<std::size_t>(wallIndex)];
            if (wall.point2 >= world.walls.size()) continue;
            if (wall.nextWall >= 0 && static_cast<std::size_t>(wall.nextWall) < world.walls.size() &&
                static_cast<std::size_t>(wallIndex) > static_cast<std::size_t>(wall.nextWall))
                continue;
            if (options.respectVisibility && !world.automapWallVisibility.empty() &&
                (wallIndex >= world.automapWallVisibility.size() ||
                 world.automapWallVisibility[static_cast<std::size_t>(wallIndex)] == 0))
                continue;

            const BuildWall &next = world.walls[wall.point2];
            const BuildVector2 a = transform(wall.x, wall.y);
            const BuildVector2 b = transform(next.x, next.y);
            const std::uint8_t color = wall.nextSector >= 0 ? 4 : 7;
            drewAnything = AddClippedLine(static_cast<float>(a.x), static_cast<float>(a.y),
                                          static_cast<float>(b.x), static_cast<float>(b.y),
                                          options, color) || drewAnything;
        }
    }

    if (options.showSprites)
    {
        for (std::size_t spriteIndex = 0; spriteIndex < world.sprites.size(); ++spriteIndex)
        {
            if (options.respectVisibility && !world.automapSpriteVisibility.empty() &&
                (spriteIndex >= world.automapSpriteVisibility.size() ||
                 world.automapSpriteVisibility[spriteIndex] == 0))
                continue;
            const BuildSprite &sprite = world.sprites[spriteIndex];
            const BuildVector2 point = transform(sprite.position.x, sprite.position.y);
            constexpr float markerSize = 2.0f;
            drewAnything = AddClippedLine(static_cast<float>(point.x) - markerSize,
                                          static_cast<float>(point.y),
                                          static_cast<float>(point.x) + markerSize,
                                          static_cast<float>(point.y), options, sprite.palette) || drewAnything;
            drewAnything = AddClippedLine(static_cast<float>(point.x),
                                          static_cast<float>(point.y) - markerSize,
                                          static_cast<float>(point.x),
                                          static_cast<float>(point.y) + markerSize, options,
                                          sprite.palette) || drewAnything;
        }
    }

    if (options.showPlayerDirection)
    {
        const BuildVector2 center = transform(world.camera.position.x, world.camera.position.y);
        const double direction = static_cast<double>(world.camera.angle & 2047) *
            (2.0 * BuildViewUtilities::BuildViewPi / 2048.0);
        const double directionX = std::sin(direction);
        const double directionY = -std::cos(direction);
        const float length = std::max(8.0f, std::min(options.width, options.height) * 0.045f);
        const float cx = static_cast<float>(center.x);
        const float cy = static_cast<float>(center.y);
        drewAnything = AddClippedLine(cx, cy,
            cx + static_cast<float>(directionX) * length,
            cy + static_cast<float>(directionY) * length, options, 15) || drewAnything;
        drewAnything = AddClippedLine(cx, cy,
            cx - static_cast<float>(directionY) * length * 0.35f,
            cy + static_cast<float>(directionX) * length * 0.35f, options, 15) || drewAnything;
    }
    return drewAnything;
}

void BuildViewSystem::ClearOverlay() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    overlayCommands_.clear();
}

std::size_t BuildViewSystem::GetPendingOverlayCount() const noexcept
{
    return overlayCommands_.size();
}

bool BuildViewSystem::CaptureScreenshot(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world || !imports_->renderer || path.empty()) return false;
    std::vector<std::uint8_t> rgba;
    if (!imports_->renderer->ReadFrameRGBA(rgba)) return false;

    const BuildViewport &viewport = imports_->world->viewport;
    const std::uint64_t pixelCount = static_cast<std::uint64_t>(viewport.width) * viewport.height;
    if (viewport.width == 0 || viewport.height == 0 || pixelCount >
        (std::numeric_limits<std::uint32_t>::max() - 54u) / 4u ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        rgba.size() != pixelCount * 4u)
        return false;

    /**
     * @brief Handles file for this part of NeoBuild.
     * @param path File path used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The file value.
     */
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    const std::uint32_t imageSize = static_cast<std::uint32_t>(pixelCount * 4u);
    /**
     * @brief Handles put for this part of NeoBuild.
     * @return The put value.
     */
    file.put('B');
    /**
     * @brief Handles put for this part of NeoBuild.
     * @return The put value.
     */
    file.put('M');
    BuildViewUtilities::AppendU32(file, imageSize + 54u);
    BuildViewUtilities::AppendU16(file, 0);
    BuildViewUtilities::AppendU16(file, 0);
    BuildViewUtilities::AppendU32(file, 54u);
    BuildViewUtilities::AppendU32(file, 40u);
    BuildViewUtilities::AppendU32(file, viewport.width);
    BuildViewUtilities::AppendU32(file, viewport.height);
    BuildViewUtilities::AppendU16(file, 1u);
    BuildViewUtilities::AppendU16(file, 32u);
    BuildViewUtilities::AppendU32(file, 0u);
    BuildViewUtilities::AppendU32(file, imageSize);
    BuildViewUtilities::AppendU32(file, 2835u);
    BuildViewUtilities::AppendU32(file, 2835u);
    BuildViewUtilities::AppendU32(file, 0u);
    BuildViewUtilities::AppendU32(file, 0u);

    for (std::size_t pixel = 0; pixel < rgba.size(); pixel += 4u)
    {
        /**
         * @brief Handles put for this part of NeoBuild.
         * @return The put value.
         */
        file.put(static_cast<char>(rgba[pixel + 2u]));
        /**
         * @brief Handles put for this part of NeoBuild.
         * @return The put value.
         */
        file.put(static_cast<char>(rgba[pixel + 1u]));
        /**
         * @brief Handles put for this part of NeoBuild.
         * @return The put value.
         */
        file.put(static_cast<char>(rgba[pixel]));
        /**
         * @brief Handles put for this part of NeoBuild.
         * @return The put value.
         */
        file.put(static_cast<char>(rgba[pixel + 3u]));
    }
    return file.good();
}
