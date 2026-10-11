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

void init([[maybe_unused]] std::uint32_t pin, [[maybe_unused]] const Config& cfg) {
    // TODO(you)
    //   1. resets::release(IoBank0 | PadsBank0). Safe to call more than once.
    //   2. Safe state first: SIO output disabled and output latch low
    //      (GPIO_OE_CLR, GPIO_OUT_CLR). Why before touching the pad?
    //   3. Pad (PADS_BANK0 GPIOn), ONE write with atomic_write_masked():
    //        IE = 1 (input buffer on, also needed to read back an output)
    //        OD = 0 (output enabled at the pad)
    //        PUE / PDE from cfg.pull, DRIVE from cfg.drive,
    //        SLEWFAST from cfg.slew, SCHMITT from cfg.schmitt
    //   4. GPIOn_CTRL.FUNCSEL = Function::Sio (5). Leave the OVER fields at 0.
    //   5. Clear pad ISO (§9.7) LAST: the pad keeps its old state until then.
    //   6. If cfg.mode == Output: GPIO_OE_SET.
    //   Logic analyzer: put CH0 on the pin and confirm there is no glitch during init.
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
