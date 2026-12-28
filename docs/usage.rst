Using the camera
================

First start
-----------

1. Put the Wi-Fi credentials in ``src/app_config.h``
   (``WIFI_STA_SSID`` / ``WIFI_STA_PASSWORD``) and flash the board.
2. Watch the serial log (``pixi run monitor``, 115200 baud). When the board
   joins your network it prints the address:

   .. code-block:: text

      I (1234) wifi: got IP 192.168.1.42
      I (1240) app: web interface: http://192.168.1.42/  (last image: http://192.168.1.42/last)

3. If the network is unreachable for 20 s the board opens its own access
   point **ESP32CAM-Photo** (password ``photocamera``) - join it with a
   phone and browse to ``http://192.168.4.1/``.

Taking photos
-------------

* **Button**: press the shutter button on GPIO 12 - the photo is saved on
  the SD card as ``/sdcard/IMG_0001.JPG`` (then 0002, 0003, ...) and shown
  on the OLED.
* **Web**: press *Take photo* on the live page - same action, the answer is
  ``{"status":"ok"}``.
* Photos are 640x480 JPEG (``CAM_FRAME_SIZE`` / ``CAM_JPEG_QUALITY``).

Web interface
-------------

======= ========================== ===========================================
Page    URL                        Content
======= ========================== ===========================================
Live    ``http://<ip>/``           Live view (MJPEG) + *Take photo* button
Last    ``http://<ip>/last``       The newest saved photo + shoot/refresh
======= ========================== ===========================================

The live picture is streamed from ``http://<ip>:81/stream``. It runs on a
separate port (and task) on purpose: the esp_http_server is single
threaded, so a stream served from port 80 would block the shoot button.
If the stream cannot connect, the page falls back to refreshing
``/capture`` automatically.

HTTP endpoints (useful for scripts):

===================== =========== =====================================================
Path                  Method      Description
===================== =========== =====================================================
``/``                 GET         Live page (HTML)
``/last``             GET         Last-image page (HTML)
``/capture``          GET         One fresh JPEG frame
``/last.jpg``         GET         Newest photo as JPEG
``/shoot``            GET, POST   Capture + save + update OLED, JSON answer
``:81/stream``        GET         MJPEG live stream (own server)
===================== =========== =====================================================

Examples:

.. code-block:: bash

   # take a photo from the command line (GET works as well as POST)
   curl http://192.168.1.42/shoot
   curl -X POST http://192.168.1.42/shoot

   # download the last photo
   curl -o last.jpg http://192.168.1.42/last.jpg

   # save one live frame
   curl -o frame.jpg http://192.168.1.42/capture

OLED
----

The display is refreshed only when a photo is taken: it shows the new
picture as a dithered black/white image. Before the first photo it shows a
frame with a cross ("nothing yet"). Because the last picture is rendered
from the live capture, the panel always shows the newest photo **taken
since power-up**; older photos live on the SD card (``/last`` in the browser
shows the newest one on the card).

The on-board red LED (GPIO 33) glows faintly while the display refreshes -
the OLED clock shares that pin.

SD card
-------

* FAT32, one file per photo: ``IMG_0001.JPG`` upwards, never overwritten.
* Pull the card only while the board is powered off (or unmounted).
* If no card is present the firmware logs a warning and keeps working:
  live view, ``/last.jpg`` (RAM) and the OLED still update.

Troubleshooting
---------------

====================================== ======================================
Symptom                                Cause / fix
====================================== ======================================
Endless reset loop, no serial log      Something pulls **GPIO 12 high** at
                                       boot (strapping pin) - see
                                       :ref:`wiring-button`
``camera init failed``                 Check the camera ribbon, PSRAM must be
                                       enabled in ``platformio.ini``
``no ACK from OLED``                   Wrong address (try ``0x3D``) or
                                       SDA/SCL swapped
``mount failed``                       Card not FAT32 / not seated; the
                                       firmware continues without storage
Cannot join Wi-Fi                      2.4 GHz only, check credentials; after
                                       20 s the fallback AP starts
====================================== ======================================