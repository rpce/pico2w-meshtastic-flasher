# Dziennik zmian – Pico2W flasher

Program Pico i skrypt na komputer (`wyslij_firmware.py` / `send_firmware.py`) mają zawsze ten sam numer wersji. Litera po numerze (np. 1.10.a) oznacza kompilację z poprawkami – zgodność skryptu i pakietów sprawdzana jest po samym numerze.

Pomysłodawca projektu: Rafał Cichosz (rpc) · Kodowanie: Claude Opus 5.5 · English: [CHANGELOG.md](CHANGELOG.md)

## [1.10.a] – 2027-01-01
Pierwsze wydanie w dwóch językach. Kod funkcjonalnie taki sam jak 1.09, doszło tłumaczenie i drobne poprawki po testach.

### Dodane
- **Wersja angielska:** program Pico, strona WWW i skrypt po angielsku. Z jednego źródła powstają dwie binarki – `_PL` i `_EN` (język wybierany przy kompilacji, nie na stronie).
- **Skrypt w dwóch językach:** `wyslij_firmware.py` (polski) i `send_firmware.py` (angielski). W wersji angielskiej opcje i klucze `--set` mają angielskie nazwy (np. `--config-only`, `--set PROTECTION=off`). Skrypt rozpoznaje Pico z tym samym programem w drugim języku i nie próbuje się wtedy „aktualizować”.
- **Komendy LoRa po angielsku** w wersji EN; polskie nazwy działają dalej jako zamienniki.
- Dane zapisane wcześniej po polsku (opis pakietu, historia wgrań) wersja EN pokazuje po angielsku.
- Odpowiedzi Pico „zajęte / odbiór w toku / bufor zajęty” są rozumiane przez skrypt i stronę w obu językach.

### Poprawione (1.10.a)
- Numer wersji bez litery pokazywał się z kropką na końcu („1.10.”).
- Fałszywy alarm „NVS puste”, gdy początek linii logu węzła zgubił się na USB – znacznik NVS szukany odporniej.
- Kilka słów na stronie i w zdarzeniach zostało w wersji EN po polsku (termostat, mail, MQTT, „brak:”).

### Dla kompilujących
- `#define JEZYK_EN 0/1` w `.ino`; obie wersje naraz: `python narzedzia/kompiluj_pl_en.py`.
- Skrypt ma jedno źródło: `narzedzia/skrypt_zrodlo.py`. Oba pliki skryptu generuje `zrob_zasoby.py`; ręczna zmiana wygenerowanego pliku zatrzymuje kompilację z komunikatem.
- `narzedzia/sprawdz_tlumaczenie.py` szuka w kodzie polskich tekstów bez tłumaczenia.
- Rozmiar 1.10.a: PL 1 040 272 B (wolne 112 B), EN 1 038 096 B (wolne 2 288 B) z 1 040 384 B.

### Znane problemy
- Wersja PL ma prawie zerowy zapas miejsca – kolejne funkcje dopiero po nowym podziale pamięci Pico.
- Na niektórych zestawach (zwłaszcza XIAO za płytką z PD) część linii startu węzła ginie na USB. Pico to rozpoznaje i nie liczy takich startów do alarmów.
- **Autonaprawa** – sprawdzona w testach (aktualizacje, pełne kasowanie węzła, przywracanie ustawień, strażnik wersji i ciszy). Niektóre rzadkie awarie (np. błąd radia, pętla restartów z błędu firmware) nie wystąpiły jeszcze w praktyce – jeśli się zdarzą, zdarzenia Pico pokażą, co zrobiło. Wgrywanie pakietu do węzła autonaprawa wykonuje tylko na poziomie ochrony MAX (świadomy wybór).
- Port 4403 (aplikacja Meshtastic przez sieć) jest eksperymentalny – zapis ustawień z aplikacji bywa niestabilny. Węzły w AP Pico (przekaźnik MQTT, NTP, multicast) przetestowane, działają.

## [1.09] – 2026-12-26 … 2026-12-30 (kompilacje 1.09.a – 1.09.t)
### Dodane
- **Przycisk „Wgraj plik” na stronie (`/wgraj`)** – wgrywanie z telefonu, bez komputera. Typ pliku rozpoznawany po zawartości: program Pico (`pico2w_flasher_*.bin`), gotowy pakiet `.mtpk` ze skryptu, surowy `firmware-*.bin` (aktualizacja) albo `*.factory.bin` (pełna instalacja) – z pliku Meshtastic pakiet buduje przeglądarka. Płytka z nazwy pliku inna niż węzła = odmowa przed wysłaniem; ostrzeżenie o obniżeniu wersji. Opcje: „po wysłaniu od razu wgraj do węzła” i „bez przywracania ustawień z kopii”.
- **Pełna instalacja bez kasowania**, gdy tablica partycji węzła jest taka sama jak w pakiecie (porównanie MD5) – ustawienia, klucze i numer węzła zostają. Plan awaryjny: region UNSET → kopia ustawień, węzeł nie wstaje 5 min → instalacja z pełnym kasowaniem.
- **Kontrola numeru węzła** po przywróceniu ustawień (w Meshtastic 2.8 numer wynika z klucza): zgodny → jeden wpis, inny → jeden restart węzła, nadal inny → wpis i wiadomość LoRa.
- **Podpis HMAC ruchu MQTT** (opcja, domyślnie wyłączona): każda wiadomość dostaje linię `~H1` z podpisem; sprawdza ją kolektor na NAS. Klucz 64 znaki hex wklejany na Pico, nigdy pokazywany.
- **Własny transport UDP** (opcja, niestandardowy): logi jako podpisane datagramy UDP do odbiornika na NAS – broker MQTT nie musi być widoczny z internetu. Przy włączonym UDP temat to zawsze `meshlog_net`. Podpis HMAC wymagany. Opis protokołu: `docs/LOGI_MQTT_UDP.md`.
- **Kontrola rozmiaru `.bin` przy kompilacji** (`narzedzia/rozmiar_bin.py`) – przekroczenie limitu przerywa kompilację, zapas widać w logu kompilacji.
- Rozkład partycji węzła zapamiętywany po każdej pełnej instalacji (także dla starszych firmware 2.5.x).
- Rozpoznawanie układów innych niż ESP32-S3 (C3/C6 mają ten sam VID:PID) – Pico odmawia wgrywania z komunikatem.

### Zmienione
- **Przywracanie ustawień węzła w kolejności skryptu:** właściciel, kanały, config, moduły → `security` → `device` → `lora` (region i preset) **zawsze na końcu**, jeden restart. Dzięki temu po pełnym kasowaniu wraca stary numer węzła od razu.
- Pusty flash węzła („invalid header”) → od razu pełna instalacja z pakietu, bez liczenia restartów i bez prób z kopią.
- Po pełnej instalacji brak plików ustawień i regionu przy pierwszym starcie nie jest alarmem.
- Węzeł na ustawieniach domyślnych nie staje się „wzorcem” numeru węzła.
- Podłączenie zasilania węzła / przepięcie (długa nieobecność na USB) rozpoznawane osobno od restartu z watchdoga.
- Czytelniejszy tekst przy pakiecie zawierającym sam factory.

### Poprawione
- **Host USB wznawia odbiór z węzła po błędzie transferu** zamiast przestać (łatka rdzenia `cdc_host.c` z 29.12) – mniej ucinanych startów w logu.
- **Strażnik przerwania INT Ethernetu (W5100S):** zamaskowane przerwanie (dane czekają w module, a Pico ich nie odbiera) wykrywane i włączane z powrotem.
- Port sprzętowy USB-Serial/JTAG, który tylko chwilę milczał po DTR, nie jest już brany za zniknięcie węzła.
- Ruch MQTT po przeskoku w buforze zaczyna od pełnej linii (bez sklejania połówek).
- Strona: „wczytywanie stanu Pico…” bez końca po otwarciu w nowej karcie; nowa karta od razu pokazuje logowanie.
- Skrypt: czytelny komunikat, gdy Pico nie odpowiada lub ma inną wersję.

### Usunięte
- Przycisk „Dodaj do pulpitu” (bez HTTPS nic nie robił).

## [1.08] – 2026-12-23 … 2026-12-26 (kompilacje 1.08.a – 1.08.zc)
### Dodane
- **Blokada konfiguracji węzła** (strona, skrypt `--ustaw BLOKADA`, LoRa z kodem TOTP): każda zmiana ustawień węzła spoza Pico jest cofana do kopii A; LoRa tylko z jednorazowym kodem z aplikacji TOTP (Google Authenticator, Aegis).
- **Drabina autonaprawy** włączona, z najniższym priorytetem w arbitrze połączeń.
- **Arbiter gniazd TCP/UDP:** Pico ma tylko 5 gniazd TCP – stałe połączenia (ruch MQTT, pośrednik, przekaźnik, porty AP) ustępują stronie i mailowi według priorytetów i wracają same. Czerwony pasek na stronie, gdy gniazd jest za mało.
- **Zaległe linie logu po przerwie:** po ponownym połączeniu ruch MQTT dosyła ok. 10–15 min wstecz z bufora 96 KB.
- **Przekaźnik MQTT dla węzłów w Wi-Fi AP Pico** i pośrednik MQTT dla węzła na USB; przypisanie węzłów w AP do portów 4404–4420 po MAC (do 8).
- **Multicast w AP Pico:** grupy 239.0.0.69 (Meshtastic 2.8) i 224.0.0.69 (starsze), widoczne na stronie.
- Wiersz „Urządzenia w AP Pico”: IP, węzeł, port, skrócony MAC; także węzły przypisane, których teraz nie ma.
- Trzecia opcja impulsu resetu węzła: **wyłączony** (Pico nie steruje pinem, autonaprawa pomija ten krok).
- Opcja mDNS wł./wył.; pole „mDNS (NAZWA.local)”.
- Strona na telefon: przycisk „Pokaż sól”, przyciski na całą szerokość; przed zapisem ustawień lista zmienionych pól; potwierdzenie przy wyłączaniu zbierania logów.
- Skrypt: aktualizacja bibliotek najwyżej raz na dobę (`--aktualizuj` wymusza); ponawianie przy „bufor Pico zajęty”.

### Zmienione
- **Komunikaty w logach znów zwykłym tekstem** – kody techniczne z 1.07.c (`KODY.md`) usunięte.
- Jedna sesja właściciela na Pico (port 4403 albo 440x).
- Karta strony w tle nie odpytuje Pico (nie zajmuje gniazd, gdy nikt nie patrzy).
- Łata puli lwIP: flaga `-D__LWIP_MEMMULT=2`.

### Poprawione
- Pętla restartów w trybie „oba” + AP (mDNS dodawał interfejsy za szybko); trasa domyślna przez Ethernet; captive portal przekierowuje na właściwy adres.
- Błędy maila w trybie „oba” + AP (DNS po starcie AP).
- Watchdog w „węzłach w AP” (muteks arbitra nie był zwalniany).
- Po resecie RTS bez żadnego bajtu z USB przez ok. 4 s – od razu restart hosta USB (XIAO gubił start).
- `WiFiServer.cpp` bez panic przy pełnej puli połączeń (łatka rdzenia).

## [1.01] – [1.07.c] – 2026-12-13 … 2026-12-23
**1.07.c to wersja pośrednia – obowiązkowa przy przejściu z 1.00–1.06 na nowsze.** Pełny opis w opisie wydania 1.07.c.

