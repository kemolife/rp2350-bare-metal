#include "gpio.h"
#include <pico/time.h>

int main() {
    gpio_output_init(LED_PIN);
    gpio_input_init(BUTTON_PIN);

    while (true) {
        gpio_set(LED_PIN, !gpio_get(BUTTON_PIN));
        sleep_ms(50);
    }
}