/**
 * @file    rp2350_resets.hpp
 * @brief   Subsystem resets (RESETS block) — datasheet §7.5.
 *
 * RP2350 equivalent of RCC_PeriClockControl() on STM32: a peripheral does
 * nothing until it is released from reset. Every driver init() calls
 * resets::release() first.
 */
#pragma once

#include "rp2350.hpp"

namespace rp2350::resets {

/// One bit per peripheral in RESETS.RESET / RESET_DONE (§7.5.3, "RESET Register").
enum class Block : std::uint32_t {
    I2c0      = 1u << 4,
    I2c1      = 1u << 5,
    IoBank0   = 1u << 6,
    PadsBank0 = 1u << 9,
    Timer0    = 1u << 23,
    Timer1    = 1u << 24,
    Uart0     = 1u << 26,
    Uart1     = 1u << 27,
};

/// Combine blocks: resets::release(Block::IoBank0 | Block::PadsBank0);
[[nodiscard]] constexpr Block operator|(Block a, Block b) {
    return static_cast<Block>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}
[[nodiscard]] constexpr std::uint32_t mask(Block b) { return static_cast<std::uint32_t>(b); }

/// Put the block(s) into reset. All their registers return to reset values.
void hold(Block blocks);

/// Take the block(s) out of reset and wait until RESET_DONE confirms it.
void release(Block blocks);

/// True if all given blocks are out of reset.
[[nodiscard]] bool is_released(Block blocks);

} // namespace rp2350::resets
