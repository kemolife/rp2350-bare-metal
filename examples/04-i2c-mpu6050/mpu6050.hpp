// mpu6050.hpp — MPU6050 device driver on top of the rp2350_hal I2C bus driver.
//
// Two layers, like a repository on top of a DB connection in PHP:
//   - bus driver   (rp2350::i2c::I2c<>) knows HOW to move bytes on the wire
//   - device driver (Mpu6050<Bus>)      knows WHAT the bytes mean for this chip
// The bus is a template parameter, so the same class works on I2c0 or I2c1,
// and a fake bus can be plugged in for host-side unit tests later.
#pragma once

#include <array>

#include "rp2350_hal.hpp"

struct Vec3 {
    std::int16_t x, y, z;
};

template <typename Bus>
class Mpu6050 {
public:
    static constexpr std::uint8_t kDefaultAddr = 0x68;   // AD0 low

    explicit constexpr Mpu6050(std::uint8_t addr = kDefaultAddr) : addr_{addr} {}

    /// Check WHO_AM_I and wake the chip from sleep.
    [[nodiscard]] rp2350::Status init() const {
        std::uint8_t who = 0;
        if (const auto s = Bus::read_regs(addr_, kRegWhoAmI, {&who, 1}, kTimeoutUs); s != rp2350::Status::Ok) {
            return s;
        }
        if (who != kWhoAmIValue) {
            return rp2350::Status::Error;
        }
        return Bus::write_reg(addr_, kRegPwrMgmt1, 0x00, kTimeoutUs);   // clear SLEEP, internal 8 MHz osc
    }

    [[nodiscard]] rp2350::Status accel(Vec3& out) const { return read_vec3(kRegAccelXoutH, out); }
    [[nodiscard]] rp2350::Status gyro(Vec3& out) const  { return read_vec3(kRegGyroXoutH, out); }

private:
    static constexpr std::uint8_t  kRegPwrMgmt1   = 0x6B;
    static constexpr std::uint8_t  kRegWhoAmI     = 0x75;
    static constexpr std::uint8_t  kRegAccelXoutH = 0x3B;
    static constexpr std::uint8_t  kRegGyroXoutH  = 0x43;
    static constexpr std::uint8_t  kWhoAmIValue   = 0x68;
    static constexpr std::uint32_t kTimeoutUs     = 2'000;

    [[nodiscard]] rp2350::Status read_vec3(std::uint8_t reg, Vec3& out) const {
        std::array<std::uint8_t, 6> raw{};
        if (const auto s = Bus::read_regs(addr_, reg, raw, kTimeoutUs); s != rp2350::Status::Ok) {
            return s;
        }
        out = {be16(raw[0], raw[1]), be16(raw[2], raw[3]), be16(raw[4], raw[5])};
        return rp2350::Status::Ok;
    }

    /// The MPU6050 sends the high byte first (big-endian).
    [[nodiscard]] static constexpr std::int16_t be16(std::uint8_t hi, std::uint8_t lo) {
        return static_cast<std::int16_t>(static_cast<std::uint16_t>(hi << 8 | lo));
    }

    std::uint8_t addr_;
};
