/**
 * @file    rp2350_timer.cpp
 * @brief   TIMER0 / TIMER1 driver — YOUR implementation. Datasheet §12.8 "System Timers".
 *
 * Read: §12.8.2 Counter, §12.8.3 Alarms, §12.8.4 Programmer's Model (read order!),
 *       §12.8.5 List of Registers. You already did the alarm part in
 *       labs/p2-baremetal/rp2350-timer-irq/isr_registers.c.
 */
#include "rp2350_timer.hpp"

#include "rp2350_nvic.hpp"
#include "rp2350_resets.hpp"

namespace rp2350::timer::detail {

namespace {

/// Register block for an instance: TIMER0 or TIMER1.
[[nodiscard, maybe_unused]] TimerRegs& regs(Instance t) {
    return at<TimerRegs>(t == Instance::Timer0 ? addr::kTimer0 : addr::kTimer1);
}

/// One callback per (timer, alarm). Written in thread mode, read in the ISR.
/// Question for you: does this need `volatile`? What could the optimiser do
/// to the ISR's read if it were a plain array? (Phase 4 preview: std::atomic.)
[[maybe_unused]] Callback g_callbacks[2][4] = {};

} // namespace

Status init([[maybe_unused]] Instance t) {
    // TODO(you)
    //   1. resets::release(Block::Timer0 or Timer1).
    //      Careful: the SDK already uses TIMER0 (alarm 3, sleep_ms). Releasing an
    //      already-released block is harmless; HOLDING it in reset would break the SDK.
    //   2. Check SOURCE = 0 (count the 1 us tick, not clk_sys) and PAUSE = 0.
    //   3. Return Status::Ok.
    return Status::NotImplemented;
}

std::uint64_t now_us([[maybe_unused]] Instance t) {
    // TODO(you) §12.8.4
    //   Read TIMELR first, then TIMEHR, combine into 64 bits.
    //   Why that order? What breaks if an interrupt handler also reads the time
    //   between your two reads? (See the note on concurrent reads in §12.8.4.)
    //   Alternative that is safe from ISRs: TIMERAWH / TIMERAWL with a retry loop.
    return 0;
}

std::uint32_t now_us32([[maybe_unused]] Instance t) {
    // TODO(you): TIMERAWL. One read, no latching side effect.
    return 0;
}

void delay_us([[maybe_unused]] Instance t, [[maybe_unused]] std::uint32_t us) {
    // TODO(you): busy-wait with a wrap-safe comparison:
    //   const auto start = now_us32(t);
    //   while (static_cast<std::uint32_t>(now_us32(t) - start) < us) { }
    //   Why does unsigned subtraction keep working when TIMERAWL wraps to 0?
}

Status arm_alarm([[maybe_unused]] Instance t, [[maybe_unused]] Alarm a,
                 [[maybe_unused]] std::uint32_t delay_us, [[maybe_unused]] Callback cb) {
    // TODO(you) §12.8.3
    //   1. Refuse Timer0 + Alarm::A3 (owned by the SDK) and cb == nullptr -> InvalidArg.
    //   2. Store cb in g_callbacks.
    //   3. Clear any stale flag: INTR is write-1-to-clear.
    //   4. Enable the alarm's bit in INTE (atomically).
    //   5. nvic::enable() the matching IRQ:  Timer0_0 + alarm  /  Timer1_0 + alarm.
    //   6. Write ALARMn = now_us32() + delay_us. Writing ALARMn ARMS it.
    //   Logic analyzer: toggle a pin in the callback and measure the period.
    return Status::NotImplemented;
}

void cancel_alarm([[maybe_unused]] Instance t, [[maybe_unused]] Alarm a) {
    // TODO(you): write the alarm's bit to ARMED (write-1-to-disarm), clear INTE bit,
    //            clear the callback.
}

void on_irq([[maybe_unused]] Instance t, [[maybe_unused]] Alarm a) {
    // TODO(you)
    //   1. Clear the alarm's bit in INTR FIRST. What happens if you forget?
    //   2. Call the stored callback if it is not nullptr.
}

} // namespace rp2350::timer::detail

// ----------------------------------------------------------------------------
// Interrupt vectors. The SDK's crt0 vector table holds a WEAK symbol isr_irqN for
// every IRQ number; defining a strong one here replaces it at link time.
// extern "C": the table expects the plain C symbol name, not a C++-mangled one.
// isr_irq3 (TIMER0 alarm 3) is deliberately absent: the SDK owns it.
// ----------------------------------------------------------------------------
using rp2350::timer::Alarm;
using rp2350::timer::Instance;
using rp2350::timer::detail::on_irq;

extern "C" {
void isr_irq0() { on_irq(Instance::Timer0, Alarm::A0); }
void isr_irq1() { on_irq(Instance::Timer0, Alarm::A1); }
void isr_irq2() { on_irq(Instance::Timer0, Alarm::A2); }
void isr_irq4() { on_irq(Instance::Timer1, Alarm::A0); }
void isr_irq5() { on_irq(Instance::Timer1, Alarm::A1); }
void isr_irq6() { on_irq(Instance::Timer1, Alarm::A2); }
void isr_irq7() { on_irq(Instance::Timer1, Alarm::A3); }
}
