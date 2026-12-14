# Łatki rdzenia arduino-pico 6.3.2

Projekt kompiluje się tylko na rdzeniu **arduino-pico (earlephilhower) 6.3.2** z poniższymi łatkami. Aktualizacja pakietu płytek nadpisuje te pliki – po niej trzeba je skopiować ponownie (tak samo `platform.local.txt`).

Folder rdzenia:
- Windows: `%LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\`
- Linux: `~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/`

Przed podmianą zrób kopie oryginałów.

## 1. TinyUSB (host USB) – `libraries/Adafruit_TinyUSB_Arduino/src/`

| Plik w rdzeniu | Co zrobić |
| --- | --- |
| `arduino/ports/rp2040/tusb_config_rp2040.h` | ręcznie: wyłącz ustawianie LINE_CONTROL i LINE_CODING przy podłączeniu urządzenia CDC (`CFG_TUH_CDC_LINE_CONTROL_ON_ENUM` i `CFG_TUH_CDC_LINE_CODING_ON_ENUM` – usuń albo zakomentuj), ustaw `CFG_TUH_CDC_RX_BUFSIZE 4096` i `CFG_TUH_CDC_TX_BUFSIZE 1024` |
| `portable/raspberrypi/rp2040/hcd_rp2040.c` | zastąp plikiem `tinyusb/hcd_rp2040.c` |
| `portable/raspberrypi/rp2040/rp2040_usb.c` | zastąp plikiem `tinyusb/rp2040_usb.c` |

Zmiany w `hcd_rp2040.c` i `rp2040_usb.c` w formie łatki (bez `tusb_config_rp2040.h`, który zmieniasz ręcznie): `tinyusb/tinyusb_rp2040_host_no_panic.patch` (w folderze `Adafruit_TinyUSB_Arduino`: `patch -p1 < tinyusb_rp2040_host_no_panic.patch`).

Co poprawiają: obsługa przerwania RESUME (bez niej przerwanie odpalało się w nieskończoność po resecie węzła), błąd sekwencji danych kończy transfer zamiast `panic()`, zatrzymanie transferu przy odłączeniu urządzenia.

## 2. lwIP Ethernet – `libraries/lwIP_Ethernet/src/LwipEthernet.cpp`

Zastąp plikiem `lwip_ethernet/LwipEthernet.cpp` albo w folderze `libraries/lwIP_Ethernet`: `patch -p1 < lwip_ethernet_irq_632.patch`.

Dwie poprawki przeniesione z rdzenia 6.5.0:
1. **#3685** – obsługa lwIP w tle ustawia `__inLWIP` na czas pracy; przerwanie od pakietu (pin INT modułu W5100S/W5500) odkłada się zamiast wejść drugi raz w `handlePackets()` / `sys_check_timeouts()`. Bez tego psuły się listy timerów lwIP (pętla w IRQ 21 i watchdog albo HardFault).
2. **#3616** – blokada lwIP na Pico W / Pico 2 W bierze kontekst wprost (`cyw43_arch_async_context()`), bez wskaźnika sterownika Wi-Fi, który wyłączenie Wi-Fi zeruje.

Plik ma licencję LGPL-2.1 (nagłówek zostaje bez zmian).

## 3. `platform.local.txt`

Plik z folderu szkicu skopiuj do folderu rdzenia (obok `platform.txt`). Linia `compiler.c.elf.extra_flags` z `--wrap=lfs_*` jest **wymagana** – bez niej kompilacja kończy się błędem `undefined reference to __real_lfs_...` (celowo: program bez blokady systemu plików dla dwóch rdzeni się nie zbuduje). Hooki z narzędziami są opcjonalne.
