# Poprawki rdzenia arduino-pico 6.3.2 (TinyUSB host + lwIP_Ethernet)

Folder bibliotek rdzenia (tu nakladamy poprawki):
- Windows: %LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\libraries\
- Linux:   ~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/libraries/

Aktualizacja pakietu plytek nadpisuje te pliki - po aktualizacji zrob zmiany ponownie.

## Zmieniane pliki (5)

Adafruit_TinyUSB_Arduino:
- src/portable/raspberrypi/rp2040/hcd_rp2040.c  - bez panic() hosta USB: STOP_TRANS przy odlaczeniu,
  kasowanie flagi RESUME (wieczne przerwanie), blad DATA_SEQ konczy transfer bledem,
  hcd_edpt_clear_stall zwraca false; (od 23.12) przerwanie EPX_STOPPED_ON_NAK (RP2350) zapisuje kontekst i wznawia
  transfer tylko dla AKTYWNEGO epx, a epx_save_context nie cofa wskaznika user_buf = 0 (wczesniej: zakonczony
  transfer oznaczany jako czekajacy z user_buf 0xFFFFFFF9 -> HardFault PRECISERR w hcd_rp2040_irq po restarcie hosta USB)
- src/portable/raspberrypi/rp2040/rp2040_usb.c  - bez panic("already available") (wyscig po odlaczeniu).
  Ten plik jest wspolny dla hosta i urzadzenia - dziala tez w szkicach-urzadzeniach (np. klawiatura HID)
- src/arduino/ports/rp2040/tusb_config_rp2040.h - tylko przy USE_TINYUSB_HOST: wylaczone klasy hosta
  MIDI/MSC/HID (ok. 3 KB flash); bufory CDC RX 4096 / TX 1024; wylaczone LINE_CONTROL i LINE_CODING
  przy podlaczeniu (DTR/RTS steruje program Pico - na ESP32-S3 to linie resetu i bootloadera).
  Szkice w trybie urzadzenia dostaja oryginalne wartosci
- src/arduino/cdc/Adafruit_USBH_CDC.cpp         - blad Adafruit: warunek kompilacji CFG_TUH_MSC zamiast
  CFG_TUH_CDC (bez MSC znikal host CDC -> undefined reference Adafruit_USBH_CDC)

lwIP_Ethernet (2 poprawki przeniesione z 6.5.0, tam juz sa w rdzeniu):
- src/LwipEthernet.cpp
  1. #3685 - obsluga lwIP w tle ustawia __inLWIP; przerwanie od pakietu (INT W5100S/W5500) odklada sie
     zamiast wejsc drugi raz w handlePackets()/sys_check_timeouts() (zapetlenie IRQ 21 / HardFault)
  2. #3616 - blokada lwIP na Pico W / Pico 2 W bierze kontekst wprost (cyw43_arch_async_context),
     bez wskaznika sterownika Wi-Fi zerowanego przy wylaczeniu Wi-Fi

Reszty 6.5.0 (TinyUSB 3.8.0, zakaz new) celowo nie przenosimy.
Zgloszenie TinyUSB: hathach/tinyusb #4546, poprawka w TinyUSB: PR #4458.

## Sposob A (najprostszy, tez Windows)
Zrob kopie oryginalow, potem skopiuj zawartosc folderu `files/` do folderu `libraries\`
(foldery Adafruit_TinyUSB_Arduino i lwIP_Ethernet nakladaja sie na istniejace, podmieniaja 5 plikow).

## Sposob B (patch), w folderze libraries
    patch -p1 --dry-run < core_fixes_632.patch     (sprawdzenie)
    patch -p1 < core_fixes_632.patch
Cofniecie:
    patch -p1 -R < core_fixes_632.patch
Na Windows `patch` jest w Git for Windows (Git Bash).
