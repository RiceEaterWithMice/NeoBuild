#pragma once

#if defined(_WIN32)
    #if defined(BUILD_ENGINE_IMGUI_EXPORTS)
        #define IMGUI_API __declspec(dllexport)
    #elif defined(BUILD_ENGINE_IMGUI_IMPORTS)
        #define IMGUI_API __declspec(dllimport)
    #endif
#else
    #define IMGUI_API __attribute__((visibility("default")))
#endif

#define IMGUI_IMPL_API
