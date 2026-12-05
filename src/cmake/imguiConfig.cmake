if(NOT TARGET BuildEngineImGui)
    message(FATAL_ERROR "The NeoBuild shared Dear ImGui target must exist before imslug is configured")
endif()

if(NOT TARGET imgui::imgui)
    add_library(imgui::imgui ALIAS BuildEngineImGui)
endif()

set(IMSLUG_IMGUI_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../ThirdParty/imgui")
if(NOT EXISTS "${IMSLUG_IMGUI_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")
    message(FATAL_ERROR "The vendored Dear ImGui OpenGL backend source was not found")
endif()

set(imgui_FOUND TRUE)
