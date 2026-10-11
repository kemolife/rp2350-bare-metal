# rp2350-bare-metal — C++20 bare-metal HAL for the RP2350, plus examples at three abstraction levels
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.0)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in the Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(rp2350_bare_metal VERSION 0.1.0 LANGUAGES C CXX ASM)

pico_sdk_init()

include(cmake/pico_example.cmake)

add_subdirectory(drivers)
add_subdirectory(examples/01-gpio)
add_subdirectory(examples/02-timer-irq)
add_subdirectory(examples/03-uart)
add_subdirectory(examples/04-i2c-mpu6050)
