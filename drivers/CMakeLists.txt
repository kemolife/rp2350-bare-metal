# Register-level drivers written from the RP2350 datasheet — no SDK hardware_* calls.
add_library(rp2350_drivers STATIC
    src/gpio.c
)
target_include_directories(rp2350_drivers PUBLIC include)
