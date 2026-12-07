set(RUNTIME_SOURCES
    Core/BuildModule.cpp
    Core/BuildWorld.cpp
    Core/BuildMirrorSystem.cpp
    Core/BuildEngine.cpp
    Platform/BuildPlatform.cpp
    Resources/BuildFileSystem.cpp
    Resources/BuildLzwCompression.cpp
    Resources/BuildAnmAnimation.cpp
    Systems/BuildAnmPlayer.cpp
    Resources/BuildVoxelLoader.cpp
    Assets/BuildAssetManager.cpp
    Assets/BuildArtManager.cpp
    Assets/BuildMapManager.cpp
    Assets/BuildPaletteManager.cpp
    Geometry/BuildGeometry.cpp
    Geometry/BuildPortalVisibility.cpp
    Geometry/BuildSpriteSystem.cpp
    View/BuildViewSystem.cpp
    Systems/BuildCache.cpp
    Systems/BuildTimer.cpp
    Systems/BuildInputSystem.cpp
    Systems/BuildConsole.cpp
    Systems/BuildDebugOverlay.cpp
    Systems/BuildDemoSystem.cpp
    Systems/BuildReliableUdpNetwork.cpp
    Systems/BuildVoxelSystem.cpp
    Audio/BuildSound.cpp
    Audio/BuildAudioBackend.cpp
    Audio/BuildOpenALAudioBackend.cpp
    Audio/BuildAudio.cpp
    Audio/BuildFluidSynth.cpp
    Audio/BuildMusic.cpp
    Runtime/BuildGameModule.cpp
    Runtime/BuildGameSession.cpp
    Runtime/BuildGameManifest.cpp
    Runtime/BuildApplication.cpp)
file(GLOB_RECURSE RUNTIME_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(BuildEngineRuntime SHARED ${RUNTIME_SOURCES} ${RUNTIME_HEADERS})
build_engine_enable_warnings(BuildEngineRuntime)

# OpenAL Soft headers are vendored. The backend loads the matching runtime
# library at startup so headless and cross-compiled builds need no import SDK.
set(BUILD_ENGINE_OPENAL_SOFT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/openal-soft")
target_include_directories(BuildEngineRuntime PRIVATE
    "${BUILD_ENGINE_OPENAL_SOFT_ROOT}/include")

if(WIN32)
    set(BUILD_ENGINE_WINDOWS_ARM_TARGET OFF)
    if(CMAKE_GENERATOR_PLATFORM MATCHES "ARM" OR
       CMAKE_VS_PLATFORM_NAME MATCHES "ARM" OR
       CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM|ARM64|aarch64)$" OR
       CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "[Aa][Rr][Mm]" OR
       "$ENV{VSCMD_ARG_TGT_ARCH}" MATCHES "^[Aa][Rr][Mm]")
        set(BUILD_ENGINE_WINDOWS_ARM_TARGET ON)
    endif()

    if(NOT BUILD_ENGINE_WINDOWS_ARM_TARGET)
        if(CMAKE_SIZEOF_VOID_P EQUAL 4)
            set(BUILD_ENGINE_OPENAL_SOFT_PLATFORM "Win32")
        else()
            set(BUILD_ENGINE_OPENAL_SOFT_PLATFORM "Win64")
        endif()
        set(BUILD_ENGINE_OPENAL_SOFT_DLL
            "${BUILD_ENGINE_OPENAL_SOFT_ROOT}/bin/${BUILD_ENGINE_OPENAL_SOFT_PLATFORM}/soft_oal.dll")
        if(NOT EXISTS "${BUILD_ENGINE_OPENAL_SOFT_DLL}")
            message(FATAL_ERROR "The bundled OpenAL Soft runtime was not found: ${BUILD_ENGINE_OPENAL_SOFT_DLL}")
        endif()
        add_custom_command(TARGET BuildEngineRuntime POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${BUILD_ENGINE_OPENAL_SOFT_DLL}"
                "$<TARGET_FILE_DIR:BuildEngineRuntime>"
            VERBATIM)
        install(FILES "${BUILD_ENGINE_OPENAL_SOFT_DLL}" DESTINATION .)
    else()
        message(STATUS "Windows ARM builds load soft_oal.dll at runtime; supply a matching ARM64/ARM32 OpenAL Soft build")
    endif()
endif()
build_engine_enable_precompiled_headers(BuildEngineRuntime "${CMAKE_CURRENT_SOURCE_DIR}/BuildEnginePCH.h")
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Engine" FILES ${RUNTIME_SOURCES} ${RUNTIME_HEADERS})

add_library(BuildGameSDK INTERFACE)
target_include_directories(BuildGameSDK INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}> $<INSTALL_INTERFACE:include/BuildEngine>)
set_target_properties(BuildGameSDK PROPERTIES EXPORT_NAME BuildGameSDK)
target_link_libraries(BuildGameSDK INTERFACE BuildEngineRuntime)

