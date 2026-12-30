Two pets can now have a family. This is still a beta: things will change, and most of what is new has not been tried on real hardware yet.

**[Try both pets in your browser](https://mjd19994.github.io/Pocket-and-Packet-Pet/demo/)** before you build one.

**New: a guide to every feature**, with pictures, for [Pocket Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/pocket-pet/GUIDE.md) and [Packet Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/packet-pet/GUIDE.md).

**Update both pets before a visit.** A pet on v0.4 can only visit pets that are also on v0.4. Your pet, its things and its family carry over when you update.

## New in Pocket Pet (color and Lite)

- **An egg for two.** Hold two grown pets together and choose **Visit > Egg for two** on both. The egg waits in the nest and hatches when your pet moves out, or when you wave it off. The young one takes after both parents.
- **Egg codes.** No second pet nearby? Swap six-letter codes with a friend under **Visit > Egg code**.
- **Four new adults, twelve in all.** Only a certain pair of parents can have each one. The album tells you which.
- **Ears, horns and wings** that run in the family, and six body colors on the color version.
- **Parents matter.** A young pet starts with a little of what its parents were good at.
- **More life.** Every adult has a move of its own, and there are short scenes for meeting, hatching, growing up and leaving home. The Lite has simpler ones.
- **Fixed:** Pocket Pet only gives you the walking task if a motion sensor is fitted.

## New in Packet Pet

- **Merge.** Two grown pets can merge under **Visit**, and the next fork takes after both. It works with a Pocket Pet too: each side raises its own kind.

## New on both

- **Update over WiFi, optional (LilyGO only).** **Settings > Update** looks for a new version and installs it when you say yes. If the new version does not start, the old one comes back. Packet Pet also looks once a day while on Guard, which you can turn off. USB with the web flasher still works for every version.
- **The version is in Settings**, so you can see what your pet runs.
- **Pocket Pet runs on a breadboard too**, and one breadboard build of each pet now fits both a 1.9" and a 2" ST7789 screen.

## What has been tried

| | On a real board | Not confirmed yet |
|---|---|---|
| **Packet Pet** (T-Display-S3) | Menu, WiFi setup, Checkup, the decoy port and new device alerts, visits between two Packet Pets | Merging on this board. The fake WiFi alert, the kick-off alert and all the others |
| **Pocket Pet** (color, T-Display-S3) | Installs and runs. WiFi time sets the clock. An egg with a Packet Pet on a breadboard | Eggs with another Pocket Pet, egg codes and the new scenes. They pass their tests on a PC |
| **Updating over WiFi** (T-Display-S3) | Pocket Pet: installing a new version, and going back from one that did not start | Packet Pet. Going back from one that hangs was only tried in a simulated board |
| **Breadboard** | Runs with a 2" screen. Packet Pet merges with a Pocket Pet | The 1.9" screen |
| **Pocket Pet Lite** | Nothing yet | Everything. It builds and passes its tests on a PC |

Most of these checks were made on earlier or test versions. The v0.3 case has been printed. The Lite's egg case has not.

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
- **`_update.bin`** is for a board that already runs the same pet. Write it at `0x10000`. It is meant to keep your pet and WiFi. After an update over WiFi the pet may run from the other half of its memory, so run the `erase-region` line below first. The web flasher does this for you.

## Install

The easiest way is the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/), in Chrome or Edge on a computer. To build the firmware yourself, follow "Flash it" for [Packet Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/packet-pet/README.md#flash-it)
or [Pocket Pet](https://github.com/MJD19994/Pocket-and-Packet-Pet/blob/main/pocket-pet/README.md). You don't need the files below for either.

To use the files instead, install [esptool](https://docs.espressif.com/projects/esptool/en/latest/) with `pip install esptool`, plug in the board and run the first line for a `_full.bin`, or the other two for an `_update.bin`:

```
esptool write-flash 0x0 packet-pet_t-display-s3_VERSION_full.bin
esptool erase-region 0xe000 0x2000
esptool write-flash 0x10000 packet-pet_t-display-s3_VERSION_update.bin
```

Check the battery's polarity with a meter before you plug one in. A swapped plug destroys the board.

Found a problem? [Report it here](https://github.com/MJD19994/Pocket-and-Packet-Pet/issues/new/choose).
