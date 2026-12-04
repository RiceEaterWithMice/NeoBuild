cmake_minimum_required(VERSION 3.21)
project(NeoBuild VERSION 0.1.0 LANGUAGES CXX)

if(APPLE)
	set(BUILD_ENGINE_RELATIVE_RPATH "@loader_path")
else()
	set(BUILD_ENGINE_RELATIVE_RPATH "$ORIGIN")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
	add_compile_options(/W4 /permissive- /Zc:__cplusplus)
else()
	add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

foreach(OUTPUT_CONFIG "" "_DEBUG" "_RELEASE" "_RELWITHDEBINFO" "_MINSIZEREL")
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY${OUTPUT_CONFIG} "${CMAKE_BINARY_DIR}/bin")
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY${OUTPUT_CONFIG} "${CMAKE_BINARY_DIR}/bin")
	set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY${OUTPUT_CONFIG} "${CMAKE_BINARY_DIR}/bin")
endforeach()

function(build_engine_set_module_directory target directory)
	foreach(config "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
		set_target_properties(${target} PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY${config} "${directory}"
			LIBRARY_OUTPUT_DIRECTORY${config} "${directory}")
	endforeach()
endfunction()

option(BUILD_ENGINE_BUILD_HOST "Build the BuildEngine host executable" ON)
option(BUILD_ENGINE_BUILD_SAMPLE_GAME "Build the sample dynamically loaded game module" ON)
option(BUILD_ENGINE_BUILD_KENBUILD_GAME "Build the KenBuild game module" ON)
option(BUILD_ENGINE_BUILD_DUKE3D_GAME "Build the Duke3D game module" ON)
option(BUILD_ENGINE_BUILD_EDITOR "Build the Dear ImGui map editor" ON)
option(BUILD_ENGINE_ENABLE_SDL2 "Enable the SDL2 window and input backend when SDL2 is available" ON)
option(BUILD_ENGINE_ENABLE_OPENGL_RENDERER "Build the OpenGL 3.3 core renderer backend" ON)
option(BUILD_ENGINE_ENABLE_IMGUI "Build the Dear ImGui developer overlay" ON)
option(BUILD_TESTING "Build the engine and game tests" OFF)
option(BUILD_ENGINE_USE_PCH "Use precompiled headers for large C++ targets" ON)

function(build_engine_enable_precompiled_headers target header)
    if(NOT BUILD_ENGINE_USE_PCH)
        return()
    endif()

    target_precompile_headers(${target} PRIVATE "${header}")

    # ccache needs the compiler to expose PCH dependencies in its preprocessor
    # output and Clang must ignore the embedded PCH timestamp.
    if(CMAKE_CXX_COMPILER_LAUNCHER STREQUAL "ccache")
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${target} PRIVATE -Xclang -fno-pch-timestamp)
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${target} PRIVATE -fpch-preprocess)
        endif()
    endif()
endfunction()
option(BUILD_ENGINE_ENABLE_TESTING "Deprecated alias for BUILD_TESTING" OFF)
if(BUILD_ENGINE_ENABLE_TESTING)
    set(BUILD_TESTING ON)
endif()
include(CTest)

if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty")
	list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty")
endif()

set(BUILD_ENGINE_SDL2_FOUND OFF)
if(BUILD_ENGINE_ENABLE_SDL2)
	find_package(SDL2 QUIET CONFIG)
	if(TARGET SDL2::SDL2main)
		set(BUILD_ENGINE_SDL2MAIN_TARGET SDL2::SDL2main)
	endif()
	if(TARGET SDL2::SDL2)
		set(BUILD_ENGINE_SDL2_FOUND ON)
		set(BUILD_ENGINE_SDL2_TARGET SDL2::SDL2)
	elseif(TARGET SDL2::SDL2-static)
		set(BUILD_ENGINE_SDL2_FOUND ON)
		set(BUILD_ENGINE_SDL2_TARGET SDL2::SDL2-static)
	else()
		find_package(SDL2 QUIET)
		if(SDL2_FOUND)
			set(BUILD_ENGINE_SDL2_FOUND ON)
		endif()
	endif()
endif()

add_subdirectory(Engine)

if(BUILD_ENGINE_BUILD_SAMPLE_GAME)
	add_subdirectory(Games/SampleGame)