### Nowy podział flasha (1.07)
- Program ma cały 1 MB (1 040 384 B), duży LittleFS 2,875 MB, ustawienia Pico na osobnej partycji 128 KB na końcu flasha. Pierwszy start 1.07.c przenosi ustawienia sam; duży LittleFS jest formatowany (logi i pakiety na wewnętrznym flashu przepadają).

### Panel stanu
- Kafelki jak sygnalizacja świetlna: Węzeł, Sieć, Pico, Pamięć, Ochrona, Zagrożenia; wiersz Naprawy; kafelek Zagrożenia z punktami z 24 h w sześciu grupach.

### Autonaprawa węzła (w 1.07.c jako beta)
- Poziomy ochrony MIN / ŚREDNI / MAX / WYŁĄCZONA; wykrywanie pętli restartów, awarii firmware, błędów radia, utraty ustawień, braku firmware, znikania z USB, rozbieganego nadawania, ciszy w logach.
- Drabina: sam program → konfiguracja (kopia, pakiet) → pełna instalacja; limit wgrań. Wzorzec startu uczony z 3 dobrych startów. Napisy w logu tylko podpowiadają – decyduje zachowanie węzła (USB, API, restarty).
- Tryb awaryjny węzła, strażnik wersji (cofa obniżenie wersji bez zgody, przywraca zawieszone OTA po 30 min), ocena każdego „zrobiłbym” po 30 min, mail z logami, gdy naprawa nie pomaga.

### Kopia i ochrona ustawień węzła
- Zaszyfrowana kopia A (bieżąca) i B (pewna, po 24 h spokoju); porównanie co godzinę; nieautoryzowana zmiana → kopia A, B, program, pełna instalacja. Przywracanie ze strony, skryptem i komendą LoRa.
- Wykrywanie dostępu do węzła i zmian ustawień (aplikacja, admin lokalny i zdalny, sekcja Security).

### Węzły, logi, sieć
- Węzły z programowym portem USB (TinyUSB, np. XIAO 2886:0059), mostki USB-UART z auto-resetem, kasowanie NVS węzła, komendy `AWARIA`.
- Ruch MQTT do własnego brokera w LAN, syslog, tryb prywatności logów, natywny mDNS, obsługa `assert()`, strona kompresowana Zopfli (źródło w `strona/`).
- Poprawki stabilności: HardFault w przerwaniu USB (łatka `hcd_rp2040.c`), watchdog przy dużym logu z zewnętrznego flasha.

## [1.00] – 2026-12-13
Pierwsze stabilne wydanie. **Kod identyczny z 0.97.w** – zmieniony tylko numer wersji (program, strona, skrypt).

Przetestowane na sprzęcie: Heltec V4 z W5500 (ponad 3 doby bez restartu, aktualizacje z internetu, downgrade, sam program, pełne wgrywanie), XIAO ESP32-S3 z HAT W5100S, dwie płytki-przejściówki z W5500 (v2.0 i v3.1 z TPS2553) przy SPI 10/20/30 MHz, zanik zasilania w każdym etapie wgrywania, aktualizacja Pico przez OTA.

### Znane problemy
- HAT W5100S: rzadki restart z watchdoga w przerwaniu INT modułu (warstwa lwIP rdzenia) – Pico wraca samo po ok. 10 s.
- HAT W5100S: wymuszona prędkość łącza wymaga kabla skrosowanego, gdy port przełącznika też jest wymuszony (brak auto-MDIX); bez łącza po 15 s powrót do AUTO.
- HAT W5100S: po nagrzaniu pobór prądu rośnie o ok. 50 mA (właściwość układu i płytki HAT).
- Opis opcji impulsu resetu w menu wymienia TPS2553 przy „stanie niskim”; dla TPS2552D wybierz „impuls 3,3 V (stan wysoki)”.
- Eksperymentalne: port 4403, porty 4404+ i multicast dla węzłów w AP Pico.

## [0.97] – 2026-12-06 … 2026-12-10 (kompilacje 0.97.b – 0.97.w)
### Dodane
- **Prędkość łącza Ethernet** AUTO / 100 / 10 Mb/s ustawiana w rejestrach PHY; wymuszona prędkość bez łącza → powrót do AUTO na stałe i wiadomość LoRa. Na W5500 10 Mb/s zmniejsza pobór o ok. połowę.
- **Uśpienie modułu Ethernet** (PHY wyłączony) w czasie snu POWMAN i w trybie sieci „brak” (pomiar XIAO: 111 → 53 mA w uśpieniu).
- **Przerwanie INT Ethernetu** można wyłączyć (odpytywanie modułu) – na wypadek watchdogów w przerwaniu pinów.
- **Strażnik Ethernetu:** gdy adres jest, a brama nie odpowiada na ping, reset modułu; adres bez działającej sieci = Ethernet niedostępny (tryb `eth` włącza zapasowe Wi-Fi).
- **Pobieranie z internetu krokami**, każdy w osobnym obrocie pętli z przerwą – strona i watchdog działają w trakcie; strona dostaje „zajęte” z postępem.
- **Litera poprawki** w numerze (0.97.b …) – w zdarzeniach, linii stanu i nazwach kopii kompilacji.
- **Kompilacja w zdarzeniach przy każdym starcie** (data i godzina) – `adres.py` sprawdza, czy `.elf` pasuje.
- **Strażnik obu rdzeni:** seria 32 próbek PC/LR co 10 ms, przerwanie, w którym stał rdzeń (np. IRQ 21 – piny GPIO), adresy powrotu ze stosu; wszystko przetrwa restart z watchdoga i trafia do zdarzeń.
- **HardFault i panic():** miejsce błędu, rejestry r4–r11 i stos zapisane przed restartem; tekst komunikatu panic().
- **Najmniejszy wolny blok sterty** (fragmentacja) w ZASOBACH, pomiar co 10 min w spoczynku, ostrzeżenie „pamięć poszatkowana”.
- **Zapas stosu rdzenia 0** w ZASOBACH; rdzeń 0 ma 8 KB stosu (rdzeń 1 osobny stos 8 KB ze sterty).
- Skrypt: odmowa starszego firmware niż w węźle jeszcze przed wysyłaniem; `--usun-pakiet` (1, 2, ostatni, pewny); przy `--tylko-wyslij` lista pakietów, które znikną; zawsze pełne nazwy opcji (bez skrótów); ponowienie po zerwanym połączeniu w trakcie przygotowania.
- Adres komend LoRa bez względu na wielkość liter: ustawiony adres, nazwa Pico, krótki ID węzła albo pełny ID (z `!` lub bez); `DOWNGRADE:TAK/NIE` zawsze z adresem.
- Przerwany odbiór pakietu (np. Ctrl+C) zwalniany po 3 min ciszy; skrypt podaje, kiedy.

### Zmienione
- **Wspólna blokada wszystkich systemów plików** (LittleFS wewnętrzny, mały i zewnętrzny) dla dwóch rdzeni – wymaga wpisu w `platform.local.txt` (linker `--wrap`).
- Zmiany ustawień zlecone przez rdzeń 1 (wgrywanie) przekazywane rdzeniowi 0; napisy dzielone przez rdzenie przez bufor lokalny i bariery pamięci.
- Moduł Ethernet trzymany w resecie, a piny w znanym stanie, od wczytania ustawień do startu Ethernetu; pin INT podciągnięty.
- Mail: dzierżawa DHCP sprawdzana przed wysyłką, odłożony mail ponawiany po 60 s; zerwane połączenie kończy zapis od razu (zamiast czekać do 10 min); TLS może czekać dłużej niż 8 s (watchdog wydłużony na czas połączenia).
- Watchdog RP2350 najwyżej ok. 16,7 s – czasy oczekiwania krótsze od niego.
- W trakcie operacji na firmware przyciski akcji na stronie są wyszarzone.
- Skrypt pobierany ze strony zawsze pod nazwą `wyslij_firmware.py` (logi z nazwą Pico i datą).
- Tekst ZASOBY krótszy (mieści się w 200 znakach LoRa).

### Poprawione
- **Zanik zasilania w trakcie wgrywania** (0.97.w): Pico (przetwornica do 1,8 V) żyje dłużej niż węzeł i widziało błąd USB – dziennik etapów był usuwany i po powrocie zasilania wgrywanie nie ruszało. Teraz po rozpoczęciu kasowania/zapisu flasha węzła dziennik zostaje i wgrywanie jest dokańczane (do 3 prób).
- Wyciek blokad (spinlocków) TinyUSB przy każdym restarcie hosta USB (0.97.i).
- Uśpienie PHY W5500: tryb 110 = Power Down (wcześniej 111 zostawiał PHY włączony).
- Odświeżenie strony w trakcie odpowiedzi: każdy zapis czekał do 5 s – teraz krótki limit.
- Po restarcie Pico (węzeł bez restartu) numer węzła odczytywany z API – adres `@xxxx` znany od razu.
- Odpowiedź LoRa przed rozpoczęciem wgrywania (wcześniej czekała do końca).
- Komunikat „kanały jeszcze nieodczytane” zamiast błędu tuż po starcie; stan nieznany nie jest alarmem.

## [0.85] – [0.96] – 2026-12-02 … 2026-12-05
### Dodane
- **Strona WWW skompresowana gzip** (`strona_gz.h`, 0.88) – ok. 47 KB mniej flasha; generowana narzędziem `zrob_strone_h.py`.
- **Suma SHA-256 wbudowanego skryptu** w linii stanu (0.89); skrypt wykrywa, że różni się od wbudowanego.
- **Strażnik rdzenia 0** (0.86): próbkowanie PC/LR na przerwaniu zegarowym, ślad w rejestrach przetrwających restart; strażnik rdzenia 1 (0.93); seria próbek i HardFault w RAM (0.91–0.92).
- Przed aktualizacją Pico i przed odbiorem pakietu na flash wewnętrzny: niewysłane logi węzła najpierw mailem (0.86, 0.90).
- „Aktualizuj program” – pakiet bez konfiguracji, ustawienia węzła zostają; dziennik etapów zapamiętuje tryb (sam program / bez konfiguracji) i wznawia w tym samym trybie (0.87).
- W trakcie wysyłki maila strona i skrypt dostają od razu odpowiedź 503 „zajęte” (skrypt czeka i ponawia) (0.87).
- Dzierżawa DHCP Ethernetu w linii stanu; nowy numer węzła po wgraniu klucza wykrywany z logu (0.94).

### Zmienione
- Ścieżki w skrypcie i `.elf` bez nazwy użytkownika (`%USERPROFILE%`, `~`, `-ffile-prefix-map`) (0.95).
- Odpowiedzi „zajęte” nie trafiają do podglądu zdarzeń (0.95).
## [0.84] – 2026-12-01
### Zmienione
- Spis wolnego miejsca na logi w RAM: jeden przegląd systemu plików (kalibracja przy starcie, po zmianie pakietów i co godzinę, tylko w spokojnej chwili), potem doliczanie i odejmowanie przy zapisie i usuwaniu kawałków logu. Wymuszony przegląd, gdy spis mówi „brak miejsca” – najwyżej raz na minutę. Nic nie jest zapisywane na flash; po restarcie i pobudce z POWMAN spis odtwarza się jednym przeglądem.
- W czasie przeglądu dużego układu watchdog jest karmiony (najwyżej 30 s) – także większe układy flash nie restartują Pico.

