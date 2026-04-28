#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <vector>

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
