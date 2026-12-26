/**
 * @file button.h
 * @brief Debounced push button on a GPIO.
 *
 * The button is polled with a one-shot software debounce timer and reports
 * a single callback per physical press.
 */
#pragma once

#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Signature of the "button pressed" callback. */
typedef void button_cb_fn(void *arg);

/**
 * @brief Configure the GPIO and start watching the button.
 *
 * @param gpio         GPIO number to use.
 * @param active_level 1 = pressed reads HIGH, 0 = pressed reads LOW.
 * @param use_internal_pull Enable the matching internal pull resistor.
 * @param debounce_ms  Debounce interval in milliseconds.
 * @param cb           Function called on every accepted press.
 * @param arg          Opaque pointer forwarded to cb.
 * @return ESP_OK on success.
 */
esp_err_t button_init(gpio_num_t gpio, int active_level, int use_internal_pull,
                      int debounce_ms, button_cb_fn *cb, void *arg);

/** @brief Stop watching and release the timer. */
void button_deinit(void);

#ifdef __cplusplus
}
#endif