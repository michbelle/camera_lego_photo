Building and flashing
=====================

Toolchain: `Pixi <https://pixi.sh>`_ manages every host-side dependency
(PlatformIO, ESP-IDF is fetched by PlatformIO, Sphinx/Doxygen for the docs),
so only Pixi itself has to be installed.

First run
---------

.. code-block:: bash

   pixi install        # creates the environment (PlatformIO, Doxygen, Sphinx)
   pixi run build      # compile the firmware
   pixi run upload     # flash it (board connected over USB-serial)
   pixi run monitor    # 115200 baud serial log

The ESP32-CAM usually has no USB port: use a 3.3 V USB-serial adapter
(FTDI/CP2102/CH340) wired to **U0R (GPIO3 = RX)**, **U0T (GPIO1 = TX)**, 5V
and GND. To flash, hold the board in download mode: connect **GPIO 0 to
GND**, press reset, then run ``pixi run upload`` and reset again with GPIO 0
disconnected.

What the build pulls in
-----------------------

============================ ===============================================
Piece                        Source
============================ ===============================================
ESP-IDF 5.x + toolchain      PlatformIO (``platform = espressif32``)
``esp32-camera`` (OV2640)    managed component, see ``src/idf_component.yml``
Sphinx + breathe + theme     Pixi (``pixi.toml``)
Doxygen                      Pixi
============================ ===============================================

Chip settings live in ``sdkconfig.defaults`` (merged into the generated
``sdkconfig.esp32cam``): 4 MB flash, **PSRAM enabled** (mandatory - the
camera frame buffers live there), 8 KB main task stack. ``partitions.csv``
gives the app a 3 MB partition (the default single-app table would cap it
at 1 MB).

Selecting the modules
---------------------

The firmware is split into independent modules; which ones end up in the
binary is decided in ``src/app_config.h``:

.. code-block:: c

   #define FEATURE_CAMERA   1   /* OV2640 driver                        */
   #define FEATURE_SD       1   /* save photos to the SD card           */
   #define FEATURE_BUTTON   1   /* GPIO shutter button                  */
   #define FEATURE_DISPLAY  1   /* 0.96" SSD1306 OLED                   */
   #define FEATURE_WEB      1   /* Wi-Fi + HTTP interface               */

Set a macro to ``0`` and rebuild: the module is compiled out and its pins
stay free. The same file holds the Wi-Fi credentials (``WIFI_STA_SSID`` /
``WIFI_STA_PASSWORD``) and every pin number - see :doc:`wiring`.

Valid combinations: ``FEATURE_SD``, ``FEATURE_DISPLAY`` and ``FEATURE_WEB``
need ``FEATURE_CAMERA``. Everything else can be mixed freely.

Building the documentation
--------------------------

.. code-block:: bash

   pixi run docs          # Doxygen -> XML -> HTML in docs/_build/html
   pixi run docs-serve    # serve it on http://localhost:8080

The API chapters are generated from the Doxygen comments in ``src/``
(``docs/Doxyfile`` -> XML -> breathe), so code and docs never drift apart.