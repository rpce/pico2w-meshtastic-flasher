# Pico2W flasher – opiekun węzła Meshtastic (ESP32-S3)

**Aktualna wersja: 1.00** · Pomysłodawca projektu: Rafał Cichosz (rpc) · Kodowanie: Claude Opus 5.5 · Licencja: MIT

![Zestaw: zasilanie PoE, Pico 2 W na płytce z W5500 i węzeł Heltec V4](docs/zdjecia/zestaw_poe_pico_heltec_v4.jpg)

## Po co to jest?

Węzeł Meshtastic najlepiej działa wysoko – na maszcie, dachu albo kominie. Kłopot zaczyna się, gdy po aktualizacji przestanie działać albo trzeba go przeinstalować od zera: Meshtastic nie potrafi zdalnie zrobić pełnej instalacji (factory), więc zostaje drabina.

**Pico2W flasher** to mały sterownik-opiekun, który siedzi przy węźle i jest z nim połączony jednym kablem USB. Raspberry Pi Pico 2 W:

- trzyma u siebie firmware i konfigurację węzła – zawsze ma czym go naprawić;
- wgrywa węzeł przez USB, tak jak kabel z komputera, tylko zdalnie;
- zbiera logi węzła i własne zdarzenia, a w razie kłopotów wysyła je mailem;
- pilnuje, czy węzeł żyje, i sam próbuje go przywrócić.

**Najważniejsze:** zepsuty węzeł naprawiasz **przez sieć** – Ethernet, Wi-Fi albo własną sieć Wi-Fi Pico – i jednym przyciskiem *Wgraj* na pakiecie oznaczonym jako *pewny*. Komendy LoRa są dodatkiem na sytuacje awaryjne: zepsuty węzeł nie przekaże żadnej wiadomości LoRa, ale **inny** węzeł w zasięgu może wydać polecenie Pico (np. `WGRAJ_PEWNY:FULL`).

Działa ze **standardowym firmware Meshtastic** – niczego w węźle nie trzeba przerabiać.

### Jak to działa

```
 Internet / sieć domowa / VPN
            │  Ethernet (W5500, W5100S) albo Wi-Fi
            ▼
   ┌──────────────────┐   strona WWW, skrypt wyslij_firmware.py, maile
   │   Pico 2 W       │◄──────────────────────────────────────────────
   │ (pakiety, logi,  │
   │  strażnik węzła) │
   └────────┬─────────┘
            │  USB (dane + zasilanie węzła)
            ▼
   ┌──────────────────┐        LoRa         ┌──────────────────┐
   │ węzeł ESP32-S3   │◄───────────────────►│ inne węzły, Ty   │
   │ (Meshtastic)     │  komendy awaryjne   │ (kanał prywatny) │
   └──────────────────┘                     └──────────────────┘
```

### Co się dzieje, gdy coś pójdzie nie tak

| Sytuacja | Co robi Pico |
| --- | --- |
| Węzeł nie działa po aktualizacji | Wchodzisz na stronę Pico i wgrywasz pakiet *pewny* – węzeł wraca do sprawdzonej wersji. |
| Chcesz wrócić do poprzedniej wersji | *Wgraj* na pakiecie *pewnym* albo LoRa `WGRAJ_PEWNY:UPDATE` – ustawienia węzła zostają. |
| Nie ma internetu | Pico pracuje dalej lokalnie (logi, strażnik, strona); MQTT, maile i pobieranie ruszają same, gdy internet wróci. |
| Pico zgubiło sieć | Po 30 s włącza własną sieć Wi-Fi (AP) – poprawiasz ustawienia z telefonu pod masztem. |
| Zanik zasilania w trakcie wgrywania | Pico pamięta etap wgrywania i po powrocie zasilania dokańcza je samo (do 3 prób). |
| Węzeł zamilkł | Strażnik sprawdza węzeł przez API, restartuje USB, resetuje węzeł, na końcu odcina mu zasilanie na chwilę (GP22). |

## Co potrafi

