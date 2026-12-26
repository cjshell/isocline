cmake_minimum_required(VERSION 3.16)

project(isocline LANGUAGES C)

include(CTest)

find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_custom_target(
        isocline_amalgamate
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/amalgamate.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Regenerating the standalone isocline.h"
        VERBATIM
    )
endif()

# Supply the two parent-project hooks used by the unmodified cjsh source tree.
find_package(Threads REQUIRED)
if(NOT TARGET cjsh_build_settings)
    add_library(cjsh_build_settings INTERFACE)
endif()
if(NOT COMMAND cjsh_collect_include_dirs)
    function(cjsh_collect_include_dirs)
        cmake_parse_arguments(args "" "ROOT_DIR;OUT_VAR" "" ${ARGN})
        set(dirs "${args_ROOT_DIR}")
        foreach(header IN LISTS CJSH_ISOCLINE_HEADERS)
            get_filename_component(dir "${header}" DIRECTORY)
            list(APPEND dirs "${dir}")
        endforeach()
        list(REMOVE_DUPLICATES dirs)
        set("${args_OUT_VAR}" "${dirs}" PARENT_SCOPE)
    endfunction()
endif()

add_subdirectory(cjsh-isocline)
add_library(isocline::isocline ALIAS cjsh_isocline)
set_target_properties(cjsh_isocline PROPERTIES OUTPUT_NAME isocline)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
