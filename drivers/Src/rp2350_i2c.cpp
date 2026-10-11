/**
 * @file    rp2350_i2c.cpp
 * @brief   I2C master driver — YOUR implementation. Datasheet §12.2.
 *
 * Read: §12.2.6 I2C Protocols, §12.2.7 TX FIFO Management and START, STOP and
 *       RESTART Generation, §12.2.14 IC_CLK Frequency Configuration,
 *       §12.2.17 List of Registers.
 * Your previous version: labs/p3-serial/rp2350-i2c/mpu6050_registers.c. Port
 * i2c_read_reg / i2c_write_reg and fix the review points (timeout that really
 * times out, every error returned, named bits instead of (1u << 2)).
 */
#include "rp2350_i2c.hpp"

#include "rp2350_clocks.hpp"
#include "rp2350_gpio.hpp"
#include "rp2350_resets.hpp"
#include "rp2350_timer.hpp"

namespace rp2350::i2c::detail {

namespace {

[[nodiscard, maybe_unused]] I2cRegs& regs(Instance i) {
    return at<I2cRegs>(i == Instance::I2c0 ? addr::kI2c0 : addr::kI2c1);
}

using Clock = timer::Timer0;

/// Saved by write()/read() when IC_RAW_INTR_STAT.TX_ABRT fires.
[[maybe_unused]] std::uint32_t g_abort_source[2] = {};

} // namespace

Status init([[maybe_unused]] Instance i, [[maybe_unused]] const Config& cfg,
            [[maybe_unused]] const Pins& pins) {
    // TODO(you)
    //   1. Validate pins against §1.2.3 (I2C0 / I2C1 columns) -> InvalidArg.
    //   2. resets::release(Block::I2c0 / I2c1).
    //   3. IC_ENABLE = 0 (most registers can only be written while disabled).
    //   4. IC_CON: MASTER_MODE = 1, IC_SLAVE_DISABLE = 1, IC_RESTART_EN = 1,
    //      TX_EMPTY_CTRL = 1, SPEED = fast (2) for Fast and FastPlus, standard (1) otherwise.
    //   5. SCL timing (§12.2.14) from clocks::peri_hz():
    //        period = (peri_hz + speed/2) / speed
    //        lcnt   = period * 3 / 5   (SCL low ~60%)
    //        hcnt   = period - lcnt
    //      Program IC_FS_SCL_HCNT/LCNT, IC_FS_SPKLEN and IC_SDA_HOLD (>= 300 ns).
    //      The datasheet gives minimum values; check yours against them.
    //   6. gpio::detail::set_function(sda/scl, Function::I2c, Pull::Up if internal_pullups).
    //   7. IC_ENABLE = 1.
    //   Logic analyzer: I2C decoder on SDA/SCL. Measure the SCL frequency: is it
    //   400 kHz, or lower? Why? (Rise time with weak pull-ups.)
    return Status::NotImplemented;
}

Status write([[maybe_unused]] Instance i, [[maybe_unused]] std::uint8_t addr,
             [[maybe_unused]] std::span<const std::uint8_t> data, [[maybe_unused]] End end,
             [[maybe_unused]] std::uint32_t timeout_us) {
    // TODO(you) §12.2.7
    //   1. Reject reserved addresses (0x00..0x07, 0x78..0x7F) and empty data -> InvalidArg.
    //   2. Set IC_TAR = addr. IC_TAR can only change while IC_ENABLE = 0.
    //   3. For each byte: wait for TX FIFO not full (IC_STATUS.TFNF) with timeout,
    //      then write IC_DATA_CMD = byte | (STOP bit on the last byte if end == End::Stop).
    //   4. After each byte, check IC_RAW_INTR_STAT.TX_ABRT:
    //        save IC_TX_ABRT_SOURCE into g_abort_source, read IC_CLR_TX_ABRT,
    //        return Nack if the source says 7B_ADDR_NOACK or TXDATA_NOACK, else Error.
    //   5. With End::Stop: wait for IC_RAW_INTR_STAT.STOP_DET, clear it (IC_CLR_STOP_DET).
    return Status::NotImplemented;
}

Status read([[maybe_unused]] Instance i, [[maybe_unused]] std::uint8_t addr,
            [[maybe_unused]] std::span<std::uint8_t> data, [[maybe_unused]] End end,
            [[maybe_unused]] std::uint32_t timeout_us) {
    // TODO(you) §12.2.7
    //   Same as write(), but each IC_DATA_CMD = CMD (read) bit, plus RESTART on the
    //   first byte if the previous transfer ended with End::Restart, STOP on the last.
    //   To know that, keep per-instance state: `bool restart_on_next[2]`, set by
    //   write()/read() when they finish with End::Restart.
    //   Then collect bytes when IC_RXFLR > 0 / IC_STATUS.RFNE.
    //   Every wait has the timeout. No `while (!wait_bit(...));` loops that retry forever.
    //   Logic analyzer: find the repeated START between the register write and the read.
    return Status::NotImplemented;
}

std::uint32_t last_abort_source([[maybe_unused]] Instance i) {
    // TODO(you): return g_abort_source[index].
    return 0;
}

} // namespace rp2350::i2c::detail
