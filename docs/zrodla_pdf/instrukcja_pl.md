
<div class="okladka">

# Pico2W flasher – instrukcja

**Wersja 1.10.a** · 1 stycznia 2027 · Pomysłodawca projektu: Rafał Cichosz (rpc) · Kodowanie: Claude Opus 5.5 · Licencja MIT

Zdalny opiekun węzła Meshtastic na Raspberry Pi Pico 2 W: wgrywanie firmware i konfiguracji przez USB, zbieranie logów, autonaprawa i kopia ustawień węzła – obsługiwane przez sieć albo LoRa.

![Strona Pico 1.10 – kafelki stanu, wiersze Węzeł i Naprawy](../Zdjecia/strona_pl_glowna.png)

</div>

## Spis treści

1. Po co to jest i jak działa
2. Co nowego w 1.10
3. Sprzęt i połączenia
4. Instalacja programu Pico
5. Pierwsze uruchomienie
6. Strona WWW
7. Wgrywanie firmware węzła
8. Skrypt na komputer
9. Aktualizacja z własnego serwera
10. Komendy LoRa i raporty
11. Sieć i dostęp
12. Logi, czas i pamięć Pico
13. Hasło, sól, piasek i identyfikator Pico
14. Codzienna obsługa
15. Opcje: POWMAN, termostat, Modbus
16. Autonaprawa i ochrona ustawień
17. Logi węzła do NAS (MQTT i UDP)
18. Płytki ESP32-S3
19. Bezpieczeństwo
20. Znane problemy i co zrobić

Dodatki: A. Komendy LoRa – pełna lista · B. Skrypt – wszystkie opcje · C. Przykłady użycia

## 1. Po co to jest i jak działa

Węzeł Meshtastic najlepiej działa wysoko – na maszcie, dachu albo kominie. Kłopot zaczyna się, gdy po aktualizacji przestanie działać albo trzeba go przeinstalować od zera: Meshtastic nie potrafi zdalnie zrobić pełnej instalacji (factory), więc zostaje drabina.

**Pico2W flasher** to mały sterownik-opiekun, który siedzi przy węźle i jest z nim połączony jednym krótkim kablem USB. Raspberry Pi Pico 2 W trzyma u siebie firmware i konfigurację węzła, wgrywa je przez USB tak jak kabel z komputera (tylko zdalnie), zbiera logi i pilnuje, czy węzeł żyje.

**Najważniejsze:** zepsuty węzeł naprawiasz **przez sieć** (Ethernet, Wi-Fi albo własna sieć Wi-Fi Pico) jednym przyciskiem *Wgraj* na pakiecie oznaczonym jako *pewny* – albo wgrywasz plik prosto z telefonu. Komendy LoRa są dodatkiem awaryjnym: zepsuty węzeł nie przekaże żadnej wiadomości, ale **inny** węzeł w zasięgu może wydać polecenie Pico. Działa ze standardowym firmware Meshtastic.

```
  Internet / sieć domowa / VPN
             │ Ethernet (W5500, W5100S) albo Wi-Fi
             ▼
    ┌──────────────────┐   strona WWW, skrypt, maile, logi do NAS
    │   Pico 2 W       │
    │ pakiety, logi,   │
    │ strażnicy węzła  │
    └────────┬─────────┘
             │ USB (dane + zasilanie węzła) – jak najkrótszy kabel
             ▼
    ┌──────────────────┐     LoRa      ┌──────────────────┐
    │ węzeł ESP32-S3   │◄─────────────►│ inne węzły       │
    │ (Meshtastic)     │ komendy awar. │ (kanał prywatny) │
    └──────────────────┘               └──────────────────┘
```

| Sytuacja | Co robi Pico |
|---|---|
| Węzeł nie działa po aktualizacji | wgrywasz ze strony pakiet *pewny* – węzeł wraca do sprawdzonej wersji |
| Zawieszone OTA z telefonu | strażnik wersji po 30 min przywraca program z pakietu |
| Węzeł zamilkł | strażnik: pytanie API, restart USB, reset węzła, na końcu odcięcie zasilania (GP22) |
| Ktoś zmienił ustawienia węzła | porównanie z kopią co godzinę; zmianę bez Twojej zgody cofa |
| Brak internetu | Pico pracuje lokalnie; maile, logi i pobieranie ruszają same po powrocie sieci |
| Pico zgubiło sieć | po 30 s własny AP – poprawiasz ustawienia z telefonu |
| Zanik zasilania przy wgrywaniu | dziennik etapów – Pico dokańcza wgrywanie samo |

**Wersje:** program Pico i skrypt na komputer mają zawsze ten sam numer (teraz 1.10). Litera po numerze (1.10.a) to kompilacja z poprawkami – zgodność sprawdzana jest po samym numerze. Używaj programu i skryptu w parze; skrypt w zgodnej wersji pobierzesz zawsze ze strony Pico.

## 2. Co nowego w 1.10

- **Dwa języki.** Program Pico, strona, komendy LoRa i skrypt są po polsku albo po angielsku – jako dwie binarki (`_PL`, `_EN`) z jednego kodu. Skrypty: `wyslij_firmware.py` (PL) i `send_firmware.py` (EN). Zmiana języka to zwykła aktualizacja drugą binarką – ustawienia zostają.
- **Wgraj plik z telefonu** – przycisk na stronie przyjmuje program Pico, pakiet `.mtpk` albo zwykły plik Meshtastic (`firmware-*.bin`, `*.factory.bin`).
- **Pełna instalacja bez kasowania**, gdy tablica partycji węzła się zgadza – ustawienia, klucze i numer węzła zostają.
- **Ustawienia węzła zawsze w dobrej kolejności** – region i preset (`lora`) na końcu. Po pełnym kasowaniu wraca stary numer węzła.
- **Blokada konfiguracji** z kodami TOTP przez LoRa.
- **Logi do NAS** przez MQTT albo własny UDP, z podpisem HMAC.
- **Arbiter gniazd sieciowych**, przekaźnik MQTT dla węzłów w AP Pico, multicast.
- **Stabilniejszy odbiór z USB** dzięki nowym łatkom rdzenia.

Pełna lista zmian: `CHANGELOG.pl.md`.

**Aktualizacja:** z 1.07 lub nowszej – zwykła aktualizacja (skrypt w wersji, którą ma teraz Pico, albo *Wgraj plik*). Z 1.00–1.06 – **najpierw obowiązkowo 1.07.c** (zmienia podział pamięci Pico), dopiero potem 1.10.a.

## 3. Sprzęt i połączenia

### Poziomy sprzętu – od najprostszego

| Poziom | Co potrzebujesz | Sieć | Uwagi |
|---|---|---|---|
| 1. Start | Pico 2 W, krótki kabel USB, zasilacz 5 V | Wi-Fi (STA albo własny AP) | bez lutowania – przejściówka USB-C OTG z gniazdem zasilania PD zasila Pico i węzeł z jednego zasilacza |
| 2. Ethernet „light” | Pico 2 W + WIZnet Ethernet HAT (W5100S) | Ethernet | trzeba przylutować listwy; pinu 40 (VBUS) nie lutuj – HAT zasilany z 3V3 Pico |
| 3. Płytka z W5500 | płytka-przejściówka z gniazdem USB-C 5 V, moduł W5500, Pico 2 W | Ethernet, np. z rozdzielacza PoE | v2.0: dioda 1N5822 albo mostek; v3.1: klucz TPS2553 – strażnik może odciąć zasilanie węzła |

![Zestaw: rozdzielacz PoE, Pico 2 W na płytce v3.1 i węzeł Heltec V4](../Zdjecia/zestaw_poe_pico_heltec_v4.jpg)

Podstawki do druku 3D pod obie płytki (pliki STL w `docs/podstawki_pico2w.zip`):

<div class="dwa">

![Podstawka v2.0](../Zdjecia/podstawka_v2.0_3d.png)
![Podstawka v3.1 TPS](../Zdjecia/podstawka_v3.1_tps_3d.png)

</div>

Złożone zestawy na podstawkach:

<div class="dwa">

![v2.0 na podstawce](../Zdjecia/zestaw_v2.0_podstawka_gora.jpg)
![v3.1 TPS na podstawce](../Zdjecia/zestaw_v3.1_tps_podstawka_1.jpg)

</div>

<div class="dwa">

![v2.0 od przodu](../Zdjecia/plytka_v2.0_przod.jpg)
![v2.0 – gniazdo USB-C 5 V i dioda](../Zdjecia/plytka_v2.0_usb_c.jpg)

</div>

Projekty płytek (KiCad) są w folderze `docs/` repozytorium. Zewnętrzny flash i Modbus podłączasz przewodami według schematu.

### Przejściówka USB-C z zasilaniem PD (poziom 1 – bez lutowania)

Najprostszy zestaw: Pico i węzeł zasilane z jednego zasilacza przez rozdzielacz USB-C z gniazdem **PD 100 W**. Przejściówka łączy Pico z węzłem liniami danych, a zasilanie z gniazda PD dochodzi do obu – na pinach 39/40 Pico nic nie lutujesz. To nie jest zwykła przejściówka OTG: bez gniazda PD węzeł musiałby brać prąd przez Pico.

**Przetestowano oba warianty** (ten sam korpus, napisy „USB 3.2 10Gbps” i „PD 100W”; w sklepie kod X0023INEKD, producent Shenzhen Jinghao Zhongbiao Zhubao Co., Ltd; na opakowaniu „OTG USB Adapter”):

<div class="trzy">

![Wariant z gniazdem USB-C + PD](../Zdjecia/przejsciowka_pd_usbc.jpg)
![Wariant z gniazdem USB-A + PD](../Zdjecia/przejsciowka_pd_usba.jpg)
![Opakowanie](../Zdjecia/przejsciowka_pd_opakowanie.jpg)

</div>

Zasilacz USB-C PD musi dawać **5 V** i odpowiedni prąd (zwykle 3 A przy 5 V). Kable między przejściówką, Pico i węzłem – jak najkrótsze.

### Zasilanie i kabel do węzła

