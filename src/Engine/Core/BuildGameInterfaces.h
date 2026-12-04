/**
 * @file BuildGameInterfaces.h
 * @brief Defines the camera and drawing controls available to game modules.
 */
#pragma once

#include "BuildExport.h"
#include "BuildTypes.h"

#include <cstdint>
#include <string_view>

// A deliberately restricted view interface for game modules. The host's
// BuildViewSystem implements this object but keeps RenderFrame(), renderer
// access and graphics-context operations on the runtime side of the boundary.
/**
 * @brief Provides the build game view operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildGameView
{
public:
    /**
     * @brief Releases the resources owned by this object.
     */
    virtual ~BuildGameView() = default;

    /**
     * @brief Sets the camera used for the next game view.
     * @param camera Camera state to read or update.
     */
    virtual void SetCamera(const BuildCamera &camera) = 0;
    /**
     * @brief Returns the current camera state.
     * @return Reference to the current camera.
     */
    virtual const BuildCamera &GetCamera() const noexcept = 0;
    // One-shot: the next RenderFrame draws from this camera while the simulation camera
    // (GetCamera) is left untouched. Used to render interpolated positions between fixed steps.
    // Not pure so game modules built against older headers keep their vtable layout.
    /**
     * @brief Sets a one-frame camera for an interpolated render.
     * @param camera Camera state to read or update.
     */
    virtual void SetRenderCamera(const BuildCamera &camera) { (void)camera; }

    /**
     * @brief Draws a line between the supplied screen positions.
     * @param x1 Horizontal start position.
     * @param y1 Vertical start position.
     * @param x2 Horizontal end position.
     * @param y2 Vertical end position.
     * @param paletteColor Palette color used for the line.
     * @param lineWidth Width of the line in pixels.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool DrawLine(float x1, float y1, float x2, float y2,
                          std::uint8_t paletteColor, float lineWidth = 1.0f) = 0;
    /**
     * @brief Draws the supplied text at the requested screen position.
     * @param x Horizontal position in screen or map coordinates.
     * @param y Vertical position in screen or map coordinates.
     * @param text Text to draw or process.
     * @param paletteColor Palette color used for the line.
     * @param smallFont The small font value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool DrawText(float x, float y, std::string_view text,
                          std::uint8_t paletteColor, bool smallFont = false) = 0;
    /**
     * @brief Draws an ART tile with the requested size, angle and flip settings.
     * @param tile ART tile index to draw.
     * @param palette The palette value used by this operation.
     * @param shade Shade level used for the tile.
     * @param centerX Horizontal center of the drawn tile.
     * @param centerY Vertical center of the drawn tile.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param angleRadians Rotation angle in radians.
     * @param flipX Whether the tile should be flipped horizontally.
     * @param flipY Whether the tile should be flipped vertically.
     * @param translucent Whether to draw the tile with transparency.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool DrawRotatedTile(std::uint32_t tile, std::uint8_t palette,
                                 std::int8_t shade, float centerX, float centerY,
                                 float width, float height, float angleRadians,
                                 bool flipX = false, bool flipY = false,
                                 bool translucent = false) = 0;
    /**
     * @brief Draws the map using the supplied automap settings.
     * @param options Settings that control this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool DrawAutomap(const BuildAutomapOptions &options) = 0;

    // Game modules can ask the host for relative mouse input during first-person play.
    // The default keeps older game modules working with hosts that do not support it.
    /**
     * @brief Sets whether the game should capture the mouse.
     * @param captured Set to true to capture mouse input for the game.
     */
    virtual void SetMouseCapture(bool captured) { (void)captured; }

    // Draws a palette-indexed image without requiring a reserved ART tile.
    // Added as a default method so older game modules remain source-compatible.
    /**
     * @brief Draws indexed image using the supplied position and size.
     * @param pixels The pixels value used by this operation.
     * @param pixelCount Number of pixels in the image.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param rgbPalette RGB colors used to draw the indexed image.
     * @param centerX Horizontal center of the drawn tile.
     * @param centerY Vertical center of the drawn tile.
     * @param drawWidth Width of the image in screen coordinates.
     * @param drawHeight Height of the image in screen coordinates.
     * @return true when the operation succeeds; otherwise false.
     */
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
};
