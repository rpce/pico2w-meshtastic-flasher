import re, gzip, hashlib
src = open('wyslij_firmware.py', encoding='utf-8').read()
ver = re.search(r'^WERSJA = "([^"]+)"', src, re.M).group(1)
gz = gzip.compress(src.encode('utf-8'), 9, mtime=0)
assert gzip.decompress(gz).decode('utf-8') == src
# od 0.89: suma kontrolna skryptu (konce linii ujednolicone do LF - kopia na Windows z CRLF ma te sama sume)
sha = hashlib.sha256(src.encode('utf-8').replace(b'\r\n', b'\n')).hexdigest()
wiersze = ',\n'.join(', '.join('0x%02x' % b for b in gz[i:i + 24]) for i in range(0, len(gz), 24))
open('skrypt_py.h', 'w', encoding='utf-8', newline='\n').write(
'''// skrypt_py.h - wyslij_firmware.py wkompilowany w program Pico (do pobrania ze strony), skompresowany gzip.
// Wygenerowane automatycznie z wyslij_firmware.py (zrob_skrypt_h.py) - nie edytowac recznie.
// Plik musi lezec w folderze szkicu obok pico2w_flasher_meshtastic.ino.
#pragma once
#define SKRYPT_PY_WERSJA "%s"
#define SKRYPT_PY_ROZMIAR %d   // po rozpakowaniu
#define SKRYPT_PY_SHA256 "%s"
#define SKRYPT_PY_SHA16 "%s"   // poczatek SHA-256 - w /status, skrypt porownuje ze swoja suma
static const uint8_t SKRYPT_PY_GZ[] = {
%s
};
''' % (ver, len(src.encode('utf-8')), sha, sha[:16], wiersze))
print('skrypt_py.h', ver, len(src.encode('utf-8')), '->', len(gz), 'B, sha256', sha[:16])
