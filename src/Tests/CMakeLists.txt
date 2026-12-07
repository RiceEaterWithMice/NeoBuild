set(NEOBUILD_TEST_SOURCES
    NeoBuildTests.cpp
    BuildEngineTests.cpp
    BuildAudioTests.cpp
    BuildEditorTests.cpp
    BuildPlatformTests.cpp)

add_executable(neobuild_tests ${NEOBUILD_TEST_SOURCES})
target_link_libraries(neobuild_tests PRIVATE BuildEngineRuntime BuildEditorCore)
build_engine_enable_warnings(neobuild_tests)
target_include_directories(neobuild_tests PRIVATE "${CMAKE_SOURCE_DIR}")
target_compile_features(neobuild_tests PRIVATE cxx_std_17)
target_compile_definitions(neobuild_tests PRIVATE
    BUILD_TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/KenBuild/Data")
source_group("Tests" FILES ${NEOBUILD_TEST_SOURCES})

add_test(NAME build_engine_tests COMMAND neobuild_tests engine)
add_test(NAME build_audio_tests COMMAND neobuild_tests audio)
add_test(NAME build_editor_tests COMMAND neobuild_tests editor)
add_test(NAME build_platform_tests COMMAND neobuild_tests platform)

if(TARGET KenBuildGameplay)
    target_sources(neobuild_tests PRIVATE KenBuildGameplayTests.cpp)
    target_link_libraries(neobuild_tests PRIVATE KenBuildGameplay)
    target_compile_definitions(neobuild_tests PRIVATE NEOBUILD_TESTS_HAS_KENBUILD=1)
    source_group("KenBuild/Tests" FILES KenBuildGameplayTests.cpp)
    add_test(NAME kenbuild_gameplay_tests COMMAND neobuild_tests kenbuild-gameplay)
endif()

if(TARGET Duke3DGameplay AND TARGET Duke3DGame)
    set(DUKE3D_TEST_SOURCES
        "${CMAKE_SOURCE_DIR}/Games/Duke3D/Tests/Duke3DGameplayTests.cpp"
        "${CMAKE_SOURCE_DIR}/Games/Duke3D/Tests/Duke3DModuleSmokeTests.cpp"
        "${CMAKE_SOURCE_DIR}/Games/Duke3D/Tests/Duke3DSharewareSmokeTests.cpp")
    target_sources(neobuild_tests PRIVATE ${DUKE3D_TEST_SOURCES})
    target_link_libraries(neobuild_tests PRIVATE Duke3DGameplay)
    target_compile_definitions(neobuild_tests PRIVATE NEOBUILD_TESTS_HAS_DUKE3D=1)
    add_dependencies(neobuild_tests Duke3DGame)
    source_group("Duke3D/Tests" FILES ${DUKE3D_TEST_SOURCES})

    add_test(NAME duke3d_gameplay_tests COMMAND neobuild_tests duke3d-gameplay)
    add_test(NAME duke3d_module_smoke
        COMMAND neobuild_tests duke3d-module-smoke "$<TARGET_FILE:Duke3DGame>")
    add_test(NAME duke3d_legacy_user_con_smoke
        COMMAND neobuild_tests duke3d-module-smoke "$<TARGET_FILE:Duke3DGame>" --legacy-user-con)
    add_test(NAME duke3d_registered_logo_anm_smoke
        COMMAND neobuild_tests duke3d-module-smoke "$<TARGET_FILE:Duke3DGame>" --logo-anm)
    add_test(NAME duke3d_atomic_logo_anm_smoke
        COMMAND neobuild_tests duke3d-module-smoke "$<TARGET_FILE:Duke3DGame>" --atomic-edition --logo-anm)
    add_test(NAME duke3d_shareware_edition_override_smoke
        COMMAND neobuild_tests duke3d-module-smoke "$<TARGET_FILE:Duke3DGame>" --shareware-edition)

    # The shareware archive is an optional integration-test input, not a build dependency.
    set(DUKE3D_SHAREWARE_GRP "${CMAKE_SOURCE_DIR}/../screenshots/DUKE3D/DUKE3D.GRP")
    if(EXISTS "${DUKE3D_SHAREWARE_GRP}")
        add_test(NAME duke3d_shareware_module_smoke
            COMMAND neobuild_tests duke3d-shareware-smoke
                "$<TARGET_FILE:Duke3DGame>" "${DUKE3D_SHAREWARE_GRP}")
        set_tests_properties(duke3d_shareware_module_smoke PROPERTIES TIMEOUT 120)
    endif()
endif()
