# LED on GP15 follows the button on GP14 (pull-up, active low)
add_pico_example(ex01_gpio_sdk       SOURCES sdk.c)                                # Pico SDK
add_pico_example(ex01_gpio_registers SOURCES registers.c)                          # raw registers (first attempt)
add_pico_example(ex01_gpio_app       SOURCES app.cpp  LIBS rp2350_hal  STRICT)     # own C++ HAL