### Poprawione
- Restarty z watchdoga na Pico z zewnętrznym flashem przy rotacji logów (wielokrotny przegląd systemu plików).

## [0.83] – 2026-12-01
### Zmienione
- Wolne miejsce liczone raz na zapis kawałka logu zamiast przy każdym sprawdzeniu.

## [0.82] – 2026-12-01
### Dodane
- Mail „Zdarzenia Pico i log węzła”, gdy od ostatniego maila zebrało się ok. 8 KB zdarzeń Pico (24 KB bez małego FS) – zanim rotacja zdarzeń usunie najstarsze.

## [0.81] – 2026-12-01
### Dodane
- Logi mailem: tryb „tylko nowe logi” (`MAIL_KOMPLET=-2`) – bez kompletów, mail po zebraniu 1/3 miejsca i przed rotacją, każdy fragment logu raz. Rotacja nigdy nie czeka na mail.

## [0.80] – 2026-12-01
### Zmienione
- Zapas wolnego miejsca na zewnętrznym flashu 512 KB (było 64 KB) – LittleFS przy prawie pełnym układzie zwalnia zapis. Flash wewnętrzny: 256 KB.

## [0.79] – 2026-12-01
### Zmienione
- Lista pakietów przygotowywana w tle i trzymana w pamięci, liczona od nowa tylko po zmianie pakietów (`?swiezy=1` wymusza odczyt). W czasie wgrywania zawsze z pamięci.

## [0.78] – 2026-12-01
### Poprawione
- Wolna strona na Pico z zewnętrznym flashem: warunki maila automatycznego sprawdzane co 5 s, wolne miejsce z pamięci zamiast przeglądu układu w każdym obiegu pętli.

## [0.77] – 2026-12-01
### Zmienione
- Zajętość zewnętrznego flasha liczona w tle, status strony z pamięci (najwyżej co 10 s, nigdy w czasie wgrywania i odbioru). Strona ładuje się szybciej: lista pakietów rusza razem ze stanem, układ nie skacze.

## [0.76] – 2026-12-01
### Dodane
- *Informacja o wersjach* i `/info`: sekcja „Węzeł teraz” (firmware, nazwa i numer według węzła). Aktualizacja samego programu zapisuje w historii tylko firmware (OTA bez zmian).

## [0.75] – 2026-12-01
### Poprawione
- Restart z watchdoga przy CRC w trakcie wgrywania z flasha wewnętrznego: rdzeń 0 nie dotyka LittleFS, gdy rdzeń 1 czyta z niego pakiet (dane strony z pamięci).
- Strona przy wgrywaniu najpierw się blokuje (pasek *TRWA WGRYWANIE*), a dopiero potem Pico zaczyna operację.

## [0.74] – 2026-12-01
### Zmienione
- Odpowiedź na komendę krytyczną wywołaną własną nazwą podaje tę nazwę; w innych komunikatach zmienione nazwy jako `?`.

## [0.73] – 2026-12-01
### Dodane
- Komendy krytyczne z nazwą do zmiany (8 komend: `AKTUALIZUJ_INTERNET`, `POBIERZ_INTERNET`, `DOWNGRADE`, `WGRAJ_PEWNY`, `USUN_PAKIET`, `INNA_PLYTKA`, `PORT_WEZLA`, `RESTART_PICO`); zmieniona nazwa wyłącza domyślną, `HELP` pokazuje `?`.
- Adresowanie komend LoRa: `@adres KOMENDA` (adres z ustawień albo 4 ostatnie znaki numeru węzła; także nazwa i pełne ID) i `@* KOMENDA`. Opcja *Kilka Pico na kanale* (domyślnie wyłączona) wymaga adresu przy komendach zmieniających; komendy informacyjne działają bez adresu.

## [0.72] – 2026-12-01
### Zmienione
- Porządek na stronie: grupy ustawień domyślnie zwinięte, ramka *Pakiety* z przyciskami *Downgrade* i *Inna płytka*, port 4403 w wierszu węzła, lista pakietów widoczna także bez zewnętrznego flasha.

### Usunięte
- Zdublowane przyciski wgrywania nad listą pakietów.

## [0.71] – 2026-12-01
### Dodane
- Komenda LoRa `WGRAJ_PEWNY:FULL` / `:UPDATE` / `:KONFIG` / `:OTA` – wgranie z pakietu pewnego.

## [0.70] – 2026-12-01
### Dodane
- `--odznacz-pewny` w skrypcie.

## [0.69] – 2026-12-01
### Zmienione
- Strona nie jest pobierana od nowa przy każdym wejściu (kontrola wersji u Pico).

## [0.68] – 2026-12-01
### Poprawione
- Przerwany odbiór pakietu (np. zanik zasilania): niekompletny pakiet i plik tymczasowy usuwane przy starcie, poprzedni pakiet bez zmian.

## [0.67] – 2026-12-01
### Poprawione
- Stan wysyłki maili wczytywany z miejsca logów (po starcie zewnętrznego flasha).

## [0.66] – 2026-12-01
### Dodane
- Update (sam program) z pełnego pakietu dzielonego, bez kasowania; kontrola rozkładu partycji względem ostatniej pełnej instalacji.
- CRC zawartości pakietu ze skryptu – identyczny pakiet nie jest wysyłany ponownie.
- Zdarzenia Pico i starty węzła w każdym mailu z logami.

## [0.65] – 2026-12-01
### Dodane
- Dwa pakiety na zewnętrznym flashu, opis pakietu (numer, wgrany w całości, pewny), oznaczanie pakietu jako pewny; lista i operacje ze strony, skryptu (`--pakiety`, `--z-pakietu`, `--oznacz-pewny`) i LoRa (`PAKIETY`). Samo OTA z pełnego pakietu.
- `--wgrane-wersje`, `--downgrade`, `--downgrade-factory`, `--update` w skrypcie.

## [0.64] – 2026-12-01
### Zmienione
- Konfiguracja w pakiecie szyfrowana już w trakcie odbioru (każdy kawałek przed zapisem).

## [0.63] – 2026-11-30
### Dodane
- Konfiguracja węzła w pakiecie na Pico zaszyfrowana kluczem Pico.

## [0.62] – 2026-11-30
### Dodane
- Licznik restartów z watchdoga krótko po starcie – ochrona przed pętlą restartów.

## [0.61] – 2026-11-30
### Dodane
- Pakiet węzła na zewnętrznym flashu, gdy jest aktywny; nowy pakiet odbierany do pliku tymczasowego, stary zostaje do końca odbioru.

## [0.60] – 2026-11-30
### Dodane
- Logi węzła na zewnętrznym flashu, gdy jest aktywny (najnowsze kawałki przenoszone z flasha wewnętrznego).

## [0.59] – 2026-11-30
### Dodane
- Kontrola dostępu do internetu (`INTERNET_TEST`): po błędzie usługi test nazwy; brak internetu = MQTT, maile i pobieranie wstrzymane, ponowne testy po 1, 2, 5, potem co 10 min.

## [0.58] – 2026-11-30
### Dodane
- Zewnętrzny flash SPI (GP4–GP7): własny system plików LittleFS na układzie. Przy starcie Pico montuje go i robi test zapisu/odczytu; brak systemu plików albo błąd testu → formatowanie i drugi test; dalej błąd → układ wyłączony z komunikatem „USZKODZONY”, Pico pracuje na flashu wewnętrznym. Układy poniżej 1 MB nie są używane. Linia stanu pokazuje zajętość układu.
- Ustawienie `ZEW_FLASH` (AUTO / WYL) – na stronie w bloku „Zasilanie, zasoby, POWMAN”, w skrypcie `--ustaw ZEW_FLASH=WYL`.
- test-zew-flash: przycisk „Test zew. flash” na stronie i `--test-zew-flash` w skrypcie. Wykrycie układu od nowa, test, przy błędzie formatowanie; wynik OK włącza układ.

### Zmienione
- Transmisja do zewnętrznego flasha przez blok PIO (10 MHz) zamiast programowego SPI – szybko i niezależnie od SPI0/SPI1 modułu Ethernet (W5500-mini, nakładka W5100S). Piny bez zmian.

## [0.57] – 2026-11-30
### Poprawione
- Ratunek rdzenia 1: gdy rdzeń 1 zawiesił się w starcie hosta USB (krok „restart hosta USB (init)”), Pico pomija reset kontrolera USB (w tym miejscu nie pomagał) i już po 3 s uruchamia rdzeń 1 od nowa z impulsem zasilania węzła na GP22 (EN TPS2553), a host USB startuje 8 s po impulsie.

### Usunięte
- Klucz `PIN_RESETU` w skrypcie (`--ustaw`, `--pokaz-ustawienia`, pomoc). Pin resetu węzła jest stały: GP22 (pin 29).

## [0.56] – 2026-11-30
### Dodane
- Zapis podglądu w przeglądarce: wszystko, co przyszło do podglądu zdarzeń Pico i logu (od START), przeglądarka trzyma w pamięci karty i w IndexedDB (do 3 MB na log). Przycisk „Zapisz podgląd” pobiera plik `pico_podglad_<nazwa>.local_<data>.txt` – działa też po zawieszeniu lub restarcie Pico i po odświeżeniu strony. „Wyczyść zapis podglądu” usuwa go z przeglądarki.
- Ratowanie rdzenia 1 (USB) bez restartu Pico. Gdy rdzeń 1 nie pracuje od 3 s (najczęściej utknął w przerwaniu USB biblioteki TinyUSB, gdy węzeł po restarcie zgłasza się na USB od nowa), rdzeń 0 resetuje kontroler USB i host USB startuje od nowa. Gdy to nie pomoże do 6 s, rdzeń 1 jest uruchamiany od nowa. Gdy i to nie pomoże, watchdog restartuje Pico – około 15 s od zawieszenia (wcześniej po około 11 s, bez prób ratunku). Gdy rdzeń 1 po ratunku od razu wiesza się ponownie przy starcie hosta USB, Pico robi do 3 prób i dopiero wtedy restartuje się z watchdoga – razem do około minuty. Najwyżej 3 takie epizody na 30 min. Wynik trafia do zdarzeń Pico; po restarcie z watchdoga raport mówi, czy ratunek był próbowany.
- Uszkodzony duży LittleFS naprawia się sam: gdy nie da się utworzyć pliku albo zapisać kawałka przy wysyłaniu pakietu lub programu Pico, duży FS jest formatowany (ustawienia i zdarzenia są na małym FS i zostają). Wysyłanie trzeba ponowić (skrypt robi to sam).

