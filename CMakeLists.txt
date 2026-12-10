cmake_minimum_required(VERSION 4.4)

if (DEFINED ENV{TERMUX_VERSION})
    set(TERMUX ON)
else()
    set(TERMUX OFF)
endif()

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
if (TERMUX)

else()
    set(CMAKE_LINKER_TYPE LLD)
endif()

project(Kiso
        VERSION 0.1.0
        DESCRIPTION "A desktop framework you can use to make all sorts of software in lua, from games to tools."
        HOMEPAGE_URL https://github.com/TheMonHub/kiso
        LANGUAGES C
)

find_program(CLANG_TIDY_EXE NAMES clang-tidy)
if (CLANG_TIDY_EXE)
    option(RUN_CLANG_TIDY "Run clang-tidy linter" ON)
else ()
    option(RUN_CLANG_TIDY "Run clang-tidy linter" OFF)
endif ()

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

find_package(PkgConfig REQUIRED)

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

add_subdirectory(_deps/logger)
add_subdirectory(_deps/args)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_custom_target(KisoGeneratedFiles)
add_subdirectory(kiso/shared)
# add_subdirectory(kiso/vulkan)
add_subdirectory(kiso/core)
add_subdirectory(kiso/cli)
