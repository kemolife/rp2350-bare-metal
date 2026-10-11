#include <stdint.h>
#include <stdbool.h>
#include "pico/stdlib.h"     // only for sleep_ms; replace later

#define SIO_BASE        0xd0000000u
#define IO_BANK0_BASE   0x40028000u
#define PADS_BANK0_BASE 0x40038000u

#define REG(addr) (*(volatile uint32_t *)(addr))

#define SIO_GPIO_OUT      REG(SIO_BASE + 0x010u)
#define SIO_GPIO_OUT_SET  REG(SIO_BASE + 0x018u)
#define SIO_GPIO_OUT_CLR  REG(SIO_BASE + 0x020u)
#define SIO_GPIO_OUT_XOR  REG(SIO_BASE + 0x028u)
#define SIO_GPIO_OE       REG(SIO_BASE + 0x030u)
#define SIO_GPIO_OE_SET   REG(SIO_BASE + 0x038u)
#define SIO_GPIO_OE_CLR   REG(SIO_BASE + 0x040u)
#define SIO_GPIO_IN       REG(SIO_BASE + 0x004u)

#define GPIO_CTRL(n)  REG(IO_BANK0_BASE + (n) * 8u + 4u)
#define PAD_CTRL(n)   REG(PADS_BANK0_BASE + 0x04u + (n) * 4u)

#define LED_PIN  15u
#define BUTTON_PIN 14u
#define LED_BIT  (1u << LED_PIN)

#define FUNCSEL_SIO  5u
#define FUNCSEL_MASK 0x1Fu

#define PAD_ISO (1u << 8)
#define PAD_OD  (1u << 7)
#define PAD_PUE (1u << 3)
#define PAD_IE  (1u << 6)
#define PAD_PDE (1u << 2)

bool get_gpio(uint32_t pin) {
    return SIO_GPIO_IN & (1u << pin);
}

void set_pulls() {
    PAD_CTRL(BUTTON_PIN) &= ~(PAD_ISO | PAD_OD);
    PAD_CTRL(BUTTON_PIN) |= (PAD_PUE | PAD_IE);
    PAD_CTRL(BUTTON_PIN) &= ~PAD_PDE;
}

int main(void) {
    /* 1. safe starting state */
    SIO_GPIO_OE_CLR  = LED_BIT;
    SIO_GPIO_OUT_CLR = LED_BIT;

    /* 2. pad: clear isolation, enable output */
    PAD_CTRL(LED_PIN) &= ~(PAD_ISO | PAD_OD);

    /* 3. route SIO to the pad */
    GPIO_CTRL(LED_PIN) = (GPIO_CTRL(LED_PIN) & ~FUNCSEL_MASK) | FUNCSEL_SIO;
    GPIO_CTRL(BUTTON_PIN) = (GPIO_CTRL(BUTTON_PIN) & ~FUNCSEL_MASK) | FUNCSEL_SIO;

    /* 4. enable the output driver */
    SIO_GPIO_OE_SET = LED_BIT;
    
    set_pulls();

    while (true) {
        SIO_GPIO_OUT = SIO_GPIO_OUT | LED_BIT;
        if (!get_gpio(BUTTON_PIN)) {
            SIO_GPIO_OUT = SIO_GPIO_OUT & (~LED_BIT);
        }

        sleep_ms(50);
    }
}