### Poprawione
- Pobieranie pliku ze strony (starty węzła, zdarzenia, zapis podglądu) czasem zapisywało plik o wielkości 0 B, a dopiero kolejne kliknięcie dawało właściwy plik. Strona zwalniała pobrane dane po 3 s, zanim przeglądarka zdążyła je zapisać. Teraz trzyma je 60 s.
- Podgląd na stronie dublował fragmenty logu węzła i zdarzeń (te same linie dwa razy, również w zapisie podglądu). Przycisk zmieniający ustawienie (np. włączenie portu 4403) uruchamiał drugą, równoległą pętlę odświeżania – obie pobierały to samo. Teraz pętla jest zawsze jedna, co przy okazji zmniejsza obciążenie Pico.
- Węzeł zamilkł po restarcie (po `entry`): Pico reaguje szybciej. Pilnowanie zacięcia startu działa 30 s zamiast 10 s, a strażnik powrotu węzła po restarcie węzła czeka 30 s zamiast 2 min, także gdy aplikacja jest połączona przez 4403, a węzeł nic nie wysłał. Testy pokazały, że wczesny restart hosta USB się udaje, a późny (po 2 min) wieszał rdzeń 1.
- Zapis podglądu: po odświeżeniu strony linie nie dublują się w pliku.
- Port 4403: zapowiedź restartu węzła („Reboot in N seconds”) znów zamyka sesję po 1 s – wykrywanie było przez pomyłkę w miejscu sprawdzanym tylko przy starcie węzła, więc sesja trwała aż do samego restartu i aplikacja mogła w tym czasie wysyłać kolejne zmiany. Po zamknięciu Pico odmawia połączeń, aż węzeł wystartuje.
- Ratunek rdzenia 1: gdy ustawiony jest pin resetu węzła, po restarcie rdzenia 1 Pico daje impuls resetu węzła (wyjście węzła ze stanu, w którym start hosta USB wiesza rdzeń 1). Przez 30 s po ratunku strażnik powrotu węzła na USB nie zleca restartów hosta.
- Restart hosta USB: przerwania USB wyłączone na czas zatrzymania hosta i pełny reset kontrolera USB przed ponownym startem (jak w testowej wersji z 29.11). Test 30.11 pokazał, że rdzeń 1 zawieszał się właśnie w ponownym starcie hosta (krok „restart hosta USB (init)”), gdy węzeł był w trakcie startu. Przez 20 s po ratunkowym restarcie rdzenia 1 kolejne restarty hosta są pomijane (wcześniej powtarzały zawieszenie w pętli aż do watchdoga). Po ratunkowym restarcie rdzenia 1 host USB startuje dopiero po 8 s, gdy węzeł kończy własny start.
- Starty węzła zostają przy odbiorze pakietu firmware (usuwane są tylko logi węzła).
- Sesja 4403: logi węzła widać na stronie (podgląd i zrzuty), ale nie są zapisywane na flash – w logu na flashu jest luka na czas sesji (mniej operacji na pamięci). Start węzła i zdarzenia Pico zapisują się zawsze.
- Pętla rdzenia 1 (USB) z krótką pauzą 0,2 ms poza sesją 4403 i flashowaniem (jak w testowej wersji z 29.11). Bez niej rdzeń 1 robił kilkanaście tysięcy obiegów na sekundę bez potrzeby; prawdopodobna przyczyna wolniejszego odbioru pakietu z sieci (3,6 s zamiast 1,1–1,4 s na kawałek 64 KB).
- Port 4403 nasłuchuje tylko wtedy, gdy jest włączony. Wyłączony jest zamknięty (system odpowiada jak na każdy zamknięty port), a nie przyjmuje połączenia, żeby je zaraz odrzucić.
- Pełna strona `/p` tylko dla zalogowanych (ważna sesja z ciasteczka). Bez logowania każdy adres prowadzi do strony logowania.
- Zapis na flash i odczyt przycisku BOOTSEL z rdzenia 0 czekają, gdy rdzeń 1 nie odpowiada dłużej niż 1 s. Oba wymagają chwilowego zatrzymania rdzenia 1; przy rdzeniu 1 zawieszonym w przerwaniu USB rdzeń 0 stawał razem z nim (stąd ślady watchdoga „uśpienie/POWMAN” i „rdzeń 0 stanął”). Odczyt BOOTSEL co 250 ms, wyłączony w czasie sesji 4403 i startu węzła.
- Usunięty zapis logu na flash w chwili zawieszenia rdzenia 1 (sam mógł zatrzymać rdzeń 0).
- Funkcje TinyUSB (podłączenie/odłączenie urządzenia) nie piszą już do logu bezpośrednio - tylko ustawiają znacznik, a wpis robi pętla rdzenia 1. Blokada logu z limitem czasu zamiast czekania bez końca.
- Port 4403: wysyłanie do klienta bez czekania w pętli (pełne okno TCP = powrót do pętli głównej, rozłączenie po 3 s bez odbioru), kawałki do 1360 B (poniżej MTU WireGuard). Ramki od klienta odrzucane, gdy węzeł zapowiedział restart albo zniknął z USB.
- Zacięcie USB przy starcie węzła: po 4,5 s ciszy od razu restart hosta USB (bez pośredniego kasowania bufora).
- Znaczniki rdzenia 1 dla USBHost.task() i usbStallService(); ślad rdzenia 0 wraca do „praca normalna” po usłudze POWMAN.

## [0.55]
### Dodane
- Przełącznik „Logi mailem: moduł” (wyłączony / włączony; skrypt: `MAIL TAK/NIE`). Przy wyłączonym Pico nie wysyła żadnych maili, a pola maila nie są sprawdzane. Przy włączonym zapis ustawień wskazuje dokładnie, czego brakuje: serwera SMTP, loginu (pełny adres nadawcy), hasła albo odbiorcy. Ustawienia sprzed tej wersji: moduł włączony, gdy był wpisany serwer.
- Wykrywanie zewnętrznego flasha SPI (np. Winbond W25Q) na pinach GP4–GP7 (piny 6, 7, 9, 10; GND pin 8, zasilanie 3V3 pin 36): DO → GP4, CS → GP5, CLK → GP6, DI → GP7; WP i HOLD do 3V3. Pico przy starcie odczytuje identyfikator układu i pokazuje producenta, model i pojemność w linii stanu, zdarzeniach i mailach, razem z planowanym podziałem miejsca (pakiet firmware / logi) dopasowanym do pojemności. Mały układ (poniżej 4 MB) przewidziany tylko na logi. Bez układu wszystko działa jak dotąd, piny zostają wolne. Gdy jest układ, pin resetu węzła nie może być na GP4–GP7.

- Pośrednik MQTT węzła (MQTT Client Proxy ze standardowego firmware Meshtastic), opcja w ustawieniach. Węzeł nie potrzebuje własnej sieci: wiadomości MQTT oddaje przez API do Pico, Pico publikuje je u brokera i oddaje węzłowi wiadomości z subskrypcji (kanały z włączonym downlinkiem i PKI). Adres brokera, użytkownik, hasło, główny temat i TLS Pico odczytuje z ustawień MQTT węzła (w węźle: MQTT włączone + „proxy to client”). Hasło tylko w pamięci RAM, nigdzie nie zapisywane ani pokazywane. Stan połączenia i liczniki wiadomości w linii stanu; zdarzenia `[MQTT]`.

- Węzły w AP Pico (Pico w trybie „oba”: AP dla węzłów + internet przez Ethernet). Bez NAT – Pico przekazuje tylko wybrane usługi:
  - wykrywanie węzłów Meshtastic podłączonych do AP Pico (odpowiadają na porcie 4403) i stałe przypisanie węzła (po MAC) do portu 4404, 4405…; na stronie przyciski „Węzeł 4404” itd.;
  - przekierowanie portu 4404+ do API węzła (port 4403) z sieci lokalnej – włączane na czas jak port 4403, te same zabezpieczenia;
  - przekaźnik MQTT (port 1883) do brokera z ustawień (np. `loranet.pl:1883`, opcjonalnie TLS), tylko dla przypisanych węzłów; DNS Pico w AP kieruje każdą nazwę na Pico, więc w węźle adres brokera może zostać bez zmian (proxy to client wyłączone);
  - serwer czasu NTP dla węzłów w AP;
  - przekazywanie UDP multicast Meshtastic (224.0.0.69:4403) między AP a siecią lokalną (Ethernet), w obie strony, bez pętli.

