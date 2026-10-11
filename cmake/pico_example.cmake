# add_pico_example(<target>
#     SOURCES <file>...          source files of the firmware image
#     [LIBS <lib>...]            extra libraries (pico_stdlib is always linked)
#     [STDIO_UART])              route printf() to UART0 (GP0 = TX, GP1 = RX)
#
# Replaces the ~10 copy-pasted lines per target from the original labs.
# Output: build/examples/<dir>/<target>.uf2 (+ .elf, .bin, .hex, .dis, .map)
function(add_pico_example TARGET)
    cmake_parse_arguments(ARG "STDIO_UART" "" "SOURCES;LIBS" ${ARGN})

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "add_pico_example(${TARGET}): SOURCES is required")
    endif()

    add_executable(${TARGET} ${ARG_SOURCES})
    target_link_libraries(${TARGET} pico_stdlib ${ARG_LIBS})

    pico_set_program_name(${TARGET} "${TARGET}")
    pico_set_program_version(${TARGET} "${PROJECT_VERSION}")

    if(ARG_STDIO_UART)
        pico_enable_stdio_uart(${TARGET} 1)
    else()
        pico_enable_stdio_uart(${TARGET} 0)
    endif()
    pico_enable_stdio_usb(${TARGET} 0)

    pico_add_extra_outputs(${TARGET})
endfunction()
