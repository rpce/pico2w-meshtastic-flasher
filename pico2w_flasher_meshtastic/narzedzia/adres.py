#!/usr/bin/env python3
"""adres.py - adresy ze sladu straznika Pico zamienione na nazwy funkcji (rpc).

Uzycie:  py adres.py <zdarzenia_pico.txt> <pico2w_flasher_meshtastic.ino.elf>
         py adres.py <program.elf> 0x20000FC0 0x10012345 ...      (same adresy)
Od 1.07: zamiast .elf mozna podac plik symboli z wydania: pico2w_flasher_<wersja>_symbole.txt
         (nazwa funkcji + przesuniecie, bez numeru linii; wydanie nie zawiera juz .elf - sciezki z kompilacji).

Szuka w pliku zdarzen wpisow "Straznik rdzenia ..." / "HardFault" / "PULAPKA IRQ 21" (z adresami 0x........),
a kazdy adres zamienia na funkcje i linie zrodla. Plik .elf musi byc z TEJ SAMEJ kompilacji, ktora dzialala
na Pico (kopia: D:\\fw-pico2w\\v<wersja>_<data>\\build\\) - skrypt porownuje wersje z .elf z wersja w zdarzeniach.

Narzedzie: arm-none-eabi-addr2line z rdzenia rp2040 (szukane samo w Arduino15) albo addr2line z PATH;
bez niego - wbudowany odczyt tablicy symboli (nazwa funkcji, bez numeru linii). Nic nie trzeba instalowac.
"""
import glob
import os
import re
import shutil
import struct
import subprocess
import sys

HEX = re.compile(r"(?<!CFSR )(?<!HFSR )(?<!xPSR )0x([0-9A-Fa-f]{8})")   # rejestry stanu (CFSR/HFSR/xPSR) to nie adresy


def obszar(a):
    if a < 0x8000:
        return "ROM"
    if 0x10000000 <= a < 0x11000000:
        return "flash"
    if 0x20000000 <= a < 0x20082000:
        return "RAM"
    if a >= 0xFFFFFFE0:
        return "EXC_RETURN"
    return None


def znajdz_addr2line():
    kand = []
    lad = os.environ.get("LOCALAPPDATA")
    if lad:
        kand += sorted(glob.glob(os.path.join(lad, "Arduino15", "packages", "rp2040", "tools", "pqt-gcc", "*", "bin",
                                              "arm-none-eabi-addr2line*")), reverse=True)
    kand += sorted(glob.glob(os.path.expanduser("~/.arduino15/packages/rp2040/tools/pqt-gcc/*/bin/arm-none-eabi-addr2line")), reverse=True)
    for n in ("arm-none-eabi-addr2line", "addr2line"):
        p = shutil.which(n)
        if p:
            kand.append(p)
    return kand[0] if kand else None


def jest_txt(sciezka):
    return sciezka.lower().endswith(".txt")


def symbole_txt(sciezka):
    """Od 1.07: plik <baza>_symbole.txt z wydania - wiersze "ADRES ROZMIAR nazwa" (hex)."""
    wyn = []
    for w in open(sciezka, encoding="ascii", errors="replace"):
        if w.startswith("#"):
            continue
        cz = w.split(None, 2)
        if len(cz) == 3:
            wyn.append((int(cz[0], 16), int(cz[1], 16), cz[2].strip()))
    wyn.sort()
    return wyn


def symbole_elf(sciezka):
    """Minimalny czytnik ELF32 little-endian: funkcje z .symtab -> [(adres, rozmiar, nazwa)]."""
    if jest_txt(sciezka):
        return symbole_txt(sciezka)
    d = open(sciezka, "rb").read()
    if d[:4] != b"\x7fELF" or d[4] != 1:
        raise ValueError("to nie jest plik ELF32")
    e_shoff, = struct.unpack_from("<I", d, 0x20)
    e_shentsize, e_shnum = struct.unpack_from("<HH", d, 0x2E)
    sek = [struct.unpack_from("<IIIIIIIIII", d, e_shoff + i * e_shentsize) for i in range(e_shnum)]
    wyn = []
    for s in sek:
        if s[1] != 2:                                   # SHT_SYMTAB
            continue
        strtab = sek[s[6]]
        for o in range(s[4], s[4] + s[5], 16):
            nm, val, size, info = struct.unpack_from("<IIIB", d, o)
            if info & 0xF != 2 or not val:              # STT_FUNC
                continue
            k = d.index(b"\0", strtab[4] + nm)
            wyn.append((val & ~1, size, d[strtab[4] + nm:k].decode("ascii", "replace")))
    wyn.sort()
    return wyn


def wersja_elf(sciezka):
    m = re.search(rb"PICOVER=([0-9]+\.[0-9]+)", open(sciezka, "rb").read())
    return m.group(1).decode() if m else None