- **Wgrywanie węzła przez sieć** skryptem `wyslij_firmware.py` albo ze strony: pełna instalacja (factory + OTA + LittleFS), aktualizacja bez utraty ustawień, samo OTA, sama konfiguracja (z kopii YAML albo `.cfg`).
- **Pakiety na Pico:** firmware i konfiguracja zostają na Pico, można je wgrać ponownie bez wysyłania; pakiet sprawdzony na węźle oznaczasz jako **pewny** (awaryjne firmware, także przez LoRa).
- **Bezpieczne wgrywanie:** każdy pakiet jest najpierw zapisany i sprawdzony na Pico (CRC, MD5), kontrola płytki (Pico nie wgra firmware innej płytki), ochrona przed cofnięciem wersji, dziennik etapów odporny na zanik zasilania.
- **Logi:** logi węzła (także wtedy, gdy aplikacja Meshtastic ich nie pokazuje), starty węzła, zdarzenia Pico z przyczyną każdego restartu; podgląd na stronie, pobieranie, maile (SMTP z TLS).
- **Strażnik węzła i samego Pico:** ratowanie USB bez restartu, strażnik rdzeni z zapisem miejsca zawieszenia, watchdog – Pico nie zostaje zawieszone na stałe.
- **Sieć:** Ethernet (W5500 albo HAT W5100S), Wi-Fi STA z zapasowym AP, własny AP; tryb `eth` (Ethernet główny, Wi-Fi zapasowe); prędkość łącza AUTO / 100 / 10 Mb/s.
- **Aktualizacje z własnego serwera:** podpisany `mtnod.txt` (HMAC-SHA256), SHA-256 każdego pakietu, zaszyfrowana konfiguracja.
- **Komendy LoRa** wyłącznie na prywatnym kanale z kluczem 256-bit; kilka Pico na jednym kanale (`@adres KOMENDA`).
- **Zdalna aktualizacja samego Pico** (OTA) z zachowaniem ustawień.
- **Dodatki:** pośrednik MQTT dla węzła na USB, węzły z Wi-Fi w AP Pico (przekaźnik MQTT, NTP, porty 4404+, multicast – eksperymentalne), tryb oszczędzania POWMAN, termostat na GP15, **bramka Modbus → Meshtastic** (np. licznik energii SDM120M albo czujniki pogodowe jako telemetria), zewnętrzny flash SPI (W25Q) na kilka pakietów i MB logów.

**Obsługiwane węzły:** ESP32-S3 z wbudowanym USB (303A:1001), np. Heltec V3/V4, XIAO ESP32-S3 (+ E22P).

Pełny opis: [docs/pico2w_flasher_instrukcja_1.00.pdf](docs/pico2w_flasher_instrukcja_1.00.pdf) · Bezpieczeństwo: [SECURITY.md](SECURITY.md) · Zmiany: [CHANGELOG.md](CHANGELOG.md)

## Sprzęt – od najprostszego

Nie musisz od razu lutować płytki. Zacznij od najprostszego wariantu i rozbudowuj, gdy będzie potrzeba.

| Poziom | Co potrzebujesz | Sieć | Uwagi |
| --- | --- | --- | --- |
| **1. Start** | Pico 2 W, krótki kabel USB, zasilacz 5 V | Wi-Fi (STA albo własny AP) | bez lutowania – z przejściówką USB-C OTG (zasilanie + dane) zasilasz Pico i węzeł z jednego zasilacza |
| **2. Ethernet „light”** | Pico 2 W + WIZnet Ethernet HAT (W5100S) | Ethernet | trzeba przylutować listwy goldpin; **nie lutuj pinu 40 (VBUS)** – HAT zasilany jest z 3V3 Pico |
| **3. Płytka z W5500** | płytka-przejściówka z gniazdem USB-C 5 V, moduł W5500, Pico 2 W | Ethernet, np. z rozdzielacza PoE | wersja prosta (dioda albo mostek) i wersja z kluczem **TPS2553** (strażnik odcina zasilanie węzła) |

Płytka v2.0 (prosta) i v3.1 (z TPS2553):

| v2.0 – Pico na płytce | v2.0 – spód z modułem W5500 |
| --- | --- |
| ![Płytka v2.0 z Pico 2 W](docs/zdjecia/plytka_v2.0_gora.jpg) | ![Płytka v2.0 od spodu z modułem W5500](docs/zdjecia/plytka_v2.0_spod_w5500.jpg) |

| v3.1 TPS2553 – Pico na płytce | v3.1 – spód z modułem W5500 | v3.1 – gniazda i moduł W5500 |
| --- | --- | --- |
| ![Płytka v3.1 z TPS2553](docs/zdjecia/plytka_v3.1_tps2553_gora.jpg) | ![Płytka v3.1 od spodu z modułem W5500](docs/zdjecia/plytka_v3.1_tps2553_spod_w5500.jpg) | ![Płytka v3.1: gniazda i moduł W5500](docs/zdjecia/plytka_v3.1_gniazda_i_modul_w5500.jpg) |

Na płytkach nie ma wariantu z zewnętrznym flashem ani z Modbusem – te moduły podłączasz przewodami (schemat niżej).

