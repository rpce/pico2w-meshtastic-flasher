#!/usr/bin/env python3
"""Po kazdej kompilacji (hook Arduino IDE): kopia szkicu i wyniku kompilacji do wskazanego folderu,
w podfolderze z wersja, data i godzina, np. D:\\Kopie\\pico2w\\v0.85_2026-12-02_21-30-05\\
Kopiuje pliki z folderu szkicu (.ino, .h, .py, .md, drzewo.html ...) i z jego podfolderow narzedzia i strona (od 1.02.v) oraz .elf/.bin/.uf2/.map z kompilacji.
Od 0.95: dodatkowo podfolder release\\ z plikami do wydania na GitHubie:
pico2w_flasher_<wersja>.uf2, pico2w_flasher_<wersja>.bin, pico2w_flasher_<wersja>_elf.zip (.elf skompresowany)
i (od 0.96) wyslij_firmware.py z narzedzia.
Od 0.97.b: litera poprawki (#define PICO_POPR) w nazwie folderu i plikow: v0.97.e_..., pico2w_flasher_0.97.e.bin;
kontrola wersji skryptu dalej bez litery (skrypt 0.97 pasuje do kazdej poprawki 0.97), z ostrzezeniem, gdy jego wersja rozni sie od programu.
Nowa kopia powstaje tylko, gdy cos sie zmienilo od ostatniej (sama ponowna kompilacja nie tworzy duplikatu).
Od 1.02.r: dziala tez dla innych szkicow (np. rejestrator fnac28_rejestrator) - zamiast konczyc sie bez kopii,
robi kopie w folderze obok kopii flashera: <folder_nadrzedny>\\fw-<nazwa_szkicu>\\v<wersja>_<data>\\
(np. D:\\fw-pico2w -> D:\\fw-fnac28_rejestrator\\v0.01.c_...) (wersja z linii "WERSJA PLIKU:" na poczatku .ino),
z podfolderem release\\ (<nazwa_szkicu>_<wersja>.uf2 / .bin / _elf.zip). Kopie flashera bez zmian (wprost w <folder_kopii>).
Od 1.02.r: wifi_dane.h kopiowany z zamaskowanymi danymi logowania ("***", oprocz strefy czasowej).
Hook w platform.local.txt dziala dla KAZDEGO szkicu, wiec ten plik musi byc w podfolderze narzedzia kazdego szkicu.
Uzycie: python kopia_build.py <build.path> <build.project_name> <build.source.path> <folder_kopii> [ile_trzymac]
Od 1.09.s-t1: jezyk w nazwach (linia "#define JEZYK_EN 0/1" w .ino): folder v1.09.s_PL_<data> / v1.09.s_EN_<data>,
pliki pico2w_flasher_1.09.s_PL.bin, ..._EN_elf.zip; osobny znacznik ostatniej kopii dla EN (.ostatnia_kopia_en),
zeby kompilacje PL i EN na przemian nie robily duplikatow. Szkic bez JEZYK_EN - nazwy jak dawniej (bez jezyka).
Usuwanie starych kopii sortuje po dacie z nazwy folderu (niezaleznie od dopisku jezyka).
Nigdy nie zatrzymuje kompilacji (zawsze kod 0)."""
import os, sys, shutil, hashlib, datetime, re

POMIN = (".ffs_batch", ".ffs_gui", ".tmp", ".bak", ".zopfli_proba")
POMIN_NAZWY = ()
MASKUJ = ("wifi_dane.h",)                                              # dane logowania - kopiowane z zamaskowanymi wartosciami


def zamaskuj(tekst):
    """Dane logowania (SSID, hasla, nazwa AP ...) -> "***"; uklad pliku i nazwy zostaja.
    Niezalezne od projektu: maskuje kazda wartosc tekstowa #define oprocz strefy czasowej (STREFA / TZ)."""
    import re
    def zm(m):
        return m.group(0) if re.search(r"STREFA|TZ", m.group(2), re.I) else m.group(1) + '"***"'
    return re.sub(r'(#define\s+(\w+)\s+)"[^"\n]*"', zm, tekst)


def kopiuj(p, q):
    if os.path.basename(p).lower() in MASKUJ:
        t = open(p, encoding="utf-8", errors="replace").read()
        open(q, "w", encoding="utf-8", newline="").write(zamaskuj(t))
    else:
        shutil.copy2(p, q)


