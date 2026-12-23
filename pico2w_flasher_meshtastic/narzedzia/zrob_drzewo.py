#!/usr/bin/env python3
"""zrob_drzewo 1.2 - drzewo wywolan i mapa zmiennych programu Pico (pico2w-meshtastic-flasher).
Uzycie: python zrob_drzewo.py [plik.ino] [wynik.md] [wynik.html]
Czyta .ino i zapisuje:
  - DRZEWO.md   - drzewo od setup/loop/setup1/loop1, slady watchdoga, zmienne globalne wg rdzeni (ostrzezenia)
  - drzewo.html - to samo do klikania w przegladarce (rozwijane drzewo, wyszukiwarka, zmienne), bez internetu
Przyblizone (analiza tekstu, nie kompilator), ale wystarcza do orientacji. Nigdy nie blokuje kompilacji.
Od 1.1: przypisanie funkcji i zmiennych do rdzeni, przerwania, callbacki TinyUSB, widok HTML.
Od 1.2: makra #define (wywolania i zmienne w makrach liczone tam, gdzie makro uzyto), metody klas/struktur,
static_assert i inicjalizatory poza funkcjami (np. xfOtworzPlik, xfMtxOk, verEq nie sa juz "nieuzywane"),
zmienne czytane przez rdzen arduino-pico (core1_separate_stack)."""
import re, sys, os, json, datetime

WERSJA_SKRYPTU = "1.2"
src_path = sys.argv[1] if len(sys.argv) > 1 else "pico2w_flasher_meshtastic.ino"
def sciezka_pokaz(p):
    """Sciezka do wypisania: katalog domowy jako %USERPROFILE% (bez nazwy uzytkownika), ukosniki jednolite."""
    a = os.path.normpath(os.path.abspath(p))
    dom = os.path.normpath(os.path.expanduser("~"))
    if a.lower().startswith(dom.lower() + os.sep) or a.lower() == dom.lower():
        a = ("%USERPROFILE%" if os.name == "nt" else "~") + a[len(dom):]
    return a
out_path = sys.argv[2] if len(sys.argv) > 2 else "DRZEWO.md"
html_path = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(out_path) or ".", "drzewo.html")
MAXG = 6  # glebokosc drzewa w DRZEWO.md

# ---- Podpowiedzi (dopisac, gdy w .ino pojawi sie nowy rodzaj wywolania, ktorego skrypt nie widzi) ----
KORZENIE = {0: ("setup", "loop"), 1: ("setup1", "loop1")}
RDZEN_1_PREFIKSY = ("tuh_",)                       # callbacki TinyUSB: wolane z USBHost.task() na rdzeniu 1
PRZERWANIA = {"strazIrq": 0, "strazZapis": 0, "isr_hardfault": 0, "hfZapis": 0}      # funkcja przerwania -> rdzen, ktory je obsluguje
ZEWNETRZNE = {"core1_separate_stack": "czyta rdzen arduino-pico"}   # zmienne/funkcje uzywane przez biblioteke, nie przez .ino
ZWIN = {"logf", "logText", "crumb", "crumb0", "fwSet", "queueLora", "readFileStr", "infoLine", "nowStr",
        "c0Strona", "logAppend", "put32", "pbVarint", "pbSkip"}   # drobne i czeste - w HTML zwiniete

if not os.path.isfile(src_path):          # hook Arduino IDE dla innego szkicu: nic nie rob, nie blokuj kompilacji
    print(f"zrob_drzewo: brak {src_path} - pomijam"); sys.exit(0)
try:
    raw = open(src_path, encoding="utf-8", errors="replace").read()
except Exception as e:
    print(f"zrob_drzewo: {e} - pomijam"); sys.exit(0)
ver = (re.search(r'#define\s+PICO_VER\s+"([^"]+)"', raw) or [None, "?"])[1]


