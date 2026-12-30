<p align="center"><img src="docs/guide/hero.jpg" alt="Packet Pet in a red case, with its family of pets standing around it" width="100%"></p>

<p align="center"><b>
<a href="#the-home-screen">Home screen</a> &nbsp;·&nbsp;
<a href="#feeding-it">Feeding</a> &nbsp;·&nbsp;
<a href="#growing-up">Growing up</a> &nbsp;·&nbsp;
<a href="#scout">Scout</a> &nbsp;·&nbsp;
<a href="#guard">Guard</a> &nbsp;·&nbsp;
<a href="#checkup">Checkup</a> &nbsp;·&nbsp;
<a href="#dojo">Dojo</a> &nbsp;·&nbsp;
<a href="#toolbox">Toolbox</a> &nbsp;·&nbsp;
<a href="#visit">Visit</a> &nbsp;·&nbsp;
<a href="#me">Me</a> &nbsp;·&nbsp;
<a href="#settings">Settings</a>
</b></p>

This guide explains everything Packet Pet can do in v0.4. To build one, go to the [Packet Pet page](README.md).

> [!NOTE]
> Packet Pet is in beta, and some alerts have not been confirmed on a real board yet. [See what has been](README.md#packet-pet).
> The small screens are drawn by the real firmware code on a PC, with made-up networks. The picture at the top is a 3D render.

## The first five minutes

1. A parcel arrives. It opens after about **3 minutes**, or sooner if you do something with it.
2. Choose **Scout**. It eats the networks around you, so this is its first meal.
3. Open **Me > Settings > Set up my WiFi**. Guard, Checkup and the Fix-it page need it. [How to do it](#settings)
4. Run a **Checkup** of your own network, then turn on **Guard**.

## The home screen

<p align="center"><img src="docs/guide/home_screen.png" alt="The home screen with the name, bits, how it feels, level, fuel, mood, battery, what it says and the menu" width="820"></p>

**A** moves down, **C** moves up and **B** chooses. Inside a menu, **C** goes back.

| Choice | What it does |
|---|---|
| **[Scout](#scout)** | Shows the WiFi networks around you |
| **[Guard](#guard)** | Watches over your own network |
| **[Checkup](#checkup)** | Looks for risky services on your own network and gives it a grade |
| **[Dojo](#dojo)** | Quizzes and games that teach you networking |
| **[Toolbox](#toolbox)** | Seven handy tools, such as Tag watch and the Fix-it page |
| **[Visit](#visit)** | Meet another pet |
| **[Me](#me)** | Its levels, quests, badges, hats, themes and settings |

**One word at the top** says how it is doing:

<p align="center"><img src="docs/guide/moods.png" alt="Ten status words: Relaxed, Happy, On Guard, Guard paused, Hungry, Sad, Sleepy, Asleep, Worried and Glitched" width="820"></p>

| Word | What it means |
|---|---|
| **Hungry** or **Sad** | Its fuel or mood is low. [Feed it](#feeding-it) |
| **Worried** | There was an alert in the last few minutes, or something on your network needs fixing |
| **On Guard** | Guard is on |
| **Guard paused** | Another job needs the radio. Guard carries on by itself afterwards |
| **Glitched** | It went without food for a day. Feed it until its fuel is at 40 |

**To save the battery,** the screen dims after 45 seconds and sleeps after 2.5 minutes. It stays awake while it scouts, stands guard or is on USB. The first press on a dimmed screen only wakes it.

## Feeding it

It eats what you do with it. A full tank lasts about 23 hours.

| What you do | Fuel | Mood |
|---|---|---|
| Find a new network with **Scout** | 3 | 1 |
| Each minute on **Guard** | 1 | 1 |
| **Guard** catches something | 5 | 10 |
| Run a **Checkup**, once every 6 hours | 25 | 20 |
| Get an answer right in the **Dojo** | 4 | 4 |
| Say hello to another pet, once an hour | 5 | 40 |
| Each minute of **Tag watch** | 1 | 1 |

- **New networks fill it up for a while.** After about 30 in a row it is full, and one more counts every 2 minutes.
- **Guard feeds it well for the first hour each day,** and after that only a little.
- **It never dies.** After a day with an empty tank it glitches, until you feed it.

## Growing up

<p align="center"><img src="docs/guide/growing_up.png" alt="From Parcel to Bit, Nibble and Byte, then Sentry, Scout or Scholar, then Warden, Ranger or Oracle" width="820"></p>

Everything you do gives it experience in one of three tracks. **What you do most decides what it becomes,** and it changes if your habits do.

| Track | How to train it | At 400 XP | At 1,500 XP |
|---|---|---|---|
| **Guard** | Guard and Checkup | Sentry | Warden |
| **Scout** | Scout and Tag watch | Scout | Ranger |
| **Dojo** | Quizzes and games | Scholar | Oracle |

<p align="center"><img src="docs/guide/adults.gif" alt="The six adults, each doing its own job" width="720"></p>

## Scout

<p align="center"><img src="docs/guide/scout.png" alt="Scouting, the list of networks, and walking towards one of them" width="820"></p>

Scout lists the 2.4 GHz networks around you. **It only listens** and sends nothing.

- **A** opens the list. It shows how each network is locked, and points out weak ones: open, WEP, WPS on, or no protection against kick-off messages (PMF).
- **B** on a network helps you walk to it. The beeps get faster as you get closer.

## Guard

<p align="center"><img src="docs/guide/guard.png" alt="The Guard screen, the home screen with the On Guard shield, and an alert" width="820"></p>

Guard joins your WiFi and watches over it. It needs [your WiFi](#settings) set up first.

- **It stays on when you leave the screen,** and a small shield on the home screen shows it. To stop it, open Guard and press **B**.
- **It looks around your network** every 5 minutes, or sooner when something new joins.
- **It opens decoy ports,** which nothing on your network should ever touch. Whatever does is worth a look.
- **It uses more battery.** It stops below 15%, unless the pet is charging. After a restart you turn it on again.

### The eleven alerts

<p align="center"><img src="docs/guide/alerts.png" alt="The eleven alerts" width="820"></p>

| Alert | What happened |
|---|---|
| **Kick-off storm** | Something is sending many messages that push devices off a network |
| **Likely fake network** | A network uses your name but has weaker security |
| **New access point** | A network uses your name and the pet does not know it. It may just be your new router |
| **Decoy port touched** | A device tried one of the decoy ports |
| **Fake network flood** | Dozens of new networks appeared within seconds |
| **One box, many names** | One access point answers to many network names |
| **Pwnagotchi nearby** | One of those WiFi gadgets is around |
| **Router address changed** | Your router's address now belongs to another device |
| **New device on your WiFi** | Something joined that it had not seen before |
| **Tracker moving with you** | A Bluetooth tag stays near you as you move. This comes from [Tag watch](#toolbox) |
| **Flipper Zero nearby** | One is close with its Bluetooth on. This comes from Tag watch too |

**A** closes an alert. Where the screen offers it, **B** tells the pet that this one is fine. Every alert is kept in the **Alert log**.

**Alerts on your phone** are optional. When you set up the WiFi, you can enter an address such as one from ntfy.sh. They leave your house, include network names, and can be read by anyone who knows that address.

An alert says that something is happening, not who is doing it. Guard only hears the channel that your WiFi uses. On a network at work, ask first, because decoy ports can set off its own monitoring.

## Checkup

<p align="center"><img src="docs/guide/checkup.png" alt="Checkup asks for permission, looks at the network and shows a grade with what to fix" width="820"></p>

Checkup finds the devices on your own network and tries **15 services** that are often left open by mistake. Hold **B** to confirm that the network is yours, or that you have permission.

| Grade | What it found |
|---|---|
| **A** | Nothing to fix, and at most 4 things to look at |
| **B** | Nothing to fix, but more than 4 things to look at |
| **C** | 1 thing to fix |
| **D** | 2 or 3 things to fix |
| **F** | 4 or more things to fix |

On the report, **A** goes to the next finding and **B** opens the [Fix-it page](#the-fix-it-page), which explains how to fix each one. The report also compares with last time.

<details>
<summary><b>The 15 services</b></summary>

| | Services |
|---|---|
| **Fix these** | FTP, Telnet, MQTT, Android ADB, VNC, Redis |
| **Look at these** | Web page, NetBIOS, SMB file sharing, camera (RTSP), MySQL, PostgreSQL, Remote Desktop, web admin page |
| **Fine** | SSH |

</details>

It only sees whether a service answers, and never tries to log in. It is not a full vulnerability scan. It refuses anything but the private home-size network it is joined to.

## Dojo

<p align="center"><img src="docs/guide/dojo.png" alt="A quiz question, the daily ten, the bit trainer and the Firewall game" width="820"></p>

| | How it works | Bits |
|---|---|---|
| **Practice** | Questions without end, of 12 kinds: ports, hex, subnets, ciphers, spotting phishing and more. Each answer is explained | |
| **Daily ten** | Ten questions, once a day | 2 for each right answer |
| **Bit trainer** | Build a number out of eight bits. **A** moves, **B** flips and **C** checks | 3 for every 5 numbers |
| **Firewall** | Packets come in. **A** blocks and **B** lets in. You have 3 lives, and less time with every packet | 1 for every 3 points |

## Toolbox

<p align="center"><img src="docs/guide/toolbox.png" alt="Tag watch, channel meter, my devices, alert log, passphrase and find a signal" width="820"></p>

| Tool | What it is for |
|---|---|
| **Tag watch** | Lists Bluetooth trackers nearby, such as AirTags, SmartTags and Tiles, and warns you when one seems to follow you |
| **Channel meter** | Shows how busy each WiFi channel is, and which is the best one for your router |
| **My devices** | Everything it has seen on your network, up to 48 devices |
| **Alert log** | The last 24 alerts |
| **Passphrase** | Four made-up words for a strong password. It does not keep them |
| **Find a signal** | Pick a network and walk to it, with beeps |
| **Fix-it page** | Everything it found, on your phone or computer |

**Tag watch is a helper, not protection.** Trackers change their address, so it can miss one. If you think that someone is tracking you, use your phone's own tracker alerts too.

### The Fix-it page

<p align="center"><img src="docs/guide/fix_it_page.png" alt="The Fix-it page on two phones: the list of things to fix, and the devices on the network" width="640"></p>

1. Open **Toolbox > Fix-it page**. The pet shows an address and a PIN.
2. Open that address on a phone or computer on the same WiFi, and enter the PIN.

- **Fix list:** what to fix, why, and the steps. Mark one as fine if it is meant to be open, or check a device again when you have fixed it.
- **Devices:** give them names, or forget the ones you no longer have.
- **Alerts** and **Nearby:** the alert log and the networks around you.
- **Fix this first:** the pet picks one thing a day, and celebrates when you have done it.
- **Download a report,** or **back up and restore** your pet with a file.

The page is only up while its screen is open on the pet, and the PIN is new each time.

## Visit

<p align="center"><img src="docs/guide/visits.png" alt="The Visit menu, two pets merging and an egg code" width="720"></p>

It works with other Packet Pets and with [Pocket Pets](../pocket-pet/GUIDE.md). Both pets need v0.4.

| | What happens |
|---|---|
| **Say hello** | Hold two pets close together and choose this on both. It cheers them up a lot. It counts once an hour |
| **Merge** | Two adults make a parcel together. Choose this on both. With a Pocket Pet, choose **Egg for two** on that one |
| **Egg code** | For friends who live far apart. Each adult has a code of six letters and digits. Type a friend's code to get a parcel with their pet. The code only holds what the pet looks like |

**To open the parcel,** go to **Me > Fork** and hold **B**. Your pet makes way for the young one, so open it when you are ready.

<p align="center"><img src="docs/guide/young_ones.png" alt="Young ones with coats and tails from their parents" width="720"></p>

The young one takes its coat from one of its parents, and some of their experience. With a Pocket Pet as a parent, it always gets a tail.

## Me

<p align="center"><img src="docs/guide/me.png" alt="Stats, daily quests and badges" width="820"></p>

| | What it is |
|---|---|
| **Stats** | Its level, tracks and records |
| **Quests** | Three small jobs a day for 8 to 12 bits each, and 15 more for doing all three |
| **Badges** | 18 to collect, with 5 bits for each |
| **Hats, Themes** | Where you spend your bits |
| **Fork** | Start again with a new parcel. This needs a pet at 1,500 XP, or a merge |
| **Settings** | [See below](#settings) |

**When you fork,** you keep your bits, hats, themes, badges, devices and alert log. A pet at 1,500 XP also leaves you 200 bits and a small triangle on the home screen.

### Hats and themes

<p align="center"><img src="docs/guide/hats.png" alt="Eight things to wear with their prices, from a bow for 30 bits to a crown for 300" width="720"></p>
<p align="center"><img src="docs/guide/themes.png" alt="Five color themes: Midnight, Terminal, Amber CRT, Vapor and Paper" width="820"></p>

<details>
<summary><b>All eight daily quests</b></summary>

| Quest | Bits |
|---|---|
| Meet 15 new networks | 8 |
| Guard for 30 minutes | 10 |
| 10 right answers | 8 |
| Run a checkup | 12 |
| Score 10 in Firewall | 8 |
| Flip 5 numbers in the bit trainer | 8 |
| Watch for tags for 10 minutes | 8 |
| Do the daily ten | 8 |

</details>

<details>
<summary><b>All 18 badges</b></summary>

| Badge | How to get it |
|---|---|
| First boot | Your first parcel opens |
| Specialist | Raise a Sentry, Scout or Scholar |
| Master class | Raise a Warden, Ranger or Oracle |
| Forked | Fork a pet that has 1,500 XP |
| 100 networks | Meet that many new networks |
| 1,000 networks | Meet that many new networks |
| Ten hours on guard | Guard for ten hours in all |
| Checkup grade A | Get an A |
| Fixed a finding | Fix something that a Checkup found |
| First alert | See your first alert |
| Ten in a row | Give ten right answers in a row |
| Perfect daily ten | Get all ten right |
| Bit perfect | Build ten numbers in one go in the bit trainer |
| Firewall: 20 | Score 20 |
| Firewall: 50 | Score 50 |
| Tag spotter | Find a Bluetooth tracker |
| Made a friend | Meet another pet |
| Seven day streak | Finish all three quests seven days in a row |

</details>

## Settings

<p align="center"><img src="docs/guide/settings.png" alt="The Settings screen, WiFi setup, a new version that is ready and an update being installed" width="720"></p>

| Setting | What it does |
|---|---|
| **Set up my WiFi** | The pet opens its own network. Join it from your phone, open `192.168.4.1`, tap your network and enter its password |
| **Forget my WiFi** | Deletes the password, the device list and your notes on the Fix-it page. Press **B** twice |
| **Sound** | On or off |
| **Brightness** | Six steps |
| **Update** | Gets a new version over your WiFi, as explained below |
| **Start over** | A new pet from the beginning. Press **B** twice |

It works with 2.4 GHz networks that use WPA2 or better. Your password is stored encrypted. The version of the firmware is at the top right.

### Updating

Your pet, its things and your WiFi stay as they are, whichever way you choose:

- **Over WiFi:** open **Update** and press **B** to look. If there is a new version, press **B** again to install it.
- **By USB:** use the update button of the [web flasher](https://mjd19994.github.io/Pocket-and-Packet-Pet/) on a computer.

While it is on **Guard**, it also looks for a new version once a day and tells you. It never installs one by itself. Press **A** on the Update screen to turn the daily look off.

An update over WiFi needs 30% battery or a USB cable. If the new version does not start, the pet is made to go back to the old one. Updating over WiFi, and going back from a version that did not start, have both worked on a real T-Display-S3 with Pocket Pet. Packet Pet has not been tried yet.

---

<p align="center"><a href="README.md">Build a Packet Pet</a> &nbsp;·&nbsp; <a href="../pocket-pet/GUIDE.md">Pocket Pet's guide</a> &nbsp;·&nbsp; <a href="../README.md">Back to the start</a></p>
