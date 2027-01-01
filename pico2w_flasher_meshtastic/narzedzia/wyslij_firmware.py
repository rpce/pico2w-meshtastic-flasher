#!/usr/bin/env python3
"""
wyslij_firmware.py - pomyslodawca projektu: Rafal Cichosz (rpc)
Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>

Wysyla firmware Meshtastic (i opcjonalnie konfiguracje) do Pico 2 W, ktore wgrywa je do wezla ESP32-S3 przez USB.
Pliki pomocnicze (.mt.json, mt-<mcu>-ota.bin, littlefs-*.bin) sa brane z folderu podanego pliku firmware.

TRYBY (rodzaj wgrania wynika z podanego pliku):
  1) AKTUALIZACJA - sam program, ustawienia/klucze/NVS zostaja, konfiguracja niepotrzebna:
     python3 wyslij_firmware.py -f firmware-heltec-v4-2.8.3.xxx.bin
  2) PELNA INSTALACJA - kasowanie CALEGO flasha + factory + OTA + LittleFS, potem konfiguracja z pliku:
     python3 wyslij_firmware.py -f firmware-heltec-v4-2.8.3.xxx.factory.bin -c node.yaml
     (bez -c wezel zostanie z ustawieniami fabrycznymi)
  3) FACTORY BEZ KASOWANIA CALEGO FLASHA - nadpisuje bootloader, tablice partycji, program i czysci NVS,
     dlatego WYMAGA pliku konfiguracji:
     python3 wyslij_firmware.py -f firmware-...factory.bin --tylko-factory -c node.yaml
  4) SAMA KONFIGURACJA (bez wgrywania firmware):
     python3 wyslij_firmware.py --tylko-konfiguracja -c node.yaml
  Specjalne:
     -f firmware-....mt.json --tylko-ota [--ota PLIK] (tylko partycja OTA; .mt.json = adres partycji,
                                                      mozna tez podac factory.bin, obok ktorego lezy)
     -f firmware-...factory.bin --ota moj-ota.bin    (pelna instalacja z wlasnym plikiem OTA)
     -f firmware-...factory.bin --reset-ustawien -c node.yaml  (czysci NVS + otadata, swiezy LittleFS,
                                                     program zostaje; potem konfiguracja z pliku)

Przydatne opcje:
  --tylko-wyslij           tylko wyslij pakiet na Pico; wgranie pozniej przyciskiem na stronie
  --pokaz-konfiguracje     podglad komend z pliku konfiguracji (nic nie wysyla)
  --pokaz-pin              PIN awaryjny Bluetooth wezla (tryb awaryjny Pico) z hasla strony i soli - offline
  --ip ADRES               adres Pico (AP: 192.168.4.1, STA: adres z routera albo pico-flasher.local)
  --token HASLO            haslo/token Pico (to samo co do strony)

Wysylanie w dwoch krokach (gdy komputer nie moze miec naraz internetu i polaczenia z Pico,
np. Pico w trybie AP - siec Pico nie ma internetu, a biblioteka meshtastic jest pobierana z internetu):
  1) z internetem - tylko zbuduj pakiet i zapisz do pliku (nic nie wysyla):
     python3 wyslij_firmware.py -f firmware-...factory.bin -c node.yaml --zapisz pakiet.bin
  2) polaczony z Wi-Fi Pico - wyslij gotowy plik (nie potrzebuje internetu ani biblioteki meshtastic):
     python3 wyslij_firmware.py --wyslij-pakiet pakiet.bin                  (wyslij i wgraj)
     python3 wyslij_firmware.py --wyslij-pakiet pakiet.bin --tylko-wyslij   (tylko wyslij, wgranie z przycisku)
  Gdy Pico jest w Twojej sieci (tryb STA), wystarczy jedno polecenie - te dwa kroki sa niepotrzebne.

Aktualizacja programu Pico przez Wi-Fi (plik .bin: Arduino IDE -> Szkic -> Eksportuj skompilowany plik binarny):
  python3 wyslij_firmware.py --pico-fw pico2w_flasher_meshtastic.ino.bin --ip 192.168.1.26
  (usuwa pakiet ESP32-S3 z Pico i formatuje LittleFS; ustawienia Pico zostaja)

WYMAGANE PLIKI (w jednym folderze, np. rozpakowane wydanie Meshtastic dla plytki):
  aktualizacja (-f firmware-XXX.bin):
     firmware-XXX.bin, firmware-XXX.mt.json
  pelna instalacja / --tylko-factory / --reset-ustawien (-f firmware-XXX.factory.bin):
     firmware-XXX.factory.bin   - bootloader + tablica partycji + program
     firmware-XXX.mt.json       - adresy partycji (bez niego skrypt nie wie, gdzie co wgrac)
     mt-esp32s3-ota.bin         - program OTA (albo wlasny: --ota PLIK)
     littlefs-XXX.bin           - system plikow (pelna instalacja i --reset-ustawien)
  konfiguracja (-c): node.yaml (meshtastic --export-config) albo kopia .cfg z aplikacji Android
  aktualizacja Pico (--pico-fw): plik .bin ze szkicu Pico (nie .uf2)
  Brak ktoregokolwiek pliku = skrypt konczy sie bledem, nic nie wysyla.

AKTUALIZACJA PRZEZ INTERNET (Pico w trybie STA pobiera pliki z Twojego serwera WWW):
  Opcja --przygotuj-serwer FOLDER tworzy (albo uzupelnia) podfolder z gotowymi plikami do wgrania na serwer:
     pelna.mtpk         - pelna instalacja: factory + OTA + LittleFS + konfiguracja z -c (kasuje caly flash wezla)
     aktualizacja.mtpk  - zwykla aktualizacja: sam firmware-*.bin (ustawienia i dane wezla zostaja)
     pico.bin           - nowy program Pico (ustawienia Pico zostaja, nowe opcje dostaja wartosci domyslne)
     mtnod.txt          - lista: typ|wersja|plik|rozmiar|CRC32 + podpis HMAC-SHA256 tokenem Pico
  Dlaczego osobny folder: Pico nie umie zamienic YAML na konfiguracje ani rozpakowac wydania Meshtastic -
  dostaje gotowe pakiety (te same, co przy wysylaniu skryptem), a podpis chroni przed podmiana plikow.
  Sciezki w mtnod.txt sa wzgledne (pliki leza obok mtnod.txt), wiec wystarczy wgrac CALY folder na serwer
  i wpisac w Pico adres samego mtnod.txt (strona: Ustawienia, albo LoRa: ADRES_URL:https://.../mtnod.txt).
  Mozna tez wpisac w mtnod.txt pelne adresy https://... w kolumnie 'plik' - podpis tego nie obejmuje.
  Token (--token) musi byc taki sam jak w Pico - inaczej Pico odrzuci mtnod.txt.
  Istniejacy folder: podmieniane sa tylko podane czesci, pozostale wpisy mtnod.txt zostaja.

  Pliki wezla - pelna instalacja + aktualizacja (aktualizacja znaleziona obok factory):
     python3 wyslij_firmware.py --przygotuj-serwer komin -f firmware-heltec-v4-2.8.3.xxx.factory.bin -c komin.yaml --token MojeHaslo
  Plik OTA (mt-esp32s3-ota.bin) i LittleFS sa brane automatycznie z folderu firmware, jak przy zwyklej
  pelnej instalacji; wlasny plik OTA: dodaj --ota moj-ota.bin
  Tylko aktualizacja wezla:
     python3 wyslij_firmware.py --przygotuj-serwer komin -f firmware-heltec-v4-2.8.3.xxx.bin --token MojeHaslo
  Program Pico - zawsze OSOBNYM poleceniem (rzadko), do tego samego folderu:
     python3 wyslij_firmware.py --przygotuj-serwer komin --pico-fw pico2w_flasher_meshtastic.ino.bin --token MojeHaslo
  (-f i --pico-fw razem sa odrzucane - wezel i Pico przygotowujesz i aktualizujesz oddzielnie)
  Potem przez LoRa:  POBIERZ_INTERNET:pelna:PIASEK (albo aktualizacja / pico), a po potwierdzeniu  AKTUALIZUJ_INTERNET
  PIASEK to 6-znakowy kod, ktory skrypt wypisuje przy przygotowaniu plikow (od 0.29) - zapisz go.

KOMENDA LoRa WERSJE (Pico 0.24+): wersja firmware odczytana z wezla, OTA i konfiguracja ostatnio wgrane przez Pico.

LOGI:
  python3 wyslij_firmware.py --logi                    (3 logi do nowego folderu logi_pico_RRRRMMDD_GGMM; log wezla: tylko nowe od ostatniego --logi)
  python3 wyslij_firmware.py --full-logi               (j.w., ale caly log wezla z flasha Pico)
  python3 wyslij_firmware.py --logi moje_logi --ip pico-flasher.local --token MojeHaslo
  python3 wyslij_firmware.py -f firmware-...bin --logi  (wgranie, a po nim logi; przy bledzie logi tez sie pobiora)

TYLKO OTA (adres partycji z pliku metadanych .mt.json, firmware nie jest wgrywane):
  python3 wyslij_firmware.py --tylko-ota -f firmware-heltec-v4-2.8.3.xxx.mt.json --ota mt-esp32s3-ota.bin

KONTROLA PLYTKI: firmware z pakietu (nazwa z pliku firmware-NAZWA-wersja, np. heltec-v4; skrypt sprawdza ja
  takze w samej binarce) musi byc tym, co zglasza wezel przez API (pio_env). Inaczej Pico odmawia. Swiadoma zmiana:
  python3 wyslij_firmware.py -f firmware-heltec-v4-2.8.3.abc.factory.bin --inna-plytka heltec-v4 --ip 192.168.1.26
  (jednorazowo, przez 1 h; to samo: LoRa INNA_PLYTKA:heltec-v4 albo przycisk na stronie).
  Na stale: --ustaw KONTROLA_PLYTKI=NIE (np. Pico przelozone do innego wezla; tam tez przycisk Zapomnij wezel).

LOGI MAILEM: --ustaw MAIL_SERWER=smtp.gmail.com --ustaw MAIL_LOGIN=pico@gmail.com --ustaw MAIL_HASLO=... --ustaw MAIL_DO=ja@x.pl
  Komplet logow (log wezla, zdarzenia Pico, starty wezla) idzie po kazdym restarcie wezla (najwyzej raz na godzine)
  i co tydzien (--ustaw MAIL_KOMPLET=1 codziennie, 0 tylko po restarcie); przed rotacja idzie sam log wezla.
  Na zadanie (tez przy MAIL_KOMPLET=-1, czyli bez wysylki automatycznej): przycisk na stronie, LoRa WYSLIJ_LOGI
  albo python3 wyslij_firmware.py --logi-mail --ip 192.168.1.26
  Alarm: bledne haslo albo dostep spoza listy IP -> mail z adresem IP (MAIL_ALARM=NIE wylacza).

TERMOSTAT GP15 (pin 20): --ustaw TERMOSTAT=1 TERM_ZALACZ=2 TERM_WYLACZ=5 (grzalka: zalacza ponizej 2 C, wylacza
  powyzej 5 C; wentylator np. TERM_ZALACZ=35 TERM_WYLACZ=30). Zrodlo 1 = temperatura Pico (+TERM_POPRAWKA),
  2 = czujnik wezla (telemetria srodowiskowa - odczyt tak czesto, jak wezel ja wysyla), 3 = odczyt Modbus nr TERM_MODBUS.
  Stan: LoRa TERMOSTAT.

MODBUS RTU (RS485: GP0 TX, GP1 RX, GP2 DE/RE): --ustaw MODBUS=TAK --ustaw MB_BAUD=9600 --ustaw MB_ODPYT=30 --ustaw MB_WYSYL=15
  --ustaw "MB1=Temp;1;3;1;s16;0.1;0;temperature;0" --ustaw "MB2=Wilg;1;3;0;u16;0.1;0;relative_humidity;0"
  (nazwa;adres;funkcja 3/4;rejestr od 0;typ u16/s16/u32/s32/f32, z "r" = odwrocone slowa;mnoznik;offset;pole Meshtastic;kanal;
   do_sieci 1/0 - 0 = tylko strona, LoRa MODBUS i termostat)
  Wartosci: strona, LoRa MODBUS; telemetria srodowiskowa na kanal co MB_WYSYL min.

USTAWIENIA PICO (od 0.26; wszystko oprocz tokenu - token zmieniasz tylko na stronie):
  python3 wyslij_firmware.py --pokaz-ustawienia --ip 192.168.1.26
  python3 wyslij_firmware.py --ustaw BRAK_ODPOWIEDZI=30 --ustaw RESET_CZAS=5 --ip 192.168.1.26
  python3 wyslij_firmware.py --test-zew-flash --ip 192.168.1.26   (zewnetrzny flash: test, przy bledzie formatowanie, OK = wlaczony)
  python3 wyslij_firmware.py --ustaw "ADRES_URL=https://serwer/komin/mtnod.txt" --ustaw FILTR_NODE=04a9d917,6ecc4f80
  Klucze: AP_SSID, AP_PWD, STA_SSID, STA_PWD, MODE_WIFI (AP/STA), KANAL (0-7), FILTR_NODE (min. 2 wezly albo *),
  ADRES_URL (pusty = brak), BRAK_ODPOWIEDZI (minuty, 0 = wylaczone), OCHRONA (WYLACZ / MIN / SREDNI / MAX), AUTO_LIMIT (RAZ / DOBA),
  RESET_STAN (WYSOKI/NISKI, pin resetu staly GP22), RESET_CZAS (1-60 s), POWMAN_TIME (0 / 12 / 6,18 / 30m, min. 5m), POWMAN_CZUWANIE (1-240),
  NAPIECIE_KOREKTA (V, np. 0.25), NAPIECIE_PROG (V, 0 = wylaczony, np. 4.60),
  IP_DOZWOLONE (np. 192.168.1.98,192.168.1.*; puste = wszystkie; tylko tryb STA),
  INTERNET_TEST (np. google.com; puste = wylaczone - sprawdzanie internetu po bledzie MQTT, maila, pobierania),
  SYSLOG (adres serwera syslog dla zdarzen Pico, np. 192.168.1.10 albo nas.lan:514; puste = wylaczony),
  SYSLOG_STARTY (TAK / NIE - pelne starty wezla na syslog),
  TRYB_SIECI (wifi / eth / oba / brak), MODUL_ETH (W5500 / W5100S / W5100S_AWARYJNY), HOP (0-7), STRONA (WL / WYL),
  DEBUG_LOG_AUTO (TAK / NIE), ZASOBY_LORA (TAK / NIE), LOGI_FLASH (TAK / NIE), ZEW_FLASH (AUTO / WYL), ZEW_FLASH_SPI (4 / 10 / 20 / 30 MHz), FILTR_LOGOW ("Packet RX:;Packet TX:", puste = pelne logi),
  MAIL_SERWER (np. smtp.gmail.com albo serwer:port, TLS; puste = bez maili), MAIL_LOGIN (adres nadawcy), MAIL_HASLO, MAIL_DO
  (odbiorca, kilka po przecinku), PORT_WEZLA (0 / 30m / 2h / 1d, max 7d - port TCP 4403 do wezla, tylko siec lokalna),
  IPW, IPE (staly adres Wi-Fi / Ethernet, jak w LoRa:
  ip/maska,brama[,dns] np. 192.168.1.40/24,192.168.1.1; - = DHCP), KOMENDA_WLACZ, KOMENDA_USPIJ, KOMENDA_AP_WLACZ,
  KOMENDA_AP_WYLACZ, KOMENDA_TEMP. Separator '=' albo ':' (pierwszy w tekscie, jak w komendach LoRa).
  Pico sprawdza wartosci tak samo jak w panelu. Od 0.27 restartuje sie tylko po zmianie Wi-Fi
  (AP_SSID, AP_PWD, STA_SSID, STA_PWD, MODE_WIFI); pozostale zmiany dzialaja od razu.
  Zmiana MODE_WIFI albo sieci zmienia adres Pico - kolejne polecenia z nowym --ip.

ZGODNOSC WERSJI: przed wysylaniem skrypt sprawdza wersje programu Pico. Inny numer niz skryptu = blad,
  nic nie jest wysylane. Dzialaja wtedy tylko --pico-fw (wyrownanie wersji) i --restart-pico.

Inne:
  python3 wyslij_firmware.py --restart-pico            (restart Pico)
  python3 wyslij_firmware.py --ip pico-flasher.local   (Pico w trybie STA)
"""
import argparse
import hashlib
import collections
import json
import re
import os
import struct
import sys
import time
import zlib

try:
    import requests
except ImportError:
    requests = None             # zostanie doinstalowane w srodowisku venv

# ---- Kolory w konsoli (od 1.01.g): Linux i Windows 10/11 (PowerShell, Windows Terminal, cmd); bez kolorow,
# gdy wynik idzie do pliku, przy zmiennej NO_COLOR albo z opcja --bez-kolorow
_KOLORY = False
_KOD = {"zi": "1;32", "zo": "1;33", "cz": "1;31", "sz": "90", "fi": "1;35", "ni": "36"}


def kolory_wlacz(wl=True):
    global _KOLORY
    if not wl or os.environ.get("NO_COLOR") or not sys.stdout.isatty():
        return
    if os.name == "nt":                                 # Windows: wlacz obsluge sekwencji ANSI w konsoli
        try:
            import ctypes
            k = ctypes.windll.kernel32
            h = k.GetStdHandle(-11)
            m = ctypes.c_uint32()
            if not k.GetConsoleMode(h, ctypes.byref(m)) or not k.SetConsoleMode(h, m.value | 4):
                return
        except Exception:
            return
    _KOLORY = True


def kol(t, k):
    return f"\033[{_KOD[k]}m{t}\033[0m" if _KOLORY else t


def _kprint(*a, **k):
    """print z kolorowaniem znacznikow [SUKCES]/[UWAGA]/[BLAD] (tylko gdy kolory wlaczone)."""
    if _KOLORY and a and isinstance(a[0], str) and "\033" not in a[0] and k.get("file") in (None, sys.stdout):
        t = a[0]
        if "[BLAD]" in t:
            t = kol(t, "cz")
        else:
            t = t.replace("[SUKCES]", kol("[SUKCES]", "zi")).replace("[UWAGA]", kol("[UWAGA]", "zo"))
            t = re.sub(r"^(\s*)UWAGA:", lambda m: m.group(1) + kol("UWAGA:", "zo"), t)
        a = (t,) + a[1:]
    _print_org(*a, **k)


import builtins as _bi
_print_org = _bi.print
print = _kprint


_STAN_POKAZANY = False
def pokaz_stan(tekst):
    """Od 1.01.d: przy pierwszym odczycie /status - jedna linia ze stanem Pico (kafelki tablicy stanu)."""
    global _STAN_POKAZANY
    if _STAN_POKAZANY:
        return
    re_ = __import__("re")
    kaf = [l.split("\t") for l in tekst.split("\n") if l.startswith("@T\t")]
    if not kaf:
        return                                          # starsze Pico bez tablicy stanu
    _STAN_POKAZANY = True
    nz = {"W": "Wezel", "S": "Siec", "P": "Pico", "M": "Pamiec", "O": "Ochrona", "Z": "Zagrozenia"}
    cz = []
    for k in kaf:
        if len(k) < 4:
            continue
        t = re_.sub(r"\x01[0-3][^\x03]*\x03([^\x02]*)\x02", r"\1", k[3]).replace(" | ", ", ")
        lv = int(k[2]) if k[2].isdigit() else 0
        cz.append(f"{nz.get(k[1], k[1])}: " + kol(t + {1: " [UWAGA]", 2: " [AWARIA]"}.get(lv, ""), ["zi", "zo", "cz", "sz"][min(lv, 3)]))
    print("Stan Pico: " + " | ".join(cz))


def _pico_zajete(fn, ponawiaj_brak):
    """Od 0.87: Pico w trakcie wysylki maila odpowiada 503 'Pico zajete ...' (naglowek Retry-After) - czekamy i ponawiamy,
    najwyzej ok. 2 min. GET ponawiany tez przy braku odpowiedzi (Pico moze akurat laczyc sie z serwerem poczty);
    POST przy braku odpowiedzi nie (zlecenie moglo dojsc)."""
    def w(*a, **k):
        koniec = time.time() + 120
        while True:
            try:
                r = fn(*a, **k)
            except (requests.exceptions.Timeout, requests.exceptions.ConnectionError) as e:
                if not ponawiaj_brak or time.time() > koniec:
                    raise
                print(f"  Pico nie odpowiada (moze wysyla maila) - ponawiam za 10 s ({type(e).__name__})")
                time.sleep(10)
                continue
            if r.status_code == 503 and ("przerwany odbior zostanie zwolniony" in r.text or "interrupted upload will be released" in r.text) and time.time() < koniec + 90:
                # od 0.97: Pico czeka jeszcze na kawalki przerwanego pakietu (np. po Ctrl+C) - zwalnia go po 3 min ciszy
                s = max(5, min(int(r.headers.get("Retry-After", "20") or 20), 30))
                print(f"  {r.text.strip()} - czekam {s} s")
                time.sleep(s)
                continue
            if r.status_code == 409 and r.text.startswith(("Bufor Pico zajety", "Pico buffer busy")) and time.time() < koniec:   # od 1.09.t: Pico PL albo EN
                # od 1.08.z: wspolny bufor Pico chwilowo zajety (np. kopia ustawien wezla co 10 min, kilka sekund) -
                # Pico odmawia, zanim cokolwiek ruszy (mail, logi), wiec ponowienie jest bezpieczne
                print(f"  {r.text.strip()} - czekam 10 s")
                time.sleep(10)
                continue
            if r.status_code == 503 and r.text.startswith(("Pico zajete", "Pico busy")) and time.time() < koniec:
                try:
                    s = int(r.headers.get("Retry-After", "10"))
                except ValueError:
                    s = 10
                s = max(3, min(s, 30))
                print(f"  {r.text.strip()} - czekam {s} s")
                time.sleep(s)
                continue
            try:
                if r.status_code == 200 and str(a[0] if a else k.get("url", "")).endswith("/status"):
                    pokaz_stan(r.text)                  # od 1.01.d: stan Pico od razu przy pierwszym kontakcie
            except Exception:
                pass
            return r
    return w

_get_bez_ponawiania = None      # od 1.00.i: zwykle requests.get - do czekania na restart Pico (wlasny limit czasu)
if requests is not None:
    _get_bez_ponawiania = requests.get
    requests.get = _pico_zajete(requests.get, True)
    requests.post = _pico_zajete(requests.post, False)

WERSJA = "1.10"
JEZYK = "pl"                                # od 1.09.t (runda 9): jezyk tej kopii skryptu (zrodlo: skrypt_zrodlo.py)
_SUMY_JEZYKOW = {"pl": "0b6caeee06b0b955", "en": "b240703260912437"}                                  # wpisuje zrob_zasoby: sumy obu wersji jezykowych (bez tej linii)
PAKIET_MIEJSCE = ""                                 # dokad Pico zapisuje pakiet (naglowek X-Miejsce)
DEFAULT_IP = "192.168.4.1"
DEFAULT_TOKEN = "MojeBezpieczneHaslo123"
# Wlasne srodowisko w podfolderze obok skryptu - niezalezne od starej wersji z pakietow Debiana
def sciezka_pokaz(p):
    """Od 0.95: sciezka do wypisania bez nazwy uzytkownika - katalog domowy jako %USERPROFILE% (Windows) albo ~."""
    a = os.path.normpath(os.path.abspath(str(p)))
    dom = os.path.normpath(os.path.expanduser("~"))
    if a.lower() == dom.lower() or a.lower().startswith(dom.lower() + os.sep):
        a = ("%USERPROFILE%" if os.name == "nt" else "~") + a[len(dom):]
    return a


DEFAULT_VENV = os.path.join(os.path.dirname(os.path.abspath(__file__)), ".pico_meshtastic_env")
ZNACZNIK_VENV = "WYSLIJ_FW_VENV_GOTOWE"
ZNACZNIK_WYMUS_AKT = "WYSLIJ_FW_WYMUS_AKTUALIZACJE"     # od 1.08.w: --aktualizuj (przekazywane do procesu w venv)
AKT_ZNACZNIK = ".ostatnia_aktualizacja"                  # od 1.08.w: plik w venv z czasem ostatniej udanej aktualizacji (najwyzej raz na dobe)
ZNACZNIK_BEZ_AKT = "WYSLIJ_FW_VENV_BEZ_AKTUALIZACJI"   # od 1.08.r: venv uruchomiony bez aktualizacji (np. przez brak requests)