def czysc(s):
    """usuwa komentarze i tresc napisow/znakow, zachowuje liczbe linii"""
    out, i, n = [], 0, len(s)
    while i < n:
        c = s[i]
        if s.startswith("//", i):
            j = s.find("\n", i); j = n if j < 0 else j
            i = j
        elif s.startswith("/*", i):
            j = s.find("*/", i + 2); j = n if j < 0 else j + 2
            out.append("\n" * s.count("\n", i, j)); i = j
        elif s.startswith('R"', i):
            m = re.match(r'R"([^(]*)\(', s[i:])
            if m:
                end = ")" + m.group(1) + '"'
                j = s.find(end, i); j = n if j < 0 else j + len(end)
                out.append('""' + "\n" * s.count("\n", i, j)); i = j
            else:
                out.append(c); i += 1
        elif c in "\"'":
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == "\\" else 1
            out.append(c + c + "\n" * s.count("\n", i, j)); i = j + 1
        else:
            out.append(c); i += 1
    return "".join(out)


def bez_atrybutow(s):
    """__not_in_flash_func(f) -> f, bez __attribute__((...)); dlugosc linii moze sie zmienic, liczba linii nie"""
    s = re.sub(r'__not_in_flash_func\((\w+)\)', r'\1', s)
    while True:
        m = re.search(r'__attribute__\s*\(\(', s)
        if not m: break
        d, j = 0, m.end() - 2
        while j < len(s):
            if s[j] == "(": d += 1
            elif s[j] == ")":
                d -= 1
                if d == 0: break
            j += 1
        s = s[:m.start()] + s[j + 1:]
    return s


def bez_extern_c(s):
    """klamry blokow extern "" { ... } zamienione na spacje - funkcje w srodku sa wtedy na poziomie 0"""
    s = list(s)
    t = "".join(s)
    for m in re.finditer(r'extern\s*""\s*\{', t):
        a = m.end() - 1
        d, j = 0, a
        while j < len(t):
            if t[j] == "{": d += 1
            elif t[j] == "}":
                d -= 1
                if d == 0: break
            j += 1
        s[a] = " "
        if j < len(s): s[j] = " "
    return "".join(s)


kod = bez_extern_c(bez_atrybutow(czysc(raw)))
SLOWA = {"if", "for", "while", "switch", "return", "sizeof", "else", "do", "catch", "new", "delete", "case"}
DEF = re.compile(r'(?:^|\n)[ \t]*(?:extern\s*""\s*|static\s+|inline\s+|template\s*<[^>]*>\s*|void\s+|bool\s+|int\s+|uint\w*\s+|int\w*\s+|String\s+|'
                 r'size_t\s+|float\s+|double\s+|char\s*\*?\s*|const\s+|unsigned\s+|long\s+|lfs_\w+\s+|IPAddress\s+|[\w:<>]+[\s\*&]+)+'
                 r'(\w+)\s*\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*(?:const\s*)?\{')

# glebokosc klamer w kazdym miejscu (raz, zamiast liczenia od poczatku przy kazdej funkcji)
glab = [0] * (len(kod) + 1)
d = 0
for k, ch in enumerate(kod):
    glab[k] = d
    if ch == "{": d += 1
    elif ch == "}": d -= 1
glab[len(kod)] = d

funkcje = {}   # nazwa -> (linia, cialo, poczatek, koniec)
naglowek = {}  # nazwa -> poczatek naglowka (od 1.2)
i = 0
while True:
    m = DEF.search(kod, i)
    if not m:
        break
    nazwa = m.group(1)
    start = m.end() - 1
    if glab[m.start()] != 0 or nazwa in SLOWA:
        i = m.end(); continue
    d, j = 0, start
    while j < len(kod):
        if kod[j] == "{": d += 1
        elif kod[j] == "}":
            d -= 1
            if d == 0: break
        j += 1
    linia = kod.count("\n", 0, m.start()) + 1 + (1 if kod[m.start()] == "\n" else 0)
    if nazwa not in funkcje:
        funkcje[nazwa] = (linia, kod[start:j + 1], start, j + 1)
        naglowek[nazwa] = m.start()
    i = j + 1

nazwy = set(funkcje)

# ---- od 1.2: makra #define - tokeny z tresci makra (rozwijane rekurencyjnie) ----
makra = {}
for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?((?:[^\n]*\\\n)*[^\n]*)', kod, re.M):
    makra[m.group(1)] = set(re.findall(r'\b[A-Za-z_]\w*\b', m.group(3)))
