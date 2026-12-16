cmake_minimum_required(VERSION 4.4)

if (DEFINED ENV{TERMUX_VERSION})
    set(TERMUX ON)
else()
    set(TERMUX OFF)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
if(NOT TERMUX)
    set(CMAKE_LINKER_TYPE LLD)
endif()

project(Kiso
        VERSION 1.0.0
        DESCRIPTION "An application framework you can use to make all sorts of software in lua, from games to tools."
        HOMEPAGE_URL https://github.com/TheMonHub/kiso
        LANGUAGES C
)

if(TERMUX)
    if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
        if(DEFINED ENV{PREFIX} AND NOT "$ENV{PREFIX}" STREQUAL "")
            set(CMAKE_INSTALL_PREFIX "$ENV{PREFIX}" CACHE PATH "Install path prefix" FORCE)
        endif()
    endif()
endif()

set(PROJECT_VERSION_TAG "alpha")

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_compile_options(
        $<$<CONFIG:Release,MinSizeRel>:-ffunction-sections>
        $<$<CONFIG:Release,MinSizeRel>:-fdata-sections>
        $<$<CONFIG:Release,MinSizeRel>:-fmerge-all-constants>
)

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL ON)

add_link_options(
        $<$<CONFIG:Release,MinSizeRel>:-Wl,--gc-sections>
        $<$<CONFIG:Release,MinSizeRel>:-s>
)

if(UNIX)
    add_link_options("LINKER:--export-dynamic")
endif()

# --------------------------------------------------
# Get git commit hash and branch
# --------------------------------------------------

find_package(Git QUIET)

if (GIT_FOUND)
    execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_COMMIT_HASH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
    )
    execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse HEAD
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_COMMIT_HASH_LONG
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
    )
    execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse --abbrev-ref HEAD
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE GIT_BRANCH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
    )
endif ()

# --------------------------------------------------
# KISO Dependencies
# --------------------------------------------------

add_subdirectory(_deps/args)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_subdirectory(kiso/shared)
add_subdirectory(kiso/core)
add_subdirectory(kiso/runtime)
add_subdirectory(kiso/cli)
