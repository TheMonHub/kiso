add_executable(KisoCli
        src/main.c
        src/new_cmd_callback.h
        src/run_cmd_callback.h
        src/pack_cmd_callback.h
        src/build_cmd_callback.h
)

set_target_properties(KisoCli PROPERTIES OUTPUT_NAME "kiso")

set(EMBED_DIR "${PROJECT_BINARY_DIR}/embed")
set(EMBED_RUNTIME "${EMBED_DIR}/kiso_runtime")

add_custom_command(
        OUTPUT "${EMBED_RUNTIME}"
        COMMAND ${CMAKE_COMMAND} -E make_directory
        "${EMBED_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:KisoRuntime>"
        "${EMBED_RUNTIME}"
        DEPENDS KisoRuntime
        VERBATIM
)

add_custom_target(KisoRuntimeEmbed
        DEPENDS "${EMBED_RUNTIME}"
)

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
