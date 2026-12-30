# Pocket Pet

A keychain virtual pet in the spirit of the 1990s originals, with a lot more to do. It hatches, gets hungry, makes a mess, falls
ill, sleeps at night, and grows into one of twelve adults, four of which only a certain pair of parents can have, depending on how you treat it and what you do together. There are three
buttons, and it needs no phone, account or WiFi.

**New here? [The guide](GUIDE.md) explains every feature, with pictures.**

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

**Status: beta, and still being tested.** The color version installs and runs on a real T-Display-S3, but its features have not all been checked there. Lite has not run on a real board yet. Both compile and pass their tests on a PC. The pictures are drawn by the real firmware code on a PC.

# What it can do

This is the same for both versions.

**A** moves along, **B** picks, **C** goes back. On the main screen **C** opens Places.

| | |
|---|---|
| **Care** | Eight foods with a favourite and a hated one, sweets, medicine, cleaning, lights out, teaching manners |
| **Six games** | Which way?, Hop!, Fruit catch, Echo, Stop the star, Higher or lower |
| **Garden** | Plant, water and harvest four crops, then feed them to your pet |
| **Shop, wardrobe and rooms** | Coins buy food, eight things to wear and five rooms |
| **Today's tasks** | Small daily jobs that pay coins |
| **Steps** | Your walking counts, if the motion sensor is fitted |
| **Visits and eggs** | Two pets held near each other can play, swap gifts and have an egg that inherits from both: coat, tail, ears, horns, wings, body color and more. No second pet nearby? Swap egg codes with a friend. A pet on v0.4 can only visit pets that are also on v0.4 |
| **Looks** | Seven coats (one rare), five tails, cheeks, brows, ears, horns and wings, handed down the family. The color version adds six body colors |
| **Collection** | An album of all twelve adults, 21 badges and a family tree |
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
| Fernling and Sootle as parents | Duskbud |
| Pipwing and Mossback as parents | Nestback |
| Kittle and Lopper as parents | Loppet |
| Tusker and Grumble as parents | Rumblehorn |

It never dies. It goes off to see the world and leaves an egg. The **relaxed** pace (the default) gives you an hour to answer a call, and
**classic** gives you 20 minutes.

# Pocket Pet (color)

## Parts and wiring

