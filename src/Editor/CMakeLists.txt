set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/imgui)
add_library(BuildEditorImGui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_null.cpp)
target_include_directories(BuildEditorImGui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_compile_definitions(BuildEditorImGui PUBLIC IMGUI_USE_WCHAR32=1 IMGUI_IMPL_API=)
if(MSVC)
    target_compile_options(BuildEditorImGui PRIVATE /W0)
else()
    target_compile_options(BuildEditorImGui PRIVATE -w)
endif()
set_target_properties(BuildEditorImGui PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(IMGUIZMO_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/ImGuizmo)
add_library(BuildEditorImGuizmo STATIC ${IMGUIZMO_DIR}/ImGuizmo.cpp)
target_include_directories(BuildEditorImGuizmo PUBLIC ${IMGUIZMO_DIR})
target_link_libraries(BuildEditorImGuizmo PUBLIC BuildEditorImGui)
set_target_properties(BuildEditorImGuizmo PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(BuildEditorImGuizmo PRIVATE /W0)
else()
    target_compile_options(BuildEditorImGuizmo PRIVATE -w)
endif()

set(IMVIEWGUIZMO_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/ImViewGuizmo)

add_library(BuildEditorCore STATIC
    EditorDocument.cpp
    EditorUi.cpp
    EditorDataDiscovery.cpp
    EditorConsole.cpp
    EditorGameFolderPicker.cpp
    EditorThreeDView.cpp
    EditorGizmos.cpp)
set(BUILD_EDITOR_ICON_FONT_HEADER_DIR ${CMAKE_SOURCE_DIR}/ThirdParty/IconFontCppHeaders)
target_include_directories(BuildEditorCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    ${BUILD_EDITOR_ICON_FONT_HEADER_DIR}
    PRIVATE ${IMVIEWGUIZMO_DIR})
target_link_libraries(BuildEditorCore PUBLIC BuildEngineRuntime BuildEditorImGui BuildEditorImGuizmo)
build_engine_enable_warnings(BuildEditorCore)

set(BUILD_EDITOR_CAN_BUILD_EXE OFF)
if(BUILD_ENGINE_SDL2_FOUND AND BUILD_ENGINE_BUILD_EDITOR AND BUILD_ENGINE_ENABLE_OPENGL_RENDERER)
    find_package(OpenGL QUIET)
    if(TARGET OpenGL::GL)
        set(BUILD_EDITOR_CAN_BUILD_EXE ON)
    endif()
endif()

if(BUILD_EDITOR_CAN_BUILD_EXE)
    set(BUILD_EDITOR_SOURCES EditorMain.cpp
        ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp)
    if(NOT (BUILD_ENGINE_ENABLE_IMGUI AND BUILD_ENGINE_ENABLE_OPENGL_RENDERER))
        list(APPEND BUILD_EDITOR_SOURCES ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp)
    endif()
    add_executable(BuildEditor ${BUILD_EDITOR_SOURCES})
    build_engine_enable_source_warnings(EditorMain.cpp)
    if(BUILD_ENGINE_SDL2_TARGET)
        target_link_libraries(BuildEditor PRIVATE ${BUILD_ENGINE_SDL2_TARGET})
    else()
        target_include_directories(BuildEditor PRIVATE ${SDL2_INCLUDE_DIRS})
        target_link_libraries(BuildEditor PRIVATE ${SDL2_LIBRARIES})
    endif()
    if(BUILD_ENGINE_SDL2MAIN_TARGET)
        target_link_libraries(BuildEditor PRIVATE ${BUILD_ENGINE_SDL2MAIN_TARGET})
    endif()
    target_link_libraries(BuildEditor PRIVATE BuildEditorCore OpenGL::GL)
    set(BUILD_EDITOR_ICON_FONT "${CMAKE_SOURCE_DIR}/ThirdParty/FontAwesome/fa-solid-900.ttf")
    if(NOT EXISTS "${BUILD_EDITOR_ICON_FONT}")
        message(FATAL_ERROR "The Font Awesome icon font required by BuildEditor was not found")
    endif()
    add_custom_command(TARGET BuildEditor POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:BuildEditor>/Fonts"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${BUILD_EDITOR_ICON_FONT}" "$<TARGET_FILE_DIR:BuildEditor>/Fonts/fa-solid-900.ttf"
        VERBATIM)
    install(FILES "${BUILD_EDITOR_ICON_FONT}" DESTINATION Fonts)
    set_source_files_properties(
        ${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp
        PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>")
    if(NOT (BUILD_ENGINE_ENABLE_IMGUI AND BUILD_ENGINE_ENABLE_OPENGL_RENDERER))
        set_source_files_properties(
            ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
            PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>")
    endif()
    set_target_properties(BuildEditor PROPERTIES INSTALL_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}")
elseif(BUILD_ENGINE_BUILD_EDITOR)
    message(STATUS "SDL2 or the OpenGL renderer is unavailable; BuildEditor executable skipped (BuildEditorCore still builds)")
endif()
