camera_lego_photo
=================

Firmware for the **AI-Thinker ESP32-CAM** that turns the board into a small
Wi-Fi photo camera:

* **Shutter button** on a GPIO - one press, one photo saved on the SD card.
* **Web interface** over Wi-Fi - live view (MJPEG), a *Take photo* button and
  a page with the last saved image.
* **0.96" 128x64 SSD1306 OLED** on I2C - shows the last photo taken.

Every part is an independent module that can be switched on or off in
:doc:`firmware` / ``src/app_config.h``, so the firmware can be reduced to
"just a button and an SD card" or any other combination.

.. toctree::
   :maxdepth: 2
   :caption: Contents

   wiring
   building
   firmware
   usage
   api

Indices
-------

* :ref:`genindex`
* :ref:`search`