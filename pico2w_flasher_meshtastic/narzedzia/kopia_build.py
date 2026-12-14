#!/usr/bin/env python3
"""Po kazdej kompilacji (hook Arduino IDE): kopia szkicu i wyniku kompilacji do wskazanego folderu,
w podfolderze z wersja, data i godzina, np. D:\\Kopie\\pico2w\\v0.85_2026-12-02_21-30-05\\
Kopiuje pliki z folderu szkicu (.ino, .h, .py, .md, drzewo.html ...) i z jego podfolderu narzedzia oraz .elf/.bin/.uf2/.map z kompilacji.
Od 0.95: dodatkowo podfolder release\\ z plikami do wydania na GitHubie:
pico2w_flasher_<wersja>.uf2, pico2w_flasher_<wersja>.bin, pico2w_flasher_<wersja>_elf.zip (.elf skompresowany)
i (od 0.96) wyslij_firmware.py z narzedzia.
Od 0.97.b: litera poprawki (#define PICO_POPR) w nazwie folderu i plikow: v0.97.e_..., pico2w_flasher_0.97.e.bin;
kontrola wersji skryptu dalej bez litery (skrypt 0.97 pasuje do kazdej poprawki 0.97), z ostrzezeniem, gdy jego wersja rozni sie od programu.
Nowa kopia powstaje tylko, gdy cos sie zmienilo od ostatniej (sama ponowna kompilacja nie tworzy duplikatu).
Uzycie: python kopia_build.py <build.path> <build.project_name> <build.source.path> <folder_kopii> [ile_trzymac]
Nigdy nie zatrzymuje kompilacji (zawsze kod 0)."""
import os, sys, shutil, hashlib, datetime

POMIN = (".ffs_batch", ".ffs_gui", ".tmp", ".bak")

try:
    bp, proj, src, cel = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
    trzymaj = int(sys.argv[5]) if len(sys.argv) > 5 else 0            # 0 = trzymaj wszystkie
    if not os.path.isfile(os.path.join(src, "pico2w_flasher_meshtastic.ino")):
        sys.exit(0)                                                    # inny szkic - nic nie rob

    pliki = []                                                         # (sciezka zrodlowa, nazwa w kopii)
    for n in sorted(os.listdir(src)):
        p = os.path.join(src, n)
        if os.path.isfile(p) and not n.lower().endswith(POMIN):
            pliki.append((p, n))
    nd = os.path.join(src, "narzedzia")                                # od 0.90: narzedzia w podfolderze tez do kopii
    if os.path.isdir(nd):
        for n in sorted(os.listdir(nd)):
            p = os.path.join(nd, n)
            if os.path.isfile(p) and not n.lower().endswith(POMIN):
                pliki.append((p, os.path.join("narzedzia", n)))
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

    os.makedirs(cel, exist_ok=True)
    znacznik = os.path.join(cel, ".ostatnia_kopia")
    if os.path.isfile(znacznik) and open(znacznik).read().strip() == odcisk:
        print("kopia_build: bez zmian od ostatniej kopii - pomijam")
        sys.exit(0)

    import re
    m = re.search(r'#define\s+PICO_VER\s+"([^"]+)"', open(os.path.join(src, "pico2w_flasher_meshtastic.ino"), encoding="utf-8", errors="replace").read())
    wer = m.group(1) if m else "x"
    mp = re.search(r'#define\s+PICO_POPR\s+"([^"]*)"', open(os.path.join(src, "pico2w_flasher_meshtastic.ino"), encoding="utf-8", errors="replace").read())
    werp = wer + ("." + mp.group(1) if mp and mp.group(1) else "")    # od 0.97.b: z litera poprawki (0.97.e) - w nazwach folderu i plikow
    teraz = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    d = os.path.join(cel, f"v{werp}_{teraz}")
    for p, n in pliki:
        q = os.path.join(d, n)
        os.makedirs(os.path.dirname(q), exist_ok=True)
        shutil.copy2(p, q)
    open(znacznik, "w").write(odcisk)
    print(f"kopia_build: kopia {len(pliki)} plikow -> {d}")

    # od 0.95: pliki do wydania z wersja w nazwie (build\ zostaje bez zmian - adres.py i porownania)
    import zipfile
    rel = os.path.join(d, "release"); os.makedirs(rel, exist_ok=True)
    baza = f"pico2w_flasher_{werp}"
    for ext in (".uf2", ".bin"):
        p = os.path.join(bp, proj + ext)
        if os.path.isfile(p):
            shutil.copy2(p, os.path.join(rel, baza + ext))
    p = os.path.join(bp, proj + ".elf")
    if os.path.isfile(p):
        with zipfile.ZipFile(os.path.join(rel, baza + "_elf.zip"), "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            z.write(p, baza + ".elf")
    # od 0.96: skrypt do wydania (z narzedzia\) - z kontrola wersji wzgledem programu
    p = os.path.join(src, "narzedzia", "wyslij_firmware.py")
    if os.path.isfile(p):
        ms = re.search(r'^WERSJA = "([^"]+)"', open(p, encoding="utf-8", errors="replace").read(), re.M)
        ws = ms.group(1) if ms else "?"
        shutil.copy2(p, os.path.join(rel, "wyslij_firmware.py"))
        if ws != wer:
            print(f"kopia_build: UWAGA - wyslij_firmware.py ma wersje {ws}, a program {wer} (podmien skrypt w narzedzia)")
    else:
        print("kopia_build: UWAGA - brak narzedzia\\wyslij_firmware.py - wydanie bez skryptu")
    print(f"kopia_build: do wydania -> {rel}")

    if trzymaj > 0:                                                    # usun najstarsze ponad limit
        kopie = sorted((x for x in os.listdir(cel) if os.path.isdir(os.path.join(cel, x)) and x.startswith("v") and "_" in x),
                       key=lambda x: x.split("_", 1)[1])            # od najstarszej (po dacie, nie po wersji)
        for x in kopie[:-trzymaj]:
            shutil.rmtree(os.path.join(cel, x), ignore_errors=True)
            print(f"kopia_build: usunieto stara kopie {x}")
except SystemExit:
    raise
except Exception as e:
    print(f"kopia_build: {e} - pomijam")
sys.exit(0)
