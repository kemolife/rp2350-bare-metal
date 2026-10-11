/**
 * @file    rp2350_timer.hpp
 * @brief   64-bit microsecond system timers (TIMER0 / TIMER1) — datasheet §12.8.
 *
 *     using rp2350::timer::Timer0;
 *     Timer0::init();
 *     Timer0::delay_ms(100);
 *     Timer0::arm_alarm(Alarm::A0, 250'000, on_alarm);   // callback in 250 ms
 *
 * The timer counts microseconds from boot (the SDK boot code starts the 1 MHz
 * tick, §8.5 "Tick Generators"). It never wraps in practice: 2^64 us = 584 000 years.
 *
 * Reserved: TIMER0 alarm 3 is used by the Pico SDK's time functions (sleep_ms,
 * alarm pool) that pico_stdlib starts at boot. arm_alarm() refuses it.
 */
#pragma once

#include "rp2350.hpp"

namespace rp2350::timer {

enum class Instance : std::uint8_t { Timer0 = 0, Timer1 = 1 };
enum class Alarm    : std::uint8_t { A0 = 0, A1 = 1, A2 = 2, A3 = 3 };

/// Called from the alarm's interrupt handler. Keep it short; it runs in ISR context.
using Callback = void (*)(Alarm alarm);

namespace detail {
[[nodiscard]] Status        init(Instance t);
[[nodiscard]] std::uint64_t now_us(Instance t);
[[nodiscard]] std::uint32_t now_us32(Instance t);
void                        delay_us(Instance t, std::uint32_t us);
[[nodiscard]] Status        arm_alarm(Instance t, Alarm a, std::uint32_t delay_us, Callback cb);
void                        cancel_alarm(Instance t, Alarm a);
void                        on_irq(Instance t, Alarm a);   ///< called by the ISRs in rp2350_timer.cpp
} // namespace detail

template <Instance T>
class Timer {
public:
    Timer() = delete;

    [[nodiscard]] static Status init() { return detail::init(T); }

    /// Full 64-bit time since boot. Read order matters, see §12.8.4.
    [[nodiscard]] static std::uint64_t now_us() { return detail::now_us(T); }

    /// Low 32 bits only: cheaper, wraps every ~71 minutes. Fine for timeouts.
    [[nodiscard]] static std::uint32_t now_us32() { return detail::now_us32(T); }

    /// Wrap-safe timeout check:  const auto t0 = Timer0::now_us32(); ... if (Timer0::elapsed(t0, 1000)) ...
    [[nodiscard]] static bool elapsed(std::uint32_t start_us, std::uint32_t timeout_us) {
        return static_cast<std::uint32_t>(now_us32() - start_us) >= timeout_us;
    }

    static void delay_us(std::uint32_t us) { detail::delay_us(T, us); }
    static void delay_ms(std::uint32_t ms) { detail::delay_us(T, ms * 1000u); }

    /// One-shot alarm: `cb` runs from the interrupt `delay_us` from now.
    /// Re-arm from inside the callback for a periodic tick.
    [[nodiscard]] static Status arm_alarm(Alarm a, std::uint32_t delay_us, Callback cb) {
        return detail::arm_alarm(T, a, delay_us, cb);
    }
    static void cancel_alarm(Alarm a) { detail::cancel_alarm(T, a); }
};

using Timer0 = Timer<Instance::Timer0>;
using Timer1 = Timer<Instance::Timer1>;

} // namespace rp2350::timer