if os.name == "nt":
    os.system("")                                           # Windows: wlacza kody ANSI (czyszczenie ekranu) w konsoli
    try:                                                    # od 1.08.p: QuickEdit wylaczony na czas skryptu - klikniecie w okno
        import ctypes, atexit                               # zaczyna zaznaczanie i Windows wstrzymuje skrypt (wyglada jak zawieszenie)
        _k32 = ctypes.windll.kernel32
        _hWe = _k32.GetStdHandle(-10)                       # STD_INPUT_HANDLE
        _trybWe = ctypes.c_uint32()
        if _k32.GetConsoleMode(_hWe, ctypes.byref(_trybWe)) and (_trybWe.value & 0x40):
            _k32.SetConsoleMode(_hWe, (_trybWe.value & ~0x40) | 0x80)   # bez ENABLE_QUICK_EDIT_MODE, z ENABLE_EXTENDED_FLAGS
            atexit.register(_k32.SetConsoleMode, _hWe, _trybWe.value)   # przy wyjsciu poprzednie ustawienie okna
    except Exception:
        pass
    try:
        sys.stdout.reconfigure(errors="replace")            # znaki spoza strony kodowej konsoli nie przerwa skryptu
    except Exception:
        pass


def jest_internet(host="pypi.org", port=443, czas=3):
    import socket
    try:
        socket.create_connection((host, port), timeout=czas).close()
        return True
    except OSError:
        return False


# ---- Logowanie skryptu (od 0.39): haslo podajesz raz, skrypt loguje sie do Pico i zapamietuje tylko SESJE
# (osobno dla kazdego adresu Pico). Sesja wygasa po 30 min bez uzycia - wtedy skrypt pyta o haslo ponownie.
# Haslo nie jest zapisywane na dysku. --token loguje bez pytania (np. w automatach).
PLIK_SESJI = os.path.join(DEFAULT_VENV, "pico_sesje.json")
STARY_PLIK_TOKENOW = os.path.join(DEFAULT_VENV, "pico_tokeny.json")   # do 0.38: zapisane hasla - usuwany


def _sesje():
    try:
        with open(PLIK_SESJI, "r", encoding="utf-8") as fh:
            return json.load(fh)
    except Exception:
        return {}


def sesja_dla(ip):
    """Zapamietana sesja (od 0.40 razem z kluczem do podpisow); bez klucza = brak sesji."""
    w = _sesje().get(ip)
    if not isinstance(w, dict) or not w.get("sid") or not w.get("k"):
        return None
    _POD["k"] = bytes.fromhex(w["k"])
    return w["sid"]


# ---- Podpis kazdego zadania (od 0.40): X-Licznik + X-Podpis = HMAC(K, metoda, sciezka, licznik, argumenty, naglowki)
_POD = {"k": None, "n": int(time.time() * 1000)}
PODP_NAGL = ("X-Offset", "X-Chunk-CRC", "X-Chunk-SHA", "X-Total-Size", "X-Total-CRC", "X-Target", "X-Time")


def podpisz(metoda, url, dane, naglowki):
    """Dopisuje do naglowkow licznik i podpis (gdy znany klucz sesji). dane: dict (formularz) albo bytes."""
    import hmac as _h
    from urllib.parse import urlsplit, parse_qsl
    if not _POD["k"]:
        return naglowki
    h = dict(naglowki)
    if isinstance(dane, (bytes, bytearray)) and "X-Chunk-SHA" not in h:
        h["X-Chunk-SHA"] = hashlib.sha256(dane).hexdigest()
    _POD["n"] += 1
    u = urlsplit(url)
    args = parse_qsl(u.query, keep_blank_values=True)
    if isinstance(dane, dict):
        args += [(str(k), str(v)) for k, v in dane.items()]
    m = f"{metoda.upper()}\n{u.path or '/'}\n{_POD['n']}\n" + "".join(f"{k}={v}\n" for k, v in sorted(args))
    m += "".join(f"{x}:{h[x]}\n" for x in PODP_NAGL if h.get(x))
    h["X-Licznik"] = str(_POD["n"])
    h["X-Podpis"] = _h.new(_POD["k"], m.encode("utf-8"), hashlib.sha256).hexdigest()
    return h


def wlacz_podpisy():
    """Kazde zadanie requests do Pico (z X-Auth-Token) dostaje podpis."""
    if requests is None or getattr(requests.Session.request, "_podpis", False):
        return
    oryg = requests.Session.request

    def zadanie(self, method, url, **kw):
        h = kw.get("headers") or {}
        if "X-Auth-Token" in h:
            kw["headers"] = podpisz(method, url, kw.get("data"), h)
        return oryg(self, method, url, **kw)
    zadanie._podpis = True
    requests.Session.request = zadanie


def _zapisz_sesje(d):
    os.makedirs(DEFAULT_VENV, exist_ok=True)
    with open(PLIK_SESJI, "w", encoding="utf-8") as fh:
        json.dump(d, fh)
    try:
        os.chmod(PLIK_SESJI, 0o600)
    except Exception:
        pass


def zapamietaj_sol(id_, sol, ip=None):
    """Sol zapisana pod identyfikatorem Pico (niezalezna od adresu IP / DHCP)."""
    d = _sesje()
    d.setdefault("_sol", {})[id_] = sol
    if ip:
        d.setdefault("_ip", {})[ip] = id_
    _zapisz_sesje(d)


def sol_pico(id_):
    return _sesje().get("_sol", {}).get(id_.lower())


def id_dla(ip):
    return _sesje().get("_ip", {}).get(ip)


def sol_dla(ip):
    d = _sesje()
    id_ = d.get("_ip", {}).get(ip)
    if id_ and d.get("_sol", {}).get(id_):
        return d["_sol"][id_]
    w = d.get(ip)
    return (w or {}).get("sol") if isinstance(w, dict) else None


def zapamietaj_sesje(ip, sid, sol=None, k=None):
    d = _sesje()
    stare = d.get(ip) if isinstance(d.get(ip), dict) else {}
    d[ip] = {"sid": sid, "sol": sol or stare.get("sol"), "k": k if k is not None else stare.get("k")}
    _zapisz_sesje(d)


_HASLO = None          # haslo podane w tym uruchomieniu - tylko w pamieci (np. ponowne logowanie po restarcie Pico)


def skrot_hasla(haslo, sol):
    """PBKDF2-HMAC-SHA256 (10000, sol z Pico) - tak samo liczy Pico i strona; hasla nie wysylamy."""
    return hashlib.pbkdf2_hmac("sha256", haslo.encode("utf-8"), bytes.fromhex(sol), 10000, 32)


_SOL_ZMIANA = {}       # ip -> id Pico, ktorego sol zmienila sie od ostatniego razu


def pin_bt(skrot):
    """PIN awaryjny BT - tak samo jak Pico (awPinLicz): HMAC-SHA256(skrot hasla, "BT-PIN"), 4 bajty -> 6 cyfr, bez oczywistych."""
    import hmac
    h = hmac.new(skrot, b"BT-PIN", hashlib.sha256).digest()
    for i in range(0, 32, 4):
        d = f"{int.from_bytes(h[i:i + 4], 'big') % 1000000:06d}"
        if len(set(d)) == 1 or all(ord(d[j]) == ord(d[j - 1]) + 1 for j in range(1, 6)) \
                or all(ord(d[j]) == ord(d[j - 1]) - 1 for j in range(1, 6)):
            continue
        return d
    return None


def pokaz_pin(a):
    """--pokaz-pin: sol z --sol / --pico-id / pamieci skryptu (albo z Pico, gdy podano --ip), haslo bez echa. Nic nie zapisuje."""
    import getpass
    if a.sol and not re.fullmatch(r"[0-9a-fA-F]{32}", a.sol):
        blad("--sol: oczekiwane 32 znaki hex (np. z komenda LoRa soli (nazwa z ustawien) albo ze strony Pico)")
    sol = a.sol.lower() if a.sol else (sol_pico(a.pico_id.lower()) if a.pico_id else None)
    if not sol and any(x == "--ip" or x.startswith("--ip=") for x in sys.argv):
        sol, _ = pobierz_sol(a.ip, False)
    sol = sol or sol_dla(a.ip)
    if not sol:
        blad("Brak soli hasla - podaj --sol XXXX albo --pico-id ID (sol: komenda LoRa soli (nazwa z ustawien) albo strona Pico u gory)")
    haslo = getpass.getpass("Haslo strony Pico (nie bedzie widoczne ani zapisane): ").strip()
    if not haslo:
        blad("Puste haslo")
    if haslo == DEFAULT_TOKEN:
        blad("Haslo domyslne - Pico z haslem domyslnym nie ustawia PIN-u (Bluetooth wezla zostaje fabryczny)")
    pin = pin_bt(skrot_hasla(haslo, sol))
    haslo = None
    print(f"PIN awaryjny Bluetooth wezla: {pin}" if pin else "Nie udalo sie wyliczyc PIN-u")
    print("(dziala tylko, gdy w czasie trybu awaryjnego Pico mialo to samo haslo strony; po zmianie hasla - stare haslo)")


def pobierz_sol(ip, wymagane=True):
    """Sol hasla z Pico (GET /hello); None = Pico sprzed 0.40 (albo, gdy wymagane=False, Pico nieosiagalne)."""
    try:
        r = requests.get(f"http://{ip}/hello", headers={"Connection": "close"}, timeout=10)
    except requests.exceptions.RequestException as e:      # od 1.09.p: wprost "nie odpowiada" zamiast mylacego "starszy program"
        if not wymagane:
            return None, None
        blad(f"Pico {ip} nie odpowiada ({type(e).__name__}) - sprawdz adres IP i polaczenie z siecia Pico")
    if r.status_code == 404:
        return None, None
    if r.status_code in (403, 429):
        blad(f"Pico odmowilo dostepu: {r.text.strip()}")
    if "sol=" not in r.text:                              # kazde Pico od 0.40 podaje sol= (starsze: 404 wyzej)
        if not wymagane:
            return None, None
        blad(f"Pod adresem {ip} odpowiada urzadzenie, ktore nie jest Pico (HTTP {r.status_code}: "
             f"{' '.join(r.text.split())[:60]!r}) - sprawdz adres IP")
    sol = re.search(r"sol=([0-9a-f]{32})", r.text)
    np_ = re.search(r"np=([0-9a-f]{32})", r.text)
    id_ = re.search(r"id=([0-9a-f]{12})", r.text)
    if sol and id_:
        stara = sol_pico(id_.group(1))
        if stara and stara != sol.group(1):
            _SOL_ZMIANA[ip] = id_.group(1)
        zapamietaj_sol(id_.group(1), sol.group(1), ip)
    return (sol.group(1) if sol else None), (np_.group(1) if np_ else None)


def zaloguj(ip, haslo):
    """Logowanie bez wysylania hasla (od 0.40): zwraca identyfikator sesji albo None przy zlym hasle."""
    import hmac as _h
    sol, np_ = pobierz_sol(ip)
    if not sol:                                          # Pico sprzed 0.40: stare logowanie haslem
        return zaloguj_stare(ip, haslo)
    if ip in _SOL_ZMIANA:                                # ochrona przed podstawionym urzadzeniem (zgadywanie hasla offline)
        print(f"\n[UWAGA] Pico {_SOL_ZMIANA[ip]} pod {ip} ma INNA sol hasla niz ostatnio.")
        print("  Normalne po zmianie hasla strony. Jesli hasla nie zmieniales - to moze byc podstawione urzadzenie.")
        if not sys.stdin.isatty() or input("  Logowac dalej? [t/N]: ").strip().lower() not in ("t", "tak", "y"):
            blad("Przerwano logowanie")
        del _SOL_ZMIANA[ip]
    nc = os.urandom(16).hex()
    K = _h.new(skrot_hasla(haslo, sol), f"K:{np_}:{nc}".encode(), hashlib.sha256).digest()
    p = _h.new(K, b"login", hashlib.sha256).hexdigest()
    try:
        r = requests.post(f"http://{ip}/auth2", data={"nc": nc, "p": p, "k": "skrypt"},
                          headers={"X-Klient": "skrypt", "Connection": "close"}, timeout=10)
    except Exception as e:
        blad(f"Pico {ip} nie odpowiada ({e})")
    if r.status_code == 401:
        return None
    if r.status_code in (403, 429):
        blad(f"Pico odmowilo dostepu: {r.text.strip()}")
    sid = re.search(r"sid=([0-9a-f]{32})", r.text)
    pico = re.search(r"pico=([0-9a-f]{64})", r.text)
    if not sid or not pico or not _h.compare_digest(pico.group(1), _h.new(K, b"pico", hashlib.sha256).hexdigest()):
        blad("Odpowiedz nie pochodzi od tego Pico (zly dowod) - przerywam")
    _POD["k"] = K
    zapamietaj_sesje(ip, sid.group(1), sol, K.hex())
    return sid.group(1)


def zaloguj_stare(ip, haslo):
    """Pico sprzed 0.40: haslo w naglowku (tylko do aktualizacji Pico)."""
    try:
        r = requests.post(f"http://{ip}/auth", headers={"X-Auth-Token": haslo, "X-Klient": "skrypt", "Connection": "close"}, timeout=10)
    except Exception as e:
        blad(f"Pico {ip} nie odpowiada ({e})")
    if r.status_code == 401:
        return None
    if r.status_code in (403, 429):
        blad(f"Pico odmowilo dostepu: {r.text.strip()}")
    if r.status_code not in (200, 410):                  # od 1.09.p: 404/inne = pod tym adresem nie ma Pico
        blad(f"Pod adresem {ip} odpowiada urzadzenie, ktore nie jest Pico (HTTP {r.status_code} na /hello i /auth) - sprawdz adres IP")
    sid = r.cookies.get("sid") or ""
    if re.fullmatch(r"[0-9a-f]{32}", sid):
        try:                                             # Pico 0.39 przyjmuje sesje w naglowku
            if requests.get(f"http://{ip}/status", headers={"X-Auth-Token": sid}, timeout=10).status_code != 401:
                zapamietaj_sesje(ip, sid)
                return sid
        except requests.exceptions.RequestException:
            pass
    print("Pico ma starszy program - w tym uruchomieniu uzywam hasla; po aktualizacji Pico juz bez hasla w sieci")
    return haslo


def zapytaj_token(ip, powod=""):
    import getpass
    if not sys.stdin.isatty():
        blad(f"Brak waznej sesji dla Pico {ip} - podaj --token")
    if powod:
        print(powod)
    for _ in range(3):
        t = getpass.getpass(f"Haslo strony Pico {ip} (nie bedzie widoczne ani zapisane): ").strip()
        if not t:
            blad("Nie podano hasla.")
        sid = zaloguj(ip, t)
        if sid:
            globals()["_HASLO"] = t
            print("Zalogowano - sesja wazna 30 min od ostatniego uzycia (haslo nie jest zapisywane)")
            return sid
        print("Zle haslo.")
    blad("Trzy bledne hasla - przerywam.")


def zaloguj_ponownie(a, powod):
    """Sesja przepadla (np. restart Pico): haslo z tego uruchomienia albo pytanie."""
    sid = zaloguj(a.ip, _HASLO) if _HASLO else None
    a.token = sid or zapytaj_token(a.ip, powod)
    return a.token


def haslo_lokalne(a):
    """Haslo do podpisu mtnod.txt (--przygotuj-serwer): bez laczenia z Pico, dwa razy dla pewnosci."""
    zapewnij_requests(a)            # ewentualne przejscie do venv PRZED pytaniem (inaczej haslo podawane dwa razy)
    if a.token:
        return a.token
    import getpass
    if not sys.stdin.isatty():
        blad("Podaj haslo strony Pico w --token (potrzebne do podpisu mtnod.txt)")
    h1 = getpass.getpass("Haslo strony Pico (do podpisu mtnod.txt, nie bedzie zapisane): ").strip()
    h2 = getpass.getpass("Powtorz haslo: ").strip()
    if not h1 or h1 != h2:
        blad("Hasla sa rozne albo puste.")
    return h1


def ustal_token(a):
    zapewnij_requests(a)                                # logowanie wymaga requests (inaczej start w venv)
    wlacz_podpisy()
    if os.path.exists(STARY_PLIK_TOKENOW):              # stare wersje zapisywaly hasla - usuwamy
        try:
            os.remove(STARY_PLIK_TOKENOW)
            print(f"Usunieto stary plik z zapisanymi haslami: {STARY_PLIK_TOKENOW}")
        except Exception:
            pass
    if a.token:
        globals()["_HASLO"] = a.token
        a.token = zaloguj(a.ip, a.token) or blad("Pico odrzucilo haslo podane w --token")
    else:
        a.token = sesja_dla(a.ip) or zapytaj_token(a.ip)


def aktualizuj_skrypt(ip, token, wersja_pico, uruchom=True, zmieniony=False, poprawka=""):
    """Skrypt w innej wersji niz Pico: pobiera z Pico skrypt w jego wersji (w gore lub w dol),
    zapisuje kopie obecnego jako wyslij_firmware_<wersja>.py.bak, podmienia plik i uruchamia sie ponownie
    z tymi samymi parametrami. Przy bledzie nic nie zmienia i wraca."""
    import re, subprocess
    cel = f"{wersja_pico} popr. {poprawka}" if poprawka else wersja_pico
    if os.environ.get("WF_PO_AKTUALIZACJI"):            # od 1.02.x: tuz po podmianie - druga podmiana = petla, nie robie jej
        print("[UWAGA] Skrypt dopiero co pobrany z Pico, a dalej sie rozni - nie pobieram ponownie (zapobiega petli).")
        return
    if zmieniony and poprawka:                          # od 1.00.i: ta sama wersja, inna litera poprawki - zwykla wymiana
        print(f"Pico {wersja_pico} popr. {poprawka} ma inny skrypt niz ten (inna poprawka tej samej wersji) - pobieram skrypt z Pico...")
        zmieniony = False
    elif zmieniony:
        print(f"Ten skrypt {WERSJA} rozni sie od skryptu wbudowanego w Pico {wersja_pico} (zmieniony albo uszkodzony) - pobieram oryginal z Pico...")
    else:
        print(f"Pico ma wersje {wersja_pico}, skrypt {WERSJA} - pobieram z Pico skrypt {wersja_pico}...")
    try:
        r = requests.get(f"http://{ip}/download_script", headers={"X-Auth-Token": token}, timeout=30)
        if r.status_code != 200:
            print(f"[UWAGA] Pico nie oddalo skryptu (HTTP {r.status_code})"); return
        nowy = r.content
        mw = re.search(rb'^WERSJA = ["\']([^"\']+)["\']', nowy, re.M)
        if not mw or mw.group(1).decode() != wersja_pico:
            print("[UWAGA] Pobrany skrypt ma inna wersje niz Pico - nie podmieniam"); return
        compile(nowy, "wyslij_firmware.py", "exec")      # czy to poprawny Python (nie urwany)
        sciezka = os.path.abspath(__file__)
        kopia = os.path.join(os.path.dirname(sciezka), f"wyslij_firmware_{WERSJA}{'_zmieniony' if zmieniony else ''}.py.bak")
        with open(sciezka, "rb") as f: stary = f.read()
        with open(kopia, "wb") as f: f.write(stary)
        tmp = sciezka + ".nowy"
        with open(tmp, "wb") as f: f.write(nowy)
        os.replace(tmp, sciezka)
    except Exception as e:
        print(f"[UWAGA] Automatyczna aktualizacja skryptu nie wyszla ({e})"); return
    if not uruchom:
        print(f"Skrypt zaktualizowany {WERSJA} -> {cel} (poprzedni zapisany jako {os.path.basename(kopia)}).")
        return
    print(f"Skrypt zaktualizowany {WERSJA} -> {cel} (poprzedni zapisany jako {os.path.basename(kopia)}). Uruchamiam ponownie...\n")
    sys.stdout.flush()
    sys.exit(subprocess.call([sys.executable, sciezka] + sys.argv[1:], env=dict(os.environ, WF_PO_AKTUALIZACJI="1")))

def _moja_suma():
    """Poczatek SHA-256 tego skryptu do porownania z Pico. Od 1.02.v Pico oddaje skrypt bez komentarzy, z dopisana
    suma zrodla (_ZRODLO_SHA256) - pelna wersja z narzedzia\\ i okrojona z Pico maja wtedy te sama sume."""
    with open(os.path.abspath(__file__), "rb") as f:
        tresc = f.read().replace(b"\r\n", b"\n")
    m = re.search(rb'^_ZRODLO_SHA256 = ["\']([0-9a-f]{64})["\']', tresc, re.M)   # od 1.02.x: z tresci pliku (dziala niezaleznie od miejsca linii)
    if m:
        return m.group(1).decode()[:16]
    tresc = re.sub(rb"^_SUMY_JEZYKOW = .*\n", b"", tresc, flags=re.M)   # od 1.09.t: suma bez linii sum obu jezykow
    return hashlib.sha256(tresc).hexdigest()[:16]


def _ten_sam_w_innym_jezyku(suma_pico):
    """Od 1.09.t: Pico ma ten sam skrypt, tylko w drugim jezyku (PL/EN z jednego zrodla) - nie podmieniam."""
    return (_SUMY_JEZYKOW.get(JEZYK, "")[:16] == _moja_suma() and
            any(v[:16] == suma_pico for k, v in _SUMY_JEZYKOW.items() if k != JEZYK))


def sprawdz_wersje_pico(ip, token, _proba=0):
    """Skrypt i program Pico musza miec ten sam numer wersji - inaczej skrypt konczy sie bledem
    (format pakietu lub polecen mogl sie zmienic). Wyjatek: --pico-fw (tym sie wersje wyrownuje)."""
    try:
        r = requests.get(f"http://{ip}/status", headers={"X-Auth-Token": token}, timeout=10)
    except Exception as e:
        blad(f"Nie mozna odczytac wersji Pico ({e}) - nic nie wysylam.")
    if r.status_code == 401:
        if _proba:
            blad("Pico nie przyjmuje sesji skryptu - zaktualizuj Pico do wersji zgodnej ze skryptem")
        token = zapytaj_token(ip, "Sesja wygasla albo haslo sie zmienilo - zaloguj sie ponownie:")
        return sprawdz_wersje_pico(ip, token, 1)
    if r.status_code in (403, 429):
        blad(f"Pico odmowilo dostepu: {r.text.strip()}")
    if r.status_code == 503 and r.text.startswith(("Trwa odbior", "Upload in progress")):
        blad("Pico przyjmuje jeszcze pakiet (" + r.text.strip() + ").\n"
             "        Jesli wysylanie przerwano (Ctrl+C), Pico zwolni sie najpozniej 3 min po ostatnim kawalku - wtedy uruchom ponownie.")
    import re
    m = re.search(r"wersja Pico ([^\s|]+)", r.text)
    if not m:
        blad(f"Nie mozna ustalic wersji programu Pico (HTTP {r.status_code}: {' '.join(r.text.split())[:60]!r}) - nic nie wysylam.\n"
             "        Sprawdz adres IP; jesli to na pewno Pico ze starszym programem:\n"
             "        Zaktualizuj Pico:  --pico-fw pico2w_flasher_meshtastic.ino.bin")
    if m.group(1) != WERSJA:
        aktualizuj_skrypt(ip, token, m.group(1))         # wraca tylko, gdy sie nie udalo
        blad(f"Wersja programu Pico {m.group(1)} rozni sie od wersji skryptu {WERSJA} - nic nie wysylam.\n"
             f"        Skrypt i Pico musza miec ten sam numer. Uzyj skryptu {m.group(1)} albo zaktualizuj Pico:\n"
             f"        --pico-fw pico2w_flasher_meshtastic.ino.bin  (program Pico w wersji {WERSJA})")
    ms = re.search(r"\| skrypt ([0-9a-f]{16})", r.text)      # od 0.89: suma wbudowanego skryptu
    if ms:
        moja = _moja_suma()
        if moja != ms.group(1) and not _ten_sam_w_innym_jezyku(ms.group(1)):
            mp = re.search(r"wersja Pico [^\s|]+ popr\. (\w+)", r.text)   # od 1.00.i: litera poprawki Pico
            aktualizuj_skrypt(ip, token, m.group(1), zmieniony=True, poprawka=mp.group(1) if mp else "")   # wraca tylko, gdy sie nie udalo
            print(f"[UWAGA] Skrypt rozni sie od wbudowanego w Pico (suma {moja}, w Pico {ms.group(1)}) - kontynuuje, ale\n"
                  f"        lepiej pobrac oryginal ze strony Pico (Pobierz skrypt).")
    print(f"Pico wersja {m.group(1)} - zgodna ze skryptem.")
    globals()["_TOKEN_OK"] = token
    if "DOMYSLNE LUB ZA KROTKIE HASLA" in r.text:
        blad("Pico ma domyslne lub za krotkie haslo strony (token) albo haslo AP - zmien oba na stronie Pico\n"
             "        (Ustawienia, min. 12 znakow, inne niz domyslne). Do tego czasu wysylanie jest zablokowane.")


