# IsoclineVersion.cmake
#
# Resolve the standalone library version from VERSION or Git tags.

function(isocline_resolve_version OUT_VERSION)
    set(_version "")
    set(_version_file "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
    if(EXISTS "${_version_file}")
        file(READ "${_version_file}" _raw_version)
        string(STRIP "${_raw_version}" _raw_version)
        if(_raw_version MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
            set(_version "${_raw_version}")
        else()
            message(FATAL_ERROR "VERSION must contain a X.Y.Z release number, found: ${_raw_version}")
        endif()
    else()
        find_package(Git QUIET)
        if(Git_FOUND)
            execute_process(
                COMMAND "${GIT_EXECUTABLE}" describe --tags --abbrev=0 --match "v[0-9]*.[0-9]*.[0-9]*"
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                OUTPUT_VARIABLE _git_tag
                RESULT_VARIABLE _git_status
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )
            if(_git_status EQUAL 0 AND _git_tag MATCHES "^v([0-9]+\\.[0-9]+\\.[0-9]+)$")
                set(_version "${CMAKE_MATCH_1}")
            endif()
        endif()
    endif()

    if(_version STREQUAL "")
        set(_version "0.0.0")
    endif()

    set(${OUT_VERSION} "${_version}" PARENT_SCOPE)
endfunction()