- **Zasilanie 5 V – nie niżej** (z diodą Schottky'ego ok. 5,2 V, bo dioda zabiera ok. 0,4 V), min. 2,4 A, do VSYS (pin 39) i GND (pin 38); VSYS z VBUS (pin 40) przez diodę, mostek albo wyłącznik TPS2552D / TPS2553. Gdy węzeł jest zasilany kablem USB z Pico, dostaje napięcie zasilacza pomniejszone o diodę i spadek na kablu – przy napięciu poniżej ok. 4,6 V węzeł potrafi się restartować, a Pico zgłasza to w zdarzeniach.
- **Osobne zasilanie:** Pico i węzeł można też zasilać oddzielnie (każde z własnego 5 V). Wtedy **na pin 40 (VBUS) nie podawaj zasilania**: bez diody i mostka między pinami 39 a 40, a w kablu USB najlepiej tylko D+, D− i GND (żyła VBUS odłączona), żeby zasilanie węzła nie wracało do Pico. Masa zostaje wspólna przez kabel.
- **Kabel USB między Pico a węzłem – jak najkrótszy** (najlepiej kilka–kilkanaście centymetrów, bez przedłużaczy i rozgałęźników). Spadek napięcia rośnie z długością kabla: im dłuższy i cieńszy, tym większy – orientacyjnie ok. 0,1–0,2 V na 20 cm przy szczytowym poborze węzła (ok. 1 A przy nadawaniu), zależnie od przekroju żył i jakości złącz. Za duży spadek to restarty węzła przy nadawaniu i zgubione dane na USB – w logu brakuje linii.
- Kondensator 470 µF (min. 10 V) między +5 V a GND przy Pico – zalecany, gdy zasilacz jest daleko lub słaby albo w zdarzeniach pojawia się BROWNOUT.

![Schemat podłączeń Pico 2 W](../schemat_pico2w.png)

### Wykorzystane piny

| GPIO (pin) | Funkcja |
|---|---|
| GP22 (29) | wyjście: reset węzła – moduł z tranzystorem/MOSFET albo wejście EN układu TPS2552D/TPS2553; w ustawieniach impuls 3,3 V, 0 V albo **wyłączony** |
| GP14 (19) | wejście: pobudka ze snu POWMAN (stan wysoki z wolnego GPIO węzła przez 1 kΩ, 4,7 kΩ do GND) |
| GP15 (20) | wyjście termostatu (przez MOSFET albo moduł przekaźnika) |
| GP0, GP1, GP2 | UART 3,3 V do konwertera TTL↔RS485 (Modbus): TX, RX, DE/RE |
| GP4–GP7 | opcjonalny zewnętrzny flash SPI (np. W25Q64): DO, CS, CLK, DI |
| GP8–GP13 | moduł Ethernet W5500-mini (SPI1) |
| GP16–GP21 | HAT W5100S (SPI0) – zamiast W5500-mini |

Piny opcji wyłączonych zostają wolne. GP23–GP25 i GP29 zajmuje moduł Wi-Fi.

### Elementy i ich podłączenie

| Element | Podłączenie | Czy konieczny, po co |
|---|---|---|
| Zasilacz / przetwornica / rozdzielacz PoE, 5 V (z diodą 5,2 V), min. 2,4 A | +5 V → VSYS (pin 39), GND → GND (pin 38) | konieczny |
| Kabel USB Pico ↔ węzeł | micro-USB Pico ↔ gniazdo węzła | konieczny; dane i zasilanie węzła – im krótszy i grubszy, tym mniejszy spadek |
| Dioda Schottky'ego 3 A (1N5822, SS34) albo mostek | anoda → VSYS (39), katoda (pasek) → VBUS (40); mostek: przewód 39–40 | jedno z dwóch konieczne, gdy węzeł jest zasilany z Pico; dioda chroni port USB komputera (spadek ok. 0,4 V). Z mostkiem przed podłączeniem Pico do PC odłącz zasilanie 5 V |
| Kondensator 470 µF, min. 10 V | + → VSYS, − → GND, przy Pico | opcjonalny; gdy zasilacz jest daleko lub słaby albo w zdarzeniach jest BROWNOUT |
| Rezystor 1 kΩ | szeregowo między GPIO węzła a GP14 (pin 19) | tylko przy pobudce pinem (POWMAN); chroni oba piny |
| Rezystor 4,7 kΩ | GP14 (pin 19) – GND (pin 18) | przy pobudce pinem konieczny; najwyżej 8,2 kΩ (błąd RP2350-E9) |
| Przycisk RUN (zwierny) | RUN (pin 30) – GND (pin 28) | opcjonalny; ręczny restart Pico, także z głębokiego snu |
| Moduł z tranzystorem/MOSFET albo TPS2552D/TPS2553 | wejście sterujące z GP22 (pin 29) | opcjonalny; twardy reset węzła przez chwilowe odcięcie zasilania (strażnik) |

### Wyłącznik zasilania węzła – TPS2552D

Układ TI TPS2552D (SOT-23-6) zastępuje diodę albo mostek między VSYS a VBUS i pozwala strażnikowi odciąć zasilanie węzła impulsem z GP22. EN jest aktywne stanem niskim: gdy GP22 jest niski albo nie jest sterowany (praca, start Pico, sen POWMAN), węzeł ma zasilanie; impuls wysoki je odcina. W ustawieniach *Pin resetu węzła*: **impuls 3,3 V (stan wysoki)**.

- Zastępuje diodę: ma blokadę prądu wstecznego (chroni port USB komputera), a spadek napięcia jest dużo mniejszy (85 mΩ zamiast ok. 0,4 V). Ograniczenie prądu łagodzi skok przy ponownym włączaniu węzła.
- Podłączenie: IN → VSYS (pin 39) + 100 nF do GND tuż przy układzie; OUT → VBUS (pin 40); GND → GND; EN → GP22 (pin 29) przez 1 kΩ i 100 kΩ do GND; ILIM → rezystor do GND (dla ok. 1,5 A z tabeli w karcie katalogowej, zakres 15–232 kΩ); FAULT niepodłączony.
- Wybierz wersję **bez „-1”** – wersje -1 po przeciążeniu zatrzaskują się wyłączone. Nie myl z TPS2553 (odwrotna logika EN). Przyda się przejściówka SOT-23-6 → DIP. Diodę albo mostek 39–40 usuwasz.

![TPS2552D jako wyłącznik zasilania węzła – sterowanie z GP22](../schemat_tps2552d_gp22.png)

### Wyłącznik zasilania węzła – TPS2553 (łatwiej dostępny)

Ten sam rodzaj układu (MOSFET ok. 85 mΩ, ograniczenie prądu, łagodny start, blokada prądu wstecznego), ale z odwrotną logiką: węzeł jest zasilany, gdy EN jest w stanie wysokim. W ustawieniach: **impuls 0 V (stan niski)**, skrypt `--ustaw RESET_STAN=NISKI`.

- EN → GP22 (pin 29) przez 1 kΩ oraz 10 kΩ do 3V3 OUT (pin 36) – węzeł ma zasilanie zawsze, gdy Pico go nie odcina: przy starcie, w czasie snu POWMAN i aktualizacji.
- ILIM → 18 kΩ do GND (ok. 1,4 A; nie mniej niż 15 kΩ) – zapas na XIAO + E22P (szczytowo ok. 1 A przy nadawaniu 1 W). Na wyjściu OUT 10 µF do GND.
- Zasilanie węzła: OUT prosto do pinu 5V XIAO (z niego zasilany jest też E22P) albo do VBUS (pin 40). Przy zasilaniu przez pin 5V XIAO kabel USB przenosi tylko dane i masę: w gnieździe USB przy Pico VBUS zostaje niepodłączony, łączysz D+ (TP3), D− (TP2) i GND (lepiej też osobny grubszy przewód GND).
- W tym wariancie nie ma mostka VBUS–VSYS – ominąłby klucz. Nie podłączaj zasilacza bezpośrednio do pinu 5V XIAO ani do E22P.
- Wersja **bez „-1”** (TPS2553DBVR jest w porządku). Kontrola po montażu: EN do 3,3 V = napięcie na OUT, EN do GND = brak.

![TPS2553 jako wyłącznik zasilania węzła – sterowanie z GP22](../schemat_tps2553_gp22_10k.png)

### Zewnętrzny flash SPI (W25Q64)

Opcjonalny układ na kilka pakietów i megabajty logów: DO → GP4, CS → GP5, CLK → GP6, DI → GP7; WP i HOLD do 3V3, VCC → 3V3 OUT (pin 36), GND → pin 8. Bez układu piny zostają wolne. Test: skrypt `--test-zew-flash`.

![Zewnętrzny flash SPI – podłączenie](../schemat_flash_spi.png)

## 4. Instalacja programu Pico

### Gotowe pliki (najprościej)

Z zakładki *Releases* pobierz `pico2w_flasher_1.10.a_PL.uf2` (albo `_EN.uf2`). Przytrzymaj BOOTSEL, podłącz Pico kablem do komputera i skopiuj plik `.uf2` na dysk RP2350. Pico uruchomi się samo.

| Plik | Do czego |
|---|---|
| `pico2w_flasher_1.10.a_PL.uf2` / `_EN.uf2` | pierwsze wgranie kablem (BOOTSEL) |
| `pico2w_flasher_1.10.a_PL.bin` / `_EN.bin` | aktualizacja przez sieć (`--pico-fw`) albo *Wgraj plik* |
| `pico2w_flasher_1.10.a_PL_elf.zip` / `_EN_elf.zip` | plik ELF do zgłoszeń błędów (`narzedzia/adres.py`) |
| `wyslij_firmware.py` / `send_firmware.py` | skrypt na komputer – polski i angielski |
| `proxy-mqtt-tcp-udp_1.1.zip` | opcjonalnie: broker MQTT + odbiornik UDP na logi (Docker) |

### Kompilacja samodzielna

1. Arduino IDE z pakietem płytek **Raspberry Pi Pico/RP2040/RP2350 (earlephilhower) 6.3.2** – jedyna obsługiwana wersja. Gdy IDE proponuje aktualizację płytek, kliknij *Nie teraz*.
2. **Łatki rdzenia** z `patches/` (opis w `patches/README.md`) skopiuj do `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\libraries\` (Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/libraries/`). Poprawiają host USB (TinyUSB: `hcd_rp2040.c`, `rp2040_usb.c`, `cdc_host.c`, `tusb_config_rp2040.h`, `Adafruit_USBH_CDC.cpp`), `WiFiServer.cpp`, `w5500.cpp` i `LwipEthernet.cpp`.
3. **`platform.local.txt`** i **`boards.local.txt`** z `narzedzia/` skopiuj do folderu rdzenia (obok `platform.txt`). Bez blokady LittleFS z `platform.local.txt` kompilacja celowo kończy się błędem `undefined reference to __real_lfs_...`. Potem *Narzędzia → Reload Board Data*.
4. Ustawienia płytki: **Raspberry Pi Pico 2 W**; USB Stack **Adafruit TinyUSB Host (native)**; Flash Size **4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)**; CPU 150 MHz; IP Stack „IPv4 Only”; Optimize „Small (-Os)”; Debug wyłączony.
5. Otwórz `pico2w_flasher_meshtastic.ino`, skompiluj i wgraj. Strona WWW (`strona/`) i skrypt są przy każdej kompilacji pakowane do `strona_gz.h` i `skrypt_py.h` przez hook `narzedzia/zrob_zasoby.py` – oba pliki są w repozytorium i muszą leżeć obok `.ino`, bez nich kompilacja się nie uda. Zalecany Python z `zopfli` (hook sam go doinstaluje) i Node.js (sprawdza składnię strony).

**Język:** linia `#define JEZYK_EN 0` (polski) albo `1` (angielski) w `.ino`. Obie wersje naraz buduje `python narzedzia/kompiluj_pl_en.py`. **Skrypt** zmieniaj tylko w `narzedzia/skrypt_zrodlo.py` – z niego powstają `wyslij_firmware.py` i `send_firmware.py`; ręczna zmiana wygenerowanego pliku zatrzymuje kompilację.

**Rozmiar:** program musi zmieścić się w **1 040 384 B**. Hook `rozmiar_bin.py` wypisuje „Program .bin: … wolne … B” i przerywa kompilację po przekroczeniu. Ustawienia Pico leżą na osobnej partycji 128 KB na końcu flasha, więc aktualizacja programu ich nie nadpisze.

Nie używaj opcji *Erase Flash: All* – kasuje ustawienia, zdarzenia, logi i pakiety. Aktualizacja pakietu płytek kasuje łatki i pliki `*.local.txt` – trzeba je skopiować ponownie.

**Całkowite wyczyszczenie Pico:** plik `pico-universal-flash-nuke.uf2` skopiowany w trybie BOOTSEL kasuje cały flash (program, hasła, logi, pakiety). Użyj przed oddaniem Pico albo gdy nie pamiętasz hasła, a 30 s na BOOTSEL nie działa. Identyfikator Pico zostaje (pochodzi z numeru seryjnego układu).

## 5. Pierwsze uruchomienie

1. Połącz się z siecią **FlasherMeshtasticPico2W**, hasło **12345678**.
2. Telefon albo komputer powinien sam otworzyć stronę; jeśli nie – wejdź na **http://192.168.4.1**.
3. Zaloguj się hasłem **MojeBezpieczneHaslo123**.
4. Pico od razu prosi o nowe hasła: strony i sieci AP, każde **min. 12 znaków** i inne niż domyślne. Do tego czasu flashowanie, pobieranie i zmiany ustawień są zablokowane.
5. W *Ustawieniach* wybierz tryb sieci: **wifi** (klient Twojej sieci, tylko 2,4 GHz), **eth** (Ethernet główny, Wi-Fi zapasowe), **oba** (AP dla węzłów + internet przez Ethernet) albo **brak** (tylko LoRa). Potem strona jest pod adresem z Twojego routera albo `http://NAZWA.local`.
6. Na węźle ustaw **kanał komend**: prywatny kanał z losowym kluczem 256-bit (rozdział 10) i podaj jego numer w Pico.

Przytrzymanie BOOTSEL przez 30 s przywraca ustawienia domyślne Pico. Sesja strony wygasa po 30 min bezczynności.

## 6. Strona WWW

Kafelki po prawej mówią w skrócie, co się dzieje: **zielony** – w porządku, **żółty** – warto zajrzeć, **czerwony** – coś wymaga uwagi.

| Kafelek / wiersz | Co pokazuje |
|---|---|
| Węzeł | połączenie USB, płytka, firmware, pakiet, ostatni start |
| Sieć | interfejs, adres, RSSI, gniazda TCP/UDP, urządzenia w AP Pico |
| Pico | napięcie, temperatura, obciążenie rdzeni |
| Pamięć | RAM, flash, zewnętrzny flash |
| Ochrona | poziom ochrony, stan autonaprawy, ostatnia naprawa |
| Zagrożenia | punkty z 24 h w sześciu grupach (rozdział 16) |
| Naprawy | poziom ochrony, wzorzec startu, odliczanie do kroku strażnika |

Pod kafelkami: przyciski akcji, lista pakietów na Pico, log węzła na żywo i zdarzenia Pico. Każda akcja pyta „czy na pewno”. Przed zapisem ustawień strona pokazuje listę zmienionych pól.

![Szczegóły stanu](../Zdjecia/strona_pl_szczegoly.png)

Najważniejsze przyciski:

- **Wgraj plik** – wgrywanie z telefonu (rozdział 7).
- **Restart hosta USB** – ponowne połączenie z węzłem, jak wyjęcie kabla.
- **Reset ESP32-S3 (RTS)** – zwykły restart węzła; **Reset węzła GP22** – reset sprzętowy, gdy USB węzła jest zawieszone.
- **Test bootloadera** – próba na sucho przed zdalnym flashowaniem; nic nie zapisuje.
- **Port węzła 4403** – most TCP do API węzła na czas (aplikacja Meshtastic przez sieć).
- **Pobierz log węzła / starty węzła / zdarzenia Pico / skrypt**, **Wyślij logi mailem**.

Strona działa też na telefonie – kafelki układają się wtedy na górze, a przyciski na całą szerokość:

