# Pico2W flasher 1.10.a – polski i angielski

**Pierwsze wydanie w dwóch językach.** Program Pico, strona WWW i skrypt są teraz dostępne po polsku i po angielsku – jako dwa osobne komplety plików z tego samego kodu. Wybierasz język, pobierając odpowiednią binarkę (`_PL` albo `_EN`).

Wydanie zbiera wszystkie zmiany od 1.07.c: wgrywanie z telefonu, pełną instalację bez kasowania, blokadę konfiguracji, podpis HMAC i własny transport UDP dla logów. Pełna lista: [CHANGELOG.pl.md](CHANGELOG.pl.md).

## Najważniejsze od 1.07.c

- **Dwa języki** – binarki `_PL` i `_EN`, skrypty `wyslij_firmware.py` i `send_firmware.py`, komendy LoRa po angielsku w wersji EN (polskie działają dalej).
- **Wgraj plik z telefonu** – przycisk na stronie: program Pico, pakiet `.mtpk` albo zwykły plik Meshtastic (`firmware-*.bin`, `*.factory.bin`). Pakiet buduje przeglądarka, komputer nie jest potrzebny.
- **Pełna instalacja bez kasowania**, gdy tablica partycji węzła się zgadza – ustawienia, klucze i numer węzła zostają.
- **Ustawienia węzła zawsze w dobrej kolejności** – region i preset (`lora`) na samym końcu, po binarce. Po pełnym kasowaniu wraca stary numer węzła.
- **Blokada konfiguracji węzła** – zmiana ustawień spoza Pico jest cofana do kopii ustawień; przez LoRa tylko z kodem z aplikacji TOTP.
- **Logi do NAS bezpieczniej** – podpis HMAC wiadomości i opcjonalny własny transport UDP (broker MQTT nie musi być widoczny z internetu). Serwer na NAS: `proxy-mqtt-tcp-udp_1.1.zip` (opcjonalnie).
- **Lepsza współpraca z siecią:** arbiter gniazd TCP/UDP, zaległe linie logu po przerwie, przekaźnik MQTT dla węzłów w AP Pico, multicast.
- **Stabilniejszy odbiór z USB** – nowe łatki rdzenia (`cdc_host.c`, `rp2040_usb.c`): host wznawia odbiór po błędzie zamiast przestać.

## Jak zaktualizować

**Z 1.07 lub nowszej, przez sieć** – skryptem w wersji, którą ma teraz Pico, albo przyciskiem *Wgraj plik* na stronie:

```
python wyslij_firmware.py --pico-fw pico2w_flasher_1.10.a_PL.bin
```

Pico przyjmuje program tylko od skryptu swojej wersji. Po aktualizacji pobierz nowy skrypt ze strony Pico albo z tego wydania.

**Z 1.00 – 1.06:** najpierw **obowiązkowo 1.07.c** (wersja pośrednia – zmienia podział pamięci), dopiero potem 1.10.a.

**Przez kabel USB:** przytrzymaj BOOTSEL, podłącz Pico i skopiuj `pico2w_flasher_1.10.a_PL.uf2` (albo `_EN.uf2`) na dysk RP2350.

**Zmiana języka** to zwykła aktualizacja drugą binarką – ustawienia Pico zostają.

## Pliki

| Plik | Do czego |
|---|---|
| `pico2w_flasher_1.10.a_PL.uf2` / `_EN.uf2` | wgranie przez kabel (BOOTSEL) |
| `pico2w_flasher_1.10.a_PL.bin` / `_EN.bin` | aktualizacja przez sieć (`--pico-fw`) albo *Wgraj plik* |
| `pico2w_flasher_1.10.a_PL_elf.zip` / `_EN_elf.zip` | plik ELF do zgłoszeń błędów (`narzedzia/adres.py`) |
| `wyslij_firmware.py` / `send_firmware.py` | skrypt na komputer, wersja 1.10 – polski / angielski |
| `proxy-mqtt-tcp-udp_1.1.zip` | opcjonalnie: broker MQTT + odbiornik UDP na logi z Pico (Docker) |
| kod źródłowy | szkic `.ino`, strona WWW (`strona/`), narzędzia (`narzedzia/`) |

## Dla kompilujących

- Rdzeń **arduino-pico 6.3.2** + łatki z folderu `patches/` (nowe: `cdc_host.c`, `rp2040_usb.c`). `platform.local.txt` i `boards.local.txt` z `narzedzia/`.
- Flash Size: **„4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)”**.
- Język: `#define JEZYK_EN 0` / `1`, obie wersje naraz: `python narzedzia/kompiluj_pl_en.py`.
- Skrypt zmieniaj tylko w `narzedzia/skrypt_zrodlo.py` – oba pliki skryptu są generowane.

## Znane problemy

- Wersja PL ma prawie zerowy zapas miejsca (112 B) – nowe funkcje dopiero po nowym podziale pamięci Pico.
- Na niektórych zestawach część linii startu węzła ginie na USB (zwłaszcza XIAO za płytką z PD) – Pico nie liczy takich startów do alarmów. Zalecany jak najkrótszy kabel między Pico a węzłem.
- **Autonaprawa** – sprawdzona w testach (aktualizacje, pełne kasowanie węzła, przywracanie ustawień, strażnik wersji i ciszy). Niektóre rzadkie awarie (np. błąd radia, pętla restartów z błędu firmware) nie wystąpiły jeszcze w praktyce – jeśli się zdarzą, zdarzenia Pico pokażą, co zrobiło. Wgrywanie pakietu do węzła autonaprawa wykonuje tylko na poziomie ochrony MAX (świadomy wybór).
- Port 4403 (bez uwierzytelniania) – eksperymentalny: podgląd węzła działa, zapis ustawień z aplikacji bywa niestabilny; włączaj go tylko na czas, w LAN albo przez VPN. Węzły w AP Pico (przekaźnik MQTT, NTP, multicast) przetestowane, działają.
- Przetestowane na XIAO ESP32-S3 i Heltec V4.3. Inne ESP32-S3 z natywnym USB powinny działać; płytki z osobnym układem USB-UART – nie.

