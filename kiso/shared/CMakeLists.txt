# --------------------------------------------------
# GLFW
# --------------------------------------------------

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
if(TERMUX)
    set(HAVE_MEMFD_CREATE OFF CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)

# --------------------------------------------------
# LuaJIT
# --------------------------------------------------

include(ExternalProject)

set(LUAJIT_PREFIX "${CMAKE_BINARY_DIR}/_deps/luajit")
set(LUAJIT_SRC_DIR "${LUAJIT_PREFIX}/src/luajit_ext")

if(MSVC)
    set(LUAJIT_BUILD_CMD cmd /c msvcbuild.bat static)
    set(LUAJIT_LIB "${LUAJIT_SRC_DIR}/src/lua51.lib")
elseif(MINGW)
    set(LUAJIT_BUILD_CMD make
            "HOST_CC=gcc -m64"
            CROSS=x86_64-w64-mingw32-
            TARGET_SYS=Windows
            BUILDMODE=static
    )
    set(LUAJIT_LIB "${LUAJIT_SRC_DIR}/src/libluajit.a")
else()
    set(LUAJIT_BUILD_CMD make BUILDMODE=static)
    set(LUAJIT_LIB "${LUAJIT_SRC_DIR}/src/libluajit.a")
endif()

ExternalProject_Add(luajit_ext
        GIT_REPOSITORY    https://luajit.org/git/luajit.git
        GIT_TAG           v2.1
        PREFIX            "${LUAJIT_PREFIX}"
        CONFIGURE_COMMAND ""
        BUILD_COMMAND     ${LUAJIT_BUILD_CMD}
        BUILD_IN_SOURCE   1
        INSTALL_COMMAND   ""
        BUILD_BYPRODUCTS  "${LUAJIT_LIB}"
)

add_library(luajit STATIC IMPORTED GLOBAL)

file(MAKE_DIRECTORY "${LUAJIT_SRC_DIR}/src")

set_target_properties(luajit PROPERTIES
        IMPORTED_LOCATION "${LUAJIT_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_SRC_DIR}/src"
)
add_dependencies(luajit luajit_ext)

set(LuaJIT_VERSION "2.1")

execute_process(
        COMMAND git -C "${LUAJIT_SRC_DIR}" log -1 --format=%ct
        OUTPUT_VARIABLE LuaJIT_TIMESTAMP
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GIT_RESULT
)

if(NOT GIT_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not determine LuaJIT timestamp")
endif()

message(STATUS "LuaJIT version: ${LuaJIT_VERSION}")
message(STATUS "LuaJIT timestamp: ${LuaJIT_TIMESTAMP}")

# --------------------------------------------------
# LibArchive
# --------------------------------------------------

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

set(ENABLE_TAR OFF CACHE BOOL "" FORCE)
set(ENABLE_CPIO OFF CACHE BOOL "" FORCE)
set(ENABLE_CAT OFF CACHE BOOL "" FORCE)
set(ENABLE_UNZIP OFF CACHE BOOL "" FORCE)

set(ENABLE_TEST OFF CACHE BOOL "" FORCE)
set(ENABLE_COVERAGE OFF CACHE BOOL "" FORCE)
set(ENABLE_CLANG_TIDY OFF CACHE BOOL "" FORCE)

set(ENABLE_ZLIB OFF CACHE BOOL "" FORCE)
set(ENABLE_BZip2 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZMA OFF CACHE BOOL "" FORCE)
set(ENABLE_LZ4 OFF CACHE BOOL "" FORCE)
set(ENABLE_LZO OFF CACHE BOOL "" FORCE)
set(ENABLE_ZSTD OFF CACHE BOOL "" FORCE)

set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_MBEDTLS OFF CACHE BOOL "" FORCE)
set(ENABLE_NETTLE OFF CACHE BOOL "" FORCE)
set(ENABLE_LIBB2 OFF CACHE BOOL "" FORCE)
set(ENABLE_MD OFF CACHE BOOL "" FORCE)
set(ENABLE_CNG OFF CACHE BOOL "" FORCE)

set(ENABLE_LIBXML2 OFF CACHE BOOL "" FORCE)
set(ENABLE_BSDXML OFF CACHE BOOL "" FORCE)
set(ENABLE_EXPAT OFF CACHE BOOL "" FORCE)
set(ENABLE_WIN32_XMLLITE OFF CACHE BOOL "" FORCE)

set(ENABLE_PCREPOSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_PCRE2POSIX OFF CACHE BOOL "" FORCE)
set(ENABLE_XATTR OFF CACHE BOOL "" FORCE)
set(ENABLE_ACL OFF CACHE BOOL "" FORCE)
set(ENABLE_ICONV OFF CACHE BOOL "" FORCE)

if (TERMUX)
set(HAVE_CLOSE_RANGE 0 CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
        libarchive
        GIT_REPOSITORY https://github.com/libarchive/libarchive.git
        GIT_TAG        v3.8.11
)
FetchContent_MakeAvailable(libarchive)

# --------------------------------------------------
# LibYAML
# --------------------------------------------------

