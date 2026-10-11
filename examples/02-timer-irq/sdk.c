#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/irq.h"

#define LED_PIN 15u
#define ALARM_NUM 0
#define INTERVAL_US 250000u

static void alarm_isr(void) {
    hw_clear_bits(&timer_hw->intr, 1u << ALARM_NUM);   // clear the flag
    timer_hw->alarm[ALARM_NUM] = timer_hw->timerawl + INTERVAL_US;  // rearm
    gpio_xor_mask(1u << LED_PIN);
}

int main(void) {
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    hw_set_bits(&timer_hw->inte, 1u << ALARM_NUM);     // enable in timer
    irq_set_exclusive_handler(TIMER0_IRQ_0, alarm_isr); // vector table
    irq_set_enabled(TIMER0_IRQ_0, true);                // enable in NVIC

    timer_hw->alarm[ALARM_NUM] = timer_hw->timerawl + INTERVAL_US;

    while (true) { }
}