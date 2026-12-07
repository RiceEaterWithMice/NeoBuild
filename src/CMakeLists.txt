cmake_minimum_required(VERSION 3.21)
project(NeoBuild VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
option(BUILD_ENGINE_ENABLE_TESTING "Build the engine and game tests" OFF)

if(APPLE)
	set(BUILD_ENGINE_RELATIVE_RPATH "@loader_path")
else()
	set(BUILD_ENGINE_RELATIVE_RPATH "$ORIGIN")
endif()

if(MSVC)
	add_compile_options(/permissive- /Zc:__cplusplus)
endif()

function(build_engine_enable_warnings target)
	if(MSVC)
		target_compile_options(${target} PRIVATE /W4)
	else()
		target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
	endif()
endfunction()

function(build_engine_enable_source_warnings)
	if(MSVC)
		set_source_files_properties(${ARGN} PROPERTIES COMPILE_OPTIONS /W4)
	else()
		set_source_files_properties(${ARGN} PROPERTIES
			COMPILE_OPTIONS "-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow")
	endif()
endfunction()

if(BUILD_ENGINE_ENABLE_TESTING)
	set(BUILD_TESTING ON)
	include(CTest)
endif()

if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty")
	list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty")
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
