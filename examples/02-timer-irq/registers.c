#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "pico/stdlib.h"
 
#define REG(a) (*(volatile uint32_t *)(a))
 
/* --- addresses: VERIFY ------------------------------------------- */
#define TIMER0_BASE   0x400b0000u        /* grep TIMER0_BASE  */
#define SIO_BASE      0xd0000000u
#define NVIC_ISER     0xE000E100u        /* ARM core, same on every Cortex-M */
#define TIMER0_IRQ_0  0u                 /* grep TIMER0_IRQ_0_IRQ */
 
/* --- timer registers: VERIFY offsets ------------------------------ */
#define TIMER_TIMERAWL  REG(TIMER0_BASE + 0x28u)   /* raw low 32 bits, µs */
#define TIMER_ALARM0    REG(TIMER0_BASE + 0x10u)
#define TIMER_INTE      REG(TIMER0_BASE + 0x40u)   /* interrupt enable    */
#define TIMER_INTR      REG(TIMER0_BASE + 0x3cu)   /* raw interrupt, W1C  */
 
#define SIO_GPIO_OUT_XOR  REG(SIO_BASE + 0x028u)
 
#define LED_BIT      (1u << 15)
#define INTERVAL_US  250000u
 
/* The name matters: the SDK's vector table has a weak symbol for each
 * IRQ. Defining it here overrides the default with no runtime setup. */
void isr_irq0(void)
{
    TIMER_INTR = 1u;                              /* clear: write 1 */
    TIMER_ALARM0 = TIMER_TIMERAWL + INTERVAL_US;  /* rearm          */
    SIO_GPIO_OUT_XOR = LED_BIT;
}
 
int main(void)
{
    stdio_init_all();
    gpio_init(15);
    gpio_set_dir(15, GPIO_OUT);
 
    TIMER_INTE = 1u;                              /* alarm 0 → IRQ      */
    REG(NVIC_ISER) = 1u << TIMER0_IRQ_0;          /* enable in the NVIC */
    TIMER_ALARM0 = TIMER_TIMERAWL + INTERVAL_US;  /* arm                */
 
    while (true) {
    }
}