/**
 * @file    rp2350_clocks.cpp
 * @brief   Thin wrapper over the SDK clock query (implemented, not an exercise).
 *
 * Later exercise (clocks chapter §8.1): replace this with your own read of the
 * CLOCKS registers, or measure clk_peri with the frequency counter (§8.1.3).
 */
#include "rp2350_clocks.hpp"

#include "hardware/clocks.h"

namespace rp2350::clocks {

std::uint32_t sys_hz()  { return clock_get_hz(clk_sys); }
std::uint32_t peri_hz() { return clock_get_hz(clk_peri); }

} // namespace rp2350::clocks