def rozwin(tok, glebia=0):
    """zbior tokenow + tokeny z makr uzytych w tym zbiorze"""
    wyn, nowe = set(tok), [t for t in tok if t in makra]
    while nowe and glebia < 8:
        glebia += 1; kolejne = []
        for mk in nowe:
            for t in makra[mk]:
                if t not in wyn:
                    wyn.add(t)
                    if t in makra: kolejne.append(t)
        nowe = kolejne
    return wyn

# ---- od 1.2: kod poza cialami funkcji, ktory moze wolac funkcje: metody klas/struktur (glebokosc > 0),
# static_assert(...) i inicjalizatory na poziomie 0. Prototypy (poziom 0, bez "=") sie nie licza. ----
poza = list(kod)
for f, (_, _, a, b) in funkcje.items():
    for k in range(naglowek[f], b): poza[k] = " " if poza[k] != "\n" else "\n"
poza = "".join(poza)
poza_tok = set()
for m in re.finditer(r'\b[A-Za-z_]\w*\b', poza):
    k = m.start()
    if glab[k] > 0: poza_tok.add(m.group(0)); continue
    lin_a = poza.rfind("\n", 0, k) + 1; lin_b = poza.find("\n", k); lin = poza[lin_a:lin_b if lin_b >= 0 else len(poza)]
    if "static_assert" in lin or ("=" in lin and lin.find("=") < k - lin_a): poza_tok.add(m.group(0))
poza_tok = rozwin(poza_tok)
POZA = "(klasy i poziom globalny)"

wola, wskaz = {}, {}   # wywolania f(...) oraz przekazania nazwy bez wywolania (server.on(..., handler), irq handler)
for f, (_, cialo, _, _) in funkcje.items():
    w, p = [], []
    for m in re.finditer(r'\b(\w+)\b(\s*\()?', cialo):
        g = m.group(1)
        if g in makra:                                   # od 1.2: funkcje wolane przez makro
            for h in sorted(rozwin({g})):
                if h in nazwy and h != f and h not in w: w.append(h)
            continue
        if g in nazwy and g != f:
            if m.group(2):
                if g not in w: w.append(g)
            elif g not in p and g not in w:
                p.append(g)
    wola[f], wskaz[f] = w, p
wola_poza = sorted(t for t in poza_tok if t in nazwy)    # od 1.2: wolane z metod klas / static_assert / inicjalizatorow

slad = {}
for f, (_, cialo, _, _) in funkcje.items():
    s = sorted(set(re.findall(r'crumb0\((C0_\w+)\)', cialo)) | set(re.findall(r'\bcrumb\((CR_\w+)', cialo)))
    if s: slad[f] = s

# ---- rdzenie: osiagalnosc od korzeni (wywolania + przekazane wskazniki) ----
def osiagalne(start):
    seen, stos = set(), [x for x in start if x in funkcje]
    while stos:
        f = stos.pop()
        if f in seen: continue
        seen.add(f)
        stos += [g for g in wola.get(f, []) + wskaz.get(f, []) if g not in seen]
    return seen

przerw = {f for f in PRZERWANIA if f in funkcje}
start0 = list(KORZENIE[0]) + [f for f, r in PRZERWANIA.items() if r == 0]
start1 = list(KORZENIE[1]) + [f for f in funkcje if f.startswith(RDZEN_1_PREFIKSY)] + [f for f, r in PRZERWANIA.items() if r == 1]
r0, r1 = osiagalne(start0), osiagalne(start1)
# wskazniki z rdzenia 0 do callbackow TinyUSB nie czynia ich funkcjami rdzenia 0
for f in funkcje:
    if f.startswith(RDZEN_1_PREFIKSY) and f not in osiagalne(KORZENIE[0]): r0.discard(f)

def rdzen(f):
    if f in przerw: return "przerwanie"
    a, b = f in r0, f in r1
    return "oba" if a and b else "0" if a else "1" if b else "?"

# ---- zmienne globalne ----
def poziom0(s):
    """tekst poziomu 0: zawartosc klamer i cialo funkcji usuniete (zostaje {} )"""
    out, d, fun = [], 0, False
    for ch in s:
        if ch == "{":
            if d == 0:
                przed = "".join(out).rstrip()
                fun = przed.endswith(")") or przed.endswith("const")   # cialo funkcji - koniec deklaracji
                out.append("{}")
            d += 1
        elif ch == "}":
            d -= 1
            if d == 0 and fun: out.append(";")
        elif d == 0:
            out.append(ch)
        elif ch == "\n":
            out.append("\n")
    return "".join(out)

