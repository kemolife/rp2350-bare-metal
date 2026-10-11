/**
 * @file    rp2350_nvic.cpp
 * @brief   NVIC + PRIMASK — YOUR implementation.
 *
 * Registers: NvicRegs in rp2350.hpp (ISER, ICER, ISPR, ICPR, IPR).
 * Port from stm32f4xx_driver/drivers/Src/stm32f446xx_nvic.c and compare.
 */
#include "rp2350_nvic.hpp"

namespace rp2350::nvic {

void enable([[maybe_unused]] Irq irq) {
    // TODO(you)
    //   n = irq number. Write (1u << (n % 32)) to ISER[n / 32].
    //   Write, not |= : ISER is "write 1 to set, 0 has no effect". What would a
    //   read-modify-write do here, and why is it still wrong?
}

void disable([[maybe_unused]] Irq irq) {
    // TODO(you): same pattern on ICER. Then add a DSB + ISB (inline asm) and find
    //            out in the Armv8-M manual why ARM recommends them after disabling.
}

Status set_priority([[maybe_unused]] Irq irq, [[maybe_unused]] std::uint8_t priority) {
    // TODO(you)
    //   1. Reject priority >= (1 << kNvicPrioBits)  -> Status::InvalidArg
    //   2. IPR is one BYTE per IRQ, and only the TOP kNvicPrioBits bits exist:
    //      ipr[n] = priority << (8 - kNvicPrioBits)
    //      Compare with your STM32 driver: how many priority bits does the
    //      F446 implement? Where does that number come from on each chip?
    return Status::NotImplemented;
}

bool is_pending([[maybe_unused]] Irq irq) {
    // TODO(you): test bit (n % 32) of ISPR[n / 32].
    return false;
}

void clear_pending([[maybe_unused]] Irq irq) {
    // TODO(you): write 1 to the bit in ICPR[n / 32].
}

void wait_for_interrupt() {
    // TODO(you): one Thumb instruction, via inline asm:  __asm volatile ("...");
    //   Multimeter: measure VSYS current with a busy loop vs. with this. Note both.
}

CriticalSection::CriticalSection() : saved_primask_{0} {
    // TODO(you)
    //   1. Read PRIMASK into saved_primask_:  __asm volatile ("mrs %0, primask" : "=r"(...));
    //   2. Disable interrupts:                __asm volatile ("cpsid i" ::: "memory");
    //   Why the "memory" clobber? (Hint: the compiler must not move memory
    //   accesses across this line.)
}

CriticalSection::~CriticalSection() {
    // TODO(you): restore PRIMASK from saved_primask_ with "msr primask, %0".
    //            Do NOT just "cpsie i": that breaks nested critical sections.
}

} // namespace rp2350::nvic
