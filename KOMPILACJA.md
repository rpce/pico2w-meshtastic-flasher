# Kompilacja – dla chętnych

🇬🇧 [English version](BUILDING.md)

Gotowe binarki są w zakładce [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases) – do zwykłego używania Pico **nie musisz niczego kompilować**. Ten opis jest dla tych, którzy chcą zbudować program sami albo coś w nim zmienić.

## Co potrzebujesz

- Arduino IDE z pakietem płytek **Raspberry Pi Pico/RP2040/RP2350 (earlephilhower) w wersji 6.3.2**. Inne wersje nie są obsługiwane.
- **Łatki rdzenia** z folderu `patches/` (opis w [patches/README.md](patches/README.md)): TinyUSB (m.in. brak zaników odbioru po resecie węzła), WiFiServer, lwIP_w5500, LwipEthernet.
- **`platform.local.txt`** i **`boards.local.txt`** z folderu `pico2w_flasher_meshtastic/narzedzia/` skopiuj do `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\` (Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/`). Bez blokady LittleFS z `platform.local.txt` kompilacja celowo kończy się błędem `undefined reference to __real_lfs_...`.
- Zalecany Node.js – sprawdza składnię strony przy kompilacji.

## Ustawienia w Arduino IDE

- Płytka: **Raspberry Pi Pico 2 W**
- USB Stack: **Adafruit TinyUSB Host (native)**
- Flash Size: **4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)**
- CPU 150 MHz, IP Stack „IPv4 Only”, Optimize „Small (-Os)”

## Dobrze wiedzieć

- Aktualizacja pakietu płytek kasuje łatki i pliki `*.local.txt` – po niej trzeba je skopiować ponownie.
- Strona WWW (folder `strona/`) i skrypt są przy każdej kompilacji pakowane do `strona_gz.h` i `skrypt_py.h` przez `narzedzia/zrob_zasoby.py` (hook z `platform.local.txt`). Oba pliki są w repozytorium z tej samej wersji – muszą leżeć obok `.ino`, bez nich kompilacja się nie uda.
- Folder `analiza/` (DRZEWO.md, drzewo.html, zasoby.log, TLUMACZENIE.md) to raporty generowane przy kompilacji.
- **Język** wybiera linia `#define JEZYK_EN 0` (polski) / `1` (angielski) w `.ino`. Obie wersje naraz buduje `python narzedzia/kompiluj_pl_en.py`.
- **Skrypt** powstaje z `narzedzia/skrypt_zrodlo.py` – z niego przy kompilacji generowane są `wyslij_firmware.py` i `send_firmware.py`. Zmiany rób w źródle, nie w wygenerowanych plikach.
- Program musi zmieścić się w **1 040 384 B** – rozmiar i zapas sprawdza hook po kompilacji. Nie wgrywaj z opcją *Erase Flash: All*.
- Komentarze w kodzie źródłowym są po polsku.

Więcej: rozdział *Instalacja programu Pico* w [instrukcji PDF](docs/pico2w_flasher_instrukcja_1.10.pdf).
