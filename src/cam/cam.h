/**
 * @file cam.h
 * @brief OV2640 camera wrapper (still capture and grayscale preview).
 *
 * Thin, self-contained layer around `esp_camera.h`. Other modules never
 * talk to the sensor directly - they ask this module for a frame.
 *
 * All captures are serialised with an internal mutex, so the live stream,
 * the shutter button and the web interface can share the sensor safely.
 * Every successful capture must be paired with exactly one camera_release().
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_camera.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise the camera driver with the pins from app_config.h.
 * @return ESP_OK on success, ESP_FAIL when the sensor is not found.
 */
esp_err_t camera_init(void);

/** @brief Release the camera driver. */
void camera_deinit(void);

/**
 * @brief Grab one JPEG frame (still size, see CAM_FRAME_SIZE).
 *
 * The returned buffer belongs to the driver and the camera stays locked
 * until camera_release() is called: exactly one frame may be held at a
 * time, no matter which module captured it.
 *
 * @param[out] len  Size of the JPEG in bytes.
 * @return Pointer to the JPEG data, or NULL on failure.
 */
const uint8_t *camera_capture_jpeg(size_t *len);

/** @brief Release a frame previously returned by camera_capture_jpeg(). */
void camera_release(void);

/**
 * @brief Grab one 8-bit grayscale frame at QQVGA (160x120) for the OLED.
 *
 * Used by the display module; small enough to be scaled down quickly.
 *
 * @param[out] buf  Newly allocated grayscale buffer (free with free()).
 * @param[out] w    Frame width in pixels.
 * @param[out] h    Frame height in pixels.
 * @return ESP_OK on success.
 */
esp_err_t camera_capture_grayscale(uint8_t **buf, size_t *w, size_t *h);

/** @brief true once camera_init() has succeeded. */
bool camera_is_ready(void);

#ifdef __cplusplus
}
#endif