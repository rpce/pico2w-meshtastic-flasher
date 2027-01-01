#!/usr/bin/env python3
# rozmiar_bin.py - kontrola rozmiaru programu (.bin) po kompilacji (rpc, Pico2W flasher, od 1.09.g)
# Wywolanie z platform.local.txt (hook postobjcopy):
#   python rozmiar_bin.py <katalog_kompilacji> <nazwa_projektu> <limit_B>
# limit_B = {upload.maximum_size} z wybranego podzialu flasha (flasher: 1 040 384 B).
# Liczba "Szkic uzywa" w Arduino IDE jest ok. 21 KB mniejsza niz rzeczywisty .bin, wiec IDE nie zauwazy,
# gdy .bin wejdzie na partycje ustawien za programem - ten skrypt sprawdza prawdziwy plik .bin.
# Przekroczenie = blad kompilacji (kod 1, kopia_build.py juz sie nie uruchomi). Zapas < 4 KB = ostrzezenie.
import os
import sys

PROG_OSTRZEZ = 4096


def main():
    if len(sys.argv) < 4:
        print("rozmiar_bin.py: uzycie: rozmiar_bin.py <katalog_kompilacji> <nazwa_projektu> <limit_B>")
        return 0                                    # bez argumentow nie blokujemy kompilacji
    katalog, nazwa = sys.argv[1], sys.argv[2]
    try:
        limit = int(sys.argv[3])
    except ValueError:
        print("rozmiar_bin.py: limit nie jest liczba (%s) - pomijam kontrole" % sys.argv[3])
        return 0
    plik = os.path.join(katalog, nazwa + ".bin")
    if not os.path.isfile(plik):
        print("rozmiar_bin.py: brak pliku %s - pomijam kontrole" % plik)
        return 0
    rozm = os.path.getsize(plik)
    wolne = limit - rozm
    print("Program .bin: %d B z %d B (%.1f%%), wolne %d B" % (rozm, limit, 100.0 * rozm / limit, wolne))
    if wolne < 0:
        sys.stderr.write("\nBLAD: program .bin (%d B) przekracza obszar programu (%d B) o %d B - nadpisalby partycje "
                         "ustawien. Wylacz cos przy kompilacji (FUNKCJA_POWMAN / FUNKCJA_MODBUS / FUNKCJA_TERMOSTAT).\n"
                         % (rozm, limit, -wolne))
        return 1
    if wolne < PROG_OSTRZEZ:
        print("UWAGA: zapas programu ponizej %d B" % PROG_OSTRZEZ)
    return 0


if __name__ == "__main__":
    sys.exit(main())