def kompilacja_elf(sciezka):
    """Od 0.97.b: data i godzina kompilacji z .elf (znacznik PICOBLD=) - porownanie z "kompilacja ..." w zdarzeniach."""
    m = re.search(rb"PICOBLD=([A-Z][a-z]{2} [ 0-9]\d \d{4} \d\d:\d\d:\d\d)", open(sciezka, "rb").read())
    return m.group(1).decode() if m else None


def rozwiaz(elf, adresy):
    """{adres: 'funkcja (plik:linia)'}"""
    wynik = {}
    do = [a for a in adresy if obszar(a) in ("flash", "RAM", "ROM")]
    a2l = None if jest_txt(elf) else znajdz_addr2line()
    if a2l and do:
        try:
            out = subprocess.run([a2l, "-f", "-C", "-e", elf] + ["0x%08X" % a for a in do],
                                 capture_output=True, text=True, timeout=60).stdout.splitlines()
            for i, a in enumerate(do):
                f, l = (out[2 * i:2 * i + 2] + ["??", "??"])[:2]
                l = re.sub(r"^.*[\\/](?=[^\\/]+:\d+)", "", l)        # sama nazwa pliku z numerem linii
                if f != "??" and not f.startswith("$"):            # $d/$t = znaczniki danych/kodu, nie funkcje
                    wynik[a] = f + ("" if l.startswith("??") else "  (" + l + ")")
        except Exception as e:
            print("[uwaga] addr2line: %s - uzywam tablicy symboli" % e)
    brak = [a for a in do if a not in wynik]
    if brak:
        sym = symbole_elf(elf)
        for a in brak:
            najl = None
            for v, s, n in sym:
                if v <= a and (a < v + s or (not s and (najl is None or v >= najl[0]))):
                    najl = (v, n)
                if v > a:
                    break
            if najl:
                wynik[a] = "%s+0x%X" % (najl[1], a - najl[0])
    for a in adresy:
        o = obszar(a)
        if o == "EXC_RETURN":
            wynik[a] = "powrot z przerwania (EXC_RETURN) - nie adres funkcji"
        elif o == "ROM" and a not in wynik:
            wynik[a] = "bootrom RP2350"
        elif a not in wynik:
            wynik[a] = "?? (poza programem)"
    return wynik


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    if sys.argv[1].lower().endswith((".elf", "_symbole.txt")):   # tryb: same adresy
        elf = sys.argv[1]
        adr = [int(x, 16) & ~1 for x in sys.argv[2:]]
        r = rozwiaz(elf, adr)
        for a in adr:
            print("0x%08X  %-5s  %s" % (a, obszar(a) or "?", r[a]))
        return
    zd, elf = sys.argv[1], sys.argv[2]
    we, kb = wersja_elf(elf), kompilacja_elf(elf)
    print("Plik .elf: %s (wersja Pico %s, kompilacja %s)\n" % (os.path.basename(elf), we or "nieznana", kb or "nieznana"))
    tekst = open(zd, encoding="utf-8", errors="replace").read()
    kz = re.findall(r"kompilacja ([A-Z][a-z]{2} [ 0-9]\d \d{4} \d\d:\d\d:\d\d)", tekst)
    if kb and kz:                                             # ostatnia kompilacja wpisana w zdarzeniach (po aktualizacji Pico)
        print("Ostatnia kompilacja w zdarzeniach: %s - %s\n" % (kz[-1], "ZGODNA z .elf" if kz[-1] == kb else
              "[UWAGA] INNA niz w .elf - sprawdz, czy po niej nie bylo kolejnej aktualizacji / czy to wlasciwy .elf"))
    sekcja, wpisy = "", []
    for wiersz in open(zd, encoding="utf-8", errors="replace"):
        w = wiersz.rstrip("\n")
        if w.startswith("===== ZDARZENIA PICO"):
            sekcja = w
            continue
        if ("Straznik" in w or "HardFault" in w or "probk" in w or "PULAPKA" in w) and HEX.search(w):   # od 1.00.a: pulapka IRQ 21
            wpisy.append((sekcja, w))
    if not wpisy:
        print("Brak wpisow straznika z adresami w %s." % zd)
        return
    adresy = sorted({int(h, 16) & ~1 for _, w in wpisy for h in HEX.findall(w)})
    r = rozwiaz(elf, adresy)
    ost = None
    for sek, w in wpisy:
        if sek != ost:
            ost = sek
            print(sek or "(poczatek pliku)")
            m = re.search(r"wersja ([0-9]+\.[0-9]+)", sek)       # bez litery poprawki (0.97.e -> 0.97)
            if m and we and m.group(1) != we:
                print("  [UWAGA] zdarzenia z wersji %s, a .elf z %s - adresy moga wskazywac zle funkcje!" % (m.group(1), we))
        print("  " + re.sub(r"^\[[^\]]*\] ", "", w).split(" - funkcja:")[0])
        for h in dict.fromkeys(HEX.findall(w)):
            a = int(h, 16) & ~1
            print("      0x%08X  %-10s %s" % (a, obszar(a) or "?", r[a]))
        print()


if __name__ == "__main__":
    main()
