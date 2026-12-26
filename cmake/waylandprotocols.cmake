
function(add_wayland_protocol TARGET XML_FILE)

    if(NOT EXISTS "${XML_FILE}")
        message(FATAL_ERROR
            "Wayland protocol XML not found: ${XML_FILE}"
        )
    endif()

    get_filename_component(
        PROTOCOL_NAME
        "${XML_FILE}"
        NAME_WE
    )

    set(GENERATED_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/generated/wayland"
    )

    file(MAKE_DIRECTORY "${GENERATED_DIR}")

    set(PROTOCOL_HEADER
        "${GENERATED_DIR}/${PROTOCOL_NAME}-client-protocol.h"
    )

    set(PROTOCOL_SOURCE
        "${GENERATED_DIR}/${PROTOCOL_NAME}-protocol.c"
    )

    add_custom_command(
        OUTPUT
            "${PROTOCOL_HEADER}"
            "${PROTOCOL_SOURCE}"

        COMMAND
            "${WAYLAND_SCANNER}"
            client-header
            "${XML_FILE}"
            "${PROTOCOL_HEADER}"

        COMMAND
            "${WAYLAND_SCANNER}"
            private-code
            "${XML_FILE}"
            "${PROTOCOL_SOURCE}"

        DEPENDS
            "${XML_FILE}"

        COMMENT
            "Generating Wayland protocol: ${PROTOCOL_NAME}"

        VERBATIM
    )

    set_source_files_properties(
        "${PROTOCOL_HEADER}"
        PROPERTIES
        GENERATED TRUE
        HEADER_FILE_ONLY TRUE
    )

    target_sources(${TARGET} PRIVATE
        "${PROTOCOL_HEADER}"
        "${PROTOCOL_SOURCE}"
    )

    target_include_directories(${TARGET} PRIVATE
        "${GENERATED_DIR}"
    )

endfunction()