### Poprawione
- Sesja na porcie 4403 (aplikacja Meshtastic): aplikacja, widząc w węźle „proxy to client”, sama łączy się z brokerem i wpychała do węzła cały ruch MQTT. Węzeł w trakcie konfiguracji go odrzucał, a łącze USB było zapchane, więc zapis ustawień kończył się „Limit czasu”. Pico nie przepuszcza teraz od klienta do węzła wiadomości MQTT (ToRadio pole 6); ich liczba jest w zdarzeniu o rozłączeniu. Wysyłka z węzła do brokera przez aplikację działa dalej.
- Strona ustawień: pole „Logi mailem: do kogo” i lista „Pośrednik MQTT: downlink” miały ten sam identyfikator - zapis wysyłał jako odbiorcę maila „0” albo „1”, stąd niejasne komunikaty o mailu i możliwe złe ustawienie downlinku.
- Restart węzła w trakcie sesji 4403 (np. z aplikacji): połączenie TCP zostawało otwarte, więc aplikacja nie wiedziała o restarcie i nie pobierała konfiguracji od nowa. Węzeł wracał w trybie tekstowym, logi szły do aplikacji, puste pola i „mulenie”. Teraz Pico po wykryciu restartu rozłącza klienta (jak węzeł z własnym Wi-Fi) i nie przyjmuje połączeń, aż węzeł wystartuje. W tym czasie działa naprawa zacięcia USB przy starcie węzła, wyłączona w trakcie sesji - wcześniej aplikacja łączyła się po 10 s do zaciętego węzła i rozłączała w kółko. Aplikacja łączy się ponownie i pobiera świeżą konfigurację.
- Czekanie na start węzła: po każdym restarcie węzła (ESP-ROM) Pico nie pyta go, dopóki nie skończy startu: 15 s po linii „PowerFSM init” (potem węzeł jeszcze uruchamia Bluetooth, czujniki i telemetrię), a gdy tej linii nie ma, 30 s od ESP-ROM; najwyżej 45 s. Dotyczy klienta 4403, własnej sesji API, raportów i komend LoRa, Modbus, MQTT do węzła i strażnika. Wcześniejsze pytania w trakcie startu mogły trafić w niegotowy węzeł.
- Watchdog w sesji 4403: przy dużym strumieniu z węzła do aplikacji (konfiguracja i odtwarzanie bazy węzłów po połączeniu) rdzeń sieciowy przekazywał dane w jednej pętli tak długo, jak węzeł dosyłał, i przez ponad 8 s nie wracał do pętli głównej, więc watchdog restartował Pico. Teraz przekazywanie trwa najwyżej ok. 50 ms na obieg, a reszta czeka w buforze (rdzeń USB wstrzymuje odczyt, gdy bufor jest pełny).
- Drugi restart z watchdoga w sesji 4403 (ok. 2 min po połączeniu aplikacji): wysyłanie do aplikacji przez TCP mogło zablokować się wewnątrz biblioteki sieciowej. Teraz Pico wysyła tylko tyle, ile TCP przyjmie od ręki (`availableForWrite`), więc zapis nie blokuje. Dodane ślady rdzeni dla wszystkich usług pętli sieciowej i sesji 4403: po kolejnym watchdogu zdarzenie pokaże, która usługa stała (np. „port 4403: wysyłanie do klienta (TCP)”, „obsługa strony”, „zapis logów na flash”).
- Dokładniejsza diagnoza watchdoga: po restarcie zdarzenie mówi, czy stanął rdzeń 0 (sieć), czy rdzeń 1 (USB), a ślad rdzenia 0 rozróżnia też komendy LoRa, zapis zdarzeń, POWMAN, kontrolę płytki i powrót węzła na USB (wcześniej wspólne „inne usługi”).
- Zdarzenie o końcu sesji 4403 podaje statystykę: ile ramek poszło do węzła, ile KB przyszło z węzła i ile razy bufor do aplikacji był pełny (aplikacja albo sieć wolniejsza od węzła). Pozwala ocenić, czy zapisy i wiadomości z aplikacji faktycznie dochodziły.
- Szybsze zamykanie sesji 4403 przy zmianach wymagających restartu: gdy węzeł zapowie restart („Reboot in …” / „Rebooting”), Pico po 1 s (czas na potwierdzenie zapisu do aplikacji) kończy sesję i nie przyjmuje połączeń do startu węzła. Wcześniej sesja trwała aż do ESP-ROM i aplikacja zdążyła jeszcze coś wysłać.
- Licznik „bufor do aplikacji pełny” liczy zapełnienia, a nie obiegi pętli (wcześniej wychodziło np. 59691x).
- Mniej szumu w zdarzeniach: bez osobnego wpisu „sesja API zamknięta na węźle (disconnect)” (jest w zdarzeniu o rozłączeniu) i bez „(pominięto 1 podobnych wpisów)”.
- Naprawa zacięcia USB przy starcie węzła nie działała, gdy węzeł zrestartował się w trakcie sesji 4403: w tej samej chwili sesja była jeszcze aktywna i Pico kasowało czuwanie. Węzeł zostawał zawieszony po „entry 0x…”, a aplikacja łączyła się w kółko. Teraz rdzeń USB, który pierwszy widzi restart węzła, sam od razu kończy przekazywanie (wspólna flaga sesji), a rdzeń sieciowy tylko zamyka połączenie z aplikacją. Strażnik zacięcia działa od pierwszej chwili i naprawia je restartem hosta USB.
- Logowanie w dwóch kartach albo oknach przeglądarki do tego samego Pico: ciasteczko sesji jest wspólne dla przeglądarki, a klucz podpisu osobny w każdej karcie. Drugie logowanie podmieniało ciasteczko, więc pierwsza karta dostawała „brak lub zły podpis żądania” i wylogowanie. Teraz każda karta wysyła identyfikator swojej sesji w nagłówku `X-Sid`, więc kilka kart działa naraz.
- Podgląd startu węzła w sesji 4403 tylko przez pierwsze 15 s (cały start dalej zapisuje się w „starty węzła”).
- Nazwy pobieranych plików zawierają nazwę Pico (mDNS), np. `pico_zdarzenia_komin.local_2026-11-26_18-10-16.txt`.
- Skrypt: komunikat po aktualizacji Pico „program został wgrany”.
- Opcja „Log węzła: wpisy MQTT – pomijaj” (domyślnie włączona): linie logu węzła zawierające „MQTT” nie trafiają do zbieranego logu (mniej zapisów do flasha przy dużym ruchu); zapis startu węzła zawsze pełny.
- Węzeł „zarejestrowany” (zapamiętane w ustawieniach): po udanym wgraniu firmware albo po 1 h ciągłej poprawnej pracy węzła (logi płyną). Dopiero wtedy po aktualizacji Pico bez widocznego węzła Pico robi jednorazowy restart; bez zarejestrowanego węzła restartu nie ma. „Zapomnij węzeł” kasuje rejestrację.
- Pomiar obciążenia rdzenia 1: czekanie na odpowiedź węzła (np. przy wysyłce wiadomości LoRa, do 1,5 s) liczy się jako zwykłe obiegi – w tym czasie USB jest normalnie obsługiwane; wcześniej zawyżało „max” do 1501 ms.
- Zwalnianie miejsca na pakiet przy pełnej pamięci: szybsze (pełne liczenie wolnego miejsca co 16 usuniętych plików zamiast po każdym), z podtrzymaniem watchdoga i czasem w zdarzeniach; skrypt pokazuje „Pico przygotowuje miejsce…” i czeka na to do 4 min przed wysyłaniem (wcześniej 30 s).
- Skrypt: gdy Pico przerwało odbiór po długiej przerwie w łączności („brak /fw_begin”), wysyłka zaczyna się sama od początku (do 2 razy) zamiast kończyć błędem.
- Przerwany odbiór pakietu zwalniany po 3 min ciszy (wcześniej 60 s): przy wolnym łączu (np. VPN) skrypt zdąży ponowić zawieszony kawałek, zamiast dostać „brak /fw_begin”.
- Sesje logowania przetrwają planowany restart Pico (aktualizacja Pico, restart z przycisku/skryptu): zapisane tuż przed restartem na małej partycji, po starcie przywrócone i plik od razu usunięty. Skrypt po `--pico-fw` nie pyta ponownie o hasło. Po zaniku zasilania sesje przepadają jak dotąd.
- Poprawka MQTT: zapytanie kontrolne (PINGREQ) wysyłane co 30 s zawsze, także przy ciągłej wysyłce wiadomości – wcześniej przy dużym ruchu broker nie miał czego potwierdzać i Pico po 90 s zrywało dobre połączenie („broker nie odpowiada”).
- Poprawka: łączenie z brokerem MQTT (pośrednik i przekaźnik) w krótkich krokach – DNS najwyżej 4 s, połączenie 4–5 s, watchdog karmiony między nimi; wcześniej długie DNS/połączenie mogło przekroczyć 8 s watchdoga i zrestartować Pico.
- Poprawka: „węzeł zarejestrowany” mógł się ustawić już po kilku sekundach od startu (błąd porównania czasu) – teraz rzeczywiście po 1 h.
- Po starcie/aktualizacji Pico bez zamontowanego węzła: zawsze najpierw jeden restart hosta USB (także gdy linia wygląda na pustą – zacięty host nie widzi podłączonego węzła), a gdy to nie pomoże – jednorazowy restart Pico, tylko dla zarejestrowanego węzła.
- Automatyczny restart hosta USB w czasie pracy: gdy węzeł zniknie z USB i nie wróci w 15 s (np. restart Heltec po zmianie ustawień) albo jest podłączony, ale od 2 min nic nie przysyła (wcześniej logi płynęły). Do 5 prób w odstępach 30 s – 8 min, licznik zeruje się, gdy dane znów płyną.
- Przycisk portu 4403: gdy port jest aktywny, nazywa się „Dezaktywuj port 4403” (pomarańczowy, z dopiskiem „połączony” przy aktywnej sesji, czas do końca w podpowiedzi); kliknięcie po potwierdzeniu od razu wyłącza port.
- Opcja „Log węzła: "No channel found" – pomijaj” (domyślnie: zapisuj): linie o pakietach kanałów, do których węzeł nie ma klucza, nie trafiają do logu; odbiór i przekazanie takich pakietów (Lora RX / TX) zostają.
- Port 4403 płynniejszy: konfiguracja węzła odczytywana przez klienta (aplikacja, `meshtastic --host`) nie powoduje już ponownego łączenia z brokerem MQTT, gdy nic się nie zmieniło; w trakcie sesji 4403 Pico nie nawiązuje połączeń z brokerem ani nie wysyła maili (blokowały rdzeń sieciowy, przez który idą dane do klienta – powodowały spowolnienia i przekroczenia czasu w aplikacji).
- Port 4403: na czas sesji zbieranie logów węzła wstrzymane (bez zapisów porcji logu do flasha, które zatrzymywały oba rdzenie i przekazywanie); zdarzenia Pico i zapis startu węzła (np. restart po zmianie ustawień) działają normalnie.
- Pośrednik MQTT: opcja „downlink” (domyślnie wyłączony – tylko wysyłka do brokera); włączony: subskrypcje kanałów z downlinkiem w węźle + PKI.
- Port 4403: gdy węzeł zrestartuje się w trakcie sesji (np. po zmianie ustawień) i nie wróci na USB w 15 s, Pico robi restart hosta USB jak poza sesją.
- Pośrednik MQTT: subskrypcja PKI tylko przy kanale z włączonym downlinkiem (jak firmware węzła); przy wyłączonym downlinku brak subskrypcji – wcześniej cały ruch PKI z `msh/PL` trafiał do węzła („Ignore MqttClientProxy msg during config handshake”).
- Pobierane pliki mają w nazwie datę i godzinę (np. `pico_log_wezla_2026-11-26_15-13-00.txt`) – bez dopisków „(1)” przeglądarki; pusty plik nie jest zapisywany, tylko komunikat.
- Port 4403: start węzła w trakcie sesji (np. restart po zmianie ustawień) widać na żywo w podglądzie logu na stronie i trafia do logu węzła; poza startem logi węzła w sesji dalej wstrzymane.
- Zdarzenia: po aktualizacji Pico „Ustawienia wczytane” i „Identyfikator Pico” wpisywane raz (wcześniej dwa razy).
- Pin resetu węzła stały: GP22 (pin 29), bez możliwości zmiany w ustawieniach (zostaje wybór impulsu 3,3 V / 0 V i czasu impulsu).
- Ustawienia: sekcja „Węzeł: płytka, logi API, MQTT, reset” w tej kolejności; tryb sieci „oba” opisany jako pseudo-router (bez NAT, tylko przekaźniki).
- Powtarzalne wpisy zdarzeń MQTT i węzłów w AP (ponowne próby połączenia, odmowy, połączono/rozłączono) zapisywane najwyżej raz na 10 min z danego miejsca, z licznikiem pominiętych – mniej zapisów do flasha przy kłopotach z brokerem.
- Linia stanu: przy mailach z logami dopisane „+ po 1/3 miejsca” (mail wychodzi też, gdy log zajmie 1/3 miejsca).
- Zdarzenia: „odbiór z sieci” zamiast „odbiór Wi-Fi” (dane mogą iść Ethernetem).

## [0.54]
### Dodane
- Nazwa Pico w ustawieniach (domyślnie `pico-flasher`; małe litery, cyfry, myślnik, do 24 znaków). Pod tą nazwą Pico widać w routerze (DHCP), a strona jest pod `http://NAZWA.local`. Nazwa trafia też do tytułu karty przeglądarki, linii stanu („Pico: …”), tematu i nadawcy maili, zdarzeń oraz komunikatów LoRa („PICO NAZWA: …”), więc kilka Pico łatwo rozróżnić. Zmiana nazwy restartuje sieć.
- Automatyczne wyrównanie wersji skryptu: gdy `wyslij_firmware.py` ma inną wersję niż program Pico, sam pobiera z Pico skrypt w jego wersji (w górę lub w dół), zachowuje poprzedni jako `wyslij_firmware_<wersja>.py.bak`, podmienia się i uruchamia ponownie z tymi samymi parametrami. To samo robi od razu po aktualizacji Pico (`--pico-fw`), gdy wgrany program ma inną wersję niż skrypt. Gdy się nie uda, kończy się jak dotąd komunikatem o niezgodnych wersjach.
- Osobna, mała strona logowania: pod adresem Pico najpierw ładuje się tylko okienko hasła (z nazwą Pico), a pełna strona dopiero po zalogowaniu. Gdy sesja wygaśnie albo Pico się zrestartuje, otwarta karta wraca do okienka logowania i nie pobiera ponownie pełnej strony.

## [0.53]

