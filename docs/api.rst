API reference
=============

Generated from the Doxygen comments in ``src/`` by
``pixi run doxygen && pixi run docs``. Each file below is one module of the
firmware.

Configuration
-------------

``src/app_config.h`` holds every feature switch, pin and constant. It is
documented with Doxygen comments as well; see the source file.

Camera module - ``cam.h``
-------------------------

.. doxygenfile:: cam.h
   :project: camera_lego_photo

SD card module - ``sdcard.h``
-----------------------------

.. doxygenfile:: sdcard.h
   :project: camera_lego_photo

Button module - ``button.h``
----------------------------

.. doxygenfile:: button.h
   :project: camera_lego_photo

Display module
--------------

``display.h`` renders the picture, ``ssd1306.h`` is the panel driver.

.. doxygenfile:: display.h
   :project: camera_lego_photo

.. doxygenfile:: ssd1306.h
   :project: camera_lego_photo

Web module
----------

``wifi_manager.h`` connects to the network, ``web_server.h`` serves the
control pages and talks to the application through callbacks,
``stream_server.h`` streams the live view on its own port.

.. doxygenfile:: wifi_manager.h
   :project: camera_lego_photo

.. doxygenfile:: web_server.h
   :project: camera_lego_photo

.. doxygenfile:: stream_server.h
   :project: camera_lego_photo