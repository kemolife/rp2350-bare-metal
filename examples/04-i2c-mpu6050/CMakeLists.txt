# MPU6050 accelerometer/gyro on i2c0 — SDA = GP16, SCL = GP17, 400 kHz
add_pico_example(ex04_mpu6050_sdk       SOURCES sdk.c        LIBS hardware_i2c  STDIO_UART)
add_pico_example(ex04_mpu6050_registers SOURCES registers.c  LIBS hardware_i2c  STDIO_UART)
add_pico_example(ex04_mpu6050_cpp       SOURCES cpp.cpp      LIBS hardware_i2c  STDIO_UART)
add_pico_example(ex04_mpu6050_app       SOURCES app.cpp      LIBS rp2350_hal  STRICT)   # HAL + device driver, log on UART0
