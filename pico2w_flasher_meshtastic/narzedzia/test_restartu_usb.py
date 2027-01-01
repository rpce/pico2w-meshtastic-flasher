#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
test_restartu_usb.py - test ciszy USB po restarcie wezla Meshtastic (ESP32-S3, port sprzetowy 303A:1001)

Cel: sprawdzic, czy PC (inny host USB niz Pico) gubi poczatek startu wezla po restarcie
programowym (rst:0xc, jak po zapisie konfiguracji) albo po resecie RTS (rst:0x15).
Skrypt robi N cykli: restart -> zapis wszystkiego, co przyjdzie z portu, z czasem w ms ->
pomiar przerwy po linii ROM "entry 0x..." (start programu Meshtastic).

Wymagania: Python 3, pyserial  (py -m pip install pyserial)
Wezel podlaczony do PC (Pico odlaczone od wezla). Port zamkniety w innych programach (PuTTY, CLI).

Przyklady (Windows):
  py test_restartu_usb.py COM20                 # 5 cykli restartu programowego (polecenie przez API)
  py test_restartu_usb.py COM20 --tryb rts      # 5 cykli resetu RTS (porownanie)
  py test_restartu_usb.py COM20 --ile 10 --czekaj 40
Linux: py -> python3, port np. /dev/ttyACM0

