// 03-uart / app.cpp — banner + byte echo on UART0, using only rp2350_hal.
// Wiring: GP0 (TX) -> RX of a USB-serial adapter, GP1 (RX) <- its TX, GND <-> GND.
// Terminal: 115200 8N1.
#include <array>

#include "rp2350_hal.hpp"

using namespace rp2350;

using uart::Uart0;

namespace {
constexpr std::uint32_t kTimeoutUs = 100'000;
}

int main() {
    if (timer::Timer0::init() != Status::Ok ||
        Uart0::init({.baud = 115'200}, {.tx = 0, .rx = 1}) != Status::Ok) {
        for (;;) {}
    }

    (void)Uart0::write("\r\nrp2350-bare-metal: UART echo. Type something.\r\n", kTimeoutUs);

    std::array<std::uint8_t, 1> byte{};
    for (;;) {
        // Poll with a timeout instead of blocking forever, so the loop could do other work.
        if (Uart0::read(byte, kTimeoutUs) == Status::Ok) {
            (void)Uart0::write(std::span<const std::uint8_t>{byte}, kTimeoutUs);
        }
    }
}
