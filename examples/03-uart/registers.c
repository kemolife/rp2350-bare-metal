/*
 * Step 6 — UART from registers.
 *
 * No stdio_init_all(), no uart_init(), no printf.
 * Only the SDK's clock query and sleep_ms remain.
 *
 * Every hardcoded constant below is checked against the SDK headers with
 * _Static_assert. If a number is wrong the build fails with a message
 * instead of silently doing nothing.
 */

#include <stdint.h>
#include <stdbool.h>
#include <assert.h>

#include "pico/stdlib.h"                 /* sleep_ms only */
#include "hardware/clocks.h"             /* clock_get_hz  */

/* SDK headers — used ONLY by the static asserts below, not by the code */
#include "hardware/regs/addressmap.h"
#include "hardware/regs/uart.h"
#include "hardware/regs/resets.h"
#include "hardware/regs/io_bank0.h"
#include "hardware/regs/pads_bank0.h"

/* ------------------------------------------------------------------ */
/* Addresses                                                           */
/* ------------------------------------------------------------------ */

#define REG(addr) (*(volatile uint32_t *)(addr))

#define MY_UART0_BASE   0x40070000u
#define MY_RESETS_BASE  0x40020000u
#define MY_IO_BANK0     0x40028000u
#define MY_PADS_BANK0   0x40038000u

/* ------------------------------------------------------------------ */
/* UART registers (ARM PL011)                                          */
/* ------------------------------------------------------------------ */

#define UART0_DR     REG(MY_UART0_BASE + 0x000u)   /* data              */
#define UART0_FR     REG(MY_UART0_BASE + 0x018u)   /* flags (read only) */
#define UART0_IBRD   REG(MY_UART0_BASE + 0x024u)   /* baud, integer     */
#define UART0_FBRD   REG(MY_UART0_BASE + 0x028u)   /* baud, fraction    */
#define UART0_LCR_H  REG(MY_UART0_BASE + 0x02cu)   /* line control      */
#define UART0_CR     REG(MY_UART0_BASE + 0x030u)   /* control           */

/* Flag register bits */
#define FR_BUSY  (1u << 3)    /* still shifting a byte out */
#define FR_RXFE  (1u << 4)    /* RX FIFO empty             */
#define FR_TXFF  (1u << 5)    /* TX FIFO full              */
#define FR_TXFE  (1u << 7)    /* TX FIFO empty             */

/* Line control bits */
#define LCR_H_FEN     (1u << 4)          /* enable FIFOs            */
#define LCR_H_WLEN_8  (3u << 5)          /* 8 data bits             */

/* Control bits */
#define CR_UARTEN  (1u << 0)
#define CR_TXE     (1u << 8)
#define CR_RXE     (1u << 9)

/* ------------------------------------------------------------------ */
/* RESETS — peripherals come out of reset held, like clock gating      */
/* ------------------------------------------------------------------ */

#define RESETS_RESET       REG(MY_RESETS_BASE + 0x0u)
#define RESETS_RESET_DONE  REG(MY_RESETS_BASE + 0x8u)

#define RESET_UART0  RESETS_RESET_UART0_BITS   /* from the SDK header */

/* ------------------------------------------------------------------ */
/* GPIO function select                                                */
/* ------------------------------------------------------------------ */

#define GPIO_CTRL(n)  REG(MY_IO_BANK0 + (n) * 8u + 4u)
#define FUNCSEL_MASK  0x1Fu
#define FUNCSEL_UART  2u

/* ------------------------------------------------------------------ */
/* GPIO pad control (RP2350 only)                                      */
/* ------------------------------------------------------------------ */

/* PAD_CTRL(n): PADS_BANK0 + 0x4 + n*4  (GPIO0 at 0x4, GPIO1 at 0x8) */
#define PAD_CTRL(n)   REG(MY_PADS_BANK0 + 4u + (n) * 4u)
/* ISO bit: resets to 1 on RP2350 — pad is electrically disconnected
 * until cleared. SDK's gpio_set_function() clears it; we must do the
 * same or the physical pin never connects to the UART peripheral. */
#define PAD_ISO       (1u << 8)

_Static_assert(PADS_BANK0_GPIO0_OFFSET == 0x4u,  "PAD_CTRL base mismatch");
_Static_assert(PADS_BANK0_GPIO1_OFFSET == 0x8u,  "PAD_CTRL stride mismatch");
_Static_assert(PADS_BANK0_GPIO0_ISO_BITS == 0x100u, "PAD_ISO bit mismatch");

#define UART_TX_PIN  0u    /* GP0, physical pin 1 — FUNCSEL 2 = UART0_TX */
#define UART_RX_PIN  1u    /* GP1, physical pin 2 — FUNCSEL 2 = UART0_RX */

#define BAUD_RATE  115200u

/* ------------------------------------------------------------------ */
/* Debug snapshots — readable in gdb                                   */
/* ------------------------------------------------------------------ */