![Schemat podłączeń Pico 2 W](docs/schemat_pico2w.svg)

- **Zasilanie** 5 V, min. 2,4 A, do VSYS (pin 39) i GND (pin 38); VSYS z VBUS (pin 40) przez diodę, mostek albo wyłącznik TPS2552D / TPS2553.
- **Reset / odcięcie zasilania węzła:** GP22 (pin 29). W ustawieniach *Pin resetu węzła* wybierasz rodzaj impulsu:
  - **TPS2553** (EN aktywne stanem wysokim) → *impuls 0 V (stan niski)*;
  - **TPS2552D** (EN aktywne stanem niskim) → *impuls 3,3 V (stan wysoki)* – opis tej opcji w menu wymienia tylko MOSFET, ale to właściwy wybór dla TPS2552D.
- **Ethernet:** W5500-mini na GP8–GP13 (SPI1) albo HAT W5100S na GP16–GP21 (SPI0). Piny się nie pokrywają, więc złe ustawienie modułu niczego nie uszkodzi – Pico włączy wtedy awaryjnie Wi-Fi.
- **Opcjonalnie:** zewnętrzny flash SPI (W25Q64) na GP4–GP7, Modbus (konwerter TTL↔RS485) na GP0–GP2, termostat GP15, pobudka POWMAN GP14.
- **Adres MAC** Ethernetu pochodzi z numeru seryjnego Pico (moduły W5500 / W5100S nie mają własnego MAC). Po zmianie modułu Pico zachowuje ten sam MAC i ten sam adres z DHCP.

**Pobór prądu (pomiary autora, bez węzła):** Pico + W5500 + flash – łącze AUTO (100 Mb/s) ok. 100 mA, wymuszone 10 Mb/s ok. 44 mA; w uśpieniu POWMAN 20 mA. Na W5500 warto ustawić 10 Mb/s (po obu stronach kabla). W5100S przy 10 Mb/s nic nie oszczędza.

## Znane problemy w 1.00

- **HAT W5100S – rzadki restart z watchdoga.** Rdzeń sieciowy potrafi utknąć w obsłudze przerwania INT modułu (biblioteka lwIP rdzenia). Pico samo restartuje się po ok. 10 s; dane i wgrywanie są chronione (dziennik etapów). Przy częstych restartach można wyłączyć przerwanie INT (*Przerwanie INT Ethernetu: wyłączone*) – kosztem wolniejszej strony. Na W5500 problemu nie zaobserwowano. Poprawka w przygotowaniu.
- **HAT W5100S – wymuszona prędkość łącza.** W trybie ręcznym (10 / 100 Mb/s) W5100S wyłącza automatyczne dopasowanie par (auto-MDIX) – z przełącznikiem, który też ma wymuszony port, potrzebny jest kabel skrosowany. Bez łącza w 15 s Pico samo wraca do AUTO i zgłasza to przez LoRa.
- **HAT W5100S – pobór prądu.** Po nagrzaniu (dłuższa praca, ciepła obudowa, słońce) pobór może wzrosnąć o ok. 50 mA (np. z ~190 do ~240 mA razem z węzłem). To właściwość układu W5100S i jego obwodu na płytce HAT, a nie programu; działania sieci nie zmienia.
- **Eksperymentalne:** port węzła 4403 (aplikacja Meshtastic przez sieć – podgląd działa, zapis ustawień niestabilny), węzły z Wi-Fi w AP Pico (porty 4404+, multicast).

## Pliki

| Plik / folder | Opis |
| --- | --- |
| `pico2w_flasher_meshtastic/pico2w_flasher_meshtastic.ino` | program Pico 2 W (Arduino) |
| `pico2w_flasher_meshtastic/strona_gz.h`, `skrypt_py.h` | strona WWW i skrypt wkompilowane w program (generowane narzędziami) |
| `pico2w_flasher_meshtastic/platform.local.txt` | wymagane ustawienia kompilacji (blokada LittleFS, opcjonalne hooki) |
| `pico2w_flasher_meshtastic/narzedzia/` | narzędzia: `zrob_strone_h.py` / `zrob_skrypt_h.py` (strona i skrypt do `.h`), `zrob_drzewo.py` (drzewo wywołań), `kopia_build.py` (kopia kompilacji i pliki do wydania), `adres.py` (adresy z raportów po restarcie → funkcje, z plikiem `.elf`), `modbus_slave_test.py` (symulator czujnika Modbus RTU do testu), kopia `wyslij_firmware.py` |
| `pico2w_flasher_meshtastic/analiza/` | `DRZEWO.md` i `drzewo.html` – drzewo wywołań i mapa zmiennych wersji 1.00 (generowane przy kompilacji) |
| `wyslij_firmware.py` | skrypt na komputer: pakiety, wysyłka, wgrywanie, logi, ustawienia |
| `patches/` | łatki rdzenia arduino-pico 6.3.2 (TinyUSB, LwipEthernet) |
| `docs/` | instrukcja PDF, schematy, zdjęcia, projekty płytek |