### Dodane
- Ustawienia w zwijanych grupach: Dostęp i hasła, Sieć (najpierw tryb, pod nim Wi-Fi i Ethernet), LoRa, Węzeł, Logi i maile, Zasilanie, Termostat, Modbus. Opcje wyłączonych funkcji są schowane (Ethernet w trybie Wi-Fi, progi termostatu, tabela Modbus). Długie listy nie rozpychają już strony w prawo. Modbus: odczyty dodaje się przyciskiem „+ Dodaj odczyt” i usuwa „x”, zamiast 8 pustych wierszy.
- Modbus prościej: rejestr wpisuje się jak w dokumentacji czujnika (30001 = wejściowy, funkcja 04; 40001 = holding, funkcja 03), przelicznik z listy (×1000 … ÷1000) zamiast mnożnika, szablony czujników (SDM120, XY-MD02) z adresem urządzenia, kanał i „do sieci” widoczne dopiero po wybraniu pola Meshtastic. Zapis 3xxxx/4xxxx działa też w ustawieniach z LoRa i skryptu.
- Log węzła w mailu jako ZIP (w środku pliki .txt), złożony z gotowych kawałków .gz bez ponownej kompresji. Mail jest ok. 5 razy mniejszy niż z rozpakowanym .txt. Log idzie sam, gdy niewysłana część zajmie 1/3 miejsca na logi (najmniej 100 KB), najwyżej ok. 1 MB w jednym mailu; resztę wysyła następny mail. Po błędzie Pico ponawia co 15 min (było 30).
- Tryb sieci „eth”: Ethernet główny, Wi-Fi zapasowe. Gdy Ethernet nie ma adresu przez 60 s (np. wyjęty kabel), Pico włącza Wi-Fi według ustawień STA/AP; gdy Ethernet wróci i działa stabilnie 30 s, zastępcze Wi-Fi jest wyłączane. Każde przełączenie trafia do zdarzeń i jako wiadomość LoRa. W danej chwili działa jedna droga do sieci, więc nie ma dwóch adresów w tej samej podsieci. Tryb „oba” bez zmian.
- Ustawienie „Prędkość SPI Ethernetu”: 4, 10 (domyślnie), 20 lub 30 MHz – testy: 4→10 MHz wyraźnie szybciej, powyżej 10 MHz zysk symboliczny. Wyższe przyspiesza przesyłanie przez kabel; na płytce PCB z krótkimi ścieżkami 20–30 MHz, na przewodach raczej 10 MHz. Działa po restarcie Pico. Z LoRa: `ETH_SPI:20` (4/10/20/30) – Pico restartuje się po 30 s.

### Poprawione
- Zacięcie USB przy starcie węzła (po ESP-ROM, w chwili przełączania USB węzła z bootloadera na program, dane czasem stają, choć węzeł jest podłączony): po 1,5 s ciszy Pico ponawia odczyt bez restartu hosta, a gdy to nie pomoże, po kolejnej 1 s restartuje host USB (wcześniej dopiero po 10 s, a w tym czasie ginął cały środek startu). Każde zacięcie trafia do zdarzeń jako wpis `[USB]` z czasami: od `entry` do ostatniego bajtu, długość ciszy, co pomogło i po ilu ms wróciły dane.
- W5100S (HAT): wykrywanie wyjęcia i powrotu kabla Ethernet z rejestru PHY układu (sterownik W5100S tego nie zgłaszał – Pico widziało tylko utratę adresu po czasie, a powrót kabla sprawdzało co 30 s). Teraz tak jak przy W5500: brak łącza w 2–4 s, powrót w kilka sekund.
- Start węzła bez baneru Meshtastic, ale z ESP-ROM (zacięcie USB), zapisuje się jako NIEPEŁNY z dopiskiem pod nagłówkiem, zamiast przepadać.
- Po aktualizacji Pico, gdy linia USB jest pusta: jednorazowy restart Pico po 10 s (wcześniej bezużyteczny restart hosta w 25. s i restart Pico dopiero w 40. s). Restart hosta zostaje tylko wtedy, gdy na linii widać urządzenie.
- Połączenia API Pico z węzłem (sprawdzenie debug_log_api i stała sesja) zaczynają się dopiero 45 s po starcie węzła (wcześniej w trakcie startu) i nie wywołują fałszywego alarmu „rdzeń 1 (USB) zajęty” po resecie węzła.
- W trakcie startu węzła (do 60 s, tyle co zbieranie startu) Pico odkłada zapisy na flash, które mogą poczekać (zdarzenia, log węzła do 64 KB, automatyczny mail): zapis na flash zatrzymuje na chwilę rdzeń USB i gubiły się wtedy linie startu, np. „Use nodenum”.
- Zapis logu węzła na flash „bufor RAM pełny” po pełnym kawałku 32 KB dopisywał resztę (1–3 KB) jako osobny mały kawałek. Co kilka kawałków powstawał taki mały plik – każdy zajmuje na flashu cały blok 4 KB i to dodatkowy zapis. Teraz reszta czeka w RAM na kolejny pełny kawałek.
- Przycisk „Pobierz log węzła” jest kilka razy szybszy (kilka sekund zamiast 20–30 s): Pico wysyła gotowe skompresowane kawałki jako ZIP (ok. 5 razy mniej danych), a przeglądarka sama rozpakowuje je do jednego pliku `pico_log_wezla.txt`. Stara przeglądarka bez rozpakowywania zapisze ZIP.
- Zapis startu węzła mieści 48 KB zamiast 24 KB (w ruchliwym miejscu w czasie startu przychodzi więcej pakietów).
- Otwarta strona przez pierwsze 20 s po starcie Pico odpytuje tylko status co 10 s, bez podglądu logów. Status pokazuje „trwa start wezla”.
- Po aktualizacji Pico pierwszy mail z logami był pusty („kawałki 5-2”, „brak nowych”), a automatyczny mail z logiem nie ruszał, dopóki numeracja kawałków nie dogoniła starej: numer ostatnio wysłanego kawałka został sprzed formatowania dużego FS. Teraz jest zerowany.
- Po resecie węzła linia z numerem węzła potrafi zginąć na USB tuż po starcie (24.11 22:56) i Pico pisało wtedy „nie widać nowego startu”. Teraz start potwierdza też sam początek startu ESP32 (ESP-ROM / „Booted”).
- Aktualizacja Pico sprawdzana po restarcie: Pico zapamiętuje znacznik kompilacji wgrywanego programu i po starcie porównuje go ze swoim. Gdy aktualizacja się nie wgrała, w zdarzeniach jest „UWAGA: aktualizacja Pico NIE została wgrana”, a na LoRa idzie komunikat. Skrypt po aktualizacji porównuje kompilację pliku z tą, która działa na Pico, i zgłasza błąd, gdy to stary program (24.11 22:10 aktualizacja przeszła weryfikację, ale dalej działał stary program i nic tego nie zgłosiło).
- Przy pracy tylko na Ethernecie mail podawał „IP Pico (IP unset)”, a status LoRa „IP -”. Teraz pokazują adres Ethernetu.
- Przed odbiorem pakietu firmware Pico usuwa logi węzła i pisze o tym w zdarzeniach. Nie dopisuje już do tego fałszywego ostrzeżenia „usunięty kawałek, który nie został wysłany mailem”.
- Po resecie węzła Pico czasem pisało „nie widać nowego startu węzła (reset nie zadziałał?)”, choć węzeł wystartował. Szybki węzeł zdążał wypisać numer węzła w czasie 2-sekundowego czekania, a Pico kasowało go dopiero potem. Teraz numer jest kasowany przed resetem.
- Bezpieczeństwo: żądanie z więcej niż 96 polami formularza jest odrzucane. Wcześniej pola ponad limit nie wchodziły do podpisu, a Pico mimo to je przyjmowało.
- Po rozłączeniu klienta portu 4403 Pico mogło połączyć własną sesję API tuż przed wysłaniem węzłowi „disconnect”, który ją od razu zamykał. Komendy LoRa działały dopiero po kolejnej próbie, około minuty później. Teraz najpierw idzie „disconnect”, a własna sesja łączy się zaraz po nim, a nie po minucie. Ponowne połączenie sesji jest też widoczne w zdarzeniach.
- Ethernet: po starcie bez kabla (albo bez odpowiedzi DHCP) adres nie przychodził, a zanik i powrót łącza nie były nigdzie widoczne. Teraz Pico co 2 s sprawdza łącze i adres. Po wyjęciu kabla wyłącza interfejs (adres i trasa są zapominane, więc odpowiedzi nie giną na martwym łączu), po powrocie kabla włącza go od nowa i pyta DHCP; gdy łącze jest, a adresu brak przez 30 s, ponawia DHCP. Wszystko trafia do zdarzeń. Status pokazuje „brak łącza (kabel)”.
- Gdy po starcie lub aktualizacji Pico węzła nie widać na USB, Pico najpierw restartuje sam host USB i czeka 15 s; restart całego Pico dopiero, gdy to nie pomoże (wcześniej od razu restart Pico, około minuty dłużej).
- Włączanie i wyłączanie Wi-Fi (np. zapasowe Wi-Fi w trybie „eth”) nie wywołuje już fałszywego ostrzeżenia „rdzeń 0 zajęty … Pico przeciążone” – łączenie z siecią trwa z natury kilka–kilkanaście sekund.
- Zdarzenia Pico mogły zginąć (np. 24.11 brak wpisów i nagłówka startu przez ok. 12 min): zapis do pliku nie sprawdzał, czy się udał – przy braku miejsca na małym FS wpisy przepadały, a w RAM były już oznaczone jako zapisane. Teraz nieudany zapis zostaje w RAM i jest ponawiany (status pokazuje licznik błędów), pliki zdarzeń rotują przy 12 KB zamiast 16 KB (więcej wolnego miejsca na małym FS), zdarzenia trafiają na flash najpóźniej po 10 s, a przed planowym restartem zawsze.
- Czytelniejszy opis pinu resetu węzła: impuls 3,3 V (tranzystor/MOSFET) albo 0 V (np. TPS2553 odcinający zasilanie), stan poza impulsem i pełna lista zajętych pinów (Modbus, termostat, Ethernet).

## [0.48] – 2026-11-23

**Nieprzetestowane na sprzęcie: Modbus RTU i Ethernet.** Pozostałe funkcje 0.48 sprawdzone na Heltec V4 (firmware 2.8.3).

