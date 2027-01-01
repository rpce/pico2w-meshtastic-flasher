"""sprawdz_tlumaczenie.py - kontrola tlumaczenia PL/EN projektu Pico2W flasher (od 1.09.s-t1).

Uzycie:  python narzedzia/sprawdz_tlumaczenie.py [folder szkicu]      (domyslnie: folder nad narzedzia/)

Zbiera pary tekstow:
  .ino                     L("polski", "english")
  strona/*.html, *.js      {{polski||english}}
  narzedzia/*.py           L("polski", "english")   (od rundy ze skryptem)
i sprawdza:
  1. ten sam zestaw i kolejnosc formatow (%s %u %lu %d %.1f ...) w obu wersjach - inaczej Pico moze sie wywrocic,
  2. FRAZY CHRONIONE (nie dotyczy wiadomosci LoRa i zdarzen logf/logText - tych strona i skrypt nie parsuja -
     ani linii z komentarzem "// L-ok: powod", sprawdzonych recznie, ani tekstow samej strony {{pl||en}} - te tylko wyswietla
     przegladarka; miejsca, gdzie skrypt strony sprawdza wlasny tekst (textContent), trzeba pilnowac recznie): teksty, ktorych szuka strona (match/indexOf/includes/startsWith) i wyslij_firmware.py
     (re.search, "..." in r.text, startswith) - w wersji EN musza zostac bez zmian (to protokol, nie tekst dla ludzi),
  3. ten sam tekst polski przetlumaczony dwojako (ostrzezenie - spojnosc),
  4. puste albo identyczne pary (ostrzezenie - niepotrzebne L()).
5. (od 1.09.t) licznik tekstow, ktore zostaly po polsku w .ino poza L() - informacyjnie, cel 0.
Wynik: analiza/TLUMACZENIE.md (tabela wszystkich par) i podsumowanie na ekranie.
Blad (pkt 1-2) = kod wyjscia 1.
"""
import os
import re
import sys

LIT = r'"(?:\\.|[^"\\])*"'
RX_L = re.compile(r'\bL\(\s*(%s)\s*,\s*(%s)\s*\)' % (LIT, LIT))
RX_WEB = re.compile(r"\{\{([^\n]*?)\|\|([^\n]*?)\}\}")
RX_FMT = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z|j|t)?[diouxXcsfFeEgGp%]")


def odlit(s):                                          # literal C/Python -> tekst
    return bytes(s[1:-1], "utf-8").decode("unicode_escape").encode("latin-1").decode("utf-8")


def linia(t, poz):
    return t.count("\n", 0, poz) + 1


def wywolania(t, nazwa):                              # zakresy argumentow wywolan funkcji nazwa(...)
    z = []
    for m in re.finditer(r"\b%s\(" % nazwa, t):
        i = j = m.end(); d = 1
        while d and j < len(t):
            c = t[j]
            if c == '"':
                j += 1
                while j < len(t) and t[j] != '"':
                    j += 2 if t[j] == "\\" else 1
            elif c == "(":
                d += 1
            elif c == ")":
                d -= 1
            j += 1
        z.append((i, j))
    return z


