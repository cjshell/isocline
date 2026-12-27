include(CheckLanguage)
find_package(Python3 QUIET COMPONENTS Interpreter)

function(isocline_apply_strict_c target_name)
    set_target_properties(
        "${target_name}"
        PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED YES
            C_EXTENSIONS NO
    )
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options("${target_name}" PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

function(isocline_apply_test_sanitizers target_name)
    if(ISOCLINE_ENABLE_ASAN)
        target_compile_options("${target_name}" PRIVATE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options("${target_name}" PRIVATE -fsanitize=address)
    endif()
    if(ISOCLINE_ENABLE_UBSAN)
        target_compile_options(
            "${target_name}"
            PRIVATE -fsanitize=undefined -fno-sanitize-recover=undefined
        )
        target_link_options(
            "${target_name}"
            PRIVATE -fsanitize=undefined -fno-sanitize-recover=undefined
        )
    endif()
endfunction()

function(isocline_relax_mirrored_gcc_warnings source_file)
    # Keep GCC diagnostics visible for unmodified cjsh snapshots, including older releases.
    # Public API clients still treat every warning as an error.
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU" AND CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 8)
        set_source_files_properties(
            "${source_file}"
            PROPERTIES
                COMPILE_OPTIONS
                "-Wno-error=type-limits;-Wno-error=unused-result;-Wno-error=stringop-truncation;-Wno-error=format-truncation;-Wno-pedantic"
        )
    elseif(CMAKE_C_COMPILER_ID MATCHES "Clang")
        set_source_files_properties(
            "${source_file}"
            PROPERTIES
                COMPILE_OPTIONS
                "-Wno-pedantic"
        )
    endif()
endfunction()

# Isolated copy of the standalone single header: single-header tests must need
# no library sources, internal include directories, or built library targets.
set(ISOCLINE_SINGLE_HEADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/single-header")
file(MAKE_DIRECTORY "${ISOCLINE_SINGLE_HEADER_DIR}")
configure_file(
    "${PROJECT_SOURCE_DIR}/isocline.h"
    "${ISOCLINE_SINGLE_HEADER_DIR}/isocline.h"
    COPYONLY
)
foreach(_sh_file IN ITEMS
        api/single_header_impl.c
        api/test_api_contract.c
        api/test_cpp_consumer.cpp
        pty/pty_driver.c)
    get_filename_component(_sh_name "${_sh_file}" NAME)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/${_sh_file}"
        "${ISOCLINE_SINGLE_HEADER_DIR}/${_sh_name}"
        COPYONLY
    )
endforeach()

# 1. BBCode & terminal color test.
add_executable(isocline_test_colors api/test_colors.c)
target_link_libraries(isocline_test_colors PRIVATE isocline::isocline)
isocline_apply_strict_c(isocline_test_colors)
add_test(NAME api.colors COMMAND isocline_test_colors)
set_tests_properties(api.colors PROPERTIES LABELS "api")

# 2. Public C11 API contract tests (built library and isolated single header).
set(ISOCLINE_WORK_LIB "${CMAKE_CURRENT_BINARY_DIR}/work/library")
set(ISOCLINE_WORK_SH "${CMAKE_CURRENT_BINARY_DIR}/work/single-header")
file(MAKE_DIRECTORY "${ISOCLINE_WORK_LIB}" "${ISOCLINE_WORK_SH}")

add_executable(isocline_api_library api/test_api_contract.c)
target_link_libraries(isocline_api_library PRIVATE isocline::isocline)
isocline_apply_strict_c(isocline_api_library)
add_test(
    NAME api.contract_library
    COMMAND isocline_api_library
            "${CMAKE_CURRENT_SOURCE_DIR}/api/single_header_input.txt"
            "${ISOCLINE_WORK_LIB}"
)
set_tests_properties(api.contract_library PROPERTIES LABELS "api")

add_executable(
    isocline_api_single_header
    "${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c"
    "${ISOCLINE_SINGLE_HEADER_DIR}/test_api_contract.c"
)
target_link_libraries(isocline_api_single_header PRIVATE Threads::Threads)
isocline_apply_strict_c(isocline_api_single_header)
isocline_apply_test_sanitizers(isocline_api_single_header)
isocline_relax_mirrored_gcc_warnings("${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c")
add_test(
    NAME api.contract_single_header
    COMMAND isocline_api_single_header
            "${CMAKE_CURRENT_SOURCE_DIR}/api/single_header_input.txt"
            "${ISOCLINE_WORK_SH}"
)
set_tests_properties(api.contract_single_header PROPERTIES LABELS "api;single_header")

# 3. C++17 consumer tests (built library and isolated single-header C object).
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)

    add_executable(isocline_cpp_library api/test_cpp_consumer.cpp)
    target_link_libraries(isocline_cpp_library PRIVATE isocline::isocline)
    set_target_properties(
        isocline_cpp_library
        PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED YES
            CXX_EXTENSIONS NO
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(isocline_cpp_library PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME api.cpp_library COMMAND isocline_cpp_library)
    set_tests_properties(api.cpp_library PROPERTIES LABELS "api;cpp")

    add_library(
        isocline_single_header_obj
        OBJECT
        "${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c"
    )
    set_target_properties(
        isocline_single_header_obj
        PROPERTIES
            C_STANDARD 11
            C_STANDARD_REQUIRED YES
            C_EXTENSIONS NO
    )
    isocline_apply_test_sanitizers(isocline_single_header_obj)
    isocline_relax_mirrored_gcc_warnings("${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c")

    add_executable(
        isocline_cpp_single_header
        "${ISOCLINE_SINGLE_HEADER_DIR}/test_cpp_consumer.cpp"
        $<TARGET_OBJECTS:isocline_single_header_obj>
    )
    target_link_libraries(isocline_cpp_single_header PRIVATE Threads::Threads)
    set_target_properties(
        isocline_cpp_single_header
        PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED YES
            CXX_EXTENSIONS NO
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(isocline_cpp_single_header PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    isocline_apply_test_sanitizers(isocline_cpp_single_header)
    add_test(NAME api.cpp_single_header COMMAND isocline_cpp_single_header)
    set_tests_properties(api.cpp_single_header PROPERTIES LABELS "api;cpp;single_header")
endif()

# 4. Interactive PTY tests for both library and single header on POSIX hosts.
if(UNIX AND Python3_Interpreter_FOUND)
    add_executable(isocline_pty_driver_library pty/pty_driver.c)
    target_link_libraries(isocline_pty_driver_library PRIVATE isocline::isocline)
    isocline_apply_strict_c(isocline_pty_driver_library)

    add_executable(
        isocline_pty_driver_single_header
        "${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c"
        "${ISOCLINE_SINGLE_HEADER_DIR}/pty_driver.c"
    )
    target_link_libraries(isocline_pty_driver_single_header PRIVATE Threads::Threads)
    isocline_apply_strict_c(isocline_pty_driver_single_header)
    isocline_apply_test_sanitizers(isocline_pty_driver_single_header)
    isocline_relax_mirrored_gcc_warnings("${ISOCLINE_SINGLE_HEADER_DIR}/single_header_impl.c")

    add_test(
        NAME pty.interactive_library
        COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/pty/test_pty_interactive.py"
                $<TARGET_FILE:isocline_pty_driver_library>
    )
    set_tests_properties(pty.interactive_library PROPERTIES LABELS "pty" TIMEOUT 60)

    add_test(
        NAME pty.interactive_single_header
        COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/pty/test_pty_interactive.py"
                $<TARGET_FILE:isocline_pty_driver_single_header>
    )
    set_tests_properties(
        pty.interactive_single_header
        PROPERTIES LABELS "pty;single_header" TIMEOUT 60
    )
endif()

# 5. Example smoke tests.
if(ISOCLINE_BUILD_EXAMPLES)
    set(ISOCLINE_EXAMPLE_HISTORY "${CMAKE_CURRENT_BINARY_DIR}/work/example_history.txt")
    add_test(NAME examples.styling_bbcode COMMAND isocline_example_styling_bbcode)
    add_test(
        NAME examples.history_metadata
        COMMAND isocline_example_history_metadata "${ISOCLINE_EXAMPLE_HISTORY}"
    )
    set_tests_properties(
        examples.styling_bbcode
        examples.history_metadata
        PROPERTIES LABELS "examples"
    )
endif()

# 6. Amalgamation, tooling, and consumer packaging checks.
if(Python3_Interpreter_FOUND)
    add_test(
        NAME tooling.single_header_current
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/amalgamate.py" --check
    )
    set_tests_properties(tooling.single_header_current PROPERTIES LABELS "tooling;single_header")

    add_test(
        NAME tooling.unit_tests
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
                -s "${CMAKE_CURRENT_SOURCE_DIR}/tooling"
                -p "test_*.py"
                -v
    )
    set_tests_properties(tooling.unit_tests PROPERTIES LABELS "tooling")

    if(ISOCLINE_INSTALL)
        set(_consumer_args
            --source-dir "${PROJECT_SOURCE_DIR}"
            --build-dir "${PROJECT_BINARY_DIR}"
            --c-compiler "${CMAKE_C_COMPILER}"
            --generator "${CMAKE_GENERATOR}"
        )
        if(CMAKE_CXX_COMPILER)
            list(APPEND _consumer_args --cxx-compiler "${CMAKE_CXX_COMPILER}")
        endif()
        if(BUILD_SHARED_LIBS)
            list(APPEND _consumer_args --is-shared)
        endif()
        if(ISOCLINE_ENABLE_ASAN OR ISOCLINE_ENABLE_UBSAN)
            list(APPEND _consumer_args --sanitizers)
        endif()
        add_test(
            NAME packaging.consumers
            COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/test_consumers.py"
                    ${_consumer_args}
        )
        set_tests_properties(packaging.consumers PROPERTIES LABELS "packaging" TIMEOUT 120)
    endif()
endif()
