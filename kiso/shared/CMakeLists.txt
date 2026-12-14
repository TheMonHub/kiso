include(lua_jit.cmake)
include(embed.cmake)

kiso_add_embed(
    TARGET KisoEmbed
    EMBED_DIR "${PROJECT_SOURCE_DIR}/kiso/embed"
    OUTPUT_DIR "${PROJECT_BINARY_DIR}/embed"
)

# --------------------------------------------------
# Miniz
# --------------------------------------------------

include(FetchContent)

FetchContent_Declare(
        miniz
        GIT_REPOSITORY https://github.com/richgel999/miniz.git
        GIT_TAG        3.1.2
        GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(miniz)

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

set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(libyaml)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_library(KisoShared STATIC
        include/kiso/common.h
        include/kiso/version.h
        src/math.c
        include/kiso/math.h
        src/time.c
        include/kiso/time.h
        include/kiso/kaf.h
        include/kiso/yaml_conf_parser.h
        src/verify.c
        include/kiso/verify.h
        src/kaf.c
        src/common.c
        src/clua.c
        include/kiso/clua.h
        include/kiso/osal.h
        src/yaml_conf_parser.c
        src/osal.c
        include/kiso/kiso_magic.h
        include/kiso/runtime_footer.h
)

target_include_directories(KisoShared PUBLIC
        include
)

target_link_libraries(KisoShared PUBLIC
        miniz
        LuaJIT::LuaJIT
        yaml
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

if(DEFINED PROJECT_VERSION_TAG)
    target_compile_definitions(KisoShared PUBLIC
            PROJECT_VERSION_TAG="${PROJECT_VERSION_TAG}"
    )
endif()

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

add_dependencies(KisoShared KisoEmbed)

target_compile_options(KisoShared PUBLIC
        --embed-dir=${PROJECT_BINARY_DIR}/embed
)
