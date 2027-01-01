# Autonaprawa węzła – jak Pico pilnuje węzła

[English](AUTO_REPAIR.md) · wersja 1.10

Pico siedzi przy węźle cały czas: słyszy jego log na USB, pyta go przez API i widzi, kiedy węzeł znika albo się restartuje. Autonaprawa to zestaw „strażników”, które z tych obserwacji wyciągają wnioski i – gdy trzeba – same naprawiają węzeł. Wszystko, co robią, trafia do **zdarzeń Pico** i na stronę (wiersz *Naprawy*, kafelki *Ochrona* i *Zagrożenia*).

## Najważniejsza zasada

**O naprawie decyduje zachowanie węzła, nie napisy w jego logu.** Węzeł znika z USB, nie odpowiada przez API, restartuje się w kółko – to są fakty. Napisy w logu Meshtastic zmieniają się między wersjami, więc mogą naprawę najwyżej **wstrzymać** (np. „trwa OTA”), ale nigdy jej nie uruchamiają.

## Poziomy ochrony

Ustawiasz je w *Ustawieniach → Autonaprawa* (albo `--ustaw OCHRONA=…`, LoRa `OCHRONA:…`).

| Poziom | Co Pico robi |
|---|---|
| **WYŁĄCZONA** | nic nie naprawia; tryb awaryjny tylko alarmuje |
| **MIN** | tylko zapisuje, co by zrobiło („zrobiłbym…”) – dobre na początek, żeby zobaczyć, jak Pico ocenia Twój węzeł |
| **ŚREDNI** (domyślny) | restart USB, reset węzła (RTS), impuls na pinie resetu, przywracanie ustawień z kopii, pełna instalacja pustego węzła |
| **MAX** | dodatkowo wgrywa pakiet do węzła: sam program, konfiguracja, pełna instalacja |

Wgrywanie pakietu autonaprawa wykonuje tylko na MAX – to świadomy wybór. Limit wgrań: jedno, kolejne dopiero po kliknięciu *Odblokuj* (albo najwyżej raz na dobę – do wyboru).

## Co Pico wykrywa

- **Pętla restartów** – 3 nieplanowane starty w 30 min. Przyczynę startu Pico odczytuje z pierwszej linii ESP-ROM (`rst:`), a restarty zapowiedziane (po zmianie ustawień, po wgraniu) się nie liczą.
- **Awarie firmware** – druga awaria w 30 min.
- **Utrata ustawień** – region UNSET potwierdzony przez API.
- **Pusty węzeł** – brak programu („No bootable app partitions”, „invalid header: 0xffffffff”) → od razu pełna instalacja z pakietu.
- **Węzeł milczy** – jest na USB, ale 3 pytania API co 10 min zostają bez odpowiedzi.
- **Cisza w logach** – 15 min bez żadnej linii.
- **Znikanie z USB** – 3 razy w 10 min: zapis i wiadomość LoRa (zwykle kabel albo zasilanie).
- **Błąd radia LoRa** i **rozbiegane nadawanie** – zapis i punkty w kafelku *Zagrożenia*.

**Wzorzec startu:** dla każdej wersji firmware Pico uczy się, jak wygląda poprawny start węzła (3 dobre, naturalne starty). Po aktualizacji Meshtastic uczy się od nowa, więc nie ma fałszywych alarmów. Przycisk *Ucz od nowa* kasuje wzorzec.

## Drabina naprawy

Pico nie zaczyna od najcięższego kroku. Idzie po kolei i po każdym kroku patrzy 10 minut, czy pomogło:

1. **Restart hosta USB**, potem **reset RTS**, potem **impuls na pinie resetu** (strażnik węzła, najwyżej 3 razy na dobę).
2. **Sam program** z pakietu – ustawienia węzła zostają.
3. **Konfiguracja** – najpierw z kopii ustawień, potem z pakietu.
4. **Pełna instalacja** z pakietu (i kopia ustawień po niej).

