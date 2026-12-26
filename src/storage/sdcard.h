/**
 * @file sdcard.h
 * @brief SD card storage (FAT, SDMMC host in 1-bit mode).
 *
 * Mounts the card and writes the captured JPEGs with sequential names
 * `IMG_0001.JPG`, `IMG_0002.JPG`, ... on the SD card.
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
 * @brief Mount the SD card on SD_MOUNT_POINT.
 * @return ESP_OK when the card is mounted and writable.
 */
esp_err_t sdcard_mount(void);

/** @brief Unmount the card and free the host. */
void sdcard_unmount(void);

/** @brief true when the card is mounted. */
bool sdcard_is_mounted(void);

/**
 * @brief Write a JPEG file with the next free index into the mount point.
 *
 * @param[in]  data     JPEG bytes.
 * @param[in]  len      Number of bytes to write.
 * @param[out] out_path Buffer receiving the full path (e.g. "/sdcard/IMG_0007.JPG").
 * @param[in]  out_size Size of out_path.
 * @return ESP_OK on success.
 */
esp_err_t sdcard_save_jpeg(const uint8_t *data, size_t len,
                           char *out_path, size_t out_size);

/**
 * @brief Find the newest photo on the card.
 * @param[out] out_path Buffer receiving the path of the last saved photo.
 * @param[in]  out_size Size of out_path.
 * @return ESP_OK when a photo exists, ESP_ERR_NOT_FOUND otherwise.
 */
esp_err_t sdcard_last_photo(char *out_path, size_t out_size);

#ifdef __cplusplus
}
#endif