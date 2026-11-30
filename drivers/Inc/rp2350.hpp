/**
 * @file    rp2350.hpp
 * @brief   RP2350 device header: memory map, register layouts, IRQ numbers.
 *
 * The C++ counterpart of stm32f446xx.h. Everything a driver needs to *find*
 * a register lives here; what the bits *mean* belongs in each driver.
 *
 * Source of truth: RP2350 datasheet (docs/rp2350/rp2350-datasheet.pdf).
 *   - Address map ............... §2.2
 *   - Atomic register access .... §2.1.3
 *   - Register lists ............ "List of Registers" at the end of each chapter
 *
 * Every struct layout below is checked twice:
 *   1. static_assert(offsetof(...)) against the datasheet offsets (this file)
 *   2. against the Pico SDK's generated headers (Src/rp2350_checks.cpp)
 * If a number is wrong, the build fails instead of the board silently doing nothing.
 *
 * Naming: CamelCase types and kConstants on purpose. The Pico SDK defines
 * macros such as SIO_BASE, uart0 and UART0_IRQ; different spelling means
 * this header can be included next to SDK headers without collisions.
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace rp2350 {

using reg32 = volatile std::uint32_t;

// ============================================================================
// Driver return type: the C++ version of DRV_Status_t in stm32f4xx_driver.
// [[nodiscard]]: the compiler warns if a caller ignores an error.
// ============================================================================
enum class [[nodiscard]] Status : std::uint8_t {
    Ok = 0,
    Error,          ///< generic hardware error
    Busy,           ///< peripheral is in use
    Timeout,        ///< a wait loop ran out of time
    Nack,           ///< I2C: address or data not acknowledged
    InvalidArg,     ///< bad pin, baud rate, length, ...
    NotImplemented, ///< skeleton: driver function not written yet
};

// ============================================================================
// Memory map — datasheet §2.2 "Address Map"
// ============================================================================
namespace addr {
inline constexpr std::uintptr_t kClocks    = 0x4001'0000u;
inline constexpr std::uintptr_t kResets    = 0x4002'0000u;
inline constexpr std::uintptr_t kIoBank0   = 0x4002'8000u;
inline constexpr std::uintptr_t kPadsBank0 = 0x4003'8000u;
inline constexpr std::uintptr_t kUart0     = 0x4007'0000u;
inline constexpr std::uintptr_t kUart1     = 0x4007'8000u;
inline constexpr std::uintptr_t kI2c0      = 0x4009'0000u;
inline constexpr std::uintptr_t kI2c1      = 0x4009'8000u;
inline constexpr std::uintptr_t kTimer0    = 0x400b'0000u;
inline constexpr std::uintptr_t kTimer1    = 0x400b'8000u;
inline constexpr std::uintptr_t kSio       = 0xd000'0000u;
inline constexpr std::uintptr_t kPpb       = 0xe000'0000u;  ///< Cortex-M33 private peripheral bus
inline constexpr std::uintptr_t kNvic      = kPpb + 0xe100u;
} // namespace addr

/// Map a register block onto its base address:  auto& r = at<UartRegs>(addr::kUart0);
template <typename Regs>
[[nodiscard]] inline Regs& at(std::uintptr_t base) {
    return *reinterpret_cast<Regs*>(base);
}

// ============================================================================
// Atomic register access — datasheet §2.1.3
//
// Every APB/AHB peripheral register is mirrored three more times:
//   base + 0x1000  XOR  (write 1s to toggle bits)
//   base + 0x2000  SET  (write 1s to set bits)
//   base + 0x3000  CLR  (write 1s to clear bits)
// One bus write, no read-modify-write: safe against interrupts and the other core.
// NOT available on SIO (it has its own SET/CLR/XOR registers instead).
// ============================================================================
namespace alias {
inline constexpr std::uintptr_t kXor = 0x1000u;
inline constexpr std::uintptr_t kSet = 0x2000u;
inline constexpr std::uintptr_t kClr = 0x3000u;
} // namespace alias

inline void atomic_set(reg32& reg, std::uint32_t mask) {
    *reinterpret_cast<reg32*>(reinterpret_cast<std::uintptr_t>(&reg) + alias::kSet) = mask;
}
inline void atomic_clear(reg32& reg, std::uint32_t mask) {
    *reinterpret_cast<reg32*>(reinterpret_cast<std::uintptr_t>(&reg) + alias::kClr) = mask;
}
inline void atomic_xor(reg32& reg, std::uint32_t mask) {
    *reinterpret_cast<reg32*>(reinterpret_cast<std::uintptr_t>(&reg) + alias::kXor) = mask;
}
/// Replace only the bits in `mask` with `value`, using XOR so it is still one atomic write.
inline void atomic_write_masked(reg32& reg, std::uint32_t value, std::uint32_t mask) {
    atomic_xor(reg, (reg ^ value) & mask);
}

// ============================================================================
// Interrupt numbers — datasheet §3.2 "Interrupts", table of IRQ numbers
// ============================================================================
inline constexpr std::uint32_t kNumIrqs      = 52;
inline constexpr std::uint32_t kNvicPrioBits = 4;   ///< M33 on RP2350 implements 4 priority bits -> 16 levels

enum class Irq : std::uint8_t {
    Timer0_0 = 0, Timer0_1 = 1, Timer0_2 = 2, Timer0_3 = 3,
    Timer1_0 = 4, Timer1_1 = 5, Timer1_2 = 6, Timer1_3 = 7,
    IoBank0  = 21,
    Uart0    = 33,
    Uart1    = 34,
    I2c0     = 36,
    I2c1     = 37,
};

// ============================================================================
// Register layouts. Field names follow the datasheet register names in lower case.
// ============================================================================

/// RESETS — §7.5 "Subsystem Resets"
struct ResetsRegs {
    reg32 reset;        // 0x00  1 = held in reset
    reg32 wdsel;        // 0x04
    reg32 reset_done;   // 0x08  1 = out of reset and ready (read-only)
};
static_assert(offsetof(ResetsRegs, reset_done) == 0x08);

/// IO_BANK0 — §9.11.1 "IO - User Bank"
struct GpioStatusCtrl {
    reg32 status;
    reg32 ctrl;         // FUNCSEL[4:0], OUTOVER, OEOVER, INOVER, IRQOVER
};
struct GpioIrqCtrl {
    reg32 inte[6];      // 4 bits per GPIO: LEVEL_LOW, LEVEL_HIGH, EDGE_LOW, EDGE_HIGH
    reg32 intf[6];
    reg32 ints[6];
};
struct IoBank0Regs {
    GpioStatusCtrl io[48];                          // 0x000  GPIOn_STATUS / GPIOn_CTRL
    std::uint32_t  _reserved0[32];                  // 0x180
    reg32          irqsummary[12];                  // 0x200
    reg32          intr[6];                         // 0x230  raw edge latches, write 1 to clear
    GpioIrqCtrl    proc0;                           // 0x248  core 0
    GpioIrqCtrl    proc1;                           // 0x290  core 1
    GpioIrqCtrl    dormant_wake;                    // 0x2d8
};
static_assert(offsetof(IoBank0Regs, io[1].ctrl) == 0x00c);
static_assert(offsetof(IoBank0Regs, intr)       == 0x230);
static_assert(offsetof(IoBank0Regs, proc0.inte) == 0x248);
static_assert(offsetof(IoBank0Regs, proc0.ints) == 0x278);

/// PADS_BANK0 — §9.11.3 "Pad Control - User Bank"
struct PadsBank0Regs {
    reg32 voltage_select;   // 0x00
    reg32 gpio[48];         // 0x04  GPIOn pad: SLEWFAST, SCHMITT, PDE, PUE, DRIVE, IE, OD, ISO
};
static_assert(offsetof(PadsBank0Regs, gpio[0])  == 0x04);
static_assert(offsetof(PadsBank0Regs, gpio[29]) == 0x78);

/// SIO (GPIO part only) — §3.1.3 "GPIO Control", §3.1.11 "List of Registers"
struct SioRegs {
    reg32         cpuid;        // 0x00
    reg32         gpio_in;      // 0x04
    reg32         gpio_hi_in;   // 0x08
    std::uint32_t _reserved0;   // 0x0c
    reg32         gpio_out;     // 0x10
    reg32         gpio_hi_out;  // 0x14
    reg32         gpio_out_set; // 0x18
    reg32         gpio_hi_out_set;
    reg32         gpio_out_clr; // 0x20
    reg32         gpio_hi_out_clr;
    reg32         gpio_out_xor; // 0x28
    reg32         gpio_hi_out_xor;
    reg32         gpio_oe;      // 0x30
    reg32         gpio_hi_oe;
    reg32         gpio_oe_set;  // 0x38
    reg32         gpio_hi_oe_set;
    reg32         gpio_oe_clr;  // 0x40
    reg32         gpio_hi_oe_clr;
    reg32         gpio_oe_xor;  // 0x48
    reg32         gpio_hi_oe_xor;
};
static_assert(offsetof(SioRegs, gpio_out_set)   == 0x18);
static_assert(offsetof(SioRegs, gpio_out_xor)   == 0x28);
static_assert(offsetof(SioRegs, gpio_oe_clr)    == 0x40);
static_assert(offsetof(SioRegs, gpio_hi_oe_xor) == 0x4c);

/// TIMER0 / TIMER1 — §12.8 "System Timers"
struct TimerRegs {
    reg32 timehw;       // 0x00  write high word (write-only)
    reg32 timelw;       // 0x04
    reg32 timehr;       // 0x08  read high word (latched by reading TIMELR)
    reg32 timelr;       // 0x0c  read low word FIRST
    reg32 alarm[4];     // 0x10
    reg32 armed;        // 0x20
    reg32 timerawh;     // 0x24  raw read, no latching
    reg32 timerawl;     // 0x28
    reg32 dbgpause;     // 0x2c
    reg32 pause;        // 0x30
    reg32 locked;       // 0x34
    reg32 source;       // 0x38
    reg32 intr;         // 0x3c  raw interrupts, write 1 to clear
    reg32 inte;         // 0x40
    reg32 intf;         // 0x44
    reg32 ints;         // 0x48
};
static_assert(offsetof(TimerRegs, timerawl) == 0x28);
static_assert(offsetof(TimerRegs, ints)     == 0x48);

/// UART0 / UART1 (ARM PL011) — §12.1.8 "List of Registers"
struct UartRegs {
    reg32         dr;           // 0x00  UARTDR
    reg32         rsr;          // 0x04  UARTRSR / UARTECR
    std::uint32_t _reserved0[4];
    reg32         fr;           // 0x18  UARTFR
    std::uint32_t _reserved1;
    reg32         ilpr;         // 0x20
    reg32         ibrd;         // 0x24  integer baud divisor
    reg32         fbrd;         // 0x28  fractional baud divisor
    reg32         lcr_h;        // 0x2c  line control
    reg32         cr;           // 0x30  control
    reg32         ifls;         // 0x34
    reg32         imsc;         // 0x38  interrupt mask
    reg32         ris;          // 0x3c
    reg32         mis;          // 0x40
    reg32         icr;          // 0x44  interrupt clear
    reg32         dmacr;        // 0x48
};
static_assert(offsetof(UartRegs, fr)    == 0x18);
static_assert(offsetof(UartRegs, lcr_h) == 0x2c);
static_assert(offsetof(UartRegs, dmacr) == 0x48);

/// I2C0 / I2C1 (Synopsys DW_apb_i2c) — §12.2.17 "List of Registers"
struct I2cRegs {
    reg32         ic_con;               // 0x00
    reg32         ic_tar;               // 0x04  target address
    reg32         ic_sar;               // 0x08
    std::uint32_t _reserved0;
    reg32         ic_data_cmd;          // 0x10  data + CMD/STOP/RESTART bits
    reg32         ic_ss_scl_hcnt;       // 0x14
    reg32         ic_ss_scl_lcnt;       // 0x18
    reg32         ic_fs_scl_hcnt;       // 0x1c
    reg32         ic_fs_scl_lcnt;       // 0x20
    std::uint32_t _reserved1[2];
    reg32         ic_intr_stat;         // 0x2c
    reg32         ic_intr_mask;         // 0x30
    reg32         ic_raw_intr_stat;     // 0x34
    reg32         ic_rx_tl;             // 0x38
    reg32         ic_tx_tl;             // 0x3c
    reg32         ic_clr_intr;          // 0x40  read to clear
    reg32         ic_clr_rx_under;
    reg32         ic_clr_rx_over;
    reg32         ic_clr_tx_over;
    reg32         ic_clr_rd_req;
    reg32         ic_clr_tx_abrt;       // 0x54
    reg32         ic_clr_rx_done;
    reg32         ic_clr_activity;
    reg32         ic_clr_stop_det;      // 0x60
    reg32         ic_clr_start_det;
    reg32         ic_clr_gen_call;
    reg32         ic_enable;            // 0x6c
    reg32         ic_status;            // 0x70
    reg32         ic_txflr;             // 0x74
    reg32         ic_rxflr;             // 0x78
    reg32         ic_sda_hold;          // 0x7c
    reg32         ic_tx_abrt_source;    // 0x80
    reg32         ic_slv_data_nack_only;
    reg32         ic_dma_cr;
    reg32         ic_dma_tdlr;
    reg32         ic_dma_rdlr;
    reg32         ic_sda_setup;         // 0x94
    reg32         ic_ack_general_call;
    reg32         ic_enable_status;     // 0x9c
    reg32         ic_fs_spklen;         // 0xa0
    std::uint32_t _reserved2;
    reg32         ic_clr_restart_det;   // 0xa8
    std::uint32_t _reserved3[18];
    reg32         ic_comp_param_1;      // 0xf4
    reg32         ic_comp_version;
    reg32         ic_comp_type;         // 0xfc
};
static_assert(offsetof(I2cRegs, ic_enable)          == 0x6c);
static_assert(offsetof(I2cRegs, ic_tx_abrt_source)  == 0x80);
static_assert(offsetof(I2cRegs, ic_clr_restart_det) == 0xa8);
static_assert(offsetof(I2cRegs, ic_comp_type)       == 0xfc);

/// NVIC (Armv8-M, starts at PPB + 0xE100) — Armv8-M Architecture Reference Manual, "NVIC"
struct NvicRegs {
    reg32         iser[16];         // 0x000  set-enable    (abs 0xE000E100)
    std::uint32_t _reserved0[16];
    reg32         icer[16];         // 0x080  clear-enable  (abs 0xE000E180)
    std::uint32_t _reserved1[16];
    reg32         ispr[16];         // 0x100  set-pending
    std::uint32_t _reserved2[16];
    reg32         icpr[16];         // 0x180  clear-pending
    std::uint32_t _reserved3[16];
    reg32         iabr[16];         // 0x200  active
    std::uint32_t _reserved4[16];
    reg32         itns[16];         // 0x280  target non-secure
    std::uint32_t _reserved5[16];
    volatile std::uint8_t ipr[496]; // 0x300  priority, one BYTE per IRQ (abs 0xE000E400)
};
static_assert(offsetof(NvicRegs, icer) == 0x080);
static_assert(offsetof(NvicRegs, ipr)  == 0x300);

// ============================================================================
// Bit definitions
//
// Deliberately NOT complete: finding the bit positions in the datasheet is part
// of writing each driver. Add the constants you need here as you implement a
// driver, one namespace per register, with the datasheet table in a comment.
// ============================================================================
namespace bits {

/// PADS_BANK0 GPIOn — §9.11.3, table "GPIO0 Register"
namespace pad {
inline constexpr std::uint32_t kSlewFast   = 1u << 0;  ///< 1 = fast slew rate
inline constexpr std::uint32_t kSchmitt    = 1u << 1;  ///< input hysteresis
inline constexpr std::uint32_t kPde        = 1u << 2;  ///< pull-down enable
inline constexpr std::uint32_t kPue        = 1u << 3;  ///< pull-up enable
inline constexpr std::uint32_t kDriveShift = 4;
inline constexpr std::uint32_t kDriveMask  = 0x3u << kDriveShift;  ///< DRIVE[5:4]: 2/4/8/12 mA
inline constexpr std::uint32_t kIe         = 1u << 6;  ///< input buffer enable
inline constexpr std::uint32_t kOd         = 1u << 7;  ///< output disable (overrides OE)
inline constexpr std::uint32_t kIso        = 1u << 8;  ///< pad isolation latch; must be cleared after reset (§9.7)
} // namespace pad

/// IO_BANK0 GPIOn_CTRL — §9.11.1, table "GPIO0_CTRL Register"
namespace io_ctrl {
inline constexpr std::uint32_t kFuncselMask = 0x1fu;   ///< FUNCSEL[4:0]
} // namespace io_ctrl

} // namespace bits

} // namespace rp2350
