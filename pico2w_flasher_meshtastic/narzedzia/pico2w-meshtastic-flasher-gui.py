#!/usr/bin/env python3
"""
pico2w-meshtastic-flasher-gui.py - okienkowa nakladka na wyslij_firmware.py
Projekt: https://github.com/rpce/pico2w-meshtastic-flasher
Pomyslodawca projektu: Rafal Cichosz (rpc)

Uruchomienie: polozyc obok wyslij_firmware.py.
  Windows: dwuklik albo  py pico2w-meshtastic-flasher-gui.py
  Linux:   python3 pico2w-meshtastic-flasher-gui.py   (Debian/Ubuntu: sudo apt install python3-tk python3-venv)

GUI nie ma wlasnej logiki wysylania: uruchamia wyslij_firmware.py jako osobny proces i pokazuje jego wynik.

Jak dziala haslo i pytania skryptu (bez zmian w wyslij_firmware.py, wiec z kazda jego wersja):
  proces potomny to ten sam plik z argumentem --proces. Podmienia on getpass() i input() na pytanie do okna,
  po czym wykonuje wyslij_firmware.py. Haslo idzie potokiem (stdin) - nie ma go w linii polecen, w zmiennych
  srodowiskowych, w pliku ani w oknie wyniku. Gdy skrypt uruchamia sam siebie ponownie (srodowisko venv,
  skrypt pobrany z Pico), nakladka uruchamia sie razem z nim.
"""
import json
import os
import sys

WERSJA_GUI = "0.9"
SKRYPT = "wyslij_firmware.py"
ENV_ZNAK = "WF_GUI_ZNAK"            # losowy poczatek linii z pytaniem (tekst z Pico nie moze udawac pytania o haslo)
ENV_STAN = "WF_GUI_STAN"            # adres Pico: po udanej operacji odczytac jeszcze raz tablice stanu
ENV_STOP = "WF_GUI_STOP"            # plik, ktorego pojawienie sie oznacza "Przerwij"


# =============================================================================
# PROCES POTOMNY: pico2w-meshtastic-flasher-gui.py --proces <wyslij_firmware.py> [przelaczniki]
# =============================================================================
def proces_potomny(skrypt, argumenty):
    import builtins
    import getpass
    import signal
    import subprocess
    import threading
    import time
    import types

    znak, plik_stop = os.environ.get(ENV_ZNAK, ""), os.environ.get(ENV_STOP, "")
    skrypt = os.path.abspath(skrypt)
    wejscie = sys.stdin
    stan = {"przekazane": False}    # True = pracuje juz kolejna kopia skryptu, ta tylko na nia czeka

    def zapytaj(typ, tekst):
        sys.stdout.flush()
        sys.stdout.write("\r" + znak + json.dumps({"typ": typ, "tekst": str(tekst)}) + "\n")
        sys.stdout.flush()
        linia = wejscie.buffer.readline()
        if not linia:
            raise EOFError("okno GUI zamkniete")
        return linia.decode("utf-8").rstrip("\r\n")

    class Wejscie:                  # skrypt sprawdza isatty(), zanim o cokolwiek zapyta
        def isatty(self):
            return True

        def __getattr__(self, n):
            return getattr(wejscie, n)

    sys.stdin = Wejscie()
    getpass.getpass = lambda prompt="Haslo: ", stream=None: zapytaj("haslo", prompt)
    builtins.input = lambda prompt="": zapytaj("pytanie", prompt)

    def przez_gui(cmd):             # [python, skrypt, ...] -> [python, pico2w-meshtastic-flasher-gui.py, --proces, skrypt, ...]
        if isinstance(cmd, (list, tuple)) and len(cmd) > 1 and os.path.abspath(str(cmd[1])) == skrypt:
            return [cmd[0], os.path.abspath(__file__), "--proces", skrypt] + list(cmd[2:])
        return None

    call_org = subprocess.call

    def call(cmd, *a, **k):
        nowe = przez_gui(cmd)
        if nowe is None:
            return call_org(cmd, *a, **k)
        stan["przekazane"] = True
        try:
            return call_org(nowe, *a, **k)
        finally:
            stan["przekazane"] = False
    subprocess.call = call

    execve_org = os.execve
    os.execve = lambda p, argv, env: execve_org(p, przez_gui(argv) or argv, env)

    def pilnuj_stop():
        while True:
            time.sleep(0.3)
            if not stan["przekazane"] and os.path.exists(plik_stop):
                if os.name == "nt":             # jak Ctrl+C w konsoli; budzi tez skrypt czekajacy w sleep()
                    signal.raise_signal(signal.SIGINT)
                else:
                    signal.pthread_kill(threading.main_thread().ident, signal.SIGINT)
                return
    signal.signal(signal.SIGINT, signal.default_int_handler)
    if plik_stop:
        threading.Thread(target=pilnuj_stop, daemon=True).start()

    # Tablica stanu: kazda odpowiedz /status, o ktora prosi skrypt, trafia tez do okna (linie "@T", te same co kafelki strony)
    try:
        import requests
        zadanie_org = requests.Session.request

        def zadanie(self, method, url, **k):
            odp = zadanie_org(self, method, url, **k)
            try:
                if odp.status_code == 200 and str(url).split("?")[0].endswith("/status"):
                    kafelki = [x for x in odp.text.split("\n") if x.startswith("@T\t")]
                    sys.stdout.flush()
                    sys.stdout.write("\r" + znak + json.dumps(
                        {"typ": "stan", "tekst": "\n".join(kafelki), "nazwa": nazwa_wezla(odp.text)}) + "\n")
                    sys.stdout.flush()
            except Exception:
                pass
            return odp
        requests.Session.request = zadanie
    except ImportError:
        pass                        # skrypt i tak przejdzie zaraz do swojego venv, gdzie requests jest

    def odswiez_stan(m):
        """Po operacji: aktualny stan Pico (np. --wgrane-wersje samo o niego nie pyta). Bez ponawiania, blad nic nie psuje."""
        ip = os.environ.get(ENV_STAN)
        try:
            sid = m.sesja_dla(ip) if ip else None
            if sid:
                (getattr(m, "_get_bez_ponawiania", None) or m.requests.get)(
                    f"http://{ip}/status", headers={"X-Auth-Token": sid}, timeout=5)
        except Exception:
            pass

    sys.argv = [skrypt] + argumenty
    modul = types.ModuleType("__main__")
    modul.__file__ = skrypt
    sys.modules["__main__"] = modul
    with open(skrypt, "rb") as fh:
        kod = compile(fh.read(), skrypt, "exec")
    try:
        exec(kod, modul.__dict__)
        odswiez_stan(modul)
    except KeyboardInterrupt:
        print("\n[UWAGA] Przerwane przez użytkownika.", flush=True)
        sys.exit(130)
    except EOFError:
        sys.exit(1)


# =============================================================================
# WYNIK SKRYPTU -> linie (z obsluga \r, czyli linii nadpisywanych)
# =============================================================================
class Strumien:
    """Zamienia tekst z procesu na zdarzenia: ('linia', tekst) gotowa, ('biezaca', tekst) nadpisywana, ('pytanie', dict)."""

    def __init__(self, znak):
        self.znak, self.linia, self.cr = znak, "", False

    def dodaj(self, tekst):
        zd = []
        for c in tekst:
            if self.cr:
                self.cr = False
                if c != "\n":                   # samo \r = nadpisanie linii; \r\n = zwykly koniec linii (Windows)
                    self.linia = ""
            if c == "\r":
                self.cr = True
            elif c == "\n":
                if self.linia.startswith(self.znak):
                    zd.append(("pytanie", json.loads(self.linia[len(self.znak):])))
                else:
                    zd.append(("linia", self.linia))
                self.linia = ""
            else:
                self.linia += c
        if not self.linia.startswith(self.znak):
            zd.append(("biezaca", self.linia))
        return zd


def procent(linia):
    """Postep z linii skryptu: 'Wysylam ...: ###  45%', '[ 45%] etap' albo '[###...] 45%  840/1872 KB'."""
    import re
    m = re.search(r"(?:^\s*\[\s*|[#:\]]\s*)(\d{1,3})%", linia)
    return min(100, int(m.group(1))) if m else None


def nazwa_wezla(status):
    """Nazwa wezla z /status: '... | dluga nazwa (krotka) | plytka ...'; "" gdy jej tam nie ma (wtedy wpisuje ja czlowiek)."""
    import re
    m = re.search(r"\|\s*([^|\n]{1,60} \([^|()\n]{1,12}\))\s*\|\s*plytka ", status)
    return re.sub(r"[\x00-\x1f]", "", m.group(1)).strip() if m else ""


KAFELKI = {"W": "Węzeł", "S": "Sieć", "P": "Pico", "M": "Pamięć", "O": "Ochrona", "Z": "Zagrożenia"}


def kafelki_stanu(tekst):
    """Linie '@T<tab>litera<tab>poziom<tab>tresc' -> [(nazwa, poziom, [(linia, poziom linii)])]; poziom 0 dobrze, 1 uwaga, 2 awaria, 3 szary."""
    import re
    wyn = []
    for x in tekst.split("\n"):
        k = x.split("\t")
        if len(k) < 4 or k[0] != "@T":
            continue
        linie = []
        for c in k[3].split(" | "):
            pozn = [int(n) for n in re.findall(r"\x01([0-3])", c) if n in "12"]
            c = re.sub(r"\x01[0-3][^\x03]*\x03([^\x02]*)\x02", r"\1", c)
            linie.append((re.sub(r"[\x00-\x1f]", "", c).strip(), max(pozn, default=0)))
        wyn.append((KAFELKI.get(k[1], k[1]), min(int(k[2]), 3) if k[2].isdigit() else 0, linie))
    return wyn


def bez_kratek(linia):
    """Pasek z '#' pokazuje Progressbar - w tekscie zostaje opis i procent."""
    import re
    return re.sub(r":\s*#*\s*(\d{1,3}%)", r": \1", linia) if "Wysylam " in linia else linia


def przyciski_pytania(tekst):
    """Pytanie skryptu -> [(napis, odpowiedz)]; None = trzeba wpisac tekst."""
    import re
    if re.search(r"\[t/n\]", tekst, re.I):
        return [("Tak", "t"), ("Nie", "n")]
    if "Enter" in tekst:
        opcje = re.findall(r"\b(\w) = ([^,)]+)", tekst)
        return [("Dalej", "")] + [(o.strip().capitalize(), k) for k, o in opcje]
    return None


# Przelaczniki znane tej wersji GUI (skrypt 1.08) - przyciskiem albo swiadomie zostawione zakladce "Inne".
# Przelacznik skryptu spoza listy = nowy: GUI wypisuje go przy starcie. Po obsluzeniu nowego dopisac go tutaj.
ZNANE = set("""
    --bez-aktualizacji --bez-kolorow -c --config --downgrade --downgrade-factory -f --firmware --full-logi -h --help
    --inna-plytka --ip --kasuj-nvs --logi --logi-mail --no-update --no_update --odznacz-pewny --ota --oznacz-pewny
    --pakiety --pewna --pico-fw --pico-id --pokaz-konfiguracje --pokaz-pin --pokaz-ustawienia --pre
    --przygotuj-serwer --przyklady --przywroc-kopie --reset-ustawien --restart-pico --sol --test-zew-flash --token
    --tylko-factory --tylko-konfiguracja --tylko-ota --tylko-wyslij --update --ustaw --usun-pakiet --venv --version
    --wgrane-wersje --wymus --wyslij-pakiet --z-pakietu --zapisz
""".split())