TYPY_POMIN = ("typedef", "using", "enum", "template", "namespace", "extern", "return")
zmienne = {}   # nazwa -> {volatile, const, linia}
p0 = poziom0(kod)
pos = 0
for st in p0.split(";"):
    linia0 = p0.count("\n", 0, pos) + 1
    pos += len(st) + 1
    st2 = re.sub(r'^[ \t]*#.*$', "", st, flags=re.M)          # dyrektywy preprocesora
    lead = len(st2) - len(st2.lstrip())
    lin = linia0 + st2[:lead].count("\n")
    st2 = " ".join(st2.split())
    if not st2 or st2.startswith(TYPY_POMIN): continue
    ms = re.match(r'^(?:struct|class)\s+(\w+)\s*(?::[^{]*)?\{\}\s*', st2)   # struct X { } zmienna
    if ms: st2 = ms.group(1) + " " + st2[ms.end():]
    if not st2 or st2 in ("}",): continue
    if st2.startswith(("struct ", "class ")) and "=" not in st2 and "{}" not in st2: continue   # deklaracja wyprzedzajaca
    m = re.fullmatch(r'(\w+)\(\s*(\w+)\s*\)', st2)              # makro deklarujace, np. auto_init_mutex(logMtx)
    if m:
        zmienne.setdefault(m.group(2), {"volatile": False, "const": False, "linia": lin, "typ": m.group(1)}); continue
    przed = st2.split("=", 1)[0]
    if "(" in przed and re.search(r'\(\s*\)|\(\s*(const\s+)?[\w:<>]+[\s\*&]+\w+|\(\s*void\s*\)|\.\.\.', przed):
        continue                                                 # prototyp funkcji
    if re.search(r'\boperator\b', przed): continue
    vol = bool(re.search(r'\bvolatile\b', przed))
    cst = bool(re.search(r'\b(const|constexpr)\b', przed))
    # deklaratory rozdzielone przecinkami (poza nawiasami)
    czesci, d, b = [], 0, ""
    for ch in st2:
        if ch in "([{<": d += 1
        elif ch in ")]}>": d -= 1
        if ch == "," and d == 0: czesci.append(b); b = ""
        else: b += ch
    czesci.append(b)
    typ0 = ""
    for k, cz in enumerate(czesci):
        cz = cz.split("=", 1)[0]
        cz = re.sub(r'\([^()]*\)\s*$', "", cz)                  # obiekt z konstruktorem: WebServer server(80)
        cz = re.sub(r'\[[^\]]*\]', "", cz).strip()               # tablice
        idn = re.findall(r'[A-Za-z_]\w*', cz)
        if not idn: continue
        n = idn[-1]
        if k == 0 and len(idn) < 2: continue                     # sam typ, bez nazwy
        if n in ("PROGMEM",) and len(idn) > 1: n = idn[-2]
        if n in nazwy or n in SLOWA: continue
        if k == 0: typ0 = " ".join(idn[:-1])[:40]
        zmienne.setdefault(n, {"volatile": vol, "const": cst, "linia": lin, "typ": typ0})

# uzycie zmiennych w funkcjach
uzycie = {z: [] for z in zmienne}
fun_zm = {f: [] for f in funkcje}
for f, (_, cialo, _, _) in funkcje.items():
    tok = rozwin(set(re.findall(r'\b[A-Za-z_]\w*\b', cialo)))   # od 1.2: z makrami
    for z in zmienne:
        if z in tok:
            uzycie[z].append(f); fun_zm[f].append(z)

def rdzenie_zm(z):
    s = set()
    for f in uzycie[z]:
        r = rdzen(f)
        if r == "oba": s |= {"0", "1"}
        elif r in ("0", "1"): s.add(r)
        elif r == "przerwanie": s.add("p")
    return s

# od 1.2: zmienne uzyte tylko w metodach klas / inicjalizatorach (deklaracja sama w sobie sie nie liczy)
poza_zm = set()
for z in zmienne:
    if z in poza_tok and len(re.findall(r'\b' + re.escape(z) + r'\b', poza)) > 1: poza_zm.add(z)

