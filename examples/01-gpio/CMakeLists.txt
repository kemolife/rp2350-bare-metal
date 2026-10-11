# LED on GP15 follows the button on GP14 (pull-up, active low)
add_pico_example(ex01_gpio_sdk       SOURCES sdk.c)
add_pico_example(ex01_gpio_registers SOURCES registers.c)
add_pico_example(ex01_gpio_driver    SOURCES driver.c  LIBS rp2350_drivers)