Kroki, których pakiet nie ma, są pomijane. Utrata ustawień zaczyna od kroku 3, pusty węzeł od razu od kroku 4. Wynik każdej naprawy: **POMOGŁO** albo **NIE POMOGŁO** (wtedy wiadomość LoRa i mail z logami).

## Bezpieczniki – kiedy Pico nie naprawia

- przez pierwsze 30 min po starcie Pico (tylko zapis),
- dopóki węzeł choć raz nie pracował poprawnie (1 h albo udane wgranie z Pico) – autonaprawa uzbraja się dopiero wtedy,
- w trakcie Twojej pracy: OTA z aplikacji, sesja na porcie 4403, 10 min po Twojej operacji, do 24 h po ustawieniach fabrycznych zleconych przez Ciebie,
- gdy trwa inna naprawa – nad kolejnością czuwa **arbiter**: naraz naprawia tylko jeden mechanizm, najpierw tryb awaryjny, potem ochrona ustawień, strażnik wersji, strażnik ciszy, na końcu drabina.

Każde „zrobiłbym” Pico ocenia po 30 min: problem minął sam albo trwał. To pozwala sprawdzić autonaprawę na poziomie MIN, zanim da się jej wolną rękę.

## Strażnik wersji

- Obniżenie wersji firmware spoza Pico (np. z telefonu) bez zgody **DOWNGRADE** (ważnej 24 h) → po 10 min stabilnej pracy Pico wgrywa z powrotem sam program z pakietu.
- **Zawieszone OTA** z telefonu (węzeł utknął w loaderze): po 30 min Pico przywraca program z pakietu. Sprawdzone na Heltec V4 i XIAO.
- Chcesz celowo zejść niżej z telefonu? Najpierw włącz DOWNGRADE na Pico (strona albo LoRa), inaczej strażnik przywróci wyższą wersję.

## Kopia i ochrona ustawień węzła

- Pico czyta ustawienia węzła przez API i trzyma je **zaszyfrowane kluczem Pico**: **kopia A** (bieżąca) i **kopia B** (pewna – A, która przetrwała 24 h spokojnej pracy). Na stronie widać tylko liczniki sekcji, wersję i rozmiar – nigdy treść.
- Co godzinę (i 2 min po Twojej sesji) Pico porównuje ustawienia z kopią. **Legalna zmiana** (Twoja sesja) → nowa kopia A. **Zmiana bez legalnego dostępu** → wpis, punkty, LoRa i drabina: kopia A → kopia B → sam program → pełna instalacja z B.
- Przywracanie ręczne: przyciski *Przywróć z kopii A* / *Przywróć z pewnej B*, skrypt `--przywroc-kopie [--pewna]`, LoRa `PRZYWROC_KOPIE:TAK|PEWNA|WYMUS`.
- *Przyjmij obecne ustawienia* zapisuje bieżący stan węzła jako nową kopię.

### Kolejność przywracania – zawsze ta sama

Ustawienia wracają do węzła w kolejności skryptu: właściciel, kanały, config, moduły → `security` (klucze) → `device` (rola) → **`lora` (region i preset) zawsze na końcu**, po wgraniu programu, jeden restart. Region ustawiony za wcześnie sprawia, że węzeł bez klucza generuje nowy – a w Meshtastic 2.8 **numer węzła wynika z klucza publicznego**. Dzięki tej kolejności po pełnym kasowaniu wraca stary numer węzła.

Po przywróceniu Pico sprawdza numer węzła: zgodny → jeden wpis; inny → jeden restart węzła; nadal inny → wpis i wiadomość LoRa.

## Blokada konfiguracji