def klasa_zm(z):
    s = rdzenie_zm(z)
    if z in ZEWNETRZNE: return "biblioteka"
    if not uzycie[z]: return "poza funkcjami" if z in poza_zm else "nieuzywana"
    if {"0", "1"} <= s: return "wspolna"
    if "p" in s: return "przerwanie"
    if s == {"0"}: return "rdzen 0"
    if s == {"1"}: return "rdzen 1"
    return "?"

MUTEX = re.compile(r'\b(mutex_\w+|critical_section_\w+|spin_lock\w*|\w*Lock)\s*\(')   # muteks / sekcja krytyczna / wlasne xxxLock()
BEZPIECZNE_TYPY = {"Ring"}                           # kolejka jednokierunkowa miedzy rdzeniami (volatile wewnatrz)
def uwaga_zm(z):
    v = zmienne[z]; kl = klasa_zm(z)
    if v["const"]: return ""
    if v["typ"] in ("auto_init_mutex",) or re.search(r'mutex|Mutex|Mtx$', z): return ""
    if v["typ"].split()[-1:] and v["typ"].split()[-1] in BEZPIECZNE_TYPY: return "kolejka miedzy rdzeniami (" + v["typ"].split()[-1] + ")"
    if kl == "wspolna" and not v["volatile"]:
        pod = all(MUTEX.search(funkcje[f][1]) for f in uzycie[z])
        return "wspolna bez volatile - pod muteksem" if pod else "SPRAWDZ: wspolna bez volatile i bez muteksu"
    if kl == "przerwanie" and not v["volatile"]: return "SPRAWDZ: uzywana w przerwaniu bez volatile"
    if v["volatile"] and kl in ("rdzen 0", "rdzen 1"): return "volatile, a tylko jeden rdzen (nieszkodliwe)"
    return ""

# ---- DRZEWO.md ----
linie, widziane = [], set()
def drzewo(f, g, sciezka):
    znak = f" `{', '.join(slad[f])}`" if f in slad else ""
    if f in sciezka:
        linie.append("  " * g + f"- {f} ↺"); return
    if g >= MAXG:
        linie.append("  " * g + f"- {f} …"); return
    if f in widziane and wola.get(f):
        linie.append("  " * g + f"- {f} (wyżej){znak}"); return
    widziane.add(f)
    linie.append("  " * g + f"- **{f}**{znak}" if g == 0 else "  " * g + f"- {f}{znak}")
    for h in wola.get(f, []):
        drzewo(h, g + 1, sciezka | {f})

for root in KORZENIE[0] + KORZENIE[1]:
    if root in funkcje:
        linie.append(f"\n### {root} (linia {funkcje[root][0]})\n")
        drzewo(root, 0, frozenset())

wolane = {h for w in wola.values() for h in w} | {h for w in wskaz.values() for h in w} | set(wola_poza) | set(ZEWNETRZNE)
korzenie_wsz = set(KORZENIE[0] + KORZENIE[1])
osierocone = sorted(f for f in nazwy if f not in wolane and f not in korzenie_wsz and f not in widziane
                    and not f.startswith(RDZEN_1_PREFIKSY) and f not in przerw and not f.startswith("__wrap_"))
owiniete = sorted(f for f in nazwy if f.startswith("__wrap_"))   # od 1.2: podmiany linkera (--wrap w platform.local.txt)

KL_KOL = ["wspolna", "przerwanie", "rdzen 0", "rdzen 1", "poza funkcjami", "biblioteka", "nieuzywana", "?"]
zm_lista = sorted((z for z in zmienne if not zmienne[z]["const"]), key=lambda z: (KL_KOL.index(klasa_zm(z)), z.lower()))
ile = {k: sum(1 for z in zm_lista if klasa_zm(z) == k) for k in KL_KOL}
ostrz = [z for z in zm_lista if uwaga_zm(z).startswith("SPRAWDZ")]

