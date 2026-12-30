Pocket Pet can now set its own clock over your WiFi, if you want it to. This is still a beta: things will change, and some of it has not been tried on real hardware yet.

**[Try both pets in your browser](https://mjd19994.github.io/Pocket-and-Packet-Pet/demo/)** before you build one.

## New in Pocket Pet (color)

- **WiFi time, optional.** Turn it on in **Settings > WiFi time**, with your phone. The pet then joins your WiFi for a few seconds when you switch it on, and at 04:10 each night while it stays on, gets the time from a public time server and turns WiFi off again. Daylight saving is handled.
- **It never asks for WiFi.** Leave it off and nothing changes: the pet carries on from where its clock stopped, and **B** corrects it for 20 seconds after power-up.
- **Your WiFi password is saved encrypted on the pet.** Use **Forget** to delete it before you give the pet away.
- **Settings now explains both paces**, not just the classic one.

Pocket Pet Lite does not have WiFi time. Lite and Packet Pet have no changes that you would notice in this version.

## What has been tried

| | On a real board | Not confirmed yet |
|---|---|---|
| **Packet Pet** (T-Display-S3) | Menu, WiFi setup, Checkup, the decoy port and new device alerts, visits between two Packet Pets | The fake WiFi alert, the kick-off alert and all the others |
| **Packet Pet** (breadboard) | Runs with a 2" screen, built with `SCREEN_KIND` 2 | The 1.9" screen that the files below are for |
| **Pocket Pet** (color, T-Display-S3) | Installs and runs, and starts without asking for the time again. WiFi time sets the clock | Its features one by one. They pass their tests on a PC |
| **Pocket Pet Lite** | Nothing yet | Everything. It builds and passes its tests on a PC |

Most of these checks were made on test versions shortly before this one. The v0.3 case has been printed. The Lite's egg case has not.

## Which file do I need?

| Pet and board | File starts with |
|---|---|
| Packet Pet on a LilyGO T-Display-S3 | `packet-pet_t-display-s3` |
| Packet Pet on a breadboard with an ESP32-S3 R8 board | `packet-pet_breadboard-esp32-s3` |
| Pocket Pet (color) on a LilyGO T-Display-S3 | `pocket-pet_t-display-s3` |
| Pocket Pet on a breadboard with an ESP32-S3 R8 board | `pocket-pet_breadboard-esp32-s3` |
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
