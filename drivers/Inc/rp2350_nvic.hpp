/**
 * @file    rp2350_nvic.hpp
 * @brief   Cortex-M33 interrupt controller + CPU interrupt masking.
 *
 * Read: datasheet §3.2 "Interrupts" (IRQ numbers), Armv8-M Architecture
 * Reference Manual "Nested Vectored Interrupt Controller", and your own
 * stm32f446xx_nvic.c: the NVIC is ARM's, so it works the same on both chips.
 * Only the IRQ numbers and the number of priority bits differ.
 */
#pragma once

#include "rp2350.hpp"

namespace rp2350::nvic {

void enable(Irq irq);
void disable(Irq irq);

/// 0 = highest priority, 15 = lowest (RP2350 implements 4 priority bits).
[[nodiscard]] Status set_priority(Irq irq, std::uint8_t priority);

[[nodiscard]] bool is_pending(Irq irq);
void clear_pending(Irq irq);

/// Sleep the core until the next interrupt (use instead of an empty while(true)).
void wait_for_interrupt();

/**
 * RAII critical section: interrupts are masked while the object lives.
 *
 *     {
 *         nvic::CriticalSection lock;   // interrupts off
 *         shared_counter++;
 *     }                                 // destructor: previous state restored
 *
 * Same idea as a database transaction in PHP: begin in the constructor,
 * commit in the destructor, and you can't forget the "commit" on an early return.
 * Nesting is safe because the destructor restores the PREVIOUS state instead of
 * blindly re-enabling interrupts.
 */
class CriticalSection {
public:
    CriticalSection();
    ~CriticalSection();

    CriticalSection(const CriticalSection&)            = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;

private:
    std::uint32_t saved_primask_;
};

} // namespace rp2350::nvic
