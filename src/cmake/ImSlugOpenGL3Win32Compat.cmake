function(build_engine_prepare_imslug_opengl3_win32_compat output_path source_path)
    file(READ "${source_path}" backend_source)
    string(REPLACE "\r\n" "\n" backend_source "${backend_source}")

    string(REGEX MATCHALL "typedef [^\n]+\\(\\*PFN_gl[A-Za-z0-9_]+"
        gl_function_pointer_declarations "${backend_source}")
    list(LENGTH gl_function_pointer_declarations gl_function_pointer_count)
    if(gl_function_pointer_count EQUAL 0)
        message(FATAL_ERROR "The local imslug OpenGL3 backend contains no recognizable GL function-pointer declarations")
    endif()

    string(REGEX REPLACE "typedef ([^\n]+)\\(\\*PFN_gl"
        "typedef \\1(APIENTRY *PFN_gl" backend_source "${backend_source}")

    string(REGEX MATCH "typedef [^\n]+\\(\\*PFN_gl" unpatched_gl_function_pointer
        "${backend_source}")
    if(NOT unpatched_gl_function_pointer STREQUAL "")
        message(FATAL_ERROR "The imslug Win32 compatibility patch did not update every OpenGL function pointer")
    endif()

    string(FIND "${backend_source}"
        "typedef const GLubyte* (APIENTRY *PFN_glGetString)" get_string_position)
    if(get_string_position EQUAL -1)
        message(FATAL_ERROR "The imslug glGetString declaration no longer matches the Win32 compatibility check")
    endif()

    string(REPLACE "#include <limits.h>"
        "#include <limits.h>\n#include <type_traits>" backend_source "${backend_source}")

    set(calling_convention_check [=[
        using ImSlugOpenGL3ExpectedGetStringFn = const GLubyte * (APIENTRY *)(GLenum);
        static_assert(std::is_same<PFN_glGetString, ImSlugOpenGL3ExpectedGetStringFn>::value,
            "OpenGL entry points must use APIENTRY on 32-bit Windows");
]=])
    set(function_table_anchor "        struct ImSlugGLProcs\n")
    string(FIND "${backend_source}" "${function_table_anchor}" function_table_position)
    if(function_table_position EQUAL -1)
        message(FATAL_ERROR "The imslug OpenGL function table could not be found for its Win32 ABI check")
    endif()
    string(REPLACE "${function_table_anchor}"
        "${calling_convention_check}\n${function_table_anchor}" backend_source "${backend_source}")

    file(WRITE "${output_path}" "${backend_source}")
    message(STATUS
        "Generated Win32 imslug backend with APIENTRY on ${gl_function_pointer_count} OpenGL function pointers")
endfunction()
