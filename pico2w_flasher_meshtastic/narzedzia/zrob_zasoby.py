"""zrob_zasoby.py - strona WWW i skrypt (wyslij_firmware.py / send_firmware.py z skrypt_zrodlo.py, od 1.09.t) do programu Pico (od 1.02.v, zastepuje zrob_strone_h.py i zrob_skrypt_h.py).

Uruchamiany sam przed kazda kompilacja (hook recipe.hooks.prebuild w platform.local.txt - PRZED skopiowaniem szkicu,
wiec kompilacja zawsze dostaje swieze pliki). Mozna tez recznie:  python narzedzia/zrob_zasoby.py <folder szkicu>

Zrodla (z komentarzami, do edycji i do GitHuba):
  strona/logowanie.js, strona/logowanie.html, strona/strona.html   -> strona_gz.h   (LOGJS_GZ, LOGIN_GZ, PAGE_GZ)
  narzedzia/wyslij_firmware.py                                      -> skrypt_py.h   (SKRYPT_PY_GZ)
Do programu trafia wersja bez komentarzy (strona: bez komentarzy i wciec; skrypt: bez komentarzy # i opisow funkcji,
glowny opis zostaje - z niego jest pomoc), spakowana Zopfli (pip install zopfli), a bez niego zwyklym gzip -9.
Kontrole (blad = kompilacja przerwana): rozpakowanie == wejscie, okrojony skrypt sie kompiluje i ma ten sam glowny opis
i te same napisy (pomoc --help), strona po okrojeniu - jesli jest node, sprawdzenie skladni JavaScript.
Szkic bez folderu strona/ (np. rejestrator FNAC-28) - generator nic nie robi.
Od 1.09.s-t1: jezyk strony. W plikach strony tekst dla ludzi moze stac jako {{polski||english}} (w jednej linii);
wybor wg #define JEZYK_EN w .ino (0 = polski, 1 = angielski). Niedomkniety albo pusty znacznik = kompilacja przerwana.
"""
import ast
import gzip
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile

def _zopfli():
    """Zopfli; gdy go nie ma - jedna proba instalacji (pip install --user zopfli, max 2 min), potem najwyzej raz na 7 dni
    (znacznik narzedzia/.zopfli_proba), zeby kompilacja bez internetu nie czekala za kazdym razem."""
    try:
        import zopfli.gzip as zg
        return zg
    except Exception:
        pass
    import time
    zn = os.path.join(os.path.dirname(os.path.abspath(__file__)), ".zopfli_proba")
    if os.path.isfile(zn) and time.time() - os.path.getmtime(zn) < 7 * 86400:
        return None
    open(zn, "w").write("proba instalacji zopfli: %s\n" % time.strftime("%Y-%m-%d %H:%M"))
    print("zrob_zasoby: brak Zopfli - instaluje (pip install --user zopfli)...")
    try:
        r = subprocess.run([sys.executable, "-m", "pip", "install", "--user", "--disable-pip-version-check", "-q", "zopfli"],
                           capture_output=True, text=True, timeout=120)
        if r.returncode:
            print("zrob_zasoby: instalacja Zopfli nie wyszla - pakuje gzip (recznie: pip install zopfli)\n" + r.stderr[-300:])
            return None
        import importlib, site
        importlib.invalidate_caches()
        u = site.getusersitepackages()
        if u not in sys.path:
            sys.path.append(u)
        import zopfli.gzip as zg
        os.remove(zn)
        print("zrob_zasoby: Zopfli zainstalowane")
        return zg
    except Exception as e:
        print("zrob_zasoby: instalacja Zopfli nie wyszla (%s) - pakuje gzip (recznie: pip install zopfli)" % e)
        return None


_zg = _zopfli()


