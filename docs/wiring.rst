Wiring - how to connect each device
===================================

Board: **AI-Thinker ESP32-CAM** (ESP32-WROVER + OV2640). All logic is
**3.3 V**. Power the board from a stable **5 V / 1 A** supply on the 5V pin
(or good USB); Wi-Fi bursts plus the SD card brown out weak supplies and the
board resets in a loop.

The camera sensor is soldered on the module - there is nothing to wire for
it. Everything below connects to the female header pins of the ESP32-CAM.

.. _pin-budget:

Pin budget
----------

The camera and the SD slot consume most of the GPIOs. In the 1-bit SDMMC
mode used by this firmware only **three free pins** remain, and one of them
(GPIO 12) is a *strapping pin* with electrical restrictions.

=================== ================ ==============================================
Signal              GPIO             Notes
=================== ================ ==============================================
CAM (all data/clk)  5,18,19,21,22,   Fixed on the module, do not reuse
                    23,25,26,27,32,
                    34..39, 0
SD CLK              14               SDMMC 1-bit mode
SD CMD              15               SDMMC 1-bit mode
SD D0               2                SDMMC 1-bit mode
Shutter button      **12**           Input, must idle LOW at boot (see below)
OLED SDA            **13**           I2C data
OLED SCL            **33**           I2C clock, also drives the on-board red LED
Flash LED           4                Not used by the firmware (free)
UART TX / RX        1 / 3            Serial console, kept free for debugging
=================== ================ ==============================================

.. warning::

   **GPIO 12 is the MTDI strapping pin.** If it reads *high* while the chip
   resets, the flash is switched to 1.8 V mode and the board does not boot
   (black serial log, endless reset loop). That is why:

   * the button is wired **active high** (pin idles low through the internal
     pull-down), and
   * the OLED is **not** connected to GPIO 12 - SSD1306 boards carry I2C
     pull-ups which would hold the pin high. GPIO 33 is used for SCL instead.

.. _wiring-button:

Shutter button
--------------

A momentary push button between **GPIO 12** and **3V3**. The firmware
enables the internal pull-down and debounces the input in software.

.. code-block:: text

   3V3 ───┤ button ├─── GPIO 12
                     │
                    10 kOhm (optional, recommended)
                     │
                    GND

* Pressed = HIGH (``BUTTON_ACTIVE_LEVEL 1`` in ``src/app_config.h``).
* The optional 10 kOhm pull-down makes the input immune to noise on long
  wires; the internal pull-down (~45 kOhm) is enough for short ones.
* Prefer **GPIO 12** here because it must idle low at boot. If you really
  want the classic "button to GND" wiring, move it to GPIO 33 with a 10
  kOhm pull-up to 3V3 and set ``BUTTON_ACTIVE_LEVEL 0`` - but then the OLED
  must move away from GPIO 33 as well.

One press = one photo (debounced, so no double shots).

.. _wiring-sd:

SD card (microSD, FAT32)
------------------------

The card socket on the ESP32-CAM is wired to the SDMMC peripheral. The
firmware uses **1-bit mode**, which needs only three signals and leaves
GPIO 12/13 free:

====== ============= =============================
Signal ESP32-CAM pin Card pin
====== ============= =============================
CLK    GPIO 14       SCK (pin 5)
CMD    GPIO 15       MOSI (pin 3, "DI" on cards)
D0     GPIO 2        MISO (pin 7, "DO" on cards)
GND    GND           VSS (pin 6)
3V3    3V3           VDD (pins 1 and 4)
====== ============= =============================

If you use an **external** microSD breakout (instead of the on-board slot):

.. code-block:: text

   microSD        ESP32-CAM
   ------         ---------
   VDD  ───────── 3V3
   VSS  ───────── GND
   CLK  ───────── GPIO 14
   CMD/DI ─────── GPIO 15
   DO/D0 ──────── GPIO 2
   (leave DAT1..DAT3 unconnected)

* Format the card as **FAT32** (default for cards up to 32 GB).
* Photos are written as ``/sdcard/IMG_0001.JPG``, ``IMG_0002.JPG``, ...
* Card pull-ups are on the modules/socket already; the driver also enables
  the internal pull-ups as a fallback.

.. _wiring-oled:

0.96" SSD1306 OLED (128x64, I2C)
--------------------------------

Four wires:

====== ================= =====================================================
OLED   ESP32-CAM GPIO    Notes
====== ================= =====================================================
VCC    3V3               3.3 V only - do **not** use 5V, the ESP32 is not
                         5 V tolerant on these pins
GND    GND
SDA    **13**            I2C data
SCL    **33**            I2C clock; shared with the on-board red LED, which
                         glows faintly while the display refreshes - harmless
====== ================= =====================================================

.. code-block:: text

   OLED            ESP32-CAM
   ----            ---------
   VCC ─────────── 3V3
   GND ─────────── GND
   SDA ─────────── GPIO 13
   SCL ─────────── GPIO 33

* The controller is addressed at **0x3C** (``OLED_I2C_ADDR``); some rare
  modules use 0x3D - change the define if the probe fails.
* The panel is refreshed only when a photo is taken, so the faint LED glow
  is occasional.
* Set ``OLED_ROTATE_180 1`` in ``src/app_config.h`` if you mount the module
  upside down.

.. _wiring-alt:

Alternative pin assignments
---------------------------

All pins are defines in ``src/app_config.h``. If your harness needs
different ones, keep these rules:

1. Never put a pull-up device on **GPIO 12** (strapping pin, see above).
2. GPIO 34-39 are **input only** and have no internal pulls.
3. GPIO 6-11 are connected to the flash chip - never use them.
4. GPIO 16 is the PSRAM chip select on the WROVER - never use it.
5. GPIO 33 is the on-board red LED, GPIO 4 the white flash LED.

Example: need GPIO 12 for something else and can give up the serial *input*?
Wire the OLED to SDA = 13, SCL = 3 and the button to GPIO 33 (button to GND,
``BUTTON_ACTIVE_LEVEL 0``).

Full picture
------------

.. code-block:: text

                    ┌────────────────────────┐
      5V 1A ────────┤ 5V   AI-Thinker ESP32  │
           ┌────────┤ 3V3  -CAM             │
           │   ┌────┤ GND                    │
           │   │    │                        │
           │   │    │ GPIO14 ──── SD CLK     │
           │   │    │ GPIO15 ──── SD CMD     │
           │   │    │ GPIO2  ──── SD D0      │
           │   │    │ GPIO12 ──── button ── 3V3
           │   │    │ GPIO13 ──── OLED SDA   │
           │   │    │ GPIO33 ──── OLED SCL   │
           │   │    │                        │
           │   │    │ [OV2640 camera module] │
           │   │    └────────────────────────┘
           │   │
          OLED GND
          SD   GND

Serial console
--------------

The USB-serial adapter used to flash the board also shows the log at
**115200 baud** (``pixi run monitor``). The firmware prints the Wi-Fi IP
address there once it is up.