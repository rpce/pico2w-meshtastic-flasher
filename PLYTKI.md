# Płytki ESP32-S3 – które pasują do Pico2W flashera

[English](BOARDS.md) · wersja 1.10

> **Przetestowane na sprzęcie: Seeed XIAO ESP32-S3 i Heltec WiFi LoRa 32 V4.3.** Pozostałe płytki z grupy „pasuje” powinny działać według opisu w firmware Meshtastic (ten sam VID i PID), ale nie były sprawdzane. **Nie pasują** płytki z własnym portem szeregowym (osobny układ USB-UART). Kabel USB między Pico a węzłem – jak najkrótszy. Przetestowany rozdzielacz USB-C z zasilaniem PD (oba warianty: USB-C i USB-A) – zdjęcia w README.

Pico2W flasher obsługuje węzły Meshtastic na **ESP32-S3 z natywnym USB** (wbudowany w układ blok USB-Serial/JTAG).
Pico łączy się z węzłem jako host USB i korzysta z tego bloku do odbioru logów, resetu, wejścia w bootloader
i wgrywania firmware.

Płytki, na których gniazdo USB prowadzi do **mostka USB-UART** (CP2102, CH340/CH9102, FTDI), **nie są obsługiwane**.
Mają inny sterownik po stronie hosta, inną sekwencję resetu i inną prędkość transmisji. Nie są też obsługiwane
płytki na zwykłym ESP32 (bez „S3”), np. T-Beam v1.x czy starsze LoRa32.

## Jak sprawdzić płytkę

**1. Najpewniej: podłącz płytkę do Pico.** W zdarzeniach Pico (strona Pico → „Pobierz zdarzenia Pico” albo podgląd)
pojawi się linia:

```
[PICO] USB: urzadzenie VID=303A PID=1001
```

- `VID=303A PID=1001` – natywne USB-Serial/JTAG ESP32-S3: **pasuje**.
- `VID=10C4` (CP210x), `VID=1A86` (CH340/CH9102), `VID=0403` (FTDI) – mostek USB-UART: **nie pasuje**.
- `VID=303A` z innym PID – natywne USB w trybie USB-OTG (TinyUSB w ESP32): **do sprawdzenia**.

Uwaga: ESP32-C3 i C6 też zgłaszają się jako `303A:1001`. Pico rozpoznaje układ po odpowiedzi bootloadera i odmawia wgrywania na inny niż ESP32-S3 (komunikat w zdarzeniach).

**2. Na komputerze.** W Menedżerze urządzeń Windows (właściwości portu COM → Szczegóły → Identyfikatory sprzętu)
albo poleceniem `lsusb` w Linuksie widać ten sam VID i PID.

**3. Przed zakupem: flagi w firmware Meshtastic.** Każda płytka ma w repozytorium firmware swój wariant
(`variants/esp32s3/<płytka>/platformio.ini`) i opis płytki (`boards/<nazwa>.json`, pole `extra_flags`).
Rozstrzyga tryb, w jakim Meshtastic wypisuje logi:

| Flagi | Znaczenie | Ocena |
|---|---|---|
| `ARDUINO_USB_MODE=1` + `ARDUINO_USB_CDC_ON_BOOT=1` | logi na natywnym USB-Serial/JTAG – gniazdo USB podłączone do ESP32-S3 | pasuje |
| `ARDUINO_USB_CDC_ON_BOOT=0` albo brak tej flagi | logi na UART0 – przez mostek USB-UART albo tylko na pinach | nie pasuje |
| `ARDUINO_USB_MODE=0` + `ARDUINO_USB_CDC_ON_BOOT=1` | natywne USB w trybie USB-OTG – inny PID i inny reset | do sprawdzenia |

Pole `hwids` w opisach płytek nie jest wiarygodne, bo bywa przepisane z płytki wzorcowej. Heltec V3 ma tam
VID 303A, choć fizycznie ma mostek CP2102. XIAO ESP32-S3 ma tam VID Seeed (2886), choć z Meshtastic zgłasza się
jako 303A:1001.

## Lista płytek

Stan według firmware Meshtastic 2.8.x (warianty i opisy płytek z repozytorium firmware). Ocena wynika z flag.
Ostateczne potwierdzenie to test z punktu 1.

### Sprawdzone z Pico2W flasherem

| Płytka | Wynik |
|---|---|
| Seeed XIAO ESP32-S3 | działa (VID 303A PID 1001) |
| Heltec WiFi LoRa 32 V4 (V4.3) | działa (VID 303A PID 1001) |

### Pasuje (natywne USB-Serial/JTAG)

| Producent | Płytki |
|---|---|
| Heltec | WiFi LoRa 32 V4, V4 R8, Wireless Tracker (v1.0, v1.1, v2), Vision Master E213 / E290 / T190, RC32 |
| Seeed | XIAO ESP32-S3, E22P XIAO S3 Plus, Wio Tracker L2, Mesh Pager X2 |
| RAK | RAK3312, WisMesh Tap v2 |
| LILYGO | T-Beam S3 Core (Supreme), T-Beam 1W, T-Beam BPF, T3-S3 (v1 i e-paper), T-Deck, T-Deck Pro, T-LoRa Pager, T-Watch S3, T-Watch Ultra, T5 S3 e-paper, T-Connect Pro, T-ETH Elite, Mini e-paper S3 |
| CDEBYTE | EoRa-S3 |
| M5Stack | CoreS3, Cardputer ADV, Solar Node |
| Meshnology | W10, W12, W15 |
| Inne | Axiometa Genesis Mini, BPI PicoW S3, PiComputer S3, Hackaday Communicator, Link32 S3, T-Energy-S3 E22, Visualizer HUB75, Dreamcatcher, unPhone, CrowPanel 5" e-paper, Lilka |

### Nie pasuje (logi na UART – mostek USB-UART albo same piny)

| Producent | Płytki |
|---|---|
| Heltec | WiFi LoRa 32 V3, Wireless Stick Lite V3, Wireless Paper (v1, v1.1), Capsule Sensor V3, Sensor Hub |
| Elecrow | ThinkNode G3, M2, M5, M7, M9, CrowPanel |
| Inne | EByte ESP32-S3 (WROOM), CDEBYTE EoRa-Hub, SenseCAP Indicator (CH340), Makerfabs Nomad Terminal |

### Do sprawdzenia (USB-OTG albo różne ustawienia w różnych środowiskach)

| Płytki | Powód |
|---|---|
| Station G2, Station G3 | różne tryby USB w różnych środowiskach kompilacji |
| Icarus, Mesh-Tab, DIY ESP32-S3 e-ink / OLED | USB-OTG (`ARDUINO_USB_MODE=0`) |
| ESP32-S3-Pico, Nibble (ESP32-S3-Zero), Nugget S3 (Lolin S3 Mini) | jest tylko `CDC_ON_BOOT`, tryb zależy od opisu płytki |

Masz płytkę z grupy „do sprawdzenia” albo spoza listy? Podłącz ją do Pico i zgłoś wynik (VID i PID z linii
`USB: urzadzenie` w zdarzeniach Pico), a dopiszemy ją do listy.
