# sdk.c: uart1 on GP4/GP5 + printf on uart0.  registers.c: PL011 UART0 from registers only.
add_pico_example(ex03_uart_sdk       SOURCES sdk.c        LIBS hardware_uart  STDIO_UART)
add_pico_example(ex03_uart_registers SOURCES registers.c  LIBS hardware_clocks)
