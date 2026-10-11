// 04-i2c-mpu6050 / app.cpp — bus scan + IMU readout, using only rp2350_hal.
// Wiring: MPU6050 SDA -> GP16, SCL -> GP17, VCC -> 3V3, GND -> GND.
//         Output on UART0: GP0 (TX) -> USB-serial adapter RX, 115200 8N1.
#include <cstdio>

#include "mpu6050.hpp"
#include "rp2350_hal.hpp"

using namespace rp2350;

using i2c::I2c0;
using timer::Timer0;
using uart::Uart0;

namespace {

constexpr std::uint32_t kUartTimeoutUs = 50'000;

/// Minimal printf over our own UART driver (snprintf comes from newlib, not the Pico SDK).
template <typename... Args>
void log(const char* fmt, Args... args) {
    char line[96];
    const int n = std::snprintf(line, sizeof line, fmt, args...);
    if (n > 0) {
        const auto len = static_cast<std::size_t>(n) < sizeof line ? static_cast<std::size_t>(n) : sizeof line - 1;
        (void)Uart0::write(std::string_view{line, len}, kUartTimeoutUs);
    }
}

void bus_scan() {
    log("I2C scan:\r\n");
    for (std::uint8_t addr = 0x08; addr < 0x78; ++addr) {
        if (I2c0::probe(addr, 1'000) == Status::Ok) {
            log("  device at 0x%02X\r\n", addr);
        }
    }
}

} // namespace

int main() {
    if (Timer0::init() != Status::Ok ||
        Uart0::init({.baud = 115'200}, {.tx = 0, .rx = 1}) != Status::Ok ||
        I2c0::init({.speed = i2c::Speed::Fast}, {.sda = 16, .scl = 17}) != Status::Ok) {
        for (;;) {}
    }

    bus_scan();

    const Mpu6050<I2c0> imu{};
    if (const Status s = imu.init(); s != Status::Ok) {
        log("MPU6050 init failed: status %u, abort source 0x%08lX\r\n",
            static_cast<unsigned>(s), static_cast<unsigned long>(I2c0::last_abort_source()));
        for (;;) {}
    }
    log("MPU6050 OK\r\n");

    for (;;) {
        Vec3 a{};
        Vec3 g{};
        if (imu.accel(a) == Status::Ok && imu.gyro(g) == Status::Ok) {
            // Default full scale: +-2 g -> 16384 LSB/g, +-250 dps -> 131 LSB/dps
            log("Accel %6d %6d %6d   Gyro %6d %6d %6d\r\n", a.x, a.y, a.z, g.x, g.y, g.z);
        }
        Timer0::delay_ms(100);
    }
}