## Zgłaszanie błędów

Podaj wersję z datą kompilacji (nagłówek strony) i dołącz pobrane „Zdarzenia Pico”. Przed wysłaniem usuń prywatne dane: ID Pico, sól, e-mail, adresy MAC, nazwy sieci.

---

# Pico2W flasher 1.10.a – Polish and English

**The first release in two languages.** The Pico program, web page and script are now available in Polish and in English – as two separate file sets built from the same code. You choose the language by downloading the matching binary (`_PL` or `_EN`).

This release collects all changes since 1.07.c: uploads from a phone, full install without erasing, configuration lock, HMAC signature and own UDP transport for logs. Full list: [CHANGELOG.md](CHANGELOG.md).

## Highlights since 1.07.c

- **Two languages** – `_PL` and `_EN` binaries, `send_firmware.py` and `wyslij_firmware.py` scripts, English LoRa commands in the EN build (Polish ones still work).
- **Upload a file from your phone** – a button on the page: Pico program, `.mtpk` package or a plain Meshtastic file (`firmware-*.bin`, `*.factory.bin`). The browser builds the package, no computer needed.
- **Full install without erasing** when the node's partition table matches – settings, keys and node number stay.
- **Node settings always in the right order** – region and preset (`lora`) at the very end, after the binary. After a full erase the old node number comes back.
- **Node configuration lock** – settings changes made outside the Pico are reverted to the settings backup; over LoRa only with a code from a TOTP app.
- **Safer logs to your NAS** – HMAC message signature and an optional own UDP transport (the MQTT broker does not have to be reachable from the internet). NAS server: `proxy-mqtt-tcp-udp_1.1.zip` (optional).
- **Better networking:** TCP/UDP socket arbiter, catch-up log lines after a break, MQTT relay for nodes in the Pico AP, multicast.
- **More stable USB reception** – new core patches (`cdc_host.c`, `rp2040_usb.c`): the host resumes receiving after an error instead of stopping.

## How to update

**From 1.07 or newer, over the network** – with the script of the version the Pico runs now, or with the *Upload file* button on the page:

```
python send_firmware.py --pico-fw pico2w_flasher_1.10.a_EN.bin
```

The Pico accepts a program only from the script of its own version. After the update download the new script from the Pico page or from this release.

**From 1.00 – 1.06:** first **1.07.c is mandatory** (intermediate release – it changes the memory layout), then 1.10.a.

**Over a USB cable:** hold BOOTSEL, plug in the Pico and copy `pico2w_flasher_1.10.a_EN.uf2` (or `_PL.uf2`) to the RP2350 drive.

**Switching the language** is a normal update with the other binary – the Pico settings stay.

## Files

| File | Purpose |
|---|---|
| `pico2w_flasher_1.10.a_EN.uf2` / `_PL.uf2` | install over a cable (BOOTSEL) |
| `pico2w_flasher_1.10.a_EN.bin` / `_PL.bin` | update over the network (`--pico-fw`) or *Upload file* |
| `pico2w_flasher_1.10.a_EN_elf.zip` / `_PL_elf.zip` | ELF file for bug reports (`narzedzia/adres.py`) |
| `send_firmware.py` / `wyslij_firmware.py` | PC script, version 1.10 – English / Polish |
| `proxy-mqtt-tcp-udp_1.1.zip` | optional: MQTT broker + UDP receiver for Pico logs (Docker) |
| source code | `.ino` sketch, web page (`strona/`), tools (`narzedzia/`) |

## For people compiling

- Core **arduino-pico 6.3.2** + patches from the `patches/` folder (new: `cdc_host.c`, `rp2040_usb.c`). `platform.local.txt` and `boards.local.txt` from `narzedzia/`.
- Flash Size: **"4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)"**.
- Language: `#define JEZYK_EN 0` / `1`, both builds at once: `python narzedzia/kompiluj_pl_en.py`.
- Change the script only in `narzedzia/skrypt_zrodlo.py` – both script files are generated.
- Code comments are in Polish.

## Known issues

- The PL build has almost no room left (112 B) – new features only after a new Pico memory layout.
- On some setups part of the node boot log is lost on USB (especially a XIAO behind a board with USB PD) – the Pico does not count such boots towards alarms. Use the shortest possible cable between the Pico and the node.
- **Auto-repair** – tested (updates, full node erase, settings restore, version and silence guards). Some rare failures (e.g. a radio error, a restart loop caused by a firmware bug) have not happened in practice yet – if they do, the Pico events show what it did. Auto-repair flashes a package to the node only at protection level MAX (a deliberate choice).
- Port 4403 (no authentication) – experimental: viewing the node works, writing settings from the app is unreliable; enable it only when needed, on the LAN or over a VPN. Nodes in the Pico AP (MQTT relay, NTP, multicast) were tested and work.
- Tested on XIAO ESP32-S3 and Heltec V4.3. Other ESP32-S3 boards with native USB should work; boards with a separate USB-UART chip do not.

## Reporting bugs

Give the version with the build date (page header) and attach the downloaded "Pico events". Before sending remove private data: Pico ID, salt, e-mail, MAC addresses, network names.
