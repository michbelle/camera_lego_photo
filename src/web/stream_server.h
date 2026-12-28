/**
 * @file stream_server.h
 * @brief Dedicated MJPEG live-stream server (own TCP port).
 *
 * The esp_http_server task is single threaded: a streaming handler would
 * starve every other request (shoot button, last image, ...). The live
 * view therefore runs on its own task and socket, while the control pages
 * stay on port 80 (see web_server.h).
 *
 * The browser shows the stream with
 * `http://<board-ip>:<STREAM_PORT>/stream`.
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"

#include "web/web_server.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the MJPEG stream task (listens on STREAM_PORT).
 * @param cbs Callback table (same one used by web_server_start, copied).
 * @return ESP_OK when the task was started.
 */
esp_err_t stream_server_start(const web_server_cbs_t *cbs);

/** @brief Stop the stream task and close its sockets. */
void stream_server_stop(void);

/** @brief true while the stream server is running. */
bool stream_server_is_running(void);

#ifdef __cplusplus
}
#endif