def opcje_skryptu(tresc):
    """Przelaczniki ze zrodla skryptu (wywolania add_argument): [([nazwy], opis)]; None = nie da sie odczytac."""
    import ast
    try:
        drzewo = ast.parse(tresc)
    except (SyntaxError, ValueError):
        return None
    wyn = []
    for w in ast.walk(drzewo):
        if isinstance(w, ast.Call) and getattr(w.func, "attr", "") == "add_argument":
            nazwy = [x.value for x in w.args if isinstance(x, ast.Constant) and str(x.value).startswith("-")]
            opis = next((k.value.value for k in w.keywords if k.arg == "help" and isinstance(k.value, ast.Constant)), "")
            if nazwy:
                wyn.append((nazwy, opis))
    return wyn or None


ZAKAZANE = "Hasła nie podaje się w przełącznikach - byłoby widoczne na liście procesów."


def sprawdz_przelaczniki(lista):
    """Komunikat bledu dla recznie wpisanych przelacznikow albo None."""
    for i, x in enumerate(lista):
        if x == "--token" or x.startswith("--token="):
            return ZAKAZANE + "\nUżyj pola hasła u góry okna."
        w = x.split("=", 1)[1] if x.startswith("--ustaw=") else (lista[i + 1] if x == "--ustaw" and i + 1 < len(lista) else "")
        klucz = w.replace(":", "=").split("=", 1)[0].strip().upper()
        if klucz.endswith("_PWD") or klucz.endswith("HASLO"):
            return ZAKAZANE + f"\n{klucz} ustaw na stronie Pico (Ustawienia)."
    return None


# =============================================================================
# OKNO
# =============================================================================
TRYBY = {   # tryb: (opis, firmware, konfiguracja, ota)  -  True = wymagane, None = opcjonalne, False = nieuzywane
    "update": ("Aktualizacja programu - bez kasowania  (firmware-*.bin)", True, None, False),
    "pelna": ("Pełna instalacja - kasuje cały flash węzła  (firmware-*.factory.bin)", True, None, None),
    "cfg": ("Sama konfiguracja  (.yaml / .cfg)", False, True, False),
    "ota": ("Samo OTA  (firmware-*.mt.json albo *.factory.bin)", True, False, None),
}


PLIKI = {    # co pokazac na listach plikow z wybranego folderu
    "update": r"firmware-(?!.*\.factory\.bin$).*\.bin", "pelna": r"firmware-.*\.factory\.bin", "ota": r"firmware-.*\.mt\.json",
    "fw": r"firmware-.*\.bin", "cfg": r".*\.(yaml|yml|cfg)", "plik_ota": r"(?!firmware-|littlefs-).*ota.*\.bin",
}


def pliki_z_folderu(folder, rodzaj):
    import re
    try:
        return sorted((n for n in os.listdir(folder) if re.fullmatch(PLIKI[rodzaj], n, re.I) and
                       os.path.isfile(os.path.join(folder, n))), key=str.lower) if folder and rodzaj in PLIKI else []
    except OSError:
        return []


def dopasuj_plik(obecny, lista):
    """Nazwa z listy: obecna, to samo wydanie w innym rodzaju (.bin / .factory.bin / .mt.json) albo jedyna mozliwa."""
    import re

    def rdzen(n):
        return re.sub(r"(\.factory\.bin|\.mt\.json|\.bin)$", "", n, flags=re.I)
    if os.path.isabs(obecny) or obecny in lista:
        return obecny
    ten_sam = [n for n in lista if obecny and rdzen(n) == rdzen(obecny)]
    return ten_sam[0] if ten_sam else lista[0] if len(lista) == 1 else ""


def adres_mtnod(url):
    """Adres folderu na serwerze albo samego mtnod.txt -> pelny adres mtnod.txt; None = niepoprawny."""
    import re
    url = url.strip()
    if not re.fullmatch(r"https?://[^\s/]+(/\S*)?", url):
        return None
    return url if url.endswith("/mtnod.txt") else url.rstrip("/") + "/mtnod.txt"


def pliki_wydania(tryb, fw, ota):
    """Pliki, ktore skrypt sam bierze z folderu firmware: [(nazwa, jest, wymagany)]. Bez .mt.json skrypt nie zna adresow partycji."""
    import re
    if tryb == "cfg" or not fw:
        return []
    kat, n = os.path.split(fw)
    prog = re.sub(r"(\.factory\.bin|\.mt\.json|\.bin)$", "", n, flags=re.I)
    lista = [(prog + ".mt.json", True)]
    if tryb != "update" and not ota:
        lista.append(("mt-esp32s3-ota.bin", True))
    if tryb == "pelna":
        lista += [("littlefs-" + prog[len("firmware-"):] + ".bin", True), (prog + ".bin", False)]
    return [(x, os.path.isfile(os.path.join(kat, x)), w) for x, w in lista]


def ma_zaszyfrowana_konfiguracje(plik):
    """Czy pakiet .mtpk ma konfiguracje zaszyfrowana piaskiem: naglowek 16 B, wpisy po 64 B, wpis zaczyna sie offsetem 0xFFFFFFFD."""
    import struct
    try:
        with open(plik, "rb") as fh:
            d = fh.read(16 + 64 * 255)
        return d[:4] == b"MTPK" and any(struct.unpack_from("<I", d, 16 + 64 * i)[0] == 0xFFFFFFFD for i in range(d[5]))
    except (OSError, struct.error, IndexError):
        return False


LOGI = (("Log węzła", ("pico_log_wezla.txt", "pico_log_wezla_nowe.txt")), ("Zdarzenia Pico", ("pico_zdarzenia.txt",)),
        ("Starty węzła", ("pico_starty_wezla.txt",)))


def tekst_logu(plik):
    """Log do wyswietlenia: sam tekst, bez kodow kolorow i znakow sterujacych."""
    import re
    with open(plik, "rb") as fh:
        t = fh.read().decode("utf-8", "replace")
    t = re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", t).replace("\r\n", "\n").replace("\r", "\n")
    return re.sub(r"[\x00-\x08\x0b-\x1f]", "", t)


def polecenie_wezla(tryb, fw, cfg, ota):
    """Przelaczniki dla trybu; ValueError z komunikatem, gdy pliki nie pasuja do trybu (rodzaj wgrania wynika z pliku!)."""
    _, w_fw, w_cfg, w_ota = TRYBY[tryb]
    for wym, plik, opis in ((w_fw, fw, "plik firmware"), (w_cfg, cfg, "plik konfiguracji"), (w_ota, ota, "plik OTA")):
        if wym and not plik:
            raise ValueError(f"Wybierz {opis}.")
        if wym is not False and plik and not os.path.isfile(plik):
            raise ValueError(f"Nie ma pliku:\n{plik}")
    n = os.path.basename(fw).lower() if w_fw else ""
    if tryb == "update" and (not n.endswith(".bin") or n.endswith(".factory.bin")):
        raise ValueError("Do aktualizacji potrzebny jest firmware-*.bin.\nPlik *.factory.bin skasowałby cały flash węzła - "
                         "jeśli o to chodzi, wybierz pełną instalację.")
    if tryb == "pelna" and not n.endswith(".factory.bin"):
        raise ValueError("Pełna instalacja wymaga pliku firmware-*.factory.bin.")
    if tryb == "ota" and not n.endswith((".mt.json", ".factory.bin")):
        raise ValueError("Samo OTA wymaga pliku firmware-*.mt.json (albo *.factory.bin, obok którego leży .mt.json).")
    arg = {"cfg": ["--tylko-konfiguracja"], "ota": ["--tylko-ota"]}.get(tryb, [])
    if w_fw:
        arg += ["-f", fw]
    if w_cfg is not False and cfg:
        arg += ["-c", cfg]
    if w_ota is not False and ota:
        arg += ["--ota", ota]
    return arg


def komunikat_startowy(tekst):
    """Blad, zanim powstanie okno (np. brak tkinter)."""
    if os.name == "nt":
        import ctypes
        ctypes.windll.user32.MessageBoxW(0, tekst, "pico2w-meshtastic-flasher", 0x10)
    else:
        print(tekst, file=sys.stderr)
    sys.exit(1)


