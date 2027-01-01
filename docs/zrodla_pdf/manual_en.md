
<div class="okladka">

# Pico2W flasher – manual

**Version 1.10.a** · 1 January 2027 · Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · MIT License

A remote caretaker for a Meshtastic node on a Raspberry Pi Pico 2 W: flashing firmware and configuration over USB, log collection, auto-repair and node settings backup – operated over the network or LoRa.

![Pico page 1.10 – status tiles, Node and Repairs rows](../Zdjecia/strona_en_glowna.png)

</div>

## Contents

1. What it is for and how it works
2. What's new in 1.10
3. Hardware and wiring
4. Installing the Pico program
5. First start
6. The web page
7. Flashing node firmware
8. The PC script
9. Updates from your own server
10. LoRa commands and reports
11. Network and access
12. Logs, time and Pico memory
13. Password, salt, sand and Pico ID
14. Everyday use
15. Options: POWMAN, thermostat, Modbus
16. Auto-repair and settings protection
17. Node logs to your NAS (MQTT and UDP)
18. ESP32-S3 boards
19. Security
20. Known issues and what to do

Appendices: A. LoRa commands – full list · B. The script – all options · C. Usage examples

## 1. What it is for and how it works

A Meshtastic node works best up high – on a mast, a roof or a chimney. Trouble starts when it stops working after an update or needs a reinstall from scratch: Meshtastic cannot do a full (factory) install remotely, so out comes the ladder.

**Pico2W flasher** is a small caretaker that sits next to the node, connected to it with one short USB cable. The Raspberry Pi Pico 2 W keeps the node's firmware and configuration, flashes them over USB just like a cable from a computer (only remotely), collects logs and watches whether the node is alive.

**Most important:** you repair a broken node **over the network** (Ethernet, Wi-Fi or the Pico's own Wi-Fi network) with a single *Install* click on a package marked as *safe* – or you upload a file straight from your phone. LoRa commands are an emergency extra: a broken node relays no messages, but **another** node in range can still command the Pico. Works with standard Meshtastic firmware.

```
  Internet / home network / VPN
             │ Ethernet (W5500, W5100S) or Wi-Fi
             ▼
    ┌──────────────────┐   web page, script, mails, logs to NAS
    │   Pico 2 W       │
    │ packages, logs,  │
    │ node guards      │
    └────────┬─────────┘
             │ USB (data + node power) – as short a cable as possible
             ▼
    ┌──────────────────┐     LoRa      ┌──────────────────┐
    │ ESP32-S3 node    │◄─────────────►│ other nodes      │
    │ (Meshtastic)     │ emerg. cmds   │ (private channel)│
    └──────────────────┘               └──────────────────┘
```

| Situation | What the Pico does |
|---|---|
| Node broken after an update | you install the *safe* package from the page – the node returns to a proven version |
| Stuck OTA from a phone | the version guard restores the program from the package after 30 min |
| Node went silent | guard: API question, USB restart, node reset, finally cutting its power (GP22) |
| Someone changed the node settings | compared with the backup every hour; a change without your consent is reverted |
| No internet | the Pico works locally; mails, logs and downloads resume when the network is back |
| Pico lost its network | after 30 s its own AP – fix the settings from a phone |
| Power loss while flashing | stage journal – the Pico finishes flashing by itself |

**Versions:** the Pico program and the PC script always have the same number (now 1.10). A letter after the number (1.10.a) is a build with fixes – compatibility is checked by the number alone. Use the program and the script as a pair; you can always download the matching script from the Pico page.

## 2. What's new in 1.10

- **Two languages.** The Pico program, page, LoRa commands and script are in Polish or English – as two binaries (`_PL`, `_EN`) from one code base. Scripts: `send_firmware.py` (EN) and `wyslij_firmware.py` (PL). Switching the language is a normal update with the other binary – settings stay.
- **Upload a file from your phone** – a button on the page takes a Pico program, a `.mtpk` package or a plain Meshtastic file (`firmware-*.bin`, `*.factory.bin`).
- **Full install without erasing** when the node's partition table matches – settings, keys and node number stay.
- **Node settings always in the right order** – region and preset (`lora`) last. After a full erase the old node number comes back.
- **Configuration lock** with TOTP codes over LoRa.
- **Logs to your NAS** over MQTT or own UDP, with an HMAC signature.
- **Network socket arbiter**, MQTT relay for nodes in the Pico AP, multicast.
- **More stable USB reception** thanks to new core patches.

Full list of changes: `CHANGELOG.md`.

**Updating:** from 1.07 or newer – a normal update (the script of the version the Pico runs now, or *Upload file*). From 1.00–1.06 – **first 1.07.c is mandatory** (it changes the Pico memory layout), then 1.10.a.

## 3. Hardware and wiring

### Hardware levels – from the simplest

| Level | What you need | Network | Notes |
|---|---|---|---|
| 1. Start | Pico 2 W, short USB cable, 5 V supply | Wi-Fi (STA or own AP) | no soldering – a USB-C OTG adapter with a PD power socket powers the Pico and the node from one supply |
| 2. Ethernet "light" | Pico 2 W + WIZnet Ethernet HAT (W5100S) | Ethernet | headers need soldering; do not solder pin 40 (VBUS) – the HAT is powered from the Pico's 3V3 |
| 3. W5500 board | adapter board with a USB-C 5 V socket, W5500 module, Pico 2 W | Ethernet, e.g. from a PoE splitter | v2.0: 1N5822 diode or a bridge; v3.1: TPS2553 switch – the guard can cut the node's power |

![Set: PoE splitter, Pico 2 W on board v3.1 and a Heltec V4 node](../Zdjecia/zestaw_poe_pico_heltec_v4.jpg)

3D-printable stands for both boards (STL files in `docs/podstawki_pico2w.zip`):

<div class="dwa">

![Stand v2.0](../Zdjecia/podstawka_v2.0_3d.png)
![Stand v3.1 TPS](../Zdjecia/podstawka_v3.1_tps_3d.png)

</div>

Assembled sets on the stands:

<div class="dwa">

![v2.0 on the stand](../Zdjecia/zestaw_v2.0_podstawka_gora.jpg)
![v3.1 TPS on the stand](../Zdjecia/zestaw_v3.1_tps_podstawka_1.jpg)

</div>

<div class="dwa">

![v2.0 front](../Zdjecia/plytka_v2.0_przod.jpg)
![v2.0 – USB-C 5 V socket and diode](../Zdjecia/plytka_v2.0_usb_c.jpg)

</div>

Board designs (KiCad) are in the repository's `docs/` folder. External flash and Modbus are wired according to the schematic.

### USB-C adapter with PD power (level 1 – no soldering)

The simplest set: the Pico and the node powered from one supply through a USB-C splitter with a **PD 100 W** socket. The adapter connects the Pico and the node with the data lines, and power from the PD socket reaches both – nothing to solder on the Pico's pins 39/40. This is not a plain OTG adapter: without the PD socket the node would have to draw its power through the Pico.

**Both variants were tested** (same body, marked "USB 3.2 10Gbps" and "PD 100W"; shop code X0023INEKD, maker Shenzhen Jinghao Zhongbiao Zhubao Co., Ltd; the bag says "OTG USB Adapter"):

<div class="trzy">

![Variant with USB-C + PD sockets](../Zdjecia/przejsciowka_pd_usbc.jpg)
![Variant with USB-A + PD sockets](../Zdjecia/przejsciowka_pd_usba.jpg)
![Packaging](../Zdjecia/przejsciowka_pd_opakowanie.jpg)

</div>

The USB-C PD charger must deliver **5 V** and enough current (usually 3 A at 5 V). Keep the cables between the adapter, the Pico and the node as short as possible.

### Power and the cable to the node

- **Power 5 V – not lower** (about 5.2 V with a Schottky diode, which takes about 0.4 V), at least 2.4 A, to VSYS (pin 39) and GND (pin 38); VSYS from VBUS (pin 40) through a diode, a jumper or a TPS2552D / TPS2553 switch. When the node is powered over the USB cable from the Pico, it gets the supply voltage minus the diode and the cable drop – below about 4.6 V the node may restart, and the Pico reports it in the events.
- **Separate power:** the Pico and the node can also be powered separately (each from its own 5 V). Then **do not feed anything into pin 40 (VBUS)**: no diode or jumper between pins 39 and 40, and ideally only D+, D− and GND in the USB cable (VBUS wire disconnected), so the node's supply does not flow back into the Pico. Ground stays common through the cable.
- **USB cable between the Pico and the node – as short as possible** (ideally a few to a dozen or so centimetres, no extension cables or hubs). The voltage drop grows with the cable length: the longer and thinner, the bigger – roughly 0.1–0.2 V per 20 cm at the node's peak current (about 1 A while transmitting), depending on the wire gauge and the quality of the connectors. Too big a drop means node restarts while transmitting and lost data on USB – lines go missing from the log.
- A 470 µF capacitor (at least 10 V) between +5 V and GND at the Pico – recommended when the supply is far away or weak, or when BROWNOUT appears in the events.

![Pico 2 W wiring diagram](../schemat_pico2w.png)

### Pins used

| GPIO (pin) | Function |
|---|---|
| GP22 (29) | output: node reset – a transistor/MOSFET module or the EN input of a TPS2552D/TPS2553; in the settings a 3.3 V pulse, a 0 V pulse or **off** |
| GP14 (19) | input: wake-up from POWMAN sleep (high level from a free node GPIO through 1 kΩ, 4.7 kΩ to GND) |
| GP15 (20) | thermostat output (through a MOSFET or relay module) |
| GP0, GP1, GP2 | 3.3 V UART to a TTL↔RS485 converter (Modbus): TX, RX, DE/RE |
| GP4–GP7 | optional external SPI flash (e.g. W25Q64): DO, CS, CLK, DI |
| GP8–GP13 | W5500-mini Ethernet module (SPI1) |
| GP16–GP21 | W5100S HAT (SPI0) – instead of the W5500-mini |

Pins of disabled options stay free. GP23–GP25 and GP29 are used by the Wi-Fi module.

### Components and their wiring

| Component | Wiring | Needed? What for |
|---|---|---|
| Power supply / converter / PoE splitter, 5 V (5.2 V with a diode), at least 2.4 A | +5 V → VSYS (pin 39), GND → GND (pin 38) | required |
| USB cable Pico ↔ node | Pico micro-USB ↔ node socket | required; data and node power – the shorter and thicker, the smaller the drop |
| 3 A Schottky diode (1N5822, SS34) or a jumper | anode → VSYS (39), cathode (stripe) → VBUS (40); jumper: wire 39–40 | one of the two is required when the node is powered from the Pico; the diode protects the computer's USB port (drop about 0.4 V). With a jumper, disconnect the 5 V supply before plugging the Pico into a PC |
| 470 µF capacitor, at least 10 V | + → VSYS, − → GND, at the Pico | optional; when the supply is far or weak, or BROWNOUT appears in the events |
| 1 kΩ resistor | in series between a node GPIO and GP14 (pin 19) | only for pin wake-up (POWMAN); protects both pins |
| 4.7 kΩ resistor | GP14 (pin 19) – GND (pin 18) | required for pin wake-up; at most 8.2 kΩ (RP2350-E9 erratum) |
| RUN push button (normally open) | RUN (pin 30) – GND (pin 28) | optional; manual Pico restart, also from deep sleep |
| Transistor/MOSFET module or TPS2552D/TPS2553 | control input from GP22 (pin 29) | optional; hard node reset by briefly cutting its power (guard) |

### Node power switch – TPS2552D

The TI TPS2552D (SOT-23-6) replaces the diode or jumper between VSYS and VBUS and lets the guard cut the node's power with a pulse from GP22. EN is active low: when GP22 is low or not driven (normal work, Pico start, POWMAN sleep), the node has power; a high pulse cuts it. In the settings *Node reset pin*: **3.3 V pulse (high)**.

- It replaces the diode: it blocks reverse current (protects the computer's USB port), and the voltage drop is much lower (85 mΩ instead of about 0.4 V). Current limiting softens the surge when the node is switched back on.
- Wiring: IN → VSYS (pin 39) + 100 nF to GND right at the chip; OUT → VBUS (pin 40); GND → GND; EN → GP22 (pin 29) through 1 kΩ and 100 kΩ to GND; ILIM → resistor to GND (for about 1.5 A from the datasheet table, range 15–232 kΩ); FAULT not connected.
- Choose a version **without "-1"** – the -1 versions latch off after an overload. Do not confuse it with the TPS2553 (inverted EN logic). A SOT-23-6 → DIP adapter board helps. Remove the diode or the 39–40 jumper.

![TPS2552D as the node power switch – controlled from GP22](../schemat_tps2552d_gp22.png)

### Node power switch – TPS2553 (easier to get)

The same kind of chip (about 85 mΩ MOSFET, current limit, soft start, reverse current blocking), but with inverted logic: the node is powered when EN is high. In the settings: **0 V pulse (low)**, script `--set RESET_LEVEL=LOW`.

- EN → GP22 (pin 29) through 1 kΩ and 10 kΩ to 3V3 OUT (pin 36) – the node always has power unless the Pico cuts it: at start, during POWMAN sleep and updates.
- ILIM → 18 kΩ to GND (about 1.4 A; not less than 15 kΩ) – headroom for XIAO + E22P (peaks of about 1 A transmitting at 1 W). 10 µF from OUT to GND.
- Node power: OUT straight to the XIAO 5V pin (which also feeds the E22P) or to VBUS (pin 40). When powering through the XIAO 5V pin the USB cable carries only data and ground: VBUS at the Pico's USB socket stays unconnected, you connect D+ (TP3), D− (TP2) and GND (better also a separate thicker GND wire).
- This variant has no VBUS–VSYS jumper – it would bypass the switch. Do not connect a supply directly to the XIAO 5V pin or the E22P.
- A version **without "-1"** (TPS2553DBVR is fine). Check after assembly: EN to 3.3 V = voltage on OUT, EN to GND = none.

![TPS2553 as the node power switch – controlled from GP22](../schemat_tps2553_gp22_10k.png)

### External SPI flash (W25Q64)

An optional chip for several packages and megabytes of logs: DO → GP4, CS → GP5, CLK → GP6, DI → GP7; WP and HOLD to 3V3, VCC → 3V3 OUT (pin 36), GND → pin 8. Without the chip the pins stay free. Test: script `--test-ext-flash`.

![External SPI flash – wiring](../schemat_flash_spi.png)

## 4. Installing the Pico program

### Ready files (simplest)

From the *Releases* tab download `pico2w_flasher_1.10.a_EN.uf2` (or `_PL.uf2`). Hold BOOTSEL, connect the Pico to your computer and copy the `.uf2` file to the RP2350 drive. The Pico starts by itself.

| File | Purpose |
|---|---|
| `pico2w_flasher_1.10.a_EN.uf2` / `_PL.uf2` | first install over a cable (BOOTSEL) |
| `pico2w_flasher_1.10.a_EN.bin` / `_PL.bin` | update over the network (`--pico-fw`) or *Upload file* |
| `pico2w_flasher_1.10.a_EN_elf.zip` / `_PL_elf.zip` | ELF file for bug reports (`narzedzia/adres.py`) |
| `send_firmware.py` / `wyslij_firmware.py` | PC script – English and Polish |
| `proxy-mqtt-tcp-udp_1.1.zip` | optional: MQTT broker + UDP receiver for logs (Docker) |

### Compiling yourself

1. Arduino IDE with the **Raspberry Pi Pico/RP2040/RP2350 (earlephilhower) 6.3.2** board package – the only supported version. When the IDE offers a board update, click *Not now*.
2. Copy the **core patches** from `patches/` (described in `patches/README.md`) to `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\libraries\` (Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/libraries/`). They fix the USB host (TinyUSB: `hcd_rp2040.c`, `rp2040_usb.c`, `cdc_host.c`, `tusb_config_rp2040.h`, `Adafruit_USBH_CDC.cpp`), `WiFiServer.cpp`, `w5500.cpp` and `LwipEthernet.cpp`.
3. Copy **`platform.local.txt`** and **`boards.local.txt`** from `narzedzia/` to the core folder (next to `platform.txt`). Without the LittleFS lock from `platform.local.txt` the build deliberately fails with `undefined reference to __real_lfs_...`. Then *Tools → Reload Board Data*.
4. Board settings: **Raspberry Pi Pico 2 W**; USB Stack **Adafruit TinyUSB Host (native)**; Flash Size **4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)**; CPU 150 MHz; IP Stack "IPv4 Only"; Optimize "Small (-Os)"; Debug off.
5. Open `pico2w_flasher_meshtastic.ino`, compile and upload. On every build the web page (`strona/`) and the script are packed into `strona_gz.h` and `skrypt_py.h` by the `narzedzia/zrob_zasoby.py` hook – both files are in the repository and must sit next to the `.ino`, the build fails without them. Python with `zopfli` (the hook installs it itself) and Node.js (checks the page syntax) are recommended.

