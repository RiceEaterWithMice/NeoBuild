#pragma once

#include "../Engine/Core/BuildTypes.h"
#include "../Engine/Core/BuildWorld.h"

#include <imgui.h>

namespace EditorGizmos
{
    enum class Operation
    {
        Translate,
        Rotate,
        Scale
    };

    void BeginFrame();
    bool DrawView(BuildCamera &camera, ImVec2 origin, ImVec2 size);
    bool DrawSprite(const BuildWorld &world, const BuildCamera &camera,
                    BuildSprite &sprite, ImVec2 origin, ImVec2 size,
                    Operation operation);
    bool IsViewUsing() noexcept;
    bool IsViewOver() noexcept;
    bool IsSpriteUsing() noexcept;
    bool IsSpriteOver() noexcept;
}