def czekaj_na_pico(ip):
    """Sprawdza, czy Pico odpowiada; jesli nie - prosi o polaczenie z jego Wi-Fi."""
    import socket
    def jest():
        try:
            host, _, port = ip.partition(":")
            socket.create_connection((host, int(port or 80)), timeout=3).close()
            return True
        except OSError:
            return False
    if jest():
        return
    if not sys.stdin.isatty():
        blad(f"Pico ({ip}) nie odpowiada")
    print(f"\nPakiet gotowy. Pico ({ip}) nie odpowiada.")
    while not jest():
        if input("Polacz komputer z Wi-Fi Pico i nacisnij Enter (q = koniec): ").strip().lower() == "q":
            sys.exit(1)
    print("Pico odpowiada.")


def zapewnij_requests(a):
    """Brak 'requests' w biezacym Pythonie (np. swiezy Python na Windows): uruchom skrypt w jego venv
    (.pico_meshtastic_env) - tworzac go, jesli trzeba (wtedy potrzebny internet)."""
    if requests is not None:
        return
    py = os.path.join(a.venv, "Scripts", "python.exe") if os.name == "nt" else os.path.join(a.venv, "bin", "python3")
    print("Brak biblioteki 'requests' w tym Pythonie - uzywam srodowiska " + sciezka_pokaz(a.venv))
    przygotuj_venv(a.venv, aktualizuj=not os.path.isfile(py), pre=a.pre)
    blad("Brak biblioteki requests (instalacja: py -m pip install requests)")


PY_MIN, PY_MAX = (3, 9), (3, 14)      # wersje Pythona, dla ktorych meshtastic i pyyaml maja gotowe pakiety


def python_dla_venv():
    """Python do zbudowania venv: biezacy, jesli wersja jest wspierana; inaczej szuka 3.13 (potem 3.12, 3.14, 3.11)
    - na Windows przez 'py -3.13', na Linuksie 'python3.13'. Brak = komunikat, co zainstalowac."""
    import subprocess
    if PY_MIN <= sys.version_info[:2] <= PY_MAX:
        return [sys.executable]
    for w in ("3.13", "3.12", "3.14", "3.11"):
        kand = ["py", "-" + w] if os.name == "nt" else ["python" + w]
        try:
            if subprocess.run(kand + ["-c", "import venv"], capture_output=True, timeout=20).returncode == 0:
                print(f"Python {sys.version_info[0]}.{sys.version_info[1]} jest za "
                      f"{'nowy' if sys.version_info[:2] > PY_MAX else 'stary'} dla biblioteki meshtastic"
                      f" - srodowisko buduje Pythonem {w}.")
                return kand
        except Exception:
            pass
    blad(f"Python {sys.version_info[0]}.{sys.version_info[1]} nie jest jeszcze wspierany przez biblioteki meshtastic/pyyaml.\n"
         "        Zainstaluj Python 3.13 z python.org (moze byc obok obecnego) i uruchom skrypt ponownie -\n"
         "        skrypt sam go znajdzie.")


def akt_dzis(katalog):
    """od 1.08.w: czas ostatniej udanej aktualizacji, jesli byla w ciagu doby (inaczej None)."""
    try:
        with open(os.path.join(katalog, AKT_ZNACZNIK), encoding="ascii") as f:
            t = float(f.read().strip() or 0)
        return t if 0 <= time.time() - t < 86400 else None
    except Exception:
        return None


def akt_zapisz(katalog):
    try:
        with open(os.path.join(katalog, AKT_ZNACZNIK), "w", encoding="ascii") as f:
            f.write(str(int(time.time())))
    except Exception:
        pass


def akt_pomin(katalog, pre):
    """od 1.08.w: True = aktualizacja byla dzis - pomijamy (wymuszenie: --aktualizuj; --pre zawsze aktualizuje)."""
    if pre or os.environ.get(ZNACZNIK_WYMUS_AKT) == "1":
        return False
    t = akt_dzis(katalog)
    if t is None:
        return False
    print(f"Biblioteka meshtastic aktualizowana {time.strftime('%Y-%m-%d %H:%M', time.localtime(t))} - "
          f"nastepna aktualizacja po 24 h (wymuszenie: --aktualizuj).")
    return True


def przygotuj_venv(katalog, aktualizuj=True, pre=False):
    """Tworzy venv (jesli go nie ma), instaluje/aktualizuje NAJNOWSZE meshtastic i uruchamia
    skrypt ponownie w tym srodowisku - protobufy zawsze zgodne z aktualnym firmware.
    Bez internetu: uzywa tego, co jest w venv, albo biezacego Pythona, jesli ma meshtastic."""
    import subprocess
    if os.environ.get(ZNACZNIK_VENV) == "1":                # juz dzialamy w przygotowanym venv
        if not (aktualizuj and os.environ.get(ZNACZNIK_BEZ_AKT) == "1"):
            return
        # od 1.08.r: venv uruchomiony wczesniej bez aktualizacji (brak requests) - teraz potrzebny meshtastic: aktualizacja tutaj
        os.environ.pop(ZNACZNIK_BEZ_AKT, None)
        if akt_pomin(katalog, pre):
            return
        if not jest_internet():
            print("[UWAGA] Brak internetu - biblioteka meshtastic bez aktualizacji.")
            return
        print("Aktualizacja: pip, meshtastic[cli], pytap2, requests, pyyaml (najnowsze wersje"
              + (", z testowymi --pre" if pre else "") + ")...")
        pip = [sys.executable, "-m", "pip", "install", "--upgrade", "--quiet", "--disable-pip-version-check",
               "--retries", "1", "--timeout", "15"]
        if subprocess.call(pip + ["pip"]) != 0 or \
           subprocess.call(pip + (["--pre"] if pre else []) + ["pytap2", "meshtastic[cli]", "requests", "pyyaml"]) != 0:
            print("[UWAGA] Aktualizacja nie powiodla sie - uzywam wersji juz zainstalowanej.")
        else:
            akt_zapisz(katalog)
        return
    py = os.path.join(katalog, "Scripts", "python.exe") if os.name == "nt" else os.path.join(katalog, "bin", "python3")

    def wersja_w(python):
        if not os.path.isfile(python):
            return ""
        return subprocess.run([python, "-c", "import importlib.metadata as m; import meshtastic.protobuf;"
                               "print(m.version('meshtastic'))"], capture_output=True, text=True).stdout.strip()

    if aktualizuj and os.path.isfile(py) and akt_pomin(katalog, pre):   # od 1.08.w: najwyzej raz na dobe
        aktualizuj = False
        env_pomin = True
    else:
        env_pomin = False
    if aktualizuj and not jest_internet() and sys.stdin.isatty():
        print("[UWAGA] Brak internetu - potrzebny do pobrania najnowszej biblioteki meshtastic.")
        while not jest_internet():
            odp = input("        Podlacz internet i nacisnij Enter (p = pomin aktualizacje, q = koniec): ").strip().lower()
            if odp == "q":
                sys.exit(1)
            if odp == "p":
                break
    if aktualizuj and not jest_internet():
        print("[UWAGA] Bez aktualizacji biblioteki meshtastic.")
        aktualizuj = False
        if not wersja_w(py):
            try:
                import importlib.metadata as md
                import meshtastic.protobuf  # noqa: F401
                print(f"        Uzywam meshtastic {md.version('meshtastic')} z biezacego Pythona ({sys.prefix}).\n")
                return
            except Exception:
                blad("Brak internetu i brak biblioteki meshtastic.\n"
                     "        Podlacz komputer do sieci z internetem (nie do Wi-Fi Pico) i uruchom skrypt ponownie.\n"
                     "        Mozna tez zbudowac pakiet z internetem:  --zapisz pakiet.bin\n"
                     "        a potem, polaczonym z Pico, wyslac go:    --wyslij-pakiet pakiet.bin")

    if os.path.isfile(py):                                  # venv zbudowany nieobslugiwanym Pythonem (np. 3.15) - od nowa
        w = subprocess.run([py, "-c", "import sys; print(sys.version_info[0], sys.version_info[1])"],
                           capture_output=True, text=True).stdout.split()
        if len(w) == 2 and not (PY_MIN <= (int(w[0]), int(w[1])) <= PY_MAX):
            import shutil
            print(f"Srodowisko {sciezka_pokaz(katalog)} ma Pythona {w[0]}.{w[1]} (nieobslugiwany) - tworze je od nowa.")
            shutil.rmtree(katalog, ignore_errors=True)
    if not os.path.isfile(py):
        print(f"Tworze srodowisko Pythona: {sciezka_pokaz(katalog)}")
        if subprocess.call(python_dla_venv() + ["-m", "venv", katalog]) != 0:
            blad("Nie udalo sie utworzyc venv. Na Debianie: sudo apt install python3-venv")
        aktualizuj = True
    if aktualizuj:
        print("Aktualizacja: pip, meshtastic[cli], pytap2, requests, pyyaml (najnowsze wersje"
              + (", z testowymi --pre" if pre else "") + ")...")
        pip = [py, "-m", "pip", "install", "--upgrade", "--quiet", "--disable-pip-version-check",
               "--retries", "1", "--timeout", "15"]
        if subprocess.call(pip + ["pip"]) != 0 or \
           subprocess.call(pip + (["--pre"] if pre else []) + ["pytap2", "meshtastic[cli]", "requests", "pyyaml"]) != 0:
            if not wersja_w(py):
                blad("Instalacja bibliotek nie powiodla sie. Podlacz internet i uruchom ponownie.")
            print("[UWAGA] Aktualizacja nie powiodla sie - uzywam wersji juz zainstalowanej.")
        else:
            akt_zapisz(katalog)
    wersja = wersja_w(py)
    if not wersja:
        blad(f"W {katalog} nie ma biblioteki meshtastic. Podlacz internet i uruchom ponownie.")
    print(f"meshtastic {wersja} w {sciezka_pokaz(katalog)}{'' if aktualizuj else (' (aktualna - z dzisiejszej aktualizacji)' if env_pomin else ' (bez aktualizacji)')}\n")
    sys.stdout.flush()
    env = dict(os.environ, **{ZNACZNIK_VENV: "1", "PYTHONNOUSERSITE": "1"})
    if aktualizuj or env_pomin:
        env.pop(ZNACZNIK_BEZ_AKT, None)
    else:
        env[ZNACZNIK_BEZ_AKT] = "1"                         # pozniejsze przygotuj_venv(aktualizuj=True) zaktualizuje w venv
    env.pop("PYTHONPATH", None)                             # zadnych bibliotek spoza venv
    if os.name == "nt":                                     # Windows: execve nie zastepuje procesu (konsola by sie rozjechala)
        try:
            sys.exit(subprocess.call([py, os.path.abspath(__file__)] + sys.argv[1:], env=env))
        except KeyboardInterrupt:
            sys.exit(130)
    os.execve(py, [py, os.path.abspath(__file__)] + sys.argv[1:], env)


def blad(msg):
    print(f"[BLAD] {msg}")
    sys.exit(1)


KAWALEK = 65536          # najwiekszy kawalek = bufor Pico (64 KB)
KAWALEK_MAX_S = 60       # od 1.08: twardy limit czasu na caly kawalek (dane "kapiace" przez LTE nie wywoluja timeoutu requests)
KAWALEK_MIN = 4096       # od 1.08: na slabym laczu (LTE) kawalek maleje do 4 KB - ponowienie traci mniej, Pico nie stoi dlugo na jednym zapytaniu
PROBY = 10               # ile razy ponawiac jeden kawalek


