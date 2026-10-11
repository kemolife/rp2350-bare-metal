/**
 * @file    rp2350_clocks.hpp
 * @brief   Clock frequencies — the one place this HAL calls the Pico SDK.
 *
 * Project boundary: the SDK boot code (crt0 + runtime_init) sets up XOSC, the
 * PLLs and the 1 MHz timer tick before main(), like Startup/ + SystemInit on
 * STM32. Drivers only need to *know* the resulting frequencies to compute
 * UART baud-rate and I2C SCL dividers.
 */
#pragma once

#include <cstdint>

namespace rp2350::clocks {

[[nodiscard]] std::uint32_t sys_hz();   ///< clk_sys  (150 MHz after SDK boot)
[[nodiscard]] std::uint32_t peri_hz();  ///< clk_peri (UART and I2C are clocked from this)

} // namespace rp2350::clocks