endif()

if(BUILD_ENGINE_BUILD_KENBUILD_GAME)
	add_subdirectory(Games/KenBuild)
endif()

if(BUILD_ENGINE_BUILD_DUKE3D_GAME)
	add_subdirectory(Games/Duke3D)
endif()

add_subdirectory(Editor)

if(BUILD_TESTING)
	add_subdirectory(Tests)
endif()

option(BUILD_ENGINE_BUILD_DOCUMENTATION "Generate the NeoBuild API documentation with Doxygen" OFF)

if(BUILD_ENGINE_BUILD_DOCUMENTATION)
    find_package(Doxygen 1.10 REQUIRED)

    include(FetchContent)
    FetchContent_Declare(doxygen_awesome_css
        GIT_REPOSITORY https://github.com/jothepro/doxygen-awesome-css.git
        GIT_TAG v2.5.0
        GIT_SHALLOW TRUE
    )
    FetchContent_GetProperties(doxygen_awesome_css)
    if(NOT doxygen_awesome_css_POPULATED)
        FetchContent_Populate(doxygen_awesome_css)
    endif()

    set(NEOBUILD_REPOSITORY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
    set(NEOBUILD_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
    set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/doxygen")
    set(DOXYGEN_AWESOME_CSS_DIR "${doxygen_awesome_css_SOURCE_DIR}")
    set(DOXYGEN_GENERATED_HEADER "${CMAKE_CURRENT_BINARY_DIR}/doxygen-header.html")
    set(DOXYGEN_GENERATED_FOOTER "${CMAKE_CURRENT_BINARY_DIR}/doxygen-footer.html")
    set(DOXYGEN_DEFAULT_STYLESHEET "${CMAKE_CURRENT_BINARY_DIR}/doxygen-default.css")

    file(MAKE_DIRECTORY "${DOXYGEN_OUTPUT_DIRECTORY}")

    execute_process(
        COMMAND "${DOXYGEN_EXECUTABLE}" -w html
            "${DOXYGEN_GENERATED_HEADER}"
            "${DOXYGEN_GENERATED_FOOTER}"
            "${DOXYGEN_DEFAULT_STYLESHEET}"
        WORKING_DIRECTORY "${NEOBUILD_REPOSITORY_ROOT}"
        RESULT_VARIABLE DOXYGEN_HEADER_RESULT
        ERROR_VARIABLE DOXYGEN_HEADER_ERROR
    )
    if(NOT DOXYGEN_HEADER_RESULT EQUAL 0)
        message(FATAL_ERROR "Could not create the Doxygen HTML header: ${DOXYGEN_HEADER_ERROR}")
    endif()

    file(READ "${DOXYGEN_GENERATED_HEADER}" DOXYGEN_HEADER_CONTENT)
    set(DOXYGEN_DARK_MODE_SCRIPT [=[
    <script type="text/javascript" src="$relpath^doxygen-awesome-darkmode-toggle.js"></script>
    <script type="text/javascript">
        DoxygenAwesomeDarkModeToggle.title = "Switch between light and dark mode";
        DoxygenAwesomeDarkModeToggle.lightModeIcon = "☀";
        DoxygenAwesomeDarkModeToggle.darkModeIcon = "☾";
        DoxygenAwesomeDarkModeToggle.init();
    </script>
]=])
    string(REPLACE "</head>" "${DOXYGEN_DARK_MODE_SCRIPT}
</head>" DOXYGEN_HEADER_CONTENT "${DOXYGEN_HEADER_CONTENT}")
    file(WRITE "${DOXYGEN_GENERATED_HEADER}" "${DOXYGEN_HEADER_CONTENT}")

    configure_file(
        "${NEOBUILD_REPOSITORY_ROOT}/doc/Doxyfile.in"
        "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        @ONLY
    )

    add_custom_target(docs
        COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        BYPRODUCTS "${DOXYGEN_OUTPUT_DIRECTORY}/html/index.html"
        WORKING_DIRECTORY "${NEOBUILD_REPOSITORY_ROOT}"
        COMMENT "Generating the NeoBuild API documentation"
        VERBATIM
    )
    add_custom_target(BuildEngineDocumentation DEPENDS docs)
endif()