def pasek(wyslano, razem, t0):
    proc = int(wyslano * 100 / razem) if razem else 100
    kbs = wyslano / 1024 / max(time.time() - t0, 0.001)
    p = "#" * (proc // 4) + "." * (25 - proc // 4)
    print(f"\r      [{p}] {proc:3d}%  {wyslano // 1024}/{razem // 1024} KB  {kbs:.0f} KB/s ", end="", flush=True)


class _KawalekZaDlugo(Exception):
    pass


def _post_z_limitem(url, limit_s, **kw):
    """Od 1.08: POST z limitem na CALOSC (wysylka + odpowiedz). requests liczy timeout na pojedyncza operacje gniazda,
    wiec przy laczu, ktore przepuszcza po kilka bajtow, czekalby bez konca. Po limicie zamyka polaczenie (sesja) i zglasza wyjatek."""
    import threading
    ses = requests.Session()
    wyn = {}

    def _rob():
        try:
            wyn["r"] = ses.post(url, **kw)
        except Exception as e:                       # po zamknieciu sesji tez tu trafia - ignorowane, gdy minal limit
            wyn["e"] = e
    w = threading.Thread(target=_rob, daemon=True)
    w.start()
    w.join(limit_s)
    if w.is_alive():
        ses.close()
        raise _KawalekZaDlugo(f"kawalek dluzej niz {limit_s} s")
    ses.close()
    if "e" in wyn:
        raise wyn["e"]
    return wyn["r"]


def wyslij_kawalkami(baza, token, pakiet, crc, segmenty, cel=None, plytka=None, _od_nowa=0):
    """Wysyla pakiet kawalkami po 32 KB; kazdy z wlasnym CRC, zly kawalek jest ponawiany."""
    naglowki = {"X-Auth-Token": token, "Connection": "close"}
    print("      (na czas wysylania wylacz podglad logow na stronie Pico albo zamknij strone)")
    print("      Pico przygotowuje miejsce na pakiet (przy pelnej pamieci usuwa najstarsze logi wezla, bez zewnetrznego flasha najpierw wysyla je mailem - moze potrwac do 2-3 min)...", flush=True)
    try:
        r = requests.post(f"{baza}/fw_begin", timeout=(10, 240),
                          headers={**naglowki, "X-Total-Size": str(len(pakiet)), "X-Total-CRC": f"{crc:08X}",
                                   **({"X-Target": cel} if cel else {}),
                                   **({"X-Tresc": TRESC} if TRESC else {}),
                                   **({"X-Plytka": plytka[0]} if plytka and plytka[0] else {}),
                                   **({"X-Plytka-Hw": str(plytka[1])} if plytka and plytka[1] else {})})
    except requests.exceptions.ConnectionError as e:
        if not any(x in str(e) for x in ("aborted", "RemoteDisconnected", "reset", "10054")):
            blad(f"Brak polaczenia z Pico: {e}\nSprawdz, czy komputer jest w sieci Pico.")
        # od 0.97.s: polaczenie zerwane w trakcie przygotowania (np. 10054 / RemoteDisconnected). Pico moglo przygotowanie
        # dokonczyc (mail, usuwanie logow) - to nic nie psuje, wystarczy wyslac jeszcze raz.
        blad("Polaczenie z Pico zerwane w trakcie przygotowania miejsca na pakiet "
             f"({type(e).__name__}).\n"
             "Wezel nie zostal ruszony. Najczesciej: VPN albo zapora zrywa dlugo czekajace polaczenie (Pico wysyla "
             "wtedy logi mailem), albo Pico stracilo siec.\n"
             "Co zrobic: odczekaj 1-2 min, sprawdz strone Pico (zdarzenia), wyslij ponownie. Przed duza wysylka mozna "
             "nacisnac na stronie \"Wyslij logi\" - przygotowanie bedzie wtedy krotkie.")
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}\nSprawdz, czy komputer jest w sieci Pico.")
    if r.status_code != 200:
        blad(f"Pico odmowilo przyjecia pakietu ({r.status_code}): {r.text}")
    global PAKIET_MIEJSCE
    PAKIET_MIEJSCE = r.headers.get("X-Miejsce", "")
    # od 1.08.h: Pico przyjmuje kawalki szybciej na osobnym porcie (tresc czytana blokami, nie po bajcie jak WebServer).
    # Brak naglowka (starsze Pico) albo port niedostepny (np. zapora VPN) - dotychczasowy /fw_chunk na porcie 80.
    from urllib.parse import urlsplit as _us
    _pd = r.headers.get("X-Port-Danych", "")
    url_kaw = f"http://{_us(baza).hostname}:{_pd}/fw_chunk" if _pd.isdigit() else ""
    if PAKIET_MIEJSCE:
        print(f"      Zapis na: {PAKIET_MIEJSCE}", flush=True)

    poz, t0, ponowien = 0, time.time(), 0
    kaw_rozm, szybkie = KAWALEK, 0                  # od 1.08: rozmiar kawalka dopasowany do lacza (Pico przyjmuje dowolny <= 64 KB)
    biezacy = -1                                    # indeks aktualnie wysylanego obrazu
    linia = {"pre": "", "h": 0}                     # biezacy wiersz: opis + liczba '#'

    def rysuj(koniec=False):                        # procent biezacego obrazu (nie calego pakietu)
        _, a_, b_ = segmenty[biezacy]
        proc = 100 if koniec else max(0, min(100, (poz - a_) * 100 // max(1, b_ - a_)))
        print(f"\r{linia['pre']}{'#' * linia['h']}  {proc:3d}% ", end="", flush=True)

    def nowa_sekcja(idx, hashe=0):
        opis, a_, b_ = segmenty[idx]
        gdzie = " -> zew. flash" if "zewn" in PAKIET_MIEJSCE else (" -> flash Pico" if PAKIET_MIEJSCE else "")
        linia["pre"] = f"      Wysylam {opis}{gdzie} ({max(1, (b_ - a_ + 1023) // 1024)} KB): "
        linia["h"] = hashe

    def sekcja(p):
        for i, (_, a, b) in enumerate(segmenty):
            if a <= p < b:
                return i
        return len(segmenty) - 1

    while poz < len(pakiet):
        s_idx = sekcja(poz)
        if s_idx != biezacy:
            if biezacy >= 0:
                rysuj(True)
                print(" OK", flush=True)
            biezacy = s_idx
            nowa_sekcja(s_idx)
            rysuj()
        kaw = pakiet[poz:poz + kaw_rozm]
        tk = time.time()
        kcrc = zlib.crc32(kaw) & 0xFFFFFFFF
        nagl_kaw = {**naglowki, "X-Offset": str(poz), "X-Chunk-CRC": f"{kcrc:08X}", "X-Chunk-SHA": hashlib.sha256(kaw).hexdigest()}
        granica = "----PicoFw" + os.urandom(8).hex()
        cialo = (f"--{granica}\r\n"
                 f'Content-Disposition: form-data; name="file"; filename="kawalek.bin"\r\n'
                 f"Content-Type: application/octet-stream\r\n\r\n").encode() + kaw + \
                f"\r\n--{granica}--\r\n".encode()
        ok = False
        for proba in range(1, PROBY + 1):
            try:
                r = None
                if url_kaw:                                # od 1.08.h: surowe bajty na porcie danych
                    try:
                        r = _post_z_limitem(url_kaw, KAWALEK_MAX_S, data=bytes(kaw), timeout=(5, 30),
                                            headers={**nagl_kaw, "Content-Type": "application/octet-stream"})
                    except requests.exceptions.ConnectionError as e:
                        if not (poz == 0 or "refused" in str(e).lower() or "10061" in str(e)):
                            raise
                        print(f"\n        port danych {url_kaw.split(':')[-1].split('/')[0]} niedostepny (zapora / VPN?) - "
                              "dalej przez port 80 (wolniej)", flush=True)
                        url_kaw = ""
                if r is None:
                    r = _post_z_limitem(f"{baza}/fw_chunk", KAWALEK_MAX_S, data=cialo, timeout=(10, 30),
                                        headers={**nagl_kaw, "Content-Type": f"multipart/form-data; boundary={granica}"})
            except (requests.exceptions.RequestException, _KawalekZaDlugo) as e:
                if kaw_rozm > KAWALEK_MIN:                 # od 1.08: brak odpowiedzi - mniejszy kawalek przy ponowieniu
                    kaw_rozm = max(KAWALEK_MIN, kaw_rozm // 4); szybkie = 0
                    print(f"\n        slabe lacze - kawalki zmniejszone do {kaw_rozm // 1024} KB", flush=True)
                    ponowien += 1
                    break
                czekaj = min(2 * proba, 10)
                print(f"\n        ! brak odpowiedzi ({e.__class__.__name__}), "
                      f"proba {proba}/{PROBY}, ponawiam za {czekaj} s", flush=True)
                ponowien += 1
                time.sleep(czekaj)
                continue
            if r.status_code == 200:                      # "OK <nastepny offset>"
                poz = int(r.text.split()[1]); ok = True
                dt_k = time.time() - tk
                if dt_k > 12 and kaw_rozm > KAWALEK_MIN:   # od 1.08: wolno (< ok. 5 KB/s przy 64 KB) - mniejsze kawalki
                    kaw_rozm = max(KAWALEK_MIN, kaw_rozm // 2); szybkie = 0
                elif dt_k < 3 and kaw_rozm < KAWALEK:
                    szybkie += 1
                    if szybkie >= 3: kaw_rozm = min(KAWALEK, kaw_rozm * 2); szybkie = 0
                break
            if r.status_code == 409 and r.text.startswith("NEXT"):
                poz = int(r.text.split()[1]); ok = True; break   # Pico ma juz ten kawalek
            print(f"\n        ! {r.status_code} {r.text}, proba {proba}/{PROBY}", flush=True)
            ponowien += 1
            if r.status_code == 401 and "fw_begin" in r.text and _od_nowa < 2:   # Pico przerwalo odbior (dluga cisza na lacze) - od poczatku
                print(f"        Pico przerwalo odbior po dlugiej przerwie w lacznosci - wysylam od poczatku (proba {_od_nowa + 2}/3)", flush=True)
                return wyslij_kawalkami(baza, token, pakiet, crc, segmenty, cel, plytka, _od_nowa + 1)
            if r.status_code == 500 and ("naprawiony" in r.text or "repaired" in r.text) and _od_nowa < 2:   # Pico sformatowalo uszkodzony duzy FS - od poczatku
                print(f"        Pico naprawilo pamiec (format duzego LittleFS) - wysylam od poczatku (proba {_od_nowa + 2}/3)", flush=True)
                return wyslij_kawalkami(baza, token, pakiet, crc, segmenty, cel, plytka, _od_nowa + 1)
            if r.status_code in (401, 413, 500, 507):
                blad("Blad, ktorego ponowienie nie naprawi - przerywam.")
            time.sleep(1)
        if not ok and len(kaw) > kaw_rozm:            # od 1.08: kawalek zmniejszony w trakcie - ta sama pozycja, mniejszy kawalek
            continue
        if not ok:
            print()
            blad(f"Kawalek @{poz} nie przeszedl po {PROBY} probach. Sprawdz 'Zdarzenia Pico'.")
        linia["h"] += 1
        # kawalek mogl objac kolejne, male obrazy (np. LittleFS po kompresji ma 2-4 KB)
        while biezacy < sekcja(poz - 1):
            rysuj(True)
            print(" OK", flush=True)
            biezacy += 1
            nowa_sekcja(biezacy, 1)
        rysuj()
    rysuj(True)
    print(" OK")
    dt = max(time.time() - t0, 0.001)
    print(f"      Przeslano {len(pakiet) // 1024} KB w {dt:.0f} s ({len(pakiet) / 1024 / dt:.0f} KB/s)")

    print(f"      Pico sprawdza caly pakiet (CRC){' na zewnetrznym flashu' if 'zewn' in PAKIET_MIEJSCE else ''}...", flush=True)
    r = requests.post(f"{baza}/fw_end", headers=naglowki, timeout=(10, 180))
    if r.status_code != 200:
        blad(f"Kontrola calego pakietu na Pico nie przeszla ({r.status_code}): {r.text}")
    print(f"      {r.text}  ({time.time() - t0:.0f} s, ponowien: {ponowien})")


def offset_partycji(parts, subtype, domyslny):
    for p in parts:
        if p.get("subtype") == subtype:
            return int(p["offset"], 16)
    return domyslny



# =============================================================================
# KONFIGURACJA: YAML (meshtastic --export-config) lub .cfg (kopia z Androida)
#   -> ramki API Meshtastic (ToRadio) z komendami administracyjnymi
# =============================================================================
UWAGA_CZAS = ("Pelne wgrywanie trwa ok. 3-5 minut: kasowanie flasha, zapis firmware/OTA/LittleFS, start wezla,\n"
              "generowanie kluczy i konfiguracja (wezel startuje kilka razy). Nie odlaczaj zasilania w tym czasie.")
OPIS = []                           # opis pakietu pokazywany na stronie Pico
KONFIG_NORM = None                  # md5 konfiguracji bez losowych id ramek (Pico i tak nadaje id)
TRESC = ""                          # CRC zawartosci pakietu (obrazy + konfiguracja, bez opisu) - pomijanie identycznych
INFO_OFFSET = 0xFFFFFFFE            # wpis z opisem pakietu (nie flashowany)


def opis_aplikacji(dane, off):
    """Wersja z naglowka programu ESP32 (esp_app_desc_t), np. '2.8.3.f99f888, skompilowano 2026-...'."""
    d = dane[off + 0x20: off + 0x20 + 112]
    if len(d) < 112 or d[:4] != b"\x32\x54\xcd\xab":
        return "?"
    txt = lambda b: b.split(b"\0")[0].decode("ascii", "replace").strip()
    return f"{txt(d[16:48])} ({txt(d[48:80])}, kompilacja {txt(d[96:112])} {txt(d[80:96])})"


CFG_PLACEHOLDER = 0xDEADBEEF        # numer wezla podmieniany przez Pico
CFG_RESTART = 0x02                  # po tej ramce Pico czeka na restart wezla i laczy sie ponownie


def importuj_protobufy():
    from types import SimpleNamespace
    try:
        from meshtastic.protobuf import (admin_pb2, apponly_pb2, channel_pb2, config_pb2,
                                         localonly_pb2, mesh_pb2, module_config_pb2, portnums_pb2)
        try:
            from meshtastic.protobuf import clientonly_pb2
        except ImportError:
            clientonly_pb2 = None
    except ImportError:
        try:
            from meshtastic import (admin_pb2, apponly_pb2, channel_pb2, config_pb2,
                                    localonly_pb2, mesh_pb2, module_config_pb2, portnums_pb2)
            try:
                from meshtastic import clientonly_pb2
            except ImportError:
                clientonly_pb2 = None
        except ImportError:
            blad("Do konfiguracji potrzebna jest biblioteka meshtastic: pip install meshtastic")
    return SimpleNamespace(admin=admin_pb2, apponly=apponly_pb2, channel=channel_pb2, config=config_pb2,
                           local=localonly_pb2, mesh=mesh_pb2, module=module_config_pb2,
                           port=portnums_pb2, client=clientonly_pb2)


def _bez_base64(x):
    """YAML z CLI zapisuje bajty jako 'base64:...' - protobuf/json oczekuje samego base64."""
    if isinstance(x, dict):
        return {k: _bez_base64(v) for k, v in x.items()}
    if isinstance(x, list):
        return [_bez_base64(v) for v in x]
    if isinstance(x, str) and x.startswith("base64:"):
        return x[len("base64:"):]
    return x


def _parsuj_sekcje(slownik, wiadomosc, opis):
    from google.protobuf import json_format
    for sekcja, wartosc in (slownik or {}).items():
        try:
            json_format.ParseDict({sekcja: _bez_base64(wartosc)}, wiadomosc)
        except json_format.ParseError as e:
            print(f"  [UWAGA] {opis}.{sekcja}: {e} - pomijam nieznane pola")
            json_format.ParseDict({sekcja: _bez_base64(wartosc)}, wiadomosc, ignore_unknown_fields=True)


def wczytaj_profil(plik, pb):
    """Zwraca slownik: long, short, url, canned, ringtone, pozycja(lat,lon,alt), cfg(LocalConfig), mod(LocalModuleConfig)."""
    prof = dict(long=None, short=None, url=None, canned=None, ringtone=None, pozycja=None,
                cfg=pb.local.LocalConfig(), mod=pb.local.LocalModuleConfig())
    if plik.lower().endswith((".yaml", ".yml")):
        try:
            import yaml
        except ImportError:
            blad("Brak biblioteki pyyaml: pip install pyyaml")
        with open(plik, "r", encoding="utf-8") as fh:
            d = yaml.safe_load(fh) or {}
        prof.update(long=d.get("owner"), short=d.get("owner_short"), url=d.get("channel_url"),
                    canned=d.get("canned_messages"), ringtone=d.get("ringtone"))
        loc = d.get("location")
        if loc and "lat" in loc and "lon" in loc:
            prof["pozycja"] = (float(loc["lat"]), float(loc["lon"]), int(loc.get("alt", 0)))
        _parsuj_sekcje(d.get("config"), prof["cfg"], "config")
        _parsuj_sekcje(d.get("module_config"), prof["mod"], "module_config")
    else:
        if pb.client is None:
            blad("Ta wersja biblioteki meshtastic nie zna formatu .cfg (DeviceProfile) - zaktualizuj ja")
        dp = pb.client.DeviceProfile()
        with open(plik, "rb") as fh:
            dane = fh.read()
        # czesty blad: w -c/--config podany plik firmware zamiast profilu ustawien
        if plik.lower().endswith((".bin", ".uf2", ".mtpk", ".zip")) or dane[:1] == b"\xe9" or len(dane) > 256 * 1024:
            blad("Plik ustawien (-c/--config) %s to nie profil ustawien, tylko firmware/pakiet (%d B).\n"
                 "  -c przyjmuje profil z aplikacji (.cfg) albo .yaml z 'meshtastic --export-config'.\n"
                 "  Samo wgranie firmware: pomin -c." % (plik, len(dane)))
        try:
            dp.ParseFromString(dane)
        except Exception as e:
            blad("Plik ustawien %s nie jest poprawnym profilem .cfg (DeviceProfile): %s\n"
                 "  -c przyjmuje profil z aplikacji (.cfg) albo .yaml z 'meshtastic --export-config'." % (plik, e))
        has = lambda n: dp.HasField(n) if n in dp.DESCRIPTOR.fields_by_name else False
        prof.update(long=dp.long_name if has("long_name") else None,
                    short=dp.short_name if has("short_name") else None,
                    url=dp.channel_url if has("channel_url") else None,
                    canned=dp.canned_messages if has("canned_messages") else None,
                    ringtone=dp.ringtone if has("ringtone") else None)
        if has("fixed_position"):
            fp = dp.fixed_position
            prof["pozycja"] = (fp.latitude_i / 1e7, fp.longitude_i / 1e7, fp.altitude)
        if has("config"):
            prof["cfg"].CopyFrom(dp.config)
        if has("module_config"):
            prof["mod"].CopyFrom(dp.module_config)
    return prof


def kanaly_z_url(url, pb):
    import base64
    frag = url.split("#", 1)[1] if "#" in url else url
    frag = frag.split("?", 1)[0]
    frag += "=" * (-len(frag) % 4)
    cs = pb.apponly.ChannelSet()
    cs.ParseFromString(base64.urlsafe_b64decode(frag))
    return cs


def lista_komend(prof, pb):
    """Kolejnosc: begin, wlasciciel, kanaly, config, moduly, pozycja, klucze (zmieniaja numer wezla) na koncu, commit.
    Wszystko w jednej transakcji - wezel zapisuje i restartuje sie dopiero po commit."""
    A, C = pb.admin.AdminMessage, pb.config.Config
    k = [(A(begin_edit_settings=True), 0, "begin_edit_settings")]

    if prof["long"] or prof["short"]:
        u = pb.mesh.User()
        if prof["long"]:
            u.long_name = prof["long"]
        if prof["short"]:
            u.short_name = prof["short"]
        k.append((A(set_owner=u), 0, f"owner: {prof['long']} / {prof['short']}"))

    cs = kanaly_z_url(prof["url"], pb) if prof["url"] else None
    if cs is not None:
        R = pb.channel.Channel.Role
        for i in range(8):
            ch = pb.channel.Channel(index=i)
            if i < len(cs.settings):
                ch.settings.CopyFrom(cs.settings[i])
                ch.role = R.PRIMARY if i == 0 else R.SECONDARY
                opis = f"kanal {i}: {cs.settings[i].name or '(domyslny)'}"
            else:
                ch.role = R.DISABLED
                opis = f"kanal {i}: wylaczony"
            k.append((A(set_channel=ch), 0, opis))

    # LoRa: z adresu kanalow, nadpisane sekcja config.lora
    lora = pb.config.Config.LoRaConfig()
    if cs is not None and cs.HasField("lora_config"):
        lora.CopyFrom(cs.lora_config)
    if prof["cfg"].HasField("lora"):
        lora.MergeFrom(prof["cfg"].lora)

    # device (rola) i lora (preset/region) ida na samym koncu - ich zmiana najbardziej obciaza swiezy wezel
    for f in prof["cfg"].DESCRIPTOR.fields:
        if not f.message_type or f.name in ("security", "lora", "device") or f.name not in C.DESCRIPTOR.fields_by_name:
            continue
        if prof["cfg"].HasField(f.name):
            k.append((A(set_config=C(**{f.name: getattr(prof["cfg"], f.name)})), 0, f"config.{f.name}"))
    M = pb.module.ModuleConfig
    for f in prof["mod"].DESCRIPTOR.fields:
        if f.message_type and prof["mod"].HasField(f.name) and f.name in M.DESCRIPTOR.fields_by_name:
            k.append((A(set_module_config=M(**{f.name: getattr(prof["mod"], f.name)})), 0, f"module_config.{f.name}"))

    pola = A.DESCRIPTOR.fields_by_name
    if prof["pozycja"] and "set_fixed_position" in pola:
        lat, lon, alt = prof["pozycja"]
        poz = pb.mesh.Position(latitude_i=int(round(lat * 1e7)), longitude_i=int(round(lon * 1e7)), altitude=int(alt))
        k.append((A(set_fixed_position=poz), 0, f"pozycja stala: {lat:.5f}, {lon:.5f}, {alt} m"))
    if prof["canned"] and "set_canned_message_module_messages" in pola:
        k.append((A(set_canned_message_module_messages=prof["canned"]), 0, "canned messages"))
    if prof["ringtone"] and "set_ringtone_message" in pola:
        k.append((A(set_ringtone_message=prof["ringtone"]), 0, "ringtone"))
    sec = prof["cfg"].security if prof["cfg"].HasField("security") else None
    if sec is not None and hasattr(sec, "debug_log_api_enabled") and not sec.debug_log_api_enabled:
        # bez tej flagi kazda odpowiedz LoRa Pico (tryb API) zatrzymuje logi wezla do jego restartu
        sec.debug_log_api_enabled = True
        print("[INFO] security.debug_log_api_enabled = true dodane do konfiguracji (logi wezla plyna takze w trybie API)")
    elif sec is None:
        print("[UWAGA] Brak sekcji security w YAML - debug_log_api_enabled nie ustawione przez skrypt\n"
              "        (wlaczy je Pico z opcja security.debug_log_api_auto_enabled = tak)")
    zarzadzany = sec is not None and getattr(sec, "is_managed", False)
    if sec is not None:
        s1 = type(sec)()
        s1.CopyFrom(sec)
        if zarzadzany:
            s1.is_managed = False       # 'managed' blokuje lokalna administracje - wlaczany osobno na koncu
        k.append((A(set_config=C(security=s1)), 0, "config.security (klucze, klucze admina)"))
    if prof["cfg"].HasField("device"):
        k.append((A(set_config=C(device=prof["cfg"].device)), 0, "config.device (rola)"))
    if lora.ByteSize():
        k.append((A(set_config=C(lora=lora)), 0, "config.lora (region, preset)"))

    # CFG_RESTART: po tej ramce Pico czeka na restart wezla i laczy sie ponownie
    k.append((A(commit_edit_settings=True), CFG_RESTART if zarzadzany else 0,
              "commit_edit_settings (zapis + restart wezla)"))
    if zarzadzany:
        k.append((A(set_config=C(security=sec)), 0, "config.security is_managed=true (po restarcie, ostatnia)"))
    return k


def zbuduj_konfiguracje(plik, pokaz=False):
    """Buduje kontener MTCF: ramki ToRadio z miejscem na numer wezla (podmienia Pico)."""
    import random
    pb = importuj_protobufy()
    prof = wczytaj_profil(plik, pb)
    komendy = lista_komend(prof, pb)
    ramki = []
    norm = hashlib.md5()                                   # do CRC zawartosci: konfiguracja bez losowych id ramek
    for admin, flagi, opis in komendy:
        # want_response: wezel odpowiada potwierdzeniem (Routing) - Pico sprawdza kazda komende
        data = pb.mesh.Data(portnum=pb.port.PortNum.ADMIN_APP, payload=admin.SerializeToString(),
                            want_response=True)
        while True:
            pid = random.randint(0x01000000, 0x7FFFFFFF)
            pkt = pb.mesh.MeshPacket(to=CFG_PLACEHOLDER, id=pid, channel=0, decoded=data)
            b = pb.mesh.ToRadio(packet=pkt).SerializeToString()
            z_to = b"\x15" + struct.pack("<I", CFG_PLACEHOLDER)    # pole 'to' (fixed32, nr 2)
            z_id = b"\x35" + struct.pack("<I", pid)                # pole 'id' (fixed32, nr 6)
            if b.count(z_to) == 1 and b.count(z_id) == 1:
                break
        if len(b) > 510:
            blad(f"Ramka za duza ({len(b)} B): {opis}")
        ramki.append((flagi, b.index(z_to) + 1, b.index(z_id) + 1, struct.pack(">BBH", 0x94, 0xC3, len(b)) + b, opis))
        norm.update(bytes([flagi]) + b.replace(z_id, b"\x35\0\0\0\0"))
    global KONFIG_NORM
    KONFIG_NORM = norm.digest()
    nazwa = (prof["long"] or "").encode("utf-8")[:39]
    out = struct.pack("<4sBBH40s", b"MTCF", 2, len(ramki), 0, nazwa)
    for flagi, to_off, id_off, r, opis in ramki:
        nazwa_k = opis.encode("utf-8")[:40]        # nazwa komendy do logu Pico
        out += struct.pack("<BBHHH", flagi, len(nazwa_k), to_off, id_off, len(r)) + r + nazwa_k
    print(f"Konfiguracja: {os.path.basename(plik)}  ({len(ramki)} komend, {len(out)} B)")
    OPIS.append(f"konfiguracja: {prof['long'] or '?'} / {prof['short'] or '?'}, plik {os.path.basename(plik)}")
    for i, (flagi, _, _, r, opis) in enumerate(ramki, 1):
        print(f"  {i:2d}. {opis}")
    if pokaz:
        print()
        for admin, _, opis in komendy:
            print(f"--- {opis}\n{admin}")
    return out


def podziel_factory(obrazy, katalog, nazwa, prog, app_off, parts):
    """Pelna instalacja: factory.bin = bootloader i tablica partycji (do app_off) + program (od app_off, jak firmware-*.bin).
    Dwa obrazy w pakiecie (boot, app) daja na Pico takze aktualizacje samego programu z tego samego pakietu.
    Przy jakiejkolwiek niezgodnosci - bez podzialu (jeden obraz factory, jak dotad)."""
    sciezka = obrazy[0][2]
    with open(sciezka, "rb") as fh:
        raw = fh.read()
    if not (0 < app_off < len(raw)) or raw[app_off] != 0xE9:
        print(f"Podzial factory: NIE - pod adresem programu 0x{app_off:X} brak obrazu ESP32 (0xE9); pakiet bez 'Update'")
        return obrazy
    bin_plik = os.path.join(katalog, prog + ".bin")
    if os.path.isfile(bin_plik):
        with open(bin_plik, "rb") as fh:
            app = fh.read()
        reszta = raw[app_off + len(app):]
        if raw[app_off:app_off + len(app)] != app or reszta.strip(b"\xff"):
            print(f"Podzial factory: NIE - program w factory rozni sie od {os.path.basename(bin_plik)}; pakiet bez 'Update'")
            return obrazy
        zgodny, koniec = f"zgodny z {os.path.basename(bin_plik)}", app_off + len(app)
    else:
        print(f"Podzial factory: NIE - brak {os.path.basename(bin_plik)} obok (bez porownania bajt po bajcie nie dziele); pakiet bez 'Update'")
        return obrazy
    nowe = [("boot", 0x0, (raw[:app_off], nazwa)), ("app", app_off, (raw[app_off:koniec], nazwa))]   # update: sam app, otadata nieruszane
    OPIS.append(f"podzial: boot @0x0 + app @0x{app_off:X} (update z pakietu mozliwy)")
    print(f"Podzial factory: boot 0x0-0x{app_off:X} + program od 0x{app_off:X} ({zgodny}) - na Pico takze 'Update' z tego pakietu")
    return nowe + obrazy[1:]


def zbuduj_pakiet(factory, tylko_factory=False, tylko_ota=False, reset_ustawien=False, ota_plik=None,
                  konfig=None, aktualizacja=False):
    if factory is None:                                         # tylko konfiguracja
        return spakuj([], 0, 0, konfig)
    nazwa = os.path.basename(factory)
    if not os.path.isfile(factory):
        blad(f"Nie ma pliku {factory}")
    if nazwa.endswith(".mt.json"):                             # same metadane - tylko dla --tylko-ota
        if not tylko_ota:
            blad("Sam plik .mt.json wystarczy tylko przy --tylko-ota; w innych trybach podaj firmware-*.bin")
        prog = nazwa[: -len(".mt.json")]
    elif nazwa.startswith("firmware-") and nazwa.endswith(".factory.bin"):
        prog = nazwa[: -len(".factory.bin")]                   # firmware-XXX
    elif nazwa.startswith("firmware-") and nazwa.endswith(".bin"):
        prog = nazwa[: -len(".bin")]                           # zwykly plik aktualizacji (sam program)
        aktualizacja = True
    else:
        blad("Plik musi miec nazwe firmware-*.factory.bin (albo firmware-*.bin do aktualizacji, albo *.mt.json przy --tylko-ota)")
    katalog = os.path.dirname(os.path.abspath(factory))
    meta_plik = os.path.join(katalog, prog + ".mt.json")
    if not os.path.isfile(meta_plik):
        blad(f"Brak pliku metadanych {meta_plik}")
    with open(meta_plik, "r", encoding="utf-8") as fh:
        meta = json.load(fh)

    cel = (meta.get("platformioTarget") or "").strip()
    if cel and not prog.lower().startswith(("firmware-" + cel + "-").lower()):
        blad(f"Nazwa pliku ({nazwa}) nie pasuje do plytki w {os.path.basename(meta_plik)} ({cel}) - pliki z roznych archiwow?")
    if not nazwa.endswith(".mt.json"):                         # prawdziwa plytka: z samej binarki (sciezki .pio/libdeps/<env>/)
        with open(factory, "rb") as fh:
            envy = collections.Counter(re.findall(rb"\.pio/libdeps/([A-Za-z0-9_.+\-]{1,60})/", fh.read()))
        if envy:
            env_bin = envy.most_common(1)[0][0].decode()
            if cel and env_bin.lower() != cel.lower():
                blad(f"Binarka jest zbudowana dla plytki {env_bin}, a nazwa pliku i {os.path.basename(meta_plik)} mowia {cel}"
                     f" - plik przemianowany albo z innego archiwum")
            meta["platformioTarget"] = env_bin                # do pakietu idzie nazwa z binarki
            print(f"Plytka w binarce: {env_bin} - zgodna z nazwa pliku")
        else:
            print(f"[UWAGA] W binarce nie znaleziono nazwy plytki - Pico sprawdzi nazwe z pliku ({cel or 'brak'})")

    mcu = meta.get("mcu")
    if mcu != "esp32s3":
        blad(f"Obslugiwany jest tylko ESP32-S3 (w metadanych: {mcu})")
    parts = meta.get("part") or []
    if not parts:
        blad("W .mt.json brak tablicy partycji ('part')")

    app_off = offset_partycji(parts, "ota_0", 0x10000)
    ota_off = offset_partycji(parts, "ota_1", 0x260000)
    fs_off = offset_partycji(parts, "spiffs", 0x300000)
    erase_end = max(int(p["offset"], 16) + int(p["size"], 16) for p in parts)
    flash_size = 1 << (erase_end - 1).bit_length()             # 8 MB / 16 MB

    obrazy = [
        ("factory", 0x0, os.path.join(katalog, nazwa)),
        ("ota", ota_off, ota_plik if ota_plik else os.path.join(katalog, f"mt-{mcu}-ota.bin")),
        ("littlefs", fs_off, os.path.join(katalog, "littlefs-" + prog[len("firmware-"):] + ".bin")),
    ]

    print(f"Metadane: {os.path.basename(meta_plik)}")
    print(f"Firmware: {meta.get('version')}  plytka: {meta.get('platformioTarget')}")
    if aktualizacja:
        # Zwykla aktualizacja: sam program w app0, jak device-update.sh (write-flash 0x10000) - otadata nieruszane.
        # Bez kasowania - ustawienia (LittleFS), klucze i NVS zostaja; plik konfiguracji niepotrzebny.
        obrazy = [("app", app_off, os.path.join(katalog, prog + ".bin"))]
        print("Tryb: AKTUALIZACJA - sam program (firmware-*.bin) w app0, bez kasowania; ustawienia zostaja\n")
    elif tylko_factory:
        obrazy = obrazy[:1]
        print("Tryb: TYLKO factory.bin, bez pelnego kasowania (OTA i LittleFS z ustawieniami zostaja)\n")
    elif tylko_ota:
        obrazy = obrazy[1:2]
        print("Tryb: TYLKO OTA (partycja ota_1), bez kasowania - program i ustawienia zostaja\n")
    elif reset_ustawien:
        # Skasowany flash = same bajty 0xFF; po kompresji zajmuje kilkadziesiat bajtow
        pusto = []
        for p in parts:
            if p.get("subtype") in ("nvs", "ota"):
                pusto.append((p["name"] + "-czysc", int(p["offset"], 16), b"\xff" * int(p["size"], 16)))
        obrazy = pusto + [obrazy[2]]
        print("Tryb: RESET USTAWIEN - czyszczenie NVS i otadata + swiezy LittleFS (program i OTA zostaja)\n")
    else:
        print(f"Tryb: pelna instalacja, kasowanie 0x0 - 0x{erase_end:06X}, "
              f"flash {flash_size // (1024 * 1024)} MB")
        obrazy = podziel_factory(obrazy, katalog, nazwa, prog, app_off, parts)
        print()
    OPIS.append("partycje: " + "; ".join(f"{p.get('name')} {p.get('offset')} {p.get('size')}" for p in parts))

    wpisy = []
    for nazwa_obr, off, plik in obrazy:
        z_factory = isinstance(plik, tuple)                  # czesc pocietego factory: (dane, nazwa pliku)
        if z_factory:
            raw, plik = plik
        elif isinstance(plik, bytes):
            raw = plik
        else:
            if not os.path.isfile(plik):
                if nazwa_obr == "ota":
                    blad(f"Brak pliku OTA: {os.path.basename(plik)}\n"
                         f"        Pelna instalacja wymaga programu OTA. Skopiuj go z tego samego archiwum firmware\n"
                         f"        do folderu {os.path.dirname(plik) or '.'} albo podaj wlasny: --ota PLIK")
                blad(f"Brak pliku {plik}")
            with open(plik, "rb") as fh:
                raw = fh.read()
        comp = zlib.compress(raw, 9)
        md5 = hashlib.md5(raw).digest()
        if off + len(raw) > erase_end:
            blad(f"{nazwa_obr} wychodzi poza flash (0x{off:X} + {len(raw)})")
        wpisy.append((nazwa_obr, off, raw, comp, md5))
        if isinstance(plik, bytes):
            OPIS.append(f"{nazwa_obr}: czyszczenie")
        elif nazwa_obr == "boot":
            pass
        elif nazwa_obr in ("factory", "app"):
            OPIS.append(f"firmware: {meta.get('version')} ({meta.get('platformioTarget')}), plik {os.path.basename(plik)}")
            if isinstance(meta.get("hwModel"), int):               # zapas kontroli plytki, gdy wezel nie poda pio_env
                OPIS.append(f"plytka_hw: {meta['hwModel']} ({meta.get('hwModelSlug', '?')})")
        elif nazwa_obr == "ota":
            OPIS.append(f"ota: {opis_aplikacji(raw, 0)}, plik {os.path.basename(plik)}")
        else:
            OPIS.append(f"{nazwa_obr}: plik {os.path.basename(plik)}")
        zrodlo = "(wypelnienie 0xFF - czyszczenie)" if isinstance(plik, bytes) else os.path.basename(plik)
        print(f"  {nazwa_obr:9s} @0x{off:06X}  {len(raw):>9} B -> {len(comp):>9} B  md5 {md5.hex()}")
        print(f"            plik: {zrodlo}")

    # Kontrola nakładania się obrazów
    zakresy = sorted((w[1], w[1] + len(w[2]), w[0]) for w in wpisy if not w[0].endswith("-czysc") or len(wpisy) < 2 or
                     not any(x[0] == "boot" for x in wpisy))   # otadata-czysc lezy w obszarze boot (te same 0xFF) - celowo
    for a, b in zip(zakresy, zakresy[1:]):
        if a[1] > b[0]:
            blad(f"Obrazy {a[2]} i {b[2]} nachodza na siebie")
    pelne = not (tylko_factory or tylko_ota or reset_ustawien or aktualizacja)
    OPIS.append("tryb: " + ("aktualizacja (sam program)" if aktualizacja else "tylko factory" if tylko_factory else "tylko OTA" if tylko_ota else
                            "reset ustawien" if reset_ustawien else "pelna instalacja (kasowanie calego flasha)"))
    return spakuj(wpisy, erase_end if pelne else 0, flash_size, konfig)


CFGX_OFFSET = 0xFFFFFFFD            # konfiguracja zaszyfrowana (pakiety na serwer, od 0.40)


class Zaszyfrowana(bytes):
    """Konfiguracja zaszyfrowana kluczem z hasla strony i piasku - Pico odszyfrowuje po pobraniu."""


def szyfruj_konfig(konfig, token_hex, piasek):
    """MTX1 + nonce(16) + szyfrogram + znacznik(32). Strumien: HMAC(Ksz, nonce||i), znacznik HMAC(Kmac, nonce||szyfrogram)."""
    import hmac
    import secrets
    try:
        h = bytes.fromhex(token_hex)
        assert len(h) == 32
    except (ValueError, AssertionError):
        blad("Nie moge zaszyfrowac konfiguracji: brak soli hasla z Pico (Pico musi byc 0.40+ i osiagalne pod --ip)")
    ks = hmac.new(h, ("szyfr:" + piasek).encode(), hashlib.sha256).digest()
    km = hmac.new(h, ("mac:" + piasek).encode(), hashlib.sha256).digest()
    nonce = secrets.token_bytes(16)
    strumien = b"".join(hmac.new(ks, nonce + struct.pack(">I", i), hashlib.sha256).digest()
                        for i in range((len(konfig) + 31) // 32))
    szyfr = bytes(x ^ y for x, y in zip(konfig, strumien))
    znacznik = hmac.new(km, nonce + szyfr, hashlib.sha256).digest()
    return Zaszyfrowana(b"MTX1" + nonce + szyfr + znacznik)


def spakuj(wpisy, erase_end, flash_size, konfig):
    """Format pakietu - musi odpowiadac PkgHdr / PkgEnt w szkicu Pico.
    eraseEnd = 0: bez pelnego kasowania. Wpis 'config' (offset 0xFFFFFFFF) nie jest flashowany."""
    wpisy = list(wpisy)
    if konfig is not None:
        wpisy.append(("configx" if isinstance(konfig, Zaszyfrowana) else "config",
                      CFGX_OFFSET if isinstance(konfig, Zaszyfrowana) else 0xFFFFFFFF, konfig, konfig, hashlib.md5(konfig).digest()))
    if not wpisy:
        blad("Pakiet jest pusty")
    global TRESC
    TRESC = f"{zlib.crc32(b''.join(n.encode() + struct.pack('<I', o) + (KONFIG_NORM if n == 'config' and KONFIG_NORM else m)
                                   for n, o, _r, _c, m in wpisy)) & 0xFFFFFFFF:08X}"
    OPIS.append("pakiet utworzony: " + time.strftime("%Y-%m-%d %H:%M"))
    info = "\n".join(OPIS).encode("utf-8")[:1500]
    wpisy.append(("info", INFO_OFFSET, info, info, hashlib.md5(info).digest()))
    naglowek = struct.pack("<4sBBHII", b"MTPK", 1, len(wpisy), 0, erase_end, flash_size)
    pozycja = len(naglowek) + 64 * len(wpisy)
    tabela, dane = b"", b""
    for nazwa_obr, off, raw, comp, md5 in wpisy:
        tabela += struct.pack("<IIII16s32s", off, len(raw), len(comp), pozycja, md5,
                              nazwa_obr.encode()[:31])
        dane += comp
        pozycja += len(comp)
    pakiet = naglowek + tabela + dane
    print("\nOpis pakietu (widoczny na stronie Pico):")
    for l in OPIS:
        print(f"  {l}")
    roz = f"{len(pakiet) / 1024 / 1024:.2f} MB" if len(pakiet) >= 1024 * 1024 else f"{(len(pakiet) + 1023) // 1024} KB"
    print(f"\nPakiet: {len(pakiet)} B ({roz})")
    opisy = {"factory": "firmware (factory)", "app": "firmware (aktualizacja)", "ota": "OTA", "littlefs": "LittleFS",
             "config": "konfiguracje", "info": "opis pakietu", "boot": "bootloader i tablica partycji"}
    if any(w[0] == "boot" for w in wpisy):
        opisy["app"] = "firmware (program)"
    segmenty, poz = [], len(naglowek) + 64 * len(wpisy)
    for nazwa_obr, off, raw, comp, md5 in wpisy:
        segmenty.append((opisy.get(nazwa_obr, nazwa_obr), poz, poz + len(comp)))
        poz += len(comp)
    segmenty[0] = (segmenty[0][0], 0, segmenty[0][2])        # naglowek liczony z pierwszym obrazem
    return pakiet, segmenty


def aktualizuj_pico(a):
    """Wysyla nowy program Pico (.bin). Pico usuwa pakiet ESP i pliki pomocnicze, sprawdza CRC,
    wgrywa program, restartuje sie i formatuje LittleFS od nowa (ustawienia zostaja)."""
    zapewnij_requests(a)
    if not os.path.isfile(a.pico_fw):
        blad(f"Nie ma pliku {a.pico_fw}")
    if not a.pico_fw.lower().endswith(".bin"):
        blad("Potrzebny plik .bin (nie .uf2). W Arduino IDE: Szkic -> Eksportuj skompilowany plik binarny.")
    with open(a.pico_fw, "rb") as fh:
        obraz = fh.read()
    if obraz[:4] == b"UF2\n":
        blad("To plik .uf2 (do wgrywania przez BOOTSEL) - do aktualizacji przez Wi-Fi potrzebny jest .bin (Szkic -> Eksportuj skompilowany plik binarny).")
    if not (64 * 1024 < len(obraz) < 1024 * 1024):
        blad(f"Nietypowy rozmiar programu: {len(obraz)} B (oczekiwane 64 KB - 1 MB)")
    mw = __import__("re").search(rb"PICOVER=([0-9A-Za-z.\-]{1,16})\x00", obraz)
    if not mw:
        blad("Ten plik to nie program Pico2W flasher (brak znacznika PICOVER) - Pico i tak by go odrzucilo. Sprawdz, czy to wlasciwy plik .bin.")
    print(f"Plik zawiera program Pico2W flasher w wersji {mw.group(1).decode()}")
    mb = __import__("re").search(rb"PICOBLD=([ -~]{1,24})\x00", obraz)   # znacznik kompilacji (od 0.53)
    bld = mb.group(1).decode() if mb else ""
    baza = f"http://{a.ip}"
    czekaj_na_pico(a.ip)
    try:
        r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=10)
        if r.status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla albo haslo sie zmienilo - zaloguj sie ponownie:")
            r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=10)
        st = r.text
        m = __import__("re").search(r"wersja Pico ([^\s|]+)(?: popr\. (\w+))?", st)
        globals()["_WER_PRZED"] = (m.group(1) + ("." + m.group(2) if m.group(2) else "")) if m else ""
        print(f"Obecna wersja Pico: {_WER_PRZED or '?'}")
    except requests.exceptions.RequestException:
        pass
    # od 1.01.g: program nie moze wyjsc poza swoj obszar. Do 1.06: ostatnie 64 KB obszaru programu to maly LittleFS (limit 974848 B);
    # od 1.07: 3 partycje - obszar programu 1040384 B (limit z /info), za nim duzy LittleFS, ustawienia na osobnej partycji na koncu flasha
    lim = 974848
    try:
        mi = re.search(r"program \d+ KB (?:z|of) (\d+) KB", requests.get(f"{baza}/info", headers={"X-Auth-Token": a.token}, timeout=15).text)
        if mi:
            lim = int(mi.group(1)) * 1024
    except requests.exceptions.RequestException:
        pass
    # od 1.07.a: 1.07.a przenosi ustawienia na partycje na koncu flasha - wersji posredniej nie wolno przeskoczyc
    def _wt(w):
        try:
            return tuple(int(x) for x in re.findall(r"\d+", w)[:2])
        except ValueError:
            return (0, 0)
    _nowa, _stara = _wt(mw.group(1).decode()), _wt(globals().get("_WER_PRZED", "") or "")
    if len(_stara) < 2:                                     # od 1.08.v: wersja nieodczytana (Pico sie restartuje / nie odpowiada) - nie zgadujemy
        blad("Nie udalo sie odczytac wersji Pico (Pico nie odpowiada, restartuje sie albo jest zajete). "
             "Sprawdz strone Pico i uruchom skrypt ponownie za chwile.")
    if _stara != (0, 0) and _stara < (1, 7) and _nowa > (1, 7):
        blad(f"Pico ma wersje {_WER_PRZED}, a wgrywasz {mw.group(1).decode()}. Najpierw wgraj wersje posrednia 1.07 (np. 1.07.c) "
             "(zmienia podzial flasha i przenosi ustawienia), dopiero potem nowsza - inaczej ustawienia Pico przepadna.")
    if lim <= 974848 and len(obraz) > 974848:
        blad(f"Program ma {len(obraz)} B, a Pico ma jeszcze stary podzial flasha (limit 974848 B) - nadpisalby ustawienia. "
             "Najpierw wgraj wersje 1.07 (np. 1.07.c - podzial na 3 partycje), potem ten program.")
    if len(obraz) > lim and lim > 974848:               # od 1.08.zc: 3 partycje (od 1.07) - za programem jest duzy LittleFS; za duzy program = odmowa
        blad(f"Program ma {len(obraz)} B, a obszar programu Pico to {lim} B (o {len(obraz) - lim} B za duzo) - nic nie wyslano. "
             "Program trzeba odchudzic.")
    if len(obraz) > lim:
        print(kol(f"[UWAGA] Program ma {len(obraz)} B, a miejsce przed malym LittleFS to {lim} B (o {len(obraz) - lim} B za duzo).", "cz"))
        print(kol("        Pico wylaczy maly LittleFS - ustawienia i zdarzenia przejda do duzego LittleFS (kopia ustawien jest tam), ale\n"
                  "        program nadpisze obszar malego LittleFS. Lepiej najpierw odchudzic program.", "cz"))
        if not sys.stdin.isatty() or input("  Na pewno wgrac? [t/N]: ").strip().lower() not in ("t", "tak", "y"):
            blad("Przerwane - program za duzy, nic nie wyslano.")
    elif lim - len(obraz) < 30 * 1024:
        print(f"[UWAGA] Maly zapas miejsca na program: {(lim - len(obraz)) // 1024} KB do konca obszaru programu (limit {lim} B).")
    else:
        print(f"Rozmiar programu: {len(obraz)} B, zapas do konca obszaru programu {(lim - len(obraz)) // 1024} KB.")
    print(f"Aktualizacja Pico: {os.path.basename(a.pico_fw)} ({len(obraz)} B)")
    print("UWAGA: pakiet ESP32-S3 zapisany na Pico zostanie usuniety, LittleFS sformatowany (ustawienia zostaja).")
    crc = zlib.crc32(obraz) & 0xFFFFFFFF
    wyslij_kawalkami(baza, a.token, obraz, crc, [("program Pico", 0, len(obraz))], cel="pico")
    print("Pico wgrywa nowy program i restartuje sie - czekam (najwyzej ok. 90 s)...")
    # od 1.00.i: zapytania bez ponawiania z _pico_zajete (tam kazde czekalo do 2 min - razem nawet godzina);
    # tu jeden wspolny limit: 25 s na wgranie + 65 s na start Pico i siec (DHCP, ew. Spanning Tree na switchu)
    get = _get_bez_ponawiania or requests.get
    time.sleep(25)
    koniec = time.time() + 65
    tPisz = time.time()
    while time.time() < koniec:
        try:
            h = get(f"{baza}/hello", headers={"Connection": "close"}, timeout=5)   # wersja bez logowania
            m = re.search(r"wer=([^\s]+)", h.text) if h.status_code == 200 else None
            if m:
                sprawdz_kompilacje(a, baza, bld, m.group(1))
                return
            r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=5)   # Pico juz odpowiada - tu wolno ponawiac (503 zajete)
            if r.status_code == 401:                       # po restarcie Pico sesje przepadaja
                zaloguj_ponownie(a, "Pico zrestartowalo sie - zaloguj sie ponownie:")
                r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=5)
            st = r.text
            m = __import__("re").search(r"wersja Pico ([^\s|]+)", st)
            sprawdz_kompilacje(a, baza, bld, m.group(1) if m else "?", st)
            return
        except requests.exceptions.RequestException:
            if time.time() - tPisz >= 15 and koniec - time.time() >= 5:   # bez "zostalo ok. 0 s" tuz przed bledem
                tPisz = time.time()
                print(f"  Pico ({a.ip}) jeszcze nie odpowiada - czekam (zostalo ok. {max(0, int(koniec - time.time()))} s)")
            time.sleep(3)
    blad(f"Pico nie odpowiada pod adresem {a.ip} po aktualizacji (czekalem ok. 90 s).\n"
         "        Aktualizacja zostala zweryfikowana przed restartem, wiec najpewniej Pico dziala, ale pod innym adresem:\n"
         "        - adres z DHCP mogl sie zmienic - sprawdz dzierzawy w routerze albo uzyj --ip <nazwa Pico>.local,\n"
         "        - Ethernet mogl nie wstac - Pico wlacza wtedy po 60 s Wi-Fi zapasowe (inny adres; odpowiedz LoRa podaje IP),\n"
         "        - Pico w trybie AP: polacz komputer z jego Wi-Fi.\n"
         "        Wersje i kompilacje sprawdzisz potem na stronie Pico albo: wyslij_firmware.py --pokaz-ustawienia --ip <adres>")


