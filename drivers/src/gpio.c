#include <stdbool.h>
#include <stdint.h>
#define SIO_BASE       0xd0000000u
#define IO_BANK0_BASE  0x40028000u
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


#define FUNCSEL_SIO  5u
#define FUNCSEL_MASK 0x1Fu

#define PAD_ISO (1u << 8)
#define PAD_OD  (1u << 7)
#define PAD_PUE (1u << 3)
#define PAD_IE  (1u << 6)
#define PAD_PDE (1u << 2)

void gpio_output_init(uint32_t pin) {
    SIO_GPIO_OE_CLR  = (1u << pin);
    SIO_GPIO_OUT_CLR = (1u << pin);

    PAD_CTRL(pin) &= ~(PAD_ISO | PAD_OD | PAD_PDE);
    GPIO_CTRL(pin) = (GPIO_CTRL(pin) & ~FUNCSEL_MASK) | FUNCSEL_SIO;

    SIO_GPIO_OE_SET = (1u << pin);
}

void gpio_input_init(uint32_t pin) {
    SIO_GPIO_OE_CLR  = (1u << pin);
    SIO_GPIO_OUT_CLR = (1u << pin);

    PAD_CTRL(pin) &= ~(PAD_ISO | PAD_OD | PAD_PDE);
    PAD_CTRL(pin) |= (PAD_PUE | PAD_IE);
    GPIO_CTRL(pin) = (GPIO_CTRL(pin) & ~FUNCSEL_MASK) | FUNCSEL_SIO;
}

void gpio_set(uint32_t pin, bool value) {
    if (value) {
        SIO_GPIO_OUT_SET = (1u << pin);
    } else {
        SIO_GPIO_OUT_CLR = (1u << pin);
    }
}

bool gpio_get(uint32_t pin) {
    return SIO_GPIO_IN & (1u << pin);
}