def spakuj(dane):
    if _zg:
        gz = _zg.compress(dane, numiterations=15)
    else:
        gz = gzip.compress(dane, 9, mtime=0)
    if gzip.decompress(gz) != dane:
        sys.exit("zrob_zasoby: BLAD - rozpakowanie nie daje tego samego (pakowanie)")
    return gz


def tablica(nazwa, gz, opis):
    w = ",\n".join(", ".join("0x%02x" % b for b in gz[i:i + 24]) for i in range(0, len(gz), 24))
    return "static const uint8_t %s[] = {   // %s\n%s\n};" % (nazwa, opis, w)


# ---------------- strona: usuwanie komentarzy (ostroznie - w razie watpliwosci linia zostaje) ----------------
def js_linia(l, w_szablonie):
    """Zwraca (linia bez komentarza //, czy po linii trwa napis `...`). Napisy '...', "..." i `...` sa omijane;
    linia, w ktorej cos jest niejasne (niedomkniety napis, wyrazenie /.../ z cudzyslowem), zostaje bez zmian."""
    i, n, q = 0, len(l), "`" if w_szablonie else ""
    while i < n:
        c = l[i]
        if q:
            if c == "\\": i += 2; continue
            if c == q: q = ""
            i += 1; continue
        if c in "'\"`": q = c; i += 1; continue
        if c == "/" and i + 1 < n and l[i + 1] == "/":
            przed = l[:i].rstrip()
            if przed.endswith(("=", "(", ",", ":")) or re.search(r"/[^/]*$", przed):   # mozliwe wyrazenie regularne - nie ruszam
                return l, False
            return przed, False
        i += 1
    if q in ("'", '"'):
        return l, False                                # niedomkniety napis - nie ruszam
    return l, q == "`"


def okroj_js(t):
    out, szabl = [], False
    for l in t.split("\n"):
        if not szabl:
            s = l.strip()
            if s.startswith("//"):
                continue
            l = s
        l, szabl2 = js_linia(l, szabl)
        szabl = szabl2
        if l.strip() or szabl:
            out.append(l)
    return "\n".join(out)


def okroj_html(t):
    wyn, poz = [], 0
    for m in re.finditer(r"(<script\b[^>]*>)(.*?)(</script>)|(<style\b[^>]*>)(.*?)(</style>)", t, re.S | re.I):
        wyn.append(okroj_tekst_html(t[poz:m.start()]))
        if m.group(1):
            wyn.append(m.group(1) + okroj_js(m.group(2)) + m.group(3))
        else:
            css = re.sub(r"/\*.*?\*/", "", m.group(5), flags=re.S)
            wyn.append(m.group(4) + "\n".join(x.strip() for x in css.split("\n") if x.strip()) + m.group(6))
        poz = m.end()
    wyn.append(okroj_tekst_html(t[poz:]))
    return "".join(wyn)


def okroj_tekst_html(t):
    t = re.sub(r"<!--.*?-->", "", t, flags=re.S)
    return "\n".join(x.strip() for x in t.split("\n") if x.strip())


def sprawdz_js(nazwa, kod):
    node = shutil.which("node")
    if not node:
        return "bez node - skladnia JS niesprawdzona"
    with tempfile.NamedTemporaryFile("w", suffix=".js", delete=False, encoding="utf-8") as f:
        f.write(kod); p = f.name
    try:
        r = subprocess.run([node, "--check", p], capture_output=True, text=True)
    finally:
        os.remove(p)
    if r.returncode:
        sys.exit("zrob_zasoby: BLAD skladni JavaScript po okrojeniu (%s):\n%s" % (nazwa, r.stderr[-800:]))
    return "JS OK (node)"


_RX_JEZ = re.compile(r"\{\{([^\n]*?)\|\|([^\n]*?)\}\}")

def jezyk_en(ino):
    m = re.search(r"^#define JEZYK_EN\s+(\d)", open(ino, encoding="utf-8", errors="replace").read(), re.M)
    return bool(m and m.group(1) == "1")

