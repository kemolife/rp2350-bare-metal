#pragma once

#include <stdbool.h>
#include <stdint.h>

#define LED_PIN    15u
#define BUTTON_PIN 14u

void gpio_output_init(uint32_t pin);
void gpio_input_init(uint32_t pin);
void gpio_set(uint32_t pin, bool value);
bool gpio_get(uint32_t pin);