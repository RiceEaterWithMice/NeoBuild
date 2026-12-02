set(KENBUILD_SOURCES
    KenBuildGame.cpp
    Gameplay/KenBuildPlayerController.cpp
    Gameplay/KenBuildInteractionSystem.cpp
    Gameplay/KenBuildSound.cpp
    Gameplay/KenBuildHud.cpp)
file(GLOB_RECURSE KENBUILD_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(KenBuildGame SHARED ${KENBUILD_SOURCES} ${KENBUILD_HEADERS})
target_link_libraries(KenBuildGame PRIVATE BuildGameSDK)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "KenBuild" FILES ${KENBUILD_SOURCES} ${KENBUILD_HEADERS})

set_target_properties(KenBuildGame PROPERTIES
    PREFIX ""
    OUTPUT_NAME "KenBuildGame"
    BUILD_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}/../../bin")
build_engine_set_module_directory(KenBuildGame "${CMAKE_BINARY_DIR}/Games/KenBuild")

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/Games/KenBuild")
file(COPY Data DESTINATION "${CMAKE_BINARY_DIR}/Games/KenBuild")
configure_file(game.json.in "${CMAKE_BINARY_DIR}/Games/KenBuild/game.json" @ONLY)

if(BUILD_TESTING)
    set(KENBUILD_TEST_SOURCES ${CMAKE_SOURCE_DIR}/Tests/KenBuildGameplayTests.cpp)

    add_executable(kenbuild_gameplay_tests
        ${KENBUILD_TEST_SOURCES}
        Gameplay/KenBuildPlayerController.cpp
        Gameplay/KenBuildInteractionSystem.cpp
        Gameplay/KenBuildSound.cpp
    )
    target_link_libraries(kenbuild_gameplay_tests PRIVATE BuildEngineRuntime)
    target_include_directories(kenbuild_gameplay_tests PRIVATE ${CMAKE_SOURCE_DIR})
    source_group("KenBuild/Tests" FILES ${KENBUILD_TEST_SOURCES}
        Gameplay/KenBuildPlayerController.cpp
        Gameplay/KenBuildInteractionSystem.cpp
        Gameplay/KenBuildSound.cpp)
    add_test(NAME kenbuild_gameplay_tests COMMAND kenbuild_gameplay_tests)
endif()

if(BUILD_TESTING AND BUILD_ENGINE_BUILD_HOST)
    file(COPY ${CMAKE_SOURCE_DIR}/Tests/fixtures/KenBuild/Data/
        DESTINATION "${CMAKE_BINARY_DIR}/Games/KenBuild/TestData")
    configure_file(game-test.json.in
        "${CMAKE_BINARY_DIR}/Games/KenBuild/game-test.json" @ONLY)
    add_test(NAME kenbuild_game_module_smoke
        COMMAND BuildEngineHost
            --game "${CMAKE_BINARY_DIR}/Games/KenBuild/game-test.json"
            --headless
            --frames 4)
    set_tests_properties(kenbuild_game_module_smoke PROPERTIES PASS_REGULAR_EXPRESSION "KenBuild 0.1.0 initialized")
endif()

install(TARGETS KenBuildGame RUNTIME DESTINATION Games/KenBuild LIBRARY DESTINATION Games/KenBuild)
install(FILES "${CMAKE_BINARY_DIR}/Games/KenBuild/game.json" DESTINATION Games/KenBuild)
install(DIRECTORY Data/ DESTINATION Games/KenBuild/Data)
set_target_properties(KenBuildGame PROPERTIES INSTALL_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}/../..")