def zbierz(szkic):
    pary = []                                          # (plik, linia, pl, en, rodzaj)
    for nazwa in sorted(os.listdir(szkic)):
        if nazwa.endswith(".ino"):
            t = open(os.path.join(szkic, nazwa), encoding="utf-8").read()
            lora = wywolania(t, "queueLora") + wywolania(t, "queueLoraReport")
            logi = wywolania(t, "logf") + wywolania(t, "logText") + wywolania(t, "LOG_RZADKO") + \
                   wywolania(t, "naprawaZapis") + wywolania(t, "naprZrobilbym")   # od t2: zdarzenia Pico; od t6b: zapisy napraw (tez tylko do zdarzen)
            for m in RX_L.finditer(t):
                if "//" in t[t.rfind("\n", 0, m.start()) + 1:m.start()]:
                    continue                           # w komentarzu
                rodz = "LoRa" if any(a <= m.start() < b for a, b in lora) else \
                       "log" if any(a <= m.start() < b for a, b in logi) else ""
                ln_ = t[t.rfind("\n", 0, m.start()) + 1:t.find("\n", m.end())]
                if "// L-ok" in ln_ and not rodz:
                    rodz = "ok"                        # od t6b: "// L-ok: powod" w linii - sprawdzone recznie, frazy chronione nie dotycza
                pary.append((nazwa, linia(t, m.start()), odlit(m.group(1)), odlit(m.group(2)), rodz))
    kat = os.path.join(szkic, "strona")
    if os.path.isdir(kat):
        for nazwa in sorted(os.listdir(kat)):
            if nazwa.endswith((".html", ".js")):
                t = open(os.path.join(kat, nazwa), encoding="utf-8").read()
                for m in RX_WEB.finditer(t):
                    pary.append(("strona/" + nazwa, linia(t, m.start()), m.group(1), m.group(2), "strona"))
    kat = os.path.join(szkic, "narzedzia")
    if os.path.isdir(kat):
        for nazwa in sorted(os.listdir(kat)):
            if nazwa.endswith(".py") and nazwa != os.path.basename(__file__):
                t = open(os.path.join(kat, nazwa), encoding="utf-8").read()
                for m in RX_L.finditer(t):
                    if "#" in t[t.rfind("\n", 0, m.start()) + 1:m.start()]:
                        continue
                    pary.append(("narzedzia/" + nazwa, linia(t, m.start()), odlit(m.group(1)), odlit(m.group(2)), "skrypt"))
    return pary


def kawalki(wzor):                                     # z wyrazenia regularnego: same zwykle fragmenty tekstu
    w = re.sub(r"\\[dDsSwWbB]|\\.", "\x00", wzor)
    w = re.sub(r"\[[^\]]*\]|\([?][:=!]|[()*+?{}|^$.]", "\x00", w)
    return [k.strip() for k in w.split("\x00") if len(k.strip()) >= 4 and re.search(r"[A-Za-z]{3}", k)]


def frazy_chronione(szkic):
    fr = {}                                            # fraza -> gdzie
    p = os.path.join(szkic, "strona", "strona.html")
    if os.path.isfile(p):
        t = open(p, encoding="utf-8").read()
        for m in re.finditer(r"\.match\(/((?:\\/|[^/\n])+)/", t):
            if "{{" in m.group(1):                       # od 1.09.t: wzorzec w obu jezykach ({{pl||en}}) - nie jest fraza chroniona
                continue
            for k in kawalki(m.group(1)):
                fr.setdefault(k, "strona.html:%d" % linia(t, m.start()))
        for m in re.finditer(r"\.(?:indexOf|includes|startsWith|endsWith)\(\s*'([^'\n]+)'", t):
            if re.search(r"[A-Za-z]{3}", m.group(1)) and len(m.group(1)) >= 4 and "{{" not in m.group(1):
                fr.setdefault(m.group(1), "strona.html:%d" % linia(t, m.start()))
    p = os.path.join(szkic, "narzedzia", "wyslij_firmware.py")
    if os.path.isfile(p):
        t = open(p, encoding="utf-8").read()
        for m in re.finditer(r're\.(?:search|match|findall|fullmatch)\(\s*r?"((?:\\.|[^"\\])*)"', t):
            for k in kawalki(m.group(1)):
                fr.setdefault(k, "wyslij_firmware.py:%d" % linia(t, m.start()))
        for m in re.finditer(r'"([^"\n]{4,})"\s+(?:not\s+)?in\s+(?:r\.text|t|st|inf|tekst|stan)\b', t):
            l_ = t[t.rfind("\n", 0, m.start()) + 1:t.find("\n", m.end())]
            if re.search(r'"[^"\n]+" in r\.text or "[^"\n]+" in r\.text', l_) or "any(x in r.text" in l_:
                continue                                 # od 1.09.t: skrypt przyjmuje tekst PL i EN
            if re.search(r"[A-Za-z]{3}", m.group(1)):
                fr.setdefault(m.group(1), "wyslij_firmware.py:%d" % linia(t, m.start()))
        for m in re.finditer(r'\.startswith\(\s*"([^"\n]{4,})"', t):
            if re.search(r"[A-Za-z]{3}", m.group(1)) and not m.group(1).startswith(("--", "firmware-", "base64:")):
                fr.setdefault(m.group(1), "wyslij_firmware.py:%d" % linia(t, m.start()))
    return fr


