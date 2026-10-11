/**
 * @file    rp2350_i2c.hpp
 * @brief   I2C controller (master) driver — datasheet §12.2 (Synopsys DW_apb_i2c).
 *
 *     using rp2350::i2c::I2c0;
 *     (void)I2c0::init({.speed = Speed::Fast}, {.sda = 16, .scl = 17});
 *
 *     std::uint8_t who = 0;
 *     if (I2c0::read_regs(0x68, 0x75, {&who, 1}, 1'000) == Status::Ok) { ... }
 *
 * Errors are explicit: Nack (no device / register refused), Timeout (bus stuck,
 * SDA held low), Error (arbitration lost etc.; see last_abort_source()).
 */
#pragma once

#include <span>

#include "rp2350.hpp"

namespace rp2350::i2c {

enum class Instance : std::uint8_t { I2c0 = 0, I2c1 = 1 };

enum class Speed : std::uint32_t {
    Standard = 100'000,
    Fast     = 400'000,
    FastPlus = 1'000'000,
};

/// What to do at the end of a transfer.
enum class End : std::uint8_t {
    Stop,       ///< release the bus (normal)
    Restart,    ///< keep the bus; the next transfer starts with a repeated START
};

struct Config {
    Speed speed             = Speed::Fast;
    bool  internal_pullups  = true;   ///< ~50 kOhm, weak: fine on a breadboard, add 4.7k for real use
};

/// GPIO numbers. Valid pairs: §1.2.3 "GPIO Functions (Bank 0)", column I2C.
struct Pins {
    std::uint32_t sda;
    std::uint32_t scl;
};

namespace detail {
[[nodiscard]] Status init(Instance i, const Config& cfg, const Pins& pins);
[[nodiscard]] Status write(Instance i, std::uint8_t addr, std::span<const std::uint8_t> data, End end,
                           std::uint32_t timeout_us);
[[nodiscard]] Status read(Instance i, std::uint8_t addr, std::span<std::uint8_t> data, End end,
                          std::uint32_t timeout_us);
[[nodiscard]] std::uint32_t last_abort_source(Instance i);
} // namespace detail

template <Instance I>
class I2c {
public:
    I2c() = delete;

    [[nodiscard]] static Status init(const Config& cfg, const Pins& pins) { return detail::init(I, cfg, pins); }

    [[nodiscard]] static Status write(std::uint8_t addr, std::span<const std::uint8_t> data,
                                      End end, std::uint32_t timeout_us) {
        return detail::write(I, addr, data, end, timeout_us);
    }
    [[nodiscard]] static Status read(std::uint8_t addr, std::span<std::uint8_t> data,
                                     End end, std::uint32_t timeout_us) {
        return detail::read(I, addr, data, end, timeout_us);
    }

    /// Sensor helper: write one register.
    [[nodiscard]] static Status write_reg(std::uint8_t addr, std::uint8_t reg, std::uint8_t value,
                                          std::uint32_t timeout_us) {
        const std::uint8_t frame[2] = {reg, value};
        return write(addr, frame, End::Stop, timeout_us);
    }

    /// Sensor helper: point at `reg`, then read `out.size()` bytes with a repeated START.
    [[nodiscard]] static Status read_regs(std::uint8_t addr, std::uint8_t reg, std::span<std::uint8_t> out,
                                          std::uint32_t timeout_us) {
        if (const Status s = write(addr, {&reg, 1}, End::Restart, timeout_us); s != Status::Ok) {
            return s;
        }
        return read(addr, out, End::Stop, timeout_us);
    }

    /// Bus scan helper: Ok if a device ACKs its address.
    [[nodiscard]] static Status probe(std::uint8_t addr, std::uint32_t timeout_us) {
        std::uint8_t dummy = 0;
        return read(addr, {&dummy, 1}, End::Stop, timeout_us);
    }

    /// IC_TX_ABRT_SOURCE of the last failed transfer — print it when debugging.
    [[nodiscard]] static std::uint32_t last_abort_source() { return detail::last_abort_source(I); }
};

using I2c0 = I2c<Instance::I2c0>;
using I2c1 = I2c<Instance::I2c1>;

} // namespace rp2350::i2c
