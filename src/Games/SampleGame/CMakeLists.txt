set(SAMPLE_SOURCES SampleGame.cpp)
file(GLOB_RECURSE SAMPLE_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(SampleBuildGame SHARED ${SAMPLE_SOURCES} ${SAMPLE_HEADERS})
target_link_libraries(SampleBuildGame PRIVATE BuildGameSDK)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "SampleGame" FILES ${SAMPLE_SOURCES} ${SAMPLE_HEADERS})

set_target_properties(SampleBuildGame PROPERTIES
    PREFIX ""
    OUTPUT_NAME "SampleBuildGame"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Games/SampleGame"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Games/SampleGame"
    BUILD_RPATH "$ORIGIN/../../bin")

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/Games/SampleGame")
file(COPY Data DESTINATION "${CMAKE_BINARY_DIR}/Games/SampleGame")
configure_file(game.json.in "${CMAKE_BINARY_DIR}/Games/SampleGame/game.json" @ONLY)

if(BUILD_TESTING AND BUILD_ENGINE_BUILD_HOST)
    add_test(NAME build_game_module_smoke
        COMMAND BuildEngineHost
            --game "${CMAKE_BINARY_DIR}/Games/SampleGame/game.json"
            --headless
            --frames 4)
    set_tests_properties(build_game_module_smoke PROPERTIES PASS_REGULAR_EXPRESSION "SampleBuildGame.*initialized")
endif()

install(TARGETS SampleBuildGame RUNTIME DESTINATION Games/SampleGame LIBRARY DESTINATION Games/SampleGame)
install(FILES "${CMAKE_BINARY_DIR}/Games/SampleGame/game.json" DESTINATION Games/SampleGame)
install(DIRECTORY Data/ DESTINATION Games/SampleGame/Data)
set_target_properties(SampleBuildGame PROPERTIES INSTALL_RPATH "$ORIGIN/../..")