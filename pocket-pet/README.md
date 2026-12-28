# Pocket Pet

A keychain virtual pet in the spirit of the 1990s originals, with a lot more to do. It hatches, gets hungry, makes a mess, falls
ill, sleeps at night, and grows into one of eight adults depending on how you treat it and what you do together. There are three
buttons, and it needs no phone, account or WiFi.

![Pocket Pet in a mint green case and Pocket Pet Lite in a lilac egg](docs/pocket_pet.jpg)

*3D renders. The screens show real firmware graphics. Print the cases in any color you like.*

It comes in two versions with the same pet, rules and games:

| | **Pocket Pet** | **Pocket Pet Lite** |
|---|---|---|
| Screen | Full color, 1.9" 320x170 | Black and white, 1.3" 168x144 |
| Idle | Dims after 20 seconds, off after 45. The pet lives on and beeps when it needs you | Always on |
| Board | LilyGO T-Display-S3 | Seeed XIAO ESP32C3 |
| Case | The same as [Packet Pet](../packet-pet/README.md)'s | Its own egg |
| Battery life | Not measured | Not measured, calculated at 3 to 4 weeks |

<p align="center"><img src="docs/pocket_pet_screens.gif" width="480" alt="Pocket Pet's color screens, one after another"></p>

<details>
<summary><b>See more screens</b></summary>

![color screens](docs/screens_colour.png)

</details>

**Status: beta. Neither version has been confirmed on a real board yet.** Both compile. The rules, which both share, passed 224 million checks on a PC. A
second test mashed the buttons through every color screen without a fault. The pictures are drawn by the real firmware code on a PC.

# Pocket Pet (color)

## Parts and wiring

