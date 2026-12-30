# Packet Pet

A virtual pet for pen testers and home-lab people. It eats WiFi networks, stands guard over yours, spots trackers that follow you, checks
your own network for risky open services, and trains you. What you do most decides what it grows into.

**New here? [The guide](GUIDE.md) explains every feature, with pictures.**

![Packet Pet, a red case shaped like a small animal's head with a screen and three buttons](docs/packet_pet.jpg)

*3D render of the case. The screen shows real firmware graphics with made-up data.*

**[Try it in your browser](https://mjd19994.github.io/Pocket-and-Packet-Pet/demo/)** before you build one. It runs the pet's own code, with made-up networks and alerts.

It runs on a LilyGO T-Display-S3, a ready-made board with a color screen, in a printed case of 72 x 62.5 mm, 22.4 or 27.4 mm thick depending on the back. It shows alerts, beeps, and can send
alerts to your phone. **To try it on a breadboard first,** with an ESP32-S3 R8 board you already have, go to [Breadboard prototype](#breadboard-prototype-optional).

<p align="center"><img src="docs/packet_pet_screens.gif" width="480" alt="Packet Pet's screens, one after another"></p>

<details>
<summary><b>See more screens</b></summary>

![screens](docs/screens.png)
![more screens](docs/screens_2.png)

</details>

**Status: beta, and still being tested.**

- **Works on a real board:** the start screen, menu, WiFi setup, Checkup, the decoy port and new device alerts, and two Packet Pets visiting each other.
- **Not confirmed on a real board yet:** the fake WiFi alert, the kick-off alert and all the others. They pass their tests on a PC.
- **Breadboard version:** runs on a real board with a 2" screen. The 1.9" one has not been tried.
- **Case:** v0.3 has been printed with the deeper back, and closes with a 10 mm battery inside. The BOOT hole works.

The screens shown here are drawn by the real firmware code on a PC, with made-up data.

Its sibling is [Pocket Pet](../pocket-pet/README.md), the everyday version. The two are made to visit each other.

## It defends, it does not attack

There is no deauth, jamming, password capture, cracking or keystroke injection code in it.

| Mode | What it does | Sends anything? |
|---|---|---|
| **Scout** | Lists nearby 2.4 GHz networks and warns about open, WEP, WPS and missing PMF | No, it only listens |
| **Guard** | Joins your WiFi and watches for the alerts below | Normal WiFi, a look at who is on your network every 5 minutes, or sooner when something new joins, and phone alerts if you set them up, and once a day a look at this project's website for a new version (you can turn that off) |
| **Checkup** | Finds devices on your own network, tries 15 risky services, gives a grade and what to fix, and remembers past results | Yes, on your own network |
| **Dojo** | Quiz with 12 kinds of question, daily ten, bit trainer, and Firewall, a game of allow or block | No |
| **Toolbox** | Tag watch, channel meter, my devices, alert log, passphrase maker, find a signal, Fix-it page | Only what the tool needs |
| **Visit** | Meets another pet nearby. Two grown pets can merge, and the next fork takes after both. A pet on v0.4 can only visit pets that are also on v0.4 | A short hello |

**Guard stays on** when you go back to the home screen, until you stop it with **B** on its own screen. It pauses while another job needs the radio, then carries on.
It keeps the pet awake, so it uses more battery, and it stops below 15% unless the pet is charging. After a restart you start it again yourself.

**One word at the top of the home screen** says how the pet is doing, such as On Guard, Hungry or Worried. A small shield beside it means that Guard is on.

**Alerts:** a burst of kick-off (deauth) messages, a likely copy of your network, a new access point using your name, someone touching its decoy ports, a flood
of fake networks, one box answering to many names, a Pwnagotchi, your router's address changing, a new device on your WiFi, a tracker that
seems to follow you, and a Flipper Zero.

**The pet:** four early forms, six adults (Sentry, Scout, Scholar, then Warden, Ranger, Oracle), levels, daily quests, 18 badges, hats, five color themes, and a "fork" that starts a
new pet while keeping your collection.

Checkup asks you to hold **B** each time to confirm that the network is yours or that you have permission. It refuses
anything except the private home-size network it is joined to. Decoy ports can set off your workplace's own monitoring, so ask first there.

**The Fix-it page:** Toolbox > Fix-it page, or **B** on a Checkup report, shows a web address and a PIN. Open it from a phone or computer on the same WiFi
to see everything the pet found, with steps to fix each problem. You can name devices, mark a finding as checked, check one device again and download a report. Each day the pet picks one thing to fix first.
**Back up or restore** on that page saves your pet to a file and brings it back. WiFi details and device names are not in the file.
The pet looks worried while something needs fixing, and celebrates when you fix it. A finding never costs it fuel, mood or bits.

**Limits**

- 2.4 GHz only. It cannot see 5 or 6 GHz networks, and may miss channels 12 and 13. On guard it hears only the channel your WiFi uses.
- An alert tells you something is happening, not who is doing it. The alert levels are first guesses and will need tuning.
- **Tag watch is a helper, not protection.** It knows some AirTag-style, Google, Samsung and Tile trackers,
  and trackers change address, so it can miss one. If you think someone is tracking you, use your phone's own tracker alerts too.
- Checkup only sees whether a service answers. It is not a vulnerability scan.
- The Fix-it page is only up while its screen is open, and the PIN is new each time. It uses plain `http`, so someone who can already read your WiFi traffic could read it too. It never changes or blocks other devices.
- **Phone alerts leave your house.** They go to the web address you enter, such as ntfy.sh, and anyone who knows that address can read them. They include network names. Off unless you set it.
- Your WiFi password is saved **encrypted**, with a key made from numbers inside that one chip, so a copy of the flash alone does not reveal it. Someone with the pet itself
  and the know-how could recover it, so use **Settings > Forget my WiFi** to delete it before you give the pet away. The network name and phone-alert address are not encrypted. The network must be WPA2 or better.

# Build it

## Parts

| Part | Notes | Price |
|---|---|---|
| LilyGO T-Display-S3, **non-touch, without soldered pins** | The touch version and pre-soldered pins do not fit the case | from about $9 |
| LiPo battery, 3.7 V, **with protection circuit**, 1.25 mm plug | At most 34 x 50 mm. Up to 6 mm thick (603450) for the slim back, or 10 mm (103450) for the deeper back. At least 600 mAh: the board charges at 580 mA | $7-10 |
| 3x tact switch 6 x 6 x 5 mm | | <$1 |
| Piezo buzzer, TDK PS1240 type | 12.2 mm across, not the "active" kind | $1 |
| SS12D00 slide switch, 220 ohm resistor | | <$1 |
| 4x M2 x 6 screws, plus 4x M2 x 12 (slim back) or 4x M2 x 16 (deeper back) | Go straight into the printed holes | $1 |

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

The files are on [MakerWorld](https://makerworld.com/en/models/3969149-pocket-pet-and-packet-pet-t-display-s3) and in [`case`](case). Print one of each part, but only one of the two backs. Both fit the same front. The color [Pocket Pet](../pocket-pet/README.md) uses the same case.

| Front | USB side | Switch side |
|---|---|---|
| ![Printed Packet Pet from the front](docs/photo_front.jpg) | ![The USB opening](docs/photo_usb_side.jpg) | ![The power switch](docs/photo_switch_side.jpg) |

**Before printing, measure your battery and slide switch.** Their sizes came from shop listings, so yours may differ.

| Part | Print | Good to know |
|---|---|---|
| Head front | Face down | Has the button notches and the BOOT hole |
| Head back, slim | Back down | For a battery up to 6 mm thick |
| Head back, 10 mm battery | Back down | 5 mm deeper, for a battery up to 10 mm thick, plus 1 mm of tape |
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

<p align="center"><img src="docs/photo_inside.jpg" width="560" alt="The open case, with the board in the front half and the battery in the back"></p>

1. Solder thin wires to pins 1, 2, 3, 10 and GND. Those pins sit along the top edge once the board is in the case.
2. Drop the buttons into the front from inside, with their fins towards the screen. If one stays about 1 mm low, it is in the wrong hole. Put the tact switches in the tray and screw it down (2x M2 x 6).
3. Slide the board's USB end into the right-hand opening, lay it flat and fit the clamp over the other end (2x M2 x 6).
4. In the back, fit the slide switch, buzzer and battery. Put thin foam between the battery and the board.
5. Plug in the battery, fold the wires in and close from behind with 4x M2 x 12 (slim back) or 4x M2 x 16 (deeper back).

# Flash it

**The easy way:** open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer, plug in the board and pick your pet. Its update button keeps the pet you have.

**To build it yourself,** you need [Git](https://git-scm.com/downloads), VS Code with the PlatformIO extension, and a USB-C *data* cable. The T-Display-S3 build has been flashed this way.
The pioarduino IDE extension is an alternative, but do not install both.

1. Download this repo with Git, or with **Code > Download ZIP** and unpack it. Keep all of it, because the firmware also uses the `shared` folder. Open `packet-pet/firmware` in VS Code.
2. In a PlatformIO terminal run `pio run -e tdisplay_s3 -t upload`. Expected ending: `[SUCCESS]`.
3. If the board is not found, slide the switch off and unplug USB. Press BOOT gently with a paper clip until it clicks, plug USB in, let go, then upload again.

**First power-up:** a parcel arrives, and opens after a few minutes or your first activity.

**Set up WiFi,** which Guard and Checkup need:

1. On the pet, open Me > Settings > Set up my WiFi. It shows its own network name and a fresh password.
2. Join that network from a phone and open http://192.168.4.1.
3. Tap your network in the list. If it is missing, use **Scan again** or **Type the name**. WEP, WPA and work-login networks are shown but cannot be picked.
4. Enter its password and, if you want phone alerts, a web address. Tap **Save** and the pet restarts.

**Update.** There are two ways. Both keep your pet and WiFi.

- **USB:** open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer. This works for every version of the pet.
- **WiFi (LilyGO only, optional):** open **Me > Settings > Update** and press **B** to look for a new version. If there is one, press **B** again to install it.

While it is on Guard, the pet also looks for a new version once a day and tells you if there is one. **A** on that page turns this off. If a new version does not start, the old one comes back.

**Good to know**

- If the picture is upside down, change `SCREEN_ROTATION` in `config.h` (3 to 1, or 1 to 3). The T-Display-S3 build is set to 1, which is upright in the printed case with the USB socket on the right.
- Updating with the steps above is meant to keep your pet and WiFi.
- The screen sleeps after 2.5 minutes unless it is scouting, on guard or on USB.
- It only charges with the slide switch **on**.
- In the serial monitor, `log` and `report` print the alert log and last checkup. `save` prints a backup line that you can paste back.

# Breadboard prototype (optional)

For any ESP32-S3 board with **R8** memory (8 MB of PSRAM), a small screen and three buttons. It runs the whole pet from a USB cable: no battery, case or soldering to the board.
Pocket Pet runs on the same wiring, so you can switch pets without moving a wire.

**If your board already has a 1.9" screen on it and says T-Display-S3, skip this.** That board is an S3 R8 too, so go straight to [Build it](#build-it).

| Part | Notes |
|---|---|
| ESP32-S3 board with R8 memory | N8R8 or N16R8 both work. It needs pins 4 to 13 free |
| 1.9" (170 x 320) or 2" (240 x 320) SPI screen, ST7789 | [Waveshare's 1.9"](https://www.waveshare.com/1.9inch-lcd-module.htm) is $11.99. The pictures fill that one exactly |
| 3x tact switch, passive piezo buzzer, 220 ohm resistor | The buzzer is optional |
| Breadboard and jumper wires | Keep the screen's wires short, about 10 cm |

A 2" screen shows black bars above and below the picture. For an ILI9341 screen, set `SCREEN_KIND` in `config.h` to 3 and build it yourself.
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

These pins suit the ESP32-S3-DevKitC-1. If your board has a different layout, change the numbers at the top of `config.h`.

**Flash it.** Open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer, open **Building on a breadboard?** and pick a pet.

**To build it yourself,** set up your PC and open the firmware as in [Flash it](#flash-it), then run `pio run -e breadboard_s3 -t upload`. Expected ending: `[SUCCESS]`. If the board is not found, hold BOOT, tap RESET, let go and try again.

**Test the wiring.** Hold A while you tap RESET.

![wiring test](docs/wiring_test.png)

| What you see | What to do |
|---|---|
| Nothing, backlight off | Check VCC, GND and pin 13 |
| Backlight on, no picture | Check pins 8 to 12. The names SCL and SDA are easy to swap |
| Red and blue swapped | In `main.cpp`, in the block for a screen on SPI, change `p.rgb_order = false` to `true` |
| Colors look like a negative | In the same place, change `p.invert` to the opposite |
| White frame cut off or shifted | The screen is not an ST7789 of 1.9" or 2", or needs another `SCREEN_KIND` |
| Specks or tearing | Shorten the wires, or lower `SCREEN_HZ` in `config.h` |
| Extra memory shows 0 MB | It is not an R8 board. It may run, but short of memory |

**Different from the finished pet:** it stays awake because it is always on USB, shows no battery level, and pauses when unplugged. It saves its progress. Everything else is the same code.

# Planned: a custom board

A custom circuit board with the buttons, buzzer and switch already on it is a **future plan, and untested**. It has been designed, but none has been made.
The `packet_pcb` build is for that board only. Do not flash it to a T-Display-S3.

# Built with

pioarduino 61.04.00 (Arduino-ESP32 core 4.0.0) and LovyanGFX 1.3.2, which PlatformIO fetches by itself. Their licenses are in [THIRD_PARTY.md](../THIRD_PARTY.md).
