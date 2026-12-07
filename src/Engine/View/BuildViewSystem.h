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

class BUILD_ENGINE_API BuildViewSystem : public BuildModule, public BuildGameView
{
public:
    bool SetViewport(std::uint32_t width, std::uint32_t height);
    bool SetViewport(std::uint32_t x, std::uint32_t y,
                     std::uint32_t width, std::uint32_t height);
    void SetCamera(const BuildCamera &camera) override;
    const BuildCamera &GetCamera() const noexcept override;
    void SetRenderCamera(const BuildCamera &camera) override;
    bool RenderFrame();
    bool RenderEditorFrame(bool simulateWorld = true);

    bool DrawLine(float x1, float y1, float x2, float y2, std::uint8_t paletteColor,
                  float lineWidth = 1.0f) override;
    bool DrawText(float x, float y, std::string_view text, std::uint8_t paletteColor,
                  bool smallFont = false) override;
    bool DrawRotatedTile(std::uint32_t tile, std::uint8_t palette, std::int8_t shade,
                         float centerX, float centerY, float width, float height,
                         float angleRadians, bool flipX = false, bool flipY = false,
                         bool translucent = false) override;
    bool DrawAutomap(const BuildAutomapOptions &options) override;
    void SetMouseCapture(bool captured) override;
    bool DrawIndexedImage(const std::uint8_t *pixels, std::size_t pixelCount,
                          std::uint32_t width, std::uint32_t height,
                          const std::uint8_t *rgbPalette,
                          float centerX, float centerY,
                          float drawWidth, float drawHeight) override;
    bool DrawColorOverlay(float x, float y, float width, float height,
                          std::uint8_t red, std::uint8_t green,
                          std::uint8_t blue, float alpha) override;
    void ClearOverlay() noexcept;
    std::size_t GetPendingOverlayCount() const noexcept;
    bool CaptureScreenshot(const std::filesystem::path &path);

private:
    bool RenderFrameInternal(bool editorView, bool simulateWorld);
    bool AddClippedLine(float x1, float y1, float x2, float y2,
                        const BuildAutomapOptions &clip, std::uint8_t color);

    BuildCamera camera_;
    BuildCamera renderCamera_;
    bool hasRenderCamera_ = false;
    std::vector<BuildOverlayCommand> overlayCommands_;
};
