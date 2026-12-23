#!/usr/bin/env python3
# czytaj_log.py - zamienia kody komunikatow Pico2W flashera (#P012 ...) na pelny opis z KODY.md
# Uzycie:  python czytaj_log.py plik.txt [plik2.txt ...]   (wynik na ekran)
#          python czytaj_log.py plik.txt -o czytelny.txt
#          python czytaj_log.py -i plik.txt [plik2.txt ...]   (jak sed -i: zmienia plik na miejscu, kopia plik.txt.bak)
#          python czytaj_log.py -          (wklej linie, koniec Ctrl+Z i Enter / Ctrl+D)
#          python czytaj_log.py            (bez parametrow: pomoc)
# KODY.md szukany w folderze biezacym (tam gdzie logi), potem obok skryptu; albo -k SCIEZKA
import argparse, os, re, sys

SPEC = re.compile(r'%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z|j|t)?[diouxXcsfFeEgGp]')
KOD = re.compile(r'#([A-Z]\d{3})(?: (.*))?$')

def wczytaj_kody(sciezka):
    kody = {}
    for l in open(sciezka, encoding="utf-8"):
        m = re.match(r'\|\s*([A-Z]\d{3})\s*\|\s*([A-Z]+)\s*\|\s*(.*?)\s*\|\s*$', l)
        if m:
            kody[m.group(1)] = m.group(3).replace("\\|", "|").replace("\\n", " ")
    return kody

def rozwin(linia, kody):
    m = KOD.search(linia.rstrip("\n"))
    if not m or m.group(1) not in kody:
        return linia
    opis = kody[m.group(1)]
    wart = m.group(2).split("|") if m.group(2) is not None else []
    it = iter(wart)
    tekst = SPEC.sub(lambda s: next(it, "?"), opis.replace("%%", "\x00")).replace("\x00", "%")
    return linia[:m.start()] + tekst + "\n"

def main():
    ap = argparse.ArgumentParser(description="Zamienia kody #Xnnn w logach Pico na pelny opis (KODY.md)")
    ap.add_argument("pliki", nargs="*", help="pliki logow; - = wklejone linie (koniec: Ctrl+Z i Enter)")
    ap.add_argument("-o", "--wynik", help="zapisz wynik do pliku")
    ap.add_argument("-i", "--na-miejscu", action="store_true", help="przerob pliki na miejscu (jak sed -i), oryginal jako .bak")
    ap.add_argument("--bez-kopii", action="store_true", help="z -i: bez pliku .bak")
    ap.add_argument("-k", "--kody", help="sciezka do KODY.md (gdy nie ma go w folderze biezacym ani obok skryptu)")
    if len(sys.argv) == 1:
        ap.print_help(); return
    a = ap.parse_args()
    tu = os.path.dirname(os.path.abspath(__file__))
    kand = [a.kody] if a.kody else ["KODY.md", os.path.join(tu, "KODY.md")]
    sc = next((k for k in kand if k and os.path.exists(k)), None)
    if not sc:
        sys.exit("Brak KODY.md (w folderze biezacym, obok skryptu albo -k SCIEZKA)")
    kody = wczytaj_kody(sc)
    if a.na_miejscu:
        if not a.pliki or "-" in a.pliki:
            sys.exit("-i wymaga nazw plikow")
        for p in a.pliki:
            if not os.path.exists(p):
                sys.exit(f"Brak pliku: {p}")
            org = open(p, encoding="utf-8", errors="replace").read()
            if not a.bez_kopii:
                open(p + ".bak", "w", encoding="utf-8").write(org)
            open(p, "w", encoding="utf-8").write("".join(rozwin(l, kody) for l in org.splitlines(True)))
            print(f"Przerobiono {p}" + ("" if a.bez_kopii else f" (oryginal: {p}.bak)"))
        return
    wej = []
    for p in a.pliki or ["-"]:
        if p == "-":
            print("Wklej linie logu, potem Ctrl+Z i Enter (Linux: Ctrl+D):", file=sys.stderr)
            try:
                wej += sys.stdin.readlines()
            except KeyboardInterrupt:
                return
        elif not os.path.exists(p):
            sys.exit(f"Brak pliku: {p}")
        else:
            wej += open(p, encoding="utf-8", errors="replace").readlines()
    wy = "".join(rozwin(l, kody) for l in wej)
    if a.wynik:
        open(a.wynik, "w", encoding="utf-8").write(wy)
        print(f"Zapisano {a.wynik}")
    else:
        sys.stdout.write(wy)

if __name__ == "__main__":
    main()
