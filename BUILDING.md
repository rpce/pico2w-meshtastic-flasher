# Building – for the curious

🇵🇱 [Wersja polska](KOMPILACJA.md)

Ready binaries are in [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases) – to simply use the Pico **you don't need to compile anything**. This page is for those who want to build the program themselves or change something in it.

## What you need

- Arduino IDE with the **Raspberry Pi Pico/RP2040/RP2350 (earlephilhower) core version 6.3.2**. Other versions are not supported.
- The **core patches** from `patches/` (see [patches/README.md](patches/README.md)): TinyUSB (among others no receive dropouts after a node reset), WiFiServer, lwIP_w5500, LwipEthernet.
- Copy **`platform.local.txt`** and **`boards.local.txt`** from `pico2w_flasher_meshtastic/narzedzia/` to `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\` (Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/`). Without the LittleFS lock from `platform.local.txt` the build fails on purpose with `undefined reference to __real_lfs_...`.
- Node.js is recommended – it checks the web page syntax during the build.

## Arduino IDE settings

- Board: **Raspberry Pi Pico 2 W**
- USB Stack: **Adafruit TinyUSB Host (native)**
- Flash Size: **4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)**
- CPU 150 MHz, IP Stack "IPv4 Only", Optimize "Small (-Os)"

## Good to know

- Updating the core package deletes the patches and the `*.local.txt` files – copy them again afterwards.
- The web page (`strona/` folder) and the script are packed into `strona_gz.h` and `skrypt_py.h` on every build by `narzedzia/zrob_zasoby.py` (a hook from `platform.local.txt`). Both files are in the repository, from the same version – they must sit next to the `.ino`, the build fails without them.
- The `analiza/` folder (DRZEWO.md, drzewo.html, zasoby.log, TLUMACZENIE.md) holds reports generated during the build.
- The **language** is chosen by `#define JEZYK_EN 0` (Polish) / `1` (English) in the `.ino`. `python narzedzia/kompiluj_pl_en.py` builds both at once.
- The **script** is generated from `narzedzia/skrypt_zrodlo.py` into `wyslij_firmware.py` and `send_firmware.py` during the build. Make changes in the source, not in the generated files.
- The program must fit in **1,040,384 B** – a post-build hook checks the size and the margin. Don't flash with *Erase Flash: All*.
- Code comments are in Polish.

More: the *Installing the Pico program* chapter of the [PDF manual](docs/pico2w_flasher_manual_1.10_en.pdf).
