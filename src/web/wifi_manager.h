/**
 * @file wifi_manager.h
 * @brief Wi-Fi connectivity: station mode with automatic AP fallback.
 *
 * wifi_manager_start() blocks until the board has an IP address, either
 * from your router (station) or from its own access point (fallback).
 */
#pragma once

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Bring up Wi-Fi and wait for an IP address.
 *
 * Tries to join WIFI_STA_SSID for WIFI_CONNECT_TIMEOUT_S seconds, then
 * opens the fallback AP WIFI_AP_SSID.
 *
 * @return ESP_OK once an IP address is available.
 */
esp_err_t wifi_manager_start(void);

/**
 * @brief Text form of the current IPv4 address.
 * @return Static string such as "192.168.1.42" ("0.0.0.0" before start).
 */
const char *wifi_manager_ip(void);

/** @brief true while running as fallback access point. */
bool wifi_manager_is_ap(void);

#ifdef __cplusplus
}
#endif