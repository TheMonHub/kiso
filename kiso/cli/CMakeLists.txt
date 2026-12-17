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
         git apply --reverse --check '${CMAKE_CURRENT_SOURCE_DIR}/libyaml-no-install.patch'"
)

set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(libyaml)

# --------------------------------------------------
# KISO
# --------------------------------------------------

add_executable(KisoCli
        src/main.c
        src/new_cmd_callback.h
        src/run_cmd_callback.h
        src/pack_cmd_callback.h
        src/build_cmd_callback.h
        src/pack.c
        src/pack.h
        src/yaml_conf_parser.c
        src/yaml_conf_parser.h
        src/hook.c
        src/hook.h
        src/update_cmd_callback.h
)

set_target_properties(KisoCli PROPERTIES OUTPUT_NAME "kiso")

add_dependencies(KisoCli KisoRuntimeEmbed)

include(GNUInstallDirs)
install(TARGETS KisoCli
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

target_link_libraries(KisoCli PRIVATE
        KisoCore
        args
        yaml
)

target_include_directories(KisoCli PRIVATE
        src
)
