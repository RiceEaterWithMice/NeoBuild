cmake_minimum_required(VERSION 3.21)
project(MyBuildGame VERSION 1.0.0 LANGUAGES CXX)

find_package(BuildEngine CONFIG REQUIRED)

if(APPLE)
    set(BUILD_ENGINE_MODULE_RPATH_PREFIX "@loader_path")
else()
    set(BUILD_ENGINE_MODULE_RPATH_PREFIX "$ORIGIN")
endif()

add_library(MyBuildGame SHARED MyBuildGame.cpp)
target_link_libraries(MyBuildGame PRIVATE BuildEngine::BuildGameSDK)
target_compile_features(MyBuildGame PRIVATE cxx_std_17)

set_target_properties(MyBuildGame PROPERTIES
    PREFIX ""
    OUTPUT_NAME "MyBuildGame"
    BUILD_RPATH "$<TARGET_FILE_DIR:BuildEngine::BuildEngineRuntime>"
    INSTALL_RPATH "${BUILD_ENGINE_MODULE_RPATH_PREFIX}/../.."
)

configure_file(game.json.in "${CMAKE_CURRENT_BINARY_DIR}/game.json" @ONLY)

install(TARGETS MyBuildGame
    RUNTIME DESTINATION Games/MyBuildGame
    LIBRARY DESTINATION Games/MyBuildGame
)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/game.json"
    DESTINATION Games/MyBuildGame
)
install(DIRECTORY Data/ DESTINATION Games/MyBuildGame/Data)