# ---- od 1.09.t (8e): licznik tekstow, ktore zostaly po polsku poza L(...) - wynik informacyjny, nie blad ----
# Pomija: komentarze, #error/#warning, linie z "// L-ok: powod" (tekst celowo po polsku: protokol, klucze, dane), sciezki /...
POL = set("""brak wezel wezla wezlow wezlem wezle pakiet pakietu pakiety pakietow haslo hasla hasel wlacz wlaczony wlaczone wlaczona wlaczenie wylacz wylaczony
wylaczone wylaczona wylaczenie ustaw ustawien ustawienia ustawiono kopia kopii kopie blad bledu bledy zapis zapisu zapisano plik pliku pliki zostal zostala zostalo zostaje zostana
jeszcze nie albo oraz przez podaj tylko bez dla jest sa gdy po na do za od ze sie czas czasu teraz przed potem juz tak lub ani aby zeby moze trwa trwania odpowiedz odpowiedzi
wgrywanie wgranie wgrany wgrana wgrane wgraj wgrac instalacja instalacji pelna pelny pelne aktualizacja aktualizacji program programu strona strony skrypt skryptu
uruchom restartu ponowny ponownie polaczenie polaczenia sieci siec zasilanie zasilania bledne bledny zly zle poprawnie nieudane nieudany udane udany gotowe gotowy
wiecej mniej godz dni dzien raz razy kazdy kazda kazde zadanie zadania zmiana zmiany zmien zmieniono sprawdz sprawdzanie usun usuniety usunieto usuniete
pobierz pobrano pobieranie wyslij wyslano wysylka wysylanie mailem maila mail odbiorca serwer nadawca zdarzenia zdarzen naprawa naprawy naprawe ochrona ochrony poziom
uwaga stan stanu dostep dostepu odmowa wymagane wymagany zbyt duzy duza duze mala maly male wolne wolnego zajete zajety pamieci pamiec flasha
kanal kanalu nazwa nazwy znaki znakow cyfry ktory ktora ktore jako takze rowniez wiec chyba prosze probuj sprobuj pozniej wezlow nowy nowa nowe stary stara stare
ostatni ostatnia ostatnie starszy pewny pewna utworzony wgrany uzbrojona nauczony wzorzec startu start zrobilbym zrobione przywroc przywracanie przywrocono""".split())
RX_LIT2 = re.compile(r'"((?:\\.|[^"\\])*)"')
RX_L2 = re.compile(r'\bL\(\s*"(?:\\.|[^"\\])*"\s*,\s*"(?:\\.|[^"\\])*"\s*\)')
def polski(t):
    if re.search('[ąćęłńóśźżĄĆĘŁŃÓŚŹŻ]', t): return True
    if ' ' not in t.strip(): return False                     # jedno slowo bez spacji: klucz, sciezka, znacznik - nie tekst dla ludzi
    if t.startswith('/') and ' ' not in t: return False
    w = re.findall(r'[A-Za-z]+', t)
    if not w: return False
    trafy = sum(1 for x in w if x.lower() in POL and not x.isupper() or (x.isupper() and len(x) > 3 and x.lower() in POL))
    return trafy >= 1 and (len(w) >= 2 or ' ' in t)
def zostalo(tekst):
    out = []; wkom = False
    for n, l in enumerate(tekst.split('\n'), 1):
        s = l.strip()
        if wkom:
            if '*/' in s: wkom = False
            continue
        if s.startswith('/*') and '*/' not in s: wkom = True; continue
        if s.startswith('//') or s.startswith('#include') or s.startswith('#error') or s.startswith('#warning') or 'L-ok' in l: continue
        c = RX_L2.sub('""', l)
        # obetnij komentarz // poza literalami
        poza, i, q = [], 0, False
        while i < len(c):
            ch = c[i]
            if ch == '\\' and q: i += 2; continue
            if ch == '"': q = not q
            if not q and c.startswith('//', i): break
            i += 1
        c = c[:i]
        for m in RX_LIT2.finditer(c):
            if polski(m.group(1)): out.append((n, m.group(1)))
    return out


