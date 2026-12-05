#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <vector>

class BuildWorld;

class BUILD_ENGINE_API BuildRenderer : public BuildModule
{
public:
    virtual bool Resize(const BuildViewport &viewport) = 0;
    virtual bool BeginFrame(const BuildWorld &world, const BuildCamera &camera) = 0;
    virtual bool RenderWorld(const BuildWorld &world) = 0;
    virtual bool RenderOverlays(const BuildWorld &world,
                                const std::vector<BuildOverlayCommand> &commands)
    {
        (void)world;
        (void)commands;
        return true;
    }
    virtual bool EndFrame() = 0;
    virtual bool ReadFrameRGBA(std::vector<std::uint8_t> &pixels)
    {
        (void)pixels;
        return false;
    }
};

// Optional renderer capability for editor views that must draw the complete map.
// Gameplay renderers keep their normal portal-visibility behavior.
class BUILD_ENGINE_API BuildEditorRenderer
{
public:
    virtual ~BuildEditorRenderer() = default;
    virtual bool RenderEditorWorld(const BuildWorld &world, bool simulateWorld) = 0;
};
