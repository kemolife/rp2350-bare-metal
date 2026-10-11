# rp2350_hal — register-level C++ drivers written from the RP2350 datasheet.
#
# INTERFACE library (the Pico SDK convention): the sources are compiled into
# every firmware image that links it. This also guarantees that the isr_irqN
# handlers in rp2350_timer.cpp override the SDK weak symbols at link time.
add_library(rp2350_hal INTERFACE)

set(RP2350_HAL_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_checks.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_clocks.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_gpio.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_i2c.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_nvic.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_resets.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_timer.cpp
    ${CMAKE_CURRENT_LIST_DIR}/Src/rp2350_uart.cpp
)
# Visible to add_pico_example(), which turns on strict warnings for these files.
set(RP2350_HAL_SOURCES ${RP2350_HAL_SOURCES} PARENT_SCOPE)

target_sources(rp2350_hal INTERFACE ${RP2350_HAL_SOURCES})
target_include_directories(rp2350_hal INTERFACE ${CMAKE_CURRENT_LIST_DIR}/Inc)

# The only SDK pieces the HAL touches: clock frequencies (rp2350_clocks.cpp)
# and the register headers used by the compile-time checks (rp2350_checks.cpp).
target_link_libraries(rp2350_hal INTERFACE hardware_clocks hardware_structs)
