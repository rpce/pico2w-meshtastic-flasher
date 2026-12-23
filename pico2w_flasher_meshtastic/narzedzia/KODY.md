> **Dotyczy wyłącznie wersji 1.07.c.** Od 1.08 komunikaty są w programie czytelne, bez kodów – ten plik nie będzie już potrzebny.

# KODY.md - kody komunikatow technicznych Pico2W flashera (od 1.04.a)

Format w logu: `[TAG] #Xnnn wartosc1|wartosc2|...` - wartosci w kolejnosci znacznikow %.. w opisie.
Odczyt: `python czytaj_log.py plik.txt` (albo wklej linie). Litery: P PICO, E ESP, N ANALIZA (techniczne slady autonaprawy; zwykle wpisy [NAPRAWA] sa czytelne), C CFG, W POWMAN, D DOSTEP.
Nowe kody dopisujemy na koncu danej litery; numerow nie zmieniamy ani nie uzywamy ponownie.

| Kod | Tag | Opis (format printf) |
|---|---|---|
| P001 | PICO | Brak urzadzenia na linii USB - restart hosta pominiety |
| P002 | PICO | Restart hosta USB pominiety - host uruchomiony od nowa przed chwila |
| P003 | PICO | Host USB uruchomiony ponownie (wolne spinlocki: %d) |
| P004 | PICO | Cichy port 303A:1001 - proba otwarcia portu (DTR=1 na 3 s) |
| P005 | PICO | Port 303A:1001 zachowuje sie jak programowy (OTG, domyslny ID arduino-esp32) - port otwarty, dalej obslugiwany jak programowy |
| E001 | ESP | Przy zgloszeniu wezla: 1200 bd %s, sekwencja linii %d/5 potwierdzona |
| E002 | ESP | Programowy USB: proba %d/%d - wezla brak na USB |
| E003 | ESP | Wezel z portem sprzetowym albo mostkiem (VID %04X PID %04X) |
| E004 | ESP | Wezel z programowym portem USB (VID %04X PID %04X) - proba %d/%d: 1200 bd + sekwencja Arduino |
| E005 | ESP | 1200 bd: %s, sekwencja: %s - czekam na ponowne zgloszenie wezla |
| E006 | ESP | Wezel w trybie programowania ukladu: VID %04X PID %04X |
| E007 | ESP | Wezel nie przeszedl w tryb programowania po 1200 bd |
| E008 | ESP | Tryb programowania przez USB OTG - bez sekwencji DTR/RTS |
| E009 | ESP | Port 303A:1001 zachowuje sie jak programowy (OTG) - uzyto 1200 bd |
| N001 | ANALIZA | restart wezla: rst 0x%x %s - %s, nie liczony do petli restartow |
| N002 | ANALIZA | restart wezla: przyczyna nieznana (brak linii rst - urwany poczatek) - liczony do petli restartow |
| N003 | ANALIZA | restart wezla: rst 0x%x %s - awaria/restart programu bez zapowiedzi, liczony do petli restartow |
| P006 | PICO | Wezel bez debug_log_api_enabled - komendy LoRa sprawdzane co 30 s (tryb awaryjny, krotkie przerwy w logu wezla) |
| P007 | PICO | Wezel: security.debug_log_api_enabled wlaczone - logi plyna takze w trybie API |
| P008 | PICO | Wezel nadal ma debug_log_api_enabled wylaczone po 2 probach - nie ponawiam do restartu Pico |
| P009 | PICO | Wezel: debug_log_api_enabled wylaczone, ale wezel jest 'managed' (is_managed) - Pico nie moze tego zmienic lokalnie |
| P010 | PICO | Wezel: debug_log_api_enabled wylaczone - brak pelnej sekcji security (klucza) z wezla, nie zmieniam. Wlacz recznie |
| P011 | PICO | Wezel: security.debug_log_api_enabled wylaczone - wlaczam (opcja debug_log_api_auto_enabled); wezel zrestartuje sie |
| P012 | PICO | Wlaczenie debug_log_api_enabled: wezel nie odpowiada |
| P013 | PICO | USB bez logow, ale wezel odpowiada przez API - pracuje, bez restartu hosta |
| C001 | CFG | Wezel wystartowal ponownie: nodenum 0x%08lX%s |
| P014 | PICO | Wezel wystartowal od nowa (nodenum 0x%08lX), logi plyna - bez restartu hosta USB |
| P015 | PICO | Wezel wystartowal od nowa (widac start ESP-ROM; linia z numerem wezla nie doszla cala), logi plyna - bez restartu hosta USB |
| P016 | PICO | Logi z wezla plyna, ale nie widac nowego startu wezla (reset nie zadzialal?) - bez restartu hosta USB |
| P017 | PICO | Brak logow z wezla po 2 restartach hosta USB |
| C002 | CFG | Wezel 0x%08lX, odebrano %lu ramek. Konfiguracja '%s': %u komend |
| C003 | CFG | %d. %s: ponowienie odrzucone (blad %u) - pierwsza proba najpewniej zastosowana |
| C004 | CFG | %d. %s: przyjete bez odpowiedzi (kod 8) - traktuje jako OK |
| C005 | CFG | %d. %s: brak potwierdzenia (wezel mogl juz zaczac restart) |
| P018 | PICO | Rozklad partycji na wezle nieznany (brak pelnej instalacji z Pico 0.66+) - bez kontroli |
| P019 | PICO | Wersja z wezla w zlym formacie ('%s') - pomijam |
| P020 | PICO | Wezel nie podal wersji - porownuje z ostatnia znana: %s |
| P021 | PICO | Spis miejsca na logi: przeglad flasha trwal %lu ms (duzy albo wolny uklad) - dziala, ale strona moze wtedy chwile czekac |
| P022 | PICO | Start wezla bez baneru Meshtastic (urwany poczatek, np. po starcie Pico, albo sam reset USB) - nie zapisano jako start wezla |
| P023 | PICO | Start wezla po resecie zleconym przez Pico (po aktualizacji) niepelny - bez maila |
| P024 | PICO | Zewnetrzny flash: nie sprawdzam - pin resetu wezla GP%d jest na GP4-GP7 |
| P025 | PICO | Zewnetrzny flash: brak wolnej maszyny PIO - nie sprawdzam |
| P026 | PICO | Zewnetrzny flash: przy SPI %d MHz zly odczyt (ID %02X %02X %02X) - za szybko dla tego polaczenia, ustawiono %d MHz |
| P027 | PICO | Zewnetrzny flash: brak (GP4-GP7; odczyt ID %02X %02X %02X) |
| P028 | PICO | Zewnetrzny flash: %s, %lu MB (ID %02X %02X %02X), GP4-GP7, SPI na PIO %d MHz |
| P029 | PICO | Stos rdzenia 0: najmniejszy zapas od startu %lu B (z 8192) |
| P030 | PICO | Ethernet W5100S: przerwania IMR 0x%02X IMR2 0x%02X, IR 0x%02X IR2 0x%02X%s |
| P031 | PICO | Ethernet %s: %s (flaga IR 0x%02X%s; lacznie: nieosiagalny %lu, inne %lu) - informacyjnie, flaga skasowana%s |
| P032 | PICO | Ethernet: uruchomienie modulu trwalo %lu ms |
| P033 | PICO | DIAG Ethernet przy braku lacza: %s; host USB restart %lu s temu, wezel na USB: %s |
| P034 | PICO | Ethernet - diagnoza (brama %s bez odpowiedzi: %s): %s %s 0x%02X (ma byc 0x%02X), MR 0x%02X, %s 0x%02X, IR 0x%02X %s 0x%02X %s 0x%02X |
| P035 | PICO | Ethernet - diagnoza c.d.: gniazdo 0 MR 0x%02X CR 0x%02X IR 0x%02X SR 0x%02X (MACRAW = 0x42), TX wolne %u B, RX %u B; pin INT %d; lwIP: w uzyciu %d, blokada rdzen %d, IRQ do wlaczenia %d, interfejs %s/%s |
| P036 | PICO | Ethernet: odbior pakietu stoi 30 s - sprawdzam brame |
| P037 | PICO | Ethernet: priorytet przerwania pinow 0x%02X (timer 0x%02X) - ochrona przed zakleszczeniem puli alarmow |
| P038 | PICO | Przyczyna restartu: assert w programie albo bibliotece (szczegoly nizej) - nie zawieszenie rdzenia |
| P039 | PICO | Przyczyna restartu: HardFault (szczegoly nizej) - nie zawieszenie rdzenia |
| P040 | PICO | Restartu samego rdzenia 1 nie bylo: rdzen 1 trzymal blokade (pliki / sterta / logi / LoRa / MQTT / lwIP) - restart calego Pico |
| P041 | PICO | Ratowanie rdzenia 1 bez restartu Pico nie pomoglo (%s) |
| P042 | PICO | Straznik rdzenia 0: PC 0x%08lX (%s), LR 0x%08lX - funkcja: arm-none-eabi-addr2line -f -C -e <.elf tej kompilacji> 0x%08lX 0x%08lX |
| P043 | PICO | Straznik rdzenia 0: brak sladu (PC 0x%08lX) |
| P044 | PICO | Straznik: probki sprzed restartu nie przetrwaly (znacznik 0x%08lX, i0 %lu, i1 %lu, obszar 0x%08lX) |
| P045 | PICO | *** ASSERT przed restartem (rdzen %lu): %s:%lu, funkcja %s, warunek: %s, wywolal LR 0x%08lX - funkcja: narzedzia/adres.py *** |
| W001 | POWMAN | diag: chip_reset=0x%08lx pwrup=0x%lx scratch0=0x%08lx |
| P046 | PICO | Ethernet %s: brak odpowiedzi modulu (ver=0x%02X) - nie usypiam |
| P047 | PICO | Straznik rdzenia 0: brak wolnego alarmu sprzetowego - wylaczony |
| P048 | PICO | HardFault rdzenia %lu: PC 0x%08lX (%s), LR 0x%08lX, xPSR 0x%08lX - funkcja: narzedzia/adres.py |
| P049 | PICO | HardFault: CFSR 0x%08lX, HFSR 0x%08lX%s%s%s |
| P050 | PICO | HardFault: panic() - blad wykryty przez SDK/biblioteke (nie zly wskaznik) |
| P051 | PICO | HardFault - stos (adresy powrotu, od wierzchu):%s |
| P052 | PICO | PULAPKA IRQ 21: ok. %lu s po starcie rdzen 0 przez 1 s bez przerwy w przerwaniu pinow (IO_IRQ_BANK0); PC 0x%08lX, LR 0x%08lX - funkcja: narzedzia/adres.py |
| P053 | PICO | PULAPKA IRQ 21: pin INT GP%lu = %s; przerwanie wlaczone: %s; zgloszone: %s; surowe: %s; piny zglaszajace:%s |
| P054 | PICO | PULAPKA IRQ 21: lwIP w uzyciu %lu, IRQ do wlaczenia %lu |
| P055 | PICO | PULAPKA IRQ 21: rejestry modulu nieodczytane (%s) |
| P056 | PICO | PULAPKA IRQ 21: W5100S VERR 0x%02X, IR 0x%02X, IMR 0x%02X, IR2 0x%02X, IMR2 0x%02X, PHYSR0 0x%02X; gniazdo 0: IR 0x%02X, SR 0x%02X, IMR 0x%02X, RX %u B |
| P057 | PICO | PULAPKA IRQ 21: W5500 VERSIONR 0x%02X, IR 0x%02X, IMR 0x%02X, SIR 0x%02X, SIMR 0x%02X, PHYCFGR 0x%02X; gniazdo 0: IR 0x%02X, SR 0x%02X, IMR 0x%02X, RX %u B |
| P058 | PICO | *** Rdzen 1 stoi, trzymajac blokade: %s - bez restartu rdzenia 1; restart calego Pico (watchdog) *** |
| P059 | PICO | Rdzen 1 (USB) wznowiony %s - bez restartu Pico |
| P060 | PICO | *** Rdzen 1 (USB) stoi od %lu ms (krok: %s, sesja 4403: %s) - reset kontrolera USB *** |
| P061 | PICO | *** Zawieszenie w starcie hosta USB - od razu restart rdzenia 1 i reset wezla *** |
| P062 | PICO | *** Rdzen 1 nadal stoi - restart rdzenia 1 *** |
| N004 | ANALIZA | pominiete (%s trwa - obrona wstrzymana): %s |
| N005 | ANALIZA | lista fraz %s: potwierdzona '%s' (%s) - %d/17 |
| N006 | ANALIZA | start programu OTA na wezle (aktualizacja z aplikacji) - pominiety w nauce wzorca |
| N007 | ANALIZA | start wezla bez zadnego znacznika (zapis niepelny - wiekszosc startu zginela, np. przy zacieciu USB) - pominiety w nauce wzorca |
| N008 | ANALIZA | start wezla - znaczniki: %s \| brak: %s \| wersja %s, hwVendor %u, NVS %s%s%s |
| N009 | ANALIZA | wzorzec startu %s: ten start pominiety w nauce (%s) |
| P063 | PICO | Port programowy wezla zniknal z USB - czekam bez restartu hosta (wroci po restarcie wezla; jesli nie: restart Pico z przycisku) |
| P064 | PICO | [USB] diagnoza: szybkie odzyskanie nie zadzialalo - etap %u, pilnowanie %s, od ESP-ROM %lu s, CDC %s, ostatni bajt %lu s temu, baner %d |
| P065 | PICO | Rdzen 1 uruchomiony od nowa - impuls resetu wezla (GP%d, %d s), potem host USB za 8 s |
| P066 | PICO | Rdzen 1 uruchomiony od nowa - host USB za 8 s (wezel konczy start; pin resetu wezla wylaczony) |
| P067 | PICO | Reset wezla pominiety: port programowy USB (bez linii RTS) - restart przez aplikacje, komende LoRa albo zasilanie |
| P068 | PICO | Rdzen 1 wrocil po resecie kontrolera USB - odbudowa hosta USB |
| P069 | PICO | Port programowy: nie udalo sie otworzyc portu (DTR) - ponowie przy ciszy |
| P070 | PICO | Po aktualizacji Pico: wezel na porcie programowym USB - bez resetu (port nie ma RTS) |
| P071 | PICO | Port programowy cichy - ponownie otwieram port (DTR=1) |
| P072 | PICO | Wezel podlaczony, ale nie wysyla logow (tryb API sprzed restartu Pico) - zamykam sesje API |
| P073 | PICO | [USB] Zaciecie przy starcie wezla: %s ostatni bajt %ld ms, cisza %lu ms, akcja %s, %s%lu ms |

