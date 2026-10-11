# TIMER0 alarm 0 interrupt toggles the LED on GP15 every 250 ms
add_pico_example(ex02_timer_irq_sdk       SOURCES sdk.c        LIBS hardware_timer hardware_irq)
add_pico_example(ex02_timer_irq_registers SOURCES registers.c  STDIO_UART)
add_pico_example(ex02_timer_irq_app       SOURCES app.cpp      LIBS rp2350_hal  STRICT)