os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)   # folder wyniku (np. analiza\) tworzony, gdy go nie ma
with open(out_path, "w", encoding="utf-8") as o:
    o.write(f"# Drzewo wywołań – Pico2W flasher {ver}\n\n")
    o.write(f"Wygenerowane {datetime.date.today()} skryptem `zrob_drzewo.py` {WERSJA_SKRYPTU} z `{sciezka_pokaz(src_path)}` ({len(funkcje)} funkcji, "
            f"{len(zm_lista)} zmiennych globalnych). Widok do klikania: `{os.path.basename(html_path)}`. "
            "Przybliżone: funkcje z lambd (np. obsługa strony w `server.on`) są liczone do funkcji, w której lambda leży; "
            "`(wyżej)` = rozwinięte wcześniej, `↺` = rekurencja, `…` = głębiej niż limit. "
            "W nawiasach `C0_…`/`CR_…` – ślad watchdoga ustawiany w tej funkcji.\n")
    o.write("\n".join(linie))
    o.write("\n\n## Ślady watchdoga – gdzie ustawiane\n\n| Ślad | Funkcja (linia) |\n| --- | --- |\n")
    for s_ in sorted({x for v in slad.values() for x in v}):
        o.write(f"| `{s_}` | " + ", ".join(f"{f} ({funkcje[f][0]})" for f in sorted(slad) if s_ in slad[f]) + " |\n")
    o.write("\n## Zmienne globalne wg rdzeni\n\n")
    o.write("Rdzeń 0 = sieć (setup/loop), rdzeń 1 = USB (setup1/loop1, callbacki TinyUSB), przerwanie = strażnik. "
            "Stałe (`const`/`constexpr`) pominięte. Zmienna lokalna o tej samej nazwie da fałszywe trafienie.\n\n")
    o.write(" · ".join(f"{k}: {ile[k]}" for k in KL_KOL if ile[k]) + "\n")
    if ostrz:
        o.write("\n**Do sprawdzenia** (to nie wykryte błędy, tylko miejsca do przejrzenia: wspólna zmienna bez `volatile` i bez muteksu "
                "bywa poprawna, np. zapisywana tylko przed startem drugiego rdzenia): " + ", ".join(f"`{z}`" for z in ostrz) + "\n")
    o.write("\n| Zmienna | Linia | volatile | Klasa | Uwagi | Funkcje |\n| --- | --- | --- | --- | --- | --- |\n")
    for z in zm_lista:
        u = uzycie[z]
        fu = ", ".join(u[:8]) + (f" … (+{len(u) - 8})" if len(u) > 8 else "")
        o.write(f"| `{z}` | {zmienne[z]['linia']} | {'tak' if zmienne[z]['volatile'] else ''} | {klasa_zm(z)} | {uwaga_zm(z)} | {fu} |\n")
    o.write("\n## Funkcje niewywoływane bezpośrednio\n\n")
    if osierocone:
        o.write("Wołane przez wskaźnik w sposób niewidoczny dla skryptu albo nieużywane (kandydaci do usunięcia - sprawdzić):\n\n")
        o.write(", ".join(f"`{f}` ({funkcje[f][0]})" for f in osierocone) + "\n")
    else:
        o.write("Brak - każda funkcja jest wołana z kodu, makra, metody klasy albo z biblioteki.\n")
    if wola_poza:
        o.write("\nWołane z metod klas / static_assert / inicjalizatorów (poza drzewem): " + ", ".join(f"`{f}`" for f in wola_poza) + "\n")
    if owiniete:
        o.write(f"\nPodmiany linkera (`--wrap` w platform.local.txt, wołane przez bibliotekę LittleFS): {len(owiniete)} funkcji `__wrap_lfs_*`\n")

# ---- drzewo.html ----
dane = {
    "wersja": ver, "data": str(datetime.date.today()), "skrypt": WERSJA_SKRYPTU,
    "korzenie": {"Rdzeń 0 (sieć)": list(KORZENIE[0]), "Rdzeń 1 (USB)": list(KORZENIE[1]),
                 "Callbacki USB i przerwania": sorted([f for f in funkcje if f.startswith(RDZEN_1_PREFIKSY)] + list(przerw)),
                 "Niewywoływane bezpośrednio": osierocone},
    "f": {f: {"l": funkcje[f][0], "r": rdzen(f), "w": wola[f], "p": wskaz[f], "z": [z for z in fun_zm[f] if not zmienne[z]["const"]], "s": slad.get(f, []),
              "k": f in ZWIN} for f in funkcje},
    "v": {z: {"l": zmienne[z]["linia"], "vol": zmienne[z]["volatile"], "k": klasa_zm(z), "u": uzycie[z], "x": uwaga_zm(z)}
          for z in zm_lista},
}
dane["wolajacy"] = {}
for f in funkcje:
    for h in wola[f] + wskaz[f]:
        dane["wolajacy"].setdefault(h, []).append(f)

