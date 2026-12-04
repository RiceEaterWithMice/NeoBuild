/**
 * @file BuildExport.h
 * @brief Defines the platform-specific import and export settings for BuildEngine symbols.
 */
#pragma once

#if defined(_WIN32)
    #if defined(BUILD_ENGINE_RUNTIME_BUILD)
        #define BUILD_ENGINE_API __declspec(dllexport)
    #else
        #define BUILD_ENGINE_API __declspec(dllimport)
    #endif
#else
    #define BUILD_ENGINE_API __attribute__((visibility("default")))
#endif
