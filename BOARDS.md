# ESP32-S3 boards – which ones fit the Pico2W flasher

[Polski](PLYTKI.md) · version 1.10

> **Tested on hardware: Seeed XIAO ESP32-S3 and Heltec WiFi LoRa 32 V4.3.** Other boards in the "fits" group should work according to their description in the Meshtastic firmware (same VID and PID), but have not been checked. **Not suitable:** boards with their own serial port (a separate USB-UART chip). Keep the USB cable between the Pico and the node as short as possible. Tested USB-C splitter with PD power (both variants: USB-C and USB-A) – photos in the README.

The Pico2W flasher supports Meshtastic nodes on **ESP32-S3 with native USB** (the USB-Serial/JTAG block built into the chip). The Pico connects to the node as a USB host and uses this block to receive logs, reset the node, enter the bootloader and flash firmware.

Boards whose USB socket leads to a **USB-UART bridge** (CP2102, CH340/CH9102, FTDI) **are not supported**. They need a different host driver, a different reset sequence and a different baud rate. Boards with a plain ESP32 (without "S3"), e.g. T-Beam v1.x or older LoRa32, are not supported either.

## How to check a board

**1. Most reliable: connect the board to the Pico.** The Pico events (Pico page → "Download Pico events" or the live view) show a line:

```
[PICO] USB: device VID=303A PID=1001
```

- `VID=303A PID=1001` – native ESP32-S3 USB-Serial/JTAG: **fits**.
- `VID=10C4` (CP210x), `VID=1A86` (CH340/CH9102), `VID=0403` (FTDI) – USB-UART bridge: **does not fit**.
- `VID=303A` with another PID – native USB in USB-OTG mode (TinyUSB on the ESP32): **to be checked**.

Note: ESP32-C3 and C6 also report as `303A:1001`. The Pico recognises the chip from the bootloader's answer and refuses to flash anything other than ESP32-S3 (message in the events).

**2. On a computer.** Windows Device Manager (COM port properties → Details → Hardware Ids) or `lsusb` on Linux show the same VID and PID.

**3. Before buying: flags in the Meshtastic firmware.** Every board has its variant in the firmware repository (`variants/esp32s3/<board>/platformio.ini`) and a board description (`boards/<name>.json`, field `extra_flags`). The mode in which Meshtastic prints its logs decides:

| Flags | Meaning | Verdict |
|---|---|---|
| `ARDUINO_USB_MODE=1` + `ARDUINO_USB_CDC_ON_BOOT=1` | logs on native USB-Serial/JTAG – the USB socket is wired to the ESP32-S3 | fits |
| `ARDUINO_USB_CDC_ON_BOOT=0` or the flag missing | logs on UART0 – via a USB-UART bridge or only on pins | does not fit |
| `ARDUINO_USB_MODE=0` + `ARDUINO_USB_CDC_ON_BOOT=1` | native USB in USB-OTG mode – different PID and reset | to be checked |

The `hwids` field in board descriptions is not reliable, because it is sometimes copied from a reference board. The Heltec V3 lists VID 303A there although it physically has a CP2102 bridge. The XIAO ESP32-S3 lists the Seeed VID (2886) although with Meshtastic it reports as 303A:1001.

## Board list

Based on Meshtastic firmware 2.8.x (variants and board descriptions from the firmware repository). The verdict comes from the flags. The final confirmation is the test from point 1.

### Tested with the Pico2W flasher

| Board | Result |
|---|---|
| Seeed XIAO ESP32-S3 | works (VID 303A PID 1001) |
| Heltec WiFi LoRa 32 V4 (V4.3) | works (VID 303A PID 1001) |

### Fits (native USB-Serial/JTAG)

| Maker | Boards |
|---|---|
| Heltec | WiFi LoRa 32 V4, V4 R8, Wireless Tracker (v1.0, v1.1, v2), Vision Master E213 / E290 / T190, RC32 |
| Seeed | XIAO ESP32-S3, E22P XIAO S3 Plus, Wio Tracker L2, Mesh Pager X2 |
| RAK | RAK3312, WisMesh Tap v2 |
| LILYGO | T-Beam S3 Core (Supreme), T-Beam 1W, T-Beam BPF, T3-S3 (v1 and e-paper), T-Deck, T-Deck Pro, T-LoRa Pager, T-Watch S3, T-Watch Ultra, T5 S3 e-paper, T-Connect Pro, T-ETH Elite, Mini e-paper S3 |
| CDEBYTE | EoRa-S3 |
| M5Stack | CoreS3, Cardputer ADV, Solar Node |
| Meshnology | W10, W12, W15 |
| Others | Axiometa Genesis Mini, BPI PicoW S3, PiComputer S3, Hackaday Communicator, Link32 S3, T-Energy-S3 E22, Visualizer HUB75, Dreamcatcher, unPhone, CrowPanel 5" e-paper, Lilka |

### Does not fit (logs on UART – USB-UART bridge or pins only)

| Maker | Boards |
|---|---|
| Heltec | WiFi LoRa 32 V3, Wireless Stick Lite V3, Wireless Paper (v1, v1.1), Capsule Sensor V3, Sensor Hub |
| Elecrow | ThinkNode G3, M2, M5, M7, M9, CrowPanel |
| Others | EByte ESP32-S3 (WROOM), CDEBYTE EoRa-Hub, SenseCAP Indicator (CH340), Makerfabs Nomad Terminal |

### To be checked (USB-OTG or different settings in different environments)

| Boards | Reason |
|---|---|
| Station G2, Station G3 | different USB modes in different build environments |
| Icarus, Mesh-Tab, DIY ESP32-S3 e-ink / OLED | USB-OTG (`ARDUINO_USB_MODE=0`) |
| ESP32-S3-Pico, Nibble (ESP32-S3-Zero), Nugget S3 (Lolin S3 Mini) | only `CDC_ON_BOOT` is set, the mode depends on the board description |

Have a board from the "to be checked" group or one not on the list? Connect it to the Pico and report the result (VID and PID from the `USB: device` line in the Pico events), and we will add it to the list.
