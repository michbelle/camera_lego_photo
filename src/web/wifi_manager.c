/**
 * @file wifi_manager.c
 * @brief Wi-Fi connectivity implementation (STA + AP fallback).
 */
#include "web/wifi_manager.h"

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "app_config.h"

static const char *TAG = "wifi";

/** @brief Event group bit set when the board owns an IP address. */
#define GOT_IP_BIT BIT0

/** @brief FreeRTOS event group used to signal connectivity. */
static EventGroupHandle_t s_events = NULL;
/** @brief IPv4 address as text. */
static char s_ip[16] = "0.0.0.0";
/** @brief true when the fallback AP is active. */
static bool s_is_ap = false;

/**
 * @brief Wi-Fi/IP event handler.
 * @param arg  Unused.
 * @param base Event base (WIFI_EVENT or IP_EVENT).
 * @param id   Event id.
 * @param data Event payload.
 */
static void wifi_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "disconnected from AP, retrying");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)data;
        snprintf(s_ip, sizeof(s_ip), IPSTR, IP2STR(&event->ip_info.ip));
        ESP_LOGI(TAG, "got IP %s", s_ip);
        xEventGroupSetBits(s_events, GOT_IP_BIT);
    }
}

/**
 * @brief Start the fallback access point.
 */
static void wifi_start_ap(void)
{
    wifi_config_t ap_cfg = {0};
    strncpy((char *)ap_cfg.ap.ssid, WIFI_AP_SSID, sizeof(ap_cfg.ap.ssid));
    ap_cfg.ap.ssid_len = strlen(WIFI_AP_SSID);
    strncpy((char *)ap_cfg.ap.password, WIFI_AP_PASSWORD, sizeof(ap_cfg.ap.password));
    ap_cfg.ap.max_connection = 4;
    ap_cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    s_is_ap = true;
    snprintf(s_ip, sizeof(s_ip), "192.168.4.1");
    xEventGroupSetBits(s_events, GOT_IP_BIT);
    ESP_LOGW(TAG, "started fallback AP \"%s\" -> browse to %s",
             WIFI_AP_SSID, s_ip);
}

esp_err_t wifi_manager_start(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        return err;
    }

    s_events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                               wifi_event_handler, NULL));

    wifi_config_t sta_cfg = {0};
    strncpy((char *)sta_cfg.sta.ssid, WIFI_STA_SSID, sizeof(sta_cfg.sta.ssid));
    strncpy((char *)sta_cfg.sta.password, WIFI_STA_PASSWORD,
            sizeof(sta_cfg.sta.password));
    sta_cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "connecting to \"%s\" (timeout %d s)",
             WIFI_STA_SSID, WIFI_CONNECT_TIMEOUT_S);

    EventBits_t bits = xEventGroupWaitBits(s_events, GOT_IP_BIT, pdFALSE, pdTRUE,
                                           pdMS_TO_TICKS(WIFI_CONNECT_TIMEOUT_S * 1000));
    if (bits & GOT_IP_BIT) {
        return ESP_OK;
    }

    ESP_LOGW(TAG, "could not join \"%s\", falling back to AP mode", WIFI_STA_SSID);
    ESP_ERROR_CHECK(esp_wifi_stop());
    wifi_start_ap();
    return ESP_OK;
}

const char *wifi_manager_ip(void)
{
    return s_ip;
}

bool wifi_manager_is_ap(void)
{
    return s_is_ap;
}