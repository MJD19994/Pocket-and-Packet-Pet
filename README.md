<p align="center"><img src="docs/banner.jpg" alt="Pocket Pet and Packet Pet: a red Packet Pet, a lilac Pocket Pet Lite and a mint green Pocket Pet" width="100%"></p>

<p align="center">
<a href="https://github.com/MJD19994/Pocket-and-Packet-Pet/actions/workflows/build.yml"><img src="https://github.com/MJD19994/Pocket-and-Packet-Pet/actions/workflows/build.yml/badge.svg" alt="Build and test"></a>
<img src="https://img.shields.io/badge/state-beta-f5a623" alt="State: beta">
<img src="https://img.shields.io/badge/board-ESP32--S3%20%7C%20ESP32--C3-3fc7a2" alt="Boards: ESP32-S3 and ESP32-C3">
<a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-a88bf0" alt="License: MIT"></a>
</p>

<p align="center">
Two little pets with the heart of a 1990s keychain toy and a lot more to do.<br>
A small ESP32 board, three buttons and a 3D-printed case. No account, no app.
</p>

<p align="center"><b><a href="pocket-pet/README.md">Meet Pocket Pet</a> &nbsp;·&nbsp; <a href="packet-pet/README.md">Meet Packet Pet</a> &nbsp;·&nbsp; <a href="https://mjd19994.github.io/Pocket-and-Packet-Pet/demo/">Try it in your browser</a> &nbsp;·&nbsp; <a href="https://makerworld.com/en/models/3969149-pocket-pet-and-packet-pet-t-display-s3">Case on MakerWorld</a> &nbsp;·&nbsp; <a href="#build-your-own">Build your own</a></b></p>

---

## Which one is yours?

<table>
<tr>
<td width="50%" align="center"><img src="docs/pocket_pet_screens.gif" alt="Pocket Pet's screens"></td>
<td width="50%" align="center"><img src="docs/packet_pet_screens.gif" alt="Packet Pet's screens"></td>
</tr>
<tr>
<td valign="top">

### Pocket Pet

**For everyone.** Hatch it, feed it, spoil it, and see which of twelve adults it becomes.

- Six games, a garden, a shop and a wardrobe
- Coats and tails handed down through the family
- Never dies. It goes off to see the world and leaves you an egg
- Color, or a black and white **Lite** with a screen that is always on

**[See everything it can do](pocket-pet/GUIDE.md)** · **[Read more and build it](pocket-pet/README.md)**

</td>
<td valign="top">

### Packet Pet

**For pen testers and home-lab people.** It lives on WiFi and keeps watch over yours.

- Warns about fake networks, kick-off attacks and trackers that seem to follow you
- Checks your own network for risky open services
- Quizzes, a bit trainer and a firewall game
- Only defends. No jamming, no password capture

**[See everything it can do](packet-pet/GUIDE.md)** · **[Read more and build it](packet-pet/README.md)**

</td>
</tr>
</table>

<p align="center"><sub>The screens are drawn by the real firmware code on a PC, with made-up data.</sub></p>

**They are made to visit each other.** Hold two pets close together and they can say hello, whichever kind they are. Two grown pets can also have an egg together, and the young one takes after both. A pet on v0.4 can only visit pets that are also on v0.4. Two Packet Pets have done it on real boards. Visits with a Pocket Pet have not been tried yet.

## What's inside

<p align="center"><img src="docs/packet_pet_exploded.jpg" alt="Packet Pet's parts, spread out" width="100%"></p>

| | Pocket Pet | Pocket Pet Lite | Packet Pet |
|---|---|---|---|
| **Board** | LilyGO T-Display-S3 | Seeed XIAO ESP32C3 and a Sharp display | LilyGO T-Display-S3 |
| **Screen** | 1.9" color | 1.3" black and white | 1.9" color |
| **Parts cost** | about $22 | about $40 | about $22 |
| **Firmware** | Runs on a real board. Still being tested | Compiles, not confirmed on a real board | Runs on a real board, including the WiFi setup. Still being tested |
| **Case** | Same as Packet Pet | Not printed yet | Printed, with the deeper back |

> [!NOTE]
> This is a beta. The pictures of the cases are 3D renders, except the photo below. Things will change, and an update may start your pet again from the beginning.

## Build your own

<p align="center"><img src="docs/both_pets_photo.jpg" alt="Packet Pet and Pocket Pet running in the red printed case" width="80%"></p>

<p align="center"><sub>The printed case, running each pet. Two photos of one build, put together.</sub></p>

1. **Pick a pet.** Its page has the parts list, wiring and assembly: [Pocket Pet](pocket-pet/README.md) or [Packet Pet](packet-pet/README.md).
2. **Print the case.** The case for Pocket Pet and Packet Pet is on [MakerWorld](https://makerworld.com/en/models/3969149-pocket-pet-and-packet-pet-t-display-s3) and in [this repo](packet-pet/case). The [egg for Pocket Pet Lite](pocket-pet/case-lite) is only here, and has not been test-printed yet.
3. **Install the firmware** from your browser with the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/), in Chrome or Edge on a computer. To build it yourself with VS Code and PlatformIO, follow the steps on each pet's page.

> [!WARNING]
> Check the battery's polarity with a meter before you plug it in. Battery plugs are not standard, and a swapped one destroys the board.

## What is in this repo

| Folder | Contents |
|---|---|
| [`pocket-pet`](pocket-pet) | Firmware for the color and Lite versions, wiring, pictures and the Lite's egg case |
| [`packet-pet`](packet-pet) | Firmware, wiring, pictures and the case both color pets use |
| [`shared`](shared) | Code both pets use, including the message they swap when they meet |
| [`demo`](demo) | The browser demo |
| [`docs`](docs) | Pictures for this page |
| [`licenses`](licenses) | Licenses of the libraries used, listed in [THIRD_PARTY.md](THIRD_PARTY.md) |

Found a bug, or built one? [Open an issue](https://github.com/MJD19994/Pocket-and-Packet-Pet/issues) and add a photo.

## Planned: custom circuit boards

There are designs for a custom board for each pet, to replace most of the hand wiring. **They are a future plan and untested:** no board has been made yet.
The design files will be added here once a board has been built and works. Until then, use the ready-made boards above.

## License and credits

[MIT](LICENSE) for the code, except the parts by other people listed in [THIRD_PARTY.md](THIRD_PARTY.md).

The case files in [`packet-pet/case`](packet-pet/case) and [`pocket-pet/case-lite`](pocket-pet/case-lite) are under [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/):
print and remix them with credit, share your changes under the same license, and don't sell them.

Inspired by [TamaFi](https://github.com/cifertech/TamaFi) by CiferTech. None of its code or art is used here.
