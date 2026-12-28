# IsoclineSources.cmake
#
# Read the source list from the mirrored cjsh-isocline CMakeLists.txt without
# modifying any file under cjsh-isocline/.

function(isocline_collect_sources)
    cmake_parse_arguments(
        _arg
        ""
        "MIRROR_DIR;OUT_SOURCES;OUT_HEADERS;OUT_INTERNAL_INCLUDE_DIRS"
        ""
        ${ARGN}
    )

    set(_mirror_cmake "${_arg_MIRROR_DIR}/CMakeLists.txt")
    if(NOT EXISTS "${_mirror_cmake}")
        message(FATAL_ERROR "Missing mirrored source manifest: ${_mirror_cmake}")
    endif()

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_mirror_cmake}")
    file(READ "${_mirror_cmake}" _cmake_text)

    string(
        REGEX MATCHALL
        "\"\\$\\{CMAKE_CURRENT_SOURCE_DIR\\}/(src/[^\"\n]+\\.c)\""
        _source_matches
        "${_cmake_text}"
    )

    set(_sources "")
    foreach(_match IN LISTS _source_matches)
        string(
            REGEX REPLACE
            "^\"\\$\\{CMAKE_CURRENT_SOURCE_DIR\\}/(src/[^\"\n]+\\.c)\"$"
            "${_arg_MIRROR_DIR}/\\1"
            _path
            "${_match}"
        )
        list(APPEND _sources "${_path}")
    endforeach()

    if(NOT _sources)
        message(FATAL_ERROR "Cannot parse CJSH_ISOCLINE_SOURCES from ${_mirror_cmake}")
    endif()

    file(
        GLOB_RECURSE _headers
        CONFIGURE_DEPENDS
        "${_arg_MIRROR_DIR}/src/*.h"
    )

    set(_include_dirs "${_arg_MIRROR_DIR}/src")
    foreach(_header IN LISTS _headers)
        get_filename_component(_dir "${_header}" DIRECTORY)
        list(APPEND _include_dirs "${_dir}")
    endforeach()
    list(REMOVE_DUPLICATES _include_dirs)

    set(${_arg_OUT_SOURCES} "${_sources}" PARENT_SCOPE)
    set(${_arg_OUT_HEADERS} "${_headers}" PARENT_SCOPE)
    set(${_arg_OUT_INTERNAL_INCLUDE_DIRS} "${_include_dirs}" PARENT_SCOPE)
endfunction()
