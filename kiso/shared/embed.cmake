include_guard(GLOBAL)

function(kiso_add_embed)
    cmake_parse_arguments(ARG "" "TARGET;EMBED_DIR;OUTPUT_DIR" "" ${ARGN})

    if(NOT ARG_TARGET OR NOT ARG_EMBED_DIR OR NOT ARG_OUTPUT_DIR)
        message(FATAL_ERROR "kiso_add_embed requires TARGET, EMBED_DIR and OUTPUT_DIR")
    endif()

    file(GLOB_RECURSE FILES CONFIGURE_DEPENDS
            "${ARG_EMBED_DIR}/*"
    )

    message(STATUS "Embed directory: ${ARG_EMBED_DIR}")
    message(STATUS "Found embed files: ${FILES}")

    set(OUTPUTS)

    foreach(FILE IN LISTS FILES)
        if(IS_DIRECTORY "${FILE}")
            continue()
        endif()

        file(RELATIVE_PATH RELATIVE
                "${ARG_EMBED_DIR}" "${FILE}"
        )

        set(OUTPUT "${ARG_OUTPUT_DIR}/${RELATIVE}")
        get_filename_component(DIR "${OUTPUT}" DIRECTORY)
        get_filename_component(EXT "${FILE}" EXT)

        if(EXT STREQUAL ".lua")
            set(BYTECODE "${OUTPUT}c")

            add_custom_command(
                    OUTPUT "${BYTECODE}"
                    COMMAND "${CMAKE_COMMAND}" -E make_directory "${DIR}"
                    COMMAND "${CMAKE_COMMAND}" -E env
                    "LUA_PATH=${LUAJIT_HOST_SRC}/?.lua;${LUAJIT_HOST_SRC}/?/init.lua;;"
                    "$<TARGET_FILE:LuaJIT::HostInterpreter>"
                    -b "${FILE}" "${BYTECODE}"
                    DEPENDS "${FILE}" luajit_host_build
                    VERBATIM
            )

            list(APPEND OUTPUTS "${BYTECODE}")
        endif()

        add_custom_command(
                OUTPUT "${OUTPUT}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${DIR}"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${FILE}" "${OUTPUT}"
                DEPENDS "${FILE}"
                VERBATIM
        )

        list(APPEND OUTPUTS "${OUTPUT}")
    endforeach()

    add_custom_target(${ARG_TARGET} DEPENDS ${OUTPUTS})
    add_dependencies(${ARG_TARGET} luajit_build)
endfunction()