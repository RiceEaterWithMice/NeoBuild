cmake_minimum_required(VERSION 3.21)
project(Build3DX VERSION 0.1.0 LANGUAGES CXX)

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
option(BUILD_ENGINE_ENABLE_OPENGL_RENDERER "Build the OpenGL 1.x renderer backend" ON)
option(BUILD_ENGINE_ENABLE_TESTING "Builds the engine tests" OFF)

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

if(BUILD_ENGINE_ENABLE_TESTING)
	include(CTest)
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