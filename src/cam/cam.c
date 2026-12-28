/**
 * @file cam.c
 * @brief OV2640 camera wrapper implementation.
 */
#include "cam/cam.h"

#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "esp_heap_caps.h"
#include "esp_log.h"

#include "app_config.h"

static const char *TAG = "cam";

/** @brief Serialises sensor access between stream, button and web shoot. */
static SemaphoreHandle_t s_lock = NULL;
/** @brief Currently held frame buffer (NULL when none is held). */
static camera_fb_t *s_fb = NULL;
/** @brief Camera initialised flag. */
static bool s_ready = false;

/** @brief How long a capture waits for the sensor before giving up (ms). */
#define CAM_LOCK_TIMEOUT_MS 5000

esp_err_t camera_init(void)
{
    camera_config_t cfg = {
        .pin_pwdn  = CAM_PIN_PWDN,
        .pin_reset = CAM_PIN_RESET,
        .pin_xclk  = CAM_PIN_XCLK,
        .pin_sccb_sda = CAM_PIN_SIOD,
        .pin_sccb_scl = CAM_PIN_SIOC,

        .pin_d7 = CAM_PIN_D7,
        .pin_d6 = CAM_PIN_D6,
        .pin_d5 = CAM_PIN_D5,
        .pin_d4 = CAM_PIN_D4,
        .pin_d3 = CAM_PIN_D3,
        .pin_d2 = CAM_PIN_D2,
        .pin_d1 = CAM_PIN_D1,
        .pin_d0 = CAM_PIN_D0,

        .pin_vsync = CAM_PIN_VSYNC,
        .pin_href  = CAM_PIN_HREF,
        .pin_pclk  = CAM_PIN_PCLK,

        .xclk_freq_hz = CAM_XCLK_HZ,
        .ledc_timer   = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,

        .pixel_format = PIXFORMAT_JPEG,
        .frame_size   = CAM_FRAME_SIZE,
        .jpeg_quality = CAM_JPEG_QUALITY,
        .fb_count     = CAM_FB_COUNT,
        .fb_location  = CAMERA_FB_IN_PSRAM,
        .grab_mode    = CAMERA_GRAB_LATEST,
    };

    esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "camera init failed: %s", esp_err_to_name(err));
        return err;
    }

    s_lock = xSemaphoreCreateMutex();
    s_ready = true;
    ESP_LOGI(TAG, "camera ready (JPEG q=%d, %d frame buffers in PSRAM)",
             CAM_JPEG_QUALITY, CAM_FB_COUNT);
    return ESP_OK;
}

void camera_deinit(void)
{
    if (s_ready) {
        camera_release();
        esp_camera_deinit();
        if (s_lock) {
            vSemaphoreDelete(s_lock);
            s_lock = NULL;
        }
        s_ready = false;
    }
}

const uint8_t *camera_capture_jpeg(size_t *len)
{
    if (!s_ready) {
        return NULL;
    }
    if (s_lock &&
        xSemaphoreTake(s_lock, pdMS_TO_TICKS(CAM_LOCK_TIMEOUT_MS)) != pdTRUE) {
        ESP_LOGE(TAG, "camera busy (previous frame not released?)");
        return NULL;
    }

    s_fb = esp_camera_fb_get();
    if (s_fb == NULL) {
        ESP_LOGE(TAG, "frame capture failed");
        if (s_lock) { xSemaphoreGive(s_lock); }
        return NULL;
    }
    if (len) {
        *len = s_fb->len;
    }
    return s_fb->buf;
}

void camera_release(void)
{
    /* The frame indicator doubles as "sensor is locked" state: giving the
       mutex back is only valid while a frame is actually held. */
    if (s_fb) {
        esp_camera_fb_return(s_fb);
        s_fb = NULL;
        if (s_lock) { xSemaphoreGive(s_lock); }
    }
}

esp_err_t camera_capture_grayscale(uint8_t **buf, size_t *w, size_t *h)
{
    if (!s_ready || buf == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_lock &&
        xSemaphoreTake(s_lock, pdMS_TO_TICKS(CAM_LOCK_TIMEOUT_MS)) != pdTRUE) {
        ESP_LOGE(TAG, "camera busy");
        return ESP_ERR_TIMEOUT;
    }

    sensor_t *sensor = esp_camera_sensor_get();

    /* Ask the sensor for a tiny grayscale frame: no JPEG decode needed. */
    sensor->set_pixformat(sensor, PIXFORMAT_GRAYSCALE);
    sensor->set_framesize(sensor, FRAMESIZE_QQVGA);   /* 160x120 */

    camera_fb_t *fb = esp_camera_fb_get();
    if (fb == NULL) {
        ESP_LOGE(TAG, "grayscale capture failed");
        sensor->set_framesize(sensor, CAM_FRAME_SIZE);
        sensor->set_pixformat(sensor, PIXFORMAT_JPEG);
        if (s_lock) { xSemaphoreGive(s_lock); }
        return ESP_FAIL;
    }

    size_t n = fb->width * fb->height;
    uint8_t *out = malloc(n);
    if (out) {
        memcpy(out, fb->buf, n);
        *buf = out;
        if (w) { *w = fb->width; }
        if (h) { *h = fb->height; }
    }
    esp_camera_fb_return(fb);

    /* Restore JPEG still mode for the other modules. */
    sensor->set_framesize(sensor, CAM_FRAME_SIZE);
    sensor->set_pixformat(sensor, PIXFORMAT_JPEG);
    if (s_lock) { xSemaphoreGive(s_lock); }

    return out ? ESP_OK : ESP_ERR_NO_MEM;
}

bool camera_is_ready(void)
{
    return s_ready;
}