def jezyk_tekst(t, en, plik):                          # od 1.09.s-t1: {{pl||en}} -> jeden jezyk
    def zam(m):
        pl, an = m.group(1), m.group(2)
        if not pl.strip() or not an.strip() or "{{" in pl or "{{" in an or "||" in an:
            sys.exit("zrob_zasoby: BLAD - %s linia %d: zly znacznik jezyka %r" % (plik, t.count("\n", 0, m.start()) + 1, m.group(0)[:80]))
        return an if en else pl
    w = _RX_JEZ.sub(zam, t)
    if "{{" in w:
        i = w.index("{{")
        sys.exit("zrob_zasoby: BLAD - %s: niedomkniety znacznik jezyka {{ (okolice: %r)" % (plik, w[i:i + 60]))
    return w

def strona(szkic, ino, ver, cele):
    kat = os.path.join(szkic, "strona")
    pliki = (("LOGJS", "logowanie.js"), ("LOGIN", "logowanie.html"), ("PAGE", "strona.html"))
    if not all(os.path.isfile(os.path.join(kat, p)) for _, p in pliki):
        return None
    wyj = ["// strona_gz.h - strona WWW Pico (LOGJS, LOGIN, PAGE) bez komentarzy, skompresowana.",
           "// Wygenerowane automatycznie przy kompilacji z folderu strona\\ (narzedzia\\zrob_zasoby.py) - nie edytowac recznie.",
           "#pragma once", "#define STRONA_GZ 1", '#define STRONA_GZ_WERSJA "%s"' % ver]
    zr = przed = po = 0; info = []; en = jezyk_en(ino)
    for nazwa, plik in pliki:
        t = open(os.path.join(kat, plik), encoding="utf-8").read().replace("\r\n", "\n")
        zr += len(t.encode("utf-8"))
        t = jezyk_tekst(t, en, plik)
        o = okroj_js(t) if plik.endswith(".js") else okroj_html(t)
        kod = o if plik.endswith(".js") else "\n".join(re.findall(r"<script\b[^>]*>(.*?)</script>", o, re.S | re.I))
        if kod.strip():
            info.append(sprawdz_js(plik, kod))
        b = o.encode("utf-8"); gz = spakuj(b)
        przed += len(b); po += len(gz)
        wyj.append(tablica(nazwa + "_GZ", gz, "%s: %d B -> %d B" % (plik, len(b), len(gz))))
    tekst = "\n".join(wyj) + "\n"
    for c in cele:
        open(os.path.join(c, "strona_gz.h"), "w", encoding="utf-8", newline="\n").write(tekst)
    return ("[EN] " if en else "") + "strona_gz.h %s: %d B zrodla, %d B bez komentarzy -> %d B (%s; %s)" % (
        ver, zr, przed, po, "zopfli" if _zg else "gzip - zainstaluj: pip install zopfli", info[-1] if info else "")


# ---------------- skrypt ----------------
class _BezOpisow(ast.NodeTransformer):
    def generic_visit(self, n):
        super().generic_visit(n)
        if not isinstance(n, ast.Module) and isinstance(getattr(n, "body", None), list) and n.body \
                and isinstance(n.body[0], ast.Expr) and isinstance(getattr(n.body[0], "value", None), ast.Constant) \
                and isinstance(n.body[0].value.value, str):
            n.body = n.body[1:] or [ast.Pass()]
        return n


def _napisy(drzewo):
    return sorted(w.value for w in ast.walk(drzewo) if isinstance(w, ast.Constant) and isinstance(w.value, str))


SKRYPT_NAZWA = ("wyslij_firmware.py", "send_firmware.py")   # od 1.09.t (runda 9): PL, EN


