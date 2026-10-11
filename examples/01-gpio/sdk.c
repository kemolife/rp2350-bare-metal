#include "pico/stdlib.h"
#include <hardware/gpio.h>
#include <pico/time.h>

#define LED_PIN 15u
#define BUTTON_PIN 14u

int main(void) {
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    while (true) {
        gpio_put(LED_PIN, 1);
        if (!gpio_get(BUTTON_PIN)) {
            gpio_put(LED_PIN, 0);
        }
        sleep_ms(50);
    }
}
