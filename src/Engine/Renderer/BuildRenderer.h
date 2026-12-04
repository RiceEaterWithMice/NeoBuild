/**
 * @file BuildRenderer.h
 * @brief Defines the frame and world drawing interface implemented by renderer backends.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <vector>

class BuildWorld;

/**
 * @brief Defines the frame lifecycle, world drawing and overlay calls required from a renderer backend.
 */

class BUILD_ENGINE_API BuildRenderer : public BuildModule
{
public:
    /**
     * @brief Updates the renderer for the new viewport dimensions.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool Resize(const BuildViewport &viewport) = 0;
    /**
     * @brief Begins a frame with the supplied world and camera state.
     * @param world Map and world data used by this operation.
     * @param camera Camera state to read or update.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool BeginFrame(const BuildWorld &world, const BuildCamera &camera) = 0;
    /**
     * @brief Draws the world using the current camera and visibility data.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool RenderWorld(const BuildWorld &world) = 0;
    /**
     * @brief Draws the overlay commands queued by the game module.
     * @param world Map and world data used by this operation.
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
     * @brief Finishes the frame and presents or releases its render target.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool EndFrame() = 0;
    /**
     * @brief Copies the current frame into an RGBA pixel buffer.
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
 * @brief Adds the whole-map editor drawing call to a renderer backend.
 */

class BUILD_ENGINE_API BuildEditorRenderer
{
public:
    virtual ~BuildEditorRenderer() = default;
    /**
     * @brief Draws the complete map for the editor, including sectors outside gameplay visibility.
     * @param world Map and world data used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool RenderEditorWorld(const BuildWorld &world) = 0;
};
