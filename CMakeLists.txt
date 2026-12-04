cmake_minimum_required(VERSION 4.4)
project(Kiso
        VERSION 0.1.0
        DESCRIPTION "A desktop framework you can use to make all sorts of software in embed, from games to tools."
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
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")

if(WIN32)
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a .lib)
else()
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a)
endif()

if(UNIX)
    add_compile_definitions(
            _POSIX_C_SOURCE=200809L
    )
endif()

if (RUN_CLANG_TIDY)
    string(JOIN ","
            CLANG_TIDY_CHECKS
            bugprone-*
            performance-*
            clang-analyzer-*
            cert-*
            modernize-use-nodiscard
            -clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling
            -clang-diagnostic-unknown-attributes
            -bugprone-easily-swappable-parameters
            -bugprone-signed-bitwise
            -cert-err33-c
    )

    set(CLANG_TIDY_EXTRA_ARGS "")
    if (MINGW)
        list(APPEND CLANG_TIDY_EXTRA_ARGS
                "--extra-arg=--target=x86_64-w64-mingw32"
                "--extra-arg=--sysroot=/usr/x86_64-w64-mingw32"
        )
    endif ()

    set(CMAKE_C_CLANG_TIDY
            clang-tidy
            --format-style=file
            "--header-filter=${PROJECT_SOURCE_DIR}/kiso/.*"
            "--checks=${CLANG_TIDY_CHECKS}"
            --warnings-as-errors=*
            ${CLANG_TIDY_EXTRA_ARGS}
    )
else ()
    set(CMAKE_C_CLANG_TIDY "")
endif ()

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
# MACROS
# --------------------------------------------------

macro(pkg_check_modules_static PREFIX)
    pkg_check_modules(${PREFIX} REQUIRED ${ARGN})
    if(${PREFIX}_FOUND AND NOT TARGET PkgConfig::${PREFIX}_STATIC)
        set(_static_libs ${${PREFIX}_STATIC_LINK_LIBRARIES})
        if(NOT _static_libs)
            message(STATUS
                    "${PREFIX}: STATIC_LINK_LIBRARIES is empty, "
                    "trying find_library()"
            )
            foreach(_lib IN LISTS ${PREFIX}_LIBRARIES)
                set(_find_lib_name "${_lib}")
                if(DEFINED ${PREFIX}_${_lib}_OVERRIDE)
                    set(_find_lib_name "${${PREFIX}_${_lib}_OVERRIDE}")
                endif()
                unset(_found_lib CACHE)
                unset(_found_lib)
                find_library(_found_lib
                        REQUIRED
                        NAMES ${_find_lib_name}
                        HINTS ${${PREFIX}_LIBRARY_DIRS}
                )
                list(APPEND _static_libs "${_found_lib}")
            endforeach()
        endif()

        add_library(PkgConfig::${PREFIX}_STATIC INTERFACE IMPORTED)
        target_include_directories(PkgConfig::${PREFIX}_STATIC INTERFACE
                ${${PREFIX}_INCLUDE_DIRS}
        )
        target_compile_options(PkgConfig::${PREFIX}_STATIC INTERFACE
                ${${PREFIX}_CFLAGS_OTHER}
        )
        target_link_libraries(PkgConfig::${PREFIX}_STATIC INTERFACE
                ${_static_libs}
        )
        target_link_options(PkgConfig::${PREFIX}_STATIC INTERFACE
                ${${PREFIX}_STATIC_LDFLAGS_OTHER}
        )
    endif()
endmacro()

# --------------------------------------------------
# KISO Dependencies
# --------------------------------------------------

add_subdirectory(logger)
add_subdirectory(args)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_subdirectory(kiso/shared)
# add_subdirectory(kiso/vulkan)
add_subdirectory(kiso/core)
add_subdirectory(kiso/cli)