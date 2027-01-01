# Pico2W flasher – opiekun węzła Meshtastic

🇬🇧 [English version](README.md)

**Wersja 1.10.a** · Pomysłodawca: Rafał Cichosz (rpc) · Kodowanie: Claude Opus 5.5 · Licencja: MIT

![Zestaw: zasilanie PoE, Pico 2 W na płytce z W5500 i węzeł Heltec V4](docs/Zdjecia/zestaw_poe_pico_heltec_v4.jpg)

## Koniec z drabiną

Węzeł Meshtastic najlepiej działa wysoko – na maszcie, dachu, kominie. Ale gdy aktualizacja pójdzie źle, ktoś musi po niego wejść. Meshtastic nie zrobi zdalnie pełnej instalacji.

**Pico2W flasher to Twoje zdalne ręce przy węźle.** Mała, tania płytka Raspberry Pi Pico 2 W, połączona z węzłem jednym kablem USB. Siedzi obok niego i:

- 🔧 **naprawia węzeł przez sieć** – jeden przycisk *Wgraj* i węzeł wraca do sprawdzonej wersji;
- 🛡️ **sam pilnuje węzła** – gdy ten zamilknie, wpadnie w pętlę restartów albo zawiśnie mu aktualizacja, Pico sam go przywraca;
- 🔒 **chroni ustawienia** – gdy ktoś je zmieni bez Twojej wiedzy, Pico cofa je z kopii;
- 📋 **zbiera logi** – także te, których aplikacja Meshtastic nie pokazuje – i wysyła je mailem albo na Twój serwer;
- 📡 **słucha komend LoRa** – nawet gdy sieć padnie, inny węzeł w zasięgu może wydać Pico polecenie.

Działa ze **zwykłym firmware Meshtastic** – w węźle niczego nie przerabiasz. Strona, komendy i skrypt są **po polsku albo po angielsku** – do wyboru.

## Na start wystarczy Pico, kabel i węzeł

Bez lutowania, bez dodatkowych płytek. Potrzebujesz tylko:

- **Raspberry Pi Pico 2 W**,
- **krótkiego kabla USB** do węzła,
- **zasilacza 5 V** i rozdzielacza USB-C z gniazdem **PD** – jeden zasilacz zasila wtedy Pico i węzeł naraz.

Pico łączy się z Twoim domowym Wi-Fi albo tworzy własne. Tyle wystarczy, żeby zdalnie wgrywać węzeł, zbierać logi i pilnować go na co dzień.

| Rozdzielacz USB-C z PD – wariant USB-C | Wariant USB-A | Tak wygląda w sklepie |
| --- | --- | --- |
| ![Rozdzielacz USB-C z PD, wariant USB-C](docs/Zdjecia/przejsciowka_pd_usbc.jpg) | ![Rozdzielacz USB-C z PD, wariant USB-A](docs/Zdjecia/przejsciowka_pd_usba.jpg) | ![Opakowanie rozdzielacza](docs/Zdjecia/przejsciowka_pd_opakowanie.jpg) |

Oba warianty są sprawdzone w praktyce.

> 💡 Kabel między Pico a węzłem – **jak najkrótszy**, zasilacz – **pełne 5 V**. Wtedy węzeł nie restartuje się przy nadawaniu.

**Sprawdzone węzły:** XIAO ESP32-S3 i Heltec V4.3. Powinny działać też inne płytki ESP32-S3 z wbudowanym USB. Nie pasują płytki z osobnym układem USB (CP2102, CH340) i układy inne niż ESP32-S3. Lista: [PLYTKI.md](PLYTKI.md).

## Pierwsze uruchomienie

### Wgraj program do Pico

