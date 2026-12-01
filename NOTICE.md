# Autorzy i licencje / Authors and licenses

**Pomysłodawca projektu:** Rafał Cichosz (rpc) – pomysł, wymagania, decyzje projektowe, testy na sprzęcie, publikacja.
**Kodowanie:** Claude Opus 5.5 (Anthropic) – kod programu Pico, skrypt `wyslij_firmware.py`, dokumentacja i schematy, na podstawie poleceń i testów pomysłodawcy.

Projekt jest wydany na licencji MIT (plik `LICENSE`). Właścicielem praw jest Rafał Cichosz (rpc).

**Project idea:** Rafał Cichosz (rpc) – idea, requirements, design decisions, hardware testing, publishing.
**Code:** Claude Opus 5.5 (Anthropic) – Pico program, `wyslij_firmware.py` script, documentation and schematics, written to the originator's instructions and tests.

Released under the MIT License (see `LICENSE`). Copyright holder: Rafał Cichosz (rpc).

## Kod osób trzecich / Third-party code

| Plik / File | Licencja / License | Autorzy / Authors |
| --- | --- | --- |
| `patches/hcd_rp2040.c`, `patches/rp2040_usb.c` (zmienione pliki TinyUSB / modified TinyUSB files) | MIT | Raspberry Pi (Trading) Ltd., Ha Thach (tinyusb.org) – nagłówki licencji zostają w plikach / license headers kept in the files |
| Obsługa POWMAN w `.ino`, wzorowana na pico-sdk `hardware_powman` / POWMAN code based on pico-sdk | BSD-3-Clause | Raspberry Pi (Trading) Ltd. |

Biblioteki używane przy kompilacji (arduino-pico, Adafruit TinyUSB, LittleFS i inne) nie są częścią repozytorium i mają własne licencje. / Libraries used for building are not part of this repository and keep their own licenses.

## Grafiki / Graphics

Schematy w `docs/` (`schemat_pico2w.svg`, `schemat_flash_spi.png`, `schemat_tps2552d_gp22.png`, `schemat_tps2553_gp22_10k.png`) to rysunki własne projektu – MIT. / The schematics in `docs/` are original drawings of this project – MIT.