Plik wynikowy: test_restartu_<port>_<data>.txt w biezacym katalogu.
Uwaga: log wezla zawiera numery i klucze publiczne wezlow z sieci - nie publikowac.
"""
import argparse
import os
import random
import struct
import sys
import time

try:
    import serial
except ImportError:
    print("Brak pyserial: py -m pip install pyserial")
    sys.exit(1)

START1, START2 = 0x94, 0xC3          # naglowek ramki API Meshtastic (StreamAPI)


# ---------------- protobuf (tylko to, co potrzebne) ----------------
def varint(v):
    out = bytearray()
    while True:
        b = v & 0x7F
        v >>= 7
        if v:
            out.append(b | 0x80)
        else:
            out.append(b)
            return bytes(out)


def pole_varint(nr, v):
    return varint(nr << 3) + varint(v)


def pole_bajty(nr, b):
    return varint((nr << 3) | 2) + varint(len(b)) + b


def pole_fixed32(nr, v):
    return varint((nr << 3) | 5) + struct.pack("<I", v)


def ramka(payload):
    return bytes([START1, START2, len(payload) >> 8, len(payload) & 0xFF]) + payload


def toradio_want_config(nonce):
    return ramka(pole_varint(3, nonce))                      # ToRadio.want_config_id = 3


def toradio_reboot(wezel, sekundy):
    admin = pole_varint(97, sekundy)                         # AdminMessage.reboot_seconds = 97
    data = pole_varint(1, 6) + pole_bajty(2, admin)          # Data.portnum = ADMIN_APP (6), Data.payload
    pkt = (pole_fixed32(2, wezel)                            # MeshPacket.to
           + pole_bajty(4, data)                             # MeshPacket.decoded
           + pole_fixed32(6, random.getrandbits(32) | 1))    # MeshPacket.id
    return ramka(pole_bajty(1, pkt))                         # ToRadio.packet = 1


def czytaj_varint(b, i):
    v = s = 0
    while i < len(b):
        c = b[i]
        i += 1
        v |= (c & 0x7F) << s
        if not c & 0x80:
            return v, i
        s += 7
    raise ValueError


def numer_z_myinfo(payload):
    """FromRadio.my_info (pole 3) -> MyNodeInfo.my_node_num (pole 1). None, gdy to nie my_info."""
    try:
        i = 0
        while i < len(payload):
            tag, i = czytaj_varint(payload, i)
            nr, typ = tag >> 3, tag & 7
            if typ == 0:
                _, i = czytaj_varint(payload, i)
            elif typ == 2:
                ln, i = czytaj_varint(payload, i)
                pole = payload[i:i + ln]
                i += ln
                if nr == 3:
                    j = 0
                    while j < len(pole):
                        t2, j = czytaj_varint(pole, j)
                        if t2 >> 3 == 1 and t2 & 7 == 0:
                            v, j = czytaj_varint(pole, j)
                            return v
                        if t2 & 7 == 0:
                            _, j = czytaj_varint(pole, j)
                        elif t2 & 7 == 2:
                            l2, j = czytaj_varint(pole, j)
                            j += l2
                        elif t2 & 7 == 5:
                            j += 4
                        elif t2 & 7 == 1:
                            j += 8
                        else:
                            return None
            elif typ == 5:
                i += 4
            elif typ == 1:
                i += 8
            else:
                return None
    except ValueError:
        return None
    return None


# ---------------- port ----------------
def otworz(port):
    s = serial.Serial()
    s.port = port
    s.baudrate = 115200
    s.timeout = 0.02
    s.dtr = False                     # bez zmian linii przy otwarciu - zeby otwarcie nie zresetowalo wezla
    s.rts = False
    s.open()
    return s


def pobierz_numer(s, log, limit=15.0):
    """want_config i odczyt numeru wezla z my_info."""
    s.reset_input_buffer()
    s.write(toradio_want_config(random.randint(1, 0x7FFFFFFF)))
    buf = bytearray()
    t0 = time.time()
    while time.time() - t0 < limit:
        buf += s.read(4096)
        while True:
            k = buf.find(bytes([START1, START2]))
            if k < 0 or len(buf) < k + 4:
                break
            ln = (buf[k + 2] << 8) | buf[k + 3]
            if ln > 512:
                del buf[:k + 1]
                continue
            if len(buf) < k + 4 + ln:
                break
            n = numer_z_myinfo(bytes(buf[k + 4:k + 4 + ln]))
            del buf[:k + 4 + ln]
            if n:
                return n
    log("BLAD: brak odpowiedzi API (my_info) - wezel nie odpowiada albo port zajety")
    return None


def tekst(b):
    return "".join(chr(c) if 32 <= c < 127 or c in (10, 13, 9) else "." for c in b)


def cykl(s, nr, tryb, wezel, czekaj, log):
    """Jeden restart i zapis. Zwraca slownik z wynikiem."""
    log(f"\n===== cykl {nr}: {'restart programowy (API, rst:0xc)' if tryb == 'api' else 'reset RTS (rst:0x15)'} =====")
    s.reset_input_buffer()
    if tryb == "api":
        s.write(toradio_reboot(wezel, 2))
        t_cmd = time.time()
        log("[TEST] wyslano polecenie restartu za 2 s")
    else:
        s.dtr = False
        s.rts = True
        time.sleep(0.1)
        s.rts = False
        t_cmd = time.time()
        log("[TEST] reset RTS")

    kawalki = []                       # (czas_s, bajty)
    linia = bytearray()
    t_entry = None
    t_pierwszy_po_entry = None
    rst_linia = ""
    zerwany = False
    while time.time() - t_cmd < czekaj:
        try:
            d = s.read(4096)
        except serial.SerialException:
            if not zerwany:
                log(f"[TEST] +{(time.time() - t_cmd) * 1000:7.0f} ms  port zniknal - ponowne otwieranie")
            zerwany = True
            try:
                s.close()
            except Exception:
                pass
            time.sleep(0.05)
            try:
                s = otworz(s.port)
                log(f"[TEST] +{(time.time() - t_cmd) * 1000:7.0f} ms  port otwarty ponownie")
            except Exception:
                pass
            continue
        if not d:
            continue
        t = time.time()
        kawalki.append((t, d))
        if t_entry is not None and t_pierwszy_po_entry is None and t - t_entry > 0.005:
            t_pierwszy_po_entry = t
        for c in d:
            if c == 10:
                txt = tekst(linia).rstrip("\r")
                log(f"+{(t - t_cmd) * 1000:7.0f} ms  {txt}")
                if txt.startswith("entry 0x"):
                    t_entry = t
                if txt.startswith("rst:0x"):
                    rst_linia = txt.split(",")[0]
                linia.clear()
            else:
                linia.append(c)

    # najwieksza przerwa w ciagu 10 s od entry
    przerwa = 0.0
    if t_entry is not None:
        poprz = t_entry
        for t, _ in kawalki:
            if t < t_entry:
                continue
            if t - t_entry > 10:
                break
            przerwa = max(przerwa, t - poprz)
            poprz = t
    wcz = any(b"psramAddToHeap" in d or b"Starting Bus" in d for _, d in kawalki)
    w = {
        "nr": nr,
        "rst": rst_linia or "(brak linii rst)",
        "entry": t_entry is not None,
        "do_pierwszego_ms": (t_pierwszy_po_entry - t_entry) * 1000 if (t_entry and t_pierwszy_po_entry) else None,
        "przerwa_ms": przerwa * 1000,
        "wczesne_linie": wcz,
        "port_zniknal": zerwany,
    }
    return s, w


def main():
    ap = argparse.ArgumentParser(description="Test ciszy USB po restarcie wezla Meshtastic (ESP32-S3)")
    ap.add_argument("port", help="np. COM20 albo /dev/ttyACM0")
    ap.add_argument("--tryb", choices=["api", "rts"], default="api", help="api = restart programowy (domyslnie), rts = reset RTS")
    ap.add_argument("--ile", type=int, default=5, help="liczba cykli (domyslnie 5)")
    ap.add_argument("--czekaj", type=float, default=30.0, help="sekundy zapisu po kazdym restarcie (domyslnie 30)")
    a = ap.parse_args()

    nazwa = f"test_restartu_{os.path.basename(a.port).replace(':', '')}_{time.strftime('%Y%m%d_%H%M%S')}.txt"
    plik = open(nazwa, "w", encoding="utf-8")

    def log(t):
        print(t)
        plik.write(t + "\n")
        plik.flush()

    log(f"test_restartu_usb.py  port {a.port}  tryb {a.tryb}  cykli {a.ile}  zapis {a.czekaj:.0f} s  {time.strftime('%Y-%m-%d %H:%M:%S')}")
    try:
        s = otworz(a.port)
    except Exception as e:
        log(f"BLAD: nie moge otworzyc {a.port}: {e}")
        return
    time.sleep(0.5)

    wezel = 0
    if a.tryb == "api":
        wezel = pobierz_numer(s, log)
        if not wezel:
            log("Sprobuj: --tryb rts, albo zamknij inne programy na tym porcie.")
            return
        log(f"[TEST] numer wezla: !{wezel:08x}")

    wyniki = []
    for nr in range(1, a.ile + 1):
        s, w = cykl(s, nr, a.tryb, wezel, a.czekaj, log)
        wyniki.append(w)
        if a.tryb == "api" and nr < a.ile:
            time.sleep(2)
            n = pobierz_numer(s, log)            # po restarcie wezel znow musi uslyszec klienta
            if n:
                wezel = n

    log("\n===== PODSUMOWANIE =====")
    log("cykl  rst                          entry  1. bajt po entry  najdl. przerwa (10 s)  wczesne linie  port zniknal")
    for w in wyniki:
        pp = f"{w['do_pierwszego_ms']:8.0f} ms" if w["do_pierwszego_ms"] is not None else "       brak"
        log(f"{w['nr']:4}  {w['rst']:28} {'tak' if w['entry'] else 'NIE':5}  {pp}       {w['przerwa_ms']:8.0f} ms          "
            f"{'tak' if w['wczesne_linie'] else 'NIE':12}   {'tak' if w['port_zniknal'] else 'nie'}")
    log("\nJak czytac: 'najdl. przerwa' > 1000 ms albo 'wczesne linie' = NIE -> PC tez zgubil poczatek startu.")
    log("Same male przerwy (kilkadziesiat-kilkaset ms) i wczesne linie = tak -> PC nie gubi, problem po stronie Pico.")
    log(f"Zapisano: {nazwa}")
    s.close()
    plik.close()


if __name__ == "__main__":
    main()
