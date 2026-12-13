include_guard(GLOBAL)
include(FetchContent)

set(LUAJIT_VERSION "2.1")

FetchContent_Declare(
    luajit
    GIT_REPOSITORY https://github.com/LuaJIT/LuaJIT.git
    GIT_TAG v2.1
    GIT_SHALLOW TRUE
)

FetchContent_GetProperties(luajit)

cmake_policy(SET CMP0169 OLD)
if(NOT luajit_POPULATED)
    FetchContent_Populate(luajit)
endif()

set(LUAJIT_SRC "${luajit_SOURCE_DIR}/src")
set(LUAJIT_INCLUDE_DIR "${LUAJIT_SRC}")

execute_process(
    COMMAND git -C "${luajit_SOURCE_DIR}" log -1 --format=%ct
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

    set(LUAJIT_BUILD
        ${CMAKE_COMMAND} -E chdir "${LUAJIT_SRC}"
        cmd /c msvcbuild.bat static
    )
else()
    find_program(LUAJIT_MAKE NAMES gmake make REQUIRED)

    set(LUAJIT_LIB "${LUAJIT_SRC}/libluajit.a")
    set(LUAJIT_EXEC "${LUAJIT_SRC}/luajit")

    set(LUAJIT_BUILD
        ${CMAKE_COMMAND} -E chdir "${LUAJIT_SRC}"
        "${LUAJIT_MAKE}" BUILDMODE=static
    )
endif()

add_custom_command(
    OUTPUT "${LUAJIT_LIB}" "${LUAJIT_EXEC}"
    COMMAND ${LUAJIT_BUILD}
    WORKING_DIRECTORY "${LUAJIT_SRC}"
    DEPENDS "${luajit_SOURCE_DIR}/.git/HEAD"
    VERBATIM
)

add_custom_target(luajit_build
    DEPENDS "${LUAJIT_LIB}" "${LUAJIT_EXEC}"
)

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

add_executable(LuaJIT::Interpreter IMPORTED GLOBAL)

set_target_properties(LuaJIT::Interpreter PROPERTIES
    IMPORTED_LOCATION "${LUAJIT_EXEC}"
)

add_dependencies(LuaJIT::LuaJIT luajit_build)
add_dependencies(LuaJIT::Interpreter luajit_build)

target_compile_definitions(LuaJIT::LuaJIT INTERFACE
        LUAJIT_VERSION="${LUAJIT_VERSION}"
        LUAJIT_TIMESTAMP="${LUAJIT_TIMESTAMP}"
)

message(STATUS "LuaJIT version: ${LUAJIT_VERSION}")
message(STATUS "LuaJIT timestamp: ${LUAJIT_TIMESTAMP}")
