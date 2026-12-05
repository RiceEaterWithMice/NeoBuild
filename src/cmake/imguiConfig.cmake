if(NOT TARGET BuildEngineImGui)
    message(FATAL_ERROR "The NeoBuild shared Dear ImGui target must exist before imslug is configured")
endif()

if(NOT TARGET imgui::imgui)
    add_library(imgui::imgui ALIAS BuildEngineImGui)
endif()

set(imgui_FOUND TRUE)
