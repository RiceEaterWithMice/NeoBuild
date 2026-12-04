/**
 * @file BuildViewSystem.h
 * @brief Manages the camera, viewport and drawing requests passed to the renderer.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildGameInterfaces.h"
#include "../Core/BuildTypes.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

/**
 * @brief Manages the camera, viewport and drawing requests passed to the renderer.
 */
class BUILD_ENGINE_API BuildViewSystem : public BuildModule, public BuildGameView
{
public:
    /**
     * @brief Sets the viewport to the value supplied by the caller.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetViewport(std::uint32_t width, std::uint32_t height);
    /**
     * @brief Sets the viewport to the value supplied by the caller.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetViewport(std::uint32_t x, std::uint32_t y,
                     std::uint32_t width, std::uint32_t height);
    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     */
    void SetCamera(const BuildCamera &camera) override;
    /**
     * @brief Returns the current camera state.
     * @return Reference to the current camera.
     */
    const BuildCamera &GetCamera() const noexcept override;
    /**
     * @brief Sets the render camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     */
    void SetRenderCamera(const BuildCamera &camera) override;
    /**
     * @brief Handles render frame for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderFrame();
    /**
     * @brief Handles render editor frame for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderEditorFrame();

    /**
     * @brief Draws line using the supplied position and size.
     * @param x1 The x1 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param x2 The x2 value used by this operation.
     * @param y2 The y2 value used by this operation.
     * @param paletteColor The palette color value used by this operation.
     * @param lineWidth The line width value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DrawLine(float x1, float y1, float x2, float y2, std::uint8_t paletteColor,
                  float lineWidth = 1.0f) override;
    /**
     * @brief Draws text using the supplied position and size.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param text The text value used by this operation.
     * @param paletteColor The palette color value used by this operation.
     * @param smallFont The small font value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DrawText(float x, float y, std::string_view text, std::uint8_t paletteColor,
                  bool smallFont = false) override;
    /**
     * @brief Draws rotated tile using the supplied position and size.
     * @param tile The tile value used by this operation.
     * @param palette The palette value used by this operation.
     * @param shade The shade value used by this operation.
     * @param centerX The center x value used by this operation.
     * @param centerY The center y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param angleRadians The angle radians value used by this operation.
     * @param flipX The flip x value used by this operation.
     * @param flipY The flip y value used by this operation.
     * @param translucent The translucent value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DrawRotatedTile(std::uint32_t tile, std::uint8_t palette, std::int8_t shade,
                         float centerX, float centerY, float width, float height,
                         float angleRadians, bool flipX = false, bool flipY = false,
                         bool translucent = false) override;
    /**
     * @brief Draws automap using the supplied position and size.
     * @param options Settings that control this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DrawAutomap(const BuildAutomapOptions &options) override;
    /**
     * @brief Sets the mouse capture to the value supplied by the caller.
     * @param captured The captured value used by this operation.
     */
    void SetMouseCapture(bool captured) override;
    /**
     * @brief Draws indexed image using the supplied position and size.
     * @param pixels The pixels value used by this operation.
     * @param pixelCount The pixel count value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param rgbPalette The rgb palette value used by this operation.
     * @param centerX The center x value used by this operation.
     * @param centerY The center y value used by this operation.
     * @param drawWidth The draw width value used by this operation.
     * @param drawHeight The draw height value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DrawIndexedImage(const std::uint8_t *pixels, std::size_t pixelCount,
                          std::uint32_t width, std::uint32_t height,
                          const std::uint8_t *rgbPalette,
                          float centerX, float centerY,
                          float drawWidth, float drawHeight) override;
    /**
     * @brief Clears overlay and removes its previous state.
     */
    void ClearOverlay() noexcept;
    /**
     * @brief Returns the current pending overlay count.
     * @return The pending overlay count value.
     */
    std::size_t GetPendingOverlayCount() const noexcept;
    /**
     * @brief Handles capture screenshot for this object.
     * @param path File path used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CaptureScreenshot(const std::filesystem::path &path);

private:
    /**
     * @brief Handles render frame internal for this object.
     * @param editorView The editor view value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderFrameInternal(bool editorView);
    /**
     * @brief Handles add clipped line for this object.
     * @param x1 The x1 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param x2 The x2 value used by this operation.
     * @param y2 The y2 value used by this operation.
     * @param clip The clip value used by this operation.
     * @param color The color value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool AddClippedLine(float x1, float y1, float x2, float y2,
                        const BuildAutomapOptions &clip, std::uint8_t color);

    BuildCamera camera_;
    BuildCamera renderCamera_;
    bool hasRenderCamera_ = false;
    std::vector<BuildOverlayCommand> overlayCommands_;
};