def skrypt_jezyk(t, en, plik="skrypt_zrodlo.py"):     # od 1.09.t (runda 9): zrodlo skryptu -> jeden jezyk
    """Bloki: linia "#~PL" (albo "#~EN") otwiera blok tylko dla jednego jezyka, linia "#~" go zamyka;
    w tekscie {{pl||en}} jak na stronie. Linie znacznikow blokow znikaja z wyniku."""
    out, tryb = [], None
    for n, l in enumerate(t.split("\n"), 1):
        s = l.strip()
        if s in ("#~PL", "#~EN"):
            if tryb: sys.exit("zrob_zasoby: BLAD - %s linia %d: blok %s w bloku %s" % (plik, n, s, tryb))
            tryb = s[2:]; continue
        if s == "#~":
            if not tryb: sys.exit("zrob_zasoby: BLAD - %s linia %d: #~ bez otwarcia bloku" % (plik, n))
            tryb = None; continue
        if tryb and (tryb == "EN") != en: continue
        out.append(l)
    if tryb: sys.exit("zrob_zasoby: BLAD - %s: niedomkniety blok #~%s" % (plik, tryb))
    return jezyk_tekst("\n".join(out), en, plik)


_RX_SUMY = re.compile(r"^_SUMY_JEZYKOW = [^\n]*?(  +#[^\n]*)?$", re.M)


def suma_skryptu(t):                                   # od 1.09.t: SHA-256 skryptu bez linii _SUMY_JEZYKOW (jak _moja_suma w skrypcie)
    return hashlib.sha256(re.sub(r"^_SUMY_JEZYKOW = .*\n", "", t, flags=re.M).encode("utf-8")).hexdigest()


def skrypty_z_zrodla(szkic):                           # zrodlo -> narzedzia\wyslij_firmware.py i send_firmware.py
    zr = os.path.join(szkic, "narzedzia", "skrypt_zrodlo.py")
    if not os.path.isfile(zr):
        return None
    t = open(zr, encoding="utf-8").read().replace("\r\n", "\n")
    wyn = (skrypt_jezyk(t, False), skrypt_jezyk(t, True))
    sumy = '_SUMY_JEZYKOW = {"pl": "%s", "en": "%s"}' % (suma_skryptu(wyn[0])[:16], suma_skryptu(wyn[1])[:16])   # skrypt porownuje 16 znakow
    if any(len(_RX_SUMY.findall(w)) != 1 for w in wyn):
        sys.exit("zrob_zasoby: BLAD - skrypt_zrodlo.py: brak (albo kilka) linii _SUMY_JEZYKOW = {}")
    wyn = tuple(_RX_SUMY.sub(lambda m: sumy + (m.group(1) or ""), w, count=1) for w in wyn)
    for nazwa, tekst in zip(SKRYPT_NAZWA, wyn):
        try:
            compile(tekst, nazwa, "exec")
        except SyntaxError as e:
            sys.exit("zrob_zasoby: BLAD - %s z skrypt_zrodlo.py sie nie kompiluje: %s" % (nazwa, e))
        p = os.path.join(szkic, "narzedzia", nazwa)
        if not os.path.isfile(p) or open(p, encoding="utf-8").read().replace("\r\n", "\n") != tekst:
            if os.path.isfile(p) and os.path.getmtime(p) > os.path.getmtime(zr) + 2:
                sys.exit("zrob_zasoby: BLAD - narzedzia\\%s zmieniony recznie (nowszy niz skrypt_zrodlo.py). Skrypt powstaje "
                         "z skrypt_zrodlo.py - przenies zmiany tam (albo usun %s, jesli zmiany niepotrzebne)" % (nazwa, nazwa))
            open(p, "w", encoding="utf-8", newline="\n").write(tekst)   # tylko po zmianie (data pliku zostaje)
    return wyn


