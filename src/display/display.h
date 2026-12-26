/**
 * @file display.h
 * @brief Renders the last photo on the 128x64 SSD1306 OLED.
 *
 * Takes an 8-bit grayscale frame of any size, scales it to 128x64
 * (cropping the sides to keep the 2:1 aspect of the panel) and converts it
 * to the 1-bit framebuffer of the panel using ordered Bayer dithering.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise the OLED (via ssd1306_init) and show an empty screen.
 * @return ESP_OK on success.
 */
esp_err_t display_init(void);

/** @brief Switch the panel off and free the bus. */
void display_deinit(void);

/**
 * @brief Scale + dither a grayscale image and push it to the OLED.
 *
 * @param gray Row-major 8-bit grayscale pixels, `w * h` bytes.
 * @param w    Source width.
 * @param h    Source height.
 * @return ESP_OK on success.
 */
esp_err_t display_show_gray(const uint8_t *gray, size_t w, size_t h);

/**
 * @brief Show a "no photo yet" placeholder (frame with a diagonal cross).
 * @return ESP_OK on success.
 */
esp_err_t display_show_placeholder(void);

/** @brief true once display_init() has succeeded. */
bool display_is_ready(void);

#ifdef __cplusplus
}
#endif