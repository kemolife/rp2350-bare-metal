/**
 * @file    rp2350_resets.cpp
 * @brief   RESETS driver — YOUR implementation. Datasheet §7.5 "Subsystem Resets".
 */
#include "rp2350_resets.hpp"

namespace rp2350::resets {

void hold([[maybe_unused]] Block blocks) {
    // TODO(you) §7.5.2 Programmer's Model
    //   1. Get the register block:  auto& r = at<ResetsRegs>(addr::kResets);
    //   2. Set the bits in RESET without touching other peripherals' bits.
    //      Which helper in rp2350.hpp does that in ONE bus write? Why does that
    //      matter if an interrupt handler resets a different peripheral at the same time?
}

void release([[maybe_unused]] Block blocks) {
    // TODO(you) §7.5.2
    //   1. Clear the bits in RESET (atomically, as above).
    //   2. Busy-wait until ALL requested bits read 1 in RESET_DONE.
    //      Question: why can't you touch the peripheral right after step 1?
}

bool is_released([[maybe_unused]] Block blocks) {
    // TODO(you): compare RESET_DONE against mask(blocks).
    return false;
}

} // namespace rp2350::resets
