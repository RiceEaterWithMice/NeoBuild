include(CTest)

set(TEST_SOURCES BuildEngineTests.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Tests" FILES ${TEST_SOURCES})

add_executable(build_engine_tests ${TEST_SOURCES})
target_link_libraries(build_engine_tests PRIVATE BuildEngineRuntime)
add_test(NAME build_engine_tests COMMAND build_engine_tests)

add_executable(build_audio_tests BuildAudioTests.cpp)
target_link_libraries(build_audio_tests PRIVATE BuildEngineRuntime)
add_test(NAME build_audio_tests COMMAND build_audio_tests)

add_executable(build_editor_tests BuildEditorTests.cpp)
target_link_libraries(build_editor_tests PRIVATE BuildEditorCore)
target_compile_definitions(build_editor_tests PRIVATE BUILD_TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/KenBuild/Data")
add_test(NAME build_editor_tests COMMAND build_editor_tests)

add_executable(build_platform_tests BuildPlatformTests.cpp)
target_link_libraries(build_platform_tests PRIVATE BuildEngineRuntime)
add_test(NAME build_platform_tests COMMAND build_platform_tests)
