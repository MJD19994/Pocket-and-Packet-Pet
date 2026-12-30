Pocket Pet no longer asks for the time each time you switch it on. This is still a beta: things will change, and some of it has not been tried on real hardware yet.

**[Try both pets in your browser](https://mjd19994.github.io/Pocket-and-Packet-Pet/demo/)** before you build one.

## Changed in Pocket Pet and Pocket Pet Lite

- **It asks for the time and date only at first setup**, not after every power-off.
- **The clock stops while the pet is switched off** and carries on from there, because nothing on the board keeps time without power. For 20 seconds after power-up, press B on the home screen to correct it. A pet with a clock chip fitted keeps the right time by itself.
- **Moving the date forward starts a new day**, with new tasks. Before, that only happened if the pet was on at midnight.
- **Restoring a backup keeps the current time** instead of going back to the backup's.

Packet Pet has no changes in this version.

## What has been tried

| | On a real board | Not confirmed yet |
|---|---|---|
| **Packet Pet** (T-Display-S3) | Menu, WiFi setup, Checkup, the decoy port and new device alerts, visits between two Packet Pets | The fake WiFi alert, the kick-off alert and all the others |
| **Packet Pet** (breadboard) | Runs with a 2" screen, built with `SCREEN_KIND` 2 | The 1.9" screen that the files below are for |
| **Pocket Pet** (color, T-Display-S3) | Installs and runs, and starts without asking for the time again | Its features one by one. They pass their tests on a PC |
| **Pocket Pet Lite** | Nothing yet | Everything. It builds and passes its tests on a PC |

Most of these checks were made on test versions shortly before this one. The v0.3 case has been printed. The Lite's egg case has not.

## Which file do I need?

| Pet and board | File starts with |
|---|---|
| Packet Pet on a LilyGO T-Display-S3 | `packet-pet_t-display-s3` |
| Packet Pet on a breadboard with an ESP32-S3 R8 board | `packet-pet_breadboard-esp32-s3` |
| Pocket Pet (color) on a LilyGO T-Display-S3 | `pocket-pet_t-display-s3` |
| Pocket Pet Lite on a Seeed XIAO ESP32C3 | `pocket-pet_lite-xiao-esp32c3` |

- **`_full.bin`** is for a new board, or for switching to the other pet. Write it at `0x0`.
  **It erases a saved pet and saved WiFi.**
- **`_update.bin`** is for a board that already runs the same pet. Write it at `0x10000`. It is meant to keep your pet and WiFi.

## Install

The easiest way is the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/), in Chrome or Edge on a computer. To build the firmware yourself, follow "Flash it" for [Packet Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/packet-pet/README.md#flash-it)
or [Pocket Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/pocket-pet/README.md). You don't need the files below for either.

To use the files instead, install [esptool](https://docs.espressif.com/projects/esptool/en/latest/) with `pip install esptool`, plug in the board and run one of these:

```
esptool write-flash 0x0 packet-pet_t-display-s3_VERSION_full.bin
esptool write-flash 0x10000 packet-pet_t-display-s3_VERSION_update.bin
```

Check the battery's polarity with a meter before you plug one in. A swapped plug destroys the board.

Found a problem? [Report it here](https://github.com/MJD19994/Pocket-and-Packet-Pet/issues/new/choose).