def sprawdz_kompilacje(a, baza, bld, wer, st=None):
    _sprawdz_kompilacje(a, baza, bld, wer, st)
    if wer not in ("?", WERSJA):                        # nowe Pico w innej wersji - skrypt dopasowuje sie od razu
        aktualizuj_skrypt(baza.split("://", 1)[-1], a.token, wer, uruchom=False)
    elif wer == WERSJA:                                 # od 1.00.i: ta sama wersja, ale nowa poprawka moze miec inny skrypt
        try:
            if st is None:
                st = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=5).text
            ms = re.search(r"\| skrypt ([0-9a-f]{16})", st)
            if ms:
                moja = _moja_suma()
                if moja != ms.group(1) and not _ten_sam_w_innym_jezyku(ms.group(1)):
                    mp = re.search(r"wersja Pico [^\s|]+ popr\. (\w+)", st)
                    aktualizuj_skrypt(baza.split("://", 1)[-1], a.token, wer, uruchom=False, zmieniony=True,
                                      poprawka=mp.group(1) if mp else "")
        except requests.exceptions.RequestException:
            pass


def _sprawdz_kompilacje(a, baza, bld, wer, st=None):
    """Po aktualizacji: czy na Pico dziala wyslany program (znacznik kompilacji), a nie poprzedni."""
    if bld:
        try:
            if st is None:
                r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=5)
                if r.status_code == 401:
                    zaloguj_ponownie(a, "Pico zrestartowalo sie - zaloguj sie ponownie (sprawdzenie kompilacji):")
                    r = requests.get(f"{baza}/status", headers={"X-Auth-Token": a.token}, timeout=5)
                st = r.text
            mk = re.search(r"kompilacja ([^|\n]+)", st)
            if mk and mk.group(1).strip() != bld:
                blad(f"Pico dziala, ale to NIE jest wyslany program (Pico: kompilacja {mk.group(1).strip()}, plik: {bld}).\n"
                     "        Aktualizacja sie nie wgrala - wyslij ja jeszcze raz.")
            if mk:
                mp = re.search(r"wersja Pico ([^\s|]+)(?: popr\. (\w+))?", st)
                nowa = (mp.group(1) + ("." + mp.group(2) if mp.group(2) else "")) if mp else wer
                przed = globals().get("_WER_PRZED", "")
                zm = kol(f"{przed} -> {nowa}", "fi") if przed and przed != nowa else nowa
                print(f"[SUKCES] Pico dziala, wersja {zm}, kompilacja {bld} - program zostal wgrany")
                return
        except requests.exceptions.RequestException:
            pass
    print(f"[SUKCES] Pico dziala, wersja {wer}" + ("" if bld else "  (plik bez znacznika kompilacji - nie da sie potwierdzic, ze to nowy program)"))


LIMIT_PICO = 2900 * 1024          # ok. miejsca w LittleFS Pico na jeden pakiet (3 MB minus zapas)
ZNACZNIK_MTNOD = ("pelna", "aktualizacja", "pico")


def _wer_krotka(v):
    m = re.match(r"(\d+)\.(\d+)\.(\d+)", v or "")
    return tuple(int(x) for x in m.groups()) if m else None


def sprawdz_downgrade_przed(a):
    """Od 0.97: starszy firmware niz na wezle - odmowa jeszcze przed wysylaniem (Pico i tak by odmowilo przy wgrywaniu)."""
    nowa = _wer_krotka(wersja_z_opisu())
    if not nowa:
        return
    try:
        inf = requests.get(f"http://{a.ip}/info", headers={"X-Auth-Token": a.token}, timeout=15).text
        st = requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).text
    except requests.exceptions.RequestException:
        return                                          # brak odpowiedzi - zdecyduje Pico przy wgrywaniu
    m = re.search(r"WEZEL TERAZ[^\n]*\n\s*firmware (\S+)", inf)
    obecna = _wer_krotka(m.group(1).rstrip(",")) if m else None
    if not obecna or nowa >= obecna or "| downgrade " in st:
        return
    n, o = ".".join(map(str, nowa)), ".".join(map(str, obecna))
    if a.tylko_wyslij:
        print(f"UWAGA: firmware w pakiecie ({n}) jest starszy niz na wezle ({o}). Pakiet zostanie zapisany, "
              "ale wgranie bedzie wymagalo zgody na downgrade.")
        return
    blad(f"Firmware w pakiecie ({n}) jest starszy niz na wezle ({o}) - nic nie wyslano.\n"
         "        Sam program (bez kasowania): dodaj --downgrade --update; pelna instalacja: --downgrade-factory")


def wersja_z_opisu():
    for l in OPIS:
        if l.startswith("firmware: "):
            return l.split()[1]
    return "?"


# Piasek (od 0.29): losowy kod przy kazdym przygotowaniu plikow; podpis kluczem token + ":" + piasek.
# Alfabet bez znakow do pomylenia (0/O, 1/I/L, 2/Z, 5/S, 8/B).
ALFABET_PIASKU = "ACDEFHJKMNPRTUVWXY3479"


def podpis_mtnod(wpisy, token, piasek, czas):
    import hmac
    tresc = "".join(f"{t}|{w[0]}|{w[2]}|{w[3]}" + (f"|{w[4]}" if len(w) > 4 and w[4] else "")
                    + (f"|{w[5]}" if len(w) > 5 and w[5] else "") + "\n"
                    for t in ZNACZNIK_MTNOD if t in wpisy for w in [wpisy[t]])
    tresc += f"czas={czas}\n"
    klucz = f"{token}:{piasek}"
    return hmac.new(klucz.encode("utf-8"), tresc.encode("utf-8"), hashlib.sha256).hexdigest()