1. Pobierz z [Releases](https://github.com/rpce/pico2w-meshtastic-flasher/releases) plik `pico2w_flasher_1.10.a_PL.uf2`.
2. Przytrzymaj przycisk **BOOTSEL** na Pico i podłącz je do komputera. Pojawi się dysk RP2350.
3. Skopiuj plik na ten dysk. Pico samo się uruchomi.

### Z telefonu – bez komputera

1. Połącz się z Wi-Fi **FlasherMeshtasticPico2W** (hasło `12345678`).
2. Otwórz w przeglądarce `http://192.168.4.1` i zaloguj się hasłem `MojeBezpieczneHaslo123`. Pico od razu poprosi o własne hasła.
3. Podłącz węzeł kablem USB do Pico.
4. Pobierz firmware swojego węzła ze strony Meshtastic, naciśnij **Wgraj plik** i wskaż pobrany plik. Pico samo zrobi z niego pakiet.
5. Gdy węzeł działa, oznacz pakiet jako **pewny**. Od teraz Pico zawsze ma czym go naprawić.

> Telefon pokazuje przy sieci Pico „brak internetu”? To normalne – po prostu wpisz adres ręcznie.

### Z komputera – skrypt

Skrypt pobierzesz prosto ze strony Pico (przycisk *Pobierz skrypt*). Potrzebny jest tylko Python 3 – resztę skrypt zainstaluje sobie sam przy pierwszym uruchomieniu. Hasło strony pyta raz i nigdzie go nie zapisuje.

```
py wyslij_firmware.py --wgrane-wersje
```
Pico się przedstawia: jaką ma wersję, co jest na węźle i co ostatnio wgrywano.

```
py wyslij_firmware.py -f firmware-heltec-v4-2.8.4.xxx.bin
```
Aktualizacja węzła – ustawienia zostają. Skrypt wysyła plik, Pico go sprawdza i wgrywa.

```
py wyslij_firmware.py --logi
```
Logi węzła i Pico lądują w folderze na Twoim komputerze.

Na Linuksie i Macu zamiast `py` wpisz `python3`. Gdy Pico jest już w Twojej sieci domowej, dodaj `--ip pico-flasher.local`. Wszystkie opcje i przykłady – w [instrukcji PDF](docs/pico2w_flasher_instrukcja_1.10.pdf).

## Tak to wygląda

![Strona Pico: kafelki stanu, wiersze Węzeł i Naprawy, przyciski akcji](docs/Zdjecia/strona_pl_glowna.png)

Kafelki działają jak sygnalizacja świetlna: **zielony** – wszystko gra, **żółty** – warto zajrzeć, **czerwony** – coś wymaga uwagi. Na telefonie strona układa się sama – możesz naprawić węzeł, stojąc pod masztem:

| Stan węzła | Przyciski | Logi |
| --- | --- | --- |
| ![Telefon: kafelki](docs/Zdjecia/telefon_pl_kafelki.jpg) | ![Telefon: przyciski](docs/Zdjecia/telefon_pl_przyciski.jpg) | ![Telefon: pobieranie logów](docs/Zdjecia/telefon_pl_pobieranie.jpg) |

Pico melduje się też w aplikacji Meshtastic, na Twoim prywatnym kanale:

![Aplikacja Meshtastic: raporty trzech Pico o aktualizacji](docs/Zdjecia/aplikacja_meshtastic_raporty.png)

## Co się dzieje, gdy coś pójdzie nie tak

| Kłopot | Co robi Pico |
| --- | --- |
| Węzeł nie działa po aktualizacji | Wgrywasz pakiet *pewny* jednym przyciskiem – także z telefonu. |
| Węzeł restartuje się w kółko | Pico to rozpoznaje i po kolei próbuje: program, ustawienia z kopii, pełna instalacja. |
| Ktoś zmienił ustawienia węzła | Pico co godzinę porównuje je z kopią i cofa zmianę. |
| Węzeł zamilkł | Restart USB, reset węzła, a na końcu chwilowe odcięcie zasilania. |
| Brak internetu | Pico pracuje dalej; maile i logi wyjdą, gdy internet wróci. |
| Pico zgubiło sieć | Po 30 s włącza własne Wi-Fi – poprawiasz ustawienia z telefonu. |
| Zanik prądu w trakcie wgrywania | Pico pamięta, gdzie skończyło, i dokańcza samo. |

## Gdy zechcesz więcej – Ethernet i własna płytka

Kiedy zestaw ma trafić na maszt na stałe, przyda się kabel sieciowy zamiast Wi-Fi.

| | Co dochodzi | Sieć |
| --- | --- | --- |
| **Ethernet „light”** | gotowa nakładka WIZnet Ethernet HAT (W5100S) i trochę lutowania | Ethernet |
| **Płytka z W5500** | płytka projektu – prosta (v2.0) albo z wyłącznikiem zasilania węzła TPS2553 (v3.1) | Ethernet, także z PoE |

Płytka v2.0 (prosta):

| Pico na płytce | Od spodu – moduł W5500 | Od przodu – USB-C 5 V i RJ45 |
| --- | --- | --- |
| ![Płytka v2.0 z Pico 2 W](docs/Zdjecia/plytka_v2.0_gora.jpg) | ![Płytka v2.0 od spodu z modułem W5500](docs/Zdjecia/plytka_v2.0_spod_w5500.jpg) | ![Płytka v2.0 od przodu](docs/Zdjecia/plytka_v2.0_przod.jpg) |

Płytka v3.1 z TPS2553 – Pico może odciąć węzłowi zasilanie i uruchomić go od nowa:

| Pico na płytce | Od spodu – moduł W5500 | Gniazda i moduł W5500 |
| --- | --- | --- |
| ![Płytka v3.1 z TPS2553](docs/Zdjecia/plytka_v3.1_tps2553_gora.jpg) | ![Płytka v3.1 od spodu z modułem W5500](docs/Zdjecia/plytka_v3.1_tps2553_spod_w5500.jpg) | ![Płytka v3.1: gniazda i moduł W5500](docs/Zdjecia/plytka_v3.1_gniazda_i_modul_w5500.jpg) |

Do obu płytek są **podstawki do druku 3D** – zestaw stoi pewnie i nie lata po skrzynce:

| Podstawka v2.0 | Podstawka v3.1 TPS |
| --- | --- |
| ![Podstawka v2.0 – widok 3D](docs/Zdjecia/podstawka_v2.0_3d.png) | ![Podstawka v3.1 TPS – widok 3D](docs/Zdjecia/podstawka_v3.1_tps_3d.png) |
| ![Płytka v2.0 na podstawce](docs/Zdjecia/zestaw_v2.0_podstawka_gora.jpg) | ![Płytka v3.1 TPS na podstawce](docs/Zdjecia/zestaw_v3.1_tps_podstawka_1.jpg) |
| ![Płytka v2.0 na podstawce, z boku](docs/Zdjecia/zestaw_v2.0_podstawka_bok.jpg) | ![Płytka v3.1 TPS na podstawce, druga strona](docs/Zdjecia/zestaw_v3.1_tps_podstawka_2.jpg) |

Projekty płytek (KiCad) i pliki STL podstawek są w folderze `docs/`. Schematy i wszystko o zasilaniu – w [instrukcji PDF](docs/pico2w_flasher_instrukcja_1.10.pdf).

## Co jest w wydaniu

| Plik | Do czego |
| --- | --- |
| `pico2w_flasher_1.10.a_PL.uf2` / `_EN.uf2` | pierwsze wgranie kablem |
| `pico2w_flasher_1.10.a_PL.bin` / `_EN.bin` | aktualizacja Pico przez sieć |
| `wyslij_firmware.py` / `send_firmware.py` | skrypt na komputer (PL / EN) |
| `pico2w_flasher_1.10.a_PL_elf.zip` / `_EN_elf.zip` | do zgłaszania błędów |
| `proxy-mqtt-tcp-udp_1.1.zip` | opcjonalnie: serwer na logi z Pico (Docker) |

Masz już starszą wersję? Z 1.07 i nowszych aktualizujesz zwykłym plikiem `.bin`. Z 1.00–1.06 najpierw wgraj wersję pośrednią 1.07.c – szczegóły w [CHANGELOG.pl.md](CHANGELOG.pl.md).

## Bezpieczeństwo w trzech zdaniach

Hasło strony nigdy nie idzie przez sieć, a każde żądanie jest podpisane. **Nie otwieraj portów 80 ani 4403 na routerze** – z zewnątrz łącz się przez VPN. **Nigdy nie publikuj** konfiguracji węzła (YAML, `.cfg`), pakietów `.mtpk` ani logów – są w nich Twoje klucze. Więcej: [SECURITY.pl.md](SECURITY.pl.md).

## Dokumentacja

| | |
| --- | --- |
| 📘 [Instrukcja PDF](docs/pico2w_flasher_instrukcja_1.10.pdf) | wszystko krok po kroku: sprzęt, zasilanie, strona, skrypt, komendy LoRa, przykłady |
| 🛡️ [Autonaprawa](docs/AUTONAPRAWA.pdf) | jak Pico pilnuje i naprawia węzeł |
| 📡 [Logi na własny serwer](docs/LOGI_MQTT_UDP.pdf) | MQTT i UDP, przykład MikroTika i Dockera |
| 🔌 [PLYTKI.md](PLYTKI.md) | które płytki pasują |
| 📝 [CHANGELOG.pl.md](CHANGELOG.pl.md) | historia zmian i znane problemy |
| 🛠️ [KOMPILACJA.md](KOMPILACJA.md) | dla chętnych: jak samemu zbudować program |

---

Licencja: MIT. Schematy i zdjęcia w `docs/` są własne projektu (MIT). Kod osób trzecich: [NOTICE.md](NOTICE.md).
