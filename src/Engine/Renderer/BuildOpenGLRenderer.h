/**
 * @file BuildOpenGLRenderer.h
 * @brief Defines the OpenGL renderer for BUILD walls, sectors, sprites, mirrors and editor views.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "BuildRenderer.h"

#include <cstdint>
#include <array>
#include <memory>
#include <unordered_map>
#include <vector>

struct BuildMirrorSurface;
class BuildGLCore;

// OpenGL 3.3 core backend. The host owns the window and GL context and
// must make that context current before calling BuildViewSystem::RenderFrame().
/**
 * @brief Draws BUILD world geometry, sprites, mirrors, voxel models, overlays and the editor's whole-map view.
 */

class BUILD_ENGINE_API BuildOpenGLRenderer final : public BuildRenderer, public BuildEditorRenderer
{
public:
    BuildOpenGLRenderer();
    ~BuildOpenGLRenderer() override;

    /**
     * @brief Connects the renderer to the engine services and prepares its OpenGL resources.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases OpenGL buffers, textures and other renderer resources.
     */

    void Shutdown() noexcept override;

    /**
     * @brief Updates the render target and viewport size.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Resize(const BuildViewport &viewport) override;
    /**
     * @brief Sets the camera and clears the render target before drawing the world.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */

    bool BeginFrame(const BuildWorld &world, const BuildCamera &camera) override;
    /**
     * @brief Draws the visible BUILD sectors, walls, planes and sprites.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool RenderWorld(const BuildWorld &world) override;
    /**
     * @brief Draws the complete map for the editor without gameplay portal visibility culling.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool RenderEditorWorld(const BuildWorld &world) override;
    /**
     * @brief Draws the 2D lines, text, tiles and images queued for the current frame.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool RenderOverlays(const BuildWorld &world,
                        const std::vector<BuildOverlayCommand> &commands) override;
    /**
     * @brief Finishes the current frame and restores the renderer state.
     * @return true when the operation succeeds; otherwise false.
     */

    bool EndFrame() override;
    /**
     * @brief Reads the current render target into an RGBA pixel buffer.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ReadFrameRGBA(std::vector<std::uint8_t> &pixels) override;

    /**
     * @brief Drops cached tile textures so they can be rebuilt from the current ART data.
     */

    void InvalidateTextures() noexcept;

private:
    struct MirrorTexture
    {
        unsigned int handle = 0;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    struct MirrorDraw
    {
        std::uint64_t id = 0;
        std::uint64_t textureKey = 0;
        std::int32_t wall = -1;
        std::int32_t sector = -1;
        std::array<BuildVector3, 4> positions{};
        std::array<BuildOverlayVertex, 4> projected{};
        float reflectivity = 1.0f;
    };

    bool BindTile(std::size_t tileIndex, std::uint8_t paletteIndex, std::int8_t shade = 0);
    bool ConfigureCamera(const BuildCamera &camera, bool reflected);
    bool RenderScene(const BuildWorld &world, const BuildCamera &camera,
                     bool reflected, std::int32_t mirrorWall,
                     bool allSectorsVisible = false);
    bool EnsureMirrorTexture(std::uint64_t mirrorId, std::uint32_t width,
                             std::uint32_t height);
    bool BuildMirrorPositions(const BuildWorld &world, const BuildMirrorSurface &surface,
                              std::int32_t &ownerSector,
                              std::array<BuildVector3, 4> &positions) const;
    bool ProjectMirrorPositions(const std::array<BuildVector3, 4> &positions,
                                std::array<BuildOverlayVertex, 4> &projected) const;
    bool ConfigureMirrorClipPlane(const BuildWorld &world, std::int32_t wallIndex,
                                  const BuildCamera &sourceCamera);
    void DrawMirrorSurfaces(const std::vector<MirrorDraw> &mirrors);
    void DrawVoxelSprite(const BuildWorld &world, const BuildSprite &sprite);
    void DrawParallaxSky(const BuildWorld &world);
    void DrawSectorSurface(std::size_t sectorIndex, bool ceiling);
    void DrawSectorWalls(std::size_t sectorIndex);
    void DrawMaskedWalls(const BuildWorld &world);
    void DrawWallSpan(const BuildWall &textureWall, std::size_t tileIndex,
                      std::uint8_t paletteIndex, std::int8_t shade, bool maskedPass,
                      double alpha, double x1, double y1, double x2, double y2,
                      double top1, double top2, double bottom1, double bottom2,
                      double referenceTop1, double referenceTop2,
                      double referenceBottom1, double referenceBottom2);
    void DrawSpriteShadows(const BuildWorld &world);
    void DrawSprites(const BuildWorld &world);
    void SetScissor(std::int32_t x, std::int32_t y,
                    std::int32_t width, std::int32_t height);

    std::unique_ptr<BuildGLCore> gl_;
    std::unordered_map<std::uint64_t, unsigned int> textures_;
    std::unordered_map<std::uint64_t, MirrorTexture> mirrorTextures_;
    BuildViewport viewport_;
    std::int32_t viewportOffsetX_ = 0;
    std::int32_t viewportOffsetY_ = 0;
    std::uint64_t resourceRevision_ = 0;
    BuildCamera activeCamera_{};
    std::int32_t activeMirrorWall_ = -1;
    bool reflectedView_ = false;
    bool frameActive_ = false;
};
