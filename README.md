# Pico2W flasher – a caretaker for your Meshtastic node

🇵🇱 [Wersja polska](README.pl.md)

**Version 1.10.a** · Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · License: MIT

![Set: PoE power, Pico 2 W on the W5500 board and a Heltec V4 node](docs/Zdjecia/zestaw_poe_pico_heltec_v4.jpg)

## No more ladders

A Meshtastic node works best up high – on a mast, a roof, a chimney. But when an update goes wrong, someone has to climb up. Meshtastic cannot do a full reinstall remotely.

**Pico2W flasher gives you remote hands next to your node.** A small, cheap Raspberry Pi Pico 2 W, connected to the node with a single USB cable. It sits right next to it and:

- 🔧 **repairs the node over the network** – one *Install* click and the node is back on a known-good version;
- 🛡️ **looks after the node by itself** – if the node goes silent, gets stuck in a restart loop or hangs during an update, the Pico brings it back;
- 🔒 **protects the settings** – if someone changes them behind your back, the Pico restores them from a backup;
- 📋 **collects logs** – even the ones the Meshtastic app doesn't show – and sends them by e-mail or to your own server;
- 📡 **listens for LoRa commands** – even if the network is down, another node in range can give the Pico an order.

Works with **stock Meshtastic firmware** – nothing to modify in the node. The web page, commands and script come in **English or Polish** – your choice.

## To start, all you need is a Pico, a cable and your node

No soldering, no extra boards. You only need:

- a **Raspberry Pi Pico 2 W**,
- a **short USB cable** to the node,
- a **5 V power supply** and a USB-C splitter with a **PD** socket – one supply then powers both the Pico and the node.

The Pico joins your home Wi-Fi or creates its own. That's enough to flash the node remotely, collect logs and look after it every day.

| USB-C splitter with PD – USB-C variant | USB-A variant | What it looks like in the shop |
| --- | --- | --- |
| ![USB-C splitter with PD, USB-C variant](docs/Zdjecia/przejsciowka_pd_usbc.jpg) | ![USB-C splitter with PD, USB-A variant](docs/Zdjecia/przejsciowka_pd_usba.jpg) | ![Splitter packaging](docs/Zdjecia/przejsciowka_pd_opakowanie.jpg) |

Both variants are tested in practice.

> 💡 Keep the cable between the Pico and the node **as short as possible** and use a supply with a **full 5 V**. Then the node won't restart when it transmits.

**Tested nodes:** XIAO ESP32-S3 and Heltec V4.3. Other ESP32-S3 boards with built-in USB should work too. Boards with a separate USB chip (CP2102, CH340) and chips other than ESP32-S3 won't work. List: [BOARDS.md](BOARDS.md).

## First start

### Put the program on the Pico

1. Download `pico2w_flasher_1.10.a_EN.uf2` from [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases).
2. Hold the **BOOTSEL** button on the Pico and plug it into your computer. An RP2350 drive appears.
3. Copy the file to that drive. The Pico starts by itself.

### From a phone – no computer

1. Join the Wi-Fi **FlasherMeshtasticPico2W** (password `12345678`).
2. Open `http://192.168.4.1` in the browser and log in with `MojeBezpieczneHaslo123`. The Pico asks for your own passwords right away.
3. Connect the node to the Pico with a USB cable.
4. Download your node's firmware from the Meshtastic site, tap **Upload file** and pick the downloaded file. The Pico builds a package from it by itself.
5. Once the node works, mark the package as **trusted**. From now on the Pico always has something to repair it with.

> Your phone shows "no internet" on the Pico network? That's normal – just type the address by hand.

### From a computer – the script

Get the script straight from the Pico page (*Download script send_firmware.py* button). All you need is Python 3 – the script installs everything else by itself on the first run. It asks for the page password once and never stores it.

```
py send_firmware.py --installed-versions
```
The Pico introduces itself: its version, what's on the node and what was flashed recently.

```
py send_firmware.py -f firmware-heltec-v4-2.8.4.xxx.bin
```
Node update – the settings stay. The script sends the file, the Pico checks it and flashes it.

```
py send_firmware.py --logs
```
Node and Pico logs land in a folder on your computer.

On Linux and Mac type `python3` instead of `py`. Once the Pico is on your home network, add `--ip pico-flasher.local`. All options and examples – in the [PDF manual](docs/pico2w_flasher_manual_1.10_en.pdf).

## What it looks like

![Pico web page: status tiles, Node and Repairs rows, action buttons](docs/Zdjecia/strona_en_glowna.png)

The tiles work like traffic lights: **green** – all good, **yellow** – worth a look, **red** – something needs attention. On a phone the page rearranges itself, so you can fix the node standing under the mast:

| Node status | Buttons | Events |
| --- | --- | --- |
| ![Phone: tiles](docs/Zdjecia/telefon_en_kafelki.jpg) | ![Phone: buttons](docs/Zdjecia/telefon_en_przyciski.jpg) | ![Phone: events](docs/Zdjecia/telefon_en_zdarzenia.jpg) |

The Pico also reports in the Meshtastic app, on your private channel:

![Meshtastic app: three Pico boards reporting an update](docs/Zdjecia/aplikacja_meshtastic_raporty.png)

