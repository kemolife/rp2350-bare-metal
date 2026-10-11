#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <stdio.h>
#include <cstdint>

// Hardware config
static constexpr uint I2C_SDA_PIN  = 16;
static constexpr uint I2C_SCL_PIN  = 17;
static constexpr uint I2C_FREQ_HZ  = 400'000;

struct Vec3 {
    int16_t x, y, z;
};

class MPU6050 {
public:
    static constexpr uint8_t DEFAULT_ADDR = 0x68;

    // Register map
    static constexpr uint8_t REG_WHO_AM_I    = 0x75;
    static constexpr uint8_t REG_PWR_MGMT_1  = 0x6B;
    static constexpr uint8_t REG_ACCEL_XOUT  = 0x3B;
    static constexpr uint8_t REG_GYRO_XOUT   = 0x43;

    MPU6050(i2c_inst_t *i2c, uint8_t addr = DEFAULT_ADDR)
        : m_i2c(i2c), m_addr(addr) {}

    bool init() {
        uint8_t who;
        read_reg(REG_WHO_AM_I, &who, 1);
        if (who != DEFAULT_ADDR) return false;
        write_reg(REG_PWR_MGMT_1, 0x00);
        sleep_ms(10);
        return true;
    }

    Vec3 accel() {
        uint8_t raw[6];
        read_reg(REG_ACCEL_XOUT, raw, 6);
        return parse(raw);
    }

    Vec3 gyro() {
        uint8_t raw[6];
        read_reg(REG_GYRO_XOUT, raw, 6);
        return parse(raw);
    }

private:
    i2c_inst_t *m_i2c;
    uint8_t     m_addr;

    void write_reg(uint8_t reg, uint8_t val) {
        uint8_t buf[2] = {reg, val};
        i2c_write_blocking(m_i2c, m_addr, buf, 2, false);
    }

    void read_reg(uint8_t reg, uint8_t *dst, size_t len) {
        i2c_write_blocking(m_i2c, m_addr, &reg, 1, true);
        i2c_read_blocking(m_i2c, m_addr, dst, len, false);
    }

    static Vec3 parse(const uint8_t *raw) {
        return {
            (int16_t)(raw[0] << 8 | raw[1]),
            (int16_t)(raw[2] << 8 | raw[3]),
            (int16_t)(raw[4] << 8 | raw[5]),
        };
    }
};

int main() {
    stdio_init_all();

    i2c_init(i2c0, I2C_FREQ_HZ);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    MPU6050 mpu(i2c0);

    if (!mpu.init()) {
        printf("MPU6050 not found\n");
        while (true) tight_loop_contents();
    }
    printf("MPU6050 OK\n");

    while (true) {
        Vec3 a = mpu.accel();
        Vec3 g = mpu.gyro();
        printf("Accel: X=%6d Y=%6d Z=%6d  Gyro: X=%6d Y=%6d Z=%6d\n",
               a.x, a.y, a.z, g.x, g.y, g.z);
        sleep_ms(100);
    }
}
