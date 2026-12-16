add_executable(KisoRuntime
        src/main.c
)

target_link_libraries(KisoRuntime PRIVATE
        KisoCore
)

target_include_directories(KisoRuntime PRIVATE
        src
)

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