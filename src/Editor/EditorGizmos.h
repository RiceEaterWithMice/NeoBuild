#pragma once

#include "../Engine/Core/BuildTypes.h"
#include "../Engine/Core/BuildWorld.h"

#include <imgui.h>

class EditorGizmos final
{
public:
    enum class Operation
    {
        Translate,
        Rotate,
        Scale
    };

    static void BeginFrame();
    static bool DrawView(BuildCamera &camera, ImVec2 origin, ImVec2 size);
    static bool DrawSprite(const BuildWorld &world, const BuildCamera &camera,
                           BuildSprite &sprite, ImVec2 origin, ImVec2 size,
                           Operation operation);
    static bool IsViewUsing() noexcept;
    static bool IsViewOver() noexcept;
    static bool IsSpriteUsing() noexcept;
    static bool IsSpriteOver() noexcept;
};