def okno():
    try:
        import tkinter as tk
        from tkinter import filedialog, messagebox, ttk
    except ImportError:
        komunikat_startowy("Brak biblioteki tkinter.\n" + (
            "Zainstaluj Pythona z python.org z zaznaczoną opcją 'tcl/tk and IDLE'." if os.name == "nt" else
            "Debian/Ubuntu/Raspberry Pi OS:  sudo apt install python3-tk\nFedora:  sudo dnf install python3-tkinter\n"
            "Arch:  sudo pacman -S tk"))
    import codecs
    import queue
    import re
    import secrets
    import shlex
    import shutil
    import signal
    import subprocess
    import tempfile
    import threading
    import time

    KATALOG = os.path.dirname(os.path.abspath(__file__))
    DOM = os.path.normpath(os.path.expanduser("~"))
    DOM_ZNAK = "%USERPROFILE%" if os.name == "nt" else "~"
    DANE = os.path.join(KATALOG, ".pico_meshtastic_env")            # ten sam folder, co srodowisko skryptu
    PLIK_UST = os.path.join(DANE, "gui.json")                       # ostatni adres i foldery - nigdy haslo
    BEZ_OKNA = {"creationflags": 0x08000000} if os.name == "nt" else {}

    def wczytaj_json(plik):
        try:
            with open(plik, "r", encoding="utf-8") as fh:
                d = json.load(fh)
            return d if isinstance(d, dict) else {}
        except Exception:
            return {}

    def znane_adresy(ostatni):
        d = wczytaj_json(os.path.join(DANE, "pico_sesje.json"))     # tylko adresy; kluczy sesji GUI nie uzywa
        ip = [ostatni] + [k for k in d if not k.startswith("_")]
        ip += list(d["_ip"]) if isinstance(d.get("_ip"), dict) else []
        return [x for x in dict.fromkeys(ip + ["pico-flasher.local", "192.168.4.1"]) if x]

    def sesje(co):
        """Slownik z pliku skryptu: '_sol' = ID Pico -> sol hasla, '_ip' = adres -> ID."""
        w = wczytaj_json(os.path.join(DANE, "pico_sesje.json")).get(co)
        return w if isinstance(w, dict) else {}

    def python_konsolowy():
        """GUI dziala w pythonw.exe (bez konsoli), a skrypt potrzebuje zwyklego python.exe."""
        p = sys.executable
        if os.name == "nt" and os.path.basename(p).lower() == "pythonw.exe":
            k = os.path.join(os.path.dirname(p), "python.exe")
            return k if os.path.isfile(k) else p
        return p

    class Okno:
        Z_SIECI = "Pico z adresu u góry"

        def __init__(self, root):
            self.root = root
            self.proc = None
            self.kolejka = queue.Queue()
            self.haslo_zle = False
            self.haslo_pewne = None             # haslo potwierdzone logowaniem albo powtorzeniem (tylko w pamieci)
            self.haslo_ost = None
            self.lora = None                    # {"piasek", "typy"} z ostatniego --przygotuj-serwer
            self.w_lora = None
            self.pytanie_okno = None
            self.przerywam = False
            self.kolor = None                   # kolor ostatniego znacznika (dla linii ciagu dalszego)
            self.po = None                      # co zrobic po udanym zakonczeniu
            self.tmp = None
            self.ust = wczytaj_json(PLIK_UST)
            self.trwa = False
            self.opcje = None                   # przelaczniki obecnego skryptu (None = nieznane, nic nie wyszarzac)
            self.zgloszone = None               # ostatnio wypisane roznice GUI - skrypt
            self.wymaga = {}                    # przycisk / pole -> przelacznik skryptu, bez ktorego nie dziala
            self.skrypt = os.path.join(KATALOG, SKRYPT)
            root.title(f"pico2w-meshtastic-flasher - GUI {WERSJA_GUI}")
            root.protocol("WM_DELETE_WINDOW", self.zamknij)
            self.buduj()
            root.update_idletasks()
            root.minsize(max(760, root.winfo_reqwidth()), 700)     # wezsze okno zaslanialoby pole hasla
            self.przywroc_okno()
            self.sprawdz_skrypt()
            self.praca(False)
            self.dobierz()
            root.after(50, self.odbieraj)

        # ---- budowa okna ----
        def buduj(self):
            r = self.root
            g = ttk.Frame(r, padding=(10, 10, 10, 4))
            g.pack(fill="x")
            g.columnconfigure(3, weight=1)
            ttk.Label(g, text="Adres Pico:").grid(row=0, column=0, sticky="w")
            adresy = znane_adresy(self.ust.get("ip"))
            self.ip = tk.StringVar(value=adresy[0])
            self.pole_ip = ttk.Combobox(g, textvariable=self.ip, width=22)
            self.pole_ip.config(postcommand=lambda: self.pole_ip.config(values=[
                f"{x}   {self.nazwa(sesje('_ip').get(x))}".strip() for x in znane_adresy(self.ust.get("ip"))]))
            self.pole_ip.bind("<<ComboboxSelected>>", lambda e: self.ip.set(self.ip.get().split()[0]))
            self.pole_ip.grid(row=0, column=1, padx=(4, 12))
            ttk.Label(g, text="Hasło strony:").grid(row=0, column=2)
            self.haslo = tk.StringVar()
            self.pole_h = ttk.Entry(g, textvariable=self.haslo, show="*")
            self.pole_h.grid(row=0, column=3, sticky="ew", padx=4)
            self.pole_h.bind("<Return>", lambda e: self.sprawdz())
            self.oko(g, self.pole_h).grid(row=0, column=4, padx=(0, 8))
            self.b_spr = ttk.Button(g, text="Zaloguj / sprawdź", command=self.sprawdz)
            self.b_spr.grid(row=0, column=5)
            self.wymaga[self.b_spr] = "--wgrane-wersje"
            self.b_wyl = ttk.Button(g, text="Wyloguj", width=9, command=self.wyloguj)
            self.b_wyl.grid(row=0, column=6, padx=(6, 0))
            ttk.Label(g, foreground="#666", text="Hasło jest tylko w pamięci tego okna. Po zalogowaniu skrypt pamięta sesję "
                      "(30 min od ostatniego użycia).").grid(row=1, column=0, columnspan=7, sticky="w", pady=(3, 0))

            # tablica stanu po prawej, jak na stronie Pico
            self.tablica = tk.Frame(r, bg="#111111", width=190)
            self.tablica.pack(side="right", fill="y", padx=(0, 10), pady=(6, 10))
            self.tablica.pack_propagate(False)
            self.pokaz_stan("")

            self.karty = ttk.Notebook(r)
            self.karty.pack(fill="x", padx=10, pady=6)
            self.b_start = [self.b_spr, self.b_wyl]
            self.pico = tk.StringVar()
            self.s_cel, self.s_url, self.s_adr = tk.StringVar(), tk.StringVar(), tk.StringVar()
            self.s_id, self.s_sol, self.profil = tk.StringVar(), tk.StringVar(), None
            self.s_kto, self.s_naz = tk.StringVar(value=self.Z_SIECI), tk.StringVar()
            for z in ("<<ComboboxSelected>>", "<FocusOut>", "<Return>"):
                self.pole_ip.bind(z, lambda ev: self.profil_wczytaj(), add="+")
            self.profil_wczytaj()
            self.karta_wezel()
            self.karta_pico()
            self.karta_logi()
            self.karta_inne()

            d = ttk.Frame(r, padding=(10, 0, 10, 10))
            d.pack(fill="both", expand=True)
            p = ttk.Frame(d)
            p.pack(side="bottom", fill="x", pady=(6, 0))
            # tk.Button, nie ttk: na Windows przyciski ttk nie maja koloru tla
            self.b_stop = tk.Button(p, text="Przerwij (Ctrl+C)", command=self.przerwij, relief="flat", padx=12, pady=3, fg="white",
                                    activebackground="#e74c3c", activeforeground="white", disabledforeground="#999999")
            self.b_stop.pack(side="left", padx=(0, 10))
            r.bind_all("<Control-c>", self.ctrl_c, add="+")
            ttk.Button(p, text="Wyczyść", command=self.wyczysc).pack(side="right")
            self.pasek = ttk.Progressbar(p, maximum=100, length=220)
            self.pasek.pack(side="left")
            self.stan = ttk.Label(p, text="Gotowy")
            self.stan.pack(side="left", padx=8)
            ram = ttk.Frame(d)
            ram.pack(fill="both", expand=True)
            prz = ttk.Scrollbar(ram)
            prz.pack(side="right", fill="y")
            self.t = tk.Text(ram, height=16, wrap="word", state="disabled", bg="#1e1e1e", fg="#dddddd",
                             font=("Consolas", 10) if os.name == "nt" else "TkFixedFont", yscrollcommand=prz.set)
            self.t.pack(side="left", fill="both", expand=True)
            # okno wyniku idzie za najnowsza linia, dopoki czlowiek nie przewinie w gore (takze po zmianie rozmiaru okna)
            self.sledz = True

            def reka(*a):
                self.root.after_idle(lambda: setattr(self, "sledz", self.t.yview()[1] > 0.999))
            prz.config(command=lambda *a: (self.t.yview(*a), reka()))
            for z in ("<MouseWheel>", "<Button-4>", "<Button-5>", "<KeyRelease>"):
                self.t.bind(z, reka, add="+")
            self.t.bind("<Configure>", lambda e: self.sledz and self.t.see("end"))
            for n, k in (("ok", "#5fd75f"), ("uwaga", "#ffb347"), ("blad", "#ff6b6b"), ("info", "#7fb4ff")):
                self.t.tag_configure(n, foreground=k)

        def pokaz_stan(self, tekst, ip=None):
            """Kafelki ze stanem Pico; pusty tekst = brak danych (przed zalogowaniem, po wylogowaniu, starsze Pico)."""
            for x in self.tablica.winfo_children():
                x.destroy()

            def napis(rodzic, t, kolor, rozmiar=9, gruby=False):
                tk.Label(rodzic, text=t, fg=kolor, bg=rodzic["bg"], anchor="w", justify="left", wraplength=165, pady=0,
                         font=("Segoe UI" if os.name == "nt" else "TkDefaultFont", rozmiar, "bold" if gruby else "normal")).pack(fill="x")
            kaf = kafelki_stanu(tekst)
            if not kaf:
                f = tk.Frame(self.tablica, bg="#111111", padx=8, pady=8)
                f.pack(fill="x")
                napis(f, f"Pico {ip} nie podaje tablicy stanu (starszy program)." if ip else
                      "Stan Pico pojawi się po zalogowaniu.", "#999999")
                return
            f = tk.Frame(self.tablica, bg="#111111", padx=8, pady=4)
            f.pack(fill="x")
            nazwa = self.nazwa(sesje("_ip").get(ip))
            if nazwa:
                napis(f, nazwa, "#ffffff", 9, True)
            napis(f, f"{ip}\nstan z {time.strftime('%H:%M:%S')}", "#999999")
            kolory = ("#27ae60", "#ffb347", "#ff6b6b", "#777777")
            for nazwa, poziom, linie in kaf:
                f = tk.Frame(self.tablica, bg="#1c1c1c")
                f.pack(fill="x", padx=(4, 4), pady=(0, 5))
                tk.Frame(f, bg=kolory[poziom], width=5).pack(side="left", fill="y")
                w = tk.Frame(f, bg="#1c1c1c", padx=8, pady=3)
                w.pack(side="left", fill="x", expand=True)
                napis(w, nazwa, "#999999", 8)
                for i, (t, p) in enumerate(linie):
                    napis(w, t, kolory[p] if p else kolory[poziom] if i == 0 and poziom in (1, 2) else "#ffffff" if i == 0 else "#bbbbbb",
                          11 if i == 0 else 9, i == 0)

        def oko(self, rodzic, pole):
            b = ttk.Button(rodzic, text="Pokaż", width=7)

            def przelacz():
                ukryte = pole.cget("show") == "*"
                pole.config(show="" if ukryte else "*")
                b.config(text="Ukryj" if ukryte else "Pokaż")
            b.config(command=przelacz)
            return b

        def wiersz_folderu(self, rodzic, nr):
            """Folder z plikami wezla - wspolny dla zakladek; listy plikow pokazuja jego zawartosc."""
            ttk.Label(rodzic, text="Folder z plikami:").grid(row=nr, column=0, sticky="w", pady=2)
            e = ttk.Entry(rodzic, textvariable=self.folder)
            e.grid(row=nr, column=1, sticky="ew", padx=6)
            for z in ("<Return>", "<FocusOut>"):
                e.bind(z, lambda ev: self.dobierz())

            def wybierz():
                f = filedialog.askdirectory(parent=self.root, title="Folder z plikami węzła", initialdir=self.folder.get() or KATALOG)
                if f:
                    self.folder.set(os.path.normpath(f))
                    self.dobierz()
            ttk.Button(rodzic, text="Wybierz...", command=wybierz).grid(row=nr, column=2)

        def wiersz_pliku(self, rodzic, nr, opis, typy, rodzaj=None, zmienna=None):
            """Pole pliku. rodzaj (klucz PLIKI albo funkcja): lista rozwijana z folderu z plikami; None: plik z dowolnego miejsca."""
            z = zmienna or tk.StringVar()
            e = ttk.Label(rodzic, text=opis)
            e.grid(row=nr, column=0, sticky="w", pady=2)
            if rodzaj:
                p = ttk.Combobox(rodzic, textvariable=z)
                p.config(postcommand=lambda: p.config(values=pliki_z_folderu(
                    self.folder.get().strip(), rodzaj() if callable(rodzaj) else rodzaj)))
            else:
                p = ttk.Entry(rodzic, textvariable=z)
            p.grid(row=nr, column=1, sticky="ew", padx=6)

            def wybierz():
                start = self.folder.get() if rodzaj else self.ust.get("dir_pico")
                f = filedialog.askopenfilename(parent=self.root, title=opis.rstrip(":"), initialdir=start or KATALOG,
                                               filetypes=(typy() if callable(typy) else typy) + [("Wszystkie pliki", "*")])
                if not f:
                    return
                f = os.path.normpath(f)
                if not rodzaj:
                    self.zapamietaj("dir_pico", os.path.dirname(f))
                    return z.set(f)
                if opis.startswith("Firmware") or not self.folder.get().strip():
                    self.folder.set(os.path.dirname(f))     # pozostale pliki wydania leza obok firmware
                z.set(os.path.basename(f) if os.path.dirname(f) == os.path.normpath(self.folder.get().strip()) else f)
                self.dobierz()
            b = ttk.Button(rodzic, text="Wybierz...", command=wybierz)
            b.grid(row=nr, column=2)
            return z, (e, p, b)

        def sciezka(self, zmienna):
            """Nazwa z listy -> pelna sciezka w folderze z plikami (pelna sciezka zostaje)."""
            n = zmienna.get().strip()
            return os.path.join(os.path.abspath(self.folder.get().strip() or KATALOG), n) if n else ""

        def dobierz(self, zmiana_trybu=False):
            """Po zmianie folderu albo trybu: pliki, ktorych tam nie ma, zamienia na pasujace (tylko gdy wybor jest oczywisty)."""
            f = self.folder.get().strip()
            if os.path.isdir(f):
                self.zapamietaj("dir_fw", f)
            t = self.tryb.get()
            if t != "cfg":
                self.fw.set(dopasuj_plik(self.fw.get().strip(), pliki_z_folderu(f, t)))
            if t == "update":                               # konfiguracja przy aktualizacji tylko swiadomie wybrana
                if zmiana_trybu or (self.cfg.get() and not os.path.isfile(self.sciezka(self.cfg))):
                    self.cfg.set("")
            elif TRYBY[t][2] is not False:
                self.cfg.set(dopasuj_plik(self.cfg.get().strip(), pliki_z_folderu(f, "cfg")))
            o = self.ota.get().strip()
            if o and not os.path.isabs(o) and o not in pliki_z_folderu(f, "plik_ota"):
                self.ota.set("")                            # puste = skrypt sam bierze mt-esp32s3-ota.bin z folderu
            self.pokaz_wymagane()

        def karta(self, nazwa):
            k = ttk.Frame(self.karty, padding=10)
            k.columnconfigure(1, weight=1)
            self.karty.add(k, text=nazwa)
            return k

        def przycisk(self, rodzic, tekst, polecenie, opcja=None):
            b = ttk.Button(rodzic, text=tekst, command=polecenie)
            if opcja:
                self.wymaga[b] = opcja
            self.b_start.append(b)
            return b

        def karta_wezel(self):
            k = self.karta("Firmware Meshtastic")
            self.tryb = tk.StringVar(value="update")
            self.folder = tk.StringVar(value=self.ust.get("dir_fw", ""))
            rt = ttk.Frame(k)
            rt.grid(row=0, column=0, columnspan=3, sticky="w", pady=(0, 6))
            for t, (opis, *_) in TRYBY.items():
                b = ttk.Radiobutton(rt, text=opis, value=t, variable=self.tryb,
                                    command=lambda: (self.dobierz(True), self.tryb_zmieniony()))
                b.pack(anchor="w")
                self.wymaga[b] = {"cfg": "--tylko-konfiguracja", "ota": "--tylko-ota"}.get(t, "-f")

            def typy_fw():
                return {"update": [("Aktualizacja", "firmware-*.bin")], "pelna": [("Pełna instalacja", "firmware-*.factory.bin")],
                        "ota": [("Metadane / factory", "firmware-*.mt.json firmware-*.factory.bin")]}.get(self.tryb.get(), [])
            self.wiersz_folderu(k, 1)
            self.fw, self.w_fw = self.wiersz_pliku(k, 2, "Firmware:", typy_fw, self.tryb.get)
            self.cfg, self.w_cfg = self.wiersz_pliku(k, 3, "Konfiguracja:", [("Konfiguracja", "*.yaml *.yml *.cfg")], "cfg")
            self.ota, self.w_ota = self.wiersz_pliku(k, 4, "Własny plik OTA:", [("OTA", "*.bin")], "plik_ota")
            self.wym = ttk.Label(k, wraplength=900, justify="left")
            self.wym.grid(row=5, column=1, columnspan=2, sticky="w", padx=6)
            for z in (self.fw, self.ota, self.folder):
                z.trace_add("write", lambda *a: self.pokaz_wymagane())
            self.cel_w = tk.StringVar(value="wgraj")
            c = ttk.Frame(k)
            c.grid(row=6, column=0, columnspan=3, sticky="w", pady=(8, 0))
            ttk.Label(c, text="Co zrobić:").pack(side="left", padx=(0, 8))
            for t, w, opcja in (("Wyślij i wgraj do węzła", "wgraj", "-f"), ("Tylko wyślij na Pico", "wyslij", "--tylko-wyslij"),
                                ("Przygotuj na serwer WWW", "serwer", "--przygotuj-serwer")):
                b = ttk.Radiobutton(c, text=t, value=w, variable=self.cel_w, command=self.tryb_zmieniony)
                b.pack(side="left", padx=(0, 14))
                self.wymaga[b] = opcja
            self.r_serwer = b
            self.f_serwer_w = self.pola_serwera(k, 7)
            o = ttk.Frame(k)
            o.grid(row=8, column=0, columnspan=3, sticky="w", pady=(6, 0))
            self.po_logi, self.wymus, self.bez_akt = tk.BooleanVar(), tk.BooleanVar(), tk.BooleanVar()
            self.c_logi = ttk.Checkbutton(o, text="Po wgraniu pobierz logi", variable=self.po_logi)
            self.c_wym = ttk.Checkbutton(o, text="Wyślij, nawet gdy taki pakiet już jest na Pico", variable=self.wymus)
            c_akt = ttk.Checkbutton(o, text="Nie aktualizuj biblioteki meshtastic", variable=self.bez_akt)
            for x in (self.c_logi, self.c_wym, c_akt):
                x.pack(side="left", padx=(0, 14))
            self.wymaga.update({self.c_logi: "--logi", self.c_wym: "--wymus", c_akt: "--bez-aktualizacji"})
            self.wymaga.update({x: "-c" for x in self.w_cfg})
            self.wymaga.update({x: "--ota" for x in self.w_ota})
            x = ttk.Frame(k)
            x.grid(row=9, column=0, columnspan=3, sticky="ew", pady=(8, 0))
            ttk.Label(x, text="Dodatkowe przełączniki:").pack(side="left")
            self.dod = tk.StringVar()
            ttk.Entry(x, textvariable=self.dod).pack(side="left", fill="x", expand=True, padx=6)
            self.b_wez = self.przycisk(x, "Wgraj do węzła", self.wezel)
            self.b_wez.pack(side="right")

        def pola_serwera(self, rodzic, nr):
            """Pola dla celu "Przygotuj na serwer WWW" - te same dane w obu zakladkach firmware."""
            f = ttk.Frame(rodzic, padding=(0, 6, 0, 0))
            f.grid(row=nr, column=0, columnspan=3, sticky="ew")
            f.columnconfigure(1, weight=1)
            ttk.Label(f, text="Zapisz do folderu:").grid(row=0, column=0, sticky="w", pady=2)
            ttk.Entry(f, textvariable=self.s_cel).grid(row=0, column=1, sticky="ew", padx=6)

            def wybierz():
                d = filedialog.askdirectory(parent=self.root, title="Folder na pliki dla serwera", initialdir=self.s_cel.get())
                if d:
                    self.s_cel.set(os.path.normpath(d))
            ttk.Button(f, text="Wybierz...", command=wybierz).grid(row=0, column=2)
            ttk.Label(f, text="Adres na serwerze:").grid(row=1, column=0, sticky="w", pady=2)
            a = ttk.Frame(f)
            a.grid(row=1, column=1, columnspan=2, sticky="ew", padx=(6, 0))
            ttk.Entry(a, textvariable=self.s_url).pack(side="left", fill="x", expand=True)
            ttk.Label(a, text="Adres LoRa Pico:  @").pack(side="left", padx=(10, 0))
            ttk.Entry(a, textvariable=self.s_adr, width=18).pack(side="left")
            x = ttk.Frame(f)
            x.grid(row=2, column=0, columnspan=3, sticky="ew", pady=(4, 0))
            ttk.Label(x, text="Dla którego Pico:").pack(side="left")
            c = ttk.Combobox(x, textvariable=self.s_kto, state="readonly", width=44)
            c.config(postcommand=lambda: c.config(values=self.lista_pico()))
            c.pack(side="left", padx=6)
            c.bind("<<ComboboxSelected>>", lambda ev: self.wybrano_pico())
            ttk.Label(x, text="Nazwa:").pack(side="left")
            e = ttk.Entry(x, textvariable=self.s_naz)
            e.pack(side="left", fill="x", expand=True, padx=(6, 0))
            e.bind("<FocusOut>", lambda ev: self.zapisz_nazwe())
            x = ttk.Frame(f)
            x.grid(row=3, column=0, columnspan=3, sticky="ew", pady=(4, 0))
            ttk.Label(x, text="Sól hasła:").pack(side="left")
            e1 = ttk.Entry(x, textvariable=self.s_sol, width=36)
            e1.pack(side="left", padx=6)
            ttk.Label(x, text="ID Pico:").pack(side="left")
            e2 = ttk.Entry(x, textvariable=self.s_id, width=14)
            e2.pack(side="left", padx=6)
            for e in (e1, e2):
                for z in ("<FocusOut>", "<Return>"):
                    e.bind(z, lambda ev: self.profil_wczytaj(), add="+")
            ttk.Label(x, text="(puste = z sieci)", foreground="#666").pack(side="left")
            ttk.Button(x, text="Komendy LoRa", command=self.okno_lora).pack(side="right")
            return f

        def karta_pico(self):
            k = self.karta("Firmware Pico")
            self.wiersz_pliku(k, 0, "Program Pico:", [("Program Pico", "*.bin")], None, self.pico)
            ttk.Label(k, foreground="#666", text="Wystarczy sam plik .bin z Arduino IDE (nie .uf2). Ustawienia Pico zostają; "
                      "pakiet węzła zapisany na Pico zostanie usunięty.").grid(row=1, column=0, columnspan=3, sticky="w", pady=4)
            self.cel_p = tk.StringVar(value="wgraj")
            c = ttk.Frame(k)
            c.grid(row=2, column=0, columnspan=3, sticky="w", pady=(4, 0))
            ttk.Label(c, text="Co zrobić:").pack(side="left", padx=(0, 8))
            for t, w, opcja in (("Wgraj do Pico", "wgraj", "--pico-fw"), ("Przygotuj na serwer WWW", "serwer", "--przygotuj-serwer")):
                b = ttk.Radiobutton(c, text=t, value=w, variable=self.cel_p, command=self.tryb_zmieniony)
                b.pack(side="left", padx=(0, 14))
                self.wymaga[b] = opcja
            self.f_serwer_p = self.pola_serwera(k, 3)
            x = ttk.Frame(k)
            x.grid(row=4, column=0, columnspan=3, sticky="e", pady=(8, 0))
            self.przycisk(x, "Restart Pico", self.restart, "--restart-pico").pack(side="left", padx=6)
            self.b_pico = self.przycisk(x, "Wgraj do Pico", self.aktualizuj_pico, "--pico-fw")
            self.b_pico.pack(side="left")

        def karta_logi(self):
            k = self.karta("Logi")
            ttk.Label(k, text="Zapisz w folderze:").grid(row=0, column=0, sticky="w")
            self.dir_logi = tk.StringVar(value=self.ust.get("dir_logi") or KATALOG)
            e = ttk.Entry(k, textvariable=self.dir_logi)
            e.grid(row=0, column=1, sticky="ew", padx=6)
            e.bind("<FocusOut>", lambda ev: self.odswiez_logi())

            def wybierz():
                f = filedialog.askdirectory(parent=self.root, title="Folder na logi", initialdir=self.dir_logi.get())
                if f:
                    self.dir_logi.set(os.path.normpath(f))
                    self.odswiez_logi()
            ttk.Button(k, text="Wybierz...", command=wybierz).grid(row=0, column=2)
            self.calosc = tk.BooleanVar()
            o = ttk.Frame(k)
            o.grid(row=1, column=0, columnspan=3, sticky="ew", pady=8)
            ttk.Radiobutton(o, text="Tylko nowe wpisy z logu węzła", value=False, variable=self.calosc).pack(side="left", padx=(0, 14))
            b = ttk.Radiobutton(o, text="Cały log węzła", value=True, variable=self.calosc)
            b.pack(side="left")
            self.wymaga[b] = "--full-logi"
            self.przycisk(o, "Pobierz logi", self.logi, "--logi").pack(side="right")
            self.przycisk(o, "Wyślij logi mailem", lambda: self.uruchom(["--logi-mail"]), "--logi-mail").pack(side="right", padx=6)
            ttk.Separator(k).grid(row=2, column=0, columnspan=3, sticky="ew", pady=6)
            ttk.Label(k, text="Pobrane logi:").grid(row=3, column=0, sticky="w")
            self.log_f = tk.StringVar()
            self.c_log = ttk.Combobox(k, textvariable=self.log_f, state="readonly")
            self.c_log.grid(row=3, column=1, sticky="ew", padx=6)
            self.c_log.bind("<<ComboboxSelected>>", lambda ev: self.stan_logow())
            ttk.Button(k, text="Otwórz folder", command=lambda: self.otworz(
                os.path.join(self.dir_logi.get().strip(), self.log_f.get()))).grid(row=3, column=2)
            x = ttk.Frame(k)
            x.grid(row=4, column=1, columnspan=2, sticky="w", padx=6, pady=(8, 0))
            self.b_log = []
            for nazwa, pliki in LOGI:
                b = ttk.Button(x, text="Pokaż: " + nazwa, command=lambda n=nazwa, p=pliki: self.pokaz_log(n, p))
                b.pack(side="left", padx=(0, 6))
                self.b_log.append((b, pliki))
            self.odswiez_logi()

        def odswiez_logi(self, najnowszy=False):
            """Lista pobranych paczek logow, najnowsza na gorze."""
            try:
                f = sorted((n for n in os.listdir(self.dir_logi.get().strip()) if n.startswith("logi_pico_")), reverse=True)
            except OSError:
                f = []
            self.c_log.config(values=f)
            if najnowszy or self.log_f.get() not in f:
                self.log_f.set(f[0] if f else "")
            self.stan_logow()

        def plik_logu(self, pliki):
            if self.log_f.get():
                for n in pliki:
                    p = os.path.join(self.dir_logi.get().strip(), self.log_f.get(), n)
                    if os.path.isfile(p):
                        return p
            return None

        def stan_logow(self):
            for b, pliki in self.b_log:                 # szary = nie ma go w tym pobraniu (np. brak nowych wpisow wezla)
                b.state(["!disabled" if self.plik_logu(pliki) else "disabled"])

        def pokaz_log(self, nazwa, pliki):
            """Okno z samym tekstem logu, suwakiem i wyszukiwaniem."""
            plik = self.plik_logu(pliki)
            try:
                tekst = tekst_logu(plik)
            except (OSError, TypeError) as e:
                return messagebox.showerror("Logi", f"Nie można otworzyć logu: {e}", parent=self.root)
            w = tk.Toplevel(self.root)
            w.title(f"{nazwa} - {self.log_f.get()}")
            w.geometry(f"1000x650+{self.root.winfo_rootx() + 40}+{self.root.winfo_rooty() + 20}")
            g = ttk.Frame(w, padding=6)
            g.pack(fill="x")
            ttk.Label(g, text="Szukaj:").pack(side="left")
            szuk = ttk.Entry(g, width=30)
            szuk.pack(side="left", padx=4)
            info = ttk.Label(g)
            f = ttk.Frame(w)
            f.pack(fill="both", expand=True)
            f.rowconfigure(0, weight=1)
            f.columnconfigure(0, weight=1)
            sy, sx = ttk.Scrollbar(f), ttk.Scrollbar(f, orient="horizontal")
            t = tk.Text(f, wrap="none", font=("Consolas", 10) if os.name == "nt" else "TkFixedFont", undo=False,
                        yscrollcommand=sy.set, xscrollcommand=sx.set)
            t.grid(row=0, column=0, sticky="nsew")
            sy.grid(row=0, column=1, sticky="ns")
            sx.grid(row=1, column=0, sticky="ew")
            sy.config(command=t.yview)
            sx.config(command=t.xview)
            t.insert("1.0", tekst)
            t.config(state="disabled")
            t.tag_configure("znal", background="#ffd54f", foreground="black")
            t.see("end")                                # najnowsze wpisy sa na koncu
            t.mark_set("insert", "end")
            info.config(text=f"{tekst.count(chr(10))} linii")

            def szukaj(wstecz):
                co = szuk.get()
                if not co:
                    return
                t.tag_remove("znal", "1.0", "end")
                p = t.search(co, "insert" if wstecz else "insert+1c", nocase=True, backwards=wstecz)
                if not p:
                    return info.config(text="Nie znaleziono")
                t.mark_set("insert", p)
                t.tag_add("znal", p, f"{p}+{len(co)}c")
                t.see(p)
                info.config(text=f"linia {p.split('.')[0]}")
            ttk.Button(g, text="Wyżej", command=lambda: szukaj(True)).pack(side="left")
            ttk.Button(g, text="Niżej", command=lambda: szukaj(False)).pack(side="left", padx=4)
            info.pack(side="left", padx=8)
            ttk.Button(g, text="Otwórz w edytorze", command=lambda: self.otworz(plik)).pack(side="right")
            szuk.bind("<Return>", lambda e: szukaj(True))
            w.bind("<Control-f>", lambda e: szuk.focus_set())
            w.bind("<Escape>", lambda e: w.destroy())
            szuk.focus_set()

        def karta_inne(self):
            k = self.karta("Inne")
            x = ttk.Frame(k)
            x.grid(row=0, column=0, columnspan=3, sticky="w")
            for t, a in (("Pakiety na Pico", ["--pakiety"]), ("Ustawienia Pico", ["--pokaz-ustawienia"]),
                         ("Opis przełączników", ["--help"]), ("Przykłady", ["--przyklady"])):
                self.przycisk(x, t, lambda a=a: self.uruchom(a), a[0]).pack(side="left", padx=(0, 6))
            ttk.Label(k, text="Dowolne przełączniki skryptu:").grid(row=1, column=0, sticky="w", pady=(12, 0))
            self.inne = tk.StringVar()
            e = ttk.Entry(k, textvariable=self.inne)
            e.grid(row=1, column=1, sticky="ew", padx=6, pady=(12, 0))
            e.bind("<Return>", lambda ev: self.dowolne())
            self.przycisk(k, "Uruchom", self.dowolne).grid(row=1, column=2, pady=(12, 0))
            ttk.Label(k, foreground="#666", text="Np.  --z-pakietu pewny --update   Ścieżki ze spacjami w cudzysłowie. "
                      "Adres Pico jest dodawany z pola u góry.").grid(row=2, column=0, columnspan=3, sticky="w", pady=4)
            self.przycisk(k, "Wyczyść zapamiętane dane...", self.wyczysc_dane).grid(row=3, column=0, columnspan=3, sticky="w", pady=(12, 0))

        # ---- pomocnicze ----
        def pelne(self, wl=None):
            """Okno na caly ekran: odczyt (wl=None) albo ustawienie. Windows: stan 'zoomed', Linux: atrybut '-zoomed'."""
            try:
                if os.name == "nt":
                    if wl:
                        self.root.state("zoomed")
                    return self.root.state() == "zoomed"
                if wl:
                    self.root.attributes("-zoomed", True)
                return bool(self.root.attributes("-zoomed"))
            except tk.TclError:
                return False

        def przywroc_okno(self):
            r = self.root
            o = self.ust.get("okno") or {}
            m = re.fullmatch(r"(\d+)x(\d+)\+(-?\d+)\+(-?\d+)", str(o.get("wymiary")))
            if m:
                w, h, x, y = map(int, m.groups())
                # polozenie tylko, gdy pasek tytulu bedzie widoczny (np. odlaczony drugi monitor)
                l, g = r.winfo_vrootx(), r.winfo_vrooty()
                widac = l - w + 150 <= x <= l + r.winfo_vrootwidth() - 150 and g - 10 <= y <= g + r.winfo_vrootheight() - 80
                r.geometry(f"{w}x{h}" + (f"+{x}+{y}" if widac else ""))
            self.wymiary = o.get("wymiary") if m else None
            if o.get("pelne"):
                r.update()                              # najpierw zwykly rozmiar - system wraca do niego po zmniejszeniu
                self.pelne(True)

            def zmiana(e):                              # wymiary sprzed powiekszenia - do nich wraca okno po zmniejszeniu
                if e.widget is r and r.state() == "normal" and not self.pelne():
                    self.wymiary = r.geometry()
            r.after(800, lambda: r.bind("<Configure>", zmiana, add="+"))    # po ustawieniu okna przez system

        def wyczysc_dane(self):
            if self.proc:
                return
            o = self.okno_pytania("Wyczyść zapamiętane dane",
                                  "Dane okna: adresy Pico, nazwy, foldery, adresy serwerów i LoRa, a także hasło i komendy z piaskiem.\n\n"
                                  "Wszystko: dodatkowo sesje i sole haseł zapamiętane przez skrypt. Bez soli nie przygotujesz plików dla Pico, "
                                  "które jest niedostępne z sieci, dopóki nie wpiszesz jej ponownie.\n\n"
                                  "Pobrane logi i przygotowane pliki zostają.",
                                  [("Anuluj", None), ("Tylko dane okna", "okno"), ("Wszystko", "wszystko")], False, False)
            if not o:
                return
            for plik in [PLIK_UST] + ([os.path.join(DANE, "pico_sesje.json")] if o == "wszystko" else []):
                try:
                    os.remove(plik)
                except FileNotFoundError:
                    pass
                except OSError as e:
                    return self.pisz(f"[BLAD] Nie udało się usunąć {plik}: {e}", "blad")
            if self.w_lora and self.w_lora.winfo_exists():
                self.w_lora.destroy()
            self.ust, self.lora, self.haslo_pewne, self.haslo_ost, self.profil = {}, None, None, None, None
            for z in (self.haslo, self.folder, self.fw, self.cfg, self.ota, self.pico, self.s_id, self.s_sol, self.s_naz, self.dod, self.inne):
                z.set("")
            self.s_kto.set(self.Z_SIECI)
            self.ip.set(znane_adresy(None)[0])
            self.dir_logi.set(KATALOG)
            self.profil_wczytaj()
            self.odswiez_logi()
            self.pokaz_stan("")
            self.pisz("Zapamiętane dane usunięte" + (", razem z sesjami i solami." if o == "wszystko" else " (sesje i sole skryptu zostały)."), "info")

        def zapamietaj(self, klucz, w):
            if self.ust.get(klucz) == w:
                return
            self.ust[klucz] = w
            try:
                os.makedirs(DANE, exist_ok=True)
                with open(PLIK_UST, "w", encoding="utf-8") as fh:
                    json.dump(self.ust, fh, ensure_ascii=False, indent=1)
            except OSError:
                pass

        def sprawdz_skrypt(self):
            try:
                with open(self.skrypt, "rb") as fh:
                    tresc = fh.read()
                m = re.search(rb'^WERSJA = ["\']([^"\']+)', tresc, re.M)
                wer = m.group(1).decode() if m else "?"
                self.root.title(f"pico2w-meshtastic-flasher - GUI {WERSJA_GUI}, skrypt {wer}")
                self.porownaj_opcje(tresc, wer)
                return True
            except OSError:
                messagebox.showerror("Brak skryptu", f"Nie ma pliku {SKRYPT}.\nPołóż {os.path.basename(__file__)} w tym samym folderze.",
                                     parent=self.root)
                return False

        def porownaj_opcje(self, tresc, wer):
            """Skrypt starszy od GUI: wyszarzenie. Skrypt nowszy: lista nowych opcji (dzialaja z zakladki Inne)."""
            lista = opcje_skryptu(tresc)
            self.opcje = {n for nazwy, _ in lista for n in nazwy} | {"-h", "--help"} if lista else None
            self.odswiez()
            brak = sorted({o for o in self.wymaga.values() if not self.zna(o)})
            nowe = [(max(n, key=len), opis) for n, opis in lista or [] if not ZNANE.intersection(n)]
            if self.zgloszone == (brak, nowe):
                return
            self.zgloszone = (brak, nowe)
            if brak:
                self.pisz(f"[UWAGA] Skrypt {wer} nie zna opcji: {', '.join(brak)} - wyszarzone w oknie.", "uwaga")
            if nowe:
                self.pisz(f"[UWAGA] Skrypt {wer} ma nowe opcje, których GUI {WERSJA_GUI} nie obsługuje "
                          "(można je wpisać w zakładce Inne):", "uwaga")
                for n, opis in nowe:
                    self.pisz(f"        {n}  {opis}")

        def zna(self, opcja):
            return self.opcje is None or opcja in self.opcje

        def stan_pola(self, w, wlacz):
            w.state(["!disabled" if wlacz and self.zna(self.wymaga.get(w, "-h")) else "disabled"])

        def odswiez(self):
            for w in self.wymaga:
                self.stan_pola(w, not (self.trwa and w in self.b_start))
            self.tryb_zmieniony()

        def otworz(self, folder):
            if not os.path.exists(folder):
                return messagebox.showwarning("Otwórz", "Nie ma takiego pliku ani folderu.", parent=self.root)
            try:
                if os.name == "nt":
                    os.startfile(folder)
                else:
                    subprocess.Popen(["xdg-open", folder], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            except OSError as e:
                messagebox.showwarning("Folder", str(e), parent=self.root)

        def tryb_zmieniony(self):
            t = self.tryb.get()
            na_serwer = t in ("update", "pelna")            # skrypt nie robi plikow na serwer z samej konfiguracji ani samego OTA
            if not na_serwer and self.cel_w.get() == "serwer":
                self.cel_w.set("wyslij")
            self.stan_pola(self.r_serwer, na_serwer)
            cel = self.cel_w.get()
            _, *wym = TRYBY[t]
            for w, pola in zip(wym, (self.w_fw, self.w_cfg, self.w_ota)):
                if pola is self.w_cfg and t == "update" and cel == "serwer":
                    w = False                               # aktualizacja.mtpk nie zawiera konfiguracji
                for x in pola:
                    self.stan_pola(x, w is not False)
            if cel != "wgraj":
                self.po_logi.set(False)                 # logi maja sens (i skrypt je przyjmuje) tylko po wgraniu
            self.stan_pola(self.c_logi, cel == "wgraj")
            self.stan_pola(self.c_wym, cel != "serwer")
            self.b_wez.config(text={"wgraj": "Wgraj do węzła", "wyslij": "Wyślij na Pico", "serwer": "Przygotuj pliki"}[cel])
            self.b_pico.config(text="Przygotuj pliki" if self.cel_p.get() == "serwer" else "Wgraj do Pico")
            for ramka, widac in ((self.f_serwer_w, cel == "serwer"), (self.f_serwer_p, self.cel_p.get() == "serwer")):
                ramka.grid() if widac else ramka.grid_remove()
            self.pokaz_wymagane()

        def pokaz_wymagane(self):
            """Pod polami plikow: czy obok firmware leza pliki, bez ktorych skrypt niczego nie zbuduje (przede wszystkim .mt.json)."""
            l = pliki_wydania(self.tryb.get(), self.sciezka(self.fw), self.ota.get().strip())
            brak = [n for n, jest, w in l if w and not jest]
            opc = [n for n, jest, w in l if not w and not jest]
            t = ("Brakuje w folderze: " + ", ".join(brak)) if brak else "W folderze są wszystkie potrzebne pliki." if l else ""
            if opc and not brak:
                t += f" Bez {opc[0]} nie będzie aktualizacji z tego pakietu."
            self.wym.config(text=t, foreground="#c0392b" if brak else "#2e7d32")

        def potwierdz(self, tytul, tekst):
            return messagebox.askyesno(tytul, tekst, icon="warning", default="no", parent=self.root)

        def podziel(self, tekst):
            """Recznie wpisane przelaczniki -> lista (Windows: '\\' to zwykly znak sciezki)."""
            try:
                s = shlex.shlex(tekst, posix=True, punctuation_chars=False)
                s.whitespace_split, s.commenters = True, ""
                if os.name == "nt":
                    s.escape = ""
                lista = list(s)
            except ValueError:
                messagebox.showerror("Przełączniki", "Niezamknięty cudzysłów.", parent=self.root)
                return None
            b = sprawdz_przelaczniki(lista)
            if b:
                messagebox.showerror("Przełączniki", b, parent=self.root)
                return None
            return lista

        # ---- operacje ----
        def sprawdz(self):
            self.uruchom(["--wgrane-wersje"])

        def adres(self):
            """Adres Pico z pola (bez http://) albo None i komunikat."""
            ip = re.sub(r"^https?://", "", self.ip.get().strip()).rstrip("/")
            if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.\-]*(:\d+)?", ip):
                messagebox.showerror("Adres Pico", "Podaj adres Pico, np. 192.168.4.1 albo pico-flasher.local.", parent=self.root)
                return None
            self.ip.set(ip)
            return ip

        def wyloguj(self):
            """Usuwa haslo z okna i sesje tego Pico z pliku skryptu (sol zostaje - to nie jest tajne, a sluzy do wykrycia
            podstawionego urzadzenia). Skrypt nie ma polecenia wylogowania; na Pico sesja wygasa sama po 30 min."""
            ip = self.adres()
            if not ip or self.proc:
                return
            self.haslo.set("")
            self.haslo_pewne = self.haslo_ost = None
            self.pokaz_stan("")
            plik = os.path.join(DANE, "pico_sesje.json")
            d = wczytaj_json(plik)
            w = d.get(ip)
            if not isinstance(w, dict) or not w.get("sid"):
                return self.pisz(f"Wylogowano: hasło usunięte z okna, zapamiętanej sesji dla {ip} nie było.", "info")
            w.update(sid="", k=None)
            try:
                tmp = plik + ".nowy"
                with os.fdopen(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w", encoding="utf-8") as fh:
                    json.dump(d, fh)
                os.replace(tmp, plik)
            except OSError as e:
                return self.pisz(f"[BLAD] Hasło usunięte z okna, ale sesji nie udało się usunąć: {e}", "blad")
            self.pisz(f"Wylogowano z Pico {ip}: hasło i sesja usunięte z tego komputera.", "info")

        def nowy_folder_logow(self):
            baza = self.dir_logi.get().strip() or KATALOG
            self.zapamietaj("dir_logi", baza)
            return os.path.join(baza, time.strftime("logi_pico_%Y%m%d_%H%M%S"))

        def wezel(self):
            tryb, cel = self.tryb.get(), self.cel_w.get()
            fw, cfg, ota = self.sciezka(self.fw), self.sciezka(self.cfg), self.sciezka(self.ota)
            if cel == "serwer" and tryb == "update":
                cfg = ""
            try:
                arg = polecenie_wezla(tryb, fw, cfg, ota)
            except ValueError as e:
                return messagebox.showerror("Firmware Meshtastic", str(e), parent=self.root)
            brak = [n for n, jest, w in pliki_wydania(tryb, fw, ota) if w and not jest]
            if brak:
                return messagebox.showerror("Firmware Meshtastic", "Obok firmware brakuje plików z tego samego wydania:\n\n" +
                                            "\n".join(brak) + "\n\nBez nich pakiet nie powstanie.", parent=self.root)
            dod = self.podziel(self.dod.get())
            if dod is None:
                return
            bez = "" if cfg else ("\n\nNie wybrano konfiguracji: węzeł zostanie z ustawieniami fabrycznymi, bez regionu, "
                                  "więc nie będzie nadawał.")
            if tryb == "pelna" and cel == "wgraj":
                if not self.potwierdz("Pełna instalacja", "Pełna instalacja skasuje CAŁY flash węzła: program, ustawienia i klucze."
                                      + bez + "\n\nKontynuować?"):
                    return
            elif tryb == "pelna" and bez:
                if not self.potwierdz("Brak konfiguracji", "Pakiet pełnej instalacji będzie bez konfiguracji." + bez +
                                      "\n\nKontynuować?"):
                    return
            elif tryb == "update" and cfg and not self.potwierdz(
                    "Aktualizacja z konfiguracją", f"Do pakietu trafi też konfiguracja {os.path.basename(cfg)}. Jej wgranie zmieni "
                    "ustawienia węzła.\n\nKontynuować?"):
                return
            if self.bez_akt.get():
                arg.append("--bez-aktualizacji")
            if cel == "serwer":
                return self.na_serwer(arg + dod, tryb == "pelna")
            if cel == "wyslij":
                arg.append("--tylko-wyslij")
            if self.wymus.get():
                arg.append("--wymus")
            if self.po_logi.get():
                arg += ["--logi", self.nowy_folder_logow()]
            self.uruchom(arg + dod)

        def aktualizuj_pico(self):
            f = self.pico.get().strip()
            if not os.path.isfile(f):
                return messagebox.showerror("Firmware Pico", "Wybierz plik .bin z programem Pico.", parent=self.root)
            if self.cel_p.get() == "serwer":
                return self.na_serwer(["--pico-fw", f], False)
            if self.potwierdz("Aktualizacja Pico", f"Wgrać do Pico {self.ip.get().strip()} plik\n{os.path.basename(f)}?\n\nPakiet węzła zapisany "
                              "na Pico zostanie usunięty. Ustawienia Pico zostają."):
                self.uruchom(["--pico-fw", f])

        # Folder, adres na serwerze i adres LoRa sa osobne dla kazdego Pico - pomylka wyslalaby komendy do innego wezla
        def profil_klucz(self):
            """ID Pico (z pola, z soli albo z adresu - adres z DHCP moze sie zmienic); gdy nieznane: sol albo adres."""
            id_, sol = self.s_id.get().strip().lower(), self.s_sol.get().strip().lower()
            if id_:
                return id_
            if sol:
                return next((i for i, x in sesje("_sol").items() if x == sol), sol)
            ip = re.sub(r"^https?://", "", self.ip.get().strip()).rstrip("/")
            return sesje("_ip").get(ip) or ip

        def profil_wczytaj(self):
            """Dane serwera dla wybranego Pico. True = pola sie zmienily (inne Pico)."""
            k, stary = self.profil_klucz(), self.profil
            if k == stary:
                return False
            self.profil = k
            serwery = self.ust.get("serwery") or {}
            if stary and k not in serwery and sesje("_ip").get(stary) == k:
                self.s_naz.set(self.nazwa(k) or self.s_naz.get())   # to samo Pico, po zalogowaniu znane jest tez ID - pola zostaja
                return False
            d = serwery.get(k) or serwery.get(self.ip.get().strip() if not (self.s_id.get() or self.s_sol.get()) else "") or {}
            # kazde Pico ma wlasny folder: mtnod.txt jest podpisany haslem jednego Pico
            self.s_cel.set(d.get("cel") or os.path.join(KATALOG, "serwer", re.sub(r"[^A-Za-z0-9.\-]", "_", k)[:20]))
            self.s_url.set(d.get("url") or "https://")
            self.s_adr.set(d.get("lora") or "")
            self.s_naz.set(self.nazwa(k))
            return True

        def nazwa(self, klucz):
            return (self.ust.get("nazwy") or {}).get(klucz or "", "")

        def zapisz_nazwe(self, klucz=None, nazwa=None):
            """Nazwa dla czlowieka przy ID Pico (albo przy samej soli, gdy ID nieznane)."""
            klucz, nazwa = klucz or self.profil_klucz(), (self.s_naz.get() if nazwa is None else nazwa).strip()
            if re.fullmatch(r"[0-9a-f]{12}|[0-9a-f]{32}", klucz) and nazwa != self.nazwa(klucz):
                self.zapamietaj("nazwy", {**(self.ust.get("nazwy") or {}), klucz: nazwa})

        def lista_pico(self):
            nazwy = self.ust.get("nazwy") or {}
            klucze = list(dict.fromkeys(list(sesje("_sol")) + [k for k, n in nazwy.items() if n]))
            return [self.Z_SIECI] + sorted((f"{nazwy.get(k) or 'bez nazwy'}  [{k}]" for k in klucze), key=str.lower)

        def wybrano_pico(self):
            """Wybor z listy wpisuje sol i ID - wtedy skrypt nie laczy sie z Pico."""
            self.zapisz_nazwe()
            m = re.search(r"\[([0-9a-f]+)\]$", self.s_kto.get())
            k = m.group(1) if m else ""
            self.s_id.set(k if len(k) == 12 else "")
            self.s_sol.set(k if len(k) == 32 else sesje("_sol").get(k, ""))
            self.profil_wczytaj()

        def profil_zapisz(self):
            self.profil_wczytaj()
            self.zapisz_nazwe()
            self.zapamietaj("serwery", {**(self.ust.get("serwery") or {}), self.profil_klucz(): {
                "cel": self.s_cel.get().strip(), "url": self.s_url.get().strip(), "lora": self.s_adr.get().strip().lstrip("@")}})

        def na_serwer(self, arg, pelna):
            """--przygotuj-serwer: te same pliki, ale do folderu dla serwera WWW zamiast do Pico."""
            def zle(t):
                messagebox.showerror("Serwer WWW", t, parent=self.root)
            if self.profil_wczytaj():
                return zle("Wybrane jest teraz inne Pico, więc zmienił się folder i adres serwera.\nSprawdź je i kliknij jeszcze raz.")
            cel, id_, sol = self.s_cel.get().strip(), self.s_id.get().strip(), self.s_sol.get().strip()
            if not cel:
                return zle("Podaj folder, do którego zapisać pliki.")
            if id_ and not re.fullmatch(r"[0-9a-fA-F]{12}", id_):
                return zle("ID Pico to 12 znaków 0-9 a-f (strona Pico u góry).")
            if sol and not re.fullmatch(r"[0-9a-fA-F]{32}", sol):
                return zle("Sól to 32 znaki 0-9 a-f (strona Pico u góry).")
            # Kazde przygotowanie = nowy piasek, a stara pelna instalacja ma konfiguracje zaszyfrowana poprzednim. Skrypt 1.08 powinien
            # ja usunac z mtnod.txt, ale zle liczy polozenie wpisu (12 zamiast 16 B) i ja zostawia - usuwa ja GUI.
            mt = os.path.join(cel, "mtnod.txt")
            if not pelna and ma_zaszyfrowana_konfiguracje(os.path.join(cel, "pelna.mtpk")):
                try:
                    with open(mt, "r", encoding="utf-8") as fh:
                        linie = fh.readlines()
                except (OSError, UnicodeDecodeError):
                    linie = []
                if any(x.startswith("pelna|") for x in linie):
                    if not self.potwierdz(
                            "Pełna instalacja w tym folderze", "W folderze jest pełna instalacja węzła z konfiguracją zaszyfrowaną poprzednim "
                            "piaskiem. Po tym przygotowaniu nie da się jej użyć, więc zniknie z listy. Trzeba będzie przygotować ją "
                            "ponownie.\n\nDobra kolejność: najpierw firmware Pico, na końcu pełna instalacja węzła.\n\nKontynuować?"):
                        return
                    try:                                    # podpis i tak powstaje od nowa za chwile
                        with open(mt, "w", encoding="utf-8", newline="\n") as fh:
                            fh.writelines(x for x in linie if not x.startswith("pelna|"))
                    except OSError as e:
                        return zle(f"Nie można zmienić pliku mtnod.txt: {e}")
            self.profil_zapisz()
            kto = (["--pico-id", id_] if id_ else []) + (["--sol", sol] if sol else [])
            if self.w_lora and self.w_lora.winfo_exists():
                self.w_lora.destroy()                       # stary piasek przestaje byc wazny
            self.lora = {"piasek": None, "typy": [], "pico": None, "czas": time.strftime("%Y-%m-%d %H:%M")}
            self.uruchom(["--przygotuj-serwer", cel] + arg + kto, po=self.okno_lora, ip=not kto)

        def okno_lora(self):
            """Gotowe komendy LoRa do skopiowania. Piasek nie jest nigdzie zapisywany - znika z zamknieciem programu."""
            if not self.lora or not self.lora["piasek"] or not self.lora["typy"]:
                return messagebox.showinfo("Komendy LoRa", "Najpierw przygotuj pliki - każde przygotowanie daje nowy piasek, "
                                           "który jest częścią komend.", parent=self.root)
            self.profil_wczytaj()
            if self.lora["pico"] is None:
                self.lora["pico"] = (self.profil, self.s_naz.get().strip())
            elif self.lora["pico"][0] != self.profil:
                return messagebox.showwarning("Komendy LoRa", f"Ostatnio przygotowane pliki są dla innego Pico ({self.lora['pico'][1] or self.lora['pico'][0]}). "
                                              "Wybierz je z listy albo przygotuj pliki dla obecnego.", parent=self.root)
            adr = self.s_adr.get().strip().lstrip("@")
            if adr and not re.fullmatch(r"[A-Za-z0-9_\-]{1,32}", adr):
                return messagebox.showerror("Komendy LoRa", "Adres LoRa Pico to np. 9a48 (4 ostatnie znaki numeru węzła) "
                                            "albo nazwa ustawiona na stronie Pico.", parent=self.root)
            self.profil_zapisz()
            if self.w_lora and self.w_lora.winfo_exists():
                self.w_lora.destroy()
            w = self.w_lora = tk.Toplevel(self.root)
            w.title("Komendy LoRa" + (f" - {self.s_naz.get().strip()}" if self.s_naz.get().strip() else ""))
            w.geometry(f"+{self.root.winfo_rootx() + 60}+{self.root.winfo_rooty() + 40}")
            w.transient(self.root)
            f = ttk.Frame(w, padding=14)
            f.pack(fill="both", expand=True)
            f.columnconfigure(0, weight=1)
            nr = iter(range(99))
            calosc = [f"Pico: {self.lora['pico'][1] or self.lora['pico'][0]}", f"Przygotowano: {self.lora['czas']}"]

            def do_schowka(b, t, napis):
                self.root.clipboard_clear()
                self.root.clipboard_append(t)
                b.config(text="Skopiowano")
                b.after(1500, lambda: b.winfo_exists() and b.config(text=napis))

            def opis(t):
                calosc.append(("\n" if t[:1].isdigit() else "") + t.strip())
                ttk.Label(f, text=t, wraplength=620, justify="left").grid(row=next(nr), column=0, columnspan=2, sticky="w", pady=(8, 2))

            def komenda(t):
                t = f"@{adr} {t}" if adr else t
                calosc.append(t)
                n = next(nr)
                e = ttk.Entry(f, width=70)
                e.insert(0, t)
                e.state(["readonly"])
                e.grid(row=n, column=0, sticky="ew", padx=(0, 6), pady=1)
                b = ttk.Button(f, text="Kopiuj", width=11)
                b.config(command=lambda: do_schowka(b, t, "Kopiuj"))
                b.grid(row=n, column=1)
            url = adres_mtnod(self.s_url.get())
            if not adr:
                opis("Komendy są bez adresu Pico. Gdy na stronie Pico jest \"Kilka Pico na kanale: tak\", wpisz w zakładce "
                     "\"Adres LoRa Pico\" i otwórz to okno ponownie - inaczej Pico ich nie wykona.")
            opis(f"1. Wgraj całą zawartość folderu na serwer WWW:\n{self.s_cel.get()}".replace(DOM, DOM_ZNAK))
            opis("2. Adres dla Pico - tylko za pierwszym razem albo po zmianie adresu:")
            if url:
                komenda("ADRES_URL:" + url)
            else:
                opis("     Wpisz \"Adres na serwerze\" (https://...) w zakładce i otwórz to okno ponownie.")
            nazwy = {"pelna": "pełna instalacja, kasuje cały flash węzła", "aktualizacja": "aktualizacja węzła, ustawienia zostają",
                     "pico": "program Pico"}
            opis("3. Pobranie - wyślij jedną, tę, której potrzebujesz:")
            for t in self.lora["typy"]:
                opis(f"     {nazwy.get(t, t)}")
                komenda(f"POBIERZ_INTERNET:{t}:{self.lora['piasek']}")
            opis("4. Gdy Pico potwierdzi pobranie:")
            komenda("AKTUALIZUJ_INTERNET")
            tekst = "\n".join(calosc) + "\n"
            opis("Piasek (6 znaków na końcu komendy pobrania) nie jest nigdzie zapisany. Skopiuj komendy, zanim zamkniesz program.")
            n = next(nr)
            wsz = ttk.Button(f, text="Kopiuj wszystko (do notatnika)", width=32)
            wsz.config(command=lambda: do_schowka(wsz, tekst, "Kopiuj wszystko (do notatnika)"))
            wsz.grid(row=n, column=0, sticky="w", pady=(10, 0))
            ttk.Button(f, text="Zamknij", command=w.destroy).grid(row=n, column=1, pady=(10, 0))

        def restart(self):
            if self.potwierdz("Restart Pico", f"Zrestartować Pico {self.ip.get().strip()}?"):
                self.uruchom(["--restart-pico"])

        def logi(self):
            f = self.nowy_folder_logow()
            self.uruchom(["--full-logi" if self.calosc.get() else "--logi", f])

        def dowolne(self):
            lista = self.podziel(self.inne.get())
            if lista:
                self.uruchom(lista)

        # ---- proces ----
        def uruchom(self, arg, po=None, ip=True):
            if self.proc or not self.sprawdz_skrypt():
                return
            obce = [x for x in (a.split("=", 1)[0] for a in arg if re.match(r"--?[a-z]", a)) if not self.zna(x)]
            if obce:
                return messagebox.showerror("Nieznana opcja", f"Ten skrypt nie zna: {', '.join(obce)}", parent=self.root)
            if ip and not any(x in ("--help", "-h", "--przyklady", "--version") for x in arg) and \
               not any(x == "--ip" or x.startswith("--ip=") for x in arg):
                ip = self.adres()
                if not ip:
                    return
                self.zapamietaj("ip", ip)
                arg = arg + ["--ip", ip]
            self.sledz = True
            self.po, self.przerywam, self.haslo_zle, self.kolor = po, False, False, None
            self.tmp = tempfile.mkdtemp(prefix="wf_gui_")
            znak = "@" + secrets.token_hex(16) + ":"
            env = dict(os.environ, PYTHONIOENCODING="utf-8:replace", PYTHONUNBUFFERED="1")
            env.update({ENV_ZNAK: znak, ENV_STOP: os.path.join(self.tmp, "stop")})
            self.ip_teraz = next((b if a == "--ip" else a[5:] for a, b in zip(arg, arg[1:] + [""])
                                  if a == "--ip" or a.startswith("--ip=")), "")
            bez_stanu = ("--restart-pico", "--przygotuj-serwer", "--zapisz", "--pokaz-konfiguracje", "--pokaz-pin")
            env[ENV_STAN] = "" if any(x.split("=")[0] in bez_stanu for x in arg) else self.ip_teraz
            for x in ("WYSLIJ_FW_VENV_GOTOWE", "WF_PO_AKTUALIZACJI"):
                env.pop(x, None)
            self.pisz(("\n" if self.t.index("end-1c") != "1.0" else "") + f"> {SKRYPT} " +
                      (subprocess.list2cmdline(arg) if os.name == "nt" else shlex.join(arg)), "info")
            try:
                self.proc = subprocess.Popen(
                    [python_konsolowy(), os.path.abspath(__file__), "--proces", self.skrypt] + arg,
                    stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, bufsize=0, env=env, cwd=KATALOG,
                    start_new_session=os.name != "nt", **BEZ_OKNA)
            except OSError as e:
                shutil.rmtree(self.tmp, ignore_errors=True)
                return self.pisz(f"[BLAD] Nie udało się uruchomić skryptu: {e}", "blad")
            self.praca(True)
            threading.Thread(target=self.czytaj, args=(self.proc, znak), daemon=True).start()

        def czytaj(self, proc, znak):
            """Osobny watek: wynik procesu -> kolejka (okno nie zamarza)."""
            s, dek = Strumien(znak), codecs.getincrementaldecoder("utf-8")("replace")
            while True:
                b = os.read(proc.stdout.fileno(), 65536)
                if not b:
                    break
                for z in s.dodaj(dek.decode(b)):
                    self.kolejka.put(z)
            self.kolejka.put(("koniec", proc.wait()))

        def odbieraj(self):
            try:
                for _ in range(500):
                    typ, x = self.kolejka.get_nowait()
                    if typ == "linia":
                        self.linia(x, True)
                    elif typ == "biezaca":
                        self.linia(x, False)
                    elif typ == "pytanie":
                        self.pytanie(x)
                    else:
                        self.koniec(x)
            except queue.Empty:
                pass
            self.root.after(50, self.odbieraj)

        def linia(self, x, gotowa):
            if gotowa and self.lora is not None:
                m = re.match(r"\s*PIASEK: ([A-Z0-9]{6})\b", x)
                if m:
                    self.lora["piasek"] = m.group(1)
                elif x.startswith("Potem LoRa:"):
                    self.lora["typy"] = re.findall(r"POBIERZ_INTERNET:(\w+):", x)
            if x.startswith("Zalogowano"):
                self.haslo_pewne = self.haslo_ost
            p = procent(x)
            if p is not None:
                self.pasek["value"] = p
                self.stan.config(text=f"{p}%")
            x = bez_kratek(x)
            if "Zle haslo" in x or "Pico odrzucilo haslo" in x:
                self.haslo_zle = True
                self.haslo.set("")
            if "[BLAD]" in x:
                self.kolor = "blad"
            elif "[UWAGA]" in x or x.lstrip().startswith("UWAGA:"):
                self.kolor = "uwaga"
            elif "[SUKCES]" in x:
                self.kolor = "ok"
            elif not x.startswith("        "):          # 8 spacji = ciag dalszy komunikatu ze znacznikiem
                self.kolor = None
            self.pisz(x, self.kolor, gotowa)

        def pisz(self, x, kolor=None, gotowa=True):
            """Ostatnia linia okna to linia biezaca - kazdy zapis ja nadpisuje, gotowa konczy sie nowa linia."""
            x = x.replace(DOM, DOM_ZNAK)                # sciezki bez nazwy uzytkownika
            self.t.config(state="normal")
            self.t.delete("end-1c linestart", "end-1c")
            if x.startswith("Stan Pico: "):              # kolor tylko przy pozycji z ostrzezeniem, nie cala linia
                for i, c in enumerate(x.split(" | ")):
                    kol = "blad" if "[AWARIA]" in c else "uwaga" if "[UWAGA]" in c else ""
                    self.t.insert("end-1c", (" | " if i else "") + c, (kol,) if kol else ())
                self.t.insert("end-1c", "\n" if gotowa else "")
            else:
                self.t.insert("end-1c", x + ("\n" if gotowa else ""), (kolor,) if kolor else ())
            self.t.config(state="disabled")
            if self.sledz:
                self.t.see("end")

        def wyczysc(self):
            self.t.config(state="normal")
            self.t.delete("1.0", "end")
            self.t.config(state="disabled")

        def odpowiedz(self, tekst):
            try:
                self.proc.stdin.write((tekst.replace("\r", "").replace("\n", "") + "\n").encode("utf-8"))
                self.proc.stdin.flush()
            except (OSError, AttributeError, ValueError):
                pass                                    # proces juz sie skonczyl

        def pytanie(self, q):
            if q["typ"] == "stan":
                id_ = sesje("_ip").get(self.ip_teraz)
                if id_ and q.get("nazwa") and not self.nazwa(id_):      # nazwy wpisanej recznie nie zmieniamy
                    self.zapisz_nazwe(id_, q["nazwa"])
                    if self.profil_klucz() == id_:
                        self.s_naz.set(q["nazwa"])
                return self.pokaz_stan(q["tekst"], self.ip_teraz)
            tekst = q["tekst"].strip()
            if q["typ"] == "haslo":
                h = self.haslo.get().strip()
                # "Powtorz haslo" (podpis plikow, bez logowania - literowki nikt nie wykryje): pytaj, dopoki haslo nie jest pewne
                powtorka = tekst.startswith("Powtorz")
                if powtorka and h != self.haslo_pewne:
                    h2 = self.okno_pytania("Hasło Pico", "Powtórz hasło. Nie sprawdza go teraz Pico, a z literówką "
                                           "odrzuciłoby przygotowane pliki.", None, True)
                    if h2 is not None and h2.strip() == h:
                        self.haslo_pewne = h
                    return self.odpowiedz(h2 or "")
                if not h or self.haslo_zle:
                    h = self.okno_pytania("Hasło Pico", ("Złe hasło. Spróbuj ponownie.\n\n" if self.haslo_zle else "") + tekst.rstrip(":"),
                                          None, True)
                    self.haslo_zle = False
                    if h:
                        self.haslo.set(h)               # sesja Pico przepada po jego restarcie - haslo moze byc jeszcze potrzebne
                self.haslo_ost = h
                return self.odpowiedz(h or "")
            self.linia(q["tekst"], True)
            prz = przyciski_pytania(tekst)
            czysty = re.sub(r"\s*(\[[tT]/[nN]\]|\([^)]*\w = [^)]*\))\s*", "", tekst).rstrip(": ")
            if prz:
                czysty = czysty.replace("i nacisnij Enter", "i kliknij Dalej")
            o = self.okno_pytania("Pytanie skryptu", czysty, prz, False)
            if o is None:                               # zamkniete okienko = odpowiedz bezpieczna
                o = next((k for _, k in prz or [] if k in ("n", "q")), "")
            napis = next((n for n, k in prz or [] if k == o), o)
            self.pisz(f"  -> {napis}", "info")
            self.odpowiedz(o)

        def okno_pytania(self, tytul, tekst, przyciski, ukryte, pilnuj=True):
            """Okienko modalne; zwraca odpowiedz albo None po zamknieciu (takze gdy skrypt skonczyl prace w tym czasie)."""
            w = self.pytanie_okno = tk.Toplevel(self.root)
            w.title(tytul)
            w.transient(self.root)
            w.resizable(False, False)
            wynik = {"o": None}

            def daj(o):
                wynik["o"] = o
                w.destroy()
            f = ttk.Frame(w, padding=14)
            f.pack()
            # ostrzezenia wypisane tuz przed pytaniem widac tez w oknie wyniku
            ttk.Label(f, text=tekst, wraplength=440, justify="left").pack(anchor="w")
            dol = ttk.Frame(f)
            if przyciski:
                for n, o in przyciski:
                    ttk.Button(dol, text=n, command=lambda o=o: daj(o)).pack(side="left", padx=(6, 0))
                fokus = dol.winfo_children()[-1 if przyciski[0][0] == "Tak" else 0]
            else:
                rz = ttk.Frame(f)
                rz.pack(fill="x", pady=(10, 0))
                fokus = ttk.Entry(rz, width=40, show="*" if ukryte else "")
                fokus.pack(side="left", fill="x", expand=True)
                if ukryte:
                    self.oko(rz, fokus).pack(side="left", padx=(6, 0))
                fokus.bind("<Return>", lambda e: daj(fokus.get()))
                ttk.Button(dol, text="OK", command=lambda: daj(fokus.get())).pack(side="left", padx=(6, 0))
                ttk.Button(dol, text="Anuluj", command=w.destroy).pack(side="left", padx=(6, 0))
            dol.pack(anchor="e", pady=(12, 0))
            w.bind("<Escape>", lambda e: w.destroy())
            w.update_idletasks()
            w.geometry(f"+{self.root.winfo_rootx() + max(0, (self.root.winfo_width() - w.winfo_reqwidth()) // 2)}"
                       f"+{self.root.winfo_rooty() + 120}")
            w.wait_visibility()
            w.grab_set()
            fokus.focus_set()

            def czy_zyje():                             # np. blad skryptu w tle - okienko nie ma na co czekac
                if w.winfo_exists():
                    if self.proc is None or self.proc.poll() is not None:
                        w.destroy()
                    else:
                        w.after(300, czy_zyje)
            if pilnuj:
                czy_zyje()
            self.root.wait_window(w)
            return wynik["o"]

        def praca(self, trwa):
            self.trwa = trwa
            for b in self.b_start:
                self.stan_pola(b, not trwa)
            self.stop_stan(trwa)
            if trwa:
                self.pasek["value"] = 0
                self.stan.config(text="Pracuję...")

        def koniec(self, kod):
            for s in (self.proc.stdin, self.proc.stdout):
                try:
                    s.close()
                except OSError:
                    pass
            self.proc = None
            shutil.rmtree(self.tmp, ignore_errors=True)
            self.praca(False)
            if self.przerywam:
                self.stan.config(text="Przerwano")
            elif kod == 0:
                self.stan.config(text="Gotowe")
            else:
                self.stan.config(text="Błąd - szczegóły powyżej")
            self.sprawdz_skrypt()                       # skrypt mogl sie zaktualizowac z Pico
            self.odswiez_logi(najnowszy=True)
            po, self.po = self.po, None
            if po and kod == 0:
                po()

        def stop_stan(self, wl):
            self.b_stop.config(state="normal" if wl else "disabled", bg="#c0392b" if wl else "#dddddd",
                               cursor="hand2" if wl else "")

        def ctrl_c(self, zdarzenie):
            """Ctrl+C przerywa jak w konsoli, chyba ze cos jest zaznaczone - wtedy zwykle kopiowanie."""
            w = zdarzenie.widget
            try:
                zazn = bool(w.tag_ranges("sel")) if isinstance(w, tk.Text) else w.selection_present()
            except (AttributeError, tk.TclError):
                zazn = False
            if self.proc and not self.przerywam and not zazn:
                self.przerwij()

        def przerwij(self):
            if not self.proc:
                return
            self.przerywam = True
            self.stop_stan(False)
            self.stan.config(text="Przerywam...")
            if self.pytanie_okno and self.pytanie_okno.winfo_exists():
                self.pytanie_okno.destroy()             # skrypt czekal na odpowiedz
            try:
                with open(os.path.join(self.tmp, "stop"), "w"):
                    pass
            except OSError:
                pass
            proc = self.proc
            self.root.after(6000, lambda: self.zabij(proc))     # skrypt czeka na siec i nie reaguje - zakoncz na sile

        def zabij(self, proc):
            if proc.poll() is not None:
                return
            if os.name == "nt":
                subprocess.call(["taskkill", "/F", "/T", "/PID", str(proc.pid)], stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL, **BEZ_OKNA)
            else:
                try:
                    os.killpg(proc.pid, signal.SIGKILL)
                except OSError:
                    pass

        def zamknij(self):
            if self.proc:
                if not messagebox.askyesno("Zamknąć?", "Skrypt jeszcze pracuje. Przerwać go i zamknąć okno?\n\n"
                                           "Wgrywanie, które Pico już zaczęło, będzie na Pico trwało dalej.",
                                           icon="warning", default="no", parent=self.root):
                    return
                if self.proc:
                    self.przerwij()
                    try:
                        self.proc.wait(3)
                    except subprocess.TimeoutExpired:
                        self.zabij(self.proc)
                    shutil.rmtree(self.tmp, ignore_errors=True)
            if self.root.state() == "normal" and not self.pelne():
                self.wymiary = self.root.geometry()
            self.zapamietaj("okno", {"wymiary": self.wymiary, "pelne": self.pelne()})
            self.root.destroy()

    if os.name == "nt":
        try:                                            # ostry tekst przy skalowaniu ekranu
            import ctypes
            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except Exception:
            pass
    try:
        root = tk.Tk()
    except tk.TclError as e:
        komunikat_startowy(f"Nie można otworzyć okna ({e}). Na serwerze bez ekranu używaj {SKRYPT}.")
    if os.name != "nt" and "clam" in ttk.Style().theme_names():
        ttk.Style().theme_use("clam")
        ttk.Style().configure("Horizontal.TProgressbar", background="#3a7bd5")
    Okno(root)
    root.mainloop()


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--proces":
        proces_potomny(sys.argv[2], sys.argv[3:])
    else:
        # Windows, dwuklik na .py: otwiera sie tez czarne okno konsoli - przejscie na pythonw.exe je zamyka
        pyw = os.path.join(os.path.dirname(sys.executable), "pythonw.exe")
        if os.name == "nt" and os.path.basename(sys.executable).lower() == "python.exe" and os.path.isfile(pyw):
            import subprocess
            subprocess.Popen([pyw, os.path.abspath(__file__)])
        else:
            okno()
