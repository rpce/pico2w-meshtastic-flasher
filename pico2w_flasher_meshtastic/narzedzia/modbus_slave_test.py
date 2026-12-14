#!/usr/bin/env python3
"""Prosty symulator czujnika Modbus RTU (slave) do testu Pico2W flashera.
Tylko pyserial (jest w srodowisku .pico_meshtastic_env, bo wymaga go meshtastic).

Uzycie:  python modbus_slave_test.py COM22 [predkosc] [adres]
Domyslnie: 9600 bit/s 8N1, adres 1.

Rejestry (funkcja 3 i 4 zwracaja to samo):
  0     temperatura x10, s16      (np. 215 = 21.5 C, zmienia sie co odczyt)
  1     wilgotnosc x10, u16       (np. 553 = 55.3 %)
  2-3   cisnienie hPa, f32 (starsze slowo pierwsze)
"""
import struct, sys, time, random
import serial

port = sys.argv[1] if len(sys.argv) > 1 else "COM22"
baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600
adres = int(sys.argv[3]) if len(sys.argv) > 3 else 1


def crc16(b: bytes) -> int:
    c = 0xFFFF
    for x in b:
        c ^= x
        for _ in range(8):
            c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
    return c


def rejestry() -> list:
    t = int(215 + random.randint(-5, 5))          # 21.0 - 22.0 C
    h = int(553 + random.randint(-10, 10))
    p = struct.unpack(">HH", struct.pack(">f", 1013.25 + random.uniform(-1, 1)))
    return [t & 0xFFFF, h, p[0], p[1]]


s = serial.Serial(port, baud, bytesize=8, parity="N", stopbits=1, timeout=0.05)
print(f"Slave Modbus RTU na {port}, {baud} 8N1, adres {adres}. Ctrl+C konczy.")
buf = b""
while True:
    buf += s.read(64)
    while len(buf) >= 8:
        ramka = buf[:8]
        if crc16(ramka[:6]) != struct.unpack("<H", ramka[6:8])[0]:
            buf = buf[1:]                          # przesun o bajt i szukaj poczatku ramki
            continue
        buf = buf[8:]
        a, fn, reg, ile = struct.unpack(">BBHH", ramka[:6])
        czas = time.strftime("%H:%M:%S")
        if a != adres:
            print(f"{czas} zapytanie do adresu {a} - nie moj, milcze")
            continue
        if fn not in (3, 4):
            odp = bytes([a, fn | 0x80, 1])
            print(f"{czas} funkcja {fn} nieobslugiwana -> wyjatek 1")
        else:
            r = rejestry()
            if reg + ile > len(r) or ile < 1:
                odp = bytes([a, fn | 0x80, 2])
                print(f"{czas} rejestr {reg} x{ile} poza zakresem -> wyjatek 2")
            else:
                dane = b"".join(struct.pack(">H", v) for v in r[reg:reg + ile])
                odp = bytes([a, fn, len(dane)]) + dane
                print(f"{czas} fn {fn} rejestr {reg} x{ile} -> {[r[i] for i in range(reg, reg + ile)]}")
        odp += struct.pack("<H", crc16(odp))
        s.write(odp)
