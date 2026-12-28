cmake_minimum_required(VERSION 3.16)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(IsoclineVersion)
isocline_resolve_version(ISOCLINE_VERSION)

project(
    isocline
    VERSION "${ISOCLINE_VERSION}"
    DESCRIPTION "Interactive C11 line editor library from The CJShell Project"
    HOMEPAGE_URL "https://github.com/cjshell/isocline"
    LANGUAGES C
)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(ISOCLINE_IS_TOP_LEVEL ON)
else()
    set(ISOCLINE_IS_TOP_LEVEL OFF)
endif()

option(BUILD_SHARED_LIBS "Build shared libraries instead of static libraries" OFF)
option(ISOCLINE_BUILD_TESTS "Build the Isocline test suites" ${ISOCLINE_IS_TOP_LEVEL})
option(ISOCLINE_BUILD_EXAMPLES "Build the Isocline example programs" ${ISOCLINE_IS_TOP_LEVEL})
option(ISOCLINE_INSTALL "Generate CMake install and package rules" ${ISOCLINE_IS_TOP_LEVEL})
option(ISOCLINE_ENABLE_ASAN "Enable AddressSanitizer instrumentation" OFF)
option(ISOCLINE_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer instrumentation" OFF)
option(ISOCLINE_USE_CCACHE "Compile through ccache when ccache is installed" ${ISOCLINE_IS_TOP_LEVEL})
option(
    ISOCLINE_GENERATE_COMPILE_COMMANDS
    "Generate compile_commands.json"
    ${ISOCLINE_IS_TOP_LEVEL}
)

if(ISOCLINE_IS_TOP_LEVEL)
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE
            Release
            CACHE STRING "Build type" FORCE
        )
    endif()
    set_property(
        CACHE CMAKE_BUILD_TYPE
        PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel"
    )
    set(CMAKE_EXPORT_COMPILE_COMMANDS ${ISOCLINE_GENERATE_COMPILE_COMMANDS})

    if(ISOCLINE_USE_CCACHE AND NOT CMAKE_C_COMPILER_LAUNCHER AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
        find_program(ISOCLINE_CCACHE_PROGRAM ccache)
        if(ISOCLINE_CCACHE_PROGRAM)
            set(_isocline_launcher
                "${CMAKE_COMMAND}" -E env
                "CCACHE_BASEDIR=${CMAKE_SOURCE_DIR}"
                "CCACHE_NOHASHDIR=1"
                "CCACHE_SLOPPINESS=pch_defines,time_macros,include_file_ctime,include_file_mtime"
                "${ISOCLINE_CCACHE_PROGRAM}"
            )
            set(CMAKE_C_COMPILER_LAUNCHER "${_isocline_launcher}")
            set(CMAKE_CXX_COMPILER_LAUNCHER "${_isocline_launcher}")
        endif()
    endif()
endif()

find_package(Threads REQUIRED)
include(IsoclineSources)

isocline_collect_sources(
    MIRROR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cjsh-isocline"
    OUT_SOURCES ISOCLINE_SOURCES
    OUT_HEADERS ISOCLINE_HEADERS
    OUT_INTERNAL_INCLUDE_DIRS ISOCLINE_INTERNAL_INCLUDE_DIRS
)

# Stage only public API headers so internal headers never leak into consumer
# include paths during add_subdirectory, FetchContent, or installed builds.
set(ISOCLINE_PUBLIC_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/include")
file(MAKE_DIRECTORY "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/keybinding")
file(
    WRITE "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline.h"
    "/* Public forwarding header for the installed and CMake Isocline library. */\n"
    "#include \"isocline/isocline.h\"\n"
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cjsh-isocline/src/isocline.h"
    "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/isocline.h"
    COPYONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cjsh-isocline/src/keybinding/keybindings.h"
    "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/keybinding/keybindings.h"
    COPYONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cjsh-isocline/src/keybinding/keycodes.h"
    "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/keybinding/keycodes.h"
    COPYONLY
)

add_library(isocline)
add_library(isocline::isocline ALIAS isocline)
if(NOT TARGET cjsh_isocline)
    add_library(cjsh_isocline ALIAS isocline)
endif()

target_sources(isocline PRIVATE ${ISOCLINE_SOURCES} ${ISOCLINE_HEADERS})

include(GNUInstallDirs)
target_include_directories(
    isocline
    PUBLIC
        $<BUILD_INTERFACE:${ISOCLINE_PUBLIC_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${ISOCLINE_INTERNAL_INCLUDE_DIRS}
)

target_compile_features(isocline PUBLIC c_std_11)
target_compile_definitions(
    isocline
    PRIVATE
        "$<$<NOT:$<CONFIG:Debug>>:IC_NO_DEBUG_MSG=1>"
)

if(BUILD_SHARED_LIBS)
    target_link_libraries(isocline PRIVATE Threads::Threads)
else()
    target_link_libraries(isocline PUBLIC Threads::Threads)
endif()

if(ISOCLINE_ENABLE_ASAN)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "ISOCLINE_ENABLE_ASAN requires a Clang or GCC toolchain")
    endif()
    target_compile_options(isocline PUBLIC -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(isocline PUBLIC -fsanitize=address)
endif()

if(ISOCLINE_ENABLE_UBSAN)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "ISOCLINE_ENABLE_UBSAN requires a Clang or GCC toolchain")
    endif()
    target_compile_options(
        isocline
        PUBLIC -fsanitize=undefined -fno-sanitize-recover=undefined
    )
    target_link_options(
        isocline
        PUBLIC -fsanitize=undefined -fno-sanitize-recover=undefined
    )
endif()

set_target_properties(
    isocline
    PROPERTIES
        OUTPUT_NAME isocline
        EXPORT_NAME isocline
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
        POSITION_INDEPENDENT_CODE ON
        VERSION "${PROJECT_VERSION}"
        SOVERSION "${PROJECT_VERSION_MAJOR}"
)

# Header-only target exposing the standalone single-file isocline.h.
add_library(isocline_single_header INTERFACE)
add_library(isocline::single_header ALIAS isocline_single_header)
target_include_directories(
    isocline_single_header
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/isocline/single_header>
)
target_compile_features(isocline_single_header INTERFACE c_std_11)
target_link_libraries(isocline_single_header INTERFACE Threads::Threads)
set_target_properties(isocline_single_header PROPERTIES EXPORT_NAME single_header)

if(ISOCLINE_IS_TOP_LEVEL)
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
endif()

if(ISOCLINE_INSTALL)
    include(CMakePackageConfigHelpers)

    install(
        TARGETS isocline isocline_single_header
        EXPORT isoclineTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )

    install(
        FILES "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline.h"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
    install(
        FILES "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/isocline.h"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/isocline"
    )
    install(
        FILES
            "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/keybinding/keybindings.h"
            "${ISOCLINE_PUBLIC_INCLUDE_DIR}/isocline/keybinding/keycodes.h"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/isocline/keybinding"
    )
    install(
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/isocline.h"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/isocline/single_header"
    )

    install(
        FILES
            "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/isocline"
    )

    set(ISOCLINE_CMAKE_CONFIG_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/isocline")
    install(
        EXPORT isoclineTargets
        FILE isoclineTargets.cmake
        NAMESPACE isocline::
        DESTINATION "${ISOCLINE_CMAKE_CONFIG_DIR}"
    )

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/isoclineConfig.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/isoclineConfig.cmake"
        INSTALL_DESTINATION "${ISOCLINE_CMAKE_CONFIG_DIR}"
    )
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/generated/isoclineConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion
    )
    install(
        FILES
            "${CMAKE_CURRENT_BINARY_DIR}/generated/isoclineConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/generated/isoclineConfigVersion.cmake"
        DESTINATION "${ISOCLINE_CMAKE_CONFIG_DIR}"
    )

    if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
        set(ISOCLINE_PC_PREFIX "${CMAKE_INSTALL_PREFIX}")
        set(ISOCLINE_PC_LIBDIR "${CMAKE_INSTALL_LIBDIR}")
    else()
        file(RELATIVE_PATH _isocline_pc_to_prefix "/${CMAKE_INSTALL_LIBDIR}/pkgconfig" "/")
        string(REGEX REPLACE "/+$" "" _isocline_pc_to_prefix "${_isocline_pc_to_prefix}")
        set(ISOCLINE_PC_PREFIX "\${pcfiledir}/${_isocline_pc_to_prefix}")
        set(ISOCLINE_PC_LIBDIR "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
    endif()
    if(IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
        set(ISOCLINE_PC_INCLUDEDIR "${CMAKE_INSTALL_INCLUDEDIR}")
    else()
        set(ISOCLINE_PC_INCLUDEDIR "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
    endif()

    set(_isocline_thread_flag "")
    if(UNIX)
        set(_isocline_thread_flag " -pthread")
    endif()
    if(BUILD_SHARED_LIBS)
        set(ISOCLINE_PC_LIBS_PUBLIC "")
        set(ISOCLINE_PC_LIBS_PRIVATE "${_isocline_thread_flag}")
    else()
        set(ISOCLINE_PC_LIBS_PUBLIC "${_isocline_thread_flag}")
        set(ISOCLINE_PC_LIBS_PRIVATE "${_isocline_thread_flag}")
    endif()

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/isocline.pc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/isocline.pc"
        @ONLY
    )
    install(
        FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/isocline.pc"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
    )
endif()

if(ISOCLINE_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(ISOCLINE_BUILD_TESTS)
    include(CTest)
    enable_testing()
    add_subdirectory(tests)
endif()
