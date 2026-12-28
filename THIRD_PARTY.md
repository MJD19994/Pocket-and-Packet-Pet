# Other people's work used here

| What | Used in | License |
|---|---|---|
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) 1.3.2, the screen library | Packet Pet and the color Pocket Pet. PlatformIO downloads it | FreeBSD, with MIT and BSD parts. Full text in [licenses/LovyanGFX.txt](licenses/LovyanGFX.txt) |
| 5x7 font from [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library), Copyright (c) 2012 Adafruit Industries | `pocket-pet/firmware/src/font5x7.h` | BSD. Its full text is in [licenses/LovyanGFX.txt](licenses/LovyanGFX.txt), under "Adafruit_GFX ORIGINAL LIBRARY LICENSE" |
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32) 4.0.0 | Every build. PlatformIO downloads it | LGPL 2.1. Full text in [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt) |
| [ESP-IDF](https://github.com/espressif/esp-idf) by Espressif | Every build, as part of the Arduino core | Apache 2.0 for Espressif's own code. [Its list](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/COPYRIGHT.html) covers the rest |
| [esptool-js](https://github.com/espressif/esptool-js) 0.7.1 by Espressif, with [pako](https://github.com/nodeca/pako) and atob-lite inside it | The web flasher, `flasher/vendor/esptool.js` | Apache 2.0, MIT and Zlib. Full texts in [flasher/vendor/LICENSES.txt](flasher/vendor/LICENSES.txt) |

The source and build files here are all you need to rebuild the firmware with a changed copy of any of these.
