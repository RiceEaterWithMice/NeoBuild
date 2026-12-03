set(DUKE3D_GAMEPLAY_SOURCES
    Gameplay/Duke3DPlayerController.cpp
    Gameplay/Duke3DTraversalSystem.cpp
    Gameplay/Duke3DActorSystem.cpp
    Gameplay/Duke3DWeaponSystem.cpp
    Gameplay/Duke3DPickupSystem.cpp
    Gameplay/Duke3DWorldInteraction.cpp
    Gameplay/Duke3DWorldSimulation.cpp
    Gameplay/Duke3DWorldObjectSystem.cpp
    Gameplay/Duke3DEpisodeSystem.cpp
    Gameplay/Duke3DGameFlow.cpp
    Gameplay/Duke3DSettings.cpp
    Gameplay/Duke3DParentalLockSystem.cpp
    Gameplay/Duke3DMenuSystem.cpp
    Gameplay/Duke3DScriptRuntime.cpp
    Gameplay/Duke3DMapEventSystem.cpp
    Gameplay/Duke3DSaveSystem.cpp
    Gameplay/Duke3DSaveSlots.cpp)

set(DUKE3D_SOURCES
    Duke3DGame.cpp
    Gameplay/Duke3DHud.cpp)

file(GLOB_RECURSE DUKE3D_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# Compile gameplay implementation once and share the same objects between the
# loadable game module and its standalone gameplay test executable.
add_library(Duke3DGameplay STATIC ${DUKE3D_GAMEPLAY_SOURCES})
target_link_libraries(Duke3DGameplay PUBLIC BuildGameSDK)
target_include_directories(Duke3DGameplay PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(Duke3DGameplay PUBLIC cxx_std_17)
set_target_properties(Duke3DGameplay PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BUILD_ENGINE_USE_PCH)
    target_precompile_headers(Duke3DGameplay PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Gameplay/Duke3DGameplayPCH.h")
endif()

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Duke3D Gameplay"
    FILES ${DUKE3D_GAMEPLAY_SOURCES})

add_executable(duke3d_content_check Tools/Duke3DContentCheck.cpp)
target_link_libraries(duke3d_content_check PRIVATE BuildEngineRuntime)
target_compile_features(duke3d_content_check PRIVATE cxx_std_17)
source_group("Tools" FILES Tools/Duke3DContentCheck.cpp)
if(BUILD_TESTING)
    add_test(NAME duke3d_content_check_help COMMAND duke3d_content_check --help)
endif()
install(TARGETS duke3d_content_check RUNTIME DESTINATION Tools)

add_library(Duke3DGame SHARED ${DUKE3D_SOURCES} ${DUKE3D_HEADERS})
target_link_libraries(Duke3DGame PRIVATE BuildGameSDK Duke3DGameplay)
target_compile_features(Duke3DGame PRIVATE cxx_std_17)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Duke3D" FILES ${DUKE3D_SOURCES} ${DUKE3D_GAMEPLAY_SOURCES} ${DUKE3D_HEADERS})

set_target_properties(Duke3DGame PROPERTIES
    PREFIX ""
    OUTPUT_NAME "Duke3DGame"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Games/Duke3D"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Games/Duke3D"
    BUILD_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}/../../bin"
    INSTALL_RPATH "${BUILD_ENGINE_RELATIVE_RPATH}/../..")

foreach(OUTPUT_CONFIG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(Duke3DGame PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${OUTPUT_CONFIG} "${CMAKE_BINARY_DIR}/Games/Duke3D"
        LIBRARY_OUTPUT_DIRECTORY_${OUTPUT_CONFIG} "${CMAKE_BINARY_DIR}/Games/Duke3D")
endforeach()

if(BUILD_TESTING)
    add_executable(duke3d_module_smoke_tests Tests/Duke3DModuleSmokeTests.cpp)
    target_link_libraries(duke3d_module_smoke_tests PRIVATE BuildEngineRuntime)
    target_compile_features(duke3d_module_smoke_tests PRIVATE cxx_std_17)
    add_dependencies(duke3d_module_smoke_tests Duke3DGame)
    add_test(NAME duke3d_module_smoke
        COMMAND duke3d_module_smoke_tests "$<TARGET_FILE:Duke3DGame>")
    add_test(NAME duke3d_legacy_user_con_smoke
        COMMAND duke3d_module_smoke_tests "$<TARGET_FILE:Duke3DGame>" --legacy-user-con)
    add_test(NAME duke3d_registered_logo_anm_smoke
        COMMAND duke3d_module_smoke_tests "$<TARGET_FILE:Duke3DGame>" --logo-anm)
    add_test(NAME duke3d_atomic_logo_anm_smoke
        COMMAND duke3d_module_smoke_tests "$<TARGET_FILE:Duke3DGame>" --atomic-edition --logo-anm)
    add_test(NAME duke3d_shareware_edition_override_smoke
        COMMAND duke3d_module_smoke_tests "$<TARGET_FILE:Duke3DGame>" --shareware-edition)

    # The repository's shareware reference data is used only for an integration
    # test; it is not installed or copied into the built game package.
    set(DUKE3D_SHAREWARE_GRP "${CMAKE_SOURCE_DIR}/../screenshots/DUKE3D/DUKE3D.GRP")
    if(EXISTS "${DUKE3D_SHAREWARE_GRP}")
        add_executable(duke3d_shareware_smoke_tests Tests/Duke3DSharewareSmokeTests.cpp)
        target_link_libraries(duke3d_shareware_smoke_tests PRIVATE BuildEngineRuntime)
        target_compile_features(duke3d_shareware_smoke_tests PRIVATE cxx_std_17)
        add_dependencies(duke3d_shareware_smoke_tests Duke3DGame)
        add_test(NAME duke3d_shareware_module_smoke
            COMMAND duke3d_shareware_smoke_tests
                "$<TARGET_FILE:Duke3DGame>" "${DUKE3D_SHAREWARE_GRP}")
        set_tests_properties(duke3d_shareware_module_smoke PROPERTIES TIMEOUT 120)
    endif()

    add_executable(duke3d_gameplay_tests Tests/Duke3DGameplayTests.cpp)
    target_link_libraries(duke3d_gameplay_tests PRIVATE Duke3DGameplay BuildEngineRuntime)
    target_compile_features(duke3d_gameplay_tests PRIVATE cxx_std_17)
    target_include_directories(duke3d_gameplay_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME duke3d_gameplay_tests COMMAND duke3d_gameplay_tests)
endif()

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/Games/Duke3D")
file(COPY Data DESTINATION "${CMAKE_BINARY_DIR}/Games/Duke3D")
configure_file(game.json.in "${CMAKE_BINARY_DIR}/Games/Duke3D/game.json" @ONLY)

install(TARGETS Duke3DGame RUNTIME DESTINATION Games/Duke3D LIBRARY DESTINATION Games/Duke3D)
install(FILES "${CMAKE_BINARY_DIR}/Games/Duke3D/game.json" DESTINATION Games/Duke3D)
install(DIRECTORY Data/ DESTINATION Games/Duke3D/Data)
