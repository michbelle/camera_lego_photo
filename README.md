# camera_lego_photo

ESP32-CAM (AI-Thinker) photo camera firmware:

- **Shutter button** on a GPIO saves a photo to the SD card
- **Wi-Fi web page**: live view + *Take photo* button, plus a page with the last image
- **0.96" 128x64 SSD1306 OLED** (I2C) shows the last photo taken

The code is modular - every device is a module that can be switched on/off in
`src/app_config.h`, and `src/main.c` only wires the enabled ones together.

## Quick start

```bash
pixi install          # toolchain (PlatformIO, Sphinx, Doxygen)
pixi run build        # compile
pixi run upload       # flash (see docs/building.rst for download mode)
pixi run monitor      # serial log @115200
```

Set your Wi-Fi credentials in `src/app_config.h` before flashing.

## Documentation

Full documentation (wiring of each device, module architecture, web API):

```bash
pixi run docs         # builds docs/_build/html
pixi run docs-serve   # serves it on http://localhost:8080
```

- `docs/wiring.rst` - how to connect the button, SD card and OLED
- `docs/building.rst` - build, flash, select modules
- `docs/firmware.rst` - architecture and how to add a module
- `docs/usage.rst` - web interface and HTTP endpoints
- `docs/api.rst` - API reference generated from the code comments