<div class="trzy">

![Telefon: kafelki](../Zdjecia/telefon_pl_kafelki.jpg)
![Telefon: przyciski](../Zdjecia/telefon_pl_przyciski.jpg)
![Telefon: pobieranie logów](../Zdjecia/telefon_pl_pobieranie.jpg)

</div>

### Ustawienia

Opcje są w zwijanych grupach: Dostęp i hasła, Sieć, LoRa (kanał komend i komendy), Węzeł, Autonaprawa, Logi węzła i maile, Ruch do MQTT, Zasilanie i POWMAN, Termostat, Modbus. Pico restartuje się tylko po zmianie Wi-Fi, trybu sieci albo modułu Ethernet. Puste pole hasła oznacza „bez zmian” – hasła nie są wyświetlane.

![Ustawienia (fragment)](../Zdjecia/strona_pl_ustawienia.png)

## 7. Wgrywanie firmware węzła

Firmware zawsze trafia najpierw do pamięci Pico i jest sprawdzany (CRC, MD5, kontrola płytki, wersja). Dopiero potem Pico wgrywa go do węzła przez USB. Pakiety zostają na Pico – można je wgrać ponownie bez wysyłania.

### Z telefonu – przycisk *Wgraj plik*

Typ pliku Pico rozpoznaje po zawartości:

| Plik | Co się dzieje |
|---|---|
| `pico2w_flasher_*.bin` | aktualizacja programu Pico (jak `--pico-fw`) |
| `*.mtpk` | gotowy pakiet ze skryptu |
| `firmware-*.bin` | aktualizacja samego programu węzła – ustawienia zostają |
| `*.factory.bin` | pełna instalacja; potem przywrócenie kopii ustawień węzła (chyba że zaznaczysz „bez przywracania”) |

Z plików Meshtastic pakiet buduje przeglądarka. Płytka z nazwy pliku inna niż węzła – odmowa przed wysłaniem. Opcja „po wysłaniu od razu wgraj do węzła” (domyślnie wyłączona – pakiet czeka na Pico na przycisk *Wgraj*).

### Pakiety na Pico

Pico trzyma do dwóch pakietów (drugi na zewnętrznym flashu, jeśli jest). Przy pakiecie: **pełna instalacja**, **update** (sam program), **konfiguracja**, **OTA**, **oznacz / odznacz pewny**, **usuń**. Pakiet sprawdzony na węźle oznacz jako **pewny** – z niego korzysta autonaprawa i komenda `WGRAJ_PEWNY`.

**Pełna instalacja bez kasowania:** gdy tablica partycji węzła jest taka sama jak w pakiecie, Pico nie kasuje flasha – ustawienia, klucze i numer węzła zostają. Inaczej pełne kasowanie i przywrócenie ustawień.

**Ochrona przed obniżeniem wersji:** starszą wersję wgrasz tylko po włączeniu *Downgrade* (24 h, jednorazowo) na stronie, skryptem albo LoRa `DOWNGRADE:TAK`.

**Przebieg:** odbiór pakietu (ok. 1 min na 2 MB przez Wi-Fi), sprawdzenie, wejście węzła w bootloader przez linie DTR/RTS, zapis, sprawdzenie MD5, restart, konfiguracja. Każdy etap trafia do dziennika – po zaniku zasilania Pico dokańcza wgrywanie samo.

## 8. Skrypt na komputer

`wyslij_firmware.py` (PL) / `send_firmware.py` (EN) buduje pakiet (firmware + konfiguracja), wysyła go do Pico i zleca wgranie. Pobierzesz go ze strony Pico (zawsze w zgodnej wersji) albo z wydania.

**Przygotowanie:** Python 3 (Windows: python.org, zaznacz „Add python.exe to PATH”; uruchamiasz `py wyslij_firmware.py …`). Przy pierwszym uruchomieniu skrypt sam tworzy środowisko `.pico_meshtastic_env` obok siebie, z pakietem `meshtastic`. Biblioteki aktualizuje najwyżej raz na dobę.

**Zgodność:** przed wysłaniem skrypt sprawdza wersję Pico; inny numer = nic nie jest wysyłane (działa wtedy `--pico-fw`). Skrypt rozpoznaje Pico z tym samym programem w drugim języku.

| Tryb | Polecenie |
|---|---|
| pełna instalacja + konfiguracja | `-f firmware-…factory.bin -c wezel.yaml` |
| zwykła aktualizacja | `-f firmware-….bin` |
| sama konfiguracja | `--tylko-konfiguracja -c wezel.yaml` |
| samo OTA | `--tylko-ota -f …mt.json --ota mt-esp32s3-ota.bin` |
| aktualizacja Pico | `--pico-fw pico2w_flasher_1.10.a_PL.bin` |
| restart Pico | `--restart-pico` |

Przykład pełnej instalacji w sieci domowej:

```
py wyslij_firmware.py -f firmware-heltec-v4-2.8.4.xxxxxxx.factory.bin -c komin.yaml --ip pico-flasher.local
```

Ważniejsze opcje:

| Opcja | Działanie |
|---|---|
| `--ip ADRES` | adres Pico (domyślnie 192.168.4.1); hasło skrypt pyta raz i go nie zapisuje |
| `--pokaz-konfiguracje` | pokazuje, co zostanie wysłane, bez wysyłania |
| `--zapisz pakiet.mtpk` / `--wyslij-pakiet pakiet.mtpk` | zbuduj w domu, wyślij później na miejscu bez internetu |
| `--tylko-wyslij` | wyślij pakiet bez wgrywania |
| `--pakiety`, `--z-pakietu 1\|2\|ostatni\|pewny` | lista pakietów, wgranie bez wysyłania |
| `--oznacz-pewny`, `--odznacz-pewny`, `--usun-pakiet` | operacje na pakietach |
| `--wgrane-wersje` | wersje Pico, węzła, pakietów i historia wgrań |
| `--downgrade`, `--downgrade wl/wyl` | zgoda na starszą wersję |
| `--kasuj-nvs` | kasowanie NVS węzła |
| `--przywroc-kopie [--pewna] [--wymus]` | przywrócenie ustawień węzła z kopii |
| `--logi [FOLDER]`, `--full-logi` | pobranie logów z Pico |
| `--logi-mail` | komplet logów mailem teraz |
| `--pokaz-ustawienia`, `--ustaw KLUCZ=wartość` | ustawienia Pico ze skryptu |
| `--przygotuj-serwer FOLDER` | pliki na własny serwer (rozdział 9) |
| `--przyklady` | lista przykładów |

Konfiguracja może być w YAML (`meshtastic --export-config`) albo `.cfg`; klucze prywatne z pliku są wgrywane, więc węzeł zachowuje tożsamość. Skrypt wysyła sekcje w stałej kolejności – **`lora` (region, preset) zawsze na końcu**, po wgraniu programu.

**Ustawienia Pico ze skryptu** (wszystko oprócz hasła strony): `--pokaz-ustawienia`, `--ustaw BRAK_ODPOWIEDZI=30`, `--ustaw "ADRES_URL=https://serwer/komin/mtnod.txt"`. Klucze m.in.: `KANAL`, `FILTR_NODE`, `ADRES_URL`, `BRAK_ODPOWIEDZI`, `OCHRONA`, `BLOKADA`, `RESET_STAN`, `RESET_CZAS`, `TRYB_SIECI`, `MODUL_ETH`, `IP_DOZWOLONE`, `PORT_WEZLA`, `HOP`, `STRONA`, `LOGI_FLASH`, `FILTR_LOGOW`, `ZEW_FLASH`, `MAIL_SERWER`, `MAIL_HASLO`, `MAIL_DO`, `TERMOSTAT`, `MODBUS`, `MB1`…`MB8`. Pełna lista: `--przyklady` i `-h`.

## 9. Aktualizacja z własnego serwera

Pico w trybie STA pobiera gotowe pliki z Twojego serwera WWW na komendę LoRa i wgrywa je na drugą komendę. Komputer jest potrzebny tylko do przygotowania plików.

1. **Przygotowanie folderu:**
   ```
   py wyslij_firmware.py --przygotuj-serwer komin -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c komin.yaml --pico-id a1b2c3d4e5f6
   py wyslij_firmware.py --przygotuj-serwer komin --pico-fw pico2w_flasher_1.10.a_PL.bin --pico-id a1b2c3d4e5f6
   ```
   Powstają `pelna.mtpk`, `aktualizacja.mtpk`, `pico.bin` i podpisany `mtnod.txt`. Skrypt wypisuje **piasek** (6 znaków) – zapisz go.
2. **Serwer:** wgraj cały folder (HTTP albo HTTPS).
3. **Adres w Pico:** pole *Adres pliku mtnod.txt* albo LoRa `ADRES_URL:https://twoj-serwer/komin/mtnod.txt`.
4. **Komendy LoRa:** `POBIERZ_INTERNET:pelna:PIASEK` (albo `aktualizacja`, `pico`), po pobraniu `AKTUALIZUJ_INTERNET`.

`mtnod.txt` jest podpisany HMAC-SHA256 kluczem z hasła strony i piasku, a każdy plik ma SHA-256 – nikt nie podsunie obcych plików nawet po zwykłym HTTP. Konfiguracja w `pelna.mtpk` jest zaszyfrowana. Nazwy plików na serwerze są takie same w wersji PL i EN.

## 10. Komendy LoRa i raporty

Wiadomość tekstowa na **kanale komend** węzła podłączonego do Pico steruje Pico; odpowiedź wraca na ten sam kanał.

**Kanał komend – obowiązkowo prywatny z losowym kluczem 256-bit** (wygenerowanym w aplikacji Meshtastic). Pico sprawdza długość klucza – na kanale publicznym albo z kluczem domyślnym komendy są ignorowane i Pico nic nie wysyła przez LoRa. Dodatkowo ustaw filtr nadawców (`FILTR_NODE`).

**Kilka Pico na kanale:** `@adres KOMENDA` trafia do jednego Pico, `@* KOMENDA` do wszystkich. Adres to ustawienie *Adres LoRa tego Pico* albo 4 ostatnie znaki numeru węzła. Z opcją *Kilka Pico na kanale* komendy zmieniające coś wymagają adresu.

| Komenda | Działanie |
|---|---|
| `HELP` | lista komend, stan Wi-Fi, filtr, adres serwera |
| `WERSJE` | firmware węzła, ostatnie wgranie, OTA, wersja Pico |
| `PAKIETY` | lista pakietów na Pico |
| `WGRAJ_PEWNY:FULL` / `:UPDATE` / `:KONFIG` / `:OTA` | wgranie z pakietu pewnego |
| `PRZYWROC_KOPIE:TAK` / `:PEWNA` / `:WYMUS` | przywrócenie ustawień węzła z kopii |
| `KASUJ_NVS:TAK` / `:WGRANIE` / `:NIE` | kasowanie NVS węzła |
| `BLOKADA`, `BLOKADA:WL 123456`, `BLOKADA:WYL 123456` | stan i przełączanie blokady konfiguracji (kod TOTP) |
| `AWARIA`, `AWARIA:STOP` | stan i przerwanie trybu awaryjnego węzła |
| `OCHRONA:MIN` / `SREDNI` / `MAX` / `WYLACZ` | poziom ochrony |
| `DOWNGRADE:TAK` / `:NIE` | zgoda na starszą wersję (24 h) |
| `PORT_WEZLA:2h` / `:0` | port węzła 4403 na czas (max 7 dni) |
| `POBIERZ_INTERNET:typ:PIASEK`, `AKTUALIZUJ_INTERNET` | aktualizacja z własnego serwera |
| `INNA_PLYTKA:nazwa` | jednorazowa zgoda na firmware innej płytki (1 h) |
| `USUN_PAKIET:TAK` | usunięcie pakietu z Pico |
| `ZASOBY`, `TERMOSTAT`, `MODBUS` | stan zasobów, termostatu, odczyty Modbus |
| `WYSLIJ_LOGI` | logi mailem teraz |
| `SOL` | sól hasła i identyfikator Pico (komenda domyślnie wyłączona) |
| `STRONA:WL` / `:WYL` | strona WWW włączona / wyłączona |
| `WLACZ_PICO`, `USPIJ_PICO`, `WLACZ_TRYB_AP`, `WYLACZ_TRYB_AP`, `TEMP_PICO` | Wi-Fi Pico i temperatura (nazwy do zmiany) |
| `USPIJ_POWMAN:TAK`, `RESTART_PICO:TAK` | sen POWMAN, restart Pico |

**Ustawienia przez LoRa:** `KLUCZ:wartość` albo `KLUCZ=wartość`, np. `AP_SSID:"Komin Pico"`, `FILTR_NODE:04a9d917,9c0d1e2f`, `BRAK_ODPOWIEDZI:30`, `TRYB_SIECI:eth`. Hasła strony nie da się zmienić przez LoRa. Osiem komend krytycznych (`AKTUALIZUJ_INTERNET`, `POBIERZ_INTERNET`, `DOWNGRADE`, `WGRAJ_PEWNY`, `USUN_PAKIET`, `INNA_PLYTKA`, `PORT_WEZLA`, `RESTART_PICO`) można przemianować – zmieniona nazwa wyłącza domyślną.

