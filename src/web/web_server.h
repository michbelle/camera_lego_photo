/**
 * @file web_server.h
 * @brief HTTP front end: live view, shoot button, last image.
 *
 * The module is decoupled from the rest of the firmware through the
 * callback table passed to web_server_start(): it never touches the
 * camera, the SD card or the display directly.
 *
 * @par Routes (port 80)
 * | Method    | Path       | Description                          |
 * |-----------|------------|--------------------------------------|
 * | GET       | `/`        | Live view + shoot button             |
 * | GET       | `/last`    | Page with the last saved image       |
 * | GET       | `/capture` | Single JPEG frame                    |
 * | GET       | `/last.jpg`| Last saved JPEG                      |
 * | GET, POST | `/shoot`   | Capture + save + show (JSON answer)  |
 *
 * The MJPEG live stream is served by stream_server.h on STREAM_PORT, so
 * that streaming never blocks the control routes above.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Callback that hands out one JPEG image.
 *
 * @param[out] buf Image bytes (ownership stays with the callee).
 * @param[out] len Image length in bytes.
 * @return ESP_OK when an image is available.
 */
typedef esp_err_t web_jpeg_fn(const uint8_t **buf, size_t *len);

/** @brief Callback that releases an image previously handed out. */
typedef void web_done_fn(void);

/** @brief Callback that performs an action (e.g. take a photo). */
typedef esp_err_t web_action_fn(void);

/**
 * @brief Callbacks the web server uses to reach the application.
 */
typedef struct {
    /** @brief Acquire a live JPEG frame for /capture and /stream. */
    web_jpeg_fn *capture_jpeg;
    /** @brief Release the frame acquired by capture_jpeg. */
    web_done_fn *capture_done;
    /** @brief Take a photo, save it and update the display (POST /shoot). */
    web_action_fn *shoot;
    /** @brief Return the newest saved photo (serves /last.jpg). */
    web_jpeg_fn *get_last_jpeg;
} web_server_cbs_t;

/**
 * @brief Start the HTTP server on port 80.
 * @param cbs Callback table (copied).
 * @return ESP_OK on success.
 */
esp_err_t web_server_start(const web_server_cbs_t *cbs);

/** @brief Stop the HTTP server. */
void web_server_stop(void);

#ifdef __cplusplus
}
#endif