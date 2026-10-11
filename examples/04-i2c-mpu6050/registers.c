#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <hardware/structs/i2c.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define I2C_PORT    i2c0
#define I2C_SDA     16u
#define I2C_SCL     17u
#define MPU6050_ADDR 0x68

// MPU6050 registers
#define REG_PWR_MGMT_1  0x6B
#define REG_WHO_AM_I    0x75
#define REG_ACCEL_XOUT_H 0x3B
#define REG_GYRO_XOUT_H  0x43

static uint32_t i2c_wait_bit(const volatile uint32_t *reg, uint32_t mask) {
    uint32_t timeout = 100000;
    while (!(*reg & mask) && --timeout);
    return timeout > 0;
}

static bool i2c_read_reg(i2c_inst_t *i2c, uint8_t addr, uint8_t *dst, size_t len, bool nostop) {
    i2c_hw_t *hw = i2c_get_hw(i2c);

    hw->enable = 0;
    hw->tar = addr;
    hw->enable = 1;

    if (!i2c_wait_bit(&hw->status, (1u << 2))) return false; // wait TFE=1 (TX FIFO empty)

    for (size_t i = 0; i < len; i++) {
        while (!i2c_wait_bit(&hw->status, (1u << 1)));
        uint32_t cmd = (1u << 8);                       // READ
        if (i == 0)           cmd |= (1u << 10);        // RESTART on first
        if (i == len - 1 && !nostop) cmd |= (1u << 9); // STOP on last
        hw->data_cmd = cmd;

        if (hw->raw_intr_stat & (1u << 6)) {
            (void)hw->clr_tx_abrt;
            return false;
        }
    }

    for (size_t i = 0; i < len; i++) {
        while (!i2c_wait_bit(&hw->status, (1u << 3))) { // wait RFNE=1 (RX FIFO not empty)
            if (hw->raw_intr_stat & (1u << 6)) {
                (void)hw->clr_tx_abrt;
                return false;
            }
        }  
        dst[i] = (uint8_t)hw->data_cmd;
    }

    return true;
}

static bool i2c_write_reg(i2c_inst_t *i2c, uint8_t addr, const uint8_t *src, size_t len, bool nostop) {
    i2c_hw_t *hw = i2c_get_hw(i2c);
    hw->enable = 0;
    hw->tar = addr;
    hw->enable = 1;

    if (!i2c_wait_bit(&hw->status, (1u << 2))) return false;  // wait TFE=1

    for (size_t i = 0; i < len; i++) {
        if (!i2c_wait_bit(&hw->status, (1u << 1))) return false;  // wait TFNF=1
        uint32_t cmd = src[i];
        if (i == len - 1 && !nostop) cmd |= (1u << 9);  // STOP on last
        hw->data_cmd = cmd;
    }
    return true;
}

static void mpu6050_write(uint8_t reg, uint8_t val) {
    uint8_t buf[2] = {reg, val};
    i2c_write_reg(I2C_PORT, MPU6050_ADDR, buf, 2, false);
}

static void mpu6050_read(uint8_t reg, uint8_t *dst, size_t len) {
    i2c_write_reg(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
    i2c_read_reg(I2C_PORT, MPU6050_ADDR, dst, len, false);
}

static bool mpu6050_init(void) {
    uint8_t who;
    mpu6050_read(REG_WHO_AM_I, &who, 1);
    if (who != 0x68) return false;

    // Wake from sleep, use internal 8 MHz oscillator
    mpu6050_write(REG_PWR_MGMT_1, 0x00);
    sleep_ms(10);
    return true;
}

int main(void) {
    stdio_init_all();

    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    if (!mpu6050_init()) {
        printf("MPU6050 not found (WHO_AM_I mismatch)\n");
        while (true) tight_loop_contents();
    }
    printf("MPU6050 OK\n");

    uint8_t raw[6];
    while (true) {
        // Accelerometer: 6 bytes starting at 0x3B
        mpu6050_read(REG_ACCEL_XOUT_H, raw, 6);
        int16_t ax = (int16_t)(raw[0] << 8 | raw[1]);
        int16_t ay = (int16_t)(raw[2] << 8 | raw[3]);
        int16_t az = (int16_t)(raw[4] << 8 | raw[5]);

        // Gyroscope: 6 bytes starting at 0x43
        mpu6050_read(REG_GYRO_XOUT_H, raw, 6);
        int16_t gx = (int16_t)(raw[0] << 8 | raw[1]);
        int16_t gy = (int16_t)(raw[2] << 8 | raw[3]);
        int16_t gz = (int16_t)(raw[4] << 8 | raw[5]);

        // Default full-scale: ±2g → 16384 LSB/g, ±250°/s → 131 LSB/°/s
        printf("Accel: X=%6d Y=%6d Z=%6d  Gyro: X=%6d Y=%6d Z=%6d\n",
               ax, ay, az, gx, gy, gz);

        sleep_ms(100);
    }
}