Gotowe pliki są w zakładce [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases):

- `pico2w_flasher_1.00.uf2` – pierwsze wgranie kablem (BOOTSEL);
- `pico2w_flasher_1.00.bin` – aktualizacja przez sieć: `--pico-fw pico2w_flasher_1.00.bin`;
- `pico2w_flasher_1.00.elf` – do odczytu adresów z raportów po restarcie (`narzedzia/adres.py`).

Program Pico i skrypt mają zawsze ten sam numer wersji – używaj ich w parze. Skrypt w zgodnej wersji pobierzesz zawsze ze strony Pico.

## Szybki start

1. Przytrzymaj BOOTSEL, podłącz Pico do komputera i skopiuj `pico2w_flasher_1.00.uf2` na dysk RP2350.
2. Połącz się z siecią Wi-Fi **FlasherMeshtasticPico2W** (hasło `12345678`) i wejdź na `http://192.168.4.1`. Zaloguj się hasłem `MojeBezpieczneHaslo123` – Pico od razu wymusi nowe hasła strony i AP (min. 12 znaków).
3. Podłącz węzeł ESP32-S3 kablem USB do Pico.
4. Na węźle ustaw kanał komend jako **prywatny z kluczem 256-bit**.
5. Pobierz skrypt ze strony Pico i uruchom `python3 wyslij_firmware.py --help` (Windows: `py wyslij_firmware.py --help`). Skrypt sam tworzy środowisko `~/.pico_meshtastic_env` z biblioteką meshtastic.
6. Wyślij pierwszy pakiet i oznacz go jako *pewny*, gdy węzeł działa – od tej chwili masz czym go naprawić.

## Kompilacja

- Arduino IDE z pakietem płytek **Raspberry Pi Pico/RP2040/RP2350 (earlephilhower) w wersji 6.3.2**. Inne wersje nie są obsługiwane (6.4.0 nie linkuje projektu, na 6.5.0 każdy reset USB węzła resetuje Pico).
- Płytka: Raspberry Pi Pico 2 W; USB Stack: **Adafruit TinyUSB Host (native)**; Flash Size: **4MB (Sketch: 1MB, FS: 3MB)**.
- **Łatki rdzenia** z folderu `patches/` (opis w `patches/README.md`): TinyUSB (`tusb_config_rp2040.h`, `hcd_rp2040.c`, `rp2040_usb.c`) i `LwipEthernet.cpp`.
- **`platform.local.txt`** skopiuj do `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\` (Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/`). Bez linii z blokadą LittleFS kompilacja celowo kończy się błędem `undefined reference to __real_lfs_...`.
- Aktualizacja pakietu płytek kasuje łatki i `platform.local.txt` – po niej trzeba je skopiować ponownie.
- `skrypt_py.h` i `strona_gz.h` muszą leżeć obok `.ino` i mieć tę samą wersję (sprawdza to kompilator). Po zmianie strony albo skryptu uruchom `narzedzia/zrob_strone_h.py` / `narzedzia/zrob_skrypt_h.py`.
- Program musi mieć mniej niż **974 848 B** (ostatnie 64 KB obszaru programu to system plików na ustawienia i zdarzenia). Nie wgrywaj z opcją *Erase Flash: All*.

## Bezpieczeństwo – w skrócie

- Hasło strony nie idzie przez sieć – żądania strony i skryptu są podpisane (HMAC-SHA256) i chronione przed powtórzeniem; domyślne hasła trzeba zmienić przy pierwszym logowaniu.
- Komendy LoRa tylko na prywatnym kanale z kluczem 256-bit; komendy ryzykowne z potwierdzeniem, krytyczne można przemianować.
- Strona działa po HTTP – **nie przekierowuj portów 80 ani 4403 na routerze**, z zewnątrz łącz się przez VPN.
- **Nigdy nie publikuj** plików konfiguracji węzła (YAML / `.cfg`), wyników `meshtastic --info`, pakietów `.mtpk` ani logów – zawierają klucze prywatne i klucze kanałów.

