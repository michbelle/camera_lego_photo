/**
 * @file main.c
 * @brief Application entry point: wires the selected modules together.
 *
 * The firmware is organised as independent modules (camera, sdcard,
 * button, display, web). Each one can be switched on or off in
 * app_config.h; this file only initialises the enabled ones and connects
 * their callbacks, so removing a module never breaks the others.
 *
 * @par Data flow
 * @verbatim
 *  button ──► app_shoot() ──► camera ──► sdcard   (JPEG saved)
 *                                │
 *  web /shoot ───────────────────┘        └──► display (grayscale preview)
 *  web /capture       ◄── camera
 *  stream :81 /stream ◄── camera (own task, never blocks port 80)
 *  web /last.jpg      ◄── last saved photo
 * @endverbatim
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_heap_caps.h"
#include "esp_log.h"

#include "app_config.h"

#if FEATURE_SD || FEATURE_DISPLAY || FEATURE_WEB
#if !FEATURE_CAMERA
#error "The SD, display and web modules need FEATURE_CAMERA 1"
#endif
#endif

#if FEATURE_CAMERA
#include "cam/cam.h"
#endif
#if FEATURE_SD
#include "storage/sdcard.h"
#endif
#if FEATURE_BUTTON
#include "button/button.h"
#endif
#if FEATURE_DISPLAY
#include "display/display.h"
#endif
#if FEATURE_WEB
#include "web/web_server.h"
#include "web/stream_server.h"
#include "web/wifi_manager.h"
#endif

static const char *TAG = "app";

#if FEATURE_BUTTON || FEATURE_WEB
/** @brief RAM copy of the newest photo (serves /last.jpg). */
static uint8_t *s_last_buf = NULL;
/** @brief Size of the RAM copy. */
static size_t s_last_len = 0;
#endif

#if FEATURE_BUTTON || FEATURE_WEB
/**
 * @brief Capture a still and refresh the "last photo" cache.
 * @param[out] len  Length of the JPEG.
 * @return Pointer to the JPEG, or NULL. Caller must camera_release() it.
 */
static const uint8_t *app_capture_still(size_t *len)
{
#if FEATURE_CAMERA
    const uint8_t *buf = camera_capture_jpeg(len);
    if (buf == NULL) {
        return NULL;
    }

    /* Keep a private copy so the camera can be released immediately. */
    uint8_t *copy = malloc(*len);
    if (copy) {
        memcpy(copy, buf, *len);
        free(s_last_buf);
        s_last_buf = copy;
        s_last_len = *len;
    }
    return buf;
#else
    (void)len;
    return NULL;
#endif
}
#endif /* FEATURE_BUTTON || FEATURE_WEB */

#if FEATURE_BUTTON || FEATURE_WEB
/**
 * @brief Take a photo: save it to the SD card and show it on the OLED.
 * @return ESP_OK on success.
 */
static esp_err_t app_shoot(void)
{
#if FEATURE_CAMERA
    esp_err_t err = ESP_OK;
    size_t len = 0;
    const uint8_t *jpeg = app_capture_still(&len);   /* also fills the RAM cache */
    if (jpeg == NULL) {
        err = ESP_FAIL;
    }

#if FEATURE_SD
    if (err == ESP_OK && sdcard_is_mounted()) {
        char path[64];
        /* Prefer the RAM copy so the sensor is free again as soon as
           possible; the stream server can capture while we write. */
        const uint8_t *data = s_last_buf ? s_last_buf : jpeg;
        err = sdcard_save_jpeg(data, len, path, sizeof(path));
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "photo saved: %s", path);
        }
    }
#endif

    camera_release();          /* sensor free again */

#if FEATURE_DISPLAY
    if (err == ESP_OK && display_is_ready()) {
        uint8_t *gray = NULL;
        size_t w = 0, h = 0;
        if (camera_capture_grayscale(&gray, &w, &h) == ESP_OK) {
            display_show_gray(gray, w, h);
            free(gray);
        }
    }
