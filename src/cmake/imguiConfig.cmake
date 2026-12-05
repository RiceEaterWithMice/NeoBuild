set(IMSLUG_IMGUI_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../ThirdParty/imgui")
set(IMSLUG_ENGINE_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../Engine")

if(NOT EXISTS "${IMSLUG_IMGUI_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")
    message(FATAL_ERROR "The vendored Dear ImGui OpenGL backend source was not found")
endif()

if(NOT TARGET imgui::imgui)
    add_library(imgui::imgui INTERFACE IMPORTED GLOBAL)
    set_target_properties(imgui::imgui PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${IMSLUG_IMGUI_SOURCE_DIR};${IMSLUG_ENGINE_INCLUDE_DIR}"
        INTERFACE_COMPILE_DEFINITIONS "IMGUI_USER_CONFIG=\\\"Systems/BuildImGuiConfig.h\\\";IMGUI_USE_WCHAR32=1")
endif()

set(imgui_FOUND TRUE)