def skrypt(szkic, ver, cele, en=False):
    gen = skrypty_z_zrodla(szkic)
    nazwa = SKRYPT_NAZWA[1 if en else 0]
    if gen:
        src = gen[1 if en else 0]
    else:                                              # bez skrypt_zrodlo.py - jak przed runda 9
        nazwa = SKRYPT_NAZWA[0]
        p = os.path.join(szkic, "narzedzia", nazwa)
        if not os.path.isfile(p):
            p = os.path.join(szkic, nazwa)
            if not os.path.isfile(p):
                sys.exit("zrob_zasoby: BLAD - brak narzedzia\\wyslij_firmware.py")
        src = open(p, encoding="utf-8").read().replace("\r\n", "\n")
    m = re.search(r'^WERSJA = "([^"]+)"', src, re.M)
    if not m or m.group(1) != ver:
        sys.exit("zrob_zasoby: BLAD - wyslij_firmware.py ma wersje %s, program %s (podmien skrypt w narzedzia)" % (m.group(1) if m else "?", ver))
    sha = suma_skryptu(src)                                        # suma ZRODLA - ta sama dla pelnego i okrojonego skryptu
    pelne = ast.parse(src)
    okr_drzewo = _BezOpisow().visit(ast.parse(src))
    naglowek = (("# %s %s - wersja z Pico (bez komentarzy). Pelna wersja z komentarzami: narzedzia\\%s\n" % (nazwa, ver, nazwa)) if not en else
                ("# %s %s - copy from Pico (without comments). Full version with comments: narzedzia\\%s\n" % (nazwa, ver, nazwa))) + \
                "# Pomyslodawca projektu: Rafal Cichosz (rpc)\n"
    # suma zrodla zaraz po glownym opisie (od 1.02.x) - na koncu pliku bylaby przypisana dopiero PO main()
    okr_drzewo.body.insert(1, ast.parse('_ZRODLO_SHA256 = "%s"' % sha).body[0])
    okr = naglowek + ast.unparse(okr_drzewo) + "\n"
    okr = re.sub(r"^_ZRODLO_SHA256 = '([0-9a-f]{64})'$", r'_ZRODLO_SHA256 = "\1"', okr, count=1, flags=re.M)
    # ast.unparse pisze napisy w apostrofach - linia WERSJA musi zostac w cudzyslowie, bo starsze skrypty
    # (aktualizacja z Pico) i kopia_build szukaja dokladnie: WERSJA = "x.yy"
    okr = re.sub(r"^WERSJA = '([^'\\]+)'$", r'WERSJA = "\1"', okr, count=1, flags=re.M)
    if not re.search(r'^WERSJA = "%s"$' % re.escape(ver), okr, re.M):
        sys.exit("zrob_zasoby: BLAD - w okrojonym skrypcie brak linii WERSJA = \"%s\"" % ver)
    try:
        compile(okr, "wyslij_firmware.py", "exec")
    except SyntaxError as e:
        sys.exit("zrob_zasoby: BLAD - okrojony skrypt sie nie kompiluje: %s" % e)
    t2 = ast.parse(okr)
    if ast.get_docstring(t2, clean=False) != ast.get_docstring(pelne, clean=False):
        sys.exit("zrob_zasoby: BLAD - okrojony skrypt ma inny glowny opis (pomoc)")
    usuniete = set(_napisy(pelne)) - set(_napisy(t2))
    opisy = {ast.get_docstring(n, clean=False) for n in ast.walk(pelne)
             if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)) and ast.get_docstring(n, clean=False)}
    if usuniete - opisy:
        sys.exit("zrob_zasoby: BLAD - po okrojeniu zniknely napisy inne niz opisy funkcji (np. pomoc --help)")
    b = okr.encode("utf-8"); gz = spakuj(b)
    tekst = ("// skrypt_py.h - wyslij_firmware.py (bez komentarzy) wkompilowany w program Pico, do pobrania ze strony.\n"
             "// Wygenerowane automatycznie przy kompilacji z narzedzia\\wyslij_firmware.py (narzedzia\\zrob_zasoby.py) - nie edytowac recznie.\n"
             "#pragma once\n"
             '#define SKRYPT_PY_WERSJA "%s"\n'
             "#define SKRYPT_PY_ROZMIAR %d   // po rozpakowaniu\n"
             '#define SKRYPT_PY_SHA256 "%s"   // suma zrodla (pelnej wersji z komentarzami)\n'
             '#define SKRYPT_PY_SHA16 "%s"   // poczatek SHA-256 - w /status, skrypt porownuje ze swoja suma\n'
             "%s\n") % (ver, len(b), sha, sha[:16], tablica("SKRYPT_PY_GZ", gz, "%d B -> %d B" % (len(b), len(gz))))
    for c in cele:
        open(os.path.join(c, "skrypt_py.h"), "w", encoding="utf-8", newline="\n").write(tekst)
    return ("[EN] " if en else "") + "skrypt_py.h %s: %d B zrodla, %d B bez komentarzy -> %d B (%s)" % (
        ver, len(src.encode("utf-8")), len(b), len(gz), "zopfli" if _zg else "gzip")