The same parts, wires and case as the off-the-shelf Packet Pet, so follow [Build it](../packet-pet/README.md#build-it) in Packet Pet's README. In short:

| From | To |
|---|---|
| Board 1, 2, 3 | buttons A, B, C (other legs to GND) |
| Board 10 | 220 ohm, then buzzer (other leg to GND) |
| Battery + | slide switch end; switch middle to the plug's + |
| Battery - | the plug's - |
| *Optional* 17, 18 | SCL, SDA of a step counter or clock board, which also need 3V3 and GND. The case has no mount for them |

**The battery socket has no agreed polarity.** Check which side is + in LilyGO's pin drawing, then check your plug with a meter. A swapped plug destroys the board.

## Flash it

You need the same programs as for Lite (see [Flash Lite](#flash-lite)). This replaces whatever is on the board, including Packet Pet.

1. Plug the bare board into the PC with a USB-C *data* cable. No battery or buttons are needed yet.
2. In VS Code, open the folder `pocket-pet/firmware`.
3. In a PlatformIO terminal run `pio run -e tdisplay_s3 -t upload`. Expected ending: `[SUCCESS]`, with Flash at about 17%.
4. If the board is not found, unplug it, hold its BOOT button while plugging it back in, and upload again.

**Try it before soldering.** The board's own two buttons work too: tap **BOOT** for A, hold BOOT for C, and press the other one for B. Set the clock and date, then wait 3
minutes for the egg to hatch.

- The press that wakes a dim or dark screen does nothing else.
- The screen lights up by itself when the pet calls or grows up, and for the alarm and focus timer.
- Plugged into a computer, the screen still goes off, but the chip stays awake so the serial monitor keeps working.
- The picture is upright with the USB socket on the right, as in the printed case. To turn it over, change `SCREEN_ROTATION` in `config.h` from 1 to 3. Brightness and times are there too.
- To put Packet Pet back, run `pio run -e tdisplay_s3 -t upload` in `packet-pet/firmware`.

# Pocket Pet Lite (black and white)

The egg-shaped case is 66 x 82 x 17.4 mm. Everything below is about Lite, except [What it can do](#what-it-can-do), which is the same for both versions.

![screens](docs/screens.png)

**Nobody has built Lite yet.** The firmware compiles and passed the PC tests, including three simulated years, random button mashing, damaged save data and
garbage radio messages. The case was only checked in software, so the pictures are renders.

Its sibling is [Packet Pet](../packet-pet/README.md), for security people. The two are made to visit each other.

## What it can do

**A** moves along, **B** picks, **C** goes back. On the main screen **C** opens Places.

| | |
|---|---|
| **Care** | Eight foods with a favourite and a hated one, sweets, medicine, cleaning, lights out, teaching manners |
| **Six games** | Which way?, Hop!, Fruit catch, Echo, Stop the star, Higher or lower |
| **Garden** | Plant, water and harvest four crops, then feed them to your pet |
| **Shop, wardrobe and rooms** | Coins buy food, eight things to wear and five rooms |
| **Today's tasks** | Small daily jobs that pay coins |
| **Steps** | Your walking counts, if the motion sensor is fitted |
| **Visits and eggs** | Two pets held near each other can play, swap gifts and have an egg that inherits from both |
| **Looks** | Seven coats (one rare), five tails, cheeks and brows, handed down the family |
| **Collection** | An album of all eight adults, 20 badges and a family tree |
| **Useful** | Clock, alarm and a 25 minute focus timer that the pet sits through with you |
| **Extras** | Seasons and holidays, old age, babysitter pause, and a backup you can copy to a PC |

**Who it becomes**

| How you live together | Adult |
|---|---|
| Prompt care and good manners | Fernling |
| Good care | Lopper |
| Good care, too many sweets | Tusker |
| Poor care | Grumble |
| Good care and lots of walking | Pipwing |
| Good care and lots of gardening | Mossback |
| Good care and lots of visits | Kittle |
| Good care and lots of evening games | Sootle |

It never dies. It goes off to see the world and leaves an egg. The **relaxed** pace (the default) gives you an hour to answer a call, and
**classic** gives you 20 minutes.

## What already exists

Checked on 25 Dec 2026 with MakerWorld's own search. Printables was only covered through web search, because its own search showed a bot check.
**Virtual pets are a busy category, not an empty gap.** MakerWorld lists about 48 results for ESP32 pets, mostly cases for one ready-made board.

| | What it has | What is missing or criticised |
|---|---|---|
| Bandai's Tamagotchi Paradise ([review](https://www.screenhub.com.au/news/reviews/tamagotchi-paradise-review-2673268/), [review](https://t-ono.net/game-reviews/bandais-tamagotchi-paradise-virtual-pet-device-review.html)) | 50+ characters, inherited looks, games, shop | Repetitive, slow to unlock, throwaway batteries, closed |
| [TamaFi](https://github.com/cifertech/TamaFi), README read 26 Dec 2026 | Color screen, custom PCB with motion sensor, microphone, speaker and four lights, 11 achievements, a Windows companion app. Hunts by listening to WiFi and Bluetooth | Custom PCB only. Its README lists no minigames, breeding, garden or shop |
| [Paw Pet](https://hackaday.io/project/183032-paw-pet) | The same kind of always-on display, custom PCB, printed case | Pet software still in progress |

We found no open pet that has all of this in one kit: breeding, garden, shop, several games, steps and an always-on screen.
That is a claim about what we could search, not proof that none exists.

The idea came from [TamaFi](https://github.com/cifertech/TamaFi) by CiferTech (MIT license). None of its code or art is used here.
"Tamagotchi" is a trademark of Bandai, which has no connection with this project.

# Build Lite

## Parts

| Part | Notes | Price |
|---|---|---|
| Seeed XIAO ESP32C3 | With its little antenna, no headers | about $5 |
| [Adafruit 3502](https://www.adafruit.com/product/3502) Sharp memory display, 1.3" 168x144 | | about $25 |
| LiPo 503035, 3.7 V 500 mAh, **with protection circuit** | At least 400 mAh: Seeed lists 380 mA fast charging | $5-8 |
| 3x tact switch 6 x 6 x 5 mm | | <$1 |
| Piezo buzzer, TDK PS1240 type | 12.2 mm across, not the "active" kind | $1 |
| SS12D00 slide switch | | <$1 |
| 220 ohm, 2x 200k, 100 nF | | <$1 |
| 6x M2.5 x 6, 3x M2.5 x 10 screws | Cut their own thread | $1 |
| *Optional:* LSM6DS3TR-C motion sensor board | Adds the step counter | varies |
| *Optional:* DS3231 or RV-3028 clock board | Keeps time while switched off | varies |

About **$40** without the optional boards. Prices are approximate, from December 2026. **The case has no
mount for the optional boards**, and nobody has checked that they fit.

## Wiring

See the [wiring diagram](docs/pocket_pet_wiring.svg). Solder the wires flat to the pads, because pin headers do not fit.

| From | To |
|---|---|
| XIAO 3V3, GND | display VIN, GND |
| XIAO D5, D10, D6 | display CLK, DI, CS |
| XIAO D2, D3, D7 | buttons A, B, C (other legs to GND) |
| XIAO D4 | 220 ohm, then buzzer (other leg to GND) |
| Battery + | slide switch end; switch middle to BAT + under the XIAO |
| Battery - | BAT - under the XIAO |
| D1 | 200k to BAT + (XIAO side of the switch), 200k to GND, 100 nF to GND |
| *Optional* D8, D0 | SDA, SCL of the extra boards, which also need 3V3 and GND |

**Check the battery polarity with a meter first.** Swapped wires will destroy the XIAO.

## Case

The files are in [`case-lite`](case-lite). **It has not been test-printed yet.** The pet is 66 x 82 x 17.4 mm, plus the key loop.

| Part | Print |
|---|---|
| Egg front | Face down |
| Egg back | Back down |
| Display bar | Print 2, flat |
| Button tray | Pockets up |
| Button A, B, C | Letter down, in a contrasting color |

0.2 mm layers (0.12 for the buttons), 3 walls, PLA or PETG, no supports.

![exploded](docs/exploded.png)

**Assembly**

1. Drop the buttons into the front from inside. Put the tact switches in the tray and screw it down (2x M2.5 x 6).
2. Lay the display in the front and hold it with the two bars (4x M2.5 x 6). Snug, not tight: there is glass behind them.
3. In the back, fit the slide switch, buzzer and battery. The XIAO goes in with its parts facing the back and USB
   in the opening. Stick the antenna to an inside wall.
4. Fold the wires in and close with 3x M2.5 x 10 from behind. Nothing should press on the battery.

**Check before printing.** These came from listings or photos, not a manufacturer's 3D model: the battery's size,
the slide switch, and how far the XIAO's USB socket sticks out (1.5 mm assumed). Measure yours first.

# Flash Lite

Do this before closing the case. You need [Git](https://git-scm.com/downloads), VS Code with the PlatformIO extension, and a USB-C *data* cable.
The pioarduino IDE extension is an alternative, but [do not install both](https://community.platformio.org/t/confusion-about-which-extension-to-install-platformio-or-pioarduino-or-both/54190).

1. Download this repo with Git, or with **Code > Download ZIP** and unpack it. Keep all of it, because the firmware also uses the `shared` folder. Open `pocket-pet/firmware` in VS Code.
2. Slide the battery switch **off** before plugging in USB.
3. In a PlatformIO terminal run `pio run -e xiao_c3 -t upload`. Expected ending: `[SUCCESS]`, with Flash at about 88%.
4. If the board is not found, unplug it, hold its BOOT button while plugging it back in, and upload again.

**First power-up:** set the clock and date with the buttons, then wait 3 minutes for the egg to hatch.

- Without a clock chip it asks for the time after each power-off. The pet itself is always saved.
- It only charges with the slide switch **on**.
- Battery life is a **calculation, not a measurement**: roughly 3 to 4 weeks per charge.
- **Backup:** in the serial monitor type `save` and keep the line it prints. Paste that line back to restore the pet.

# Planned: custom boards

Custom circuit boards for Pocket Pet are a **future plan, and untested**. None has been made.

# Built with

pioarduino 61.04.00 (Arduino-ESP32 core 4.0.0). Lite's display driver is included. The color version uses LovyanGFX 1.3.2, which PlatformIO fetches by itself. The small font
is from Adafruit GFX. Their licenses are in [THIRD_PARTY.md](../THIRD_PARTY.md).

To repeat the PC test: `cd firmware/test`, then
`g++ -std=c++17 -O2 -I../src -I../../../shared test_core.cpp -o t && ./t`. Do the same with `test_colour.cpp` for the color screens.