def inny_szkic(bp, proj, src, cel, trzymaj):
    """Kopia dowolnego innego szkicu: <nadrzedny>\\fw-<nazwa>\\v<wersja>_<data>\\ + release\\."""
    import re, zipfile
    nazwa = proj[:-4] if proj.lower().endswith(".ino") else proj
    ino = os.path.join(src, nazwa + ".ino")
    if not os.path.isfile(ino):
        return
    pliki = []
    for kat, prefiks in ((src, ""), (os.path.join(src, "narzedzia"), "narzedzia")):
        if not os.path.isdir(kat):
            continue
        for n in sorted(os.listdir(kat)):
            p = os.path.join(kat, n)
            if os.path.isfile(p) and not n.lower().endswith(POMIN) and n.lower() not in POMIN_NAZWY:
                pliki.append((p, os.path.join(prefiks, n) if prefiks else n))
    for ext in (".elf", ".bin", ".uf2", ".map"):
        p = os.path.join(bp, proj + ext)
        if os.path.isfile(p):
            pliki.append((p, os.path.join("build", proj + ext)))
    h = hashlib.sha256()
    for p, n in pliki:
        if n.endswith((".elf", ".map", ".uf2")):
            continue
        h.update(n.encode()); h.update(open(p, "rb").read())
    odcisk = h.hexdigest()
    cel = os.path.join(os.path.dirname(os.path.normpath(cel)), "fw-" + nazwa)   # obok folderu flashera, np. D:\\fw-fnac28_rejestrator
    os.makedirs(cel, exist_ok=True)
    znacznik = os.path.join(cel, ".ostatnia_kopia")
    if os.path.isfile(znacznik) and open(znacznik).read().strip() == odcisk:
        print(f"kopia_build: {nazwa} bez zmian od ostatniej kopii - pomijam")
        return
    m = re.search(r"WERSJA PLIKU:\s*([0-9A-Za-z._-]+)", open(ino, encoding="utf-8", errors="replace").read(2000))
    wer = m.group(1) if m else "x"
    d = os.path.join(cel, f"v{wer}_{datetime.datetime.now().strftime('%Y-%m-%d_%H-%M-%S')}")
    for p, n in pliki:
        q = os.path.join(d, n)
        os.makedirs(os.path.dirname(q), exist_ok=True)
        kopiuj(p, q)
    open(znacznik, "w").write(odcisk)
    print(f"kopia_build: kopia {len(pliki)} plikow -> {d}")
    rel = os.path.join(d, "release"); os.makedirs(rel, exist_ok=True)
    baza = f"{nazwa}_{wer}"
    for ext in (".uf2", ".bin"):
        p = os.path.join(bp, proj + ext)
        if os.path.isfile(p):
            shutil.copy2(p, os.path.join(rel, baza + ext))
    p = os.path.join(bp, proj + ".elf")
    if os.path.isfile(p):
        with zipfile.ZipFile(os.path.join(rel, baza + "_elf.zip"), "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            z.write(p, baza + ".elf")
    print(f"kopia_build: do wydania -> {rel}")
    if trzymaj > 0:
        kopie = sorted((x for x in os.listdir(cel) if os.path.isdir(os.path.join(cel, x)) and x.startswith("v") and "_" in x),
                       key=lambda x: x.split("_", 1)[1])
        for x in kopie[:-trzymaj]:
            shutil.rmtree(os.path.join(cel, x), ignore_errors=True)
            print(f"kopia_build: usunieto stara kopie {nazwa}\\{x}")

try:
    bp, proj, src, cel = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
    trzymaj = int(sys.argv[5]) if len(sys.argv) > 5 else 0            # 0 = trzymaj wszystkie
    if not os.path.isfile(os.path.join(src, "pico2w_flasher_meshtastic.ino")):
        inny_szkic(bp, proj, src, cel, trzymaj)                        # od 1.02.r: inny szkic - kopia w podfolderze
        sys.exit(0)

    pliki = []                                                         # (sciezka zrodlowa, nazwa w kopii)
    for n in sorted(os.listdir(src)):
        p = os.path.join(src, n)
        if os.path.isfile(p) and not n.lower().endswith(POMIN) and n.lower() not in POMIN_NAZWY:
            pliki.append((p, n))
    for pod in ("narzedzia", "strona"):                                # od 0.90 narzedzia, od 1.02.v strona (zrodlo strony WWW)
        nd = os.path.join(src, pod)
        if os.path.isdir(nd):
            for n in sorted(os.listdir(nd)):
                p = os.path.join(nd, n)
                if os.path.isfile(p) and not n.lower().endswith(POMIN):
                    pliki.append((p, os.path.join(pod, n)))
    for ext in (".elf", ".bin", ".uf2", ".map"):
        p = os.path.join(bp, proj + ext)
        if os.path.isfile(p):
            pliki.append((p, os.path.join("build", proj + ext)))

    # odcisk zawartosci: kod zrodlowy + program (.bin); .elf/.map zmieniaja sie razem z .bin
    h = hashlib.sha256()
    for p, n in pliki:
        if n.endswith((".elf", ".map", ".uf2")) or n in ("DRZEWO.md", "drzewo.html"):   # generowane przy kompilacji
            continue
        h.update(n.encode()); h.update(open(p, "rb").read())
    odcisk = h.hexdigest()

    tino = open(os.path.join(src, "pico2w_flasher_meshtastic.ino"), encoding="utf-8", errors="replace").read()
    mj = re.search(r"^#define\s+JEZYK_EN\s+(\d)", tino, re.M)               # od 1.09.s-t1: jezyk w nazwach
    jez = ("EN" if mj.group(1) == "1" else "PL") if mj else ""
    sjez = "_" + jez if jez else ""

    os.makedirs(cel, exist_ok=True)
    znacznik = os.path.join(cel, ".ostatnia_kopia" + ("_en" if jez == "EN" else ""))
    if os.path.isfile(znacznik) and open(znacznik).read().strip() == odcisk:
        print(f"kopia_build: bez zmian od ostatniej kopii{(' ' + jez) if jez else ''} - pomijam")
        sys.exit(0)

    m = re.search(r'#define\s+PICO_VER\s+"([^"]+)"', tino)
    wer = m.group(1) if m else "x"
    mp = re.search(r'#define\s+PICO_POPR\s+"([^"]*)"', tino)
    werp = wer + ("." + mp.group(1) if mp and mp.group(1) else "")    # od 0.97.b: z litera poprawki (0.97.e) - w nazwach folderu i plikow
    teraz = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    d = os.path.join(cel, f"v{werp}{sjez}_{teraz}")
    for p, n in pliki:
        q = os.path.join(d, n)
        os.makedirs(os.path.dirname(q), exist_ok=True)
        kopiuj(p, q)
    open(znacznik, "w").write(odcisk)
    print(f"kopia_build: kopia {len(pliki)} plikow -> {d}")

    # od 0.95: pliki do wydania z wersja w nazwie (build\ zostaje bez zmian - adres.py i porownania)
    import zipfile
    rel = os.path.join(d, "release"); os.makedirs(rel, exist_ok=True)
    baza = f"pico2w_flasher_{werp}{sjez}"
    for ext in (".uf2", ".bin"):
        p = os.path.join(bp, proj + ext)
        if os.path.isfile(p):
            shutil.copy2(p, os.path.join(rel, baza + ext))
    p = os.path.join(bp, proj + ".elf")
    if os.path.isfile(p):
        with zipfile.ZipFile(os.path.join(rel, baza + "_elf.zip"), "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            z.write(p, baza + ".elf")
    # od 0.96: skrypt do wydania (z narzedzia\) - z kontrola wersji wzgledem programu
    # od 1.09.t: obie wersje jezykowe (wyslij_firmware.py PL, send_firmware.py EN - generowane z skrypt_zrodlo.py)
    for nazwa_skr in ("wyslij_firmware.py", "send_firmware.py"):
        p = os.path.join(src, "narzedzia", nazwa_skr)
        if os.path.isfile(p):
            ms = re.search(r'^WERSJA = "([^"]+)"', open(p, encoding="utf-8", errors="replace").read(), re.M)
            ws = ms.group(1) if ms else "?"
            shutil.copy2(p, os.path.join(rel, nazwa_skr))
            if ws != wer:
                print(f"kopia_build: UWAGA - {nazwa_skr} ma wersje {ws}, a program {wer} (podmien skrypt w narzedzia)")
        elif nazwa_skr == "wyslij_firmware.py":
            print("kopia_build: UWAGA - brak narzedzia\\wyslij_firmware.py - wydanie bez skryptu")
    print(f"kopia_build: do wydania -> {rel}")

    if trzymaj > 0:                                                    # usun najstarsze ponad limit
        kopie = sorted((x for x in os.listdir(cel) if os.path.isdir(os.path.join(cel, x)) and x.startswith("v") and "_" in x),
                       key=lambda x: (re.search(r"\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d", x) or re.search("", x)).group(0))   # od najstarszej (po dacie z nazwy, nie po wersji ani jezyku)
        for x in kopie[:-trzymaj]:
            shutil.rmtree(os.path.join(cel, x), ignore_errors=True)
            print(f"kopia_build: usunieto stara kopie {x}")
except SystemExit:
    raise
except Exception as e:
    print(f"kopia_build: {e} - pomijam")
sys.exit(0)
