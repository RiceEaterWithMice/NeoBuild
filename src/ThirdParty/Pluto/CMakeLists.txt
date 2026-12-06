# Use the exact source lists shipped with Pluto's upstream Makefiles. This keeps
# command-line tools out of the embedded library and avoids compiling unrelated
# platform-specific Soup modules.
find_package(Threads REQUIRED)

function(pluto_makefile_sources makefile variable output)
    file(STRINGS "${makefile}" _object_line REGEX "^${variable}=")
    if(NOT _object_line)
        message(FATAL_ERROR "Pluto source list '${variable}' was not found in ${makefile}")
    endif()

    string(REGEX REPLACE "^[^=]*=" "" _object_names "${_object_line}")
    separate_arguments(_objects UNIX_COMMAND "${_object_names}")
    set(_sources)
    foreach(_object IN LISTS _objects)
        string(REGEX REPLACE "\\.o$" ".cpp" _source "${_object}")
        if("${variable}" STREQUAL "OBJS")
            list(APPEND _sources "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup/soup/${_source}")
        else()
            list(APPEND _sources "${CMAKE_CURRENT_SOURCE_DIR}/src/${_source}")
        endif()
    endforeach()
    set(${output} "${_sources}" PARENT_SCOPE)
endfunction()

pluto_makefile_sources("${CMAKE_CURRENT_SOURCE_DIR}/src/Makefile" CORE_O PLUTO_CORE_SOURCES)
pluto_makefile_sources("${CMAKE_CURRENT_SOURCE_DIR}/src/Makefile" LIB_O PLUTO_LIBRARY_SOURCES)
pluto_makefile_sources("${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup/soup/Makefile" OBJS PLUTO_SUPPORT_SOURCES)

add_library(Pluto STATIC
    ${PLUTO_CORE_SOURCES}
    ${PLUTO_LIBRARY_SOURCES}
    ${PLUTO_SUPPORT_SOURCES})

add_library(Pluto::Pluto ALIAS Pluto)

target_compile_features(Pluto PUBLIC cxx_std_17)
target_include_directories(Pluto
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/Soup/soup")
set_target_properties(Pluto PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)

# Game code gets the language libraries, not unrestricted file, process,
# shared-library or network access. Engine services own all resource access.
target_compile_definitions(Pluto PUBLIC
    PLUTO_NO_FILESYSTEM
    PLUTO_NO_BINARIES
    PLUTO_NO_OS_EXECUTE
    PLUTO_DISABLE_HTTP_COMPLETELY)

target_link_libraries(Pluto PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(Pluto PUBLIC ws2_32 bcrypt dnsapi)
elseif(UNIX)
    target_link_libraries(Pluto PUBLIC ${CMAKE_DL_LIBS})
    if(NOT APPLE)
        target_link_libraries(Pluto PUBLIC m)
    endif()
    find_library(PLUTO_RESOLV_LIBRARY resolv)
    if(PLUTO_RESOLV_LIBRARY)
        target_link_libraries(Pluto PUBLIC ${PLUTO_RESOLV_LIBRARY})
    endif()
endif()