**Language:** the line `#define JEZYK_EN 0` (Polish) or `1` (English) in the `.ino`. `python narzedzia/kompiluj_pl_en.py` builds both at once. Change the **script** only in `narzedzia/skrypt_zrodlo.py` – `send_firmware.py` and `wyslij_firmware.py` are generated from it; editing a generated file by hand stops the build.

**Size:** the program must fit in **1,040,384 B**. The `rozmiar_bin.py` hook prints "Program .bin: … free … B" and stops the build when exceeded. Pico settings live on a separate 128 KB partition at the end of flash, so a program update cannot overwrite them.

Do not use *Erase Flash: All* – it erases settings, events, logs and packages. Updating the board package removes the patches and the `*.local.txt` files – copy them again.

**Wiping the Pico completely:** `pico-universal-flash-nuke.uf2` copied in BOOTSEL mode erases the whole flash (program, passwords, logs, packages). Use it before giving the Pico away or when you forgot the password and holding BOOTSEL for 30 s does not work. The Pico ID stays (it comes from the chip's serial number).

## 5. First start

1. Connect to the **FlasherMeshtasticPico2W** network, password **12345678**.
2. Your phone or computer should open the page by itself; if not – go to **http://192.168.4.1**.
3. Log in with the password **MojeBezpieczneHaslo123**.
4. The Pico immediately asks for new passwords: for the page and the AP network, each **at least 12 characters** and different from the defaults. Until then flashing, downloads and settings changes are blocked.
5. In *Settings* choose the network mode: **wifi** (client of your network, 2.4 GHz only), **eth** (Ethernet main, Wi-Fi fallback), **both** (AP for nodes + internet over Ethernet) or **none** (LoRa only). Then the page is at the address from your router or `http://NAME.local`.
6. On the node set up a **command channel**: a private channel with a random 256-bit key (chapter 10), and enter its number on the Pico.

Holding BOOTSEL for 30 s restores the Pico default settings. A page session expires after 30 min of inactivity.

## 6. The web page

The tiles on the right tell you in short what is going on: **green** – fine, **yellow** – worth a look, **red** – something needs attention.

| Tile / row | What it shows |
|---|---|
| Node | USB connection, board, firmware, package, last boot |
| Network | interface, address, RSSI, TCP/UDP sockets, devices in the Pico AP |
| Pico | voltage, temperature, core load |
| Memory | RAM, flash, external flash |
| Protection | protection level, auto-repair state, last repair |
| Threats | 24 h points in six groups (chapter 16) |
| Repairs | protection level, boot pattern, countdown to the guard's next step |

Below the tiles: action buttons, the list of packages on the Pico, the live node log and the Pico events. Every action asks "are you sure". Before saving settings the page lists the changed fields.

![Status details](../Zdjecia/strona_en_szczegoly.png)

Main buttons:

- **Upload file** – upload from a phone (chapter 7).
- **USB host restart** – reconnect to the node, like unplugging the cable.
- **Reset ESP32-S3 (RTS)** – normal node restart; **Node reset GP22** – hardware reset when the node's USB is hung.
- **Bootloader test** – a dry run before remote flashing; writes nothing.
- **Node port 4403** – TCP bridge to the node API for a set time (Meshtastic app over the network).
- **Download node log / node boots / Pico events / script**, **Send logs by mail**.

The page also works on a phone – the tiles move to the top and the buttons go full width:

<div class="trzy">

![Phone: tiles](../Zdjecia/telefon_en_kafelki.jpg)
![Phone: buttons](../Zdjecia/telefon_en_przyciski.jpg)
![Phone: packages](../Zdjecia/telefon_en_pakiety.jpg)

</div>

### Settings

Options are in collapsible groups: Access and passwords, Network, LoRa (command channel and commands), Node, Auto-repair, Node logs and mail, Traffic to MQTT, Power and POWMAN, Thermostat, Modbus. The Pico restarts only after changing Wi-Fi, the network mode or the Ethernet module. An empty password field means "unchanged" – passwords are never displayed.

![Settings (part)](../Zdjecia/strona_en_ustawienia.png)

## 7. Flashing node firmware

Firmware always goes to the Pico's memory first and is checked (CRC, MD5, board check, version). Only then does the Pico flash it to the node over USB. Packages stay on the Pico – you can flash them again without resending.

### From a phone – the *Upload file* button

The Pico recognises the file type by its content:

| File | What happens |
|---|---|
| `pico2w_flasher_*.bin` | Pico program update (like `--pico-fw`) |
| `*.mtpk` | ready package from the script |
| `firmware-*.bin` | update of the node program only – settings stay |
| `*.factory.bin` | full install; then the node settings backup is restored (unless you tick "do not restore") |

For Meshtastic files the browser builds the package. A board in the file name different from the node's – refused before sending. Option "install to the node right after upload" (off by default – the package waits on the Pico for the *Install* button).

### Packages on the Pico

The Pico keeps up to two packages (the second on external flash, if present). Per package: **full install**, **update** (program only), **configuration**, **OTA**, **mark / unmark safe**, **delete**. Mark a package proven on the node as **safe** – auto-repair and the `INSTALL_SAFE` command use it.

**Full install without erasing:** when the node's partition table is the same as in the package, the Pico does not erase the flash – settings, keys and node number stay. Otherwise a full erase and a settings restore.

**Anti-rollback:** you can flash an older version only after enabling *Downgrade* (24 h, one-shot) on the page, with the script or LoRa `DOWNGRADE:YES`.

**Sequence:** package upload (about 1 min per 2 MB over Wi-Fi), check, node into the bootloader via the DTR/RTS lines, writing, MD5 check, restart, configuration. Every stage goes to a journal – after a power loss the Pico finishes flashing by itself.

## 8. The PC script

`send_firmware.py` (EN) / `wyslij_firmware.py` (PL) builds a package (firmware + configuration), sends it to the Pico and orders flashing. Download it from the Pico page (always the matching version) or from the release.

**Preparation:** Python 3 (Windows: python.org, tick "Add python.exe to PATH"; run `py send_firmware.py …`). On the first run the script creates the `.pico_meshtastic_env` environment next to itself, with the `meshtastic` package. Libraries are updated at most once a day.

**Compatibility:** before sending, the script checks the Pico version; a different number = nothing is sent (`--pico-fw` still works). The script recognises a Pico running the same program in the other language.

| Mode | Command |
|---|---|
| full install + configuration | `-f firmware-…factory.bin -c node.yaml` |
| normal update | `-f firmware-….bin` |
| configuration only | `--config-only -c node.yaml` |
| OTA only | `--ota-only -f …mt.json --ota mt-esp32s3-ota.bin` |
| Pico update | `--pico-fw pico2w_flasher_1.10.a_EN.bin` |
| Pico restart | `--restart-pico` |

Full install example on a home network:

```
py send_firmware.py -f firmware-heltec-v4-2.8.4.xxxxxxx.factory.bin -c chimney.yaml --ip pico-flasher.local
```

Main options:

| Option | Effect |
|---|---|
| `--ip ADDRESS` | Pico address (default 192.168.4.1); the script asks for the password once and never stores it |
| `--show-config` | shows what would be sent, without sending |
| `--save package.mtpk` / `--send-package package.mtpk` | build at home, send later on site without internet |
| `--send-only` | send a package without flashing |
| `--packages`, `--from-package 1\|2\|last\|safe` | package list, flash without sending |
| `--mark-safe`, `--unmark-safe`, `--delete-package` | package operations |
| `--installed-versions` | Pico, node and package versions and install history |
| `--downgrade`, `--downgrade on/off` | allow an older version |
| `--erase-nvs` | erase the node NVS |
| `--restore-backup [--safe] [--force]` | restore node settings from the backup |
| `--logs [FOLDER]`, `--full-logs` | download logs from the Pico |
| `--mail-logs` | send all logs by mail now |
| `--show-settings`, `--set KEY=value` | Pico settings from the script |
| `--prepare-server FOLDER` | files for your own server (chapter 9) |
| `--examples` | list of examples |

The configuration can be YAML (`meshtastic --export-config`) or `.cfg`; private keys from the file are flashed, so the node keeps its identity. The script sends sections in a fixed order – **`lora` (region, preset) always last**, after the program has been flashed.

**Pico settings from the script** (everything except the page password): `--show-settings`, `--set NO_RESPONSE=30`, `--set "MTNOD_URL=https://server/chimney/mtnod.txt"`. Keys include: `CHANNEL`, `NODE_FILTER`, `MTNOD_URL`, `NO_RESPONSE`, `PROTECTION`, `LOCK`, `RESET_LEVEL`, `RESET_TIME`, `NET_MODE`, `ETH_MODULE`, `IP_ALLOWED`, `NODE_PORT`, `WEBPAGE`, `LOGS_FLASH`, `LOG_FILTER`, `EXT_FLASH`, `MAIL_SERVER`, `MAIL_PASSWORD`, `MAIL_TO`, `THERMOSTAT`. Full list: `--examples` and `-h`.

## 9. Updates from your own server

In STA mode the Pico downloads ready files from your web server on a LoRa command and flashes them on a second command. A computer is needed only to prepare the files.

1. **Prepare the folder:**
   ```
   py send_firmware.py --prepare-server chimney -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c chimney.yaml --pico-id a1b2c3d4e5f6
   py send_firmware.py --prepare-server chimney --pico-fw pico2w_flasher_1.10.a_EN.bin --pico-id a1b2c3d4e5f6
   ```
   This creates `pelna.mtpk` (full), `aktualizacja.mtpk` (update), `pico.bin` and a signed `mtnod.txt`. The script prints the **sand** (6 characters) – note it down.
2. **Server:** upload the whole folder (HTTP or HTTPS).
3. **Address on the Pico:** the *mtnod.txt file address* field or LoRa `MTNOD_URL:https://your-server/chimney/mtnod.txt`.
4. **LoRa commands:** `DOWNLOAD_INTERNET:full:SAND` (or `update`, `pico`), after the download `UPDATE_INTERNET`.

`mtnod.txt` is signed with HMAC-SHA256 using a key from the page password and the sand, and every file has a SHA-256 – nobody can slip in foreign files even over plain HTTP. The configuration in `pelna.mtpk` is encrypted. File names on the server are the same (Polish) in both builds.

## 10. LoRa commands and reports

A text message on the **command channel** of the node connected to the Pico controls the Pico; the answer comes back on the same channel.

**Command channel – mandatory private channel with a random 256-bit key** (generated in the Meshtastic app). The Pico checks the key length – on a public channel or with the default key commands are ignored and the Pico sends nothing over LoRa. Also set a sender filter (`NODE_FILTER`).

**Several Picos on a channel:** `@address COMMAND` goes to one Pico, `@* COMMAND` to all. The address is the *LoRa address of this Pico* setting or the last 4 characters of the node number. With the *Several Pico on channel* option, commands that change something require an address.

| Command | Effect |
|---|---|
| `HELP` | command list, Wi-Fi state, filter, server address |
| `VERSIONS` | node firmware, last install, OTA, Pico version |
| `PACKAGES` | list of packages on the Pico |
| `INSTALL_SAFE:FULL` / `:UPDATE` / `:CONFIG` / `:OTA` | install from the safe package |
| `RESTORE_BACKUP:YES` / `:SAFE` / `:FORCE` | restore node settings from the backup |
| `ERASE_NVS:YES` / `:INSTALL` / `:NO` | erase the node NVS |
| `LOCK`, `LOCK:ON 123456`, `LOCK:OFF 123456` | configuration lock state and switching (TOTP code) |
| `FALLBACK`, `FALLBACK:STOP` | node emergency mode state and abort |
| `PROTECTION:MIN` / `MEDIUM` / `MAX` / `OFF` | protection level |
| `DOWNGRADE:YES` / `:NO` | allow an older version (24 h) |
| `NODE_PORT:2h` / `:0` | node port 4403 for a set time (max 7 days) |
| `DOWNLOAD_INTERNET:type:SAND`, `UPDATE_INTERNET` | update from your own server |
| `OTHER_BOARD:name` | one-time approval for another board's firmware (1 h) |
| `DELETE_PACKAGE:YES` | delete a package from the Pico |
| `RESOURCES`, `THERMOSTAT`, `MODBUS` | resources, thermostat state, Modbus readings |
| `SEND_LOGS` | send logs by mail now |
| `SOL` | password salt and Pico ID (command off by default) |
| `WEBPAGE:ON` / `:OFF` | web page on / off |
| `WAKE_PICO`, `SLEEP_PICO`, `AP_MODE_ON`, `AP_MODE_OFF`, `TEMP_PICO` | Pico Wi-Fi and temperature (names can be changed) |
| `SLEEP_POWMAN:YES`, `RESTART_PICO:YES` | POWMAN sleep, Pico restart |

In the EN build the Polish names (`WGRAJ_PEWNY`, `PRZYWROC_KOPIE`, `TAK`, `NIE` …) still work as aliases.

**Settings over LoRa:** `KEY:value` or `KEY=value`, e.g. `AP_SSID:"Chimney Pico"`, `NODE_FILTER:04a9d917,9c0d1e2f`, `NO_RESPONSE:30`, `NET_MODE:eth`. The page password cannot be changed over LoRa. Eight critical commands (`UPDATE_INTERNET`, `DOWNLOAD_INTERNET`, `DOWNGRADE`, `INSTALL_SAFE`, `DELETE_PACKAGE`, `OTHER_BOARD`, `NODE_PORT`, `RESTART_PICO`) can be renamed – a new name disables the default one.

**Reports** the Pico sends by itself to the command channel: after power-up, after flashing firmware and configuration, after a Pico program update, after a repair (HELPED / DID NOT HELP) and on alarms.

![Reports from three Picos in the Meshtastic app (Polish and English builds)](../Zdjecia/aplikacja_meshtastic_raporty.png)

**Permanent API session:** when the node has *Debug log* enabled (`security.debug_log_api_enabled`), the Pico stays an API client of the node and receives commands immediately. The Pico enables this option by itself 20 s after the node starts (*Debug log auto* setting). Without it commands work with a delay of up to 30 s.

## 11. Network and access

### Wi-Fi: own AP and your network (STA)

- **AP** – the Pico creates its own Wi-Fi network (*FlasherMeshtasticPico2W* by default). Good right next to the node or for a start.
- **STA** – the Pico joins your network (2.4 GHz only). The page is then at the address from your router or `http://NAME.local`, and the Pico takes the time from an NTP server.
- When the Pico cannot join the network within 30 s, it **starts its own AP** – connect to it with a phone and fix the password. It then retries STA every 5 min (6 times), later every 4 h – only when nobody is connected to the AP.
- Routers with "band steering" (e.g. MikroTik) may reject the first attempts on 2.4 GHz – best disable steering for the Pico's MAC address.
- Static address: the *Wi-Fi IP* field on the page or `IPW` (`ip/mask,gateway[,dns]`, `-` = DHCP).

### Ethernet (W5500, W5100S)

Choose the module in *Settings → Ethernet module* and the mode in *Network mode*: `wifi`, `eth`, `both` or `none`. Switching to or from Ethernet restarts the Pico.

| Module | SPI | SCK | MOSI | MISO | CS | RST | INT |
|---|---|---|---|---|---|---|---|
| W5500-mini | SPI1 | GP10 | GP11 | GP12 | GP13 | GP9 | GP8 |
| WIZnet HAT W5100S | SPI0 | GP18 | GP19 | GP16 | GP17 | GP20 | GP21 |

- **`eth` mode** – Ethernet is the main link. With no address for 60 s (e.g. cable unplugged) the Pico turns Wi-Fi on according to the settings; when Ethernet is back and works for 30 s, Wi-Fi goes off. Every switch goes to the events and as a LoRa message.
- **`both` mode** – Ethernet to the home network, and the Pico AP for nodes with Wi-Fi (see below).
- **Cable:** the Pico checks the link every 2 s; when the cable is unplugged it shuts the interface down, when it is back it asks DHCP again.
- **Link speed:** AUTO (default), 100 or 10 Mb/s. Force the same on both ends of the cable (including the switch port). With a forced speed and no link for 15 s the Pico returns to AUTO for good. The W5500 draws about half the current at 10 Mb/s – plenty for logs and flashing.
- **W5100S:** with a forced speed it switches off automatic pair matching – with a forced switch port you need a crossover cable. Leave AUTO on the W5100S. Do not solder pin 40 (VBUS) – the HAT is powered from the Pico's 3V3.
- **Ethernet guard:** every 60 s the Pico checks whether the gateway answers a ping. If not – it resets the module; if that does not help, Ethernet is treated as unavailable (`eth` mode turns on the fallback Wi-Fi).
- **The MAC address** comes from the Pico's serial number – after swapping the module the Pico keeps the same MAC and the same DHCP address.
- **A wrong module type in the settings** damages nothing (the pins do not overlap): the Pico turns on emergency Wi-Fi, and you fix the type on the page.
- **SPI speed:** 10 MHz by default; 20–30 MHz gains little. LoRa: `ETH_SPI:20`.

### Network sockets – why something sometimes waits

The Pico has only **5 TCP and 7 UDP sockets** at a time. Permanent connections (MQTT traffic, MQTT proxy, relay, node ports) give way to the page and mail by priority and come back on their own. When sockets run short, a **red bar** appears at the top of the page telling you what to switch off. A page tab in the background does not poll the Pico, so it uses no sockets when nobody is looking.

### No internet

The Pico does not check the internet while everything works. When a service (MQTT, mail, download) fails, it does one name test from the internet test setting (e.g. `google.com`, script `INTERNET_TEST`). No answer → no internet: services wait, further tests after 1, 2, 5 min, then every 10 min; they resume by themselves. An answer → only that one service is down. An empty setting turns the test off.

### Node port 4403 – the Meshtastic app over the network

The Pico can open a TCP bridge to the node for a set time: in the Meshtastic app or in `meshtastic --host` you add the node by the Pico's IP address.

- Open it with the *Node port 4403* button, LoRa `NODE_PORT:2h` or the script (at most 7 days). A closed port is really closed – the Pico does not listen at all. After a Pico restart the port is always closed.
- **The port has no password** (like a node with Wi-Fi) – open it only for the time you work, only on the local network or over a VPN.
- During a session the Pico pauses its own API session, LoRa reports, the guard and flashing; logs are visible on the page but do not go to flash.
- Viewing the node (messages, node list, reading settings) works well; treat writing settings from the app as an emergency option. Do not save several changes that need a restart one after another – wait until the app reconnects. Make normal changes with the script (`--config-only`).

### MQTT: proxy and nodes in the Pico AP

**MQTT proxy (node on USB).** On the node enable MQTT and *proxy to client*, on the Pico *MQTT proxy*. The node hands its messages to the Pico over USB, and the Pico publishes them to the broker – the node needs no Wi-Fi of its own. The Pico reads the broker address, user, password, topic and TLS from the node's MQTT settings; the password stays only in RAM. With downlink on, the Pico passes broker messages back to the node.

**Wi-Fi nodes in the Pico AP (`both` mode).** The Pico provides an AP for nodes and reaches the network over Ethernet – no NAT, only selected services are passed:
- you assign a detected node on the page (*Nodes in Pico AP: assigned*) – it gets a fixed port 4404…4420 (by MAC, up to 8 nodes), opened for a time like port 4403;
- **MQTT relay**: the node connects without TLS to the Pico (192.168.4.1:1883; the Pico's DNS points the broker name to the Pico), and TLS to the broker is set on the Pico. On the node: TLS off, *proxy to client* off, uplink on the channel;
- an NTP time server and Meshtastic multicast (239.0.0.69 for 2.8, 224.0.0.69 for older) between the AP and the local network.

The MQTT relay, NTP and multicast were **tested and work**. Only the app connection through the port (4403, and the same way 4404+) is uncertain – see above.

## 12. Logs, time and Pico memory

### Which logs the Pico collects

| Log | How much | Where you see it |
|---|---|---|
| node log in RAM | last 96 KB | live view, *Download node log* |
| node log on flash | all free space (compressed about 5×) | *Download node log*, script `--logs`, mail |
| node boots | last 2 complete boots | *Download node boots* |
| Pico events | 12 KB in RAM + 2 × 24 KB on flash | live view, *Download Pico events* – also from before restarts and updates |

- The node log goes to flash in 32 KB chunks or every hour, before downloading logs, restarting and sleeping. When space runs out, the oldest chunk goes. On external flash the history usually reaches many days back.
- *Save node logs to flash* (yes by default) and *Log filter* (fragments separated by `;` – lines containing them do not go to flash). The filter does not change the live view.
- The *Log collection: ON / OFF* button stops saving the node log; Pico events are always collected.
- For a bug report the **Pico events** file is usually enough.

**Live view** (START/STOP buttons at the events and the node log): switched off it loads the Pico less – logs are collected anyway. The browser keeps what came into the live view; *Save preview* downloads it even after a Pico restart.

**Time:** in STA mode from an NTP server; in AP-only mode date and time from the LoRa network (when the node knows the time). Events carry a `[YYYY-MM-DD HH:MM:SS | Ns]` stamp – date and seconds since the Pico started.

### Logs by mail

The Pico sends logs over SMTP with TLS (port 465 or `server:port`). Settings: server, login (sender address), password (best an **app password**, and a separate mailbox just for the Pico), recipients (several comma-separated).

| Mail | When |
|---|---|
| logs after a node restart | about 2 min after a complete boot, at most once an hour |
| weekly / daily report | *when to send* setting: weekly, daily, only after restart, only new logs or nothing |
| node log before rotation | when space runs out and the oldest chunks are about to go |
| logs on request | *Send logs by mail* button, script `--mail-logs`, LoRa `SEND_LOGS` |
| ALARM | wrong password or access from outside the IP list (at most 1 mail per 15 min) |

The node log goes as a ZIP (about 5 times smaller). After an error automatic mails wait 15 min; the error also goes over LoRa (once a day). Typical errors: **535** – wrong login/password, or program access (SMTP) switched off in the mailbox; **554 … virus** – the server rejected the attachment, try another server.

### Resource check

Every 5 s the Pico checks free RAM, the longest loop pass of both cores and free flash space. A warning (low RAM, possible memory leak, overloaded core, low space) goes to the events and over LoRa, each kind at most once a day. Current state any time: LoRa command `RESOURCES` or the *Memory* tile.

### Pico memory – what lives where

| Flash area (4 MB) | What is in it | What happens on a Pico update |
|---|---|---|
| program – 1 MB | the Pico program | replaced with the new one |
| big file system – 2.875 MB | node logs and boots, firmware package, node settings backup | usually stays (formatted only when the layout changes, as in 1.07) |
| settings – 128 KB at the end | Pico settings, events, install history | **stays** |

- External flash (W25Q64 on GP4–GP7) holds packages (up to two) and node logs; the program, settings and events always stay on the Pico's own flash. A faulty chip is switched off and the Pico keeps working on its own flash.
- Before accepting a new package the Pico calculates the space and **refuses with exact numbers, deleting nothing**, if the package does not fit. Only when it fits does it delete the old package and the node logs from internal flash (download them first or send them by mail).
- A damaged file system repairs itself (formatting on a write error); the settings live separately and stay.

## 13. Password, salt, sand and Pico ID

| What | What it is | Where to get it | Secret? |
|---|---|---|---|
| **Page password** | password for the page and the script; the Pico derives the signing key from it | set in the *Settings* panel | **yes** – never paste it anywhere |
| **Password salt** | 32 hex characters mixed with the password; changes with every password change | page header, LoRa `SOL`, script `--show-settings` | no |
| **Pico ID** | 12 characters from the chip's serial number; fixed, does not change even after a reset | page header, LoRa `SOL` | no |
| **Sand** | 6 characters drawn at every `--prepare-server`; together with the password it makes the key for the server files | the script prints it at the end; it is stored nowhere | you give it only in `DOWNLOAD_INTERNET` |

The script remembers the salt under the Pico ID, so an IP change by DHCP breaks nothing. Example – first time, without a connection to the Pico (salt from the page header or `SOL`):

```
py send_firmware.py --prepare-server chimney -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c node.yaml --pico-id a1b2c3d4e5f6 --salt 00112233445566778899aabbccddeeff
```

Next times `--pico-id a1b2c3d4e5f6` is enough. The script asks for the password twice and prints the sand at the end, e.g. `SAND: K3M9QX`. Wrong sand or old files → the Pico answers "bad mtnod.txt signature" and changes nothing. After a password change the salt changes – the script and the browser notice it and warn you.

**Board check.** The Pico will not flash firmware for a board other than the connected node (e.g. a XIAO package onto a Heltec): it compares the build name in the package with what the node reports, and the hardware model. It refuses right away, before deleting anything. Deliberate change: *Allow other board (1 h)* button, LoRa `OTHER_BOARD:name`, script `--other-board name`. A Pico moved to another node: *Forget node* button or `--set BOARD_CHECK=NO`.

## 14. Everyday use

### BOOTSEL button and LED

| BOOTSEL | Effect |
|---|---|
| short press (< 2 s) | node reset (RTS); Wi-Fi wakes up if it slept; during POWMAN standby it leaves the mode |
| hold for 30 s | **Pico default settings** and restart (AP *FlasherMeshtasticPico2W* / `12345678`) – package, logs and node boots stay |
| hold while plugging in power | program upload mode (RP2350 drive) |

| LED | Meaning |
|---|---|
| slow blink (every 1 s) | Wi-Fi on, Pico ready |
| fast blink | flashing the node or receiving a file |
| off | Wi-Fi asleep (`SLEEP_PICO`) |

### Flashing sequence and times

A normal update takes about 1 min, a full install with configuration 3–5 min. Do not cut the power – and if it goes, the Pico finishes by itself (stage journal, up to 3 attempts).

1. Package upload (about 1 min per 2 MB over Wi-Fi) and checksum check.
2. Node into the bootloader via the DTR/RTS lines, chip recognition.
3. Full install: flash erase (30–60 s) or install without erasing when the partition table matches; update: the program area only.
4. Writing with an MD5 check of every image.
5. Node reset and USB reconnection.
6. Full install: up to 60 s waiting for the first boot (the node formats itself and generates keys).
7. Configuration over the API, role and region/preset last, save and one node restart.
8. LoRa report on the command channel.

### Node guard (No response)

Any data from the node's USB resets the silence counter. When silence lasts the set number of minutes (*Node no response*, 5–1440, 0 = off), the Pico first asks the node over the API – silence does not have to mean a failure. If the node does not answer: USB restart, RTS reset, finally a pulse on the reset pin (at most 3 a day). When the node is back, a LoRa message goes out, e.g. "node did not respond for 35 min – RTS reset helped". When there is no device at all on the other end of the cable (node without power, broken cable), the Pico does not hammer the USB but goes straight to the reset pin pulse.

### What happens to the node – truth table

| Situation | Node | Node logs | LoRa message |
|---|---|---|---|
| firmware flashing | bootloader, restart after writing | paused meanwhile, flow after boot | flashing result |
| configuration install | restarts by itself after saving | flow after restart | configuration result |
| Pico program update | mandatory reset (RTS) after the Pico starts | flow after the reset | "updated X → Y" |
| normal Pico restart | no reset; silent for 30 s – API session closed, then reset | unchanged | – |
| power-up | starts together with the Pico | flow | power-up report (after 2 min) |
| POWMAN sleep | works normally (the Pico sleeps) | not collected | sleep announcement |
| wake-up by pin GP14 | no reset | flow at once | "woken by pin GP14" |
| LoRa command | no reset | keep flowing with Debug log | answer on the command channel |
| guard: node not responding | USB restart → RTS → pulse | – | "node did not respond X min – … helped" |

**Pico default settings** (button at the bottom of the panel or BOOTSEL for 30 s) restore all settings and change the password salt – the browser and the script warn about the salt change, which is expected.

## 15. Options: POWMAN, thermostat, Modbus

Three extras, off by default. When they are off, their pins stay free.

### POWMAN mode – Pico deep sleep

An option for rare energy-saving cases (e.g. a solar node). The Pico switches off its cores, memory and Wi-Fi and draws about 0.3–1 mA; **the node keeps running** (it is powered independently). While asleep the Pico monitors nothing and receives no commands.

- **Enabling:** LoRa command `SLEEP_POWMAN` (the Pico answers with when it will wake up), then `SLEEP_POWMAN:YES` – sleep after 60 s. Refused when GP14 is high.
- **Timer wake-up** – setting *POWMAN wake* (`POWMAN_TIME`): `0` = no timer (pin only), `12` = every 12 h, `6,18` = at 6:00 and 18:00, `5m` = every 5 minutes (testing only).
- **Standby** – *POWMAN standby* (`POWMAN_AWAKE`, 30 min by default): after waking up the Pico connects Wi-Fi, syncs the time and receives LoRa commands. Every command and page login extends the standby. At the end it checks the node – hung: recovery like the guard and a LoRa report; fine: no message. Then it sleeps again.
- **Wake-up by pin GP14** (high level from a free node GPIO via Remote Hardware; 1 kΩ in series and 4.7 kΩ to GND) – the Pico leaves POWMAN mode and works normally; LoRa: "woken by pin GP14 – POWMAN mode off".
- **Leaving the mode:** `WAKE_PICO` during standby, the *Disable POWMAN* button in the settings, BOOTSEL (when the Pico is not asleep), the RUN button, the wake-up pin.
- **Power loss:** the mode is remembered – after power returns the Pico falls asleep after 30 s (BOOTSEL cancels).
- **A firmware operation switches the mode off** (flashing, configuration, package upload, internet download, Pico update) – entry and LoRa message. Re-enable it only deliberately.

**Limitations:** it saves only the Pico's current (about 40–60 mA → below 1 mA) – the node draws as much as usual, and for a solar node that is usually most of the budget. While asleep there is no page, no Wi-Fi and no log collection, and a LoRa command sent during sleep is lost (send it in the standby window). Every wake-up is a full Pico start (tens of seconds at full current), so short cycles make no sense. Logs after wake-up only with *Debug log* enabled on the node.

| Pico mode | Pico current (5 V, approx.) |
|---|---|
| running, Wi-Fi STA connected | about 40–60 mA |
| running, Wi-Fi in AP mode | about 60–90 mA |
| package upload / download | about 80–120 mA (peaks) |
| Wi-Fi off (`SLEEP_PICO`) | about 20–30 mA |
| POWMAN – sleep | about 0.3–1 mA |

Example: 2 h sleep and 5 min standby average about 2.5 mA instead of about 50 mA (about 5–6 Wh a day less). The node draws independently: Heltec V4 about 100–150 mA, XIAO ESP32-S3 + E22P receiving about 60–100 mA, transmitting at 1 W peaks of about 0.7–1 A.

**Leaving the mode by hand at the Pico:** BOOTSEL does not wake it from sleep. Unplug and replug the power, and 5–20 s later briefly press BOOTSEL (the Pico is then connecting Wi-Fi and counting 30 s to sleep). Do not hold it while plugging in (program upload mode) or longer than 20 s (30 s = default settings). Or: the RUN button, or a brief 3.3 V through 1 kΩ on GP14.

### Thermostat (GP15)

Output GP15 (pin 20) controls a heater or a fan – through a logic-level MOSFET or a relay module (the pin gives 3.3 V and a few mA; never connect a relay coil or a load directly).

| Temperature source | From |
|---|---|
| 0 – off | pin free |
| 1 – Pico | sensor inside the RP2350 – measures the chip temperature, usually reads several °C too high; set a negative correction against a thermometer |
| 2 – node | environment telemetry of your own node (sensor connected to the node) |
| 3 – Modbus | a selected Modbus reading (1–8) |

- **Thresholds:** *on at* and *off at*. On < off – **heating** (e.g. 2 / 5 °C); on > off – **cooling** (e.g. 35 / 30 °C). The difference is the hysteresis (at least 0.5 °C). At least 60 s between switchings; the Pico sensor reading is smoothed.
- **No reading:** when there are no measurements for longer than the set time (1–1440 min), the output goes to a fallback state (off or on – your choice) and an entry appears in the events.
- **Output:** by default on = high (MOSFET); for a relay module active low set *on = low*.
- Status: a row on the page and the LoRa command `THERMOSTAT`. Every switching goes to the events.
- Script: `THERMOSTAT` (0–3), `THERM_ON`, `THERM_OFF`, `THERM_LOST_MIN`, `THERM_LOST`, `THERM_ACTIVE_LOW`, `THERM_CORRECTION`, `THERM_MODBUS` (1–8).

### Modbus RTU – RS485 sensors as telemetry

The Pico polls RS485 sensors (e.g. an SDM120M energy meter, a weather station) through a TTL↔RS485 converter and sends the readings to the Meshtastic network as environment telemetry.

**Wiring:** the Pico UART uses 3.3 V levels (this is not RS232). The converter is best a 3.3 V one (MAX3485, SP3485 or a "TTL to RS485" module with automatic direction): GP0 (pin 1) → DI/TXD, GP1 (pin 2) → RO/RXD, GP2 (pin 4) → DE and RE (module with automatic direction: not connected), 3V3_OUT (pin 36) → VCC, GND (pin 3) → GND. On the RS485 side: A and B to the sensor's A and B (plus a common ground if the sensor has its own supply). If the sensor does not answer, swap TXD/RXD. A 5 V MAX485 module outputs 5 V on RO – the Pico pins do not tolerate 5 V.

**Settings:** 8N1, 2400–115200 baud (9600 by default), non-blocking polling, CRC and a 300 ms answer limit. Up to 8 readings, each in the format:

```
name;address;function;register;type;multiplier;offset;field;channel[;to_mesh]
```

- function 3 (holding) or 4 (input); type `u16`, `s16`, `u32`, `s32`, `f32` and `u32r`, `s32r`, `f32r` (swapped words); value = raw × multiplier + offset;
- field – a Meshtastic telemetry field: `temperature`, `relative_humidity`, `barometric_pressure`, `voltage`, `current`, `wind_direction`, `wind_speed`, `wind_gust`, `rainfall_1h`, `rainfall_24h`, `soil_moisture`, `soil_temperature`, `lux` and more (`-` = reading only);
- channel – the Meshtastic channel the telemetry goes to (some readings public, some private); to_mesh 1/0.

Telemetry goes out every `MB_SEND` minutes (0 = do not send). Example: `MB1=Temp;1;3;1;s16;0.1;0;temperature;0`. A reading can be the thermostat source. Status: page and LoRa `MODBUS`; a sensor not answering – entries in the events. Set registers and data types according to the sensor's documentation. Script: `MODBUS` (YES/NO), `MB_BAUD`, `MB_POLL`, `MB_SEND`, `MB1`…`MB8`. For desk tests `narzedzia/modbus_slave_test.py` pretends to be a sensor.

## 16. Auto-repair and settings protection

{{AUTONAPRAWA}}

## 17. Node logs to your NAS (MQTT and UDP)

{{LOGI}}

## 18. ESP32-S3 boards

{{PLYTKI}}

## 19. Security

- **The page runs over HTTP** – it can be sniffed on the local network. **Do not forward ports 80, 4403 or 49137 on your router.** From outside only through a VPN.
- Page and script requests are signed (HMAC-SHA256, replay counter); the password never travels over the network. Forced change of default passwords, password guessing lockout, allowed address list.
- Every package is checked before flashing (CRC, MD5, board, version). The node configuration in packages on the Pico is encrypted with the Pico key.
- LoRa commands only on a private channel with a 256-bit key; risky ones need the `:YES` confirmation.
- **Port 4403 has no authentication** – enable it only for the time you work.
- The HMAC log key and the TOTP lock key are never shown or logged.
- **Never publish** node configuration files (YAML/`.cfg`), `meshtastic --info` output, `.mtpk` packages, passwords, salts, the sand, the Pico ID or MAC addresses. In reports use example values: ID `a1b2c3d4e5f6`, salt `00112233445566778899aabbccddeeff`, sand `K3M9QX`.

Full description: `SECURITY.md`.

## 20. Known issues and what to do

| Symptom | What to do |
|---|---|
| Node restarts while transmitting, lines missing from the log | shorten the USB cable, use a thicker one; check the supply (at least 2.4 A); 470 µF capacitor at the Pico |
| On a XIAO behind a PD board part of the boot log is lost on USB | the Pico recognises it and does not count such boots towards alarms; a hardware cause |
| Script: "cannot determine the Pico version" | check the address (`--ip`); the Pico accepts a program only from the script of its own version – use the script from the Pico page |
| Command channel "NOT secure" in the events | set up a private channel with a 256-bit key on the node and enter its number on the Pico |
| LoRa commands delayed by up to 30 s | enable *Debug log* on the node (or keep *Debug log auto* on the Pico) |
| Red bar "too few TCP sockets" | switch off MQTT traffic or the MQTT proxy, close extra page tabs |
| W5100S HAT without link at a forced speed | crossover cable or AUTO on both sides; after 15 s the Pico returns to AUTO by itself |
| Phone joins the Pico AP but does not open the page | go to `http://192.168.4.1` manually |
| PL build – no room for new features | new features only after a new Pico memory layout |
| The Pico does not join the home network | after 30 s it starts its own AP – connect and check the STA password; on a MikroTik disable steering for the Pico |
| you forgot the page password | BOOTSEL for 30 s – default settings (package and logs stay) |
| the page answers 403 "Pico page disabled" | LoRa `WEBPAGE:ON`; the script keeps working |
| LoRa answers do not arrive from far away | raise the hop limit, e.g. `HOP:5`, then go back to 3 |
| "command requires an address" | the *Several Pico on channel* option is on – send `@address COMMAND` (`HELP` gives the address) |
| a critical command does not work, `HELP` shows `?` | the command was renamed in the settings – use your own name |
| "bad mtnod.txt signature" | wrong sand, a password different from the Pico's, or an older file set – prepare the files again |
| script: "OTA file missing" | copy `mt-esp32s3-ota.bin` from the Meshtastic release into the folder or give `--ota FILE` |
| script: "Not enough space on Pico … nothing deleted" | the package does not fit – use a normal update or `--factory-only` |
| script: "other board" | the package is for another board than the node; deliberately: `--other-board name` (1 h) |
| mail: 535 | wrong login/password, or program access (SMTP) switched off in the mailbox |
| BROWNOUT in the events | a brief voltage drop – stronger supply, shorter cable, 220–470 µF capacitor at VSYS |
| the node gets no power on a board with a TPS switch | wrong pulse type: TPS2553 = "0 V pulse (low)", TPS2552D = "3.3 V pulse (high)" |
| same IP address after swapping the Ethernet module | the MAC comes from the Pico, not the module – that is normal |
| Ethernet does not come up after moving the Pico to another board | wrong *Ethernet module* in the settings – the Pico turned on emergency Wi-Fi; fix the module type |
| build: `undefined reference to __real_lfs_...` | `platform.local.txt` missing in the 6.3.2 core folder |
| the Pico restarted by itself | the Pico events show the reason and the last step; an interrupted install is finished by the Pico itself |

**Reporting bugs:** give the version with the build date (page header) and attach the downloaded "Pico events". Turn addresses from guard and HardFault entries into function names: `python narzedzia/adres.py events.txt pico2w_flasher_1.10.a_EN.elf`. Remove private data before sending.


## Appendix A. LoRa commands – full list

Commands work only on the private command channel with a 256-bit key; letter case does not matter. You can put an address before a command: `@address COMMAND` (one Pico) or `@* COMMAND` (all). Risky commands need a second message with `:YES` – the first one only asks. The names of the first five commands and of the eight critical commands (marked ★) can be changed in the settings – a new name disables the default one. In the EN build the Polish names (`WGRAJ_PEWNY`, `TAK`, `NIE` …) still work as aliases.

| Command | Effect |
|---|---|
| `WAKE_PICO` | wakes Wi-Fi in the saved mode; during POWMAN standby it switches POWMAN mode off |
| `SLEEP_PICO` | switches Wi-Fi off (less current and air traffic); USB, logs and LoRa keep working |
| `AP_MODE_ON` | temporary permanent AP (settings unchanged; until a restart or `AP_MODE_OFF`) |
| `AP_MODE_OFF` | back to the Wi-Fi mode from the settings |
| `TEMP_PICO` | Pico temperature and uptime |
| `HELP` | several messages: commands, settings, Wi-Fi state, guard and POWMAN, internet; shows which Picos listen on the channel |
| `VERSIONS` | node firmware (read live), last install by the Pico, OTA, Pico version, last configuration |
| `RESOURCES` | Pico resources: RAM, core load, flash, warnings |
| `PACKAGES` | list of packages on the Pico (which one is safe, versions) |
| `SOL` | password salt and Pico ID (for the script's `--prepare-server`); off by default, give it your own name |
| `WEBPAGE` / `WEBPAGE:ON` / `WEBPAGE:OFF` | state / enable / disable the web page (the script always works) |
| ★ `NODE_PORT` / `:2h` / `:0` | state / open node port 4403 for a time (m, h, d; max 7d) / close |
| ★ `RESTART_PICO` → `RESTART_PICO:YES` | Pico restart in 30 s |
| ★ `DOWNGRADE` / `:YES` / `:NO` | state / one-time approval for an older version (24 h) / withdraw; `DOWNGRADE:YES:NVS` – with NVS erase |
| `SLEEP_POWMAN` → `SLEEP_POWMAN:YES` | POWMAN deep sleep in 60 s |
| ★ `DOWNLOAD_INTERNET:type:SAND` | download from your own server; type: `full`, `update`, `pico` |
| ★ `UPDATE_INTERNET` | install the downloaded package |
| ★ `OTHER_BOARD` / `OTHER_BOARD:name` | board check state / one-time approval (1 h) for another board's firmware |
| ★ `DELETE_PACKAGE` → `DELETE_PACKAGE:YES` | delete a firmware package from the Pico |
| ★ `INSTALL_SAFE:FULL` / `:UPDATE` / `:CONFIG` / `:OTA` | install from the safe package: full install (3–5 min), program only, settings, OTA; `INSTALL_SAFE:UPDATE:NVS` – with NVS erase |
| `RESTORE_BACKUP:YES` / `:SAFE` / `:FORCE` | restore node settings from backup A / from safe backup B / also from another model or version |
| `ERASE_NVS:YES` / `:INSTALL` / `:NO` | erase the node NVS now / at the next install / cancel |
| `LOCK` / `LOCK:ON 123456` / `LOCK:OFF 123456` | state / enable / disable the configuration lock; code from a TOTP app, always with the `@Pico` address |
| `FALLBACK` / `FALLBACK:STOP` | node emergency mode state / abort |
| `SEND_LOGS` | send all logs by mail now; result over LoRa |
| `THERMOSTAT` | thermostat state (source, temperature, output) |
| `MODBUS` | Modbus readings |

**Settings over LoRa** (`KEY:value` or `KEY=value`; a value with spaces in quotes):

| Key | Value |
|---|---|
| `AP_SSID` | 1–32 characters |
| `AP_PWD` | 12–63 characters, different from the default |
| `STA_SSID` | 1–32 characters |
| `STA_PWD` | empty or 8–63 characters |
| `MODE_WIFI` | `AP` / `STA` |
| `NET_MODE` | `wifi` / `eth` / `both` / `none` |
| `IPW`, `IPE` | static Wi-Fi / Ethernet address: `ip/mask,gateway[,dns]`, `-` = DHCP |
| `NODE_FILTER` | 2–10 nodes in hex or `*` |
| `IP_ALLOWED` | e.g. `192.168.50.98,192.168.50.*`, empty = all |
| `MTNOD_URL` | address of `mtnod.txt`, empty = none |
| `NO_RESPONSE` | minutes 5–1440, 0 = off |
| `PROTECTION` | `MIN` / `MEDIUM` / `MAX` / `OFF` |
| `POWMAN_TIME` | `0` / `12` / `6,18` / `30m` |
| `POWMAN_AWAKE` | minutes |
| `HOP` | 0–7 |
| `ETH_SPI` | Ethernet module SPI clock: 4 / 10 / 20 / 30 MHz |
| `W5100S_FAST` | `ON` / `OFF` – fast (continuous) SPI mode of the W5100S driver |

Over LoRa you **cannot change** the page password, the command channel, the reset pin, the Ethernet module or the Debug log auto option – only on the page or with the script. Passwords set over LoRa come back in the confirmation as plain text, so the command channel must be private and the sender filter set.

## Appendix B. The script – all options

Descriptions as in the script's help (`py send_firmware.py -h`). On Windows run `py send_firmware.py …`, on Linux `python3 send_firmware.py …`.

| Option | Effect |
|---|---|
| `--no-colors` | turn off colors in the console (since 1.01.g) |
| `-f, --firmware FIRMWARE` | firmware-*.bin = update (program only); firmware-*.factory.bin = full install |
| `-c, --config FILE` | configuration: .yaml (meshtastic --export-config) or .cfg (backup from Android) |
| `--config-only [FILE]` | send only the configuration to a running node (no flashing); the file can be given here or with -c |
| `--show-config [FILE]` | only show what will be sent (sends nothing); the file can be given here or with -c |
| `--ip IP` | Pico address (default 192.168.4.1) |
| `--token TOKEN` | Pico password (the same as for the page); without --token the script asks and remembers only the session (30 min) |
| `--send-only` | only send the package, no flashing |
| `--other-board NAME` | one-time consent (1 h) to firmware other than the node reports, e.g. --other-board heltec-v4 (name as in the file firmware-NAME-version; Pico refuses when the package is for another board) |
| `--factory-only` | factory.bin without erasing the whole flash (clears NVS) - needs -c FILE with configuration |
| `--ota-only` | only mt-<mcu>-ota.bin (or --ota FILE) into partition ota_1, no erase; needs -f firmware-....mt.json (partition address) - firmware is not installed |
| `--ota FILE` | own OTA file instead of the default mt-<mcu>-ota.bin from the firmware folder |
| `--reset-settings` | clears NVS and otadata, installs a fresh LittleFS, program stays - needs -c FILE with configuration |
| `--examples` | show usage examples, modes and required files |
| `--restart-pico` | restart Pico (needs the token) and exit |
| `--show-settings` | show Pico settings (without passwords and token) |
| `--show-pin` | Bluetooth emergency PIN (fixed PIN that Pico sets in fallback mode after an install without configuration); calculated locally from the page password and salt (--salt, --pico-id or remembered), without sending anything |
| `--pico-id ID` | Pico identifier (12 characters) - salt from the script memory, without connecting to Pico |
| `--salt SALT` | Pico password salt (32 hex characters) for --prepare- server without connecting to Pico; reading: Pico page (at the top), LoRa salt command (name from settings) or --show-settings |
| `--set KEY=VALUE` | change a Pico setting (can be repeated), e.g. --set NO_RESPONSE=30; list of keys: --examples |
| `--test-ext-flash` | external flash test (GP4-GP7): detection, write/read test, format on error; result OK enables the chip |
| `--installed-versions` | show versions: Pico, firmware on the node (according to the node), package on Pico and install history |
| `--packages` | list of packages on Pico (at most two; one can be marked as safe) |
| `--from-package WHICH` | install a package saved on Pico: 1, 2, last or safe; with --ota-only OTA only, with --config-only settings only, with --update program only (split package, no erase) - without sending files |
| `--downgrade [on\|off]` | 'on' / 'off' - turns downgrade on Pico on (24 h) or off. Without a value: consent to an older version ONLY for this operation: --update (program only), --ota- only, --config-only, --pico-fw. Full install (factory) of an older version only with --downgrade-factory |
| `--downgrade-factory` | consent to a FULL install (erasing the whole flash) of an older version - only for this operation |
| `--update` | with --from-package: update of the program only from a split package (no erase, settings stay) |
| `--mark-safe WHICH` | mark a package (1, 2, last) as safe - it stays with new packages; only a full package installed from Pico, and one running on the node only with --force (Pico checks version and board) |
| `--unmark-safe [WHICH]` | remove the safe mark (without a value - from the safe package; or 1, 2, last) |
| `--delete-package [WHICH]` | delete a firmware package from Pico - more space for logs. Without a value: last (not safe); or 1, 2, last, safe (safe - first --unmark-safe) |
| `--erase-nvs` | erase node NVS (BT pairings, HTTPS certificate, restart counter; configuration stays). Alone: immediately (node briefly in programming mode). With an operation (--from-package, -f, --update, --downgrade): during that install, after writing the program |
| `--restore-backup` | restore node settings from the Pico backup (settings, channels, modules, owner, keys; the node will restart). With --force: also when the backup is from another board model or a newer/other main firmware version |
| `--safe` | with --restore-backup: from the safe backup B (state that survived 24 h) instead of the current A |
| `--mail-logs` | Pico will now mail the full log set (also with automatic sending off) and exit |
| `--logs [FOLDER]` | download 3 logs from Pico (node log: only new since the last --logs - whole: --full-logs; Pico events, 2 last node starts) to FOLDER (default a new folder logi_pico_YYYYMMDD_HHMM) and exit |
| `--full-logs [FOLDER]` | like --logs, but the whole node log from the Pico flash (--logs gives only new entries since the last download by the script) |
| `--pico-fw FILE.bin` | Pico program update over Wi-Fi (.bin file from Arduino IDE: Sketch -> Export Compiled Binary) |
| `--force` | send the package even if an identical one is already on Pico |
| `--version` | script version |
| `--save FILE` | step 1 of 2: only build the package and save it to a file, send nothing (e.g. when you have internet, but no connection with Pico) - example at the bottom |
| `--send-package FILE` | step 2 of 2: send a package saved earlier with --save (without internet and without the meshtastic library, e.g. connected to the Pico Wi-Fi) - example at the bottom |
| `--prepare-server FOLDER` | build in FOLDER the files for updating over the internet (pelna.mtpk, aktualizacja.mtpk, pico.bin) and a signed mtnod.txt - upload the whole folder to your web server; sends nothing to Pico (details: --examples) |
| `--venv VENV` | Python environment with the meshtastic library (default a hidden subfolder .pico_meshtastic_env next to the script) |
| `--pre` | also install test versions of meshtastic (alpha/beta) - for alpha/beta firmware |
| `--no-update, --no_update` | do not update meshtastic (e.g. without internet) - use what is in the venv |
| `--update-libs` | force a library update now (default at most once a day) |

**`--set` keys** (can be given several times; separator `=` or `:`; the Pico checks values the same way as in the panel and restarts only after a Wi-Fi or network mode change; Polish key names also work):

| Key | Meaning and values |
|---|---|
| `AP_SSID` | AP network name |
| `AP_PWD` | AP password |
| `STA_SSID` | STA network |
| `STA_PWD` | STA network password |
| `MODE_WIFI` | Wi-Fi mode AP/STA |
| `CHANNEL` | LoRa command channel (private only, 256-bit key) |
| `NODE_FILTER` | allowed senders |
| `MTNOD_URL` | mtnod.txt address |
| `NO_RESPONSE` | minutes without node response (0 = off) |
| `PROTECTION` | protection level: OFF / MIN (save only) / MEDIUM (USB, RTS, pulse, configuration) / MAX (+ package install) |
| `AUTO_LIMIT` | self-repair install limit: ONCE (next ones after confirmation) / DAILY (at most once a day) |
| `RESET_LEVEL` | active level of the reset pin |
| `RESET_TIME` | reset pulse time (s) |
| `POWMAN_TIME` | POWMAN wake-up: 0 / every h / hours 6,18 / minutes 30m (min. 5m) |
| `POWMAN_AWAKE` | POWMAN awake time after wake-up (min) |
| `VOLTAGE_CORRECTION` | VSYS voltage measurement correction (V, -1.00 to 1.00) |
| `VOLTAGE_THRESHOLD` | low voltage warning threshold (V, 0 = off) |
| `NET_MODE` | network mode: wifi / eth (Ethernet) / both / none (LoRa only) |
| `IPW` | static Wi-Fi address: ip/mask,gateway[,dns], e.g. 192.168.50.40/24,192.168.50.1; - = DHCP |
| `IPE` | static Ethernet address, format as IPW; - = DHCP |
| `NODE_PORT` | TCP port 4403 to the node (app / --host / VCOM, local network): 0 = off, 30m / 2h / 1d, max 7d |
| `IP_ALLOWED` | allowed IPs in STA mode, e.g. 192.168.50.98,192.168.50.* (empty = all) |
| `INTERNET_TEST` | name for checking the internet after a service error, e.g. google.com (empty = off) |
| `SYSLOG` | syslog server for Pico events: address or name[:port] (empty = off) |
| `SYSLOG_STARTS` | syslog: full node starts YES / NO |
| `COMMAND_ON` | command: Wi-Fi on |
| `COMMAND_SLEEP` | command: sleep (Wi-Fi off) |
| `COMMAND_AP_ON` | command: permanent AP on |
| `COMMAND_AP_OFF` | command: permanent AP off |
| `COMMAND_TEMP` | command: temperature |
| `ETH_MODULE` | Ethernet module: W5500 (mini, SPI1 GP8-13) / W5100S (HAT, SPI0 GP16-21, fast) / W5100S_FALLBACK (HAT, byte by byte) |
| `ETH_INT` | Ethernet: interrupt from the module INT pin YES / NO (NO = polling the module from a timer) |
| `DEBUG_LOG_AUTO` | security.debug_log_api_auto_enabled: YES / NO |
| `RESOURCES_LORA` | resource warnings over LoRa: YES / NO |
| `LOGS_FLASH` | saving node logs to flash (compressed): YES / NO (RAM only) |
| `EXT_FLASH` | external SPI flash on GP4-GP7: AUTO / OFF |
| `EXT_FLASH_SPI` | external flash SPI clock (MHz): 4 / 10 / 20 / 30 |
| `LOG_FILTER` | lines with these fragments (separated by ;) do not go to flash; empty = full logs |
| `BOARD_CHECK` | board check before install (firmware from the package = what the node reports): YES / NO |
| `MAIL` | logs by mail: module YES / NO (YES needs server, login, password and recipient) |
| `MAIL_SERVER` | logs by mail: SMTP server with TLS (e.g. smtp.gmail.com, port 465; server:port) |
| `MAIL_LOGIN` | logs by mail: login = sender address |
| `MAIL_PASSWORD` | logs by mail: password (preferably an app password; not shown) |
| `MAIL_TO` | logs by mail: recipient (several comma-separated) |
| `THERMOSTAT` | thermostat GP15 (pin 20): 0 = off, 1 = Pico temperature, 2 = node sensor, 3 = Modbus reading |
| `THERM_MODBUS` | thermostat: Modbus reading number 1-8 (when THERMOSTAT=3) |
| `MODBUS` | Modbus RS485 (GP0 TX, GP1 RX, GP2 DE/RE): YES / NO |
| `MB_BAUD` | Modbus: speed 2400-115200 (8N1) |
| `MB_POLL` | Modbus: polling the sensors every ... s (5-3600) |
| `MB_SEND` | Modbus: telemetry to the network every ... min (0 = do not send) |
| `THERM_ON` | thermostat: switch on at (C); lower than THERM_OFF = heater, higher = fan |
| `THERM_OFF` | thermostat: switch off at (C); difference of thresholds = hysteresis, min. 0.5 C |
| `THERM_LOST_MIN` | thermostat: after how many minutes without a reading fallback state (1-1440) |
| `THERM_LOST` | thermostat: output when there is no reading: OFF / ON |
| `THERM_ACTIVE_LOW` | thermostat: switched on = low level (relay module): YES / NO |
| `THERM_CORRECTION` | thermostat: Pico sensor correction in C (-20..20, usually negative) |
| `MAIL_ALARM` | mail after a wrong password or access from outside the IP list (with the IP address): YES / NO |
| `MAIL_FULL` | full log set by mail: 7 = after node restart and weekly, 1 = and daily, 0 = only after node restart, -2 = no full sets, only new logs (after 1/3 of space and before rotation), -1 = nothing automatically (only --mail-logs, LoRa SEND_LOGS, button) |
| `HOP` | hop limit of Pico LoRa replies (0-7, default 3) |
| `WEBPAGE` | web page in the browser: ON / OFF (the script always works) |
| `LOCK` | node configuration lock: ON / OFF (ON = changes outside Pico reverted to copy A; turns on settings backup) |
| `LOCK_INTERVAL` | lock: checking node settings every ... min (10-1440, default 60) |
| `LOCK_ATTEMPTS` | lock: after how many wrong LoRa codes a 24 h pause (1-10, default 3) |
| `TRAFFIC_MODE` | MQTT traffic: filter mode STRICT (only allowed lines + a sample every 200th) / LOOSE (everything except skipped) |
| `TRAFFIC_PASS` | MQTT traffic: allowed lines, fragments separated by ; (empty = default list; they take priority) |
| `TRAFFIC_FILTER` | MQTT traffic: skipped lines, fragments separated by ; (empty = default list, - = skip nothing) |
| `AP_CHANNEL` | Wi-Fi AP channel 1-13 (default 1; with STA the AP works on the channel of that network) |
| `MB1 … MB8` | Modbus reading 1–8: name;address;function(3/4);register;type;multiplier;offset;field;channel;to_network(1/0) (empty = none) |

## Appendix C. Usage examples

### LoRa commands

| Message on the command channel | What happens |
|---|---|
| `HELP` | command list and the state of every Pico on the channel |
| `@c3d4 VERSIONS` | firmware and Pico versions only from the Pico with address c3d4 |
| `TEMP_PICO` | temperature and uptime |
| `PACKAGES` | which packages are on the Pico and which one is safe |
| `@c3d4 INSTALL_SAFE:UPDATE` | the node gets the proven program from the safe package, settings stay |
| `@c3d4 INSTALL_SAFE:FULL` | full install from the safe package (3–5 min), then configuration |
| `@c3d4 RESTORE_BACKUP:YES` | node settings come back from backup A |
| `@c3d4 RESTORE_BACKUP:SAFE` | settings come back from safe backup B (the state from 24 h ago) |
| `@c3d4 LOCK:ON 123456` | configuration lock on (code from a TOTP app) |
| `@c3d4 DOWNGRADE:YES` | for 24 h an older version may be installed (e.g. from a phone) |
| `@c3d4 NODE_PORT:2h` | port 4403 open for 2 h – Meshtastic app over the network |
| `@c3d4 NODE_PORT:0` | port 4403 closed right away |
| `MTNOD_URL:https://your-server/chimney/mtnod.txt` | address of the package file on your own server |
| `@c3d4 DOWNLOAD_INTERNET:update:K3M9QX` | the Pico downloads an update from the server (sand from `--prepare-server`) |
| `@c3d4 UPDATE_INTERNET` | install the downloaded package |
| `SLEEP_PICO` / `WAKE_PICO` | Pico Wi-Fi off / on |
| `@c3d4 SLEEP_POWMAN` → `@c3d4 SLEEP_POWMAN:YES` | the Pico says when it will wake up, then sleeps after 60 s |
| `AP_SSID:"Chimney Pico"` | new AP network name (quotes because of the space) |
| `NODE_FILTER:04a9d917,9c0d1e2f` | commands only from these two nodes |
| `NO_RESPONSE:30` | the guard reacts after 30 min of node silence |

### The script

Full install with configuration, Pico on the home network:

```
py send_firmware.py -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c chimney.yaml --ip pico-flasher.local
```

Normal update (settings stay), then logs:

```
py send_firmware.py -f firmware-heltec-v4-2.8.4.xxx.bin --logs
```

Two steps, when the computer cannot have internet and the Pico connection at once (Pico in AP mode):

```
py send_firmware.py -f firmware-...factory.bin -c chimney.yaml --save package.mtpk
py send_firmware.py --send-package package.mtpk               (send and install)
py send_firmware.py --send-package package.mtpk --send-only   (send only, install with the button)
```

Configuration only, and a preview of what would be sent:

```
py send_firmware.py --show-config -c chimney.yaml
py send_firmware.py --config-only -c chimney.yaml
```

Packages on the Pico – list, install the safe one, mark, delete:

```
py send_firmware.py --packages
py send_firmware.py --from-package safe --update
py send_firmware.py --mark-safe last
py send_firmware.py --delete-package 2
```

Restoring node settings and erasing NVS:

```
py send_firmware.py --restore-backup
py send_firmware.py --restore-backup --safe
py send_firmware.py --erase-nvs
```

Going to an older version (one-time) and a 24 h approval:

```
py send_firmware.py -f firmware-heltec-v4-2.7.26.xxx.bin --downgrade
py send_firmware.py --downgrade on
```

Updating the Pico program:

```
py send_firmware.py --pico-fw pico2w_flasher_1.10.a_EN.bin --ip pico-flasher.local
```

Files for your own server (node, and the Pico program separately):

```
py send_firmware.py --prepare-server chimney -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c chimney.yaml --pico-id a1b2c3d4e5f6
py send_firmware.py --prepare-server chimney --pico-fw pico2w_flasher_1.10.a_EN.bin --pico-id a1b2c3d4e5f6
```

Pico settings from the script:

```
py send_firmware.py --show-settings
py send_firmware.py --set PROTECTION=MAX --set AUTO_LIMIT=ONCE
py send_firmware.py --set LOCK=ON
py send_firmware.py --set "MTNOD_URL=https://server/chimney/mtnod.txt" --set NODE_FILTER=04a9d917,6ecc4f80
py send_firmware.py --set MAIL_SERVER=smtp.example.com --set MAIL_LOGIN=pico@example.com --set MAIL_PASSWORD=... --set MAIL_TO=me@example.com
py send_firmware.py --set THERMOSTAT=1 --set THERM_ON=2 --set THERM_OFF=5
py send_firmware.py --set MODBUS=YES --set "MB1=Temp;1;3;1;s16;0.1;0;temperature;0"
```

Logs and more:

```
py send_firmware.py --logs                  (new logs into folder logi_pico_YYYYMMDD_HHMM)
py send_firmware.py --full-logs             (the whole node log from the Pico's flash)
py send_firmware.py --mail-logs             (all logs by mail now)
py send_firmware.py --installed-versions    (versions and install history)
py send_firmware.py --test-ext-flash        (external flash test)
py send_firmware.py --restart-pico
py send_firmware.py --examples              (all script examples)
```

---

Schematics and photos: the project's own drawings and photos, MIT License. Third-party code in the core patches keeps its own licenses (`NOTICE.md`). Code comments are in Polish.
