/**
 * @file    rp2350_checks.cpp
 * @brief   Compile-time cross-check of rp2350.hpp against the Pico SDK headers.
 *
 * Generates no code. The SDK's register headers are generated from the
 * chip's SVD file, so they are an independent second source next to the
 * datasheet. If any address or offset in rp2350.hpp is wrong, the build
 * stops here with a readable message.
 *
 * This is the ONLY driver file allowed to include SDK register headers.
 */
#include "rp2350.hpp"
#include "rp2350_resets.hpp"

#include "hardware/regs/addressmap.h"
#include "hardware/regs/intctrl.h"
#include "hardware/regs/m33.h"
#include "hardware/regs/pads_bank0.h"
#include "hardware/regs/resets.h"
#include "hardware/structs/i2c.h"
#include "hardware/structs/io_bank0.h"
#include "hardware/structs/pads_bank0.h"
#include "hardware/structs/resets.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/timer.h"
#include "hardware/structs/uart.h"

namespace rp2350 {

// ---- Base addresses -------------------------------------------------------
static_assert(addr::kClocks    == CLOCKS_BASE);
static_assert(addr::kResets    == RESETS_BASE);
static_assert(addr::kIoBank0   == IO_BANK0_BASE);
static_assert(addr::kPadsBank0 == PADS_BANK0_BASE);
static_assert(addr::kUart0     == UART0_BASE);
static_assert(addr::kUart1     == UART1_BASE);
static_assert(addr::kI2c0      == I2C0_BASE);
static_assert(addr::kI2c1      == I2C1_BASE);
static_assert(addr::kTimer0    == TIMER0_BASE);
static_assert(addr::kTimer1    == TIMER1_BASE);
static_assert(addr::kSio       == SIO_BASE);
static_assert(addr::kPpb       == PPB_BASE);
static_assert(addr::kNvic      == PPB_BASE + M33_NVIC_ISER0_OFFSET);

// ---- IRQ numbers ------------------------------------------------------------
static_assert(static_cast<unsigned>(Irq::Timer0_0) == TIMER0_IRQ_0);
static_assert(static_cast<unsigned>(Irq::Timer1_0) == TIMER1_IRQ_0);
static_assert(static_cast<unsigned>(Irq::IoBank0)  == IO_IRQ_BANK0);
static_assert(static_cast<unsigned>(Irq::Uart0)    == UART0_IRQ);
static_assert(static_cast<unsigned>(Irq::Uart1)    == UART1_IRQ);
static_assert(static_cast<unsigned>(Irq::I2c0)     == I2C0_IRQ);
static_assert(static_cast<unsigned>(Irq::I2c1)     == I2C1_IRQ);
static_assert(kNumIrqs == NUM_IRQS);

// ---- RESETS bits -------------------------------------------------------------
static_assert(resets::mask(resets::Block::I2c0)      == RESETS_RESET_I2C0_BITS);
static_assert(resets::mask(resets::Block::I2c1)      == RESETS_RESET_I2C1_BITS);
static_assert(resets::mask(resets::Block::IoBank0)   == RESETS_RESET_IO_BANK0_BITS);
static_assert(resets::mask(resets::Block::PadsBank0) == RESETS_RESET_PADS_BANK0_BITS);
static_assert(resets::mask(resets::Block::Timer0)    == RESETS_RESET_TIMER0_BITS);
static_assert(resets::mask(resets::Block::Timer1)    == RESETS_RESET_TIMER1_BITS);
static_assert(resets::mask(resets::Block::Uart0)     == RESETS_RESET_UART0_BITS);
static_assert(resets::mask(resets::Block::Uart1)     == RESETS_RESET_UART1_BITS);

// ---- Bit definitions (add a check for every constant you add to rp2350.hpp) --
static_assert(bits::pad::kIso == PADS_BANK0_GPIO0_ISO_BITS);

// ---- Register layouts: same size, same offsets as the SDK structs -------------
#define RP_SAME_OFFSET(mine, theirs, field_mine, field_theirs) \
    static_assert(offsetof(mine, field_mine) == offsetof(theirs, field_theirs), \
                  #mine "::" #field_mine " does not match the SDK")

RP_SAME_OFFSET(ResetsRegs, resets_hw_t, reset_done, reset_done);

RP_SAME_OFFSET(IoBank0Regs, io_bank0_hw_t, io[29].ctrl, io[29].ctrl);
RP_SAME_OFFSET(IoBank0Regs, io_bank0_hw_t, intr, intr);
RP_SAME_OFFSET(IoBank0Regs, io_bank0_hw_t, proc0.inte, proc0_irq_ctrl.inte);
RP_SAME_OFFSET(IoBank0Regs, io_bank0_hw_t, proc1.inte, proc1_irq_ctrl.inte);
RP_SAME_OFFSET(IoBank0Regs, io_bank0_hw_t, dormant_wake.ints, dormant_wake_irq_ctrl.ints);

RP_SAME_OFFSET(PadsBank0Regs, pads_bank0_hw_t, gpio[29], io[29]);

RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_in, gpio_in);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_out_set, gpio_set);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_out_clr, gpio_clr);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_out_xor, gpio_togl);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_oe_set, gpio_oe_set);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_oe_clr, gpio_oe_clr);
RP_SAME_OFFSET(SioRegs, sio_hw_t, gpio_hi_oe_xor, gpio_hi_oe_togl);

static_assert(sizeof(TimerRegs) == sizeof(timer_hw_t));
RP_SAME_OFFSET(TimerRegs, timer_hw_t, alarm[3], alarm[3]);
RP_SAME_OFFSET(TimerRegs, timer_hw_t, timerawl, timerawl);
RP_SAME_OFFSET(TimerRegs, timer_hw_t, ints, ints);

static_assert(sizeof(UartRegs) == sizeof(uart_hw_t));
RP_SAME_OFFSET(UartRegs, uart_hw_t, fr, fr);
RP_SAME_OFFSET(UartRegs, uart_hw_t, ibrd, ibrd);
RP_SAME_OFFSET(UartRegs, uart_hw_t, icr, icr);

static_assert(sizeof(I2cRegs) == sizeof(i2c_hw_t));
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_data_cmd, data_cmd);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_raw_intr_stat, raw_intr_stat);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_clr_tx_abrt, clr_tx_abrt);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_enable, enable);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_tx_abrt_source, tx_abrt_source);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_fs_spklen, fs_spklen);
RP_SAME_OFFSET(I2cRegs, i2c_hw_t, ic_comp_type, comp_type);

// NVIC: compare absolute addresses with the SDK's M33 register offsets
static_assert(addr::kNvic + offsetof(NvicRegs, icer) == PPB_BASE + M33_NVIC_ICER0_OFFSET);
static_assert(addr::kNvic + offsetof(NvicRegs, ispr) == PPB_BASE + M33_NVIC_ISPR0_OFFSET);
static_assert(addr::kNvic + offsetof(NvicRegs, icpr) == PPB_BASE + M33_NVIC_ICPR0_OFFSET);
static_assert(addr::kNvic + offsetof(NvicRegs, iabr) == PPB_BASE + M33_NVIC_IABR0_OFFSET);
static_assert(addr::kNvic + offsetof(NvicRegs, itns) == PPB_BASE + M33_NVIC_ITNS0_OFFSET);
static_assert(addr::kNvic + offsetof(NvicRegs, ipr)  == PPB_BASE + M33_NVIC_IPR0_OFFSET);

#undef RP_SAME_OFFSET

} // namespace rp2350
