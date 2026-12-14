# Pico2W flasher 1.00

Pierwsze stabilne wydanie. Kod jest identyczny z kompilacją testową 0.97.w – zmieniony tylko numer wersji. Zmiany od ostatniego wydania na GitHubie (0.84): wersje 0.85–0.97, pełna lista w `CHANGELOG.md`, opis w `docs/pico2w_flasher_instrukcja_1.00.pdf`.

**Pliki:**
- `pico2w_flasher_1.00.uf2` – pierwsze wgranie kablem (BOOTSEL);
- `pico2w_flasher_1.00.bin` – aktualizacja przez sieć: `--pico-fw pico2w_flasher_1.00.bin`;
- `pico2w_flasher_1.00.elf` – do odczytu adresów z raportów po restarcie (`narzedzia/adres.py`).

Program Pico i skrypt `wyslij_firmware.py` w wersji 1.00 – używaj ich w parze.

## Najważniejsze od 0.84

- **Odporność na zanik zasilania w trakcie wgrywania węzła** – sprawdzona w każdym etapie (zapis programu, czekanie na start węzła, podwójny zanik); Pico dokańcza wgrywanie samo.
- **Ethernet dopracowany:** prędkość łącza AUTO / 100 / 10 Mb/s (na W5500 10 Mb/s to ok. połowa poboru prądu), uśpienie modułu w POWMAN, strażnik bramy z resetem modułu, opcja wyłączenia przerwania INT, łatka `LwipEthernet.cpp` z rdzenia 6.5.0.
- **Stabilność dwóch rdzeni:** wspólna blokada wszystkich systemów plików (wymaga `platform.local.txt`), osobne stosy rdzeni, przekazywanie zmian ustawień między rdzeniami, poprawka wycieku blokad TinyUSB przy restarcie hosta USB.
- **Diagnostyka po restarcie:** strażnik obu rdzeni (32 próbki, przerwanie, stos), zapis HardFault / panic(), data kompilacji przy każdym starcie, pliki `.elf` w wydaniu.
- **Zasoby:** najmniejszy wolny blok sterty (fragmentacja), zapas stosu, krótszy raport ZASOBY dla LoRa.
- **Pobieranie z internetu krokami** – strona i watchdog działają w trakcie; logi najpierw mailem przed odbiorem pakietu na flash wewnętrzny.
- **Strona:** skompresowana (gzip), przyciski wyszarzone w trakcie operacji na firmware, skrypt zawsze pod nazwą `wyslij_firmware.py`.
- **Skrypt:** odmowa starszego firmware przed wysyłaniem, usuwanie wybranego pakietu, tylko pełne nazwy opcji, suma SHA-256 wbudowanego skryptu.
- **Płytki-przejściówki z W5500:** v2.0 (prosta) i v3.1 (z TPS2553) – zdjęcia w README.

## Znane problemy

- HAT W5100S: rzadki restart z watchdoga w przerwaniu INT (Pico wraca samo po ok. 10 s); wymuszona prędkość łącza wymaga kabla skrosowanego przy wymuszonym porcie przełącznika; po nagrzaniu ok. 50 mA więcej. Na W5500 tych problemów nie ma.
- TPS2552D: w menu wybierz „impuls 3,3 V (stan wysoki)” (opis opcji wymienia tylko MOSFET).
- Eksperymentalne: port 4403, porty 4404+ i multicast w AP Pico.

## Kompilacja – co się zmieniło

- Nadal tylko rdzeń arduino-pico **6.3.2**.
- Nowa łatka `patches/LwipEthernet.cpp` (poprawki #3685 i #3616 z rdzenia 6.5.0).
- **`platform.local.txt` jest wymagany** (blokada LittleFS przez linker `--wrap`) – bez niego kompilacja celowo kończy się błędem.
- Obok `.ino` muszą leżeć `skrypt_py.h` i `strona_gz.h` w wersji 1.00.

## Aktualizacja z 0.84

`--pico-fw pico2w_flasher_1.00.bin` skryptem 0.84 albo kablem (`.uf2`). Ustawienia i zdarzenia zostają; pakiet węzła i logi na flashu wewnętrznym są usuwane (duży LittleFS formatowany) – pobierz logi wcześniej (wysyłkę logów mailem przed aktualizacją ma dopiero nowa wersja, a aktualizację z 0.84 obsługuje jeszcze stary program). Pakiety na zewnętrznym flashu zostają. Po aktualizacji pobierz skrypt 1.00 ze strony Pico. Klucz pakietów z serwera zmienia się przy każdej aktualizacji Pico (celowo) – przygotuj nowy zestaw `mtnod.txt`.

---

# Pico2W flasher 1.00 (English)

First stable release. The code is identical to test build 0.97.w – only the version number changed. Changes since the last GitHub release (0.84) are listed in `CHANGELOG.md` (Polish).

**Files:** `pico2w_flasher_1.00.uf2` (first install over USB), `pico2w_flasher_1.00.bin` (network update: `--pico-fw pico2w_flasher_1.00.bin`), `pico2w_flasher_1.00.elf` (address lookup for crash reports). Always use the Pico program and `wyslij_firmware.py` of the same version.

- Flashing survives a power loss at any stage (tested), the Pico resumes on its own.
- Ethernet: link speed AUTO / 100 / 10 Mb/s, module sleep in POWMAN, gateway watchdog with module reset, optional polling instead of the INT interrupt, `LwipEthernet.cpp` fix backported from core 6.5.0.
- Dual-core stability: one lock for all file systems (needs `platform.local.txt`), separate core stacks, TinyUSB spinlock leak fixed.
- Diagnostics after a restart: stall guard for both cores, HardFault / panic() record, build date at every start, `.elf` files in the release.
- Heap fragmentation and stack headroom in the resources report; stepwise internet downloads; gzip-compressed web page.

**Known issues:** rare watchdog restart on the WIZnet HAT W5100S (INT interrupt, self-recovering), forced link speed on the W5100S needs a crossover cable, W5100S draws ~50 mA more when warm; TPS2552D users pick the *3.3 V (high)* reset pulse; port 4403 and AP node features are experimental.

**Build:** arduino-pico core 6.3.2 only, patches from `patches/`, `platform.local.txt` required.

**Upgrading from 0.84:** settings and events are kept; the node package and logs on internal flash are erased; download the 1.00 script from the Pico web page afterwards and prepare a new server package set.

Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · License: MIT
