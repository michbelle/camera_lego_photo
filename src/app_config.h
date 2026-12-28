/**
 * @file app_config.h
 * @brief Central configuration of the ESP32-CAM photo application.
 *
 * Everything tunable lives here: feature switches, pin assignment and
 * behaviour of each module. Change the values, rebuild, done.
 *
 * @par Feature selection
 * Every FEATURE_* macro can be set to 1 (module compiled in and started)
 * or 0 (module removed from the build). `main.c` is only a small state
 * machine that wires the enabled modules together.
 */
#pragma once

#include "driver/gpio.h"

/* ====================================================================== */
/* Feature switches - set to 0 to strip a module out of the firmware       */
/* ====================================================================== */

/** @brief OV2640 camera driver. Required by SD, web and display modules. */
#define FEATURE_CAMERA   1

/** @brief SD card storage (photos saved as /sdcard/IMG_xxxx.JPG). */
#define FEATURE_SD       1

/** @brief Physical shutter button on a GPIO. */
#define FEATURE_BUTTON   1

/** @brief 0.96" 128x64 SSD1306 OLED on I2C, shows the last photo. */
#define FEATURE_DISPLAY  1

/** @brief Wi-Fi + HTTP server (live view, shoot button, last image). */
#define FEATURE_WEB      1

/* ====================================================================== */
/* Wi-Fi (used by FEATURE_WEB)                                            */
/* ====================================================================== */

/** @brief SSID of the network to join. */
#define WIFI_STA_SSID       "CasaNostra"
/** @brief Password of the network to join. */
#define WIFI_STA_PASSWORD   "Perchetuttisannolapassword?"

/**
 * @brief Fallback AP when the station connection fails.
 * Connect to `ESP32CAM-Photo` / password below and browse to 192.168.4.1.
 */
#define WIFI_AP_SSID        "ESP32CAM-Photo"
#define WIFI_AP_PASSWORD    "photocamera"   /**< Min. 8 chars. */

/** @brief Give up waiting for the router after this many seconds and open the AP. */
#define WIFI_CONNECT_TIMEOUT_S  20

/**
 * @brief TCP port of the MJPEG live stream.
 *
 * The stream runs on its own task/socket so it never blocks the control
 * pages (shoot button, last image) which stay on port 80.
 */
#define STREAM_PORT         81

/* ====================================================================== */
/* Camera (AI-Thinker ESP32-CAM module pinout - do not change)            */
/* ====================================================================== */
#define CAM_PIN_PWDN    32
#define CAM_PIN_RESET   -1  /**< -1 = hardwired on the module. */
#define CAM_PIN_XCLK    0
#define CAM_PIN_SIOD    26  /**< SCCB data. */
#define CAM_PIN_SIOC    27  /**< SCCB clock. */
#define CAM_PIN_D7      35
#define CAM_PIN_D6      34
#define CAM_PIN_D5      39
#define CAM_PIN_D4      36
#define CAM_PIN_D3      21
#define CAM_PIN_D2      19
#define CAM_PIN_D1      18
#define CAM_PIN_D0      5
#define CAM_PIN_VSYNC   25
#define CAM_PIN_HREF    23
#define CAM_PIN_PCLK    22

/** @brief XCLK frequency in Hz (20 MHz is the reliable choice for OV2640). */
#define CAM_XCLK_HZ     20000000
/** @brief JPEG quality, 10 (best) .. 63 (worst). */
#define CAM_JPEG_QUALITY 12
/** @brief Captured still size for saved photos. */
#define CAM_FRAME_SIZE  FRAMESIZE_VGA   /**< 640x480. */
/** @brief Stream size for the live view. */
#define CAM_STREAM_SIZE FRAMESIZE_QVGA  /**< 320x240. */
/** @brief Number of frame buffers kept in PSRAM (2 = smooth stream). */
#define CAM_FB_COUNT    2

/* ====================================================================== */
/* SD card - SDMMC host in 1-bit mode (see docs/wiring.rst)               */
/* ====================================================================== */
#define SDMMC_PIN_CLK   14
#define SDMMC_PIN_CMD   15
#define SDMMC_PIN_D0    2
/** @brief VFS mount point; photo paths are "/sdcard/IMG_0001.JPG", ... */
#define SD_MOUNT_POINT  "/sdcard"
/** @brief Max files open at the same time on the card. */
#define SD_MAX_FILES    4

/* ====================================================================== */
/* Shutter button                                                         */
/* ====================================================================== */
/**
 * @brief GPIO of the shutter button.
 *
 * GPIO 12 is a *strapping pin* (MTDI): it must read LOW at reset or the
 * flash voltage is switched to 1.8 V and the board does not boot. It is
 * therefore used here as an active-HIGH input that idles low (button
 * between this pin and 3V3, optional 10 kOhm pull-down to GND).
 */
#define BUTTON_GPIO         12
/** @brief 1 = pressed reads HIGH (button to 3V3); 0 = pressed reads LOW (button to GND). */
#define BUTTON_ACTIVE_LEVEL 1
/** @brief Enable the internal pull-down (1) / pull-up (0) resistor. */
#define BUTTON_USE_INTERNAL_PULL 1
/** @brief Debounce time in milliseconds. */
#define BUTTON_DEBOUNCE_MS  40

/* ====================================================================== */
/* SSD1306 OLED 128x64 over I2C                                           */
/* ====================================================================== */
/**
 * @brief I2C pins of the OLED.
 *
 * GPIO 12 is avoided on purpose: SSD1306 boards carry pull-ups, and a
 * pull-up on GPIO12 would prevent boot (strapping pin, see above).
 * GPIO33 doubles as the on-board red LED - it flickers a little while the
 * display is refreshed, which is harmless.
 */
#define OLED_I2C_SDA        13
#define OLED_I2C_SCL        33
/** @brief I2C bus speed in Hz. */
#define OLED_I2C_FREQ_HZ    400000
/** @brief SSD1306 slave address (0x3C on nearly every 0.96" module). */
#define OLED_I2C_ADDR       0x3C
/** @brief Flip the picture 180 degrees (module mounted upside down). */
#define OLED_ROTATE_180     0

/* ====================================================================== */
/* Misc                                                                   */
/* ====================================================================== */
/** @brief Serial console baud rate (also set as monitor_speed in platformio.ini). */
#define CONSOLE_BAUD    115200
/** @brief Dithering used when the photo is converted to 1 bit for the OLED. */
#define DISPLAY_DITHER_BAYER 1   /**< 1 = ordered Bayer dither, 0 = plain threshold. */
/** @brief Luminance threshold used when DISPLAY_DITHER_BAYER is 0. */
#define DISPLAY_THRESHOLD 128