The same parts, wires and case as the off-the-shelf Packet Pet, so follow [Build it](../packet-pet/README.md#build-it) in Packet Pet's README. The case is also on [MakerWorld](https://makerworld.com/en/models/3969149-pocket-pet-and-packet-pet-t-display-s3).

<p align="center"><img src="docs/photo_front.jpg" width="480" alt="Pocket Pet running in the red printed case"></p>

The wiring in short:

| From | To |
|---|---|
| Board 1, 2, 3 | buttons A, B, C (other legs to GND) |
| Board 10 | 220 ohm, then buzzer (other leg to GND) |
| Battery + | slide switch end; switch middle to the plug's + |
| Battery - | the plug's - |
| *Optional* 17, 18 | SCL, SDA of a step counter or clock board, which also need 3V3 and GND. The case has no mount for them |

**The battery socket has no agreed polarity.** Check which side is + in LilyGO's pin drawing, then check your plug with a meter. A swapped plug destroys the board.

## Flash it

**The easy way:** open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer, plug in the board and pick your pet. Its update button keeps the pet you have.

**To build it yourself,** you need [Git](https://git-scm.com/downloads), VS Code with the PlatformIO extension, and a USB-C *data* cable.
The pioarduino IDE extension is an alternative, but do not install both. Flashing replaces whatever is on the board, including Packet Pet.

1. Download this repo with Git, or with **Code > Download ZIP** and unpack it. Keep all of it, because the firmware also uses the `shared` folder.
2. Plug the bare board into the PC. No battery or buttons are needed yet.
3. In VS Code, open the folder `pocket-pet/firmware`.
4. In a PlatformIO terminal run `pio run -e tdisplay_s3 -t upload`. Expected ending: `[SUCCESS]`, with Flash at about 19%.
5. If the board is not found, unplug it, hold its BOOT button while plugging it back in, and upload again.

**Try it before soldering.** The board's own two buttons work too: tap **BOOT** for A, hold BOOT for C, and press the other one for B. Set the clock and date, then wait 3
minutes for the egg to hatch.

- The press that wakes a dim or dark screen does nothing else.
- The screen lights up by itself when the pet calls or grows up, and for the alarm and focus timer.
- The picture is upright with the USB socket on the right, as in the printed case. To turn it over, change `SCREEN_ROTATION` in `config.h` from 1 to 3. Brightness and times are there too.
- To put Packet Pet back, run `pio run -e tdisplay_s3 -t upload` in `packet-pet/firmware`.

## On a breadboard (optional)

Pocket Pet also runs on an ESP32-S3 board with R8 memory and a 1.9" or 2" ST7789 screen. Wire it as in [Packet Pet's breadboard section](../packet-pet/README.md#breadboard-prototype-optional),
then pick it in the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) under **Building on a breadboard?**, or run `pio run -e breadboard_s3 -t upload` in `pocket-pet/firmware`.

## WiFi time (optional)

Nothing on the board keeps time while it is switched off. If you like, the pet can set its own clock over your WiFi.
It never asks for this: you turn it on yourself, and everything else works without it.

1. On the pet, press **C** for Places, then open **Settings > WiFi time** and press **B**.
2. On your phone, join the network that the pet shows, and open `192.168.4.1`.
3. Pick your WiFi (2.4 GHz only), type its password, check the time zone and press **Save**.

The pet then joins your WiFi for a few seconds each time you switch it on, and at 04:10 each night while it stays on.
It asks a public time server for the time and turns WiFi off again. Daylight saving is handled.
Away from home it carries on from where its clock stopped, and **B** on the home screen corrects it.

Your WiFi password is saved encrypted on the pet. Use **Forget** to delete it before you give the pet away. Pocket Pet Lite does not have WiFi time.

## Update

There are two ways. Both keep your pet.

- **USB:** open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer. This works for every version of the pet.
- **WiFi (LilyGO only, optional):** open **Settings > Update** and press **B** to look for a new version. If there is one, press **B** again to install it. It uses the WiFi you saved under WiFi time.

The pet never looks for updates by itself. If a new version does not start, the old one comes back.

# Pocket Pet Lite (black and white)

![screens](docs/screens.png)

**Nobody has built Lite yet.** The firmware compiles and passes its tests on a PC. The case was only checked in software, so the pictures are renders.

Its sibling is [Packet Pet](../packet-pet/README.md), for security people. The two are made to visit each other.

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

**Before printing, measure your battery, slide switch, and how far the XIAO's USB socket sticks out** (1.5 mm assumed). Their sizes came from shop listings or photos, so yours may differ.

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

# Flash Lite

Do this before closing the case, with the battery switch **off**.

**The easy way:** open the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) in Chrome or Edge on a computer, plug in the board and pick your pet. This has not been tried on a real Lite yet.

**To build it yourself,** you need [Git](https://git-scm.com/downloads), VS Code with the PlatformIO extension, and a USB-C *data* cable.
The pioarduino IDE extension is an alternative, but do not install both.

1. Download this repo with Git, or with **Code > Download ZIP** and unpack it. Keep all of it, because the firmware also uses the `shared` folder. Open `pocket-pet/firmware` in VS Code.
2. Slide the battery switch **off** before plugging in USB.
3. In a PlatformIO terminal run `pio run -e xiao_c3 -t upload`. Expected ending: `[SUCCESS]`, with Flash at about 88%.
4. If the board is not found, unplug it, hold its BOOT button while plugging it back in, and upload again.

**First power-up:** set the clock and date with the buttons, then wait 3 minutes for the egg to hatch.

- Without a clock chip the clock stops while it is switched off. Press B just after power-up to correct it. The pet itself is always saved.
- It only charges with the slide switch **on**.
- **Backup:** in the serial monitor type `save` and keep the line it prints. Paste that line back to restore the pet.

# Planned: custom boards

Custom circuit boards for Pocket Pet are a **future plan, and untested**. None has been made.

# Built with

pioarduino 61.04.00 (Arduino-ESP32 core 4.0.0). Lite's display driver is included. The color version uses LovyanGFX 1.3.2, which PlatformIO fetches by itself. The small font
is from Adafruit GFX. Their licenses are in [THIRD_PARTY.md](../THIRD_PARTY.md).
