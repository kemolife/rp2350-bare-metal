# rp2350-bare-metal

Peripheral drivers for the **Raspberry Pi Pico 2 W (RP2350, Cortex-M33)**, each written at three levels of abstraction:

| Level | What it uses | Purpose |
|---|---|---|
| `sdk.c` | Pico SDK `hardware_*` API | Reference behaviour: known-good baseline |
| `registers.c` | Raw `volatile` register access from the RP2350 datasheet | Understand what the SDK does underneath |
| `driver.c` / `cpp.cpp` | My own reusable driver (`drivers/`) or a C++ class | Clean API on top of the register knowledge |

Each example is verified on hardware with an 8-channel logic analyzer. The captures are in [`docs/captures/`](docs/captures/).

> Work in progress. This repo is part of my move from backend (PHP) development to embedded firmware engineering.

## Examples

| # | Peripheral | Targets | Wiring |
|---|---|---|---|
| 01 | GPIO | `ex01_gpio_sdk` · `ex01_gpio_registers` · `ex01_gpio_driver` | LED + resistor on GP15, button GP14 → GND (internal pull-up) |
| 02 | Timer + NVIC interrupt | `ex02_timer_irq_sdk` · `ex02_timer_irq_registers` | LED on GP15, toggles every 250 ms |
| 03 | UART (PL011) | `ex03_uart_sdk` · `ex03_uart_registers` | UART0 TX GP0 / RX GP1 · UART1 TX GP4 / RX GP5 → USB-serial adapter |
| 04 | I²C — MPU6050 IMU | `ex04_mpu6050_sdk` · `ex04_mpu6050_registers` · `ex04_mpu6050_cpp` | SDA GP16, SCL GP17, 400 kHz, addr 0x68 |

## Build

Requires Pico SDK 2.3.0 and `arm-none-eabi-gcc`. The Raspberry Pi Pico VS Code extension sets up both automatically.

```sh
export PICO_SDK_PATH=~/.pico-sdk/sdk/2.3.0
cmake -S . -B build
cmake --build build
# flash: hold BOOTSEL, plug in, copy build/examples/<nn>-<name>/<target>.uf2
```

Every image target is defined with one line, using [`add_pico_example()`](cmake/pico_example.cmake).

## Layout

```
cmake/            add_pico_example() helper
drivers/          register-level drivers (no SDK hardware_* calls)
examples/NN-*/    one folder per peripheral, sdk / registers / driver variants
docs/captures/    logic analyzer screenshots proving each example works
```

## Roadmap

- [ ] `drivers/include/rp2350_regs.h`: one source of truth for base addresses, each annotated with its datasheet section
- [ ] Prefix the driver API (`bm_gpio_*`) so it can't collide with SDK `gpio_get()` / `gpio_set_*()`
- [ ] Fix review findings: non-atomic `GPIO_OUT` read-modify-write and LED glitch (01), `__wfi()` instead of busy loop (02), I²C timeout and error handling (04)
- [ ] Logic analyzer capture + short write-up per example
- [ ] 05: SPI link to an STM32F446 running [stm32f4xx_driver](https://github.com/kemolife/stm32f4xx_driver)
- [ ] Host-side unit tests for the drivers
