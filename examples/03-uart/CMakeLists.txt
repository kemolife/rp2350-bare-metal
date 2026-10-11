# sdk.c: uart1 on GP4/GP5 + printf on uart0.  registers.c: PL011 UART0 from registers.
# app.cpp: UART0 echo through the C++ HAL (no STDIO_UART: the SDK must not touch UART0).
add_pico_example(ex03_uart_sdk       SOURCES sdk.c        LIBS hardware_uart  STDIO_UART)
add_pico_example(ex03_uart_registers SOURCES registers.c  LIBS hardware_clocks)
add_pico_example(ex03_uart_app       SOURCES app.cpp      LIBS rp2350_hal  STRICT)