#endif

    ESP_LOGI(TAG, "shoot -> %s", esp_err_to_name(err));
    return err;
#else
    return ESP_ERR_NOT_SUPPORTED;
#endif
}
#endif /* FEATURE_BUTTON || FEATURE_WEB */

/* ---- callbacks handed to the web server ------------------------------ */
#if FEATURE_WEB

/**
 * @brief web_server callback: hand out a live frame.
 */
static esp_err_t app_web_capture(const uint8_t **buf, size_t *len)
{
#if FEATURE_CAMERA
    *buf = camera_capture_jpeg(len);
    return *buf ? ESP_OK : ESP_FAIL;
#else
    (void)buf;
    (void)len;
    return ESP_ERR_NOT_SUPPORTED;
#endif
}

/**
 * @brief web_server callback: the frame is no longer needed.
 */
static void app_web_capture_done(void)
{
#if FEATURE_CAMERA
    camera_release();
#endif
}

/**
 * @brief web_server callback: expose the newest saved photo.
 */
static esp_err_t app_web_last(const uint8_t **buf, size_t *len)
{
    if (s_last_buf == NULL) {
        return ESP_ERR_NOT_FOUND;
    }
    *buf = s_last_buf;
    *len = s_last_len;
    return ESP_OK;
}
#endif /* FEATURE_WEB */

#if FEATURE_BUTTON
/**
 * @brief Task wrapper: a photo must not be taken in the timer ISR task.
 * @param arg Unused.
 */
static void app_shoot_task(void *arg)
{
    (void)arg;
    app_shoot();
    vTaskDelete(NULL);
}

/**
 * @brief button callback: press = take a photo.
 */
static void app_button_pressed(void *arg)
{
    (void)arg;
    xTaskCreate(app_shoot_task, "shoot", 8192, NULL, 5, NULL);
}
#endif

void app_main(void)
{
    ESP_LOGI(TAG, "camera_lego_photo starting");

#if FEATURE_CAMERA
    ESP_ERROR_CHECK(camera_init());
#endif

#if FEATURE_SD
    /* A missing/empty card must not stop the rest of the firmware. */
    if (sdcard_mount() != ESP_OK) {
        ESP_LOGW(TAG, "SD card unavailable - photos will not be stored");
    }
#endif

#if FEATURE_DISPLAY
    if (display_init() != ESP_OK) {
        ESP_LOGW(TAG, "OLED unavailable - continuing without display");
    }
#endif

#if FEATURE_WEB
    ESP_ERROR_CHECK(wifi_manager_start());

    web_server_cbs_t cbs = {
        .capture_jpeg = app_web_capture,
        .capture_done = app_web_capture_done,
        .shoot = app_shoot,
        .get_last_jpeg = app_web_last,
    };
    ESP_ERROR_CHECK(web_server_start(&cbs));
    ESP_ERROR_CHECK(stream_server_start(&cbs));
#endif

#if FEATURE_BUTTON
    if (button_init(BUTTON_GPIO, BUTTON_ACTIVE_LEVEL, BUTTON_USE_INTERNAL_PULL,
                    BUTTON_DEBOUNCE_MS, app_button_pressed, NULL) != ESP_OK) {
        ESP_LOGW(TAG, "button init failed");
    }
#endif

    /* ---- ready banner ---- */
    ESP_LOGI(TAG, "---- ready ----");
#if FEATURE_WEB
    ESP_LOGI(TAG, "web interface: http://%s/  (last image: http://%s/last)",
             wifi_manager_ip(), wifi_manager_ip());
    ESP_LOGI(TAG, "live stream: http://%s:%d/stream",
             wifi_manager_ip(), STREAM_PORT);
#endif
#if FEATURE_BUTTON
    ESP_LOGI(TAG, "press the button on GPIO%d to take a photo", BUTTON_GPIO);
#endif
#if !FEATURE_SD
    ESP_LOGI(TAG, "SD storage disabled (FEATURE_SD 0)");
#endif
    (void)CONSOLE_BAUD;
}