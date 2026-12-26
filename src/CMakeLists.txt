# Component registration for the application.
# All *.c files below src/ (any subdirectory) are compiled automatically,
# so adding a module = adding a folder with .c/.h files.
FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.c)

idf_component_register(
    SRCS ${app_sources}
    INCLUDE_DIRS "."
    REQUIRES
        esp32-camera      # OV2640 driver (managed component, see idf_component.yml)
        fatfs             # FAT filesystem (SD card)
        sdmmc             # SD/MMC protocol
        esp_driver_sdmmc  # SDMMC host driver (1-bit mode)
        esp_driver_gpio   # push button
        esp_driver_i2c    # new-style I2C master driver (SSD1306)
        esp_http_server   # web interface
        esp_wifi          # Wi-Fi
        esp_netif         # TCP/IP interfaces
        esp_event         # event loop
        nvs_flash         # Wi-Fi calibration storage
        esp_timer         # button debouncing
)