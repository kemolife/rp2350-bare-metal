// 01-gpio / app.cpp — LED follows the button, using only rp2350_hal.
// Wiring: LED + 330 Ohm on GP15 -> GND. Push button GP14 -> GND (internal pull-up).
#include "rp2350_hal.hpp"

using namespace rp2350;

using Led    = gpio::Pin<15>;
using Button = gpio::Pin<14>;

int main() {
    Led::init({.mode = gpio::Mode::Output});
    Button::init({.mode = gpio::Mode::Input, .pull = gpio::Pull::Up});

    if (timer::Timer0::init() != Status::Ok) {
        for (;;) {}   // driver not implemented yet: stop here
    }

    for (;;) {
        Led::write(!Button::read());   // button is active-low
        timer::Timer0::delay_ms(10);   // crude debounce
    }
}
