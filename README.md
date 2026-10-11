# rp2350-bare-metal

A **C++20 bare-metal HAL** for the **Raspberry Pi Pico 2 W (RP2350, Cortex-M33)**, written from the RP2350 datasheet. It doesn't depend on the Pico SDK's `hardware_*` driver layer.

It's the companion of [stm32f4xx_driver](https://github.com/kemolife/stm32f4xx_driver): the same driver design on a second MCU, this time in modern C++.

> Work in progress. This repo is part of my move from backend (PHP) development to embedded firmware engineering. Drivers marked *skeleton* have their full API defined, and their implementation is being written step by step.

## Drivers

| Driver | Files | Status |
|---|---|---|
| Device header | `rp2350.hpp` | memory map, register layouts, IRQ numbers, atomic SET/CLR/XOR helpers; checked at compile time |
| RESETS | `rp2350_resets.*` | skeleton |
| GPIO | `rp2350_gpio.*` | skeleton: `Pin<N>` type, pads, function select |
| NVIC | `rp2350_nvic.*` | skeleton: enable, priority, pending, WFI, RAII `CriticalSection` |
| TIMER | `rp2350_timer.*` | skeleton: 64-bit µs time, delays, alarm interrupts with callbacks |
| UART | `rp2350_uart.*` | skeleton: PL011, baud divisor, timeouts |
| I2C | `rp2350_i2c.*` | skeleton: master, repeated START, abort decoding |
| Clocks | `rp2350_clocks.*` | thin wrapper over the SDK clock query (boot boundary) |

An application only needs `#include "rp2350_hal.hpp"`.

## Design

**Peripherals are types, not runtime handles.**
```cpp
using Led = rp2350::gpio::Pin<15>;            // Pin<31> fails to compile (static_assert)
Led::init({.mode = gpio::Mode::Output});      // C++20 designated initializers
Led::toggle();                                // one store to SIO GPIO_OUT_XOR
```
The STM32 C driver passes a `GPIO_Handle_t` at runtime. Here the pin or instance is a template parameter, so it's checked by the compiler and costs no RAM. The templates are thin wrappers over non-template `detail::` functions, so the code isn't duplicated for each pin.

**Errors are values.** Every operation that can fail returns `[[nodiscard]] rp2350::Status` (`Ok`, `Timeout`, `Nack`, `InvalidArg`, ...). Every wait loop has a timeout. There are no exceptions, no RTTI and no heap.

**Register layouts are verified twice.** Each struct in `rp2350.hpp` has `static_assert(offsetof(...))` checks against the datasheet offsets. `rp2350_checks.cpp` also compares every address, offset, IRQ number and reset bit with the Pico SDK's SVD-generated headers. A wrong number stops the build.

**RP2350-specific details:**
- The atomic register aliases (+0x1000 XOR, +0x2000 SET, +0x3000 CLR) replace read-modify-write.
- SIO single-cycle GPIO.
- Peripherals are released from `RESETS` (the RP2350 equivalent of enabling the clock in `RCC` on STM32).

**Boundary.** The Pico SDK only boots the chip (crt0, XOSC/PLL, the 1 µs tick) and reports clock frequencies, like `Startup/` and `SystemInit` on STM32. TIMER0 alarm 3 belongs to the SDK.

## Examples

Each peripheral is shown at three levels: `sdk.c` (Pico SDK reference), `registers.c` (my first raw-register version) and `app.cpp` (this HAL).

| # | Peripheral | HAL target | Wiring |
|---|---|---|---|
| 01 | GPIO | `ex01_gpio_app` | LED + 330 Ω on GP15, button GP14 → GND |
| 02 | Timer + NVIC | `ex02_timer_irq_app` | LED on GP15, toggles every 250 ms from an alarm IRQ, core sleeps in WFI |
| 03 | UART | `ex03_uart_app` | UART0 TX GP0 / RX GP1 → USB-serial adapter, 115200 8N1 echo |
| 04 | I²C + device driver | `ex04_mpu6050_app` | MPU6050 SDA GP16, SCL GP17; log on UART0 |

`examples/04-i2c-mpu6050/mpu6050.hpp` shows the layering: a device driver (`Mpu6050<Bus>`) sits on top of the bus driver (`I2c0`). Because the bus is a template parameter, the device driver can later be unit-tested on a PC with a fake bus.

Each example is checked on hardware with an 8-channel logic analyzer. The captures go in [`docs/captures/`](docs/captures/).

## Build

You need the Pico SDK 2.3.0 and `arm-none-eabi-gcc` 13 or newer (for C++20). The Raspberry Pi Pico VS Code extension installs both.

```sh
export PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0
cmake -S . -B build
cmake --build build
# flash: hold BOOTSEL, plug in, copy build/examples/<nn>-<name>/<target>.uf2
```

HAL code and `app.cpp` files compile with `-Wall -Wextra -Wshadow -Wconversion -Wsign-conversion` (`STRICT` in [`add_pico_example()`](cmake/pico_example.cmake)).

## Layout

```
drivers/Inc/      rp2350.hpp (device header) + one header per driver + rp2350_hal.hpp
drivers/Src/      one source per driver + rp2350_checks.cpp (compile-time verification)
examples/NN-*/    sdk.c / registers.c / app.cpp per peripheral
cmake/            add_pico_example() helper
docs/captures/    logic analyzer screenshots
```

## Roadmap

- [ ] Implement the drivers: RESETS → GPIO → NVIC → TIMER → UART → I2C
- [ ] Logic analyzer capture + short write-up per example
- [ ] GPIO edge interrupts, UART interrupt-driven RX with a ring buffer
- [ ] SPI driver + link to an STM32F446 running stm32f4xx_driver
- [ ] Host-side unit tests (device drivers against a fake bus)
