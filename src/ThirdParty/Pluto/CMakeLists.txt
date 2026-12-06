# Pluto is built as part of the game module so every supported target uses
# the same checked-in runtime instead of a host-installed Lua package.
find_package(Threads REQUIRED)

file(GLOB PLUTO_LANGUAGE_SOURCES CONFIGURE_DEPENDS
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM PLUTO_LANGUAGE_SOURCES
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/lua.cpp"
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/luac.cpp")

file(GLOB_RECURSE PLUTO_SUPPORT_SOURCES CONFIGURE_DEPENDS
    "\${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup/soup/*.cpp")

add_library(Pluto STATIC
    \${PLUTO_LANGUAGE_SOURCES}
    \${PLUTO_SUPPORT_SOURCES})

add_library(Pluto::Pluto ALIAS Pluto)

target_compile_features(Pluto PUBLIC cxx_std_17)
target_include_directories(Pluto
    PUBLIC "\${CMAKE_CURRENT_SOURCE_DIR}/src"
    PRIVATE
        "\${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup"
        "\${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup/soup")
set_target_properties(Pluto PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)

# Game scripts must not acquire file, process, shared-library or network access.
# The VM exposes the language libraries used by game code, while the host owns
# all access to game resources and engine services.
target_compile_definitions(Pluto PUBLIC
    PLUTO_NO_FILESYSTEM
    PLUTO_NO_BINARIES
    PLUTO_NO_OS_EXECUTE
    PLUTO_DISABLE_HTTP_COMPLETELY)

target_link_libraries(Pluto PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(Pluto PUBLIC ws2_32 bcrypt dnsapi)
elseif(UNIX)
    target_link_libraries(Pluto PUBLIC \${CMAKE_DL_LIBS})
    if(NOT APPLE)
        target_link_libraries(Pluto PUBLIC m)
    endif()
endif()
