/**
 * @file web_server.c
 * @brief HTTP front end implementation (esp_http_server).
 */
#include "web/web_server.h"

#include <stdio.h>
#include <string.h>

#include "esp_http_server.h"
#include "esp_log.h"

#include "web/web_pages.h"

static const char *TAG = "web";

/** @brief httpd server handle. */
static httpd_handle_t s_server = NULL;
/** @brief Copy of the application callbacks. */
static web_server_cbs_t s_cbs;

/**
 * @brief GET / - live view + shoot button.
 */
static esp_err_t handler_root(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, HTML_INDEX, HTTPD_RESP_USE_STRLEN);
}

/**
 * @brief GET /last - page holding the last saved image.
 */
static esp_err_t handler_last_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, HTML_LAST, HTTPD_RESP_USE_STRLEN);
}

/**
 * @brief GET /capture - one fresh JPEG frame.
 */
static esp_err_t handler_capture(httpd_req_t *req)
{
    const uint8_t *buf = NULL;
    size_t len = 0;

    if (s_cbs.capture_jpeg == NULL ||
        s_cbs.capture_jpeg(&buf, &len) != ESP_OK || buf == NULL) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                            "camera capture failed");
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
    esp_err_t err = httpd_resp_send(req, (const char *)buf, len);

    if (s_cbs.capture_done) {
        s_cbs.capture_done();
    }
    return err;
}

/**
 * @brief GET /last.jpg - the most recent photo stored on the SD card.
 */
static esp_err_t handler_last_jpg(httpd_req_t *req)
{
    const uint8_t *buf = NULL;
    size_t len = 0;

    if (s_cbs.get_last_jpeg == NULL ||
        s_cbs.get_last_jpeg(&buf, &len) != ESP_OK || buf == NULL) {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "no photo yet");
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, (const char *)buf, len);
}

/**
 * @brief GET or POST /shoot - capture, save to SD, show on the OLED.
 *
 * Both methods are accepted so the endpoint also works when opened
 * directly in a browser or with a plain `curl http://<ip>/shoot`.
 */
static esp_err_t handler_shoot(httpd_req_t *req)
{
    esp_err_t err = ESP_FAIL;
    if (s_cbs.shoot) {
        err = s_cbs.shoot();
    }

    char json[64];
    if (err == ESP_OK) {
        snprintf(json, sizeof(json), "{\"status\":\"ok\"}");
    } else {
        snprintf(json, sizeof(json), "{\"status\":\"%s\"}", esp_err_to_name(err));
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

esp_err_t web_server_start(const web_server_cbs_t *cbs)
{
    if (cbs) {
        s_cbs = *cbs;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;       /* shoot() runs in the httpd task */
    config.max_uri_handlers = 12;
    config.lru_purge_enable = true;

    esp_err_t err = httpd_start(&s_server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd_start failed: %s", esp_err_to_name(err));
        s_server = NULL;
        return err;
    }

    const httpd_uri_t routes[] = {
        { .uri = "/",        .method = HTTP_GET,  .handler = handler_root },
        { .uri = "/last",    .method = HTTP_GET,  .handler = handler_last_page },
        { .uri = "/capture", .method = HTTP_GET,  .handler = handler_capture },
        { .uri = "/last.jpg", .method = HTTP_GET, .handler = handler_last_jpg },
        { .uri = "/shoot",   .method = HTTP_GET,  .handler = handler_shoot },
        { .uri = "/shoot",   .method = HTTP_POST, .handler = handler_shoot },
    };
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        httpd_register_uri_handler(s_server, &routes[i]);
    }

    ESP_LOGI(TAG, "HTTP server listening on port %d", config.server_port);
    return ESP_OK;
}

void web_server_stop(void)
{
    if (s_server) {
        httpd_stop(s_server);
        s_server = NULL;
    }
}