**Raporty** Pico wysyła samo na kanał komend: po włączeniu zasilania, po wgraniu firmware i konfiguracji, po aktualizacji programu Pico, po naprawie (POMOGŁO / NIE POMOGŁO) i przy alarmach.

![Raporty trzech Pico w aplikacji Meshtastic](../Zdjecia/aplikacja_meshtastic_raporty.png)

**Stała sesja API:** gdy węzeł ma włączony *Debug log* (`security.debug_log_api_enabled`), Pico zostaje stale klientem API węzła i odbiera komendy od razu. Pico samo włącza tę opcję 20 s po starcie węzła (ustawienie *Debug log auto*). Bez niej komendy działają z opóźnieniem do 30 s.

## 11. Sieć i dostęp

### Wi-Fi: własny AP i Twoja sieć (STA)

- **AP** – Pico tworzy własną sieć Wi-Fi (domyślnie *FlasherMeshtasticPico2W*). Dobre przy samym węźle albo na start.
- **STA** – Pico łączy się z Twoją siecią (tylko 2,4 GHz). Strona jest wtedy pod adresem z routera albo `http://NAZWA.local`, a czas Pico bierze z serwera NTP.
- Gdy Pico nie połączy się z siecią w ciągu 30 s, **samo włącza swój AP** – łączysz się z nim telefonem i poprawiasz hasło. Potem próbuje STA ponownie co 5 min (6 razy), a dalej co 4 h – tylko gdy nikt nie jest podłączony do AP.
- Routery z „band steeringiem” (np. MikroTik) potrafią odrzucać pierwsze próby na 2,4 GHz – najlepiej wyłączyć steering dla adresu MAC Pico.
- Stały adres: pole *IP Wi-Fi* na stronie albo `IPW` (`ip/maska,brama[,dns]`, `-` = DHCP).

### Ethernet (W5500, W5100S)

Moduł wybierasz w *Ustawienia → Moduł Ethernet*, a tryb w *Tryb sieci*: `wifi`, `eth`, `oba` albo `brak`. Zmiana z albo na Ethernet restartuje Pico.

| Moduł | SPI | SCK | MOSI | MISO | CS | RST | INT |
|---|---|---|---|---|---|---|---|
| W5500-mini | SPI1 | GP10 | GP11 | GP12 | GP13 | GP9 | GP8 |
| WIZnet HAT W5100S | SPI0 | GP18 | GP19 | GP16 | GP17 | GP20 | GP21 |

- **Tryb `eth`** – Ethernet jest główny. Gdy przez 60 s nie ma adresu (np. wyjęty kabel), Pico włącza Wi-Fi według ustawień; gdy Ethernet wróci i działa 30 s, Wi-Fi gaśnie. Każde przełączenie trafia do zdarzeń i jako wiadomość LoRa.
- **Tryb `oba`** – Ethernet do sieci domowej, a AP Pico dla węzłów z Wi-Fi (opis niżej).
- **Kabel:** Pico co 2 s sprawdza łącze; po wyjęciu kabla wyłącza interfejs, po powrocie pyta DHCP od nowa.
- **Prędkość łącza:** AUTO (domyślnie), 100 albo 10 Mb/s. Wymuszaj to samo po obu stronach kabla (także na porcie przełącznika). Gdy przy wymuszonej prędkości przez 15 s nie ma łącza, Pico wraca na stałe do AUTO. W5500 przy 10 Mb/s pobiera ok. połowę mniej prądu – do logów i wgrywania to w zupełności wystarcza.
- **W5100S:** przy wymuszonej prędkości wyłącza automatyczne dopasowanie par – z wymuszonym portem przełącznika potrzebny jest kabel skrosowany. Na W5100S zostaw AUTO. Nie lutuj pinu 40 (VBUS) – HAT jest zasilany z 3V3 Pico.
- **Strażnik Ethernetu:** co 60 s Pico sprawdza, czy brama odpowiada na ping. Gdy nie – resetuje moduł; gdy i to nie pomoże, Ethernet jest traktowany jako niedostępny (tryb `eth` włącza zapasowe Wi-Fi).
- **Adres MAC** pochodzi z numeru seryjnego Pico – po wymianie modułu Pico zachowuje ten sam MAC i ten sam adres z DHCP.
- **Zły typ modułu w ustawieniach** niczego nie uszkodzi (piny się nie pokrywają): Pico włączy awaryjnie Wi-Fi, a Ty poprawiasz typ na stronie.
- **Prędkość SPI:** 10 MHz domyślnie; 20–30 MHz daje niewiele. LoRa: `ETH_SPI:20`.

### Gniazda sieciowe – dlaczego coś czasem czeka

Pico ma tylko **5 gniazd TCP i 7 UDP** naraz. Stałe połączenia (ruch MQTT, pośrednik, przekaźnik, porty węzłów) ustępują stronie i mailowi według priorytetów i wracają same. Gdy gniazd jest za mało, na górze strony pojawia się **czerwony pasek** z podpowiedzią, co wyłączyć. Karta strony w tle nie odpytuje Pico, więc nie zajmuje gniazd, gdy nikt nie patrzy.

### Brak internetu

Pico nie sprawdza internetu, dopóki wszystko działa. Gdy usługa (MQTT, mail, pobieranie) ma błąd, robi jeden test nazwy z ustawienia testu internetu (np. `google.com`, skrypt `INTERNET_TEST`). Test nie odpowiada → brak internetu: usługi czekają, kolejne testy po 1, 2, 5 min, potem co 10 min; po powrocie ruszają same. Test odpowiada → nie działa tylko ta jedna usługa. Puste ustawienie wyłącza test.

### Port węzła 4403 – aplikacja Meshtastic przez sieć

Pico może na czas otworzyć most TCP do węzła: w aplikacji Meshtastic albo w `meshtastic --host` dodajesz węzeł po adresie IP Pico.

- Włączasz go przyciskiem *Port węzła 4403*, LoRa `PORT_WEZLA:2h` albo skryptem (najwyżej 7 dni). Wyłączony port jest zamknięty – Pico w ogóle na nim nie nasłuchuje. Po restarcie Pico port jest zawsze wyłączony.
- **Port nie ma hasła** (jak w węźle z Wi-Fi) – włączaj go tylko na czas pracy, tylko w sieci lokalnej albo przez VPN.
- W czasie sesji Pico wstrzymuje własną sesję API, raporty LoRa, strażnika i wgrywanie; logi widać na stronie, ale nie trafiają na flash.
- Podgląd węzła (wiadomości, lista węzłów, odczyt ustawień) działa dobrze; zapis ustawień z aplikacji traktuj jako awaryjny. Nie zapisuj kilku zmian wymagających restartu jedna po drugiej – poczekaj, aż aplikacja połączy się ponownie. Zwykłe zmiany wgrywaj skryptem (`--tylko-konfiguracja`).

### MQTT: pośrednik i węzły w AP Pico

**Pośrednik MQTT (węzeł na USB).** W węźle włącz MQTT i opcję *proxy to client*, a w Pico *Pośrednik MQTT*. Węzeł oddaje wiadomości przez USB do Pico, a Pico publikuje je u brokera – węzeł nie potrzebuje własnego Wi-Fi. Adres brokera, użytkownika, hasło, temat i TLS Pico czyta z ustawień MQTT węzła; hasło jest tylko w RAM. Z downlinkiem Pico oddaje węzłowi wiadomości z brokera.

**Węzły z Wi-Fi w AP Pico (tryb `oba`).** Pico daje AP dla węzłów, a do sieci idzie Ethernetem – bez NAT, przekazuje tylko wybrane usługi:
- wykryty węzeł przypisujesz na stronie (*Węzły w AP Pico: przypisane*) – dostaje stały port 4404…4420 (po MAC, do 8 węzłów), włączany na czas jak port 4403;
- **przekaźnik MQTT**: węzeł łączy się bez TLS z Pico (192.168.4.1:1883; DNS Pico kieruje nazwę brokera na Pico), a TLS do brokera ustawiasz w Pico. W węźle: TLS wyłączony, *proxy to client* wyłączone, uplink na kanale;
- serwer czasu NTP i multicast Meshtastic (239.0.0.69 dla 2.8, 224.0.0.69 dla starszych) między AP a siecią lokalną.

Przekaźnik MQTT, NTP i multicast są **przetestowane i działają**. Niepewne jest tylko połączenie aplikacji przez port (4403, a tak samo 4404+) – patrz wyżej.

## 12. Logi, czas i pamięć Pico

### Jakie logi zbiera Pico

| Log | Ile | Gdzie go zobaczysz |
|---|---|---|
| log węzła w RAM | ostatnie 96 KB | podgląd na żywo, *Pobierz log węzła* |
| log węzła na flashu | całe wolne miejsce (skompresowane ok. 5×) | *Pobierz log węzła*, skrypt `--logi`, mail |
| starty węzła | 2 ostatnie pełne starty | *Pobierz starty węzła* |
| zdarzenia Pico | 12 KB w RAM + 2 × 24 KB na flashu | podgląd, *Pobierz zdarzenia Pico* – także sprzed restartów i aktualizacji |

- Log węzła trafia na flash kawałkami po 32 KB albo co godzinę, przed pobraniem logów, restartem i snem. Gdy brakuje miejsca, znika najstarszy kawałek. Na zewnętrznym flashu historia sięga zwykle wielu dni.
- *Zapis logów węzła do flasha* (domyślnie tak) i *Filtr logów* (fragmenty po `;` – linie z nimi nie trafiają na flash). Filtr nie zmienia podglądu.
- Przycisk *Zbieranie logów: WŁĄCZONE / WYŁĄCZONE* zatrzymuje zapis logu węzła; zdarzenia Pico zbierają się zawsze.
- Przy zgłaszaniu problemu zwykle wystarczy plik **zdarzeń Pico**.

**Podgląd na żywo** (przyciski START/STOP przy zdarzeniach i logu węzła): wyłączony mniej obciąża Pico – logi i tak się zbierają. To, co przyszło do podglądu, przeglądarka zapisuje u siebie; *Zapisz podgląd* pobiera plik także po restarcie Pico.

**Czas:** w trybie STA z serwera NTP; w samym AP data i godzina z sieci LoRa (gdy węzeł zna czas). Zdarzenia mają znacznik `[RRRR-MM-DD GG:MM:SS | Ns]` – data i sekundy od startu Pico.

### Logi mailem

Pico wysyła logi przez SMTP z TLS (port 465 albo `serwer:port`). Ustawienia: serwer, login (adres nadawcy), hasło (najlepiej **hasło aplikacji**, a skrzynka osobna tylko dla Pico), odbiorcy (kilka po przecinku).

| Mail | Kiedy |
|---|---|
| logi po restarcie węzła | ok. 2 min po pełnym starcie, najwyżej raz na godzinę |
| raport tygodniowy / dzienny | ustawienie *kiedy wysyłać*: co tydzień, codziennie, tylko po restarcie, tylko nowe logi albo nic |
| log węzła przed rotacją | gdy kończy się miejsce i najstarsze kawałki mają zniknąć |
| logi na żądanie | przycisk *Wyślij logi mailem*, skrypt `--logi-mail`, LoRa `WYSLIJ_LOGI` |
| ALARM | błędne hasło albo dostęp spoza listy IP (najwyżej 1 mail na 15 min) |

Log węzła idzie jako ZIP (ok. 5 razy mniejszy). Po błędzie automatyczne maile czekają 15 min; błąd idzie też przez LoRa (raz na dobę). Typowe błędy: **535** – zły login/hasło albo w skrzynce wyłączony dostęp przez programy pocztowe (włącz SMTP w ustawieniach poczty); **554 … wirus** – serwer odrzucił załącznik, spróbuj innego serwera.

### Kontrola zasobów

Pico co 5 s sprawdza wolny RAM, najdłuższy obieg pętli obu rdzeni i wolne miejsce na flashu. Ostrzeżenie (mało RAM, możliwy wyciek pamięci, przeciążony rdzeń, mało miejsca) trafia do zdarzeń i przez LoRa, każdy rodzaj najwyżej raz na dobę. Stan w każdej chwili: komenda LoRa `ZASOBY` albo kafelek *Pamięć*.

### Pamięć Pico – co gdzie leży

| Obszar flasha (4 MB) | Co w nim jest | Co się dzieje przy aktualizacji Pico |
|---|---|---|
| program – 1 MB | program Pico | zastąpiony nowym |
| duży system plików – 2,875 MB | logi i starty węzła, pakiet firmware, kopia ustawień węzła | zwykle zostaje (formatowany tylko przy zmianie podziału, jak w 1.07) |
| ustawienia – 128 KB na końcu | ustawienia Pico, zdarzenia, historia wgrań | **zostają** |