### Dodane
- Skrypt `wyslij_firmware.py` wkompilowany w Pico jest skompresowany gzip (ok. 107 KB → 34 KB, program Pico mniejszy o ok. 73 KB). Przeglądarka rozpakowuje go przy pobieraniu sama.
- Osobny mały system plików (64 KB) na końcu obszaru programu Pico na ustawienia, zdarzenia Pico i małe pliki stanu (płytka, mail, historia wgrań). Nie zależy od pakietu, logów węzła ani formatowania dużego LittleFS (także przy aktualizacji programu Pico zdarzenia teraz zostają). Kopia ustawień zostaje też w dużym FS. Przy pierwszym starcie pliki przenoszą się same. Status pokazuje zajętość obu. „Informacja o wersjach” pokazuje rozmiar programu Pico wobec limitu i zapas. Program Pico musi mieć mniej niż 974 848 B (ok. 950 KB; Arduino podaje maksimum 1 040 384 B, minus 64 KB), inaczej wszystko zostaje w dużym FS (wpis w zdarzeniach).
- **Modbus RTU (RS485)** na UART0: GP0 TX (pin 1), GP1 RX (pin 2), GP2 DE/RE (pin 4). Do 8 odczytów: nazwa, adres, funkcja 03/04, rejestr, typ (u16, s16, u32, s32, f32, z „r” = odwrócone słowa), mnożnik, offset, pole telemetrii środowiskowej Meshtastic, kanał i *do sieci* (odznaczone = odczyt tylko na stronie, przez LoRa i dla termostatu). Odpytywanie bez blokowania pętli (co 5–3600 s), błędy w zdarzeniach `[MODBUS]` raz do powrotu odczytu, wartości na pasku stanu i komendą LoRa `MODBUS`. Telemetria środowiskowa (`TELEMETRY_APP`) na wybrany kanał co ustawioną liczbę minut, pola zgrupowane per kanał; 0 = nie wysyłaj. Skrypt: `MODBUS`, `MB_BAUD`, `MB_ODPYT`, `MB_WYSYL`, `MB1`–`MB8`.
- **Termostat z odczytu Modbus** (źródło 3, `TERM_MODBUS` = numer odczytu).
- **Usuwanie pakietu firmware z Pico** na żądanie: przycisk *Usuń pakiet* (drugi rząd), LoRa `USUN_PAKIET:TAK`, skrypt `--usun-pakiet`. Domyślnie pakiet zostaje na Pico jako awaryjne firmware; usunięcie zwalnia miejsce na logi węzła. Odmowa w trakcie wgrywania i po przerwanym wgraniu (pakiet potrzebny do dokończenia).
- **Termostat na GP15 (pin 20)**: wyjście sterowane temperaturą Pico (z poprawką) albo czujnika węzła (telemetria środowiskowa). Dwa progi dają histerezę: *załącz* niżej niż *wyłącz* = grzałka (np. 2 / 5 °C), *załącz* wyżej = wentylator (np. 35 / 30 °C). Stan awaryjny przy braku odczytu (wyłączone albo załączone, po ustawionej liczbie minut), min. 1 min między przełączeniami, wyjście aktywne stanem wysokim (MOSFET) albo niskim (moduł przekaźnika). Przełączenia w zdarzeniach `[TERMO]`, stan na pasku i komendą LoRa `TERMOSTAT`; skrypt `TERMOSTAT`, `TERM_ZALACZ`, `TERM_WYLACZ`, `TERM_BRAK_MIN`, `TERM_BRAK`, `TERM_NISKO`, `TERM_POPRAWKA`.
- **Kontrola płytki przed wgraniem firmware**: nazwa firmware z pakietu (z pliku `firmware-NAZWA-wersja`, np. `heltec-v4`) musi być tą, którą węzeł zgłasza przez API (`pio_env`). Inaczej Pico odmawia – komunikat na stronie, w zdarzeniach i przez LoRa. Gdy węzeł nie odpowiada, Pico porównuje z ostatnią zapamiętaną nazwą. Dodatkowo, jednocześnie z nazwą, musi się zgadzać model płytki (`hw_model` węzła z `hwModel` z `.mt.json` – podają go oficjalne płytki), więc ta sama nazwa builda dla innej płytki nie przejdzie. Gdy nic nie wiadomo – wgrywa z ostrzeżeniem w zdarzeniach. Zmiana egzemplarza węzła (`device_id`) jest odnotowywana w zdarzeniach.
- **Zgoda na inną płytkę** (świadoma zmiana firmware): komenda LoRa `INNA_PLYTKA:nazwa`, przycisk *Inna płytka (1 h)* albo skrypt `--inna-plytka nazwa` – jedno wgranie, najwyżej 1 h, wpis w zdarzeniach i potwierdzenie LoRa. `INNA_PLYTKA` bez nazwy podaje stan kontroli.
- **Ustawienie *Kontrola płytki*** (domyślnie tak; skrypt `KONTROLA_PLYTKI=TAK/NIE`) i przycisk **Zapomnij węzeł** – po przełożeniu Pico do innego węzła usuwa historię wgrań, ostatnią wersję firmware, nazwę firmware węzła, logi i starty węzła (zostają ustawienia, zdarzenia Pico i pakiet).
- Skrypt odczytuje płytkę z samej binarki (ścieżki `.pio/libdeps/<płytka>/` zapisane przy kompilacji) i przerywa, gdy nie zgadza się z nazwą pliku i `.mt.json` – ręczna zmiana nazwy pliku nie oszuka kontroli. Do pakietu trafia nazwa z binarki.
- **Logi mailem** (SMTP z TLS, port 465): po każdym restarcie węzła (zamierzonym lub nie; najwyżej raz na godzinę) i co tydzień albo codziennie Pico wysyła komplet – niewysłany log węzła (jeden plik `.gz`), zdarzenia Pico i starty węzła. Przed rotacją, czyli zanim najstarsze logi węzła zostaną usunięte, wysyła sam niewysłany log węzła. Na żądanie – także przy wyłączonej wysyłce automatycznej (`MAIL_KOMPLET=-1`) – komplet wysyła przycisk *Wyślij logi mailem*, komenda LoRa `WYSLIJ_LOGI` (wynik wraca przez LoRa) albo skrypt `--logi-mail`. Błąd: ponowna próba co 30 min, powiadomienie LoRa najwyżej raz na dobę.
- **Alarm logowania mailem** (domyślnie włączony, `MAIL_ALARM`): błędne hasło, blokada adresu albo dostęp spoza listy IP – mail z adresem IP, typem (strona/skrypt) i liczbą prób; próby zbierane 2 min, mail najwyżej co 15 min.
- **Czytelne tematy maili**: `[Pico <węzeł>] Logi na żądanie / Logi po restarcie węzła / Raport tygodniowy – logi / Log węzła przed rotacją / ALARM: nieudane logowanie z <IP> – <data>`.
- **Ustawienia maila**: serwer SMTP (`serwer` albo `serwer:port`), login (adres nadawcy), hasło (nie jest pokazywane), odbiorca (kilka po przecinku), komplet co tydzień / codziennie / tylko po restarcie; skrypt `MAIL_SERWER`, `MAIL_LOGIN`, `MAIL_HASLO`, `MAIL_DO`, `MAIL_KOMPLET`. Pusty serwer = bez maili.

### Poprawione
- Wpis o wysłanym alarmie logowania podaje liczbę różnych adresów IP i liczbę wpisów (wcześniej „2 adres/y” przy jednym adresie ze złym hasłem i blokadą).
- Kontrola płytki od razu przy rozpoczęciu wysyłania: skrypt podaje Pico płytkę i model z pakietu, a Pico odmawia przed usunięciem starego pakietu i logów (wcześniej odmawiało dopiero po wysłaniu całego pakietu, a stary pakiet i logi były już usunięte). Przy błędzie przed wejściem w bootloader zdarzenia piszą, że węzeł jest nietknięty (wcześniej mylnie „zostaje w trybie bootloadera”). Dłuższe komunikaty flashowania nie są już ucinane. Po „Usuń firmware z flash” status nie pokazuje już błędu ostatniego flashowania usuniętego pakietu.
- Komendy LoRa nie były rozpoznawane z firmware węzła 2.8.3: przy części wiadomości węzeł nie wypisuje do logu linii z treścią („Received text msg”). Pico zostaje teraz stale klientem API węzła (heartbeat co 5 min, ponowne połączenie po restarcie węzła, sesji 4403 albo wgrywaniu), więc węzeł przekazuje każdą wiadomość jako pakiet z treścią. Działa, gdy węzeł ma `debug_log_api_enabled` (logi płyną wtedy jako LogRecord). Przy okazji znika „ToPhone queue full” w logu węzła. Gdy węzeł nie ma `debug_log_api_enabled` i nie da się go włączyć (np. węzeł managed), Pico przechodzi w tryb awaryjny: co 30 s łączy się na chwilę, odbiera zaległe wiadomości (komendy) i rozłącza się. W logu węzła są wtedy krótkie przerwy.
- Ustawienia: sieć STA, hasło do strony (token), kanał komend i hop limit przeniesione pod ustawienia AP (wszystko o sieci i dostępie w jednym miejscu). Przycisk „Zapisz i zrestartuj Pico” przemianowany na „Zapisz”, bo ustawienia działają bez restartu.
- Miejsce na pakiet Pico sprawdza na samym początku, licząc to, co usunie (stary pakiet, logi i starty węzła). Gdy pakiet się nie zmieści, odmawia z dokładnymi liczbami i niczego nie usuwa, więc stary pakiet awaryjny i logi zostają. Skrypt pokazuje ten komunikat i kończy.
- Przed przyjęciem pakietu firmware węzła Pico usuwa wszystkie logi i starty węzła z flasha (zdarzenia Pico zostają). W trakcie odbioru i wgrywania logi węzła nie są zapisywane na flash (poza dziennikiem etapów flashowania), a po wgraniu zapis wraca sam. Po pakiecie zostaje co najmniej 96 KB wolnego flasha (wcześniej 32 KB). Ustawienia, zdarzenia i starty węzła mają zawsze miejsce, także w trakcie odbioru pakietu.
- Ustawienia zapisywane są do pliku tymczasowego i dopiero potem podmieniane (na małym FS i jako kopia w dużym). Wcześniej zapis przy zapełnionym flashu (np. w trakcie odbioru pakietu firmware) mógł uciąć plik ustawień i Pico po restarcie wracało do domyślnych (bez Wi-Fi STA, adresu URL itd.).
- „Starty węzła”: start zapisuje się tylko wtedy, gdy po linii ESP-ROM przyjdzie baner Meshtastic (`//\ E S H T /\ S T / C`). Urwany start bez baneru (np. węzeł zresetowany przy starcie Pico, gdy log łapie się dopiero od „Booted…”) albo sam ESP-ROM nie jest już zapisywany jako start węzła i nie wywołuje maila „po restarcie węzła”. Baner przychodzący kilkanaście sekund po ESP-ROM (np. po restarcie hosta USB) należy do tego samego startu.
- Log węzła w mailu jest teraz zwykłym plikiem `pico_log_wezla_<data>_<od>-<do>.txt` (data wysyłki i numery kawałków w nazwie, więc pliki z kolejnych maili sortują się po kolei i widać luki) (Pico rozpakowuje go przy wysyłce). Wcześniejszy załącznik .gz, sklejony z wielu kawałków, serwery pocztowe (np. o2/WP) odrzucały jako „wirus” (554).
- Zapis ustawień kończył się „Wymagane hasło”: po dodaniu pól Modbus, maila i termostatu formularz ma ok. 65 pól, a Pico sprawdzało podpis tylko dla pierwszych 48. Limit podniesiony do 96.
- Przyciski pobierania (log węzła, starty, zdarzenia, skrypt) są wyszarzone z napisem „Przygotowuję plik…” do końca pobierania – kolejne kliknięcia nie uruchamiają pobierania od nowa.
- Ustawienia: mniejsza czcionka opisów pozycji (nazwy pozycji bez zmian); „poprawka” czujnika Pico nazwana „offset”. Przycisk „Usuń firmware z flash”.
- Po zakończeniu sesji na porcie węzła 4403 Pico wysyła węzłowi `disconnect`. Aplikacja często nie kończy sesji API, a węzeł gromadził wtedy pakiety „dla telefonu” aż do przepełnienia kolejki (`ToPhone queue full, drop packet` setki razy na godzinę w logu).
- Ustawienia domyślne zgodne ze schematem: reset węzła GP22 (pin 29), wybudzanie POWMAN GP14 (pin 19), termostat GP15 (pin 20). Przy aktualizacji do 0.47 pin resetu ustawiony wcześniej na GP15 jest jednorazowo przenoszony na GP22 (wpis w zdarzeniach).
- Po wgraniu firmware z konfiguracją Pico zgłaszało „debug_log_api_enabled wyłączone – brak pełnej sekcji security”, choć konfiguracja je włącza: oceniało stan odczytany przed zapisem konfiguracji. Teraz sprawdza węzeł od nowa 20 s po zakończeniu.
- Pasek stanu w trzech wierszach (węzeł / Pico i sieć / zasoby i logi), pole „złącze USB: wykryte urządzenie / puste” i płytka węzła.

