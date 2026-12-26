/**
 * @file sdcard.c
 * @brief SD card storage implementation (FAT via SDMMC host, 1-bit mode).
 */
#include "storage/sdcard.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "driver/sdmmc_host.h"
#include "driver/sdmmc_default_configs.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

#include "app_config.h"

static const char *TAG = "sdcard";

/** @brief Card handle returned by the mount call. */
static sdmmc_card_t *s_card = NULL;

esp_err_t sdcard_mount(void)
{
    if (s_card) {
        return ESP_OK;
    }

    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
        .format_if_mount_failed = false,
        .max_files = SD_MAX_FILES,
        .allocation_unit_size = 16 * 1024,
    };

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.slot = SDMMC_HOST_SLOT_1;      /* slot 1 exposes the GPIOs we need */
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;

    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 1;                     /* 1-bit: frees GPIO 12 and 13 */
    slot.clk = SDMMC_PIN_CLK;
    slot.cmd = SDMMC_PIN_CMD;
    slot.d0  = SDMMC_PIN_D0;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    ESP_LOGI(TAG, "mounting SD card (%s, 1-bit: CLK=%d CMD=%d D0=%d)",
             SD_MOUNT_POINT, SDMMC_PIN_CLK, SDMMC_PIN_CMD, SDMMC_PIN_D0);

    esp_err_t err = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host, &slot,
                                            &mount_cfg, &s_card);
    if (err != ESP_OK) {
        s_card = NULL;
        if (err == ESP_FAIL) {
            ESP_LOGE(TAG, "mount failed: FAT filesystem not found on the card");
        } else {
            ESP_LOGE(TAG, "card init failed: %s", esp_err_to_name(err));
        }
        return err;
    }

    sdmmc_card_print_info(stdout, s_card);
    return ESP_OK;
}

void sdcard_unmount(void)
{
    if (s_card) {
        esp_vfs_fat_sdcard_unmount(SD_MOUNT_POINT, s_card);
        s_card = NULL;
    }
}

bool sdcard_is_mounted(void)
{
    return s_card != NULL;
}

/**
 * @brief Scan the mount point for the highest IMG_xxxx.JPG index.
 * @return Highest index found, 0 when the card holds no photo yet.
 */
static int sdcard_scan_max_index(void)
{
    DIR *dir = opendir(SD_MOUNT_POINT);
    if (dir == NULL) {
        return 0;
    }

    int max_idx = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        int idx = 0;
        if (sscanf(entry->d_name, "IMG_%d.JPG", &idx) == 1 && idx > max_idx) {
            max_idx = idx;
        }
    }
    closedir(dir);
    return max_idx;
}

esp_err_t sdcard_save_jpeg(const uint8_t *data, size_t len,
                           char *out_path, size_t out_size)
{
    if (!s_card || data == NULL || len == 0) {
        return ESP_ERR_INVALID_STATE;
    }

    int idx = sdcard_scan_max_index() + 1;
    char path[64];
    snprintf(path, sizeof(path), SD_MOUNT_POINT "/IMG_%04d.JPG", idx);

    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        ESP_LOGE(TAG, "cannot open %s for writing", path);
        return ESP_FAIL;
    }

    size_t written = fwrite(data, 1, len, f);
    fclose(f);

    if (written != len) {
        ESP_LOGE(TAG, "short write to %s (%u/%u bytes)",
                 path, (unsigned)written, (unsigned)len);
        remove(path);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "saved %s (%u bytes)", path, (unsigned)len);
    if (out_path && out_size) {
        snprintf(out_path, out_size, "%s", path);
    }
    return ESP_OK;
}

esp_err_t sdcard_last_photo(char *out_path, size_t out_size)
{
    if (!s_card || out_path == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    int idx = sdcard_scan_max_index();
    if (idx <= 0) {
        return ESP_ERR_NOT_FOUND;
    }

    snprintf(out_path, out_size, SD_MOUNT_POINT "/IMG_%04d.JPG", idx);

    struct stat st;
    if (stat(out_path, &st) != 0) {
        return ESP_ERR_NOT_FOUND;
    }
    return ESP_OK;
}