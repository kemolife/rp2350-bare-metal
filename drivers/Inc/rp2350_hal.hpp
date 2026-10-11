/**
 * @file    rp2350_hal.hpp
 * @brief   Umbrella header: an application only needs  #include "rp2350_hal.hpp"
 *
 * Same role as the driver includes at the end of stm32f446xx.h, kept in its own
 * file so the device header stays a pure register map.
 */
#pragma once

#include "rp2350.hpp"
#include "rp2350_clocks.hpp"
#include "rp2350_gpio.hpp"
#include "rp2350_i2c.hpp"
#include "rp2350_nvic.hpp"
#include "rp2350_resets.hpp"
#include "rp2350_timer.hpp"
#include "rp2350_uart.hpp"