Szczegóły: [SECURITY.md](SECURITY.md).

---

## English

**Current version: 1.00** · Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · License: MIT

### What is it for?

A Meshtastic node works best up high – on a mast, a roof or a chimney. The trouble starts when an update breaks it or it needs a full (factory) reinstall: Meshtastic cannot do that remotely, so you need a ladder.

**Pico2W flasher** is a small caretaker controller that sits next to the node, connected by a single USB cable. The Raspberry Pi Pico 2 W:

- keeps the node firmware and configuration locally, so it always has something to repair the node with;
- flashes the node over USB, exactly like a cable from a PC, only remotely;
- collects node logs and its own events, and e-mails them when something goes wrong;
- watches the node and tries to bring it back on its own.

A broken node is repaired **over the network** (Ethernet, Wi-Fi or the Pico's own access point) with one *Flash* click on a package marked as *sure* (known good). LoRa commands are an emergency extra: a broken node relays nothing, but **another** node in range can still command the Pico. Works with **stock Meshtastic firmware**.

### Main features

- Remote node flashing with the `wyslij_firmware.py` script or from the web page: full install (factory + OTA + LittleFS), app-only update, OTA only, configuration only (YAML or `.cfg` backup).
- Firmware packages stored on the Pico; a known-good package can be marked as *sure* and flashed again any time, also by a LoRa command.
- Safe flashing: every package is stored and verified on the Pico first (CRC, MD5), board check, anti-rollback, a stage log that resumes flashing after a power loss.
- Logs: node logs, node boot logs, Pico events with the reason of every restart; live view, download, e-mail (SMTP/TLS).
- Node watchdog and Pico self-protection: USB rescue without a restart, core stall guard that records where the code hung, hardware watchdog.
- Network: Ethernet (W5500 or WIZnet HAT W5100S), Wi-Fi STA with fallback AP, own AP; link speed AUTO / 100 / 10 Mb/s.
- Signed updates from your own server; LoRa commands only on a private channel with a 256-bit key; OTA update of the Pico itself.
- Extras: MQTT client proxy, Wi-Fi nodes in the Pico AP (experimental), POWMAN deep sleep, thermostat output, **Modbus → Meshtastic gateway** (e.g. an SDM120M energy meter or weather sensors as telemetry), external SPI flash.

### Hardware tiers

1. **Start:** Pico 2 W + USB cable + 5 V supply, Wi-Fi only – no soldering (with a USB-C OTG adapter one supply powers both the Pico and the node).
2. **Ethernet “light”:** Pico 2 W + WIZnet Ethernet HAT (W5100S); solder the headers but **leave pin 40 (VBUS) unconnected**.
3. **W5500 adapter board** (photos above): v2.0 simple, v3.1 with a TPS2553 switch that lets the watchdog power-cycle the node. TPS2553 → reset pulse *0 V (low)*; TPS2552D → *3.3 V (high)*.

The Ethernet MAC address is derived from the Pico serial number (W5500/W5100S have no MAC of their own), so swapping modules keeps the MAC and the DHCP address.

### Known issues in 1.00

- WIZnet HAT W5100S: rare watchdog restart (network core stuck in the INT pin interrupt of the core's lwIP layer); the Pico recovers by itself in ~10 s, flashing is protected by the stage log. Not seen on the W5500.
- W5100S with a forced link speed needs a crossover cable when the switch port is forced too (no auto-MDIX); the Pico falls back to AUTO after 15 s without a link.
- W5100S HAT draws ~50 mA more once warm – a hardware property, not the program.
- Experimental: TCP port 4403 (Meshtastic app over the network), Wi-Fi nodes in the Pico AP (ports 4404+, multicast).

### Build

Arduino IDE with the earlephilhower RP2040/RP2350 core **6.3.2** only, USB Stack *Adafruit TinyUSB Host (native)*, Flash Size *4MB (Sketch: 1MB, FS: 3MB)*, the core patches from `patches/` and `platform.local.txt` (LittleFS dual-core lock – the build fails on purpose without it). Precompiled `pico2w_flasher_1.00.uf2` / `.bin` / `.elf` are in [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases).

The web interface, LoRa commands and the PDF manual are in Polish for now; an English translation is planned. Never publish your node YAML/.cfg files, `meshtastic --info` output, `.mtpk` packages or logs (private keys, channel keys); do not forward ports 80/4403 – use a VPN.

---

Licencja: MIT. Schematy i zdjęcia w `docs/` są własne projektu (MIT). Kod osób trzecich: [NOTICE.md](NOTICE.md).
