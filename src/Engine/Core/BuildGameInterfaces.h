#pragma once

#include "BuildExport.h"
#include "BuildTypes.h"

#include <cstdint>
#include <string_view>

// A deliberately restricted view interface for game modules. The host's
// BuildViewSystem implements this object but keeps RenderFrame(), renderer
// access and graphics-context operations on the runtime side of the boundary.
class BUILD_ENGINE_API BuildGameView
{
public:
    virtual ~BuildGameView() = default;

    virtual void SetCamera(const BuildCamera &camera) = 0;
    virtual const BuildCamera &GetCamera() const noexcept = 0;
    // One-shot: the next RenderFrame draws from this camera while the simulation camera
    // (GetCamera) is left untouched. Used to render interpolated positions between fixed steps.
    // Not pure so game modules built against older headers keep their vtable layout.
    virtual void SetRenderCamera(const BuildCamera &camera) { (void)camera; }

    virtual bool DrawLine(float x1, float y1, float x2, float y2,
                          std::uint8_t paletteColor, float lineWidth = 1.0f) = 0;
    virtual bool DrawText(float x, float y, std::string_view text,
                          std::uint8_t paletteColor, bool smallFont = false) = 0;
    virtual bool DrawRotatedTile(std::uint32_t tile, std::uint8_t palette,
                                 std::int8_t shade, float centerX, float centerY,
                                 float width, float height, float angleRadians,
                                 bool flipX = false, bool flipY = false,
                                 bool translucent = false) = 0;
    virtual bool DrawAutomap(const BuildAutomapOptions &options) = 0;

    // Game modules can ask the host for relative mouse input during first-person play.
    // The default keeps older game modules working with hosts that do not support it.
    virtual void SetMouseCapture(bool captured) { (void)captured; }

    // Draws a palette-indexed image without requiring a reserved ART tile.
    // Added as a default method so older game modules remain source-compatible.
    virtual bool DrawIndexedImage(const std::uint8_t *pixels, std::size_t pixelCount,
                                  std::uint32_t width, std::uint32_t height,
                                  const std::uint8_t *rgbPalette,
                                  float centerX, float centerY,
                                  float drawWidth, float drawHeight)
    {
        (void)pixels;
        (void)pixelCount;
        (void)width;
        (void)height;
        (void)rgbPalette;
        (void)centerX;
        (void)centerY;
        (void)drawWidth;
        (void)drawHeight;
        return false;
    }

    // Draws a blended solid color over a screen-space rectangle.
    virtual bool DrawColorOverlay(float x, float y, float width, float height,
                                  std::uint8_t red, std::uint8_t green,
                                  std::uint8_t blue, float alpha)
    {
        (void)x;
        (void)y;
        (void)width;
        (void)height;
        (void)red;
        (void)green;
        (void)blue;
        (void)alpha;
        return false;
    }
};