def main():
    if len(sys.argv) < 2:
        sys.exit("uzycie: python zrob_zasoby.py <folder szkicu> [nazwa projektu] [folder kompilacji]")
    szkic = sys.argv[1]
    proj = sys.argv[2] if len(sys.argv) > 2 else "pico2w_flasher_meshtastic.ino"
    if not proj.lower().endswith(".ino"):
        proj += ".ino"
    ino = os.path.join(szkic, proj)
    if not os.path.isdir(os.path.join(szkic, "strona")) or not os.path.isfile(ino):
        return                                          # inny szkic (np. rejestrator) - nic do zrobienia
    m = re.search(r'^#define PICO_VER "([^"]+)"', open(ino, encoding="utf-8", errors="replace").read(), re.M)
    if not m:
        return
    ver = m.group(1)
    cele = [szkic]
    if len(sys.argv) > 3:                               # na wypadek, gdyby szkic byl juz skopiowany do kompilacji
        k = os.path.join(sys.argv[3], "sketch")
        if os.path.isdir(k):
            cele.append(k)
    import time
    m2 = re.search(r'^#define PICO_POPR "([^"]*)"', open(ino, encoding="utf-8", errors="replace").read(), re.M)
    pelna = ver + ("." + m2.group(1) if m2 and m2.group(1) else "")
    wyniki = [w for w in (strona(szkic, ino, ver, cele), skrypt(szkic, ver, cele, jezyk_en(ino))) if w]
    for w in wyniki:
        print("zrob_zasoby:", w)
    try:                                                # od 1.02.w: wynik kazdej kompilacji do analiza\zasoby.log
        kat = os.path.join(szkic, "analiza")
        os.makedirs(kat, exist_ok=True)
        p = os.path.join(kat, "zasoby.log")
        stare = open(p, encoding="utf-8").read().splitlines() if os.path.isfile(p) else []
        nowe = ["%s  %s  %s" % (time.strftime("%Y-%m-%d %H:%M:%S"), pelna, w) for w in wyniki]
        open(p, "w", encoding="utf-8", newline="\n").write("\n".join((stare + nowe)[-400:]) + "\n")   # ostatnie 200 kompilacji
    except Exception as e:
        print("zrob_zasoby: nie zapisano analiza\\zasoby.log (%s)" % e)


if __name__ == "__main__":
    try:
        main()
    except SystemExit as e:                             # blad (kompilacja przerwana) - tez do analiza\zasoby.log
        if e.code and not isinstance(e.code, int) and len(sys.argv) > 1:
            try:
                import time
                os.makedirs(os.path.join(sys.argv[1], "analiza"), exist_ok=True)
                with open(os.path.join(sys.argv[1], "analiza", "zasoby.log"), "a", encoding="utf-8", newline="\n") as f:
                    f.write("%s  BLAD  %s\n" % (time.strftime("%Y-%m-%d %H:%M:%S"), str(e.code).replace("\n", " | ")))
            except Exception:
                pass
        raise