- Zewnętrzny flash (W25Q64 na GP4–GP7) mieści pakiety (do dwóch) i logi węzła; program, ustawienia i zdarzenia zawsze zostają na flashu Pico. Uszkodzony układ Pico wyłącza i pracuje dalej na swoim flashu.
- Przed przyjęciem nowego pakietu Pico liczy miejsce i **odmawia z dokładnymi liczbami, nic nie usuwając**, gdy pakiet się nie zmieści. Dopiero gdy się mieści, usuwa stary pakiet i logi węzła z flasha wewnętrznego (pobierz je wcześniej albo wyślij mailem).
- Uszkodzony system plików naprawia się sam (formatowanie przy błędzie zapisu); ustawienia leżą osobno i zostają.

## 13. Hasło, sól, piasek i identyfikator Pico

| Co | Co to jest | Skąd je wziąć | Tajne? |
|---|---|---|---|
| **Hasło strony** | hasło do strony i skryptu; z niego Pico liczy klucz podpisu | ustawiasz w panelu *Ustawienia* | **tak** – nie wklejaj go nigdzie |
| **Sól hasła** | 32 znaki hex mieszane z hasłem; zmienia się przy każdej zmianie hasła | nagłówek strony, LoRa `SOL`, skrypt `--pokaz-ustawienia` | nie |
| **Identyfikator Pico** | 12 znaków z numeru seryjnego układu; stały, nie zmienia się nawet po resecie | nagłówek strony, LoRa `SOL` | nie |
| **Piasek** | 6 znaków losowanych przy każdym `--przygotuj-serwer`; razem z hasłem daje klucz do plików na serwerze | skrypt wypisuje go na końcu; nigdzie nie jest zapisany | podajesz go tylko w `POBIERZ_INTERNET` |

Skrypt pamięta sól pod identyfikatorem Pico, więc zmiana adresu IP przez DHCP niczego nie psuje. Przykład – pierwszy raz, bez połączenia z Pico (sól z nagłówka strony albo `SOL`):

```
py wyslij_firmware.py --przygotuj-serwer komin -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c wezel.yaml --pico-id a1b2c3d4e5f6 --sol 00112233445566778899aabbccddeeff
```

Kolejne razy wystarczy `--pico-id a1b2c3d4e5f6`. Skrypt pyta o hasło dwa razy i na końcu wypisuje piasek, np. `PIASEK: K3M9QX`. Zły piasek albo stare pliki → Pico odpowiada „zły podpis mtnod.txt” i niczego nie zmienia. Po zmianie hasła zmienia się sól – skrypt i przeglądarka to wykryją i ostrzegą.

**Kontrola płytki.** Pico nie wgra firmware innej płytki niż podłączony węzeł (np. pakietu XIAO na Heltec): porównuje nazwę builda z pakietu z tym, co zgłasza węzeł, i model sprzętu. Odmawia od razu, zanim cokolwiek usunie. Świadoma zmiana: przycisk *Pozwól na inną płytkę (1 h)*, LoRa `INNA_PLYTKA:nazwa`, skrypt `--inna-plytka nazwa`. Pico przełożone do innego węzła: przycisk *Zapomnij węzeł* albo `--ustaw KONTROLA_PLYTKI=NIE`.

## 14. Codzienna obsługa

### Przycisk BOOTSEL i dioda LED

| BOOTSEL | Skutek |
|---|---|
| krótkie naciśnięcie (< 2 s) | reset węzła (RTS); Wi-Fi budzi się, jeśli spało; w czasie czuwania POWMAN wyłącza tryb |
| przytrzymanie 30 s | **ustawienia domyślne Pico** i restart (AP *FlasherMeshtasticPico2W* / `12345678`) – pakiet, logi i starty węzła zostają |
| przytrzymanie przy podłączaniu zasilania | tryb wgrywania programu (dysk RP2350) |

| Dioda LED | Znaczenie |
|---|---|
| miga wolno (co 1 s) | Wi-Fi włączone, Pico gotowe |
| miga szybko | wgrywanie do węzła albo odbiór pliku |
| zgaszona | Wi-Fi uśpione (`USPIJ_PICO`) |

### Przebieg wgrywania i czasy

Zwykła aktualizacja trwa ok. 1 min, pełna instalacja z konfiguracją 3–5 min. Nie odłączaj zasilania – a gdyby zanikło, Pico dokończy samo (dziennik etapów, do 3 prób).

1. Odbiór pakietu (ok. 1 min na 2 MB przez Wi-Fi) i sprawdzenie sum kontrolnych.
2. Wejście węzła w bootloader liniami DTR/RTS, rozpoznanie układu.
3. Pełna instalacja: kasowanie flasha (30–60 s) albo instalacja bez kasowania, gdy tablica partycji się zgadza; aktualizacja: tylko obszar programu.
4. Zapis z kontrolą MD5 każdego obrazu.
5. Reset węzła i ponowne połączenie USB.
6. Pełna instalacja: do 60 s czekania na pierwszy start (węzeł formatuje się i generuje klucze).
7. Konfiguracja przez API, na końcu rola i region/preset, zapis i jeden restart węzła.
8. Raport LoRa na kanale komend.

### Strażnik węzła (Brak odpowiedzi)

Każde dane z USB węzła zerują licznik ciszy. Gdy cisza trwa ustawioną liczbę minut (*Brak odpowiedzi węzła*, 5–1440, 0 = wyłączone), Pico najpierw pyta węzeł przez API – cisza nie musi oznaczać awarii. Gdy węzeł nie odpowie: restart USB, reset RTS, na końcu impuls na pinie resetu (najwyżej 3 na dobę). Po powrocie węzła idzie wiadomość LoRa, np. „węzeł nie odpowiadał 35 min – pomógł reset RTS”. Gdy po drugiej stronie kabla w ogóle nie ma urządzenia (węzeł bez zasilania, przerwany kabel), Pico nie męczy USB, tylko od razu daje impuls na pinie resetu.

### Co dzieje się z węzłem – tabela prawdy

| Sytuacja | Węzeł | Logi węzła | Wiadomość LoRa |
|---|---|---|---|
| wgrywanie firmware | bootloader, po zapisie restart | wstrzymane w trakcie, po starcie płyną | wynik wgrania |
| wgranie konfiguracji | sam się restartuje po zapisie | po restarcie płyną | wynik konfiguracji |
| aktualizacja programu Pico | obowiązkowy reset (RTS) po starcie Pico | po resecie płyną | „zaktualizowane X → Y” |
| zwykły restart Pico | bez resetu; gdy milczy 30 s – zamknięcie sesji API, potem reset | bez zmian | – |
| włączenie zasilania | startuje razem z Pico | płyną | raport o włączeniu (po 2 min) |
| sen POWMAN | pracuje normalnie (Pico śpi) | nie są zbierane | zapowiedź snu |
| pobudka pinem GP14 | bez resetu | płyną od razu | „wybudzone pinem GP14” |
| komenda LoRa | bez resetu | z Debug log płyną dalej | odpowiedź na kanale komend |
| strażnik: węzeł nie odpowiada | restart USB → RTS → impuls | – | „węzeł nie odpowiadał X min – pomógł …” |

**Ustawienia domyślne Pico** (przycisk na dole panelu albo BOOTSEL 30 s) przywracają wszystkie ustawienia i zmieniają sól hasła – przeglądarka i skrypt ostrzegą o zmianie soli, to oczekiwane.

## 15. Opcje: POWMAN, termostat, Modbus

Trzy dodatki, domyślnie wyłączone. Gdy są wyłączone, ich piny zostają wolne.

### Tryb POWMAN – głęboki sen Pico

Opcja na rzadkie przypadki oszczędzania energii (np. węzeł solarny). Pico wyłącza rdzenie, pamięć i Wi-Fi i pobiera ok. 0,3–1 mA; **węzeł działa dalej** (jest zasilany niezależnie). W czasie snu Pico nic nie monitoruje i nie odbiera komend.

- **Włączenie:** komenda LoRa `USPIJ_POWMAN` (Pico odpowiada, jak się obudzi), potem `USPIJ_POWMAN:TAK` – sen po 60 s. Odmowa, gdy GP14 jest w stanie wysokim.
- **Pobudka timerem** – ustawienie *POWMAN pobudka* (`POWMAN_TIME`): `0` = bez timera (tylko pin), `12` = co 12 h, `6,18` = o 6:00 i 18:00, `5m` = co 5 minut (tylko do testów).
- **Czuwanie** – *POWMAN czuwanie* (`POWMAN_CZUWANIE`, domyślnie 30 min): po pobudce Pico łączy Wi-Fi, synchronizuje czas i odbiera komendy LoRa. Każda komenda i logowanie na stronę przedłuża czuwanie. Na końcu sprawdza węzeł – zawieszony: odzyskiwanie jak strażnik i raport LoRa; sprawny: bez wiadomości. Potem znów śpi.
- **Pobudka pinem GP14** (stan wysoki z wolnego GPIO węzła przez Remote Hardware; 1 kΩ szeregowo i 4,7 kΩ do GND) – Pico wyłącza tryb POWMAN i pracuje normalnie; LoRa: „wybudzone pinem GP14 – tryb POWMAN wyłączony”.
- **Wyłączenie trybu:** `WLACZ_PICO` w czasie czuwania, przycisk *Wyłącz POWMAN* w ustawieniach, BOOTSEL (gdy Pico nie śpi), przycisk RUN, pobudka pinem.
- **Zanik zasilania:** tryb jest zapamiętany – po włączeniu zasilania Pico zasypia po 30 s (BOOTSEL anuluje).
- **Operacja na firmware wyłącza tryb** (flashowanie, konfiguracja, odbiór pakietu, pobieranie z internetu, aktualizacja Pico) – wpis i wiadomość LoRa. Ponowne włączenie tylko świadomie.

**Ograniczenia:** oszczędza tylko prąd Pico (ok. 40–60 mA → poniżej 1 mA) – węzeł pobiera tyle co zwykle i przy węźle solarnym to zwykle większa część budżetu. W czasie snu nie ma strony, Wi-Fi ani zbierania logów, a komenda LoRa wysłana w czasie snu przepada (wyślij ją w oknie czuwania). Każda pobudka to pełny start Pico (kilkanaście–kilkadziesiąt sekund pełnego poboru), więc krótkie cykle nie mają sensu. Logi po pobudce tylko z włączonym na węźle *Debug log*.

| Tryb pracy Pico | Pobór Pico (5 V, orientacyjnie) |
|---|---|
| praca, Wi-Fi STA połączone | ok. 40–60 mA |
| praca, Wi-Fi w trybie AP | ok. 60–90 mA |
| odbiór pakietu / pobieranie | ok. 80–120 mA (szczyty) |
| Wi-Fi wyłączone (`USPIJ_PICO`) | ok. 20–30 mA |
| POWMAN – sen | ok. 0,3–1 mA |

Przykład: sen 2 h i czuwanie 5 min to średnio ok. 2,5 mA zamiast ok. 50 mA (ok. 5–6 Wh na dobę mniej). Węzeł pobiera niezależnie: Heltec V4 ok. 100–150 mA, XIAO ESP32-S3 + E22P w odbiorze ok. 60–100 mA, przy nadawaniu 1 W szczytowo ok. 0,7–1 A.

**Ręczne wyłączenie przy Pico:** BOOTSEL nie budzi ze snu. Odłącz i podłącz zasilanie, a 5–20 s później krótko naciśnij BOOTSEL (Pico łączy wtedy Wi-Fi i odlicza 30 s do snu). Nie trzymaj go w chwili podłączania (tryb wgrywania programu) ani dłużej niż 20 s (30 s = ustawienia domyślne). Albo: przycisk RUN, albo chwilowe 3,3 V przez 1 kΩ na GP14.

### Termostat (GP15)

Wyjście GP15 (pin 20) steruje grzałką albo wentylatorem – przez MOSFET z poziomem logicznym albo moduł przekaźnika (pin daje 3,3 V i kilka mA; nie podłączaj cewki ani obciążenia bezpośrednio).

| Źródło temperatury | Skąd |
|---|---|
| 0 – wyłączony | pin wolny |
| 1 – Pico | czujnik w strukturze RP2350 – mierzy temperaturę układu, zwykle zawyża o kilka–kilkanaście °C; ustaw ujemną poprawkę według termometru |
| 2 – węzeł | telemetria środowiskowa własnego węzła (czujnik podłączony do węzła) |
| 3 – Modbus | wybrany odczyt Modbus (1–8) |

- **Progi:** *załącz przy* i *wyłącz przy*. Załącz < wyłącz – **grzanie** (np. 2 / 5 °C); załącz > wyłącz – **chłodzenie** (np. 35 / 30 °C). Różnica to histereza (min. 0,5 °C). Między przełączeniami co najmniej 60 s, odczyt czujnika Pico jest wygładzany.
- **Brak odczytu:** gdy pomiarów nie ma dłużej niż ustawiony czas (1–1440 min), wyjście przechodzi w stan awaryjny (wyłączone albo załączone – do wyboru) i pojawia się wpis w zdarzeniach.
- **Wyjście:** domyślnie załączone = stan wysoki (MOSFET); dla modułu przekaźnika aktywnego stanem niskim ustaw *załączone = stan niski*.
- Stan: wiersz na stronie i komenda LoRa `TERMOSTAT`. Każde przełączenie trafia do zdarzeń.
- Skrypt: `TERMOSTAT` (0–3), `TERM_ZALACZ`, `TERM_WYLACZ`, `TERM_BRAK_MIN`, `TERM_BRAK` (WYL/ZAL), `TERM_NISKO`, `TERM_POPRAWKA`, `TERM_MODBUS` (1–8).