## When something goes wrong

| Problem | What the Pico does |
| --- | --- |
| The node is broken after an update | You flash the *trusted* package with one click – even from a phone. |
| The node keeps restarting | The Pico spots the loop and tries, step by step: app, settings from backup, full install. |
| Someone changed the node settings | Every hour the Pico compares them with the backup and reverts the change. |
| The node went silent | USB restart, node reset, and finally a short power cut. |
| No internet | The Pico keeps working; e-mails and logs go out when the internet is back. |
| The Pico lost its network | After 30 s it starts its own Wi-Fi – you fix the settings from your phone. |
| Power loss while flashing | The Pico remembers where it stopped and finishes by itself. |

## When you want more – Ethernet and our own board

When the set goes up the mast for good, a network cable beats Wi-Fi.

| | What you add | Network |
| --- | --- | --- |
| **Ethernet “light”** | a ready WIZnet Ethernet HAT (W5100S) and a little soldering | Ethernet |
| **W5500 board** | the project's board – simple (v2.0) or with the TPS2553 node power switch (v3.1) | Ethernet, PoE too |

Board v2.0 (simple):

| Pico on the board | Underside – W5500 module | Front – USB-C 5 V and RJ45 |
| --- | --- | --- |
| ![Board v2.0 with Pico 2 W](docs/Zdjecia/plytka_v2.0_gora.jpg) | ![Board v2.0 underside with the W5500 module](docs/Zdjecia/plytka_v2.0_spod_w5500.jpg) | ![Board v2.0 front](docs/Zdjecia/plytka_v2.0_przod.jpg) |

Board v3.1 with TPS2553 – the Pico can cut the node's power and start it fresh:

| Pico on the board | Underside – W5500 module | Sockets and W5500 module |
| --- | --- | --- |
| ![Board v3.1 with TPS2553](docs/Zdjecia/plytka_v3.1_tps2553_gora.jpg) | ![Board v3.1 underside with the W5500 module](docs/Zdjecia/plytka_v3.1_tps2553_spod_w5500.jpg) | ![Board v3.1: sockets and W5500 module](docs/Zdjecia/plytka_v3.1_gniazda_i_modul_w5500.jpg) |

Both boards have **3D-printable stands** – the set stands firm and doesn't slide around the box:

| Stand v2.0 | Stand v3.1 TPS |
| --- | --- |
| ![Stand v2.0 – 3D view](docs/Zdjecia/podstawka_v2.0_3d.png) | ![Stand v3.1 TPS – 3D view](docs/Zdjecia/podstawka_v3.1_tps_3d.png) |
| ![Board v2.0 on its stand](docs/Zdjecia/zestaw_v2.0_podstawka_gora.jpg) | ![Board v3.1 TPS on its stand](docs/Zdjecia/zestaw_v3.1_tps_podstawka_1.jpg) |
| ![Board v2.0 on its stand, side](docs/Zdjecia/zestaw_v2.0_podstawka_bok.jpg) | ![Board v3.1 TPS on its stand, other side](docs/Zdjecia/zestaw_v3.1_tps_podstawka_2.jpg) |

Board designs (KiCad) and the stand STL files are in `docs/`. Schematics and everything about power – in the [PDF manual](docs/pico2w_flasher_manual_1.10_en.pdf).

## What's in the release

| File | What for |
| --- | --- |
| `pico2w_flasher_1.10.a_EN.uf2` / `_PL.uf2` | first install over a cable |
| `pico2w_flasher_1.10.a_EN.bin` / `_PL.bin` | Pico update over the network |
| `send_firmware.py` / `wyslij_firmware.py` | PC script (EN / PL) |
| `pico2w_flasher_1.10.a_EN_elf.zip` / `_PL_elf.zip` | for bug reports |
| `proxy-mqtt-tcp-udp_1.1.zip` | optional: server for Pico logs (Docker) |

Already running an older version? From 1.07 or newer you update with the plain `.bin` file. From 1.00–1.06, flash the intermediate 1.07.c first – details in [CHANGELOG.md](CHANGELOG.md).

## Security in three sentences

The page password never travels over the network, and every request is signed. **Don't forward ports 80 or 4403 on your router** – connect from outside through a VPN. **Never publish** your node configuration (YAML, `.cfg`), `.mtpk` packages or logs – they contain your keys. More: [SECURITY.md](SECURITY.md).

## Documentation

| | |
| --- | --- |
| 📘 [PDF manual](docs/pico2w_flasher_manual_1.10_en.pdf) | everything step by step: hardware, power, web page, script, LoRa commands, examples |
| 🛡️ [Auto-repair](docs/AUTO_REPAIR.pdf) | how the Pico watches and repairs the node |
| 📡 [Logs to your own server](docs/LOGS_MQTT_UDP.pdf) | MQTT and UDP, MikroTik and Docker examples |
| 🔌 [BOARDS.md](BOARDS.md) | which boards fit |
| 📝 [CHANGELOG.md](CHANGELOG.md) | change history and known issues |
| 🛠️ [BUILDING.md](BUILDING.md) | for the curious: building the program yourself |

---

License: MIT. Schematics and photos in `docs/` are the project's own (MIT). Third-party code: [NOTICE.md](NOTICE.md).