## Slady krokow (watchdog, rdzen 1 - R, rdzen 0 - S)

| Kod | Krok |
|---|---|
| R0 | rdzen 1: praca normalna |
| R1 | rdzen 1: restart hosta USB (deinit) |
| R2 | rdzen 1: restart hosta USB (init) |
| R3 | rdzen 1: czekanie na start wezla |
| R4 | rdzen 1: laczenie API |
| R5 | rdzen 1: wysylanie konfiguracji |
| R6 | rdzen 1: flashowanie ESP |
| R7 | rdzen 1: czekanie na restart wezla |
| R8 | rdzen 1: odbior pakietu |
| R9 | rdzen 1: sesja 4403: zapis do wezla (USB) |
| R10 | rdzen 1: odczyt z wezla (USB) |
| R11 | rdzen 1: USBHost.task() |
| R12 | rdzen 1: usbStallService() |
| R13 | rdzen 1: zapis dziennika flashowania i logow na flash (rdzen 1) |
| S0 | rdzen 0: praca normalna |
| S1 | rdzen 0: MQTT: DNS brokera |
| S2 | rdzen 0: MQTT: laczenie TCP z brokerem |
| S3 | rdzen 0: MQTT: czekanie na odpowiedz brokera |
| S4 | rdzen 0: przekaznik MQTT (AP): laczenie z brokerem |
| S5 | rdzen 0: wysylka maila |
| S6 | rdzen 0: obsluga strony |
| S7 | rdzen 0: port 4403: odbior od klienta |
| S8 | rdzen 0: port 4403: wysylanie do klienta (TCP) |
| S9 | rdzen 0: wezly w AP |
| S10 | rdzen 0: siec (Wi-Fi/Ethernet) |
| S11 | rdzen 0: zapis logow na flash |
| S12 | rdzen 0: Modbus |
| S13 | rdzen 0: MQTT |
| S14 | rdzen 0: inne uslugi |
| S15 | rdzen 0: komendy LoRa |
| S16 | rdzen 0: zapis zdarzen na flash |
| S17 | rdzen 0: uspienie/POWMAN |
| S18 | rdzen 0: kontrola plytki/terminal |
| S19 | rdzen 0: powrot wezla na USB |
| S20 | rdzen 0: wysylka maila: obsluga zapytania strony/skryptu (odpowiedz 'zajete') |
| S21 | rdzen 0: straznik Ethernetu (ping bramy / ARP / reset modulu) |