Opcja dla węzłów, których ustawień nikt nie ma prawa zmieniać: **każda** zmiana spoza Pico jest cofana do kopii A (sprawdzanie co kilka minut). Włączanie i wyłączanie: strona, skrypt `--ustaw BLOKADA=…`, LoRa `@Pico BLOKADA:WL 123456` / `BLOKADA:WYL 123456` – przez LoRa tylko z jednorazowym kodem z aplikacji TOTP (Google Authenticator, Aegis itp.). Po kilku złych kodach w ciągu doby – pauza 24 h.

## Tryb awaryjny węzła

Gdy węzeł nie uruchamia programu (pętla restartów, tryb programowania, brak programu), Pico przechodzi w tryb awaryjny: **wszystkie inne procedury stoją**, a Pico prowadzi węzeł krok po kroku aż do pełnej instalacji. Po pełnej instalacji bez konfiguracji Bluetooth dostaje stały PIN, a kopia ustawień wraca 90 s po starcie. Stan: LoRa `AWARIA`, przerwanie: `AWARIA:STOP`.

## Pełna instalacja bez kasowania

Przed pełną instalacją Pico porównuje tablicę partycji węzła z pakietem (MD5). Zgodna → instalacja **bez kasowania**: ustawienia, klucze i numer węzła zostają. Inna → pełne kasowanie. Plan awaryjny: region UNSET po instalacji → kopia ustawień; węzeł nie wstaje w 5 min → instalacja z pełnym kasowaniem.

## Kasowanie NVS węzła

NVS to mały obszar z parowaniami Bluetooth i stanem OTA (ustawienia Meshtastic leżą gdzie indziej). Stare dane BT potrafią po zmianie wersji zawiesić start węzła. Kasowanie: przycisk *Kasuj NVS węzła*, skrypt `--kasuj-nvs`, LoRa `KASUJ_NVS:TAK` (teraz) albo `KASUJ_NVS:WGRANIE` (przy najbliższym wgraniu).

## Kafelek „Zagrożenia”

Kafelek sumuje punkty z ostatnich 24 h w sześciu grupach. Każde podejrzane zdarzenie dodaje punkty do swojej grupy; po 24 h wygasają godzina po godzinie. „0/10” to suma, 10 to próg.

| Grupa | Za co punkty |
|---|---|
| Restarty/awarie | nieplanowany restart 1; awaria firmware 2; błąd RAM/LittleFS 2; węzeł podłączony, a 15 min nic nie przysyła 2 |
| Radio | błąd startu radia 2; 3 h bez odebranego pakietu, gdy zwykle jest ≥ 5/h 2 |
| Konfiguracja | zmiana z nieznanego źródła 5 (8 przy ważnej sekcji, np. Security); ustawienia fabryczne zlecone na węźle 5; utrata ustawień 3 |
| Obcy dostęp | odrzucona komenda administracyjna 3; obcy klient API na USB węzła 2; zmiana bez legalnego dostępu 5 |
| Nadawanie | rozbiegane nadawanie 3; „katarynka” (za dużo własnych nadań na godzinę) 3 |
| Zasilanie | start Pico po zaniku zasilania 1 |

Od 6 pkt – wpis w zdarzeniach z rozbiciem na grupy; od 10 pkt – wpis „próg reakcji” i wiadomość LoRa (najwyżej raz na dobę). **Punkty niczego nie naprawiają** – to ocena, jak nerwowa była doba. Naprawiają strażnicy, według swoich reguł.

## Stan testów

Sprawdzone w testach: aktualizacje, zawieszone i cofnięte OTA, strażnik ciszy, pełne kasowanie węzła i przywrócenie kopii z kontrolą numeru, instalacja pustego węzła, ochrona ustawień z drabiną kopii, blokada konfiguracji z kodami TOTP, praca kilku Pico przez wiele dób bez fałszywych alarmów.

Niektóre rzadkie awarie (np. błąd radia, pętla restartów z błędu firmware) nie wystąpiły jeszcze w praktyce. Jeśli się zdarzą, zdarzenia Pico pokażą krok po kroku, co Pico zrobiło – prześlij je (bez prywatnych danych) w zgłoszeniu.