### Modbus RTU – czujniki RS485 jako telemetria

Pico odpytuje czujniki RS485 (np. licznik energii SDM120M, stacja pogodowa) przez konwerter TTL↔RS485 i wysyła odczyty do sieci Meshtastic jako telemetrię środowiskową.

**Podłączenie:** UART Pico ma poziomy 3,3 V (to nie RS232). Konwerter najlepiej na 3,3 V (MAX3485, SP3485 albo moduł „TTL to RS485” z automatycznym kierunkiem): GP0 (pin 1) → DI/TXD, GP1 (pin 2) → RO/RXD, GP2 (pin 4) → DE i RE (moduł z automatycznym kierunkiem: nie podłączasz), 3V3_OUT (pin 36) → VCC, GND (pin 3) → GND. Po stronie RS485: A i B do A i B czujnika (plus wspólna masa przy osobnym zasilaniu czujnika). Gdy czujnik nie odpowiada, zamień TXD/RXD. Moduł MAX485 na 5 V podaje 5 V na RO – piny Pico nie tolerują 5 V.

**Ustawienia:** 8N1, 2400–115200 bodów (domyślnie 9600), odpytywanie bez blokowania pętli, CRC i limit 300 ms na odpowiedź. Do 8 odczytów, każdy w formacie:

```
nazwa;adres;funkcja;rejestr;typ;mnożnik;offset;pole;kanał[;do_sieci]
```

- funkcja 3 (holding) albo 4 (input); typ `u16`, `s16`, `u32`, `s32`, `f32` oraz `u32r`, `s32r`, `f32r` (zamienione słowa); wartość = surowa × mnożnik + offset;
- pole – pole telemetrii Meshtastic: `temperature`, `relative_humidity`, `barometric_pressure`, `voltage`, `current`, `wind_direction`, `wind_speed`, `wind_gust`, `rainfall_1h`, `rainfall_24h`, `soil_moisture`, `soil_temperature`, `lux` i inne (`-` = tylko odczyt);
- kanał – kanał Meshtastic, na który idzie telemetria (część odczytów publicznie, część prywatnie); do_sieci 1/0.

Telemetria idzie co `MB_WYSYL` minut (0 = nie wysyłaj). Przykład: `MB1=Temp;1;3;1;s16;0.1;0;temperature;0`. Odczyt może być źródłem termostatu. Stan: strona i LoRa `MODBUS`; brak odpowiedzi czujnika – wpisy w zdarzeniach. Rejestry i typy danych ustawiasz według dokumentacji czujnika. Skrypt: `MODBUS` (TAK/NIE), `MB_BAUD`, `MB_ODPYT`, `MB_WYSYL`, `MB1`…`MB8`. Do testów przy biurku: `narzedzia/modbus_slave_test.py` udaje czujnik.

## 16. Autonaprawa i ochrona ustawień

{{AUTONAPRAWA}}

## 17. Logi węzła do NAS (MQTT i UDP)

{{LOGI}}

## 18. Płytki ESP32-S3

{{PLYTKI}}

## 19. Bezpieczeństwo

- **Strona działa po HTTP** – w sieci lokalnej da się podsłuchać. **Nie przekierowuj portów 80, 4403 ani 49137 na routerze.** Z zewnątrz tylko przez VPN.
- Żądania strony i skryptu są podpisane (HMAC-SHA256, licznik przeciw powtórkom); hasło nie jest wysyłane siecią. Wymuszona zmiana haseł domyślnych, blokada zgadywania hasła, lista dozwolonych adresów.
- Każdy pakiet sprawdzany przed wgraniem (CRC, MD5, płytka, wersja). Konfiguracja węzła w pakietach na Pico jest zaszyfrowana kluczem Pico.
- Komendy LoRa tylko na prywatnym kanale z kluczem 256-bit; ryzykowne z potwierdzeniem `:TAK`.
- **Port 4403 nie ma uwierzytelniania** – włączaj go tylko na czas pracy.
- Klucz HMAC logów i klucz TOTP blokady nigdy nie są pokazywane ani logowane.
- **Nigdy nie publikuj** plików konfiguracji węzła (YAML/`.cfg`), wyników `meshtastic --info`, pakietów `.mtpk`, haseł, soli, piasku, identyfikatora Pico ani adresów MAC. W zgłoszeniach używaj wartości przykładowych: ID `a1b2c3d4e5f6`, sól `00112233445566778899aabbccddeeff`, piasek `K3M9QX`.

Pełny opis: `SECURITY.pl.md`.

## 20. Znane problemy i co zrobić

| Objaw | Co zrobić |
|---|---|
| Węzeł restartuje się przy nadawaniu, w logu brakuje linii | skróć kabel USB, użyj grubszego; sprawdź zasilacz (min. 2,4 A); kondensator 470 µF przy Pico |
| Na XIAO za płytką z PD część startu węzła ginie na USB | Pico to rozpoznaje i nie liczy takich startów do alarmów; to przyczyna sprzętowa |
| Skrypt: „nie można ustalić wersji Pico” | sprawdź adres (`--ip`); Pico przyjmuje program tylko od skryptu swojej wersji – użyj skryptu ze strony Pico |
| Kanał komend „NIE jest bezpieczny” w zdarzeniach | ustaw w węźle prywatny kanał z kluczem 256-bit i podaj jego numer w Pico |
| Komendy LoRa z opóźnieniem do 30 s | włącz na węźle *Debug log* (albo zostaw *Debug log auto* w Pico) |
| Czerwony pasek „za mało gniazd TCP” | wyłącz ruch MQTT albo pośrednika, zamknij zbędne karty strony |
| HAT W5100S bez łącza przy wymuszonej prędkości | kabel skrosowany albo AUTO po obu stronach; po 15 s Pico samo wraca do AUTO |
| Telefon łączy się z AP Pico, ale nie otwiera strony | wejdź ręcznie na `http://192.168.4.1` |
| Wersja PL – brak miejsca na nowe funkcje | kolejne funkcje dopiero po nowym podziale pamięci Pico |
| Pico nie łączy się z siecią domową | po 30 s Pico włącza swój AP – połącz się i sprawdź hasło STA; przy MikroTiku wyłącz steering dla Pico |
| nie pamiętasz hasła strony | BOOTSEL 30 s – ustawienia domyślne (pakiet i logi zostają) |
| strona odpowiada 403 „Strona Pico wyłączona” | LoRa `STRONA:WL`; skrypt działa dalej |
| odpowiedzi LoRa nie dochodzą z daleka | zwiększ hop limit, np. `HOP:5`, potem wróć do 3 |
| „komenda wymaga adresu” | włączona opcja *Kilka Pico na kanale* – wyślij `@adres KOMENDA` (adres podaje `HELP`) |
| komenda krytyczna nie działa, w `HELP` jest `?` | nazwa komendy jest zmieniona w ustawieniach – użyj własnej nazwy |
| „zły podpis mtnod.txt” | zły piasek, inne hasło niż w Pico albo starszy zestaw plików – przygotuj pliki ponownie |
| skrypt: „Brak pliku OTA” | skopiuj `mt-esp32s3-ota.bin` z wydania Meshtastic do folderu albo podaj `--ota PLIK` |
| skrypt: „Za mało miejsca na Pico … nic nie usunięto” | pakiet się nie mieści – użyj zwykłej aktualizacji albo `--tylko-factory` |
| skrypt: „inna płytka” | pakiet dla innej płytki niż węzeł; świadomie: `--inna-plytka nazwa` (1 h) |
| mail: 535 | zły login/hasło albo w skrzynce wyłączony dostęp przez programy pocztowe (SMTP) |
| BROWNOUT w zdarzeniach | chwilowy spadek napięcia – mocniejszy zasilacz, krótszy kabel, kondensator 220–470 µF przy VSYS |
| węzeł nie dostaje zasilania na płytce z kluczem TPS | odwrotny rodzaj impulsu: TPS2553 = „impuls 0 V (stan niski)”, TPS2552D = „impuls 3,3 V (stan wysoki)” |
| po wymianie modułu Ethernet ten sam adres IP | adres MAC pochodzi z Pico, nie z modułu – to normalne |
| Ethernet nie wstaje po przełożeniu Pico na inną płytkę | zły *Moduł Ethernet* w ustawieniach – Pico włączyło awaryjnie Wi-Fi; popraw typ modułu |
| kompilacja: `undefined reference to __real_lfs_...` | brak `platform.local.txt` w folderze rdzenia 6.3.2 |
| Pico samo się zrestartowało | zdarzenia Pico pokażą przyczynę i ostatni krok; przerwane wgrywanie Pico dokończy samo |

**Zgłaszanie błędów:** podaj wersję z datą kompilacji (nagłówek strony) i dołącz pobrane „Zdarzenia Pico”. Adresy z wpisów strażnika i HardFaulta zamienisz na nazwy funkcji: `python narzedzia/adres.py zdarzenia.txt pico2w_flasher_1.10.a_PL.elf`. Przed wysłaniem usuń prywatne dane.


## Dodatek A. Komendy LoRa – pełna lista

Komendy działają tylko na prywatnym kanale komend z kluczem 256-bit; wielkość liter nie ma znaczenia. Przed komendą można dać adres: `@adres KOMENDA` (jedno Pico) albo `@* KOMENDA` (wszystkie). Komendy ryzykowne wymagają drugiej wiadomości z `:TAK` – pierwsza tylko pyta. Nazwy pierwszych pięciu komend i ośmiu komend krytycznych (oznaczone ★) zmienisz w ustawieniach – zmieniona nazwa wyłącza domyślną.

| Komenda | Działanie |
|---|---|
| `WLACZ_PICO` | budzi Wi-Fi w zapisanym trybie; w czasie czuwania POWMAN wyłącza tryb POWMAN |
| `USPIJ_PICO` | wyłącza Wi-Fi (mniej prądu i ruchu w eterze); USB, logi i LoRa działają dalej |
| `WLACZ_TRYB_AP` | tymczasowy stały AP (ustawienia się nie zmieniają; do restartu albo `WYLACZ_TRYB_AP`) |
| `WYLACZ_TRYB_AP` | powrót do trybu Wi-Fi z ustawień |
| `TEMP_PICO` | temperatura i czas pracy Pico |
| `HELP` | kilka wiadomości: komendy, ustawienia, stan Wi-Fi, strażnik i POWMAN, internet; pokazuje, które Pico słuchają na kanale |
| `WERSJE` | firmware węzła (odczyt na żywo), ostatnie wgranie przez Pico, OTA, wersja Pico, ostatnia konfiguracja |
| `ZASOBY` | stan zasobów Pico: RAM, obciążenie rdzeni, flash, ostrzeżenia |
| `PAKIETY` | lista pakietów na Pico (który jest pewny, wersje) |
| `SOL` | sól hasła i identyfikator Pico (dla skryptu `--przygotuj-serwer`); domyślnie wyłączona, ustaw własną nazwę |
| `STRONA` / `STRONA:WL` / `STRONA:WYL` | stan / włączenie / wyłączenie strony WWW (skrypt działa zawsze) |
| ★ `PORT_WEZLA` / `:2h` / `:0` | stan / włączenie portu węzła 4403 na czas (m, h, d; max 7d) / wyłączenie |
| ★ `RESTART_PICO` → `RESTART_PICO:TAK` | restart Pico za 30 s |
| ★ `DOWNGRADE` / `:TAK` / `:NIE` | stan / jednorazowa zgoda na starszą wersję (24 h) / cofnięcie zgody; `DOWNGRADE:TAK:NVS` – z kasowaniem NVS |
| `USPIJ_POWMAN` → `USPIJ_POWMAN:TAK` | głęboki sen POWMAN za 60 s |
| ★ `POBIERZ_INTERNET:typ:PIASEK` | pobranie z własnego serwera; typ: `pelna`, `aktualizacja`, `pico` |
| ★ `AKTUALIZUJ_INTERNET` | wgranie pobranego pakietu |
| ★ `INNA_PLYTKA` / `INNA_PLYTKA:nazwa` | stan kontroli płytki / jednorazowa zgoda (1 h) na firmware innej płytki |
| ★ `USUN_PAKIET` → `USUN_PAKIET:TAK` | usunięcie pakietu firmware z Pico |
| ★ `WGRAJ_PEWNY:FULL` / `:UPDATE` / `:KONFIG` / `:OTA` | wgranie z pakietu pewnego: pełna instalacja (3–5 min), sam program, ustawienia, OTA; `WGRAJ_PEWNY:UPDATE:NVS` – z kasowaniem NVS |
| `PRZYWROC_KOPIE:TAK` / `:PEWNA` / `:WYMUS` | przywrócenie ustawień węzła z kopii A / z kopii pewnej B / także z innego modelu albo wersji |
| `KASUJ_NVS:TAK` / `:WGRANIE` / `:NIE` | kasowanie NVS węzła teraz / przy najbliższym wgraniu / odwołanie |
| `BLOKADA` / `BLOKADA:WL 123456` / `BLOKADA:WYL 123456` | stan / włączenie / wyłączenie blokady konfiguracji; kod z aplikacji TOTP, zawsze z adresem `@Pico` |
| `AWARIA` / `AWARIA:STOP` | stan trybu awaryjnego węzła / przerwanie |
| `WYSLIJ_LOGI` | komplet logów mailem teraz; wynik przez LoRa |
| `TERMOSTAT` | stan termostatu (źródło, temperatura, wyjście) |
| `MODBUS` | odczyty Modbus |

