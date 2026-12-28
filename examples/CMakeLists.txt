include(CheckLanguage)

set(ISOCLINE_C_EXAMPLES
    basic
    completion_highlight
    multiline_repl
    menus_and_palette
    history_metadata
    styling_bbcode
)

foreach(_example IN LISTS ISOCLINE_C_EXAMPLES)
    add_executable("isocline_example_${_example}" "${_example}.c")
    target_link_libraries("isocline_example_${_example}" PRIVATE isocline::isocline)
    set_target_properties(
        "isocline_example_${_example}"
        PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED YES
            C_EXTENSIONS NO
    )
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(
            "isocline_example_${_example}"
            PRIVATE -Wall -Wextra -Wpedantic -Werror
        )
    endif()
endforeach()

check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
    add_executable(isocline_example_cpp_repl cpp_repl.cpp)
    target_link_libraries(isocline_example_cpp_repl PRIVATE isocline::isocline)
    set_target_properties(
        isocline_example_cpp_repl
        PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED YES
            CXX_EXTENSIONS NO
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(
            isocline_example_cpp_repl
            PRIVATE -Wall -Wextra -Wpedantic -Werror
        )
    endif()
endif()
