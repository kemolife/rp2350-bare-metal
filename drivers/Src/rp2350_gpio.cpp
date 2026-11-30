/**
 * @file    rp2350_gpio.cpp
 * @brief   GPIO driver — YOUR implementation.
 *
 * Read first:  §9.1 Overview, §9.4 Function Select, §9.6 Pads, §9.7 Pad Isolation
 *              Latches, §9.8 Processor GPIO Controls (SIO), §3.1.3 SIO GPIO Control.
 * Registers:   §9.11.1 IO_BANK0 GPIOn_CTRL, §9.11.3 PADS_BANK0 GPIOn, §3.1.11 SIO.
 *
 * You already wrote most of this in C: examples/01-gpio/registers.c, and your
 * first C driver is in this repo's history:  git show e755bdb:drivers/src/gpio.c
 * Port it, fix the review points, and add the pad bit constants to
 * rp2350.hpp -> namespace bits::pad.
 */
#include "rp2350_gpio.hpp"

#include "rp2350_resets.hpp"

namespace rp2350::gpio::detail {

void init(std::uint32_t pin, const Config& cfg) {
    namespace pad = bits::pad;

    auto& sio  = at<SioRegs>(addr::kSio);
    auto& io   = at<IoBank0Regs>(addr::kIoBank0);
    auto& pads = at<PadsBank0Regs>(addr::kPadsBank0);
    const std::uint32_t mask = 1u << pin;

    resets::release(resets::Block::IoBank0 | resets::Block::PadsBank0);

    // Safe state first: when FUNCSEL switches to SIO, the pin must not drive
    // whatever stale value is in the SIO latch.
    sio.gpio_oe_clr  = mask;
    sio.gpio_out_clr = mask;

    // Pad: one atomic write for all fields. OD stays 0, IE on.
    std::uint32_t value = pad::kIe | (static_cast<std::uint32_t>(cfg.drive) << pad::kDriveShift);
    if (cfg.pull == Pull::Up)    value |= pad::kPue;
    if (cfg.pull == Pull::Down)  value |= pad::kPde;
    if (cfg.slew == Slew::Fast)  value |= pad::kSlewFast;
    if (cfg.schmitt)             value |= pad::kSchmitt;
    atomic_write_masked(pads.gpio[pin], value,
                        pad::kSlewFast | pad::kSchmitt | pad::kPde | pad::kPue |
                        pad::kDriveMask | pad::kIe | pad::kOd);

    // FUNCSEL = SIO; plain write also leaves OUTOVER/OEOVER/INOVER/IRQOVER at 0.
    io.io[pin].ctrl = static_cast<std::uint32_t>(Function::Sio) & bits::io_ctrl::kFuncselMask;

    // Release isolation last: the pad holds its old state until now (§9.7).
    atomic_clear(pads.gpio[pin], pad::kIso);

    if (cfg.mode == Mode::Output) {
        sio.gpio_oe_set = mask;
    }
}

void set_function([[maybe_unused]] std::uint32_t pin, [[maybe_unused]] Function fn,
                  [[maybe_unused]] Pull pull) {
    // TODO(you) — same pad steps as init(), but FUNCSEL = fn and no SIO OE.
    //   Check the function table (§1.2.3 "GPIO Functions (Bank 0)"): not every
    //   function exists on every pin. I2C needs Pull::Up (or external resistors).
}

void set_high([[maybe_unused]] std::uint32_t pin) {
    // TODO(you): one write to SIO GPIO_OUT_SET. NOT gpio_out |= mask; why not?
}

void set_low([[maybe_unused]] std::uint32_t pin) {
    // TODO(you): one write to SIO GPIO_OUT_CLR.
}

void toggle([[maybe_unused]] std::uint32_t pin) {
    // TODO(you): one write to SIO GPIO_OUT_XOR.
}

bool read([[maybe_unused]] std::uint32_t pin) {
    // TODO(you): test the pin's bit in SIO GPIO_IN. Return bool, not the masked value.
    return false;
}

} // namespace rp2350::gpio::detail
