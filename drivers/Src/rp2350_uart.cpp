/**
 * @file    rp2350_uart.cpp
 * @brief   UART driver — YOUR implementation. Datasheet §12.1.
 *
 * Read: §12.1.2 Functional description, §12.1.3 Operation (baud rate divisor),
 *       §12.1.7 Programmer's Model, §12.1.8 List of Registers.
 * Your previous version: labs/p3-serial/rp2350-uart-spi/clear_uart.c. It already
 * does most of init() for UART0; generalise it to both instances.
 */
#include "rp2350_uart.hpp"

#include "rp2350_clocks.hpp"
#include "rp2350_gpio.hpp"
#include "rp2350_resets.hpp"
#include "rp2350_timer.hpp"

namespace rp2350::uart::detail {

namespace {

[[nodiscard, maybe_unused]] UartRegs& regs(Instance u) {
    return at<UartRegs>(u == Instance::Uart0 ? addr::kUart0 : addr::kUart1);
}

using Clock = timer::Timer0;   // time base for the timeouts

} // namespace

Status init([[maybe_unused]] Instance u, [[maybe_unused]] const Config& cfg,
            [[maybe_unused]] const Pins& pins) {
    // TODO(you)
    //   1. Validate: baud != 0, and tx/rx belong to this instance (§1.2.3 table).
    //      GPIO numbers are runtime values here, so gpio::Pin<N> can't be used;
    //      you need a runtime version of set_function: gpio::detail::set_function().
    //      Wrong pin -> Status::InvalidArg.
    //   2. resets::release(Block::Uart0 / Uart1).
    //   3. Disable the UART while configuring: CR = 0.
    //   4. Baud divisor (§12.1.3): divisor = clk_peri / (16 * baud), split into
    //      IBRD (integer) and FBRD (6-bit fraction). Do it in integer maths:
    //        div  = (8 * clocks::peri_hz()) / baud + 1;   // ~ 128 * divisor, +1 for rounding
    //        ibrd = div >> 7;
    //        fbrd = (div & 0x7f) >> 1;                    // 6-bit fraction
    //      (8 * 150 MHz still fits in uint32_t? Check before you trust it.)
    //      Work out WHY those shifts are right, then handle ibrd == 0 and ibrd >= 65535.
    //   5. LCR_H: WLEN from data_bits, PEN/EPS from parity, STP2, FEN.
    //      IBRD/FBRD only latch when LCR_H is written; order matters (§12.1.8 UARTLCR_H).
    //   6. CR: UARTEN, TXE, RXE.
    //   7. gpio::detail::set_function(tx, Function::Uart, ...) and the same for rx.
    //   Logic analyzer: Async Serial decoder on TX, 115200 8N1. Measure one bit
    //   width (8.68 us) and compare with actual_baud().
    return Status::NotImplemented;
}

void deinit([[maybe_unused]] Instance u) {
    // TODO(you): wait for flush, CR = 0, hold in reset.
}

std::uint32_t actual_baud([[maybe_unused]] Instance u) {
    // TODO(you): invert the divisor maths from IBRD/FBRD: (4 * clk_peri) / (64 * ibrd + fbrd).
    return 0;
}

bool readable([[maybe_unused]] Instance u) {
    // TODO(you): FR.RXFE == 0
    return false;
}

bool writable([[maybe_unused]] Instance u) {
    // TODO(you): FR.TXFF == 0
    return false;
}

Status write([[maybe_unused]] Instance u, [[maybe_unused]] std::span<const std::uint8_t> data,
             [[maybe_unused]] std::uint32_t timeout_us) {
    // TODO(you)
    //   const auto t0 = Clock::now_us32();
    //   for each byte: wait until writable() or Clock::elapsed(t0, timeout_us) -> Timeout,
    //                  then DR = byte.
    //   Compare with clear_uart.c: what did the old version do when nothing was connected?
    return Status::NotImplemented;
}

Status read([[maybe_unused]] Instance u, [[maybe_unused]] std::span<std::uint8_t> data,
            [[maybe_unused]] std::uint32_t timeout_us) {
    // TODO(you)
    //   Same pattern with readable(). DR bits [11:8] are error flags (FE, PE, BE, OE):
    //   check them and return Status::Error on a framing/parity error.
    return Status::NotImplemented;
}

Status flush([[maybe_unused]] Instance u, [[maybe_unused]] std::uint32_t timeout_us) {
    // TODO(you): wait for FR.BUSY == 0 with timeout.
    return Status::NotImplemented;
}

} // namespace rp2350::uart::detail
