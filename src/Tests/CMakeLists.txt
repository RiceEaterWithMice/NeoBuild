include(CTest)

set(TEST_SOURCES tests/BuildEngineTests.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Tests" FILES ${TEST_SOURCES})

add_executable(build_engine_tests ${TEST_SOURCES})
target_link_libraries(build_engine_tests PRIVATE BuildEngineRuntime)
add_test(NAME build_engine_tests COMMAND build_engine_tests)