def przygotuj_serwer(a):
    """Buduje folder z plikami do aktualizacji przez internet i podpisany mtnod.txt."""
    folder = a.przygotuj_serwer
    if not a.firmware and not a.pico_fw:
        blad("--przygotuj-serwer wymaga -f firmware-*.bin / firmware-*.factory.bin albo --pico-fw PLIK.bin")
    if a.firmware and a.pico_fw:
        blad("Wezel i Pico przygotuj osobno: najpierw -f ... (wezel), a program Pico osobnym poleceniem --pico-fw ...")
    if a.firmware and not os.path.isfile(a.firmware):
        blad(f"Nie ma pliku firmware {a.firmware}")
    if a.config and not os.path.isfile(a.config):
        blad(f"Nie ma pliku konfiguracji {a.config}")
    if a.pico_fw and not os.path.isfile(a.pico_fw):
        blad(f"Nie ma pliku {a.pico_fw}")
    os.makedirs(folder, exist_ok=True)
    mt = os.path.join(folder, "mtnod.txt")
    import secrets
    piasek = "".join(secrets.choice(ALFABET_PIASKU) for _ in range(6))   # tez klucz szyfrowania konfiguracji
    wpisy = {}                                              # typ -> (wersja, plik, rozmiar, crc)
    if os.path.isfile(mt):
        with open(mt, "r", encoding="utf-8") as fh:
            for l in fh:
                l = l.strip()
                if not l or l.startswith("#") or l.startswith("podpis=") or l.startswith("czas="):
                    continue
                p = l.split("|")
                if len(p) in (5, 6, 7) and p[0] in ZNACZNIK_MTNOD:
                    wpisy[p[0]] = (p[1], p[2], p[3], p[4], p[5] if len(p) >= 6 else "", p[6] if len(p) == 7 else "")
        print(f"Folder {folder} istnieje - podmieniam tylko podane czesci ({', '.join(wpisy) or 'brak wpisow'})\n")

    def zapisz(typ, nazwa, dane, wersja):
        with open(os.path.join(folder, nazwa), "wb") as fh:
            fh.write(dane)
        wpisy[typ] = (wersja, nazwa, str(len(dane)), f"{zlib.crc32(dane) & 0xFFFFFFFF:08X}", WERSJA,
                      hashlib.sha256(dane).hexdigest())
        if typ != "pico" and len(dane) > LIMIT_PICO:
            print(f"[UWAGA] {nazwa}: {len(dane) // 1024} KB - wiecej niz miejsce na Pico (ok. {LIMIT_PICO // 1024} KB)!")
        elif typ != "pico" and len(dane) > LIMIT_PICO * 0.93:
            print(f"[UWAGA] {nazwa}: {len(dane) // 1024} KB - blisko limitu Pico ({LIMIT_PICO // 1024} KB)")

    if a.firmware:
        nazwa = os.path.basename(a.firmware)
        if nazwa.endswith(".factory.bin"):
            if not a.config:
                print("[UWAGA] Bez -c pelna instalacja zostawi wezel z ustawieniami fabrycznymi (bez regionu - nie nadaje!)")
            if a.config:
                przygotuj_venv(a.venv, aktualizuj=not a.bez_aktualizacji, pre=a.pre)
            OPIS.clear()
            konfig = zbuduj_konfiguracje(a.config) if a.config else None
            if konfig is not None:                          # na serwerze konfiguracja (klucze, PSK) tylko zaszyfrowana
                konfig = szyfruj_konfig(konfig, a.token, piasek)
                print("Konfiguracja w pakiecie zaszyfrowana (klucz z hasla strony i piasku)")
            print("\n=== pelna.mtpk ===")
            pakiet, _ = zbuduj_pakiet(a.firmware, ota_plik=a.ota, konfig=konfig)
            zapisz("pelna", "pelna.mtpk", pakiet, wersja_z_opisu())
            upd = os.path.join(os.path.dirname(os.path.abspath(a.firmware)), nazwa[: -len(".factory.bin")] + ".bin")
            if os.path.isfile(upd):
                OPIS.clear()
                print("\n=== aktualizacja.mtpk ===")
                pakiet, _ = zbuduj_pakiet(upd)
                zapisz("aktualizacja", "aktualizacja.mtpk", pakiet, wersja_z_opisu())
            else:
                print(f"[UWAGA] Brak {os.path.basename(upd)} obok factory - aktualizacja.mtpk nie powstala")
        else:
            if a.config:
                print("[UWAGA] -c nie ma znaczenia dla zwyklej aktualizacji (ustawienia wezla zostaja)")
            OPIS.clear()
            print("\n=== aktualizacja.mtpk ===")
            pakiet, _ = zbuduj_pakiet(a.firmware)
            zapisz("aktualizacja", "aktualizacja.mtpk", pakiet, wersja_z_opisu())

    if a.pico_fw:
        if not a.pico_fw.lower().endswith(".bin"):
            blad("Potrzebny plik .bin (nie .uf2). W Arduino IDE: Szkic -> Eksportuj skompilowany plik binarny.")
        with open(a.pico_fw, "rb") as fh:
            obraz = fh.read()
        if obraz[:4] == b"UF2\n":
            blad("To plik .uf2 (do wgrywania przez BOOTSEL) - do aktualizacji przez Wi-Fi potrzebny jest .bin (Szkic -> Eksportuj skompilowany plik binarny).")
        if not (64 * 1024 < len(obraz) < 1024 * 1024):
            blad(f"Nietypowy rozmiar programu: {len(obraz)} B (oczekiwane 64 KB - 1 MB)")
        m = __import__("re").search(rb"PICOVER=([0-9A-Za-z.\-]{1,16})\x00", obraz)
        wer = m.group(1).decode() if m else "?"
        if not m:
            blad("Ten plik to nie program Pico2W flasher (brak znacznika PICOVER) - Pico odrzuci go po pobraniu.")
        zapisz("pico", "pico.bin", obraz, wer)

    # pakiet z zaszyfrowana konfiguracja z poprzedniego przygotowania ma klucz ze STAREGO piasku - nie do uzycia
    if "pelna" in wpisy and not (a.firmware and os.path.basename(a.firmware).endswith(".factory.bin")):
        try:
            with open(os.path.join(folder, wpisy["pelna"][1]), "rb") as fh:
                d = fh.read(16 + 64 * 8)                  # od 1.08.r: naglowek "<4sBBHII" ma 16 B (bylo 12)
            if any(struct.unpack_from("<I", d, 16 + 64 * i)[0] == CFGX_OFFSET for i in range(d[5])):
                del wpisy["pelna"]
                print("[UWAGA] pelna.mtpk ma konfiguracje zaszyfrowana starym piaskiem - usunieta z mtnod.txt."
                      " Przygotuj ja ponownie (-f ...factory.bin -c ...).")
        except (OSError, struct.error, IndexError):
            pass
    for t, w in wpisy.items():
        if len(w) < 6 or not w[5]:
            print(f"[UWAGA] {w[1]}: brak sumy SHA-256 (stare przygotowanie) - Pico {WERSJA} odrzuci, przygotuj ponownie")
    czas = int(time.time())
    with open(mt, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(f"# mtnod.txt - wygenerowany {time.strftime('%Y-%m-%d %H:%M')} przez wyslij_firmware.py {WERSJA}\n")
        fh.write("# typ|wersja|plik|rozmiar|crc32|wersja skryptu|sha256 - pliki leza obok (mozna wpisac pelny adres https://...)\n")
        fh.write("# Podpis obejmuje wszystko poza nazwa pliku. Nie zmieniaj tych pol recznie.\n")
        fh.write("# Pico przyjmuje pakiet wezla tylko ze skryptu w tej samej wersji co program Pico.\n")
        for t in ZNACZNIK_MTNOD:
            if t in wpisy:
                w = wpisy[t]
                fh.write("|".join((t,) + tuple(w[:4]) + ((w[4],) if w[4] else ()) + ((w[5],) if len(w) > 5 and w[5] else ())) + "\n")
        fh.write(f"czas={czas}\n")
        fh.write(f"podpis={podpis_mtnod(wpisy, a.token, piasek, czas)}\n")

    print(f"\nFolder: {os.path.abspath(folder)}")
    for t in ZNACZNIK_MTNOD:
        if t in wpisy:
            w, plik, roz, crc, skr = wpisy[t][:5]
            print(f"  {plik:18s} {w:>12s} {int(roz) // 1024:>7} KB  CRC {crc}  skrypt {skr or '<0.24'}"
                  + ("  (Pico 0.24+ odrzuci - zbuduj ponownie)" if t != "pico" and skr != WERSJA else ""))
    print("  mtnod.txt          podpisany tokenem" + (" DOMYSLNYM - zmien haslo w Pico!" if getattr(a, "haslo_domyslne", False) else ""))
    print("\nWgraj CALY folder na serwer WWW i wpisz w Pico adres mtnod.txt, np.:")
    print(f"  LoRa:  ADRES_URL:https://twoj-serwer/{os.path.basename(os.path.abspath(folder))}/mtnod.txt")
    print("Potem LoRa:  " + "  albo  ".join(f"POBIERZ_INTERNET:{t}:{piasek}" for t in ZNACZNIK_MTNOD if t in wpisy) +
          "   a po potwierdzeniu   AKTUALIZUJ_INTERNET")
    print("\n" + "=" * 60)
    print(f"  PIASEK: {piasek}   <- ZAPISZ GO! Nie jest nigdzie zapisany.")
    print("  Bez niego Pico odrzuci te pliki. Kazde przygotowanie plikow = nowy piasek")
    print("  (starsze zestawy plikow Pico i tak odrzuca - znacznik czasu w podpisie).")
    print("=" * 60)


def usun_pakiet(a):
    """Usuwa pakiet firmware z Pico (awaryjne firmware) - wiecej miejsca na logi wezla."""
    if a.usun_pakiet:                                   # od 0.97: wskazany pakiet (1, 2, ostatni, pewny)
        if a.usun_pakiet not in ("1", "2", "ostatni", "pewny"):
            blad("--usun-pakiet przyjmuje 1, 2, ostatni albo pewny (bez wartosci: ostatni)")
        r = _post(a, "/pakiet_akcja", {"kt": a.usun_pakiet, "co": "usun"})
        if r.status_code != 200:
            blad(r.text)
        print(r.text.strip())
        return
    try:
        if requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
        r = requests.post(f"http://{a.ip}/pakiet_usun", timeout=15,
                          headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    if r.status_code != 200:
        blad(r.text)
    print(r.text)


def test_zew_flash(a):
    """test-zew-flash: Pico wykrywa uklad od nowa i testuje zapis/odczyt (przy bledzie formatuje); wynik OK wlacza uklad."""
    try:
        if requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
        r = requests.post(f"http://{a.ip}/xftest", timeout=60,
                          headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    if r.status_code == 401:
        blad("Pico odrzucilo haslo")
    print(r.text.strip())
    if r.status_code != 200:
        sys.exit(1)


def mail_logi(a):
    """Polecenie dla Pico: wyslij teraz komplet logow mailem (dziala tez przy wylaczonej wysylce automatycznej)."""
    try:
        if requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
        r = requests.post(f"http://{a.ip}/mail_wyslij", timeout=15,
                          headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    if r.status_code != 200:
        blad(f"Pico odmowilo ({r.status_code}): {r.text}")
    print(r.text)


def pobierz_logi(a):
    """Pobiera 3 logi z Pico (bez sprawdzania wersji - logi przydaja sie tez przy niezgodnosci).
    Od 1.08.q przez requests (jak reszta skryptu): podpis przy kazdym zadaniu, a przy 503 "Pico zajete" (np. wysylka maila)
    skrypt czeka i ponawia zamiast konczyc bledem."""
    def _pobierz(sciezka, czas):
        r = requests.get(f"http://{a.ip}{sciezka}", headers={"X-Auth-Token": a.token}, timeout=czas)
        if r.status_code >= 400:
            e = RuntimeError(f"HTTP {r.status_code}"); e.code = r.status_code
            raise e
        return r
    folder = a.logi or time.strftime("logi_pico_%Y%m%d_%H%M")
    os.makedirs(folder, exist_ok=True)
    pelny = getattr(a, "full_logi", None) is not None
    pliki = (("/download_flash_gz" + ("" if pelny else "?nowe=1&kto=w"), "pico_log_wezla.txt" if pelny else "pico_log_wezla_nowe.txt",
              "log wezla" if pelny else "log wezla (nowe)"),
             ("/download_pico", "pico_zdarzenia.txt", "zdarzenia Pico"),
             ("/download_boot", "pico_starty_wezla.txt", "starty wezla"))
    bledy = 0
    try:                                                  # wygasla sesja: zaloguj ponownie przed pobieraniem
        if requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
    except requests.exceptions.RequestException:
        pass
    for sciezka, nazwa, opis in pliki:
        cel = os.path.join(folder, nazwa)
        try:
            r = _pobierz(sciezka, 120)
            dane, kod_http, luka = r.content, r.status_code, r.headers.get("X-Log-Luka")
            if kod_http == 204:                           # od 1.06: nic nowego od ostatniego --logi
                print(f"  {opis:18s} brak nowych wpisow od ostatniego pobrania (caly log: --full-logi)")
                continue
            if luka:
                print(f"  {opis:18s} UWAGA: czesc logu usunieta na Pico (rotacja) przed pobraniem - dziura na poczatku")
            sciezka = sciezka.split("?")[0]
            if sciezka.endswith("_gz") and not dane:      # zapis do flasha wylaczony - log wezla z RAM
                sciezka = "/download"
                dane = _pobierz(sciezka, 60).content
            n = len(dane)
            if sciezka.endswith("_gz"):                   # logi z flash: kolejne czlony gzip -> jeden plik .txt
                import zlib
                czesci, reszta = [], dane
                while reszta:                             # czlon po czlonie: uszkodzony koniec (zanik zasilania) nie psuje reszty
                    o = zlib.decompressobj(31)
                    try:
                        czesci.append(o.decompress(reszta) + o.flush())
                    except zlib.error:
                        break
                    if not o.eof:
                        break
                    reszta = o.unused_data
                if dane and not czesci:                   # nic sie nie rozpakowalo - zapisz surowe .gz
                    cel = cel[:-4] + ".gz"
                else:
                    dane = b"".join(czesci)
            with open(cel, "wb") as fh:
                fh.write(dane)
            print(f"  {opis:18s} {n // 1024:>6} KB  -> {cel}" + (f" (rozpakowane {len(dane) // 1024} KB)" if n != len(dane) else ""))
        except Exception as e:
            bledy += 1
            kod = getattr(e, "code", None)
            print(f"  {opis:18s} BLAD: {'brak sesji / zle haslo' if kod == 401 else 'Pico zajete (wgrywanie/odbior)' if kod == 503 else e}")
    if bledy == len(pliki):
        blad(f"Nie pobrano zadnego logu z {a.ip} (sprawdz polaczenie z Pico i --ip / --token)")
    print(f"\nLogi w folderze: {os.path.abspath(folder)}")


# Klucz w skrypcie -> pole formularza ustawien Pico (to samo co panel "Ustawienia")
USTAWIENIA = {
    "AP_SSID": ("ap_ssid", "nazwa sieci AP"), "AP_PWD": ("ap_pass", "haslo AP"),
    "STA_SSID": ("sta_ssid", "siec STA"), "STA_PWD": ("sta_pass", "haslo sieci STA"),
    "MODE_WIFI": ("sta", "tryb Wi-Fi AP/STA"), "KANAL": ("ch", "kanal komend LoRa (tylko prywatny, klucz 256-bit)"),
    "FILTR_NODE": ("senders", "dozwoleni nadawcy"), "ADRES_URL": ("url", "adres mtnod.txt"),
    "BRAK_ODPOWIEDZI": ("brak_odp", "minuty bez odpowiedzi wezla (0 = wylaczone)"),
    "OCHRONA": ("ochrona", "poziom ochrony: WYLACZ / MIN (tylko zapis) / SREDNI (USB, RTS, impuls, konfiguracja) / MAX (+ wgranie pakietu)"),
    "AUTO_LIMIT": ("auto_lim", "limit wgran autonaprawy: RAZ (kolejne po potwierdzeniu) / DOBA (najwyzej raz na dobe)"),
    "RESET_STAN": ("rst_hi", "stan aktywny pinu resetu"),
    "RESET_CZAS": ("rst_sek", "czas impulsu resetu (s)"),
    "POWMAN_TIME": ("pm_time", "POWMAN pobudka: 0 / co h / godziny 6,18 / minuty 30m (min. 5m)"),
    "POWMAN_CZUWANIE": ("pm_czuw", "POWMAN czuwanie po pobudce (min)"),
    "NAPIECIE_KOREKTA": ("v_kor", "korekta pomiaru napiecia VSYS (V, -1.00 do 1.00)"),
    "NAPIECIE_PROG": ("v_prog", "prog ostrzezenia o niskim napieciu (V, 0 = wylaczony)"),
    "TRYB_SIECI": ("net_mode", "tryb sieci: wifi / eth (Ethernet) / oba / brak (tylko LoRa)"),
    "IPW": ("ipw", "staly adres Wi-Fi: ip/maska,brama[,dns], np. 192.168.1.40/24,192.168.1.1; - = DHCP"),
    "IPE": ("ipe", "staly adres Ethernet, format jak IPW; - = DHCP"),
    "PORT_WEZLA": ("port_wezla", "port TCP 4403 do wezla (aplikacja / --host / VCOM, siec lokalna): 0 = wylaczony, 30m / 2h / 1d, max 7d"),
    "IP_DOZWOLONE": ("ip_allow", "dozwolone IP w trybie STA, np. 192.168.1.98,192.168.1.* (puste = wszystkie)"),
    "INTERNET_TEST": ("net_test", "nazwa do sprawdzania internetu po bledzie uslugi, np. google.com (puste = wylaczone)"),
    "SYSLOG": ("syslog", "serwer syslog dla zdarzen Pico: adres albo nazwa[:port] (puste = wylaczony)"),
    "SYSLOG_STARTY": ("syslog_start", "syslog: pelne starty wezla TAK / NIE"),
    "KOMENDA_WLACZ": ("cmd_on", "komenda: wlacz Wi-Fi"), "KOMENDA_USPIJ": ("cmd_sleep", "komenda: uspij (Wi-Fi off)"),
    "KOMENDA_AP_WLACZ": ("cmd_ap_on", "komenda: staly AP wlacz"), "KOMENDA_AP_WYLACZ": ("cmd_ap_off", "komenda: staly AP wylacz"),
    "KOMENDA_TEMP": ("cmd_temp", "komenda: temperatura"),
    "MODUL_ETH": ("eth_mod", "modul Ethernet: W5500 (mini, SPI1 GP8-13) / W5100S (HAT, SPI0 GP16-21, szybki) / W5100S_AWARYJNY (HAT, bajt po bajcie)"),
    "ETH_INT": ("eth_int", "Ethernet: przerwanie z pinu INT modulu TAK / NIE (NIE = odpytywanie modulu z timera)"),
    "DEBUG_LOG_AUTO": ("log_api_auto", "security.debug_log_api_auto_enabled: TAK / NIE"),
    "ZASOBY_LORA": ("zas_lora", "ostrzezenia zasobow przez LoRa: TAK / NIE"),
    "LOGI_FLASH": ("log_flash", "zapis logow wezla do flasha (skompresowane): TAK / NIE (tylko RAM)"),
    "ZEW_FLASH": ("zew_flash", "zewnetrzny flash SPI na GP4-GP7: AUTO / WYL"),
    "ZEW_FLASH_SPI": ("xf_spi", "zegar SPI zewnetrznego flasha (MHz): 4 / 10 / 20 / 30"),
    "FILTR_LOGOW": ("log_filtr", "linie z tymi fragmentami (po ;) nie trafiaja do flasha; puste = pelne logi"),
    "KONTROLA_PLYTKI": ("plytka", "kontrola plytki przed wgraniem (firmware z pakietu = to, co zglasza wezel): TAK / NIE"),
    "MAIL": ("mail_on", "logi mailem: modul TAK / NIE (TAK wymaga serwera, loginu, hasla i odbiorcy)"),
    "MAIL_SERWER": ("mail_serwer", "logi mailem: serwer SMTP z TLS (np. smtp.gmail.com, port 465; serwer:port)"),
    "MAIL_LOGIN": ("mail_login", "logi mailem: login = adres nadawcy"),
    "MAIL_HASLO": ("mail_haslo", "logi mailem: haslo (najlepiej haslo aplikacji; nie jest pokazywane)"),
    "MAIL_DO": ("mail_do", "logi mailem: odbiorca (kilka po przecinku)"),
    "TERMOSTAT": ("term_zr", "termostat GP15 (pin 20): 0 = wylaczony, 1 = temperatura Pico, 2 = czujnik wezla, 3 = odczyt Modbus"),
    "TERM_MODBUS": ("term_mb", "termostat: numer odczytu Modbus 1-8 (gdy TERMOSTAT=3)"),
    "MODBUS": ("mb_on", "Modbus RS485 (GP0 TX, GP1 RX, GP2 DE/RE): TAK / NIE"),
    "MB_BAUD": ("mb_baud", "Modbus: predkosc 2400-115200 (8N1)"),
    "MB_ODPYT": ("mb_odpyt", "Modbus: odpytywanie czujnikow co ... s (5-3600)"),
    "MB_WYSYL": ("mb_wysyl", "Modbus: telemetria do sieci co ... min (0 = nie wysylaj)"),
    **{f"MB{i}": (f"mb{i}", f"Modbus odczyt {i}: nazwa;adres;funkcja(3/4);rejestr;typ;mnoznik;offset;pole;kanal;do_sieci(1/0) (puste = brak)") for i in range(1, 9)},
    "TERM_ZALACZ": ("term_zal", "termostat: zalacz przy (C); nizej niz TERM_WYLACZ = grzalka, wyzej = wentylator"),
    "TERM_WYLACZ": ("term_wyl", "termostat: wylacz przy (C); roznica progow = histereza, min. 0.5 C"),
    "TERM_BRAK_MIN": ("term_brak_min", "termostat: po ilu minutach bez odczytu stan awaryjny (1-1440)"),
    "TERM_BRAK": ("term_brak", "termostat: wyjscie przy braku odczytu: WYL / ZAL"),
    "TERM_NISKO": ("term_nisko", "termostat: zalaczone = stan niski (modul przekaznika): TAK / NIE"),
    "TERM_POPRAWKA": ("term_pop", "termostat: poprawka czujnika Pico w C (-20..20, zwykle ujemna)"),
    "MAIL_ALARM": ("mail_alarm", "mail po blednym hasle albo dostepie spoza listy IP (z adresem IP): TAK / NIE"),
    "MAIL_KOMPLET": ("mail_okres", "komplet logow mailem: 7 = po restarcie wezla i co tydzien, 1 = i codziennie, 0 = tylko po restarcie wezla, -2 = bez kompletow, tylko nowe logi (po 1/3 miejsca i przed rotacja), -1 = automatycznie nic (tylko --logi-mail, LoRa WYSLIJ_LOGI, przycisk)"),
    "HOP": ("hop", "hop limit odpowiedzi LoRa Pico (0-7, domyslnie 3)"),
    "STRONA": ("strona", "strona WWW w przegladarce: WL / WYL (skrypt dziala zawsze)"),
    "BLOKADA": ("blok", "blokada konfiguracji wezla: WL / WYL (WL = zmiany poza Pico cofane do kopii A; wlacza kopie ustawien)"),
    "BLOKADA_CO": ("blok_min", "blokada: sprawdzanie ustawien wezla co ... min (10-1440, domyslnie 60)"),
    "BLOKADA_PROBY": ("blok_proby", "blokada: po ilu zlych kodach LoRa pauza 24 h (1-10, domyslnie 3)"),
    "RUCH_TRYB": ("ruch_tryb", "Ruch MQTT: tryb filtra SCISLY (tylko dopuszczone linie + probka co 200.) / LUZNY (wszystko poza pomijanymi)"),
    "RUCH_PRZEPUSC": ("ruch_przepusc", "Ruch MQTT: dopuszczone linie, fragmenty po ; (puste = lista domyslna; maja pierwszenstwo)"),
    "RUCH_FILTR": ("ruch_filtr", "Ruch MQTT: pomijane linie, fragmenty po ; (puste = lista domyslna, - = nic nie pomijaj)"),
    "AP_KANAL": ("ap_kanal", "kanal AP Wi-Fi 1-13 (domyslnie 1; przy STA AP pracuje na kanale tamtej sieci)"),
}




def _kn(k):
    return k


def ustawienie_z_tekstu(t):
    """'KLUCZ=wartosc' / 'KLUCZ:wartosc' -> (KLUCZ, pole_formularza, wartosc dla Pico)."""
    poz = [i for i in (t.find("="), t.find(":")) if i > 0]
    if not poz:
        blad(f"--ustaw {t}: brak '=' albo ':' (np. --ustaw BRAK_ODPOWIEDZI=30)")
    klucz, w = t[:min(poz)].strip().upper(), t[min(poz) + 1:].strip()
    if klucz in ("TOKEN", "HASLO"):
        blad("Token/haslo strony zmieniasz tylko w panelu Pico (Ustawienia) - skrypt go nie wysyla")
    if klucz not in USTAWIENIA:
        blad(f"--ustaw: nieznany klucz {klucz}. Dostepne: {', '.join(USTAWIENIA)}")
    pole = USTAWIENIA[klucz][0]
    if len(w) >= 2 and w[0] == w[-1] == '"':
        w = w[1:-1]                                       # "wartosc ze spacjami"
    if klucz in ("AP_PWD", "STA_PWD") and not w:
        blad(f"{klucz}: puste haslo nie zmienia ustawienia - podaj 8-63 znaki")
    if klucz == "PORT_WEZLA":
        if not re.fullmatch(r"\d{1,6}[mhdMHD]?", w.strip()):
            blad("PORT_WEZLA: podaj 0 albo czas np. 30m, 2h, 1d (max 7d)")
    elif klucz == "TRYB_SIECI":
        w = w.lower()
        if w not in ("wifi", "eth", "oba", "brak"):
            blad("TRYB_SIECI: podaj wifi, eth, oba albo brak")
    elif klucz == "MODE_WIFI":
        if w.upper() not in ("AP", "STA"):
            blad("MODE_WIFI: podaj AP albo STA")
        w = "1" if w.upper() == "STA" else "0"
    elif klucz == "RESET_STAN":
        m = {"WYSOKI": "1", "HIGH": "1", "1": "1", "NISKI": "0", "LOW": "0", "0": "0"}
        if w.upper() not in m:
            blad("RESET_STAN: podaj WYSOKI albo NISKI")
        w = m[w.upper()]
    elif klucz == "OCHRONA":                            # od 1.02.d
        m = {"MIN": "0", "0": "0", "SREDNI": "1", "1": "1", "MAX": "2", "2": "2", "WYLACZ": "3", "WYLACZONA": "3", "3": "3"}
        if w.upper() not in m:
            blad("OCHRONA: podaj WYLACZ, MIN, SREDNI albo MAX")
        w = m[w.upper()]
    elif klucz == "SYSLOG_STARTY":                      # od 1.02.m
        m = {"TAK": "1", "1": "1", "NIE": "0", "0": "0"}
        if w.upper() not in m:
            blad("SYSLOG_STARTY: podaj TAK albo NIE")
        w = m[w.upper()]
    elif klucz == "AUTO_LIMIT":                         # od 1.02.k
        m = {"RAZ": "0", "0": "0", "DOBA": "1", "1": "1"}
        if w.upper() not in m:
            blad("AUTO_LIMIT: podaj RAZ albo DOBA")
        w = m[w.upper()]
    elif klucz in ("KANAL", "BRAK_ODPOWIEDZI", "RESET_CZAS"):
        if not w.lstrip("-").isdigit():
            blad(f"{klucz}: podaj liczbe")
        w = str(int(w))
    elif klucz == "FILTR_NODE":
        if w.lower() in ("", "*", "wszyscy", "all"):
            w = ""
        else:
            ids = []
            for x in w.replace(";", ",").replace(" ", ",").split(","):
                x = x.strip().lower().removeprefix("!").removeprefix("0x")
                if not x:
                    continue
                if len(x) > 8 or any(c not in "0123456789abcdef" for c in x):
                    blad(f"FILTR_NODE: zly identyfikator '{x}' (hex, np. !a1b2c3d4)")
                if x.zfill(8) not in ids:
                    ids.append(x.zfill(8))
            if len(ids) < 2 or len(ids) > 10:
                blad("FILTR_NODE: podaj 2-10 wezlow albo * = wszyscy")
            w = ",".join(ids)
    elif klucz == "MODUL_ETH":
        m = {"W5500": "0", "MINI": "0", "0": "0", "W5100S": "1", "W5100": "1", "HAT": "1", "1": "1",
             "W5100S_AWARYJNY": "2", "AWARYJNY": "2", "2": "2"}         # od 1.08.p: 2 = W5100S bajt po bajcie
        if w.upper() not in m:
            blad("MODUL_ETH: podaj W5500, W5100S albo W5100S_AWARYJNY")
        w = m[w.upper()]
    elif klucz == "FILTR_LOGOW":
        if len(w) > 200 or w.startswith("=") or any(ord(c) < 32 for c in w):
            blad("FILTR_LOGOW: najwyzej 200 znakow, bez znakow sterujacych; fragmenty oddzielaj ;")
    elif klucz == "TERMOSTAT":
        if w not in ("0", "1", "2", "3"):
            blad("TERMOSTAT: 0 (wylaczony), 1 (Pico), 2 (czujnik wezla) albo 3 (odczyt Modbus)")
    elif klucz in ("TERM_MODBUS", "MB_BAUD", "MB_ODPYT", "MB_WYSYL"):
        if not w.isdigit():
            blad(f"{klucz}: liczba calkowita")
    elif re.fullmatch(r"MB[1-8]", klucz):
        if w and (len(w) > 90 or w.count(";") not in (8, 9)):
            blad(f"{klucz}: nazwa;adres;funkcja;rejestr;typ;mnoznik;offset;pole;kanal[;do_sieci 1/0] (np. Temp;1;3;1;s16;0.1;0;temperature;0;1)")
    elif klucz in ("TERM_ZALACZ", "TERM_WYLACZ", "TERM_POPRAWKA", "TERM_BRAK_MIN"):
        w = w.replace(",", ".")
        try:
            float(w)
        except ValueError:
            blad(f"{klucz}: liczba, np. 2.5")
    elif klucz == "TERM_BRAK":
        if w.upper() not in ("WYL", "ZAL"):
            blad("TERM_BRAK: WYL albo ZAL")
        w = "1" if w.upper() == "ZAL" else "0"
    elif klucz == "MAIL_KOMPLET":
        if w not in ("0", "1", "7", "-1", "-2"):           # od 1.08.q: -2 (tylko nowe logi) jak w opisie
            blad("MAIL_KOMPLET: 7 (co tydzien), 1 (codziennie), 0 (tylko po restarcie wezla), -2 (bez kompletow, tylko nowe logi) albo -1 (tylko na zadanie)")
    elif klucz in ("MAIL_SERWER", "MAIL_LOGIN", "MAIL_HASLO", "MAIL_DO"):
        if len(w) > (150 if klucz == "MAIL_DO" else 100) or w.startswith("=") or any(ord(c) < 32 for c in w):
            blad(f"{klucz}: za dlugie albo znaki sterujace")
        if klucz == "MAIL_SERWER" and " " in w:
            blad("MAIL_SERWER: bez spacji, np. smtp.gmail.com albo serwer:port")
        if klucz == "MAIL_DO" and w and "@" not in w:
            blad("MAIL_DO: adres e-mail (kilka po przecinku)")
    elif klucz == "ZEW_FLASH_SPI":
        if w not in ("4", "10", "20", "30"):
            blad("ZEW_FLASH_SPI: podaj 4, 10, 20 albo 30 (MHz)")
    elif klucz == "ZEW_FLASH":
        m = {"AUTO": "1", "TAK": "1", "1": "1", "WYL": "0", "NIE": "0", "0": "0"}
        if w.upper() not in m:
            blad("ZEW_FLASH: podaj AUTO albo WYL")
        w = m[w.upper()]
    elif klucz in ("DEBUG_LOG_AUTO", "ZASOBY_LORA", "LOGI_FLASH", "STRONA", "KONTROLA_PLYTKI", "MAIL", "MAIL_ALARM", "TERM_NISKO", "MODBUS", "ETH_INT"):
        m = {"TAK": "1", "WL": "1", "1": "1", "NIE": "0", "WYL": "0", "0": "0"}
        if w.upper() not in m:
            blad(f"{klucz}: podaj " + ("WL albo WYL" if klucz == "STRONA" else "TAK albo NIE"))
        w = m[w.upper()]
    elif klucz == "BLOKADA":                            # od 1.08.y
        m = {"WL": "1", "TAK": "1", "1": "1", "WYL": "0", "NIE": "0", "0": "0"}
        if w.upper() not in m:
            blad("BLOKADA: podaj WL albo WYL")
        w = m[w.upper()]
    elif klucz == "RUCH_TRYB":                          # od 1.08.zb
        m = {"SCISLY": "1", "1": "1", "LUZNY": "0", "0": "0"}
        if w.upper() not in m:
            blad("RUCH_TRYB: podaj SCISLY albo LUZNY")
        w = m[w.upper()]
    elif klucz in ("RUCH_PRZEPUSC", "RUCH_FILTR"):     # od 1.08.zb
        if len(w) > 500:
            blad(f"{klucz}: najwyzej 500 znakow")
    elif klucz == "AP_KANAL":                           # od 1.08.zb
        if not (w.isdigit() and 1 <= int(w) <= 13):
            blad("AP_KANAL: podaj 1-13")
    elif klucz in ("BLOKADA_CO", "BLOKADA_PROBY"):
        lo, hi = (10, 1440) if klucz == "BLOKADA_CO" else (1, 10)
        if not (w.isdigit() and lo <= int(w) <= hi):
            blad(f"{klucz}: podaj {lo}-{hi}")
    elif klucz == "HOP":
        if not (w.isdigit() and 0 <= int(w) <= 7):
            blad("HOP: podaj 0-7")
    elif klucz.startswith("KOMENDA_"):
        w = w.upper()
    return klucz, pole, w


_SLOWNIE = {"RUCH_TRYB": {"1": "SCISLY", "0": "LUZNY"}, "BLOKADA": {"1": "WL", "0": "WYL"}}   # od 1.08.zc: zapis 0/1, dla czlowieka slowa


def ustawienia_pico(a):
    """--pokaz-ustawienia i --ustaw: odczyt / zmiana ustawien Pico przez /settings (jak panel strony)."""
    zapewnij_requests(a)
    sprawdz_wersje_pico(a.ip, a.token); a.token = globals().get("_TOKEN_OK", a.token)
    baza, nagl = f"http://{a.ip}", {"X-Auth-Token": a.token}
    if a.ustaw:
        zmiany = [ustawienie_z_tekstu(t) for t in a.ustaw]
        dane = {pole: w for _, pole, w in zmiany}
        print("Zmiana ustawien Pico:")
        for k, pole, w in zmiany:
            pokaz = "(ukryte)" if k.endswith("_PWD") else (_SLOWNIE[k].get(w, w) if k in _SLOWNIE else w) if w != "" else "(puste)"   # od 1.08.zc: slownie dla czlowieka
            print(f"  {k:18s} = {pokaz}")
        try:
            r = requests.post(f"{baza}/settings", headers=nagl, data=dane, timeout=15)
        except requests.exceptions.RequestException as e:
            blad(f"Pico nie odpowiada: {e}")
        if r.status_code != 200:
            blad(f"Pico odrzucilo zmiane ({r.status_code}): {r.text.strip()} - nic nie zmieniono")
        print("\nPico: " + r.text.strip().replace("\n", "\n      "))
        return
    try:
        r = requests.get(f"{baza}/settings", headers=nagl, timeout=10)
    except requests.exceptions.RequestException as e:
        blad(f"Pico nie odpowiada: {e}")
    v = dict(l.split("=", 1) for l in r.text.splitlines() if "=" in l)
    print(f"Ustawienia Pico {a.ip} (hasla i token nie sa pokazywane):")
    for k, (pole, opis) in USTAWIENIA.items():
        if pole not in v:
            continue
        w = v[pole]
        if k == "MODE_WIFI":
            w = "STA" if w == "1" else "AP"
        elif k == "RESET_STAN":
            w = "WYSOKI" if w == "1" else "NISKI"
        elif k == "FILTR_NODE" and not w:
            w = "* (wszyscy)"
        elif k == "BRAK_ODPOWIEDZI" and w == "0":
            w = "0 (wylaczone)"
        elif k == "MODUL_ETH":
            w = {"1": "W5100S (HAT, szybki)", "2": "W5100S_AWARYJNY (HAT, bajt po bajcie)"}.get(w, "W5500 (mini)")
        elif k == "TERM_BRAK":
            w = "ZAL" if w == "1" else "WYL"
        elif k == "ZEW_FLASH_SPI":
            w = w + " MHz"
        elif k == "ZEW_FLASH":
            w = "AUTO" if w == "1" else "WYL"
        elif k in ("DEBUG_LOG_AUTO", "ZASOBY_LORA", "LOGI_FLASH", "KONTROLA_PLYTKI", "MAIL", "MAIL_ALARM", "TERM_NISKO", "MODBUS", "ETH_INT"):
            w = "TAK" if w == "1" else "NIE"
        elif k == "STRONA":
            w = "WL" if w == "1" else "WYL"
        elif k in _SLOWNIE:                              # od 1.08.zc
            w = _SLOWNIE[k].get(w, w)
        print(f"  {_kn(k):18s} {w or '(puste)':30s} {opis}")
    print("\nZmiana: --ustaw KLUCZ=WARTOSC (mozna kilka razy w jednym poleceniu)")


def main():
    ap = argparse.ArgumentParser(
        description="Wysyla firmware Meshtastic (i opcjonalnie konfiguracje) do Pico 2 W, ktore wgrywa je do ESP32-S3.\nPomyslodawca projektu: Rafal Cichosz (rpc)",
        epilog="Przyklady uzycia, opis trybow i lista wymaganych plikow:  ./wyslij_firmware.py --przyklady",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        allow_abbrev=False)     # od 0.97.s: bez skrotow opcji (--ty nie zostanie --tylko-wyslij) - tylko pelne nazwy
    ap.add_argument("--bez-kolorow", action="store_true", help="wylacz kolory w konsoli (od 1.01.g)")
    ap.add_argument("-f", "--firmware",
                    help="firmware-*.bin = aktualizacja (sam program); firmware-*.factory.bin = pelna instalacja")
    ap.add_argument("-c", "--config", metavar="PLIK",
                    help="konfiguracja: .yaml (meshtastic --export-config) albo .cfg (kopia z Androida)")
    ap.add_argument("--tylko-konfiguracja", nargs="?", const=True, metavar="PLIK",
                    help="wyslij tylko konfiguracje do dzialajacego wezla (bez flashowania); plik mozna podac tu albo przez -c")
    ap.add_argument("--pokaz-konfiguracje", nargs="?", const=True, metavar="PLIK",
                    help="tylko pokaz, co zostanie wyslane (nic nie wysyla); plik mozna podac tu albo przez -c")
    ap.add_argument("--ip", default=DEFAULT_IP, help=f"adres Pico (domyslnie {DEFAULT_IP})")
    ap.add_argument("--token", default=None, help="haslo Pico (to samo co do strony); bez --token skrypt pyta i pamieta tylko sesje (30 min)")
    ap.add_argument("--tylko-wyslij", action="store_true", help="tylko wyslij pakiet, bez flashowania")
    ap.add_argument("--inna-plytka", metavar="NAZWA",
                    help="jednorazowa zgoda (1 h) na firmware innego niz zglasza wezel, np. --inna-plytka heltec-v4 "
                         "(nazwa jak w pliku firmware-NAZWA-wersja; Pico odmawia, gdy pakiet jest dla innej plytki)")
    ap.add_argument("--tylko-factory", action="store_true",
                    help="factory.bin bez kasowania calego flasha (czysci NVS) - wymaga -c PLIK z konfiguracja")
    ap.add_argument("--tylko-ota", action="store_true",
                    help="tylko mt-<mcu>-ota.bin (albo --ota PLIK) w partycji ota_1, bez kasowania; "
                         "wymaga -f firmware-....mt.json (adres partycji) - firmware nie jest wgrywane")
    ap.add_argument("--ota", metavar="PLIK",
                    help="wlasny plik OTA zamiast domyslnego mt-<mcu>-ota.bin z folderu firmware")
    ap.add_argument("--reset-ustawien", action="store_true",
                    help="czysci NVS i otadata, wgrywa swiezy LittleFS, program zostaje - wymaga -c PLIK z konfiguracja")
    ap.add_argument("--przyklady", action="store_true", help="pokaz przyklady uzycia, tryby i wymagane pliki")
    ap.add_argument("--restart-pico", action="store_true", help="zrestartuj Pico (wymaga tokenu) i zakoncz")
    ap.add_argument("--pokaz-ustawienia", action="store_true", help="pokaz ustawienia Pico (bez hasel i tokenu)")
    ap.add_argument("--pokaz-pin", action="store_true",
                    help="PIN awaryjny Bluetooth (staly PIN, ktory Pico ustawia w trybie awaryjnym po instalacji bez konfiguracji); "
                         "liczony lokalnie z hasla strony i soli (--sol, --pico-id albo zapamietana), bez wysylania czegokolwiek")
    ap.add_argument("--pico-id", metavar="ID", help="identyfikator Pico (12 znakow) - sol z pamieci skryptu, bez polaczenia z Pico")
    ap.add_argument("--sol", help="sol hasla Pico (32 znaki hex) do --przygotuj-serwer bez polaczenia z Pico; "
                                  "odczyt: strona Pico (u gory), komenda LoRa soli (nazwa z ustawien) albo --pokaz-ustawienia")
    ap.add_argument("--ustaw", action="append", metavar="KLUCZ=WARTOSC",
                    help="zmien ustawienie Pico (mozna kilka razy), np. --ustaw BRAK_ODPOWIEDZI=30; lista kluczy: --przyklady")
    ap.add_argument("--test-zew-flash", action="store_true",
                    help="test zewnetrznego flasha (GP4-GP7): wykrycie, test zapisu/odczytu, przy bledzie formatowanie; wynik OK wlacza uklad")
    ap.add_argument("--wgrane-wersje", action="store_true",
                    help="pokaz wersje: Pico, firmware na wezle (wedlug wezla), pakiet na Pico i historia wgran")
    ap.add_argument("--pakiety", action="store_true",
                    help="lista pakietow na Pico (najwyzej dwa; jeden moze byc oznaczony jako pewny)")
    ap.add_argument("--z-pakietu", metavar="KTORY",
                    help="wgraj pakiet zapisany na Pico: 1, 2, ostatni albo pewny; z --tylko-ota samo OTA, "
                         "z --tylko-konfiguracja same ustawienia, z --update sam program (pakiet dzielony, bez kasowania) - bez wysylania plikow")
    ap.add_argument("--downgrade", nargs="?", const="op", metavar="wl|wyl",
                    help="'wl' / 'wyl' - wlacza (24 h) albo wylacza downgrade na Pico. Bez wartosci: zgoda na starsza "
                         "wersje TYLKO dla tej operacji: --update (sam program), --tylko-ota, --tylko-konfiguracja, "
                         "--pico-fw. Pelna instalacja (factory) starszej wersji tylko z --downgrade-factory")
    ap.add_argument("--downgrade-factory", action="store_true",
                    help="zgoda na PELNA instalacje (kasowanie calego flasha) starszej wersji - tylko dla tej operacji")
    ap.add_argument("--update", action="store_true",
                    help="z --z-pakietu: aktualizacja samego programu z pakietu dzielonego (bez kasowania, ustawienia zostaja)")
    ap.add_argument("--oznacz-pewny", metavar="KTORY",
                    help="oznacz pakiet (1, 2, ostatni) jako pewny - zostaje przy nowych pakietach; tylko pelny pakiet "
                         "wgrany z Pico, a dzialajacy na wezle tylko z --wymus (Pico sprawdza wersje i plytke)")
    ap.add_argument("--odznacz-pewny", nargs="?", const="pewny", metavar="KTORY",
                    help="zdejmij oznaczenie pewny (bez wartosci - z pakietu pewnego; albo 1, 2, ostatni)")
    ap.add_argument("--usun-pakiet", nargs="?", const="", metavar="KTORY",
                    help="usun pakiet firmware z Pico - wiecej miejsca na logi. Bez wartosci: ostatni (nie pewny); "
                         "albo 1, 2, ostatni, pewny (pewny - najpierw --odznacz-pewny)")
    ap.add_argument("--kasuj-nvs", action="store_true",
                    help="skasuj NVS wezla (parowania BT, certyfikat HTTPS, licznik restartow; konfiguracja zostaje). "
                         "Samo: od razu (wezel na chwile w trybie programowania). Z operacja (--z-pakietu, -f, --update, "
                         "--downgrade): przy tym wgraniu, po zapisie programu")
    ap.add_argument("--przywroc-kopie", action="store_true",
                    help="przywroc ustawienia wezla z kopii Pico (ustawienia, kanaly, moduly, wlasciciel, klucze; wezel sie "
                         "zrestartuje). Z --wymus: takze gdy kopia jest z innego modelu plytki albo z nowszej/innej glownej wersji firmware")
    ap.add_argument("--pewna", action="store_true",
                    help="z --przywroc-kopie: z kopii pewnej B (stan, ktory przetrwal 24 h) zamiast biezacej A")
    ap.add_argument("--logi-mail", action="store_true",
                    help="Pico wysle teraz komplet logow mailem (tez przy wylaczonej wysylce automatycznej) i zakoncz")
    ap.add_argument("--logi", nargs="?", const="", metavar="FOLDER",
                    help="pobierz z Pico 3 logi (log wezla: tylko nowe od ostatniego --logi - caly: --full-logi; zdarzenia Pico, 2 ostatnie starty wezla) do FOLDER "
                         "(domyslnie nowy folder logi_pico_RRRRMMDD_GGMM) i zakoncz")
    ap.add_argument("--full-logi", nargs="?", const="", metavar="FOLDER",
                    help="jak --logi, ale caly log wezla z flasha Pico (--logi daje tylko nowe wpisy od ostatniego pobrania skryptem)")
    ap.add_argument("--pico-fw", metavar="PLIK.bin",
                    help="aktualizacja programu Pico przez Wi-Fi (plik .bin z Arduino IDE: Szkic -> Eksportuj skompilowany plik)")
    ap.add_argument("--wymus", action="store_true", help="wyslij pakiet nawet jesli identyczny jest juz na Pico")
    ap.add_argument("--version", action="version", version=f"wyslij_firmware.py {WERSJA}")
    ap.add_argument("--zapisz", metavar="PLIK",
                    help="krok 1 z 2: tylko zbuduj pakiet i zapisz do pliku, nic nie wysylaj (np. gdy masz internet, "
                         "ale nie masz polaczenia z Pico) - przyklad na dole")
    ap.add_argument("--wyslij-pakiet", metavar="PLIK",
                    help="krok 2 z 2: wyslij pakiet zapisany wczesniej przez --zapisz (bez internetu i bez biblioteki "
                         "meshtastic, np. polaczony z Wi-Fi Pico) - przyklad na dole")
    ap.add_argument("--przygotuj-serwer", metavar="FOLDER",
                    help="zbuduj w FOLDER pliki do aktualizacji przez internet (pelna.mtpk, aktualizacja.mtpk, pico.bin) "
                         "i podpisany mtnod.txt - wgraj caly folder na swoj serwer WWW; nic nie wysyla do Pico (szczegoly: --przyklady)")
    ap.add_argument("--venv", default=DEFAULT_VENV,
                    help="srodowisko Pythona z biblioteka meshtastic (domyslnie ukryty podfolder .pico_meshtastic_env obok skryptu)")
    ap.add_argument("--pre", action="store_true",
                    help="instaluj takze wersje testowe meshtastic (alpha/beta) - dla firmware alpha/beta")
    ap.add_argument("--bez-aktualizacji", "--no-update", "--no_update", action="store_true",
                    help="nie aktualizuj meshtastic (np. bez internetu) - uzyj tego, co jest w venv")
    ap.add_argument("--aktualizuj", "--update-libs", action="store_true",
                    help="wymus aktualizacje bibliotek teraz (domyslnie najwyzej raz na dobe)")
    if len(sys.argv) == 1:
        ap.print_help()
        return
    a = ap.parse_args()
    if a.aktualizuj:                                   # od 1.08.w: przekazywane tez do procesu w venv
        os.environ[ZNACZNIK_WYMUS_AKT] = "1"
    if a.full_logi is not None and a.logi is None:     # od 1.06: --full-logi = --logi z calym logiem wezla
        a.logi = a.full_logi
    kolory_wlacz(not a.bez_kolorow)
    for opcja in ("tylko_konfiguracja", "pokaz_konfiguracje"):   # --opcja PLIK = --opcja -c PLIK
        v = getattr(a, opcja)
        if isinstance(v, str):
            if a.config and a.config != v:
                ap.error(f"podano dwa rozne pliki konfiguracji (--{opcja.replace('_', '-')} PLIK i -c PLIK)")
            a.config = v
    if sys.stdout.isatty() and os.environ.get(ZNACZNIK_VENV) != "1":
        print("\033[2J\033[H", end="")                   # czysty ekran terminala
    print(f"wyslij_firmware.py wersja {WERSJA}  (pomyslodawca projektu: Rafal Cichosz, rpc)")

    if a.pokaz_pin:
        pokaz_pin(a)
        return
    if a.przyklady:
        print(__doc__.split("TRYBY", 1)[1].join(["TRYBY", ""]) if "TRYBY" in __doc__ else __doc__)
        return
    if a.przygotuj_serwer:
        haslo = haslo_lokalne(a)                          # podpis mtnod.txt skrotem hasla, bez logowania do Pico
        a.haslo_domyslne = haslo == DEFAULT_TOKEN
        zapewnij_requests(a)
        if a.sol and not re.fullmatch(r"[0-9a-fA-F]{32}", a.sol):
            blad("--sol: oczekiwane 32 znaki hex (np. z komenda LoRa soli (nazwa z ustawien) albo ze strony Pico)")
        ip_podane = any(x == "--ip" or x.startswith("--ip=") for x in sys.argv)
        if a.pico_id and not re.fullmatch(r"[0-9a-fA-F]{12}", a.pico_id):
            blad("--pico-id: identyfikator Pico to 12 znakow hex (strona Pico u gory, komenda LoRa soli (nazwa z ustawien))")
        sol = None
        if ip_podane or not (a.sol or a.pico_id):            # samo --sol / --pico-id: bez kontaktu z Pico
            sol, _ = pobierz_sol(a.ip, False)             # Pico osiagalne -> jego sol jest najpewniejsza
        if sol and a.sol and a.sol.lower() != sol:
            print(f"[UWAGA] --sol rozni sie od soli w Pico {a.ip} - uzywam soli z Pico (haslo zmienione?)")
        if sol and a.pico_id and id_dla(a.ip) != a.pico_id.lower():
            blad(f"Pod {a.ip} odpowiada Pico {id_dla(a.ip)}, a podano --pico-id {a.pico_id} - sprawdz adres")
        zrodlo = "z Pico" if sol else ("z --sol" if a.sol else "zapamietana")
        sol = sol or (a.sol.lower() if a.sol else None) or (sol_pico(a.pico_id) if a.pico_id else sol_dla(a.ip))
        if not sol:
            znane = ", ".join(_sesje().get("_sol", {})) or "brak"
            blad(f"Brak soli hasla{' dla Pico ' + a.pico_id if a.pico_id else ''}. Znane Pico: {znane}. "
                 "Podaj --pico-id ID albo --sol XXXX (komenda LoRa soli, albo strona Pico u gory po zalogowaniu).")
        a.token = skrot_hasla(haslo, sol).hex()           # Pico od 0.40 sprawdza podpis skrotem hasla
        if ip_podane or not (a.sol or a.pico_id):
            zapamietaj_sesje(a.ip, sesja_dla(a.ip) or "", sol)
        pid = a.pico_id.lower() if a.pico_id else (id_dla(a.ip) if (ip_podane or not a.sol) else None)
        if a.sol and not pid:                             # samo --sol: Pico o tej soli z pamieci skryptu
            pid = next((i for i, x in _sesje().get("_sol", {}).items() if x == sol), None)
        if a.sol and a.pico_id and sol_pico(a.pico_id) != sol:  # --pico-id + --sol: zapamietaj na nastepne razy
            zapamietaj_sol(a.pico_id.lower(), sol)
            print(f"Zapamietano sol dla Pico {a.pico_id.lower()} - nastepnym razem wystarczy --pico-id {a.pico_id.lower()}")
        print(f"Pico {pid or '?'}, sol hasla ({zrodlo}): {sol}")
    elif not (a.pokaz_konfiguracje or (a.zapisz and not a.tylko_wyslij)):   # polecenia lokalne nie potrzebuja hasla
        ustal_token(a)

    if a.logi is not None and (a.przygotuj_serwer or a.pico_fw or a.restart_pico or a.zapisz or a.tylko_wyslij
                               or a.pokaz_konfiguracje or a.ustaw or a.pokaz_ustawienia):
        blad("--logi laczy sie tylko z wgrywaniem wezla (-f, --tylko-konfiguracja, --wyslij-pakiet) albo dziala samo")

    if a.przygotuj_serwer:
        przygotuj_serwer(a)
        return

    if a.downgrade not in (None, "op", "wl", "wyl"):
        blad("--downgrade przyjmuje tylko 'wl' albo 'wyl' (albo bez wartosci - zgoda na jedna operacje)")
    if a.downgrade in ("wl", "wyl"):                   # stan na stale (24 h) - samo przelaczenie
        downgrade(a)
        if not (a.z_pakietu or a.firmware or a.wyslij_pakiet or a.pico_fw):
            return
    elif a.downgrade or a.downgrade_factory:           # zgoda tylko na te operacje
        if not (a.z_pakietu or a.firmware or a.wyslij_pakiet or a.pico_fw):
            blad("--downgrade bez wartosci dziala tylko razem z operacja (--z-pakietu, -f, --pico-fw); "
                 "samo przelaczenie: --downgrade wl / --downgrade wyl")
        downgrade_na_operacje(a)

    if a.kasuj_nvs:                                    # od 1.03.e
        z_op = a.z_pakietu or a.firmware or a.wyslij_pakiet
        r = _post(a, "/nvs_kasuj", {"tryb": "wgranie" if z_op else "teraz"})
        if r.status_code != 200:
            blad(r.text)
        print("Pico: " + r.text)
        if not z_op:
            return

    if a.przywroc_kopie:                               # od 1.04.e
        pr = {k: "1" for k, w in (("wymus", a.wymus), ("pewna", a.pewna)) if w}
        r = _post(a, "/kopia_przywroc", pr or None)
        if r.status_code != 200:
            blad(r.text.replace("Odmowa: ", "").replace("Refused: ", "") + ("\n        Kopia z innego modelu plytki albo innej wersji: dodaj --wymus, jesli na pewno pasuje."
                                                    if any(x in r.text for x in ("innego modelu", "wersji", "another board model", "version")) else ""))
        print("Pico: " + r.text)
        return

    if a.pico_fw:
        aktualizuj_pico(a)
        return

    if a.logi_mail:
        mail_logi(a)
        return

    if a.usun_pakiet is not None:
        usun_pakiet(a)
        return

    if a.pakiety:
        pakiety(a)
        return

    if a.wgrane_wersje:
        wersje(a)
        return

    if a.oznacz_pewny:
        oznacz_pewny(a)
        return

    if a.odznacz_pewny:
        odznacz_pewny(a)
        return

    if a.z_pakietu:
        if a.firmware or a.config or a.wyslij_pakiet:
            blad("--z-pakietu uzywa pakietu zapisanego na Pico - bez -f / -c / --wyslij-pakiet")
        z_pakietu(a)
        return

    if a.test_zew_flash:
        test_zew_flash(a)
        return

    if a.logi is not None and not (a.firmware or a.tylko_konfiguracja or a.wyslij_pakiet):
        pobierz_logi(a)                                   # same logi; z -f itd. - logi po wgraniu (na koncu)
        return

    if a.ustaw or a.pokaz_ustawienia:
        if a.firmware or a.pico_fw or a.przygotuj_serwer or a.wyslij_pakiet or a.tylko_konfiguracja or a.restart_pico:
            blad("--ustaw / --pokaz-ustawienia uzywaj osobno")
        ustawienia_pico(a)
        if sol_dla(a.ip):
            print(f"Pico {id_dla(a.ip) or '?'}, sol hasla: {sol_dla(a.ip)}   (--pico-id ID albo --sol; sol zmienia sie przy zmianie hasla)")
        return

    if a.restart_pico:
        zapewnij_requests(a)
        try:
            r = requests.post(f"http://{a.ip}/pico_reboot", headers={"X-Auth-Token": a.token}, timeout=10)
        except requests.exceptions.RequestException as e:
            blad(f"Pico nie odpowiada: {e}")
        print(f"Pico: {r.status_code} {r.text}")
        return

    if a.wyslij_pakiet:
        if not os.path.isfile(a.wyslij_pakiet):
            blad(f"Nie ma pliku {a.wyslij_pakiet}")
        with open(a.wyslij_pakiet, "rb") as fh:
            pakiet = fh.read()
        if pakiet[:4] != b"MTPK":
            blad("To nie jest pakiet utworzony przez --zapisz")
        n = pakiet[5]
        segmenty, poz = [], 0
        print(f"Pakiet {a.wyslij_pakiet}: {len(pakiet)} B, {n} wpisow")
        opisy = {"factory": "firmware (factory)", "ota": "OTA", "littlefs": "LittleFS", "config": "konfiguracje",
                 "info": "opis pakietu"}
        for i in range(n):
            off, size, csize, dpos, md5, nm = struct.unpack_from("<IIII16s32s", pakiet, 16 + 64 * i)
            nm = nm.split(b"\0")[0].decode()
            print(f"  {nm:9s} {size:>9} B")
            segmenty.append((opisy.get(nm, nm), 0 if i == 0 else dpos, dpos + csize))
        tylko_cfg = all(sg[0] in ("konfiguracje", "opis pakietu") for sg in segmenty)
    else:
        pakiet = None
        tylko_cfg = a.tylko_konfiguracja

    if pakiet is None and sum([a.tylko_factory, a.tylko_ota, a.reset_ustawien]) > 1:
        blad("Opcje --tylko-factory, --tylko-ota i --reset-ustawien wykluczaja sie")
    aktualizacja = bool(a.firmware) and a.firmware.endswith(".bin") and not a.firmware.endswith(".factory.bin")
    if pakiet is None and a.firmware and a.firmware.endswith(".mt.json") and not a.tylko_ota:
        blad("Plik .mt.json (same metadane) mozna podac tylko z --tylko-ota")
    if pakiet is None and aktualizacja and (a.tylko_factory or a.tylko_ota or a.reset_ustawien or a.ota):
        blad("Plik firmware-*.bin to zwykla aktualizacja programu - opcje --tylko-*/--reset-ustawien/--ota\n"
             "        dotycza pliku firmware-*.factory.bin")
    if pakiet is None and (a.tylko_factory or a.reset_ustawien) and not a.config:
        blad(("--tylko-factory czysci NVS" if a.tylko_factory else "--reset-ustawien przywraca ustawienia fabryczne") +
             " - podaj plik konfiguracji: -c node.yaml (albo .cfg)")
    if pakiet is None:
        if a.ota and not os.path.isfile(a.ota):
            blad(f"Nie ma pliku OTA {a.ota}")
        if a.ota and (a.tylko_factory or a.reset_ustawien):
            print("[UWAGA] --ota nie ma znaczenia w tym trybie (OTA nie jest wgrywane)")
        if a.tylko_konfiguracja and not a.config:
            blad("--tylko-konfiguracja wymaga -c PLIK")
        if a.tylko_ota and not a.firmware:
            blad("--tylko-ota potrzebuje ukladu partycji plytki (adres OTA): podaj -f z plikiem metadanych\n"
                 "        firmware-....mt.json (albo firmware-...factory.bin, obok ktorego lezy). Firmware NIE jest wgrywane.\n"
                 "        Przyklad: --tylko-ota -f firmware-heltec-v4-2.8.3.xxx.mt.json --ota mt-esp32s3-ota.bin")
        if not a.tylko_konfiguracja and not a.firmware and not a.pokaz_konfiguracje:
            blad("Podaj -f firmware-*.factory.bin (albo --tylko-konfiguracja -c PLIK). Wszystkie opcje: -h")
        if a.config and not os.path.isfile(a.config):
            blad(f"Nie ma pliku konfiguracji {a.config}")
        if a.firmware and not a.tylko_konfiguracja and not os.path.isfile(a.firmware):
            blad(f"Nie ma pliku firmware {a.firmware}")

        # Konfiguracja wymaga protobufow meshtastic: zawsze najnowsza wersja z venv
        if a.config or requests is None:
            przygotuj_venv(a.venv, aktualizuj=not a.bez_aktualizacji, pre=a.pre)
        if requests is None and not (a.zapisz or a.pokaz_konfiguracje):
            zapewnij_requests(a)

        konfig = zbuduj_konfiguracje(a.config, pokaz=a.pokaz_konfiguracje) if a.config else None
        if a.pokaz_konfiguracje:
            return
        pakiet, segmenty = zbuduj_pakiet(None if a.tylko_konfiguracja else a.firmware, a.tylko_factory,
                                         a.tylko_ota, a.reset_ustawien, a.ota, konfig)
    elif requests is None:
        zapewnij_requests(a)

    if a.zapisz:
        with open(a.zapisz, "wb") as fh:
            fh.write(pakiet)
        print(f"Zapisano {a.zapisz}")
        return

    baza = f"http://{a.ip}"
    czekaj_na_pico(a.ip)
    sprawdz_wersje_pico(a.ip, a.token); a.token = globals().get("_TOKEN_OK", a.token)
    if a.firmware and not a.tylko_konfiguracja:
        sprawdz_downgrade_przed(a)
    if a.tylko_wyslij:                                  # od 0.97: ktore pakiety znikna (Pico zostawia tylko pakiet pewny)
        try:
            lp = requests.get(f"{baza}/pakiety", headers={"X-Auth-Token": a.token}, timeout=15).text
            usun = [w.split("|", 4)[4] for w in lp.strip().splitlines() if w.count("|") >= 4 and w.split("|")[1] != "1"]
            if usun:
                print("UWAGA: nowy pakiet zastapi na Pico pakiet(y) bez oznaczenia 'pewny':")
                for u in usun:
                    print(f"  - {u}")
                print("  Zeby zostal: Ctrl+C teraz i --oznacz-pewny 1|2 (pakiet pewny zostaje przy nowych).")
        except requests.exceptions.RequestException:
            pass
    crc_juz = ""
    try:
        crc_juz = requests.get(f"{baza}/pkg_crc", headers={"X-Auth-Token": a.token}, timeout=10).text.strip().upper()
    except requests.exceptions.RequestException:
        pass
    # chwila na ustabilizowanie Wi-Fi (np. po przelaczeniu sieci) - pierwsze polaczenie czesto sie nie udaje
    for i in range(10, 0, -1):
        print(f"\rStart wysylania za {i:2d} s (Ctrl+C = przerwij) ", end="", flush=True)
        time.sleep(1)
    print("\r" + " " * 45 + "\r", end="")
    crc = zlib.crc32(pakiet) & 0xFFFFFFFF
    tresc_nr = None                                    # od 0.66: ta sama zawartosc (obrazy + konfiguracja) juz na Pico
    if TRESC and not a.wymus:
        try:
            for l in requests.get(f"{baza}/pkg_tresc", headers={"X-Auth-Token": a.token}, timeout=10).text.split("\n"):
                c = l.split()
                if len(c) == 2 and c[1].upper() == TRESC:
                    tresc_nr = c[0]
                    break
        except requests.exceptions.RequestException:
            pass
    if tresc_nr:
        print(f"\n[1/2] Pakiet o tej samej zawartosci (obrazy i konfiguracja) jest juz na Pico jako nr {tresc_nr} - "
              f"pomijam wysylanie (--wymus wysyla mimo to).")
        if a.tylko_wyslij:
            print("Nic nie wgrywam (--tylko-wyslij). Lista: --pakiety")
            return
        a.z_pakietu = tresc_nr
        z_pakietu(a)
        return
    if crc_juz.lstrip("0") == f"{crc:08X}".lstrip("0") and not a.wymus:
        print(f"\n[1/2] Identyczny pakiet (CRC32 {crc:08X}) jest juz na Pico - pomijam wysylanie (--wymus wysyla mimo to).")
    else:
        print(f"\n[1/2] Wysylanie pakietu do {baza} (CRC32 {crc:08X})...")
        plytka = [None, None]                         # kontrola plytki na Pico jeszcze przed wysylaniem (nic nie usuwa przy odmowie)
        for l in OPIS:
            m = re.match(r"firmware: \S+ \(([^)]+)\)", l)
            if m: plytka[0] = m.group(1)
            m = re.match(r"plytka_hw: (\d+)", l)
            if m: plytka[1] = int(m.group(1))
        wyslij_kawalkami(baza, a.token, pakiet, crc, segmenty, plytka=plytka)

    if tylko_cfg:
        czas_info = "Konfiguracja trwa ok. 1 minute (z restartem wezla)."
    elif all(sg[0] in ("OTA", "opis pakietu") for sg in segmenty):
        czas_info = "Wgranie samego OTA trwa ok. 30 s (zapis, sprawdzenie, restart wezla)."
    elif any(sg[0] == "firmware (aktualizacja)" for sg in segmenty):
        czas_info = "Aktualizacja programu trwa ok. 1 minute (zapis, sprawdzenie, restart wezla)."
    else:
        czas_info = UWAGA_CZAS
    if a.tylko_wyslij:
        gdzie = PAKIET_MIEJSCE.split(" (")[0] if PAKIET_MIEJSCE else ""
        print(f"Pakiet zapisany na Pico{' (' + gdzie + ')' if gdzie else ''}. Flashowanie mozna uruchomic przyciskiem na stronie.")
        print(czas_info)
        return

    print("\n[2/2] " + ("Wysylanie konfiguracji do wezla..." if tylko_cfg else "Flashowanie ESP32-S3..."))
    print("      " + czas_info.replace("\n", "\n      "))
    if a.inna_plytka:
        r = requests.post(f"{baza}/plytka_zgoda", params={"cel": a.inna_plytka.strip().lower()}, timeout=15,
                          headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
        if r.status_code != 200:
            blad(f"Zgoda na inna plytke odrzucona ({r.status_code}): {r.text}")
        print("      " + r.text)
    r = requests.post(f"{baza}/fw_flash", timeout=30,
                      headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
    if r.status_code != 200:
        blad(f"Nie mozna uruchomic flashowania ({r.status_code}): {r.text}")

    sledz_wgrywanie(a, baza)


def sledz_wgrywanie(a, baza):
    """Sledzi wgrywanie na Pico (/fw_status) do konca; przy bledzie konczy skrypt."""
    ostatni = ""
    t0 = time.time()
    cisza_od = None                                     # od kiedy Pico nie odpowiada
    po_restarcie = None                                 # od kiedy Pico wrocilo po restarcie
    while time.time() - t0 < 20 * 60:
        time.sleep(2)
        try:
            r = requests.get(f"{baza}/fw_status", headers={"X-Auth-Token": a.token}, timeout=10)
        except requests.exceptions.RequestException:
            if cisza_od is None:
                cisza_od = time.time()
                print("      (Pico nie odpowiada - restart albo zanik zasilania? czekam do 5 min; "
                      "Pico samo wznowi przerwany etap)")
            elif time.time() - cisza_od > 300:
                blad("Pico nie odpowiada od 5 min. Sprawdz zasilanie i siec; po powrocie Pico samo wznowi przerwany etap "
                     "(do 3 prob) - postep widac na stronie Pico i w raporcie LoRa.")
            continue
        if cisza_od is not None:
            print(f"      (Pico znow odpowiada po {time.time() - cisza_od:.0f} s)")
            cisza_od = None
        if r.status_code == 401:                         # sesje sa w RAM Pico - po restarcie trzeba sie zalogowac
            print("      Pico zrestartowalo sie (sesja wygasla) - loguje ponownie i sledze wznowienie...")
            po_restarcie = time.time()
            zaloguj_ponownie(a, "Pico zrestartowalo sie w trakcie - zaloguj sie, zeby sledzic wznowienie:")
            continue
        stan = r.text.strip()
        if stan.startswith("TRWA|"):
            po_restarcie = None
        elif stan.startswith("BRAK|") and po_restarcie and time.time() - po_restarcie > 90:
            blad("Pico po restarcie nie wznowilo flashowania (brak wpisu w dzienniku etapow albo brak pakietu). "
                 "Sprawdz 'Zdarzenia Pico' na stronie i uruchom wgrywanie ponownie.")
        if stan != ostatni:
            czesci = stan.split("|", 2)
            if len(czesci) == 3:
                print(f"      [{czesci[1]:>3}%] {czesci[2]}")
            ostatni = stan
        if stan.startswith("OK|"):
            print(f"\n[SUKCES] {czesci[2] if len(czesci) == 3 else 'Zakonczone'} ({time.time() - t0:.0f} s).")
            if a.logi is not None:
                print("\nCzekam 30 s na logi startu wezla, potem pobieram logi...")
                time.sleep(30)
                pobierz_logi(a)
            else:
                print(f"Logi startu: {baza}/  (przycisk 'Pobierz log' albo opcja --logi)")
            return
        if stan.startswith("BLAD|"):
            if a.logi is not None:
                print("\nPobieram logi do diagnozy...")
                pobierz_logi(a)
            if "konfiguracji" in stan:
                blad("Firmware wgrany poprawnie, ale KONFIGURACJA nie przeszla.\n"
                     "        Mozna ja powtorzyc przyciskiem 'Wgraj konfiguracje' na stronie albo:\n"
                     "        --wyslij-pakiet / --tylko-konfiguracja -c PLIK. Szczegoly w logu Pico.")
            blad("Flashowanie nie powiodlo sie. Szczegoly w logu Pico (Pobierz log).")
    if a.logi is not None:
        pobierz_logi(a)
    blad("Przekroczony czas oczekiwania na zakonczenie flashowania.")


def _post(a, sciezka, params=None, timeout=20):
    try:
        if requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10).status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
        from urllib.parse import urlencode                 # parametry w adresie przed podpisem (podpis obejmuje adres)
        return requests.post(f"http://{a.ip}{sciezka}" + ("?" + urlencode(params) if params else ""), timeout=timeout,
                             headers={"X-Auth-Token": a.token, "X-Time": time.strftime("%Y-%m-%d %H:%M")})
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")


def pakiety(a):
    """Lista pakietow na Pico (najwyzej dwa: ostatni i starszy, jeden moze byc pewny)."""
    try:
        r = requests.get(f"http://{a.ip}/pakiety", headers={"X-Auth-Token": a.token}, timeout=15)
        if r.status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
            r = requests.get(f"http://{a.ip}/pakiety", headers={"X-Auth-Token": a.token}, timeout=15)
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    if r.status_code != 200:
        blad(f"Pico ({r.status_code}): {r.text}")
    wiersze = [l.split("|", 4) for l in r.text.strip().splitlines() if l.count("|") >= 4]
    if not wiersze:
        print("Na Pico nie ma pakietu.")
        return
    print("Pakiety na Pico:")
    for w in wiersze:
        print(f"  {w[0]}. {w[4]}")
    print("Wybor: --z-pakietu 1|2|ostatni|pewny, oznaczenie: --oznacz-pewny 1|2|ostatni")


def wersje(a):
    """Wersje: Pico, firmware zgloszony przez wezel, pakiet na Pico i historia wgran (to samo co przycisk na stronie)."""
    try:
        r = requests.get(f"http://{a.ip}/info", headers={"X-Auth-Token": a.token}, timeout=15)
        if r.status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
            r = requests.get(f"http://{a.ip}/info", headers={"X-Auth-Token": a.token}, timeout=15)
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    if r.status_code != 200:
        blad(f"Pico ({r.status_code}): {r.text}")
    print(r.text.strip())


def oznacz_pewny(a):
    r = _post(a, "/pakiet_akcja", {"kt": a.oznacz_pewny, "co": "pewny", **({"wymus": "1"} if a.wymus else {})})
    if r.status_code == 428:
        blad(r.text.replace("Odmowa: ", "").replace("Refused: ", "") + "\n        Jesli ten pakiet dziala na wezle, dodaj --wymus "
             "(Pico sprawdzi wersje i plytke wezla).")
    if r.status_code != 200:
        blad(r.text)
    print(r.text)


def downgrade(a, cel=None):
    """Ustawia downgrade na Pico na cel ('wl'/'wyl'); przelacznik po stronie Pico, wiec najpierw stan.
    Zwraca stan sprzed zmiany (True = byl wlaczony)."""
    cel = cel or a.downgrade
    try:
        st = requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10)
        if st.status_code == 401:
            a.token = zapytaj_token(a.ip, "Sesja wygasla - zaloguj sie ponownie:")
            st = requests.get(f"http://{a.ip}/status", headers={"X-Auth-Token": a.token}, timeout=10)
    except requests.exceptions.RequestException as e:
        blad(f"Brak polaczenia z Pico: {e}")
    jest = "| downgrade " in st.text
    if jest == (cel == "wl"):
        if a.downgrade in ("wl", "wyl"):
            print("Downgrade juz " + ("wlaczony" if jest else "wylaczony") + ".")
        return jest
    r = _post(a, "/downgrade")
    if r.status_code != 200:
        blad(r.text)
    print("Pico: " + r.text)
    return jest


def downgrade_na_operacje(a):
    """--downgrade / --downgrade-factory bez wartosci: zgoda tylko na te operacje (po niej downgrade wylaczony)."""
    import atexit
    tryb_cz = a.update or a.tylko_ota or a.tylko_konfiguracja
    pelna = ((a.z_pakietu and not tryb_cz) or
             (a.firmware and a.firmware.lower().endswith(".factory.bin") and not a.tylko_ota) or a.wyslij_pakiet)
    if pelna and not a.pico_fw and not a.downgrade_factory:
        blad("Pelna instalacja (factory, kasowanie calego flasha) starszej wersji wymaga --downgrade-factory.\n"
             "        Sam program bez ustawien, OTA i kasowania: --downgrade --update")
    byl = downgrade(a, "wl")
    if not byl:
        atexit.register(lambda: downgrade(a, "wyl"))      # po operacji (takze po bledzie) z powrotem wylaczony


def odznacz_pewny(a):
    r = _post(a, "/pakiet_akcja", {"kt": a.odznacz_pewny, "co": "odznacz"})
    if r.status_code != 200:
        blad(r.text)
    print(r.text)


def z_pakietu(a):
    co = "ota" if a.tylko_ota else "cfg" if a.tylko_konfiguracja else "update" if a.update else "wgraj"
    r = _post(a, "/pakiet_akcja", {"kt": a.z_pakietu, "co": co})
    if r.status_code != 200:
        blad(r.text)
    print(r.text)
    print("\n[2/2] " + {"cfg": "Wysylanie konfiguracji do wezla...", "ota": "Wgrywanie samego OTA...",
                         "update": "Aktualizacja samego programu (bez kasowania, ustawienia zostaja)...",
                         "wgraj": "Flashowanie ESP32-S3..."}[co])
    if co == "wgraj":
        print("      " + UWAGA_CZAS.replace("\n", "\n      "))
    sledz_wgrywanie(a, f"http://{a.ip}")


if __name__ == "__main__":
    main()
