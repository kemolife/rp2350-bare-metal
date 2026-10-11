// 02-timer-irq / app.cpp — LED toggles every 250 ms from a TIMER0 alarm interrupt.
// The main loop sleeps (WFI) between interrupts instead of spinning.
// Wiring: LED + 330 Ohm on GP15 -> GND.
#include "rp2350_hal.hpp"

using namespace rp2350;

using Led = gpio::Pin<15>;
using timer::Alarm;
using timer::Timer0;

namespace {

constexpr std::uint32_t kPeriodUs = 250'000;

// Runs in interrupt context: keep it short.
void on_alarm(Alarm alarm) {
    Led::toggle();
    (void)Timer0::arm_alarm(alarm, kPeriodUs, on_alarm);   // re-arm: periodic tick
}

} // namespace

int main() {
    Led::init({.mode = gpio::Mode::Output});

    if (Timer0::init() != Status::Ok ||
        nvic::set_priority(Irq::Timer0_0, 2) != Status::Ok ||
        Timer0::arm_alarm(Alarm::A0, kPeriodUs, on_alarm) != Status::Ok) {
        for (;;) {}
    }

    for (;;) {
        nvic::wait_for_interrupt();
    }
}
