/**
 * @file BuildRenderer.h
 * @brief Defines the drawing operations provided by a renderer backend.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <vector>

class BuildWorld;

/**
 * @brief Defines the drawing operations provided by a renderer backend.
 */
class BUILD_ENGINE_API BuildRenderer : public BuildModule
{
public:
    /**
     * @brief Handles resize for this object.
     * @param viewport The viewport value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Resize(const BuildViewport &viewport) = 0;
    /**
     * @brief Starts frame.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool BeginFrame(const BuildWorld &world, const BuildCamera &camera) = 0;
    /**
     * @brief Handles render world for this object.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool RenderWorld(const BuildWorld &world) = 0;
    /**
     * @brief Handles render overlays for this object.
     * @param world Map and world data used by this operation.
     * @param commands The commands value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool RenderOverlays(const BuildWorld &world,
                                const std::vector<BuildOverlayCommand> &commands)
    {
        (void)world;
        (void)commands;
        return true;
    }
    /**
     * @brief Finishes frame.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool EndFrame() = 0;
    /**
     * @brief Handles read frame rgba for this object.
     * @param pixels The pixels value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool ReadFrameRGBA(std::vector<std::uint8_t> &pixels)
    {
        (void)pixels;
        return false;
    }
};

// Optional renderer capability for editor views that must draw the complete map.
// Gameplay renderers keep their normal portal-visibility behavior.
/**
 * @brief Provides the build editor renderer operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildEditorRenderer
{
public:
    /**
     * @brief Releases the resources owned by this object.
     */
    virtual ~BuildEditorRenderer() = default;
    /**
     * @brief Handles render editor world for this object.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool RenderEditorWorld(const BuildWorld &world) = 0;
};