# Prevent the declaration of install() in libyaml's CMakeLists.txt
FetchContent_Declare(
        libyaml
        GIT_REPOSITORY https://github.com/yaml/libyaml.git
        GIT_TAG 0.2.7

        PATCH_COMMAND
        bash -c
        "git apply --check '${CMAKE_CURRENT_SOURCE_DIR}/libyaml-no-install.patch' &&
         git apply '${CMAKE_CURRENT_SOURCE_DIR}/libyaml-no-install.patch' ||
         git apply --reverse --check '${CMAKE_SOURCE_DIR}/libyaml-no-install.patch'"
)

FetchContent_MakeAvailable(libyaml)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_library(KisoShared STATIC
        src/glfw/glfw_callbacks.c
        include/kiso/glfw/glfw_callbacks.h
        include/kiso/common.h
        include/kiso/graphics_api.h
        include/kiso/version.h
        src/error.c
        include/kiso/error.h
        src/math.c
        include/kiso/math.h
        src/time.c
        include/kiso/time.h
        include/kiso/kaf.h
        include/kiso/yaml_conf_parser.h
        src/verify.c
        include/kiso/verify.h
        src/pack.c
        include/kiso/pack.h
        src/common.c
        src/clua.c
        include/kiso/clua.h
)

target_include_directories(KisoShared PUBLIC
        include
)

target_link_libraries(KisoShared PUBLIC
        archive_static
        luajit
        yaml
        glfw
        logger-c
)

target_compile_options(KisoShared PUBLIC
        "-fmacro-prefix-map=${PROJECT_SOURCE_DIR}/kiso=kiso"
)

target_compile_definitions(KisoShared PUBLIC
        PROJECT_VERSION_STRING="${CMAKE_PROJECT_VERSION_MAJOR}.${CMAKE_PROJECT_VERSION_MINOR}.${CMAKE_PROJECT_VERSION_PATCH}"
        PROJECT_VERSION_MAJOR=${CMAKE_PROJECT_VERSION_MAJOR}
        PROJECT_VERSION_MINOR=${CMAKE_PROJECT_VERSION_MINOR}
        PROJECT_VERSION_PATCH=${CMAKE_PROJECT_VERSION_PATCH}
)

file(GENERATE
        OUTPUT "${PROJECT_BINARY_DIR}/$<CONFIG>/KisoCli-links.txt"
        CONTENT
        "$<TARGET_PROPERTY:KisoCli,LINK_LIBRARIES>\n"
)

if(NOT WIN32)
    target_compile_definitions(KisoShared PUBLIC _POSIX_C_SOURCE=200809L _XOPEN_SOURCE=700)
endif()

if (GIT_COMMIT_HASH)
    message(STATUS "Git short commit: ${GIT_COMMIT_HASH}")
    target_compile_definitions(KisoShared PUBLIC
            PROJECT_GIT_COMMIT_HASH="${GIT_COMMIT_HASH}"
    )
else ()
    message(WARNING "Could not get Git short commit hash")
endif ()

if (GIT_COMMIT_HASH_LONG)
    message(STATUS "Git commit: ${GIT_COMMIT_HASH_LONG}")
    target_compile_definitions(KisoShared PUBLIC
            PROJECT_GIT_COMMIT_HASH_LONG="${GIT_COMMIT_HASH_LONG}"
    )
else ()
    message(WARNING "Could not get Git commit hash")
endif ()

if (GIT_BRANCH)
    message(STATUS "Git branch: ${GIT_BRANCH}")
    target_compile_definitions(KisoShared PUBLIC
            PROJECT_GIT_BRANCH="${GIT_BRANCH}"
    )
else ()
    message(WARNING "Could not Get git branch")
endif ()

target_compile_definitions(KisoShared PUBLIC
        LUAJIT_VERSION="${LuaJIT_VERSION}"
)
target_compile_definitions(KisoShared PUBLIC
        LUAJIT_TIMESTAMP="${LuaJIT_TIMESTAMP}"
)

file(GLOB_RECURSE EMBED_FILES
        "../embed/*"
)

foreach (EMBED IN LISTS EMBED_FILES)
    file(RELATIVE_PATH RELATIVE_PATH
            "${CMAKE_CURRENT_SOURCE_DIR}/../embed"
            "${EMBED}"
    )

    set(EMBED_OUT "${PROJECT_BINARY_DIR}/embed/${RELATIVE_PATH}")

    get_filename_component(OUTPUT_DIR "${EMBED_OUT}" DIRECTORY)
    get_filename_component(EMBED_EXT "${EMBED}" EXT)

    if(EMBED_EXT STREQUAL ".lua")
        add_custom_command(
                OUTPUT "${EMBED_OUT}c"
                COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}"
                COMMAND luajit -b "${EMBED}" "${EMBED_OUT}c"
                DEPENDS "${EMBED}"
        )
        list(APPEND EMBED_OUT_FILES "${EMBED_OUT}c")
    endif()

    add_custom_command(
            OUTPUT "${EMBED_OUT}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${OUTPUT_DIR}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EMBED}" "${EMBED_OUT}"
            DEPENDS "${EMBED}"
    )
    list(APPEND EMBED_OUT_FILES "${EMBED_OUT}")
endforeach()

add_custom_target(
        KisoEmbed
        DEPENDS ${EMBED_OUT_FILES}
)

add_dependencies(KisoGeneratedFiles KisoEmbed)
add_dependencies(KisoShared KisoEmbed)

target_compile_options(KisoShared PUBLIC
        --embed-dir=${PROJECT_BINARY_DIR}/embed
)