**Ustawienia przez LoRa** (`KLUCZ:wartość` albo `KLUCZ=wartość`; wartość ze spacjami w cudzysłowie):

| Klucz | Wartość |
|---|---|
| `AP_SSID` | 1–32 znaki |
| `AP_PWD` | 12–63 znaki, inne niż domyślne |
| `STA_SSID` | 1–32 znaki |
| `STA_PWD` | puste albo 8–63 znaki |
| `MODE_WIFI` | `AP` / `STA` |
| `TRYB_SIECI` | `wifi` / `eth` / `oba` / `brak` |
| `IPW`, `IPE` | stały adres Wi-Fi / Ethernet: `ip/maska,brama[,dns]`, `-` = DHCP |
| `FILTR_NODE` | 2–10 węzłów hex albo `*` |
| `IP_DOZWOLONE` | np. `192.168.50.98,192.168.50.*`, puste = wszystkie |
| `ADRES_URL` | adres `mtnod.txt`, puste = brak |
| `BRAK_ODPOWIEDZI` | minuty 5–1440, 0 = wyłączone |
| `OCHRONA` | `MIN` / `SREDNI` / `MAX` / `WYLACZ` |
| `ETH_SPI` | zegar SPI modułu Ethernet: 4 / 10 / 20 / 30 MHz |
| `W5100S_SZYBKO` | `WL` / `WYL` – szybki (ciągły) tryb SPI sterownika W5100S |
| `POWMAN_TIME` | `0` / `12` / `6,18` / `30m` |
| `POWMAN_CZUWANIE` | minuty |
| `HOP` | 0–7 |

Przez LoRa **nie zmienisz** hasła strony, kanału komend, pinu resetu, modułu Ethernet ani opcji Debug log auto – tylko na stronie albo skryptem. Hasła ustawione przez LoRa wracają w potwierdzeniu otwartym tekstem, dlatego kanał komend musi być prywatny, a filtr nadawców ustawiony.

## Dodatek B. Skrypt – wszystkie opcje

Opisy jak w pomocy skryptu (`py wyslij_firmware.py -h`). Na Windows uruchamiasz `py wyslij_firmware.py …`, na Linuksie `python3 wyslij_firmware.py …`.

| Opcja | Działanie |
|---|---|
| `--bez-kolorow` | wylacz kolory w konsoli (od 1.01.g) |
| `-f, --firmware FIRMWARE` | firmware-*.bin = aktualizacja (sam program); firmware-*.factory.bin = pelna instalacja |
| `-c, --config PLIK` | konfiguracja: .yaml (meshtastic --export-config) albo .cfg (kopia z Androida) |
| `--tylko-konfiguracja [PLIK]` | wyslij tylko konfiguracje do dzialajacego wezla (bez flashowania); plik mozna podac tu albo przez -c |
| `--pokaz-konfiguracje [PLIK]` | tylko pokaz, co zostanie wyslane (nic nie wysyla); plik mozna podac tu albo przez -c |
| `--ip IP` | adres Pico (domyslnie 192.168.4.1) |
| `--token TOKEN` | haslo Pico (to samo co do strony); bez --token skrypt pyta i pamieta tylko sesje (30 min) |
| `--tylko-wyslij` | tylko wyslij pakiet, bez flashowania |
| `--inna-plytka NAZWA` | jednorazowa zgoda (1 h) na firmware innego niz zglasza wezel, np. --inna-plytka heltec-v4 (nazwa jak w pliku firmware-NAZWA-wersja; Pico odmawia, gdy pakiet jest dla innej plytki) |
| `--tylko-factory` | factory.bin bez kasowania calego flasha (czysci NVS) - wymaga -c PLIK z konfiguracja |
| `--tylko-ota` | tylko mt-<mcu>-ota.bin (albo --ota PLIK) w partycji ota_1, bez kasowania; wymaga -f firmware-....mt.json (adres partycji) - firmware nie jest wgrywane |
| `--ota PLIK` | wlasny plik OTA zamiast domyslnego mt-<mcu>-ota.bin z folderu firmware |
| `--reset-ustawien` | czysci NVS i otadata, wgrywa swiezy LittleFS, program zostaje - wymaga -c PLIK z konfiguracja |
| `--przyklady` | pokaz przyklady uzycia, tryby i wymagane pliki |
| `--restart-pico` | zrestartuj Pico (wymaga tokenu) i zakoncz |
| `--pokaz-ustawienia` | pokaz ustawienia Pico (bez hasel i tokenu) |
| `--pokaz-pin` | PIN awaryjny Bluetooth (staly PIN, ktory Pico ustawia w trybie awaryjnym po instalacji bez konfiguracji); liczony lokalnie z hasla strony i soli (--sol, --pico- id albo zapamietana), bez wysylania czegokolwiek |
| `--pico-id ID` | identyfikator Pico (12 znakow) - sol z pamieci skryptu, bez polaczenia z Pico |
| `--sol SOL` | sol hasla Pico (32 znaki hex) do --przygotuj-serwer bez polaczenia z Pico; odczyt: strona Pico (u gory), komenda LoRa soli (nazwa z ustawien) albo --pokaz- ustawienia |
| `--ustaw KLUCZ=WARTOSC` | zmien ustawienie Pico (mozna kilka razy), np. --ustaw BRAK_ODPOWIEDZI=30; lista kluczy: --przyklady |
| `--test-zew-flash` | test zewnetrznego flasha (GP4-GP7): wykrycie, test zapisu/odczytu, przy bledzie formatowanie; wynik OK wlacza uklad |
| `--wgrane-wersje` | pokaz wersje: Pico, firmware na wezle (wedlug wezla), pakiet na Pico i historia wgran |
| `--pakiety` | lista pakietow na Pico (najwyzej dwa; jeden moze byc oznaczony jako pewny) |
| `--z-pakietu KTORY` | wgraj pakiet zapisany na Pico: 1, 2, ostatni albo pewny; z --tylko-ota samo OTA, z --tylko-konfiguracja same ustawienia, z --update sam program (pakiet dzielony, bez kasowania) - bez wysylania plikow |
| `--downgrade [wl\|wyl]` | 'wl' / 'wyl' - wlacza (24 h) albo wylacza downgrade na Pico. Bez wartosci: zgoda na starsza wersje TYLKO dla tej operacji: --update (sam program), --tylko-ota, --tylko-konfiguracja, --pico-fw. Pelna instalacja (factory) starszej wersji tylko z --downgrade-factory |
| `--downgrade-factory` | zgoda na PELNA instalacje (kasowanie calego flasha) starszej wersji - tylko dla tej operacji |
| `--update` | z --z-pakietu: aktualizacja samego programu z pakietu dzielonego (bez kasowania, ustawienia zostaja) |
| `--oznacz-pewny KTORY` | oznacz pakiet (1, 2, ostatni) jako pewny - zostaje przy nowych pakietach; tylko pelny pakiet wgrany z Pico, a dzialajacy na wezle tylko z --wymus (Pico sprawdza wersje i plytke) |
| `--odznacz-pewny [KTORY]` | zdejmij oznaczenie pewny (bez wartosci - z pakietu pewnego; albo 1, 2, ostatni) |
| `--usun-pakiet [KTORY]` | usun pakiet firmware z Pico - wiecej miejsca na logi. Bez wartosci: ostatni (nie pewny); albo 1, 2, ostatni, pewny (pewny - najpierw --odznacz-pewny) |
| `--kasuj-nvs` | skasuj NVS wezla (parowania BT, certyfikat HTTPS, licznik restartow; konfiguracja zostaje). Samo: od razu (wezel na chwile w trybie programowania). Z operacja (--z-pakietu, -f, --update, --downgrade): przy tym wgraniu, po zapisie programu |
| `--przywroc-kopie` | przywroc ustawienia wezla z kopii Pico (ustawienia, kanaly, moduly, wlasciciel, klucze; wezel sie zrestartuje). Z --wymus: takze gdy kopia jest z innego modelu plytki albo z nowszej/innej glownej wersji firmware |
| `--pewna` | z --przywroc-kopie: z kopii pewnej B (stan, ktory przetrwal 24 h) zamiast biezacej A |
| `--logi-mail` | Pico wysle teraz komplet logow mailem (tez przy wylaczonej wysylce automatycznej) i zakoncz |
| `--logi [FOLDER]` | pobierz z Pico 3 logi (log wezla: tylko nowe od ostatniego --logi - caly: --full-logi; zdarzenia Pico, 2 ostatnie starty wezla) do FOLDER (domyslnie nowy folder logi_pico_RRRRMMDD_GGMM) i zakoncz |
| `--full-logi [FOLDER]` | jak --logi, ale caly log wezla z flasha Pico (--logi daje tylko nowe wpisy od ostatniego pobrania skryptem) |
| `--pico-fw PLIK.bin` | aktualizacja programu Pico przez Wi-Fi (plik .bin z Arduino IDE: Szkic -> Eksportuj skompilowany plik) |
| `--wymus` | wyslij pakiet nawet jesli identyczny jest juz na Pico |
| `--version` | wersja skryptu |
| `--zapisz PLIK` | krok 1 z 2: tylko zbuduj pakiet i zapisz do pliku, nic nie wysylaj (np. gdy masz internet, ale nie masz polaczenia z Pico) - przyklad na dole |
| `--wyslij-pakiet PLIK` | krok 2 z 2: wyslij pakiet zapisany wczesniej przez --zapisz (bez internetu i bez biblioteki meshtastic, np. polaczony z Wi-Fi Pico) - przyklad na dole |
| `--przygotuj-serwer FOLDER` | zbuduj w FOLDER pliki do aktualizacji przez internet (pelna.mtpk, aktualizacja.mtpk, pico.bin) i podpisany mtnod.txt - wgraj caly folder na swoj serwer WWW; nic nie wysyla do Pico (szczegoly: --przyklady) |
| `--venv VENV` | srodowisko Pythona z biblioteka meshtastic (domyslnie ukryty podfolder .pico_meshtastic_env obok skryptu) |
| `--pre` | instaluj takze wersje testowe meshtastic (alpha/beta) - dla firmware alpha/beta |
| `--bez-aktualizacji, --no-update, --no_update` | nie aktualizuj meshtastic (np. bez internetu) - uzyj tego, co jest w venv |
| `--aktualizuj, --update-libs` | wymus aktualizacje bibliotek teraz (domyslnie najwyzej raz na dobe) |

**Klucze `--ustaw`** (można podać kilka razy; separator `=` albo `:`; Pico sprawdza wartości tak samo jak w panelu i restartuje się tylko po zmianie Wi-Fi albo trybu sieci):

