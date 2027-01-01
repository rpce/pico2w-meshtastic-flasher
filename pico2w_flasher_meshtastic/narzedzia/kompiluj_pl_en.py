"""kompiluj_pl_en.py - kompilacja Pico2W flashera w dwoch jezykach naraz (od 1.09.s-t1).

Uzycie (z folderu szkicu albo skadkolwiek):
    python narzedzia/kompiluj_pl_en.py                 wersja PL i EN
    python narzedzia/kompiluj_pl_en.py --tylko pl      tylko PL (albo: --tylko en)
    python narzedzia/kompiluj_pl_en.py --wyjscie D:\\fw-pico2w\\pl_en

Co robi:
  1. sprawdz_tlumaczenie.py - przy bledzie (formaty, frazy chronione) nic nie kompiluje,
  2. PL: kompiluje folder szkicu tak, jak jest (w .ino musi byc #define JEZYK_EN 0),
  3. EN: kopiuje szkic do folderu tymczasowego, zmienia JEZYK_EN na 1 i kompiluje kopie
     (oryginal zostaje nietkniety; kopia jest kasowana po kompilacji, bo zawiera private.key),
  4. binarki (.bin, .bin.signed, .uf2, .elf, .map) -> <wyjscie>\\pl i <wyjscie>\\en, z jezykiem w nazwie:
     pico2w_flasher_meshtastic_PL.ino.bin, pico2w_flasher_meshtastic_EN.ino.uf2 itd.,
     pelny przebieg kompilacji -> <wyjscie>\\kompilacja_pl.log / kompilacja_en.log,
  5. rozmiar obu .bin wzgledem limitu 1 040 384 B i kontrola, ze EN naprawde jest EN.

Hooki z platform.local.txt (zrob_zasoby, zrob_drzewo, rozmiar_bin, kopia_build) dzialaja tak samo jak w IDE.
Kompilator: arduino-cli wbudowany w Arduino IDE 2 (szukany sam) albo wskazany zmienna ARDUINO_CLI.
Nie uruchamiac w trakcie kompilacji w IDE.

UWAGA: folder wynikow zawiera .elf i .map ze sciezkami komputera - nie publikowac, nie commitowac
(domyslny folder "wyniki" dopisac do .gitignore).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

WERSJA = "1.10"
FQBN = "rp2040:rp2040:rpipico2w:flash=4194304_3014656,usbstack=tinyusb_host"
LIMIT = 1040384
PROJ = "pico2w_flasher_meshtastic"
ZNACZNIK_EN = b"%s EN (kompilacja"              # tekst zdarzenia wersji tylko w binarce EN
POMIN = ("analiza", "wyniki", ".git", "__pycache__", "build")
RX_DEF = re.compile(r"^(#define JEZYK_EN\s+)(\d)", re.M)
POKAZ = ("zrob_zasoby", "DRZEWO.md", "Program .bin", "UWAGA", "kopia_build", "Szkic u", "Sketch uses",
         "Zmienne globalne", "Global variables", "error:", "BLAD", "Error ", "Compiling ", "Kompilowanie", "Linking")
POMIN_LINIE = ("arm-none-eabi", "cmd /c ", "python \"", "Using ", "Użycie", "Uzycie", "Alternatives", "ResolveLibrary", "-> candidates")


def znajdz_cli():
    p = os.environ.get("ARDUINO_CLI")
    if p and os.path.isfile(p):
        return p
    p = shutil.which("arduino-cli")
    if p:
        return p
    kandydaci = []
    for zm in ("LOCALAPPDATA", "ProgramFiles", "ProgramFiles(x86)"):
        baza = os.environ.get(zm)
        if not baza:
            continue
        pod = os.path.join("Programs", "Arduino IDE") if zm == "LOCALAPPDATA" else "Arduino IDE"
        kandydaci.append(os.path.join(baza, pod, "resources", "app", "lib", "backend", "resources", "arduino-cli.exe"))
    for k in kandydaci:
        if os.path.isfile(k):
            return k
    sys.exit("BLAD: nie znaleziono arduino-cli. Ustaw zmienna ARDUINO_CLI na pelna sciezke do arduino-cli.exe\n"
             "(zwykle %LOCALAPPDATA%\\Programs\\Arduino IDE\\resources\\app\\lib\\backend\\resources\\arduino-cli.exe)")


def kopiuj_szkic(szkic, tmp):
    """Od 1.09.t: do kopii EN tylko to, czego potrzebuje kompilacja - pliki z folderu szkicu (bez podfolderow)
    oraz narzedzia\\ i strona\\. Duze podfoldery (kopie, dokumentacja, pakiety) nie sa kopiowane - szybciej i mniej pracy dla antywirusa."""
    os.makedirs(tmp, exist_ok=True)
    for n in os.listdir(szkic):
        p = os.path.join(szkic, n)
        if os.path.isfile(p):
            shutil.copy2(p, os.path.join(tmp, n))
    for pod in ("narzedzia", "strona"):
        z = os.path.join(szkic, pod)
        if os.path.isdir(z):
            shutil.copytree(z, os.path.join(tmp, pod), ignore=shutil.ignore_patterns(*POMIN))


def jezyk_w(ino):
    with open(ino, encoding="utf-8") as f:
        m = RX_DEF.search(f.read())
    if not m:
        sys.exit("BLAD: w %s brak linii '#define JEZYK_EN 0/1' (szkic starszy niz 1.09.s-t1?)" % ino)
    return int(m.group(2))


def kompiluj(cli, szkic, wyj, nazwa):
    os.makedirs(wyj, exist_ok=True)
    for st in os.listdir(wyj):                          # stare wyniki - zeby nie pomylic z nowymi
        if st.startswith(PROJ):
            os.remove(os.path.join(wyj, st))
    log = os.path.join(os.path.dirname(wyj), "kompilacja_%s.log" % nazwa)
    print("\n=== %s: kompilacja (%s) ===" % (nazwa.upper(), szkic))
    print("  (trwa od kilkudziesieciu sekund do kilku minut; postep na zywo: %s)" % log, flush=True)
    cmd = [cli, "compile", "-v", "--fqbn", FQBN, "--output-dir", wyj, szkic]   # -v: widac wyjscie hookow i postep
    with open(log, "w", encoding="utf-8", errors="replace", buffering=1) as fl:   # buffering=1: log zapisywany na biezaco (podglad Get-Content -Wait)
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, encoding="utf-8", errors="replace")
        t0 = time.time()
        for wiersz in p.stdout:
            dt = time.time() - t0                       # od 1.09.t: czas od startu kompilacji - widac, ktory krok trwa
            fl.write("[%6.1f s] %s" % (dt, wiersz))
            if any(s in wiersz for s in POKAZ) and not any(s in wiersz for s in POMIN_LINIE):
                print("  [%5.0f s] %s" % (dt, wiersz.rstrip()), flush=True)
        kod = p.wait()
    if kod:
        print("BLAD: kompilacja %s nie powiodla sie (kod %d) - caly przebieg w %s" % (nazwa.upper(), kod, log))
        return None
    sufiks = "_" + nazwa.upper()                       # jezyk w nazwie: PROJ.ino.bin -> PROJ_PL.ino.bin
    for st in os.listdir(wyj):
        if st.startswith(PROJ + ".ino"):
            os.replace(os.path.join(wyj, st), os.path.join(wyj, PROJ + sufiks + st[len(PROJ):]))
    binp = os.path.join(wyj, PROJ + sufiks + ".ino.bin")
    if not os.path.isfile(binp):
        print("BLAD: brak %s po kompilacji" % binp)
        return None
    return binp


def main():
    ap = argparse.ArgumentParser(description="Kompilacja Pico2W flashera PL i EN")
    ap.add_argument("--szkic", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    ap.add_argument("--wyjscie", default=None, help="folder wynikow (domyslnie <szkic>\\wyniki)")
    ap.add_argument("--tylko", choices=("pl", "en"), default=None)
    a = ap.parse_args()

    szkic = os.path.abspath(a.szkic)
    ino = os.path.join(szkic, PROJ + ".ino")
    if not os.path.isfile(ino):
        sys.exit("BLAD: brak %s" % ino)
    wyj = os.path.abspath(a.wyjscie or os.path.join(szkic, "wyniki"))
    cli = znajdz_cli()
    jezyki = [a.tylko] if a.tylko else ["pl", "en"]

    if jezyk_w(ino) != 0:
        sys.exit("BLAD: w %s jest '#define JEZYK_EN 1' - przywroc 0 (wersje EN skrypt robi sam na kopii)" % ino)

    print("kompiluj_pl_en %s: arduino-cli = %s" % (WERSJA, cli))
    spr = os.path.join(szkic, "narzedzia", "sprawdz_tlumaczenie.py")
    if os.path.isfile(spr):
        if subprocess.call([sys.executable, spr, szkic]):
            sys.exit("BLAD: sprawdz_tlumaczenie zglosil bledy - nic nie kompiluje")
    else:
        print("UWAGA: brak narzedzia\\sprawdz_tlumaczenie.py - kontrola tlumaczenia pominieta")

    wyniki = {}
    if "pl" in jezyki:
        wyniki["pl"] = kompiluj(cli, szkic, os.path.join(wyj, "pl"), "pl")

    if "en" in jezyki:
        tmp = os.path.join(tempfile.gettempdir(), "pico2w_en", PROJ)
        znacznik = os.path.join(os.path.dirname(tmp), ".kompiluj_pl_en")      # od 1.09.t: ochrona przed dwoma uruchomieniami naraz
        token = "%d-%f" % (os.getpid(), time.time())
        if os.path.isfile(znacznik) and time.time() - os.path.getmtime(znacznik) < 1800:
            sys.exit("BLAD: inna kompilacja EN trwa albo zostala przerwana mniej niz 30 min temu (%s).\n"
                     "Jesli zadna nie trwa (Menedzer zadan: python, arduino-cli), usun folder %s i uruchom ponownie."
                     % (znacznik, os.path.dirname(tmp)))
        nasz = False
        try:
            if os.path.isdir(tmp):
                shutil.rmtree(tmp)
            os.makedirs(os.path.dirname(tmp), exist_ok=True)
            with open(znacznik, "w") as f:
                f.write(token)
            nasz = True
            kopiuj_szkic(szkic, tmp)
            ino_en = os.path.join(tmp, PROJ + ".ino")
            with open(ino_en, encoding="utf-8") as f:
                t = f.read()
            t, n = RX_DEF.subn(r"\g<1>1", t, count=1)
            if n != 1:
                sys.exit("BLAD: nie udalo sie ustawic JEZYK_EN 1 w kopii")
            with open(ino_en, "w", encoding="utf-8", newline="") as f:
                f.write(t)
            wyniki["en"] = kompiluj(cli, tmp, os.path.join(wyj, "en"), "en")
        finally:
            try:                                                        # kasuje tylko swoja kopie (nie cudza, gdy ktos uruchomil drugi raz)
                swoja = nasz and open(znacznik).read() == token
            except OSError:
                swoja = False
            if swoja:
                shutil.rmtree(os.path.dirname(tmp), ignore_errors=True)  # kopia z private.key - kasowana po kompilacji

    print("\n=== Podsumowanie ===")
    blad = False
    for j in jezyki:
        b = wyniki.get(j)
        if not b:
            print("  %s: BLAD kompilacji" % j.upper()); blad = True; continue
        r = os.path.getsize(b)
        with open(b, "rb") as f:
            jest_en = ZNACZNIK_EN in f.read()
        ok_jez = jest_en == (j == "en")
        print("  %s: .bin %d B z %d B, wolne %d B%s%s" % (
            j.upper(), r, LIMIT, LIMIT - r,
            "" if r <= LIMIT else "  <-- ZA DUZY",
            "" if ok_jez else "  <-- BLAD: binarka nie jest w jezyku %s" % j.upper()))
        if r > LIMIT or not ok_jez:
            blad = True
        elif LIMIT - r < 4096:
            print("      (zapas ponizej 4096 B)")
    if len(wyniki) == 2 and all(wyniki.values()):
        print("  roznica EN - PL: %+d B" % (os.path.getsize(wyniki["en"]) - os.path.getsize(wyniki["pl"])))
    print("  wyniki: %s" % wyj)
    sys.exit(1 if blad else 0)


if __name__ == "__main__":
    main()