HTML = r"""<!DOCTYPE html><html lang="pl"><head><meta charset="utf-8"><title>Drzewo – Pico2W flasher __VER__</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;display:flex;height:100vh;background:#fafafa;color:#222}
#lewy{width:55%;overflow:auto;padding:10px 14px;border-right:1px solid #ccc;box-sizing:border-box}
#prawy{flex:1;overflow:auto;padding:10px 14px;box-sizing:border-box}
h1{font-size:16px;margin:4px 0 8px} h2{font-size:14px;margin:14px 0 4px}
input{width:100%;padding:6px;box-sizing:border-box;font-size:14px}
ul{list-style:none;margin:0;padding-left:16px} li{margin:1px 0;white-space:nowrap}
.n{cursor:pointer;padding:0 4px;border-radius:3px;font-family:monospace;font-size:13px}
.n:hover{outline:1px solid #888}
.r0{background:#dbe8ff}.r1{background:#d8f5d8}.roba{background:#ffe2b8}.rprzerwanie{background:#ead9ff}.r\?{background:#eee}
.t{display:inline-block;width:14px;color:#666;cursor:pointer}
.m{color:#888;font-size:12px}.ost{color:#b00;font-weight:bold}
.zn{background:#ff0 !important}
table{border-collapse:collapse;font-size:12px} td,th{border:1px solid #ccc;padding:2px 5px;text-align:left}
.leg span{margin-right:8px;padding:1px 5px;border-radius:3px;font-size:12px}
</style></head><body>
<div id="lewy"><h1>Drzewo wywołań – Pico2W flasher __VER__ <span class="m">(__DATA__, zrob_drzewo __SKR__)</span></h1>
<input id="szukaj" placeholder="Szukaj funkcji albo zmiennej (Enter)">
<div class="leg" style="margin:6px 0"><span class="r0">rdzeń 0</span><span class="r1">rdzeń 1</span><span class="roba">oba rdzenie</span><span class="rprzerwanie">przerwanie</span><span class="r?">nieprzypisana</span></div>
<div id="drzewo"></div></div>
<div id="prawy"><h1>Szczegóły</h1><div id="szcz">Kliknij funkcję albo zmienną.</div>
<h2>Zmienne globalne</h2><div id="zm"></div></div>
<script>
const D=__DANE__;
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!==undefined)e.textContent=x;return e};
function wezel(f,sciezka){
  const li=el('li'),fn=D.f[f]; const dz=fn?fn.w.concat(fn.p):[];
  const t=el('span','t',dz.length?'▸':' '); li.appendChild(t);
  const n=el('span','n r'+(fn?fn.r:'?'),f); n.dataset.f=f; n.onclick=()=>pokaz(f); li.appendChild(n);
  if(fn&&fn.s.length) li.appendChild(el('span','m',' '+fn.s.join(', ')));
  if(sciezka.has(f)){t.textContent='↺';return li}
  let ul=null;
  const rozwin=()=>{ if(!dz.length)return;
    if(ul){ul.style.display=ul.style.display=='none'?'':'none';t.textContent=ul.style.display=='none'?'▸':'▾';return}
    ul=el('ul'); const s=new Set(sciezka); s.add(f);
    dz.forEach(g=>ul.appendChild(wezel(g,s))); li.appendChild(ul); t.textContent='▾'; };
  t.onclick=rozwin; li.rozwin=rozwin; return li;
}
function buduj(){const d=document.getElementById('drzewo');d.innerHTML='';
  for(const [k,lst] of Object.entries(D.korzenie)){ if(!lst.length)continue;
    d.appendChild(el('h2','',k+' ('+lst.length+')')); const ul=el('ul');
    lst.forEach(f=>{const li=wezel(f,new Set());ul.appendChild(li); if(!D.f[f]||!D.f[f].k) if(k.startsWith('Rdzeń')) li.rozwin();});
    d.appendChild(ul);}}
function lista(t,arr,typ){const p=el('div');p.appendChild(el('b','',t+' ('+arr.length+'): '));
  arr.forEach((x,i)=>{const s=el('span','n '+(typ=='f'?'r'+(D.f[x]?D.f[x].r:'?'):''),x);
    s.onclick=()=>typ=='f'?pokaz(x):pokazZm(x); p.appendChild(s); if(i<arr.length-1)p.appendChild(document.createTextNode(' '));});
  return p}
const RN={'0':'rdzeń 0','1':'rdzeń 1','oba':'OBA rdzenie','przerwanie':'przerwanie','?':'nieprzypisana'};
function pokaz(f){const fn=D.f[f],s=document.getElementById('szcz');s.innerHTML='';
  s.appendChild(el('h2','',f+'  (linia '+fn.l+', '+RN[fn.r]+')'));
  if(fn.s.length)s.appendChild(el('div','m','ślad watchdoga: '+fn.s.join(', ')));
  s.appendChild(lista('Woła',fn.w,'f')); if(fn.p.length)s.appendChild(lista('Przekazuje jako wskaźnik',fn.p,'f'));
  s.appendChild(lista('Wołana przez',D.wolajacy[f]||[],'f')); s.appendChild(lista('Zmienne globalne',fn.z,'z'));
  zaznacz(new Set([f]));}
function pokazZm(z){const v=D.v[z],s=document.getElementById('szcz');if(!v)return;s.innerHTML='';
  s.appendChild(el('h2','',z+'  (linia '+v.l+(v.vol?', volatile':'')+', '+v.k+')'));
  if(v.x)s.appendChild(el('div',v.x.startsWith('SPRAWDZ')?'ost':'m',v.x));
  s.appendChild(lista('Używana w',v.u,'f')); zaznacz(new Set(v.u));}
function zaznacz(zb){document.querySelectorAll('#drzewo .n').forEach(n=>n.classList.toggle('zn',zb.has(n.dataset.f)))}
function tabelaZm(){const t=el('table');const h=el('tr');['zmienna','linia','vol','klasa','uwagi'].forEach(x=>h.appendChild(el('th','',x)));t.appendChild(h);
  for(const [z,v] of Object.entries(D.v)){const r=el('tr');const c=el('td');const s=el('span','n',z);s.onclick=()=>pokazZm(z);c.appendChild(s);r.appendChild(c);
    r.appendChild(el('td','',v.l));r.appendChild(el('td','',v.vol?'tak':''));r.appendChild(el('td','',v.k));r.appendChild(el('td',v.x.startsWith('SPRAWDZ')?'ost':'',v.x));t.appendChild(r);}
  document.getElementById('zm').appendChild(t);}
document.getElementById('szukaj').onkeydown=e=>{if(e.key!='Enter')return;const q=e.target.value.trim();
  if(D.f[q])return pokaz(q); if(D.v[q])return pokazZm(q);
  const ql=q.toLowerCase();const f=Object.keys(D.f).filter(x=>x.toLowerCase().includes(ql)),v=Object.keys(D.v).filter(x=>x.toLowerCase().includes(ql));
  const s=document.getElementById('szcz');s.innerHTML='';s.appendChild(el('h2','','Wyniki: '+q));s.appendChild(lista('Funkcje',f,'f'));s.appendChild(lista('Zmienne',v,'z'));};
buduj();tabelaZm();
</script></body></html>"""
try:
    with open(html_path, "w", encoding="utf-8") as o:
        o.write(HTML.replace("__DANE__", json.dumps(dane, ensure_ascii=False)).replace("__VER__", ver)
                .replace("__DATA__", dane["data"]).replace("__SKR__", WERSJA_SKRYPTU))
except Exception as e:
    print(f"zrob_drzewo: HTML - {e}")
print(f"{sciezka_pokaz(out_path)}: {len(funkcje)} funkcji, {len(zm_lista)} zmiennych ({ile['wspolna']} wspolnych, {len(ostrz)} do sprawdzenia), wersja {ver}")
