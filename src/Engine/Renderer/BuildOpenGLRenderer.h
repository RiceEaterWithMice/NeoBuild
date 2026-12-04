/**
 * @file BuildOpenGLRenderer.h
 * @brief Draws the engine world and overlays with the OpenGL renderer.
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
 * @brief Draws the engine world and overlays with the OpenGL renderer.
 */
class BUILD_ENGINE_API BuildOpenGLRenderer final : public BuildRenderer, public BuildEditorRenderer
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildOpenGLRenderer();
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildOpenGLRenderer() override;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports The imports value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Handles resize for this object.
     * @param viewport The viewport value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Resize(const BuildViewport &viewport) override;
    /**
     * @brief Starts frame.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BeginFrame(const BuildWorld &world, const BuildCamera &camera) override;
    /**
     * @brief Handles render world for this object.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderWorld(const BuildWorld &world) override;
    /**
     * @brief Handles render editor world for this object.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderEditorWorld(const BuildWorld &world) override;
    /**
     * @brief Handles render overlays for this object.
     * @param world Map and world data used by this operation.
     * @param commands The commands value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderOverlays(const BuildWorld &world,
                        const std::vector<BuildOverlayCommand> &commands) override;
    /**
     * @brief Finishes frame.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EndFrame() override;
    /**
     * @brief Handles read frame rgba for this object.
     * @param pixels The pixels value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ReadFrameRGBA(std::vector<std::uint8_t> &pixels) override;

    /**
     * @brief Handles invalidate textures for this object.
     */
    void InvalidateTextures() noexcept;

private:
    /**
     * @brief Stores the mirror texture data used by this part of NeoBuild.
     */
    struct MirrorTexture
    {
        unsigned int handle = 0;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    /**
     * @brief Stores the mirror draw data used by this part of NeoBuild.
     */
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

    /**
     * @brief Handles bind tile for this object.
     * @param tileIndex The tile index value used by this operation.
     * @param paletteIndex The palette index value used by this operation.
     * @param shade The shade value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BindTile(std::size_t tileIndex, std::uint8_t paletteIndex, std::int8_t shade = 0);
    /**
     * @brief Handles configure camera for this object.
     * @param camera Camera state to read or update.
     * @param reflected The reflected value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConfigureCamera(const BuildCamera &camera, bool reflected);
    /**
     * @brief Handles render scene for this object.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @param reflected The reflected value used by this operation.
     * @param mirrorWall The mirror wall value used by this operation.
     * @param allSectorsVisible The all sectors visible value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderScene(const BuildWorld &world, const BuildCamera &camera,
                     bool reflected, std::int32_t mirrorWall,
                     bool allSectorsVisible = false);
    /**
     * @brief Handles ensure mirror texture for this object.
     * @param mirrorId The mirror id value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EnsureMirrorTexture(std::uint64_t mirrorId, std::uint32_t width,
                             std::uint32_t height);
    /**
     * @brief Handles build mirror positions for this object.
     * @param world Map and world data used by this operation.
     * @param surface The surface value used by this operation.
     * @param ownerSector The owner sector value used by this operation.
     * @param positions The positions value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BuildMirrorPositions(const BuildWorld &world, const BuildMirrorSurface &surface,
                              std::int32_t &ownerSector,
                              std::array<BuildVector3, 4> &positions) const;
    /**
     * @brief Handles project mirror positions for this object.
     * @param positions The positions value used by this operation.
     * @param projected The projected value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ProjectMirrorPositions(const std::array<BuildVector3, 4> &positions,
                                std::array<BuildOverlayVertex, 4> &projected) const;
    /**
     * @brief Handles configure mirror clip plane for this object.
     * @param world Map and world data used by this operation.
     * @param wallIndex The wall index value used by this operation.
     * @param sourceCamera The source camera value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConfigureMirrorClipPlane(const BuildWorld &world, std::int32_t wallIndex,
                                  const BuildCamera &sourceCamera);
    /**
     * @brief Draws mirror surfaces using the supplied position and size.
     * @param mirrors The mirrors value used by this operation.
     */
    void DrawMirrorSurfaces(const std::vector<MirrorDraw> &mirrors);
    /**
     * @brief Draws voxel sprite using the supplied position and size.
     * @param world Map and world data used by this operation.
     * @param sprite Sprite being moved or checked.
     */
    void DrawVoxelSprite(const BuildWorld &world, const BuildSprite &sprite);
    /**
     * @brief Draws parallax sky using the supplied position and size.
     * @param world Map and world data used by this operation.
     */
    void DrawParallaxSky(const BuildWorld &world);
    /**
     * @brief Draws sector surface using the supplied position and size.
     * @param sectorIndex The sector index value used by this operation.
     * @param ceiling The ceiling value used by this operation.
     */
    void DrawSectorSurface(std::size_t sectorIndex, bool ceiling);
    /**
     * @brief Draws sector walls using the supplied position and size.
     * @param sectorIndex The sector index value used by this operation.
     */
    void DrawSectorWalls(std::size_t sectorIndex);
    /**
     * @brief Draws masked walls using the supplied position and size.
     * @param world Map and world data used by this operation.
     */
    void DrawMaskedWalls(const BuildWorld &world);
    /**
     * @brief Draws wall span using the supplied position and size.
     * @param textureWall The texture wall value used by this operation.
     * @param tileIndex The tile index value used by this operation.
     * @param paletteIndex The palette index value used by this operation.
     * @param shade The shade value used by this operation.
     * @param maskedPass The masked pass value used by this operation.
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
     */
    void DrawWallSpan(const BuildWall &textureWall, std::size_t tileIndex,
                      std::uint8_t paletteIndex, std::int8_t shade, bool maskedPass,
                      double alpha, double x1, double y1, double x2, double y2,
                      double top1, double top2, double bottom1, double bottom2,
                      double referenceTop1, double referenceTop2,
                      double referenceBottom1, double referenceBottom2);
    /**
     * @brief Draws sprite shadows using the supplied position and size.
     * @param world Map and world data used by this operation.
     */
    void DrawSpriteShadows(const BuildWorld &world);
    /**
     * @brief Draws sprites using the supplied position and size.
     * @param world Map and world data used by this operation.
     */
    void DrawSprites(const BuildWorld &world);
    /**
     * @brief Sets the scissor to the value supplied by the caller.
     * @param x Horizontal position in map or screen coordinates.
     * @param y Vertical position in map or screen coordinates.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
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
