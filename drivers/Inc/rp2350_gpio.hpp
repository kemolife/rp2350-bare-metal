/**
 * @file    rp2350_gpio.hpp
 * @brief   GPIO driver — datasheet chapter 9 "GPIO" and §3.1.3 "SIO GPIO Control".
 *
 * Design: a pin is a TYPE, not a runtime handle.
 *
 *     using Led    = rp2350::gpio::Pin<15>;
 *     using Button = rp2350::gpio::Pin<14>;
 *
 *     Led::init({.mode = gpio::Mode::Output});
 *     Button::init({.mode = gpio::Mode::Input, .pull = gpio::Pull::Up});
 *     Led::write(!Button::read());
 *
 * - The pin number is checked at compile time (static_assert): Pin<31> does not build.
 * - Every call compiles to a direct register access; there is no object to pass
 *   around and no RAM used. Compare with GPIO_Handle_t in stm32f4xx_driver,
 *   where the pin travels at runtime inside a struct.
 * - The template is a thin wrapper; the real work happens in the non-template
 *   functions in namespace detail (rp2350_gpio.cpp), so the code is not
 *   duplicated for every pin you use.
 */
#pragma once

#include "rp2350.hpp"

namespace rp2350::gpio {

/// RP2350A (QFN-60, used on the Pico 2 / Pico 2 W) bonds out GPIO0..GPIO29.
inline constexpr std::uint32_t kNumPins = 30;

enum class Mode : std::uint8_t { Input, Output };
enum class Pull : std::uint8_t { None, Up, Down };

/// Pad output drive strength — §9.11.3 PADS_BANK0 GPIOn.DRIVE
enum class Drive : std::uint8_t { mA2 = 0, mA4 = 1, mA8 = 2, mA12 = 3 };

enum class Slew : std::uint8_t { Slow, Fast };

/// GPIOn_CTRL.FUNCSEL values — §9.4 "Function Select", table of functions per pin
enum class Function : std::uint8_t {
    Spi     = 1,
    Uart    = 2,
    I2c     = 3,
    Pwm     = 4,
    Sio     = 5,    ///< software control through SIO (plain GPIO)
    Pio0    = 6,
    Pio1    = 7,
    Pio2    = 8,
    UartAux = 11,
    Null    = 0x1f, ///< disconnected (reset state)
};

/// Configuration for a plain SIO-controlled pin. Designated initializers (C++20):
///     Led::init({.mode = Mode::Output, .drive = Drive::mA8});
struct Config {
    Mode  mode    = Mode::Input;
    Pull  pull    = Pull::None;
    Drive drive   = Drive::mA4;
    Slew  slew    = Slew::Slow;
    bool  schmitt = true;   ///< input hysteresis, keep on for buttons
};

namespace detail {
void     init(std::uint32_t pin, const Config& cfg);
void     set_function(std::uint32_t pin, Function fn, Pull pull);
void     set_high(std::uint32_t pin);
void     set_low(std::uint32_t pin);
void     toggle(std::uint32_t pin);
[[nodiscard]] bool read(std::uint32_t pin);
} // namespace detail

template <std::uint32_t N>
class Pin {
    static_assert(N < kNumPins, "RP2350A (Pico 2 W) only has GPIO0..GPIO29");

public:
    static constexpr std::uint32_t number = N;
    static constexpr std::uint32_t mask   = 1u << N;

    Pin() = delete;     // a pin is a type: Pin<15>::toggle(), never an object

    /// Configure as plain GPIO (FUNCSEL = SIO) with the given pad settings.
    static void init(const Config& cfg) { detail::init(N, cfg); }

    /// Hand the pin to a peripheral (UART, I2C, ...). Used by those drivers' init().
    static void set_function(Function fn, Pull pull = Pull::None) { detail::set_function(N, fn, pull); }

    static void set_high() { detail::set_high(N); }
    static void set_low()  { detail::set_low(N); }
    static void toggle()   { detail::toggle(N); }
    static void write(bool level) { level ? set_high() : set_low(); }
    [[nodiscard]] static bool read() { return detail::read(N); }
};

} // namespace rp2350::gpio
