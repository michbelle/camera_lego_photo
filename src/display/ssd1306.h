/**
 * @file ssd1306.h
 * @brief Minimal SSD1306 128x64 OLED driver over I2C (new `i2c_master` API).
 *
 * The driver only knows about a 1-bit framebuffer of 128x64 pixels
 * (1024 bytes) - all image processing lives in `display.c`.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Size of one framebuffer in bytes (128 columns * 8 pages). */
#define SSD1306_FB_SIZE (128 * 64 / 8)

/**
 * @brief Initialise the I2C bus and the controller.
 *
 * @param sda       SDA GPIO.
 * @param scl       SCL GPIO.
 * @param freq_hz   Bus speed, e.g. 400000.
 * @param addr      7-bit slave address (usually 0x3C).
 * @return ESP_OK on success.
 */
esp_err_t ssd1306_init(int sda, int scl, uint32_t freq_hz, uint8_t addr);

/** @brief Turn the panel off and release the I2C bus. */
void ssd1306_deinit(void);

/**
 * @brief Push a complete framebuffer to the panel.
 *
 * @param fb 1024-byte buffer in SSD1306 page format
 *           (fb[page * 128 + x] bit n = pixel row page*8+n).
 * @return ESP_OK on success.
 */
esp_err_t ssd1306_write_fb(const uint8_t *fb);

/** @brief Clear the panel to black. */
esp_err_t ssd1306_clear(void);

/** @brief true once ssd1306_init() has succeeded. */
bool ssd1306_is_ready(void);

#ifdef __cplusplus
}
#endif