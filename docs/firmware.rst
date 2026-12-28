Firmware architecture
=====================

The code is modular: each device lives in its own folder with a small
public header, knows nothing about the others, and is switched on or off
from ``src/app_config.h``. ``src/main.c`` is only the glue.

Layout
------

============================== ============================================= =====================
Folder                         Module                                        Enabled by
============================== ============================================= =====================
``src/cam/``                   OV2640 driver wrapper (JPEG + grayscale)      ``FEATURE_CAMERA``
``src/storage/``               SD card: mount, save ``IMG_xxxx.JPG``         ``FEATURE_SD``
``src/button/``                Debounced shutter button                      ``FEATURE_BUTTON``
``src/display/``               SSD1306 driver + image -> 1-bit converter     ``FEATURE_DISPLAY``
``src/web/``                   Wi-Fi manager, HTTP server (port 80),         ``FEATURE_WEB``
                               MJPEG stream server (port 81), HTML pages
``src/main.c``                 Feature wiring, "take a photo" action         always
============================== ============================================= =====================

Data flow
---------

.. code-block:: text

   button press ─┐
   GET|POST /shoot ┴► app_shoot() ─► camera_capture_jpeg()
                                       │
                     sdcard_save_jpeg()┤  (JPEG -> /sdcard/IMG_nnnn.JPG)
                                       │
                     camera_capture_grayscale() ─► display_show_gray()  (OLED)

   GET /capture ─────► camera_capture_jpeg()  (one frame)
   :81 /stream  ─────► camera_capture_jpeg()  (MJPEG loop, own task)
   GET /last.jpg ────► RAM copy of the newest photo

All camera users (stream, button, web shoot) are serialised by a mutex
inside ``cam.c``; a capture holds the sensor until ``camera_release()``.

Module rules
------------

* A module exposes a ``xxx_init()`` / ``xxx_deinit()`` pair and plain C
  functions; no global state is shared between modules.
* Modules that can be triggered from two places (button *and* web) never
  call each other - ``main.c`` provides the single ``app_shoot()`` action
  and guards the camera with a mutex.
* The web module talks to the application only through the
  ``web_server_cbs_t`` callback table, so it works even when camera, SD or
  display are disabled.
* Failed optional hardware (no SD card, no OLED) is logged and skipped; the
  rest of the firmware keeps working.

Adding a module
---------------

1. Create ``src/<name>/<name>.h`` + ``<name>.c`` with an ``xxx_init()``.
   Public functions get Doxygen comments (``@brief``, ``@param``,
   ``@return``) - they end up in :doc:`api` automatically.
2. Add ``#define FEATURE_<NAME> 1/0`` to ``src/app_config.h``.
3. Wire it in ``src/main.c`` inside ``#if FEATURE_<NAME> ... #endif``.
4. If it needs a new ESP-IDF component, add it to ``REQUIRES`` in
   ``src/CMakeLists.txt``.
5. Describe the wiring in :doc:`wiring`.

Because ``src/CMakeLists.txt`` globs every ``*.c`` below ``src/``, new
folders are picked up without touching the build files.

Key implementation notes
------------------------

**cam.c** keeps the sensor in JPEG mode (the OV2640 encodes JPEG in
hardware, so saving/streaming is a straight memcpy to the file or socket).
The OLED needs pixels instead, so ``camera_capture_grayscale()`` temporarily
switches the sensor to 160x120 grayscale, takes one frame and switches
back - no JPEG decoder required.

**display.c** crops the 4:3 frame to the 2:1 ratio of the panel, box-
averages it down to 128x64 and applies ordered Bayer dithering
(``DISPLAY_DITHER_BAYER``) before handing the 1-bit framebuffer to
``ssd1306.c``.

**sdcard.c** mounts the FAT filesystem on ``/sdcard`` through the SDMMC
host in 1-bit mode and numbers the photos by scanning the card for the
highest ``IMG_xxxx.JPG``.

**button.c** arms a one-shot ``esp_timer`` from the GPIO ISR and re-samples
the pin when it expires - a press is reported only if the pin is still
closed (software debounce, ``BUTTON_DEBOUNCE_MS``).

**wifi_manager.c** tries the configured network for
``WIFI_CONNECT_TIMEOUT_S`` seconds and then opens the fallback access point
``ESP32CAM-Photo``, so the web interface always becomes reachable.

**stream_server.c** serves the MJPEG live view from a dedicated task and
socket (``STREAM_PORT``). The esp_http_server runs all handlers in one
thread - a streaming handler would starve the shoot button and every other
route while a client watches the live view. ``/shoot`` is additionally
registered for GET and POST so it also works when opened directly in a
browser.