## [0.44] – 2026-11-22

### Dodane
- **Kompresja logów węzła we flashu** (gzip, ok. 5×): kawałki po 32 KB tekstu, każdy jako osobny plik. *Pobierz logi z flash* na stronie daje rozpakowany .txt (rozpakowuje Pico), skrypt `--logi` pobiera .gz i rozpakowuje sam.
- **Dynamiczne miejsce na logi węzła**: zajmują całe wolne miejsce we flashu (zapas 256 KB), najstarsze kawałki znikają, gdy brakuje miejsca – także przed przyjęciem pakietu firmware (skrypt, strona, internet). Pasek stanu pokazuje, ile logu jest we flashu, na ile godzin starcza i stopień kompresji.
- **Ustawienie *Zapis logów węzła do flasha*** (domyślnie tak; skrypt `LOGI_FLASH=TAK/NIE`) – nie = logi węzła tylko w RAM.
- **Ustawienie *Filtr logów*** (skrypt `FILTR_LOGOW`): fragmenty oddzielone `;`, linie z nimi nie trafiają do flasha. Domyślnie puste = pełne logi.

### Zmienione
- Log węzła w RAM: 96 KB (było 48 KB); zapis do flasha po 32 KB albo co godzinę, zawsze do końca pełnej linii.
- Zdarzenia Pico zapisywane we flashu (2 × 32 KB, chronione – nigdy nie usuwane na pakiet); *Pobierz zdarzenia Pico* pokazuje też zdarzenia sprzed restartów.
- Próg przeciążenia rdzenia 1 (USB): 5 s (wysłanie wiadomości LoRa przez API trwa normalnie do ok. 2,5 s).
- *Pobierz log* wysyłany strumieniowo, podgląd na żywo pokazuje ostatnie 24 KB.
- Stare pliki logu `/log_a.txt`, `/log_b.txt` są usuwane przy pierwszym starcie.

## [0.41] – 2026-11-21

### Dodane
- **Kontrola zasobów Pico**: rekordy od startu (najmniej wolnego RAM, najdłuższy obieg pętli rdzenia 0 i 1), wolny RAM 10 min po starcie, wolne miejsce we flashu.
- **Ostrzeżenia w zdarzeniach i przez LoRa** (każdy rodzaj najwyżej raz na dobę): mało RAM (< 30 KB), możliwy wyciek pamięci (wolny RAM w spoczynku spada co godzinę przez 6 h, łącznie ≥ 16 KB), przeciążony rdzeń (obieg pętli > 5 s na każdym rdzeniu), mało miejsca we flashu (< 48 KB). Bez ostrzeżeń w trakcie operacji na firmware.
- **Ustawienie *Ostrzeżenia zasobów przez LoRa*** (domyślnie tak, skrypt `ZASOBY_LORA=TAK/NIE`) – przez LoRa idą tylko alarmy; wyłączone = sam wpis w zdarzeniach.
- **Komenda LoRa `ZASOBY`** – stan zasobów w jednej wiadomości; wpis `[ZASOBY]` w zdarzeniach co 3 h; rekordy i liczba ostrzeżeń w pasku stanu strony.
- Odpowiedź `ZASOBY` pokazuje zapas: wolne z całości i procent (RAM, flash), obiegi pętli na sekundę obu rdzeni.

### Pozostałe
- Instrukcja: rozdział o kontroli zasobów (progi, jak odczytać zapas) oraz całkowite czyszczenie Pico pakietem [Pico Universal Flash Nuke](https://github.com/Gadgetoid/pico-universal-flash-nuke) (sprawdzone na Pico 2 W).
- Źródła: linia `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` w `pico2w_flasher_meshtastic.ino` i `wyslij_firmware.py`.

## [0.40] – 2026-11-21

Zmiany od wydania 0.28 (wersje robocze 0.29–0.39 nie były publikowane).

### Dodane – bezpieczeństwo
- **Logowanie na stronie z sesją** (ciasteczko `HttpOnly`, `SameSite=Strict`, 128-bit, przypisane do adresu IP, wygasa po 30 min), przycisk *Wyloguj*. Zmiana hasła unieważnia wszystkie sesje.
- **Wymuszona zmiana domyślnych haseł** strony i sieci AP (min. 12 znaków) – do tego czasu flashowanie, pobieranie i zmiany ustawień są zablokowane.
- **Blokada zgadywania hasła**: 5 błędnych prób = blokada 60 s, każda kolejna dwa razy dłuższa (maks. 15 min), zgłoszenie przez LoRa.
- **Lista dozwolonych adresów `IP_DOZWOLONE`** w sieci domowej (Wi-Fi STA i Ethernet).
- **Podpisane żądania** strony i skryptu (HMAC-SHA256 z klucza z hasła i soli, rosnący licznik). Hasło nie jest wysyłane siecią, powtórzone żądanie jest odrzucane.
- **Sól hasła i identyfikator Pico** (12 znaków hex z numeru seryjnego układu). Skrypt: `--pico-id` i `--sol`, LoRa: `SOL`. Przeglądarka i skrypt ostrzegają, gdy sól się zmieni.
- **Skrypt loguje się jak przeglądarka**: hasło podajesz raz, skrypt pamięta tylko sesję. Skrypt pobrany ze strony nie zawiera hasła ani adresu Pico.
- **Ochrona przed cofnięciem wersji**: tylko ta sama albo nowsza wersja; starsza po jednorazowym przełączniku downgrade (strona, `DOWNGRADE:TAK`, ważny 24 h, wymaga NTP).
- **`mtnod.txt` podpisany hasłem i jednorazowym piaskiem** (6 znaków podawanych w komendzie LoRa), ze znacznikiem czasu i SHA-256 każdego pakietu. Zestaw nie nowszy niż ostatnio przyjęty jest odrzucany.
- **Zaszyfrowana konfiguracja węzła na serwerze** (klucz z hasła i piasku, znacznik HMAC).
- **Dziennik `[AUDYT]`**: logowania, zmiany ustawień, flashowanie, resety, pobrania, komendy LoRa, odmowy i blokady – z adresem IP lub nadawcą LoRa.
- Nagłówki bezpieczeństwa strony (`Content-Security-Policy`, `X-Frame-Options`, `nosniff`, `no-referrer`, `no-store`).

### Dodane – sieć i dostęp do węzła
- **Ethernet**: W5500-mini (SPI1, GP8–GP13) albo HAT W5100S (SPI0, GP16–GP21), wybór modułu i trybu sieci (`TRYB_SIECI`) w ustawieniach, stałe IP. **Nieprzetestowane – może nie działać.**
- **Port węzła TCP 4403** (`PORT_WEZLA:2h`, maks. 7 dni) dla aplikacji Meshtastic, CLI i VCOM – tylko adresy prywatne, samo się zamyka.
- **`STRONA` / `STRONA:WL` / `STRONA:WYL`** – wyłączenie strony w przeglądarce (403), skrypt i LoRa działają dalej.
- **Hop limit odpowiedzi LoRa** (`HOP:0–7`, domyślnie 3).

### Dodane – węzeł, flashowanie i logi
- **Strażnik węzła `BRAK_ODPOWIEDZI`**: sprawdzenie przez API, restart hosta USB, reset RTS, impuls na pinie resetu (stan aktywny i czas impulsu w ustawieniach); wynik zgłaszany przez LoRa. Przycisk *Reset węzła* na stronie.
- **Dziennik etapów flashowania** (`/flash.etap`): po zaniku zasilania albo restarcie Pico wgrywanie jest dokończone samo, do 3 prób na etap.
- **Automatyczne włączanie Debug log na węźle** (ustawienie *debug_log_api_auto*, domyślnie włączone). Skrypt sam dodaje `debug_log_api_enabled: true` do pakietu konfiguracji.
- **Log startów węzła**: 2 ostatnie starty, każdy do 24 KB (60 s od ESP-ROM, baneru MESHTASTIC albo „Booted”). Przycisk *Pobierz starty węzła*, skrypt `--logi` pobiera też `pico_starty_wezla.txt`.
- **Skrypt ustawia wszystko to, co strona** (`--ustaw`, `--pokaz-ustawienia`), oprócz hasła strony.
- Instrukcja: listy poleceń LoRa i skryptu, przykłady, schematy wyłączników TPS2552D i TPS2553DBVR.

### Zmienione
- **Domyślny pin resetu węzła: GP22 (pin 29)** – z dala od pinów modułów Ethernet. Po aktualizacji zapisany wcześniej pin zostaje – zmień go w *Pin resetu węzła* albo `--ustaw PIN_RESETU=22` i przełóż przewód.
- Opcja skryptu `--pico` ma teraz nazwę `--pico-id`.
- Zestaw plików z serwera z tym samym lub starszym znacznikiem czasu niż ostatnio przyjęty jest odrzucany.
- Restart węzła jest potwierdzany dopiero po linii „Use nodenum” z jego logu.

### Poprawione
- Komendy LoRa rozpoznawane także po nagłówku „decoded message” (węzły, które nie wypisują `handleReceived(REMOTE)`).
- `STRONA:WYL` nie zatrzymuje już całego serwera, tylko stronę.
- Zapis dziennika etapów z kontrolą odczytu i wymuszonym zapisem logu do flasha.
- Komunikat o braku pliku OTA w skrypcie.
- Skrypt nie pyta dwa razy o hasło (instalacja `requests` przed pytaniem o hasło).

## [0.28]

- Tryb POWMAN – głęboki sen Pico (ok. 0,3–1 mA), pobudka timerem (`POWMAN_TIME`) albo pinem GP14, okno czuwania `POWMAN_CZUWANIE`.
- Każda operacja na firmware wyłącza POWMAN automatycznie, z wiadomością LoRa.
- Logi węzła po komendach LoRa i po pobudce POWMAN (dekodowanie LogRecord, wymaga opcji Debug log).
- Kanał komend tylko prywatny z kluczem 256-bit.
- Bezpieczniejsza aktualizacja Pico (odrzuca UF2 i pliki bez `PICOVER=`), obowiązkowy reset węzła po aktualizacji Pico.
- Skrypt `wyslij_firmware.py` do pobrania ze strony Pico (`skrypt_py.h`).
- Odporność USB: jednorazowy restart Pico, gdy po starcie nie widać węzła; przycisk „Restart hosta USB” działa zawsze.
- Poprawki logów: długie wpisy, znaki sterujące, godzina w liniach z LogRecord.
