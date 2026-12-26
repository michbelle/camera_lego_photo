/**
 * @file display.c
 * @brief Grayscale -> 1-bit conversion and OLED presentation.
 */
#include "display/display.h"

#include <stdlib.h>
#include <string.h>

#include "esp_log.h"

#include "app_config.h"
#include "display/ssd1306.h"

static const char *TAG = "display";

/** @brief 4x4 ordered Bayer matrix, scaled to 0..255 thresholds. */
static const uint8_t BAYER4[4][4] = {
    {  8, 136,  40, 168 },
    { 200,  72, 232, 104 },
    {  56, 184,  24, 152 },
    { 248, 120, 216,  88 },
};

/**
 * @brief Pack one 128x64 luminance buffer into SSD1306 page format.
 * @param lum 128*64 luminance values, row-major.
 * @param fb  Output framebuffer (SSD1306_FB_SIZE bytes).
 */
static void display_pack(const uint8_t *lum, uint8_t *fb)
{
    memset(fb, 0, SSD1306_FB_SIZE);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 128; ++x) {
            uint8_t v = lum[y * 128 + x];
            int on;
#if DISPLAY_DITHER_BAYER
            on = v > BAYER4[y & 3][x & 3];
#else
            on = v > DISPLAY_THRESHOLD;
#endif
            if (on) {
                fb[(y / 8) * 128 + x] |= (1 << (y & 7));
            }
        }
    }
}

esp_err_t display_init(void)
{
    esp_err_t err = ssd1306_init(OLED_I2C_SDA, OLED_I2C_SCL,
                                 OLED_I2C_FREQ_HZ, OLED_I2C_ADDR);
    if (err != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "display ready (128x64, %s dithering)",
             DISPLAY_DITHER_BAYER ? "Bayer" : "threshold");
    return display_show_placeholder();
}

void display_deinit(void)
{
    ssd1306_deinit();
}

bool display_is_ready(void)
{
    return ssd1306_is_ready();
}

esp_err_t display_show_gray(const uint8_t *gray, size_t w, size_t h)
{
    if (gray == NULL || w < 2 || h < 1) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Keep the 2:1 aspect of the panel: crop the source to a centered
       window of the same ratio, then box-average it onto 128x64. */
    size_t crop_w = w, crop_h = w / 2;
    if (crop_h > h) {              /* source is taller than 2:1 */
        crop_h = h;
        crop_w = h * 2;
    }
    size_t x0 = (w - crop_w) / 2;
    size_t y0 = (h - crop_h) / 2;

    uint8_t *lum = malloc(128 * 64);
    uint8_t *fb = malloc(SSD1306_FB_SIZE);
    if (lum == NULL || fb == NULL) {
        free(lum);
        free(fb);
        return ESP_ERR_NO_MEM;
    }

    for (int y = 0; y < 64; ++y) {
        size_t sy0 = y0 + (size_t)y * crop_h / 64;
        size_t sy1 = y0 + (size_t)(y + 1) * crop_h / 64;
        if (sy1 <= sy0) { sy1 = sy0 + 1; }
        for (int x = 0; x < 128; ++x) {
            size_t sx0 = x0 + (size_t)x * crop_w / 128;
            size_t sx1 = x0 + (size_t)(x + 1) * crop_w / 128;
            if (sx1 <= sx0) { sx1 = sx0 + 1; }

            /* Box average over the source window. */
            unsigned sum = 0;
            unsigned count = 0;
            for (size_t sy = sy0; sy < sy1 && sy < h; ++sy) {
                for (size_t sx = sx0; sx < sx1 && sx < w; ++sx) {
                    sum += gray[sy * w + sx];
                    ++count;
                }
            }
            lum[y * 128 + x] = count ? (uint8_t)(sum / count) : 0;
        }
    }

    display_pack(lum, fb);
    free(lum);
    esp_err_t err = ssd1306_write_fb(fb);
    free(fb);
    return err;
}

esp_err_t display_show_placeholder(void)
{
    uint8_t *fb = calloc(1, SSD1306_FB_SIZE);
    if (fb == NULL) {
        return ESP_ERR_NO_MEM;
    }

    /* Border rectangle. */
    for (int x = 4; x < 124; ++x) {
        fb[0 * 128 + x] |= 0x01;          /* top    */
        fb[7 * 128 + x] |= 0x80;          /* bottom */
    }
    for (int y = 4; y < 60; ++y) {
        fb[(y / 8) * 128 + 4]  |= (1 << (y & 7));   /* left  */
        fb[(y / 8) * 128 + 123] |= (1 << (y & 7));  /* right */
    }
    /* Diagonal cross = "nothing captured yet". */
    for (int i = 0; i < 52; ++i) {
        int y = 6 + i;
        int xa = 12 + i * 2;
        int xb = 112 - i * 2;
        fb[(y / 8) * 128 + xa] |= (1 << (y & 7));
        fb[(y / 8) * 128 + xb] |= (1 << (y & 7));
    }

    esp_err_t err = ssd1306_write_fb(fb);
    free(fb);
    return err;
}