| Klucz | Znaczenie i wartości |
|---|---|
| `AP_SSID` | nazwa sieci AP |
| `AP_PWD` | haslo AP |
| `STA_SSID` | siec STA |
| `STA_PWD` | haslo sieci STA |
| `MODE_WIFI` | tryb Wi-Fi AP/STA |
| `KANAL` | kanal komend LoRa (tylko prywatny, klucz 256-bit) |
| `FILTR_NODE` | dozwoleni nadawcy |
| `ADRES_URL` | adres mtnod.txt |
| `BRAK_ODPOWIEDZI` | minuty bez odpowiedzi wezla (0 = wylaczone) |
| `OCHRONA` | poziom ochrony: WYLACZ / MIN (tylko zapis) / SREDNI (USB, RTS, impuls, konfiguracja) / MAX (+ wgranie pakietu) |
| `AUTO_LIMIT` | limit wgran autonaprawy: RAZ (kolejne po potwierdzeniu) / DOBA (najwyzej raz na dobe) |
| `RESET_STAN` | stan aktywny pinu resetu |
| `RESET_CZAS` | czas impulsu resetu (s) |
| `POWMAN_TIME` | POWMAN pobudka: 0 / co h / godziny 6,18 / minuty 30m (min. 5m) |
| `POWMAN_CZUWANIE` | POWMAN czuwanie po pobudce (min) |
| `NAPIECIE_KOREKTA` | korekta pomiaru napiecia VSYS (V, -1.00 do 1.00) |
| `NAPIECIE_PROG` | prog ostrzezenia o niskim napieciu (V, 0 = wylaczony) |
| `TRYB_SIECI` | tryb sieci: wifi / eth (Ethernet) / oba / brak (tylko LoRa) |
| `IPW` | staly adres Wi-Fi: ip/maska,brama[,dns], np. 192.168.50.40/24,192.168.50.1; - = DHCP |
| `IPE` | staly adres Ethernet, format jak IPW; - = DHCP |
| `PORT_WEZLA` | port TCP 4403 do wezla (aplikacja / --host / VCOM, siec lokalna): 0 = wylaczony, 30m / 2h / 1d, max 7d |
| `IP_DOZWOLONE` | dozwolone IP w trybie STA, np. 192.168.50.98,192.168.50.* (puste = wszystkie) |
| `INTERNET_TEST` | nazwa do sprawdzania internetu po bledzie uslugi, np. google.com (puste = wylaczone) |
| `SYSLOG` | serwer syslog dla zdarzen Pico: adres albo nazwa[:port] (puste = wylaczony) |
| `SYSLOG_STARTY` | syslog: pelne starty wezla TAK / NIE |
| `KOMENDA_WLACZ` | komenda: wlacz Wi-Fi |
| `KOMENDA_USPIJ` | komenda: uspij (Wi-Fi off) |
| `KOMENDA_AP_WLACZ` | komenda: staly AP wlacz |
| `KOMENDA_AP_WYLACZ` | komenda: staly AP wylacz |
| `KOMENDA_TEMP` | komenda: temperatura |
| `MODUL_ETH` | modul Ethernet: W5500 (mini, SPI1 GP8-13) / W5100S (HAT, SPI0 GP16-21, szybki) / W5100S_AWARYJNY (HAT, bajt po bajcie) |
| `ETH_INT` | Ethernet: przerwanie z pinu INT modulu TAK / NIE (NIE = odpytywanie modulu z timera) |
| `DEBUG_LOG_AUTO` | security.debug_log_api_auto_enabled: TAK / NIE |
| `ZASOBY_LORA` | ostrzezenia zasobow przez LoRa: TAK / NIE |
| `LOGI_FLASH` | zapis logow wezla do flasha (skompresowane): TAK / NIE (tylko RAM) |
| `ZEW_FLASH` | zewnetrzny flash SPI na GP4-GP7: AUTO / WYL |
| `ZEW_FLASH_SPI` | zegar SPI zewnetrznego flasha (MHz): 4 / 10 / 20 / 30 |
| `FILTR_LOGOW` | linie z tymi fragmentami (po ;) nie trafiaja do flasha; puste = pelne logi |
| `KONTROLA_PLYTKI` | kontrola plytki przed wgraniem (firmware z pakietu = to, co zglasza wezel): TAK / NIE |
| `MAIL` | logi mailem: modul TAK / NIE (TAK wymaga serwera, loginu, hasla i odbiorcy) |
| `MAIL_SERWER` | logi mailem: serwer SMTP z TLS (np. smtp.gmail.com, port 465; serwer:port) |
| `MAIL_LOGIN` | logi mailem: login = adres nadawcy |
| `MAIL_HASLO` | logi mailem: haslo (najlepiej haslo aplikacji; nie jest pokazywane) |
| `MAIL_DO` | logi mailem: odbiorca (kilka po przecinku) |
| `TERMOSTAT` | termostat GP15 (pin 20): 0 = wylaczony, 1 = temperatura Pico, 2 = czujnik wezla, 3 = odczyt Modbus |
| `TERM_MODBUS` | termostat: numer odczytu Modbus 1-8 (gdy TERMOSTAT=3) |
| `MODBUS` | Modbus RS485 (GP0 TX, GP1 RX, GP2 DE/RE): TAK / NIE |
| `MB_BAUD` | Modbus: predkosc 2400-115200 (8N1) |
| `MB_ODPYT` | Modbus: odpytywanie czujnikow co ... s (5-3600) |
| `MB_WYSYL` | Modbus: telemetria do sieci co ... min (0 = nie wysylaj) |
| `TERM_ZALACZ` | termostat: zalacz przy (C); nizej niz TERM_WYLACZ = grzalka, wyzej = wentylator |
| `TERM_WYLACZ` | termostat: wylacz przy (C); roznica progow = histereza, min. 0.5 C |
| `TERM_BRAK_MIN` | termostat: po ilu minutach bez odczytu stan awaryjny (1-1440) |
| `TERM_BRAK` | termostat: wyjscie przy braku odczytu: WYL / ZAL |
| `TERM_NISKO` | termostat: zalaczone = stan niski (modul przekaznika): TAK / NIE |
| `TERM_POPRAWKA` | termostat: poprawka czujnika Pico w C (-20..20, zwykle ujemna) |
| `MAIL_ALARM` | mail po blednym hasle albo dostepie spoza listy IP (z adresem IP): TAK / NIE |
| `MAIL_KOMPLET` | komplet logow mailem: 7 = po restarcie wezla i co tydzien, 1 = i codziennie, 0 = tylko po restarcie wezla, -2 = bez kompletow, tylko nowe logi (po 1/3 miejsca i przed rotacja), -1 = automatycznie nic (tylko --logi-mail, LoRa WYSLIJ_LOGI, przycisk) |
| `HOP` | hop limit odpowiedzi LoRa Pico (0-7, domyslnie 3) |
| `STRONA` | strona WWW w przegladarce: WL / WYL (skrypt dziala zawsze) |
| `BLOKADA` | blokada konfiguracji wezla: WL / WYL (WL = zmiany poza Pico cofane do kopii A; wlacza kopie ustawien) |
| `BLOKADA_CO` | blokada: sprawdzanie ustawien wezla co ... min (10-1440, domyslnie 60) |
| `BLOKADA_PROBY` | blokada: po ilu zlych kodach LoRa pauza 24 h (1-10, domyslnie 3) |
| `RUCH_TRYB` | Ruch MQTT: tryb filtra SCISLY (tylko dopuszczone linie + probka co 200.) / LUZNY (wszystko poza pomijanymi) |
| `RUCH_PRZEPUSC` | Ruch MQTT: dopuszczone linie, fragmenty po ; (puste = lista domyslna; maja pierwszenstwo) |
| `RUCH_FILTR` | Ruch MQTT: pomijane linie, fragmenty po ; (puste = lista domyslna, - = nic nie pomijaj) |
| `AP_KANAL` | kanal AP Wi-Fi 1-13 (domyslnie 1; przy STA AP pracuje na kanale tamtej sieci) |
| `MB1 … MB8` | odczyt Modbus 1–8: nazwa;adres;funkcja(3/4);rejestr;typ;mnoznik;offset;pole;kanal;do_sieci(1/0) (puste = brak) |

## Dodatek C. Przykłady użycia

### Komendy LoRa

| Wiadomość na kanale komend | Co się stanie |
|---|---|
| `HELP` | lista komend i stan każdego Pico na kanale |
| `@c3d4 WERSJE` | wersje firmware i Pico tylko z Pico o adresie c3d4 |
| `TEMP_PICO` | temperatura i czas pracy |
| `PAKIETY` | jakie pakiety leżą na Pico i który jest pewny |
| `@c3d4 WGRAJ_PEWNY:UPDATE` | węzeł dostaje sprawdzony program z pakietu pewnego, ustawienia zostają |
| `@c3d4 WGRAJ_PEWNY:FULL` | pełna instalacja z pakietu pewnego (3–5 min), potem konfiguracja |
| `@c3d4 PRZYWROC_KOPIE:TAK` | ustawienia węzła wracają z kopii A |
| `@c3d4 PRZYWROC_KOPIE:PEWNA` | ustawienia wracają z kopii pewnej B (stan sprzed 24 h) |
| `@c3d4 BLOKADA:WL 123456` | blokada konfiguracji włączona (kod z aplikacji TOTP) |
| `@c3d4 DOWNGRADE:TAK` | przez 24 h wolno wgrać starszą wersję (np. z telefonu) |
| `@c3d4 PORT_WEZLA:2h` | port 4403 otwarty na 2 h – aplikacja Meshtastic przez sieć |
| `@c3d4 PORT_WEZLA:0` | port 4403 zamknięty od razu |
| `ADRES_URL:https://twoj-serwer/komin/mtnod.txt` | adres pliku z pakietami na własnym serwerze |
| `@c3d4 POBIERZ_INTERNET:aktualizacja:K3M9QX` | Pico pobiera aktualizację z serwera (piasek z `--przygotuj-serwer`) |
| `@c3d4 AKTUALIZUJ_INTERNET` | wgranie pobranego pakietu |
| `USPIJ_PICO` / `WLACZ_PICO` | Wi-Fi Pico wyłączone / włączone |
| `@c3d4 USPIJ_POWMAN` → `@c3d4 USPIJ_POWMAN:TAK` | Pico podaje, kiedy się obudzi, potem zasypia po 60 s |
| `AP_SSID:"Komin Pico"` | nowa nazwa sieci AP (cudzysłów, bo jest spacja) |
| `FILTR_NODE:04a9d917,9c0d1e2f` | komendy tylko od tych dwóch węzłów |
| `BRAK_ODPOWIEDZI:30` | strażnik reaguje po 30 min milczenia węzła |

### Skrypt

Pełna instalacja z konfiguracją, Pico w sieci domowej:

```
py wyslij_firmware.py -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c komin.yaml --ip pico-flasher.local
```

Zwykła aktualizacja (ustawienia zostają), po niej logi:

```
py wyslij_firmware.py -f firmware-heltec-v4-2.8.4.xxx.bin --logi
```

Dwa kroki, gdy komputer nie ma naraz internetu i połączenia z Pico (Pico w trybie AP):

```
py wyslij_firmware.py -f firmware-...factory.bin -c komin.yaml --zapisz pakiet.mtpk
py wyslij_firmware.py --wyslij-pakiet pakiet.mtpk                  (wyślij i wgraj)
py wyslij_firmware.py --wyslij-pakiet pakiet.mtpk --tylko-wyslij   (tylko wyślij, wgranie z przycisku)
```

Sama konfiguracja i podgląd, co zostanie wysłane:

```
py wyslij_firmware.py --pokaz-konfiguracje -c komin.yaml
py wyslij_firmware.py --tylko-konfiguracja -c komin.yaml
```

Pakiety na Pico – lista, wgranie pakietu pewnego, oznaczenie, usunięcie:

```
py wyslij_firmware.py --pakiety
py wyslij_firmware.py --z-pakietu pewny --update
py wyslij_firmware.py --oznacz-pewny ostatni
py wyslij_firmware.py --usun-pakiet 2
```

Przywrócenie ustawień węzła i kasowanie NVS:

```
py wyslij_firmware.py --przywroc-kopie
py wyslij_firmware.py --przywroc-kopie --pewna
py wyslij_firmware.py --kasuj-nvs
```

Zejście do starszej wersji (jednorazowo) i zgoda na 24 h:

```
py wyslij_firmware.py -f firmware-heltec-v4-2.7.26.xxx.bin --downgrade
py wyslij_firmware.py --downgrade wl
```

Aktualizacja programu Pico:

```
py wyslij_firmware.py --pico-fw pico2w_flasher_1.10.a_PL.bin --ip pico-flasher.local
```

Pliki na własny serwer (węzeł i osobno program Pico):

```
py wyslij_firmware.py --przygotuj-serwer komin -f firmware-heltec-v4-2.8.4.xxx.factory.bin -c komin.yaml --pico-id a1b2c3d4e5f6
py wyslij_firmware.py --przygotuj-serwer komin --pico-fw pico2w_flasher_1.10.a_PL.bin --pico-id a1b2c3d4e5f6
```

Ustawienia Pico ze skryptu:

```
py wyslij_firmware.py --pokaz-ustawienia
py wyslij_firmware.py --ustaw OCHRONA=MAX --ustaw AUTO_LIMIT=RAZ
py wyslij_firmware.py --ustaw BLOKADA=WL
py wyslij_firmware.py --ustaw "ADRES_URL=https://serwer/komin/mtnod.txt" --ustaw FILTR_NODE=04a9d917,6ecc4f80
py wyslij_firmware.py --ustaw MAIL_SERWER=smtp.example.com --ustaw MAIL_LOGIN=pico@example.com --ustaw MAIL_HASLO=... --ustaw MAIL_DO=ja@example.com
py wyslij_firmware.py --ustaw TERMOSTAT=1 --ustaw TERM_ZALACZ=2 --ustaw TERM_WYLACZ=5
py wyslij_firmware.py --ustaw MODBUS=TAK --ustaw "MB1=Temp;1;3;1;s16;0.1;0;temperature;0"
```

Logi i inne:

```
py wyslij_firmware.py --logi                   (nowe logi do folderu logi_pico_RRRRMMDD_GGMM)
py wyslij_firmware.py --full-logi              (cały log węzła z flasha Pico)
py wyslij_firmware.py --logi-mail              (komplet logów mailem teraz)
py wyslij_firmware.py --wgrane-wersje          (wersje i historia wgrań)
py wyslij_firmware.py --test-zew-flash         (test zewnętrznego flasha)
py wyslij_firmware.py --restart-pico
py wyslij_firmware.py --przyklady              (wszystkie przykłady skryptu)
```

---

Schematy i zdjęcia: rysunki i zdjęcia własne projektu, licencja MIT. Kod osób trzecich w łatkach rdzenia zachowuje własne licencje (`NOTICE.md`).
