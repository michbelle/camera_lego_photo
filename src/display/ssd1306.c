/**
 * @file ssd1306.c
 * @brief Minimal SSD1306 driver implementation (I2C master).
 */
#include "display/ssd1306.h"

#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"

#include "app_config.h"

static const char *TAG = "ssd1306";

/** @brief I2C bus handle. */
static i2c_master_bus_handle_t s_bus = NULL;
/** @brief I2C device handle of the panel. */
static i2c_master_dev_handle_t s_dev = NULL;

/**
 * @brief Send a list of command bytes (control byte 0x00).
 * @param cmds Command bytes.
 * @param n    Number of command bytes.
 */
static esp_err_t ssd1306_cmd(const uint8_t *cmds, size_t n)
{
    uint8_t buf[1 + 32];
    if (n > 32) {
        return ESP_ERR_INVALID_SIZE;
    }
    buf[0] = 0x00;              /* Co=0, D/C#=0 -> command stream */
    memcpy(&buf[1], cmds, n);
    return i2c_master_transmit(s_dev, buf, n + 1, 100);
}

esp_err_t ssd1306_init(int sda, int scl, uint32_t freq_hz, uint8_t addr)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1,                     /* let the driver pick a port */
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t err = i2c_new_master_bus(&bus_cfg, &s_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c bus init failed: %s", esp_err_to_name(err));
        return err;
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = freq_hz,
    };
    err = i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c add device failed: %s", esp_err_to_name(err));
        i2c_del_master_bus(s_bus);
        s_bus = NULL;
        return err;
    }

    if (i2c_master_probe(s_bus, addr, 200) != ESP_OK) {
        ESP_LOGE(TAG, "no ACK from OLED at address 0x%02X", addr);
        ssd1306_deinit();
        return ESP_ERR_NOT_FOUND;
    }

    /* Standard power-on sequence for a 128x64 SSD1306 panel. */
    const uint8_t init_cmds[] = {
        0xAE,                   /* display off                       */
        0xD5, 0x80,             /* clock divide                      */
        0xA8, 0x3F,             /* multiplex 1/64                    */
        0xD3, 0x00,             /* display offset 0                  */
        0x40,                   /* start line 0                      */
        0x8D, 0x14,             /* charge pump on                    */
        0x20, 0x00,             /* horizontal addressing mode        */
        OLED_ROTATE_180 ? 0xA0 : 0xA1,  /* segment remap            */
        OLED_ROTATE_180 ? 0xC0 : 0xC8,  /* COM scan direction       */
        0xDA, 0x12,             /* COM pins config                   */
        0x81, 0x7F,             /* contrast                          */
        0xD9, 0xF1,             /* pre-charge                        */
        0xDB, 0x40,             /* VCOMH deselect                    */
        0xA4,                   /* resume RAM content                */
        0xA6,                   /* normal (not inverted) display     */
        0xAF,                   /* display on                        */
    };
    err = ssd1306_cmd(init_cmds, sizeof(init_cmds));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "init sequence failed: %s", esp_err_to_name(err));
        ssd1306_deinit();
        return err;
    }

    ESP_LOGI(TAG, "OLED ready (SDA=%d SCL=%d addr=0x%02X)", sda, scl, addr);
    return ssd1306_clear();
}

void ssd1306_deinit(void)
{
    if (s_dev) {
        i2c_master_bus_rm_device(s_dev);
        s_dev = NULL;
    }
    if (s_bus) {
        i2c_del_master_bus(s_bus);
        s_bus = NULL;
    }
}

esp_err_t ssd1306_write_fb(const uint8_t *fb)
{
    if (s_dev == NULL || fb == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    /* Set the full 128x64 window the framebuffer will fill. */
    const uint8_t win[] = {
        0x21, 0x00, 0x7F,       /* column 0..127 */
        0x22, 0x00, 0x07,       /* page  0..7    */
    };
    esp_err_t err = ssd1306_cmd(win, sizeof(win));
    if (err != ESP_OK) {
        return err;
    }

    /* Stream the pixels with the data control byte (0x40) in chunks. */
    uint8_t chunk[1 + 64];
    chunk[0] = 0x40;
    for (size_t off = 0; off < SSD1306_FB_SIZE; off += 64) {
        size_t n = SSD1306_FB_SIZE - off;
        if (n > 64) {
            n = 64;
        }
        memcpy(&chunk[1], fb + off, n);
        err = i2c_master_transmit(s_dev, chunk, n + 1, 200);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "framebuffer write failed at %u", (unsigned)off);
            return err;
        }
    }
    return ESP_OK;
}

esp_err_t ssd1306_clear(void)
{
    static const uint8_t zeros[SSD1306_FB_SIZE] = {0};
    return ssd1306_write_fb(zeros);
}

bool ssd1306_is_ready(void)
{
    return s_dev != NULL;
}