def main():
    szkic = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    pary = zbierz(szkic)
    fr = frazy_chronione(szkic)
    bledy, ostrz = [], []
    widziane = {}
    for plik, ln, pl, en, rodz in pary:
        gdzie = "%s:%d" % (plik, ln)
        if RX_FMT.findall(pl) != RX_FMT.findall(en):
            bledy.append("%s  formaty sie roznia: PL %s / EN %s  (%r)" % (gdzie, RX_FMT.findall(pl), RX_FMT.findall(en), pl[:60]))
        for f, skad in fr.items():                     # wiadomosci LoRa i zdarzenia (log) czyta czlowiek - strona i skrypt ich nie parsuja
            if rodz not in ("LoRa", "log", "ok", "strona") and f in pl and f not in en:   # od t7: teksty strony wyswietla przegladarka - frazy chronione dotycza odpowiedzi Pico
                (bledy if re.search(r"[ :|=]", f) else ostrz).append(
                    "%s  fraza chroniona %r (szuka jej %s) zmieniona w EN" % (gdzie, f, skad))
        if not pl.strip() or not en.strip():
            ostrz.append("%s  pusty tekst" % gdzie)
        elif pl == en:
            ostrz.append("%s  PL == EN (niepotrzebne L)" % gdzie)
        if pl in widziane and widziane[pl][0] != en:
            ostrz.append("%s  %r: inaczej niz w %s (%r / %r)" % (gdzie, pl[:50], widziane[pl][1], en[:40], widziane[pl][0][:40]))
        widziane.setdefault(pl, (en, gdzie))
    kat = os.path.join(szkic, "analiza")
    os.makedirs(kat, exist_ok=True)
    esc = lambda s: s.replace("|", "\\|").replace("\n", "\\n")
    with open(os.path.join(kat, "TLUMACZENIE.md"), "w", encoding="utf-8", newline="\n") as f:
        f.write("# Tlumaczenie PL/EN - %d par, %d fraz chronionych\n\n" % (len(pary), len(fr)))
        f.write("## Frazy chronione (nie tlumaczyc w odpowiedziach Pico)\n\n| fraza | szuka jej |\n|---|---|\n")
        for k in sorted(fr):
            f.write("| `%s` | %s |\n" % (esc(k), fr[k]))
        f.write("\n## Pary\n\n| plik:linia | rodzaj | polski | english |\n|---|---|---|---|\n")
        for plik, ln, pl, en, rodz in pary:
            f.write("| %s:%d | %s | %s | %s |\n" % (plik, ln, rodz, esc(pl), esc(en)))
        if bledy or ostrz:
            f.write("\n## Bledy i ostrzezenia\n\n" + "".join("- BLAD %s\n" % b for b in bledy) + "".join("- uwaga %s\n" % o for o in ostrz))
    ino = os.path.join(szkic, "pico2w_flasher_meshtastic.ino")
    zost = zostalo(open(ino, encoding="utf-8", errors="replace").read()) if os.path.exists(ino) else []
    with open(os.path.join(kat, "TLUMACZENIE.md"), "a", encoding="utf-8", newline="\n") as f:
        f.write("\n## Zostalo po polsku (.ino, poza L) - %d\n\n" % len(zost) + "".join("- %d: `%s`\n" % (n, esc(t)) for n, t in zost))
    pliki = {}
    for plik, _, _, _, rodz in pary:
        k = plik + (" " + rodz if rodz else "")
        pliki[k] = pliki.get(k, 0) + 1
    print("sprawdz_tlumaczenie: %d par (%s), %d fraz chronionych -> analiza/TLUMACZENIE.md"
          % (len(pary), ", ".join("%s %d" % kv for kv in sorted(pliki.items())) or "brak", len(fr)))
    for o in ostrz:
        print("  uwaga:", o)
    print("  zostalo po polsku w .ino: %d tekstow (lista na koncu analiza/TLUMACZENIE.md; cel 0, celowo polskie: // L-ok)" % len(zost))
    for b in bledy:
        print("  BLAD:", b)
    if bledy:
        sys.exit(1)
    print("  OK - bez bledow")


if __name__ == "__main__":
    main()
