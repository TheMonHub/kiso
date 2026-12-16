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
)

target_include_directories(KisoCli PRIVATE
        src
)