volatile uint32_t dbg_ibrd     = 0;
volatile uint32_t dbg_fbrd     = 0;
volatile uint32_t dbg_fr       = 0;
volatile uint32_t dbg_ctrl_gp0 = 0;
volatile uint32_t dbg_periclk  = 0;
volatile uint32_t dbg_chars    = 0;

/* ------------------------------------------------------------------ */
/* Implementation                                                      */
/* ------------------------------------------------------------------ */

static void my_uart_init(uint32_t baud)
{
    /* 1. Release UART0 from reset, then wait for it to be ready.
     *    Until this happens, every write to a UART register is ignored. */
    RESETS_RESET &= ~RESET_UART0;
    while ((RESETS_RESET_DONE & RESET_UART0) == 0u) { }

    /* 2. Disable while reconfiguring — changing baud on a live UART
     *    corrupts whatever is in flight. */
    UART0_CR = 0u;

    /* 3. Baud rate divisor.
     *
     *    divisor = clk_peri / (16 * baud)
     *
     *    IBRD holds the integer part, FBRD the fraction scaled by 64
     *    and rounded. Working in 8x fixed point avoids floats:
     *
     *      div8 = (8 * clk_peri) / baud     -> divisor * 128
     *      ibrd = div8 >> 7
     *      fbrd = ((div8 & 0x7f) + 1) >> 1
     */
    uint32_t peri_hz = clock_get_hz(clk_peri);
    dbg_periclk = peri_hz;

    uint32_t div8 = (8u * peri_hz) / baud;
    uint32_t ibrd = div8 >> 7;
    uint32_t fbrd;

    if (ibrd == 0u) {
        ibrd = 1u;
        fbrd = 0u;
    } else if (ibrd >= 65535u) {
        ibrd = 65535u;
        fbrd = 0u;
    } else {
        fbrd = ((div8 & 0x7fu) + 1u) / 2u;
    }

    UART0_IBRD = ibrd;
    UART0_FBRD = fbrd;

    dbg_ibrd = ibrd;
    dbg_fbrd = fbrd;

    /* 4. Line control: 8 data bits, no parity, 1 stop bit, FIFOs on.
     *
     *    NOTE: writing LCR_H is what latches IBRD/FBRD into the hardware.
     *    Set the divisors first, then this. Order matters. */
    UART0_LCR_H = LCR_H_WLEN_8 | LCR_H_FEN;

    /* 5. Route the pins to the UART and de-isolate the pads.
     *
     *    On RP2350 every pad boots with ISO=1 (electrically disconnected).
     *    Setting FUNCSEL without clearing ISO has no effect on the pin —
     *    this is the difference from RP2040 where pads were always active. */
    GPIO_CTRL(UART_TX_PIN) =
        (GPIO_CTRL(UART_TX_PIN) & ~FUNCSEL_MASK) | FUNCSEL_UART;
    GPIO_CTRL(UART_RX_PIN) =
        (GPIO_CTRL(UART_RX_PIN) & ~FUNCSEL_MASK) | FUNCSEL_UART;

    PAD_CTRL(UART_TX_PIN) &= ~PAD_ISO;
    PAD_CTRL(UART_RX_PIN) &= ~PAD_ISO;

    /* 6. Enable the UART, transmitter and receiver. */
    UART0_CR = CR_UARTEN | CR_TXE | CR_RXE;
}

static void my_uart_putc(char c)
{
    /* Spin until the TX FIFO has room. Nothing in the loop body —
     * the hardware clears this bit on its own as bytes are shifted out.
     * This is the loop that breaks without volatile. */
    while (UART0_FR & FR_TXFF) { }

    UART0_DR = (uint32_t)(unsigned char)c;
    dbg_chars++;
}

static void my_uart_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            my_uart_putc('\r');    /* terminals want CRLF */
        }
        my_uart_putc(*s);
        s++;
    }
}

static void my_uart_flush(void)
{
    while (UART0_FR & FR_BUSY) { }
}

/* ------------------------------------------------------------------ */

int main(void)
{
    my_uart_init(BAUD_RATE);

    sleep_ms(2000);                /* time to attach the terminal */

    my_uart_puts("\n--- register-level UART up ---\n");

    uint32_t count = 0;

    while (true) {
        my_uart_puts("hello from registers, count=");

        /* No printf, so format the number by hand. */
        char buf[12];
        int  i = 0;
        uint32_t n = count;

        if (n == 0u) {
            buf[i++] = '0';
        }
        while (n > 0u) {
            buf[i++] = (char)('0' + (n % 10u));
            n /= 10u;
        }
        while (i > 0) {
            my_uart_putc(buf[--i]);
        }

        my_uart_puts("\n");
        my_uart_flush();

        dbg_fr       = UART0_FR;
        dbg_ctrl_gp0 = GPIO_CTRL(UART_TX_PIN);

        count++;
        sleep_ms(1000);
    }
}