/**
 * @file    rp2350_uart.hpp
 * @brief   UART driver (ARM PL011) — datasheet §12.1.
 *
 *     using rp2350::uart::Uart0;
 *     if (Uart0::init({.baud = 115'200}, {.tx = 0, .rx = 1}) != Status::Ok) { ... }
 *     (void)Uart0::write("hello\r\n", 10'000);
 *
 * Every blocking call takes a timeout in microseconds and returns Status, the
 * same contract as your STM32 driver after the "timeouts and DRV_Status_t" change.
 * Buffers are std::span: pointer + length in one parameter, no separate `len`
 * that can disagree with the buffer.
 */
#pragma once

#include <span>
#include <string_view>

#include "rp2350.hpp"

namespace rp2350::uart {

enum class Instance : std::uint8_t { Uart0 = 0, Uart1 = 1 };

enum class DataBits : std::uint8_t { Five = 5, Six = 6, Seven = 7, Eight = 8 };
enum class Parity   : std::uint8_t { None, Even, Odd };
enum class StopBits : std::uint8_t { One = 1, Two = 2 };

struct Config {
    std::uint32_t baud      = 115'200;
    DataBits      data_bits = DataBits::Eight;
    Parity        parity    = Parity::None;
    StopBits      stop_bits = StopBits::One;
    bool          fifo      = true;     ///< 32-byte TX/RX FIFOs (LCR_H.FEN)
};

/// GPIO numbers. Valid pairs are in §1.2.3 "GPIO Functions (Bank 0)", column UART.
struct Pins {
    std::uint32_t tx;
    std::uint32_t rx;
};

namespace detail {
[[nodiscard]] Status        init(Instance u, const Config& cfg, const Pins& pins);
void                        deinit(Instance u);
[[nodiscard]] std::uint32_t actual_baud(Instance u);
[[nodiscard]] bool          readable(Instance u);
[[nodiscard]] bool          writable(Instance u);
[[nodiscard]] Status        write(Instance u, std::span<const std::uint8_t> data, std::uint32_t timeout_us);
[[nodiscard]] Status        read(Instance u, std::span<std::uint8_t> data, std::uint32_t timeout_us);
[[nodiscard]] Status        flush(Instance u, std::uint32_t timeout_us);
} // namespace detail

template <Instance U>
class Uart {
public:
    Uart() = delete;

    [[nodiscard]] static Status init(const Config& cfg, const Pins& pins) { return detail::init(U, cfg, pins); }
    static void deinit() { detail::deinit(U); }

    /// Baud rate the divisors really produce (never exactly the requested one).
    [[nodiscard]] static std::uint32_t actual_baud() { return detail::actual_baud(U); }

    [[nodiscard]] static bool readable() { return detail::readable(U); }  ///< RX FIFO not empty
    [[nodiscard]] static bool writable() { return detail::writable(U); }  ///< TX FIFO not full

    [[nodiscard]] static Status write(std::span<const std::uint8_t> data, std::uint32_t timeout_us) {
        return detail::write(U, data, timeout_us);
    }
    [[nodiscard]] static Status write(std::string_view text, std::uint32_t timeout_us) {
        return detail::write(U, {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()}, timeout_us);
    }

    /// Fill the whole buffer or return Timeout.
    [[nodiscard]] static Status read(std::span<std::uint8_t> data, std::uint32_t timeout_us) {
        return detail::read(U, data, timeout_us);
    }

    /// Wait until the last stop bit has left the shift register (FR.BUSY = 0).
    [[nodiscard]] static Status flush(std::uint32_t timeout_us) { return detail::flush(U, timeout_us); }
};

using Uart0 = Uart<Instance::Uart0>;
using Uart1 = Uart<Instance::Uart1>;

} // namespace rp2350::uart