target_include_directories(BuildEngineRuntime PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}> $<INSTALL_INTERFACE:include/BuildEngine>)
target_compile_definitions(BuildEngineRuntime PRIVATE BUILD_ENGINE_RUNTIME_BUILD=1)

# FluidSynth is the only MIDI backend. Windows x86/x64 use the vendored
# shared library; POSIX builds use the platform package. Windows ARM targets
# use the same public C API through the ABI-3 runtime DLL because the vendor
# package does not include ARM import libraries.
set(BUILD_ENGINE_FLUIDSYNTH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/fluidsynth")
set(BUILD_ENGINE_FLUIDSYNTH_INCLUDE "${BUILD_ENGINE_FLUIDSYNTH_ROOT}/include")
target_include_directories(BuildEngineRuntime PRIVATE "${BUILD_ENGINE_FLUIDSYNTH_INCLUDE}")
option(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC "Load FluidSynth 3 at runtime instead of linking it" OFF)
if(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    target_compile_definitions(BuildEngineRuntime PUBLIC BUILD_ENGINE_FLUIDSYNTH_DYNAMIC=1)
elseif(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(BUILD_ENGINE_FLUIDESYNTH_PLATFORM "${BUILD_ENGINE_FLUIDSYNTH_ROOT}/x64")
    else()
        set(BUILD_ENGINE_FLUIDESYNTH_PLATFORM "${BUILD_ENGINE_FLUIDSYNTH_ROOT}/Win32")
    endif()
    find_package(FluidSynth CONFIG REQUIRED
        PATHS "${BUILD_ENGINE_FLUIDESYNTH_PLATFORM}/lib/cmake/fluidsynth"
        NO_DEFAULT_PATH)
    if(NOT TARGET FluidSynth::libfluidsynth)
        message(FATAL_ERROR "The bundled FluidSynth shared-library target was not found")
    endif()
    # The vendored package was generated with per-architecture include paths,
    # but this repository stores the public headers in one shared directory.
    set_property(TARGET FluidSynth::libfluidsynth PROPERTY
        INTERFACE_INCLUDE_DIRECTORIES "${BUILD_ENGINE_FLUIDESYNTH_INCLUDE}")
    set_property(TARGET FluidSynth::libfluidsynth PROPERTY MAP_IMPORTED_CONFIG_DEBUG RELEASE)
    set_property(TARGET FluidSynth::libfluidsynth PROPERTY MAP_IMPORTED_CONFIG_RELWITHDEBINFO RELEASE)
    set_property(TARGET FluidSynth::libfluidsynth PROPERTY MAP_IMPORTED_CONFIG_MINSIZEREL RELEASE)
    target_link_libraries(BuildEngineRuntime PRIVATE FluidSynth::libfluidsynth)
    file(GLOB BUILD_ENGINE_FLUIDESYNTH_DLLS "${BUILD_ENGINE_FLUIDESYNTH_PLATFORM}/bin/*.dll")
    if(NOT BUILD_ENGINE_FLUIDESYNTH_DLLS)
        message(FATAL_ERROR "The bundled FluidSynth runtime DLLs were not found")
    endif()
    add_custom_command(TARGET BuildEngineRuntime POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            ${BUILD_ENGINE_FLUIDESYNTH_DLLS}
            "$<TARGET_FILE_DIR:BuildEngineRuntime>"
        VERBATIM)
    install(FILES ${BUILD_ENGINE_FLUIDESYNTH_DLLS} DESTINATION .)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(BUILD_ENGINE_FLUIDESYNTH REQUIRED IMPORTED_TARGET fluidsynth)
    target_link_libraries(BuildEngineRuntime PRIVATE PkgConfig::BUILD_ENGINE_FLUIDESYNTH)
endif()


set_target_properties(BuildEngineRuntime PROPERTIES
    OUTPUT_NAME BuildEngineRuntime
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN OFF)

target_compile_options(BuildEngineRuntime PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/wd4251>)

if(WIN32)
    target_link_libraries(BuildEngineRuntime PRIVATE ws2_32)
else()
    target_link_libraries(BuildEngineRuntime PRIVATE ${CMAKE_DL_LIBS})
endif()

if(BUILD_ENGINE_SDL2_FOUND)
    target_compile_definitions(BuildEngineRuntime PUBLIC BUILD_ENGINE_HAS_SDL2=1)
    if(BUILD_ENGINE_SDL2_TARGET)
        target_link_libraries(BuildEngineRuntime PUBLIC ${BUILD_ENGINE_SDL2_TARGET})
    else()
        target_include_directories(BuildEngineRuntime PUBLIC ${SDL2_INCLUDE_DIRS})
        target_link_libraries(BuildEngineRuntime PUBLIC ${SDL2_LIBRARIES})
    endif()
else()
    message(STATUS "SDL2 not found; BuildEngineHost will support headless execution only")
endif()

if(WIN32 AND BUILD_ENGINE_SDL2_FOUND AND BUILD_ENGINE_SDL2_TARGET)
    get_target_property(BUILD_ENGINE_SDL2_TARGET_TYPE ${BUILD_ENGINE_SDL2_TARGET} TYPE)
    if(BUILD_ENGINE_SDL2_TARGET_TYPE STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET BuildEngineRuntime POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:${BUILD_ENGINE_SDL2_TARGET}>"
                "$<TARGET_FILE_DIR:BuildEngineRuntime>"
            VERBATIM)
    endif()
endif()

if(BUILD_ENGINE_ENABLE_OPENGL_RENDERER)
    if(NOT BUILD_ENGINE_SDL2_FOUND)
        message(FATAL_ERROR "The OpenGL host renderer requires the SDL2 window/context backend")
    endif()
    find_package(OpenGL REQUIRED)
    # The renderer loads GL 3.3 core entry points through glad (generated in
    # multi-context mode), so it only needs the headers from the system GL.
    # gl.c is plain C but is built as C++ to keep the project CXX-only.
    set(BUILD_ENGINE_GLAD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/glad")
    add_library(BuildEngineGlad STATIC "${BUILD_ENGINE_GLAD_DIR}/src/gl.c")
    set_source_files_properties("${BUILD_ENGINE_GLAD_DIR}/src/gl.c" PROPERTIES LANGUAGE CXX)
    target_include_directories(BuildEngineGlad PUBLIC "${BUILD_ENGINE_GLAD_DIR}/include")
    set_target_properties(BuildEngineGlad PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(BuildEngineGlad PRIVATE /W0)
    else()
        target_compile_options(BuildEngineGlad PRIVATE -w)
    endif()
    target_sources(BuildEngineRuntime PRIVATE
        Renderer/BuildOpenGLRenderer.cpp
        Renderer/BuildGLCore.cpp
        Renderer/BuildGLCore.h)
    source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Engine"
        FILES Renderer/BuildOpenGLRenderer.cpp Renderer/BuildGLCore.cpp Renderer/BuildGLCore.h)
    target_link_libraries(BuildEngineRuntime PRIVATE BuildEngineGlad)
    target_link_libraries(BuildEngineRuntime PUBLIC OpenGL::GL)
    if(TARGET OpenGL::GLU)
        target_link_libraries(BuildEngineRuntime PUBLIC OpenGL::GLU)
        target_compile_definitions(BuildEngineRuntime PUBLIC BUILD_ENGINE_HAS_GLU=1)
    else()
        message(WARNING "OpenGL GLU was not found; nested sector holes use the outer-contour fallback")
    endif()
    target_compile_definitions(BuildEngineRuntime PUBLIC BUILD_ENGINE_HAS_OPENGL_RENDERER=1)
endif()

if(BUILD_ENGINE_ENABLE_IMGUI)
    if(BUILD_ENGINE_ENABLE_OPENGL_RENDERER)
        set(BUILD_ENGINE_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/imgui")
        set(BUILD_ENGINE_IMGUI_SOURCES
            "${BUILD_ENGINE_IMGUI_DIR}/imgui.cpp"
            "${BUILD_ENGINE_IMGUI_DIR}/imgui_draw.cpp"
            "${BUILD_ENGINE_IMGUI_DIR}/imgui_tables.cpp"
            "${BUILD_ENGINE_IMGUI_DIR}/imgui_widgets.cpp")
        add_library(BuildEngineImGuiCore OBJECT ${BUILD_ENGINE_IMGUI_SOURCES})
        set_target_properties(BuildEngineImGuiCore PROPERTIES POSITION_INDEPENDENT_CODE ON)
        target_include_directories(BuildEngineImGuiCore PRIVATE "${BUILD_ENGINE_IMGUI_DIR}")
        target_compile_definitions(BuildEngineImGuiCore PRIVATE IMGUI_USE_WCHAR32=1)
        if(MSVC)
            target_compile_options(BuildEngineImGuiCore PRIVATE /w)
        else()
            target_compile_options(BuildEngineImGuiCore PRIVATE -w)
        endif()
        target_link_libraries(BuildEngineRuntime PRIVATE BuildEngineImGuiCore)
        target_include_directories(BuildEngineRuntime PUBLIC
            "$<BUILD_INTERFACE:${BUILD_ENGINE_IMGUI_DIR}>")
        target_compile_definitions(BuildEngineRuntime
            PUBLIC BUILD_ENGINE_HAS_IMGUI=1 IMGUI_USE_WCHAR32=1)

        set(imgui_DIR "${CMAKE_CURRENT_LIST_DIR}/../cmake")
        set(IMSLUG_IMGUI_DIR "" CACHE PATH "Use the engine-owned Dear ImGui core" FORCE)
        set(IMSLUG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(IMSLUG_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(IMSLUG_BUILD_C_EXAMPLE OFF CACHE BOOL "" FORCE)
        set(IMSLUG_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
        set(IMSLUG_BACKEND_VULKAN OFF CACHE BOOL "" FORCE)
        set(IMSLUG_BACKEND_OPENGL3 ON CACHE BOOL "" FORCE)
        set(IMSLUG_TTF_PARSER ON CACHE BOOL "" FORCE)
        # The caller-provided imgui::imgui interface target from src/cmake/imguiConfig.cmake
        # already exports IMGUI_USE_WCHAR32=1. Keep imslug from warning that it
        # cannot alter a caller-owned target.
        set(IMSLUG_WCHAR32 OFF CACHE BOOL "" FORCE)
        add_subdirectory(
            "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/imslug"
            "${CMAKE_BINARY_DIR}/ThirdParty/imslug")

        if(NOT TARGET imslug_opengl3 OR NOT TARGET imslug_imgui_opengl3_backend)
            message(FATAL_ERROR "The local imslug OpenGL3 targets were not created")
        endif()

        if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
            set(BUILD_ENGINE_IMSLUG_OPENGL3_BACKEND_SOURCE
                "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/imslug/backends/imslug_impl_opengl3.cpp")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${BUILD_ENGINE_IMSLUG_OPENGL3_BACKEND_SOURCE}")
            include("${CMAKE_CURRENT_LIST_DIR}/../cmake/ImSlugOpenGL3Win32Compat.cmake")
            set(BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCE
                "${CMAKE_CURRENT_BINARY_DIR}/imslug_impl_opengl3_win32.cpp")
            build_engine_prepare_imslug_opengl3_win32_compat(
                "${BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCE}"
                "${BUILD_ENGINE_IMSLUG_OPENGL3_BACKEND_SOURCE}")

            get_target_property(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCES imslug_opengl3 SOURCES)
            set(BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCES)
            set(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE_REPLACED OFF)
            foreach(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE IN LISTS BUILD_ENGINE_IMSLUG_OPENGL3_SOURCES)
                get_filename_component(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE_NAME
                    "${BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE}" NAME)
                if(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE_NAME STREQUAL "imslug_impl_opengl3.cpp")
                    list(APPEND BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCES
                        "${BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCE}")
                    set(BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE_REPLACED ON)
                else()
                    list(APPEND BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCES
                        "${BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE}")
                endif()
            endforeach()
            if(NOT BUILD_ENGINE_IMSLUG_OPENGL3_SOURCE_REPLACED)
                message(FATAL_ERROR "The imslug OpenGL3 source could not be replaced with its Win32-compatible copy")
            endif()
            set_property(TARGET imslug_opengl3 PROPERTY SOURCES
                "${BUILD_ENGINE_IMSLUG_OPENGL3_COMPAT_SOURCES}")
        endif()

        set(BUILD_ENGINE_IMSLUG_ADAPTER_SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/imslug/imslug_imgui_adapter.cpp")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${BUILD_ENGINE_IMSLUG_ADAPTER_SOURCE}")
        get_target_property(BUILD_ENGINE_IMSLUG_SOURCES imslug SOURCES)
        set(BUILD_ENGINE_IMSLUG_FILTERED_SOURCES)
        foreach(BUILD_ENGINE_IMSLUG_SOURCE IN LISTS BUILD_ENGINE_IMSLUG_SOURCES)
            get_filename_component(BUILD_ENGINE_IMSLUG_SOURCE_NAME
                "${BUILD_ENGINE_IMSLUG_SOURCE}" NAME)
            if(NOT BUILD_ENGINE_IMSLUG_SOURCE_NAME STREQUAL "imslug_imgui_adapter.cpp")
                list(APPEND BUILD_ENGINE_IMSLUG_FILTERED_SOURCES
                    "${BUILD_ENGINE_IMSLUG_SOURCE}")
            endif()
        endforeach()
        set_property(TARGET imslug PROPERTY SOURCES
            "${BUILD_ENGINE_IMSLUG_FILTERED_SOURCES}")

        include("${CMAKE_CURRENT_LIST_DIR}/../cmake/ImSlugImGuiAdapterCompat.cmake")
        set(BUILD_ENGINE_IMSLUG_COMPAT_ADAPTER
            "${CMAKE_CURRENT_BINARY_DIR}/imslug_imgui_adapter_compat.cpp")
        build_engine_prepare_imslug_imgui_adapter(
            "${BUILD_ENGINE_IMSLUG_COMPAT_ADAPTER}"
            "${BUILD_ENGINE_IMSLUG_ADAPTER_SOURCE}")
        target_sources(imslug PRIVATE "${BUILD_ENGINE_IMSLUG_COMPAT_ADAPTER}")

        foreach(BUILD_ENGINE_IMSLUG_STATIC_TARGET imslug imslug_opengl3
                imslug_imgui_opengl3_backend imslug_stb)
            if(TARGET ${BUILD_ENGINE_IMSLUG_STATIC_TARGET})
                set_target_properties(${BUILD_ENGINE_IMSLUG_STATIC_TARGET}
                    PROPERTIES POSITION_INDEPENDENT_CODE ON)
            endif()
        endforeach()

        target_link_libraries(BuildEngineRuntime PRIVATE imslug_opengl3)

        set(BUILD_ENGINE_ROBOTO_FONT "${BUILD_ENGINE_IMGUI_DIR}/misc/fonts/Roboto-Medium.ttf")
        if(NOT EXISTS "${BUILD_ENGINE_ROBOTO_FONT}")
            message(FATAL_ERROR "The Roboto font required by the ImGui host was not found")
        endif()
        add_custom_command(TARGET BuildEngineRuntime POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:BuildEngineRuntime>/Fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${BUILD_ENGINE_ROBOTO_FONT}"
                "$<TARGET_FILE_DIR:BuildEngineRuntime>/Fonts/Roboto-Medium.ttf"
            VERBATIM)
        install(FILES "${BUILD_ENGINE_ROBOTO_FONT}" DESTINATION Fonts)

        source_group(TREE "${BUILD_ENGINE_IMGUI_DIR}" PREFIX "ThirdParty/ImGui"
            FILES ${BUILD_ENGINE_IMGUI_SOURCES}
                "${BUILD_ENGINE_IMGUI_DIR}/imgui.h"
                "${BUILD_ENGINE_IMGUI_DIR}/imconfig.h"
                "${BUILD_ENGINE_IMGUI_DIR}/imgui_internal.h")
        message(STATUS "Dear ImGui and local imslug developer overlay enabled")
    else()
        message(STATUS "Dear ImGui overlay requested but disabled: enable BUILD_ENGINE_ENABLE_OPENGL_RENDERER")
    endif()
endif()

if(BUILD_ENGINE_BUILD_HOST)
    set(HOST_SOURCES Host/Main.cpp)
    add_executable(BuildEngineHost ${HOST_SOURCES})
    target_link_libraries(BuildEngineHost PRIVATE BuildEngineRuntime)
    build_engine_enable_warnings(BuildEngineHost)
    set_target_properties(BuildEngineHost PROPERTIES OUTPUT_NAME "BuildEngine")
    source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Host" FILES ${HOST_SOURCES})
endif()

include(CMakePackageConfigHelpers)

install(TARGETS BuildEngineRuntime BuildGameSDK
    EXPORT BuildEngineTargets
    RUNTIME DESTINATION .
    LIBRARY DESTINATION .
    ARCHIVE DESTINATION lib
    INCLUDES DESTINATION include/BuildEngine)
set_target_properties(BuildEngineRuntime PROPERTIES INSTALL_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}")

if(BUILD_ENGINE_BUILD_HOST)
    install(TARGETS BuildEngineHost RUNTIME DESTINATION .)
    set_target_properties(BuildEngineHost PROPERTIES INSTALL_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}")
endif()

install(DIRECTORY SDK Core Platform Resources Assets Geometry Renderer View Systems DESTINATION include/BuildEngine FILES_MATCHING PATTERN "*.h")
install(EXPORT BuildEngineTargets FILE BuildEngineTargets.cmake NAMESPACE BuildEngine:: DESTINATION lib/cmake/BuildEngine)
set(BUILD_ENGINE_PACKAGE_NEEDS_SDL2 ${BUILD_ENGINE_SDL2_FOUND})
set(BUILD_ENGINE_PACKAGE_NEEDS_OPENGL ${BUILD_ENGINE_ENABLE_OPENGL_RENDERER})
configure_package_config_file(cmake/BuildEngineConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/BuildEngineConfig.cmake" INSTALL_DESTINATION lib/cmake/BuildEngine)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/BuildEngineConfigVersion.cmake" VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/BuildEngineConfig.cmake" "${CMAKE_CURRENT_BINARY_DIR}/BuildEngineConfigVersion.cmake" DESTINATION lib/cmake/BuildEngine)
