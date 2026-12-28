# Packet Pet

A virtual pet for pen testers and home-lab people. It eats WiFi networks, stands guard over yours, spots trackers that follow you, checks
your own network for risky open services, and trains you. What you do most decides what it grows into.

![Packet Pet, a red case shaped like a small animal's head with a screen and three buttons](docs/packet_pet.jpg)

*3D render of the case. The screen shows real firmware graphics with made-up data.*

It runs on a LilyGO T-Display-S3, a ready-made board with a color screen, in a printed case of 72 x 62.5 x 27.4 mm. It shows alerts, beeps, and can send
alerts to your phone. **To try it on a breadboard first,** with an ESP32-S3 R8 board you already have, go to [Breadboard prototype](#breadboard-prototype).

<p align="center"><img src="docs/packet_pet_screens.gif" width="480" alt="Packet Pet's screens, one after another"></p>

<details>
<summary><b>See more screens</b></summary>

![screens](docs/screens.png)
![more screens](docs/screens_2.png)

</details>

**Status: beta, and still being tested.**

- **Firmware:** runs on a T-Display-S3, and the start screen and menu have been seen working. The alerts and the checkup have not been confirmed on a real board yet.
  **The new WiFi setup has not run on a real board either:** the network scan, saving from a phone and the encrypted password were only tested on a PC and in an emulator.
  Radio message reading, alerts, tracker logic, address limits, quizzes and growing up passed 4.4 million checks on a PC,
  including damaged and random radio frames. The screens above are drawn by the real firmware code on a PC, with made-up networks. **No alert has been checked against real radio traffic.**
- **Breadboard version:** compiles, and has not been run on a real board.
- **Case:** an earlier version has been printed. The version described here, with a deeper back, keyed buttons and a paper-clip hole, has not been
  test-printed yet. The pictures of it are renders.

Its sibling is [Pocket Pet](../pocket-pet/README.md), the everyday version. The two are made to visit each other.

## It defends, it does not attack

There is no deauth, jamming, password capture, cracking or keystroke injection code in it.

| Mode | What it does | Sends anything? |
|---|---|---|
| **Scout** | Lists nearby 2.4 GHz networks and warns about open, WEP, WPS and missing PMF | No, it only listens |
| **Guard** | Joins your WiFi and watches for the alerts below | Normal WiFi, a look at who is on your network every 10 minutes, and phone alerts if you set them up |
| **Checkup** | Finds devices on your own network, tries 15 risky services, gives a grade and what to fix, and remembers past results | Yes, on your own network |
| **Dojo** | Quiz with 12 kinds of question, daily ten, bit trainer, and Firewall, a game of allow or block | No |
| **Toolbox** | Tag watch, channel meter, my devices, alert log, passphrase maker, find a signal | Only what the tool needs |
| **Visit** | Meets another pet nearby | A short hello |

**Alerts:** a burst of kick-off (deauth) messages, a likely copy of your network, a new access point using your name, someone touching its decoy ports, a flood
of fake networks, one box answering to many names, a Pwnagotchi, your router's address changing, a new device on your WiFi, a tracker that
seems to follow you, and a Flipper Zero.

**The pet:** four early forms, six adults (Sentry, Scout, Scholar, then Warden, Ranger, Oracle), levels, daily quests, 18 badges, hats, five color themes, and a "fork" that starts a
new pet while keeping your collection.

Checkup asks you to hold **B** each time to confirm that the network is yours or that you have permission. It refuses
anything except the private home-size network it is joined to. Decoy ports can set off your workplace's own monitoring, so ask first there.

**Limits**

- 2.4 GHz only. It cannot see 5 or 6 GHz networks, and may miss channels 12 and 13. On guard it hears only the channel your WiFi uses.
- An alert tells you something is happening, not who is doing it. The alert levels are first guesses and will need tuning.
- **Tag watch is a helper, not protection.** It knows some AirTag-style, Google, Samsung and Tile trackers by their public formats
  ([draft standard](https://datatracker.ietf.org/doc/html/draft-ledvina-apple-google-unwanted-trackers-01), [Google](https://developers.google.com/nearby/fast-pair/specifications/extensions/fmdn)),
  and trackers change address, so it can miss one. If you think someone is tracking you, use your phone's own tracker alerts too.
- Checkup only sees whether a service answers. It is not a vulnerability scan.
- **Phone alerts leave your house.** They go to the web address you enter, such as ntfy.sh, and anyone who knows that address can read them. They include network names. Off unless you set it.
- Your WiFi password is saved **encrypted**, with a key made from numbers inside that one chip, so a copy of the flash alone does not reveal it. Someone who has the pet itself
  and the know-how can still recover it, so use a guest or lab network. The network name and phone-alert address are not encrypted. The network must be WPA2 or better.

## What already exists

Checked on 25 Dec 2026 with MakerWorld's own search. Printables was only covered through web search, because its own
search showed a bot check. **This is a busy category, not an empty gap.**

| Project | How it differs |
|---|---|
| [TamaFi](https://github.com/cifertech/TamaFi), the inspiration, README read 26 Dec 2026 | Custom PCB with motion sensor, microphone, speaker and lights. It also only listens, with no attacks, and its mood shows deauth and probe activity. Its README lists no checkup, tracker alerts, lessons or minigames |
| [nyanBOX](https://github.com/jasonthomashorn/nyanBOX) | Many detectors including trackers and Flippers, with levels. No pet to look after, and it includes attack tools |
| Pwnagotchi and [Minigotchi](https://github.com/dj1ch/minigotchi) | Built around attacking or capturing WiFi. Minigotchi is archived |
| [Netgotchi](https://cnx-software.com/2024/08/24/esp8266-powered-netgotchi-network-security-scanner-aims-to-protect-your-home-network) | Closest in purpose: scans the home network and has a honeypot. USB powered, small OLED |
| [NicoGotchi](https://hackaday.io/project/206896-nicogotchi) | Passive, on an e-paper board. No case mentioned |

We found no defence-only pet that combines guarding, tracker watch, checkups and training.
That is a claim about what we could search, not proof that none exists. TamaFi is by CiferTech (MIT license). None of its code or art is used here.

# Breadboard prototype

For any ESP32-S3 board with **R8** memory (8 MB of PSRAM), a small screen and three buttons. It runs the whole pet from a USB cable: no battery, case or soldering to the board.

**If your board already has a 1.9" screen on it and says T-Display-S3, skip this.** That board is an S3 R8 too, so go straight to [Build it](#build-it).

| Part | Notes |
|---|---|
| ESP32-S3 board with R8 memory | N8R8 or N16R8 both work. It needs pins 4 to 13 free |
| 1.9" SPI screen, ST7789, 170 x 320 | [Waveshare's](https://www.waveshare.com/1.9inch-lcd-module.htm) is $11.99. Its pictures fill the screen exactly |
| 3x tact switch, passive piezo buzzer, 220 ohm resistor | The buzzer is optional |
| Breadboard and jumper wires | Keep the screen's wires short, about 10 cm |

A 2.0 to 2.8" screen of 240 x 320 also works, with black bars above and below. Set `SCREEN_KIND` in `config.h` to 2 for ST7789 or 3 for ILI9341.
A small one-color OLED will not work: the menus need 320 x 170.

![breadboard wiring](docs/breadboard_wiring.png)

| Board pin | To |
|---|---|
| 4, 5, 6 | buttons A, B, C (other legs to GND) |
| 7 | 220 ohm, then buzzer (other leg to GND) |
| 8, 9, 10 | screen RES (or RST), DC, CS |
| 11, 12 | screen SDA (or DIN), SCL (or CLK) |
| 13 | screen BLK (or BL), the backlight |
| 3V3, GND | screen VCC, GND |

These follow [Espressif's pin list](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) for the DevKitC-1. If your board has a different layout, change the numbers at the top of `config.h`.

**Flash it.** In `packet-pet/firmware` run `pio run -e breadboard_s3 -t upload`. Expected ending: `[SUCCESS]`. If the board is not found, hold BOOT, tap RESET, let go and try again.

**Test the wiring.** Hold A while you tap RESET.

![wiring test](docs/wiring_test.png)

| What you see | What to do |
|---|---|
| Nothing, backlight off | Check VCC, GND and pin 13 |
| Backlight on, no picture | Check pins 8 to 12. The names SCL and SDA are easy to swap |
| Red and blue swapped | In `main.cpp`, in the block for a screen on SPI, change `p.rgb_order = false` to `true` |
| Colors look like a negative | In the same place, change `p.invert` to the opposite |
| White frame cut off or shifted | The screen is not 170 x 320, or needs another `SCREEN_KIND` |
| Specks or tearing | Shorten the wires, or lower `SCREEN_HZ` in `config.h` |
| Extra memory shows 0 MB | It is not an R8 board. It may run, but short of memory |

**Different from the finished pet:** it stays awake because it is always on USB, shows no battery level, and pauses when unplugged. It saves its progress. Everything else is the same code.
Messages come out of both USB sockets if your board has two. Type `test` in the serial monitor for the wiring test.

# Build it

## Parts

| Part | Notes | Price |
|---|---|---|
| LilyGO T-Display-S3, **non-touch, without soldered pins** | The touch version and pre-soldered pins do not fit the case | from about $9 |
| LiPo battery, 3.7 V, **with protection circuit**, 1.25 mm plug | At most 34 x 50 mm and 10 mm thick (size 103450). At least 600 mAh: the board charges at 580 mA | $7-10 |
| 3x tact switch 6 x 6 x 5 mm | | <$1 |
| Piezo buzzer, TDK PS1240 type | 12.2 mm across, not the "active" kind | $1 |
| SS12D00 slide switch, 220 ohm resistor | | <$1 |
| 4x M2.5 x 6 and 4x M2.5 x 16 screws | Cut their own thread | $1 |

About **$22** with the board at its lowest price. Prices are approximate, from December 2026.

## Wiring

See the [wiring diagram](docs/packet_pet_wiring.svg). The screen, charger and battery sensing are already on the board.

| From | To |
|---|---|
| Board 1, 2, 3 | buttons A, B, C (other legs to GND) |
| Board 10 | 220 ohm, then buzzer (other leg to GND) |
| Battery + | slide switch end; switch middle to the plug's + |
| Battery - | the plug's - |

**The battery socket has no agreed polarity.** Check which side is + in LilyGO's pin drawing, then check your plug with a
meter. Many ready-made batteries are wired the other way round, and that destroys the board.

## Case

The files are in [`case`](case). Print one of each part. **This version, v0.3, has not been test-printed yet.** The color [Pocket Pet](../pocket-pet/README.md) uses the same case.

| Part | Print | Good to know |
|---|---|---|
| Head front | Face down | Has the button notches and the BOOT hole |
| Head back | Back down | Takes a battery up to 10 mm thick, plus 1 mm of tape |
| Board clamp | Lip up | |
| Button tray | Pockets up | |
| Button A, B, C | Letter down | Two fins on each, so a button only fits its own hole, with the letter upright |

0.2 mm layers (0.12 for the buttons), 3 walls, PLA or PETG, no supports.

![The parts of Packet Pet, spread out: buttons, front, screen board, clamp, tray, battery and back](docs/packet_pet_exploded.jpg)

**Two-color buttons.** Open `Buttons A B C - two colors.3mf` in Bambu Studio with two filaments. The buttons are filament 1 and the letters are
filament 2, such as red and white. If the colors do not come through, or in another slicer, load a button's `body` and `letter` STLs together and answer
yes when asked to treat them as one object with several parts. Only the first 0.6 mm has two colors.
For a printer with one color, use the three files in [`One-color buttons`](case/One-color%20buttons) instead.

**The small hole** to the lower right of the screen reaches the BOOT button with a paper clip. You only need it if the board is not found when you flash it.

**Assembly**

1. Solder thin wires to pins 1, 2, 3, 10 and GND. Those pins sit along the top edge once the board is in the case.
2. Drop the buttons into the front from inside, with their fins towards the screen. If one stays about 1 mm low, it is in the wrong hole. Put the tact switches in the tray and screw it down (2x M2.5 x 6).
3. Slide the board's USB end into the right-hand opening, lay it flat and fit the clamp over the other end (2x M2.5 x 6).
4. In the back, fit the slide switch, buzzer and battery. Put thin foam between the battery and the board.
5. Plug in the battery, fold the wires in and close with 4x M2.5 x 16 from behind.

**Check before printing.** The battery's size and the slide switch came from listings, not a manufacturer's 3D model, so measure yours first.

# Flash it

You need [Git](https://git-scm.com/downloads), VS Code with the PlatformIO extension, and a USB-C *data* cable. The T-Display-S3 build has been flashed this way.
The pioarduino IDE extension is an alternative, but [do not install both](https://community.platformio.org/t/confusion-about-which-extension-to-install-platformio-or-pioarduino-or-both/54190).

1. Download this repo with Git, or with **Code > Download ZIP** and unpack it. Keep all of it, because the firmware also uses the `shared` folder. Open `packet-pet/firmware` in VS Code.
2. In a PlatformIO terminal run `pio run -e tdisplay_s3 -t upload`. Expected ending: `[SUCCESS]`.
3. If the board is not found, slide the switch off and unplug USB. Press BOOT gently with a paper clip until it clicks, plug USB in, let go, then upload again.

**First power-up:** a parcel arrives, and opens after a few minutes or your first activity.

**Set up WiFi,** which Guard and Checkup need:

1. On the pet, open Me > Settings > Set up my WiFi. It shows its own network name and a fresh password.
2. Join that network from a phone and open http://192.168.4.1.
3. Tap your network in the list. If it is missing, use **Scan again** or **Type the name**. WEP, WPA and work-login networks are shown but cannot be picked.
4. Enter its password and, if you want phone alerts, a web address. Tap **Save** and the pet restarts.

**Good to know**

- If the picture is upside down, change `SCREEN_ROTATION` in `config.h` (3 to 1, or 1 to 3). The T-Display-S3 build is set to 1, which is upright in the printed case with the USB socket on the right.
- Updating with the steps above is meant to keep your pet and WiFi. Writing `firmware.factory.bin` at 0x0 erases both, and going back to an older version needs WiFi set up again.
- The screen sleeps after 2.5 minutes unless it is scouting, on guard or on USB.
- It only charges with the slide switch **on**.
- In the serial monitor, `log` and `report` print the alert log and last checkup. `save` prints a backup line that you can paste back.

# Planned: a custom board

A custom circuit board with the buttons, buzzer and switch already on it is a **future plan, and untested**. It has been designed, but none has been made.
The firmware has an early build for it, `packet_pcb`, which compiles and has never run on a board. Do not use it on a T-Display-S3.

# Built with

pioarduino 61.04.00 (Arduino-ESP32 core 4.0.0) and LovyanGFX 1.3.2, which PlatformIO fetches by itself. Their licenses are in [THIRD_PARTY.md](../THIRD_PARTY.md).

To repeat the main PC test: `cd firmware/test`, then `g++ -std=c++17 -O2 -I../src -I../../../shared test_logic.cpp -o t && ./t`.
