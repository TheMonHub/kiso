include_guard(GLOBAL)
include(FetchContent)

set(LUAJIT_VERSION "2.1")

FetchContent_Declare(
        luajit_target
        GIT_REPOSITORY https://github.com/LuaJIT/LuaJIT.git
        GIT_TAG v2.1
        GIT_SHALLOW TRUE
)

cmake_policy(SET CMP0169 OLD)

FetchContent_GetProperties(luajit_target)
if(NOT luajit_target_POPULATED)
    FetchContent_Populate(luajit_target)
endif()

set(LUAJIT_SRC "${luajit_target_SOURCE_DIR}/src")
set(LUAJIT_INCLUDE_DIR "${LUAJIT_SRC}")

if(CMAKE_CROSSCOMPILING AND NOT MSVC)
    FetchContent_Declare(
            luajit_host
            GIT_REPOSITORY https://github.com/LuaJIT/LuaJIT.git
            GIT_TAG v2.1
            GIT_SHALLOW TRUE
    )
    FetchContent_GetProperties(luajit_host)
    if(NOT luajit_host_POPULATED)
        FetchContent_Populate(luajit_host)
    endif()
    set(LUAJIT_HOST_SRC "${luajit_host_SOURCE_DIR}/src")
else()
    set(LUAJIT_HOST_SRC "${luajit_target_SOURCE_DIR}/src")
endif()

execute_process(
        COMMAND git -C "${luajit_target_SOURCE_DIR}" log -1 --format=%ct
        OUTPUT_VARIABLE LUAJIT_TIMESTAMP
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GIT_RESULT
)

if(NOT GIT_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to get LuaJIT Git timestamp")
endif()

if(MSVC)
    set(LUAJIT_LIB "${LUAJIT_SRC}/lua51.lib")
    set(LUAJIT_EXEC "${LUAJIT_SRC}/luajit.exe")

    set(LUAJIT_BUILD_COMMAND
            cmd /c msvcbuild.bat static
    )
else()
    find_program(LUAJIT_MAKE NAMES gmake make REQUIRED)

    set(LUAJIT_LIB "${LUAJIT_SRC}/libluajit.a")
    set(LUAJIT_EXEC "${LUAJIT_SRC}/luajit")

    if(CMAKE_CROSSCOMPILING AND WIN32)
        set(LUAJIT_BUILD_ARGS
                BUILDMODE=static
                HOST_CC=cc
                CROSS=x86_64-w64-mingw32-
                TARGET_SYS=Windows
        )
    else()
        set(LUAJIT_BUILD_ARGS
                BUILDMODE=static
        )
    endif()

    set(LUAJIT_BUILD_COMMAND
            "${LUAJIT_MAKE}"
            ${LUAJIT_BUILD_ARGS}
    )
endif()

add_custom_command(
        OUTPUT
        "${LUAJIT_LIB}"
        "${LUAJIT_EXEC}"
        COMMAND ${LUAJIT_BUILD_COMMAND}
        WORKING_DIRECTORY "${LUAJIT_SRC}"
        DEPENDS
        "${luajit_target_SOURCE_DIR}/.git/HEAD"
        VERBATIM
)

add_custom_target(luajit_build
        DEPENDS
        "${LUAJIT_LIB}"
        "${LUAJIT_EXEC}"
)

if(NOT CMAKE_CROSSCOMPILING OR MSVC)
    set(LUAJIT_HOST_EXEC "${LUAJIT_EXEC}")

    add_custom_target(luajit_host_build)
    add_dependencies(luajit_host_build luajit_build)
else()
    set(LUAJIT_HOST_EXEC "${LUAJIT_HOST_SRC}/luajit")
    add_custom_command(
            OUTPUT
            "${LUAJIT_HOST_SRC}/libluajit.a"
            "${LUAJIT_HOST_EXEC}"
            COMMAND
            "${LUAJIT_MAKE}"
            BUILDMODE=static
            WORKING_DIRECTORY "${LUAJIT_HOST_SRC}"
            DEPENDS
            "${luajit_host_SOURCE_DIR}/.git/HEAD"
            VERBATIM
    )
    add_custom_target(luajit_host_build
            DEPENDS
            "${LUAJIT_HOST_SRC}/libluajit.a"
            "${LUAJIT_HOST_EXEC}"
    )
endif()

add_library(LuaJIT::LuaJIT STATIC IMPORTED GLOBAL)

set_target_properties(LuaJIT::LuaJIT PROPERTIES
        IMPORTED_LOCATION "${LUAJIT_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_INCLUDE_DIR}"
)

if(UNIX)
    set_property(TARGET LuaJIT::LuaJIT PROPERTY
            INTERFACE_LINK_LIBRARIES m
    )
endif()

add_dependencies(LuaJIT::LuaJIT luajit_build)

target_compile_definitions(LuaJIT::LuaJIT INTERFACE
        LUAJIT_VERSION="${LUAJIT_VERSION}"
        LUAJIT_TIMESTAMP="${LUAJIT_TIMESTAMP}"
)

add_executable(LuaJIT::Interpreter IMPORTED GLOBAL)

set_target_properties(LuaJIT::Interpreter PROPERTIES
        IMPORTED_LOCATION "${LUAJIT_EXEC}"
)

add_dependencies(LuaJIT::Interpreter luajit_build)

add_executable(LuaJIT::HostInterpreter IMPORTED GLOBAL)

set_target_properties(LuaJIT::HostInterpreter PROPERTIES
        IMPORTED_LOCATION "${LUAJIT_HOST_EXEC}"
)

add_dependencies(LuaJIT::HostInterpreter
        luajit_host_build
)

message(STATUS "LuaJIT version: ${LUAJIT_VERSION}")
message(STATUS "LuaJIT timestamp: ${LUAJIT_TIMESTAMP}")