"""zrob_strone_h.py - strona WWW Pico skompresowana gzip (od 0.88).

Czyta pico2w_flasher_meshtastic.ino (zrodlo strony: LOGJS, LOGIN, PAGE w R"HTML(...)HTML" wewnatrz #ifndef STRONA_GZ),
kompresuje kazda czesc gzipem i zapisuje strona_gz.h obok .ino. Program wkompilowuje tylko wersje skompresowane.
Uruchamiac po kazdej zmianie strony albo numeru wersji:  python3 zrob_strone_h.py
"""
import gzip
import re
import sys

INO = sys.argv[1] if len(sys.argv) > 1 else "pico2w_flasher_meshtastic.ino"
src = open(INO, encoding="utf-8").read()
ver = re.search(r'^#define PICO_VER "([^"]+)"', src, re.M).group(1)
blok = re.search(r"^#ifndef STRONA_GZ\n(.*?)^#endif  // STRONA_GZ", src, re.S | re.M)
if not blok:
    sys.exit("Nie znaleziono bloku #ifndef STRONA_GZ ... #endif  // STRONA_GZ w " + INO)

wyjscie = ["// strona_gz.h - strona WWW Pico (LOGJS, LOGIN, PAGE) skompresowana gzip.",
           "// Wygenerowane automatycznie z %s (zrob_strone_h.py) - nie edytowac recznie." % INO,
           "// Plik musi lezec w folderze szkicu obok pico2w_flasher_meshtastic.ino.",
           "#pragma once",
           "#define STRONA_GZ 1",
           '#define STRONA_GZ_WERSJA "%s"' % ver]
razem_przed = razem_po = 0
for nazwa in ("LOGJS", "LOGIN", "PAGE"):
    m = re.search(r"const char " + nazwa + r'\[\] PROGMEM = R"HTML\((.*?)\)HTML";', blok.group(1), re.S)
    if not m:
        sys.exit("Brak " + nazwa + " w bloku strony")
    tekst = m.group(1).encode("utf-8")
    gz = gzip.compress(tekst, 9, mtime=0)
    assert gzip.decompress(gz) == tekst
    razem_przed += len(tekst); razem_po += len(gz)
    wiersze = ",\n".join(", ".join("0x%02x" % b for b in gz[i:i + 24]) for i in range(0, len(gz), 24))
    wyjscie.append("static const uint8_t %s_GZ[] = {   // %d B -> %d B\n%s\n};" % (nazwa, len(tekst), len(gz), wiersze))
open("strona_gz.h", "w", encoding="utf-8", newline="\n").write("\n".join(wyjscie) + "\n")
print("strona_gz.h", ver, razem_przed, "->", razem_po, "B")
