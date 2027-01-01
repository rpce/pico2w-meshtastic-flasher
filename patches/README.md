# Poprawki rdzenia arduino-pico 6.3.2 (TinyUSB host + lwIP_Ethernet)

Folder bibliotek rdzenia (tu nakladamy poprawki):
- Windows: %LOCALAPPDATA%\Arduino15\packages\rp2040\hardware\rp2040\6.3.2\libraries\
- Linux:   ~/.arduino15/packages/rp2040/hardware/rp2040/6.3.2/libraries/

Aktualizacja pakietu plytek nadpisuje te pliki - po aktualizacji zrob zmiany ponownie.

## Zmieniane pliki (8)

Adafruit_TinyUSB_Arduino:
- src/portable/raspberrypi/rp2040/hcd_rp2040.c  - bez panic() hosta USB: STOP_TRANS przy odlaczeniu,
  kasowanie flagi RESUME (wieczne przerwanie), blad DATA_SEQ konczy transfer bledem,
  hcd_edpt_clear_stall zwraca false; (od 23.12) przerwanie EPX_STOPPED_ON_NAK (RP2350) zapisuje kontekst i wznawia
  transfer tylko dla AKTYWNEGO epx, a epx_save_context nie cofa wskaznika user_buf = 0 (wczesniej: zakonczony
  transfer oznaczany jako czekajacy z user_buf 0xFFFFFFF9 -> HardFault PRECISERR w hcd_rp2040_irq po restarcie hosta USB)
  (od 28.12) co drugi kolejny blad sekwencji DATA0/DATA1 odwraca oczekiwany PID (ponowiony odbior trafia w zgodna parzystosc)
- src/class/cdc/cdc_host.c                      - (od 28.12.2026) po nieudanym transferze odbioru host zleca odbior od nowa
  (najwyzej 250 razy z rzedu, licznik zerowany po udanym odbiorze i przy podlaczeniu). Oryginal (TODO "retry failed transfer")
  przestawal wtedy odpytywac urzadzenie az do restartu hosta USB - przyczyna losowej ciszy po resecie ESP32-S3 na porcie
  sprzetowym USB-Serial/JTAG (test na PC 28.12: Windows ponawia odbior i nie gubi startu ani razu, Pico gubilo ~co drugi).
  Liczniki tuh_cdc_rx_ponow / tuh_cdc_rx_porzuc dla szkicu (flasher od 1.09.o pisze zdarzenie; bez latki nic nie loguje)
- src/portable/raspberrypi/rp2040/rp2040_usb.c  - bez panic("already available")
  (od 29.12.2026) przestarzaly sygnal "bufor gotowy" (pusty bufor odbioru) pomijany zamiast assert w bufctrl_sync16 -
  po wznawianiu odbioru z 28.12 trafial na nowy transfer i restartowal Pico (wyscig po odlaczeniu).
  Ten plik jest wspolny dla hosta i urzadzenia - dziala tez w szkicach-urzadzeniach (np. klawiatura HID)
- src/arduino/ports/rp2040/tusb_config_rp2040.h - tylko przy USE_TINYUSB_HOST: wylaczone klasy hosta
  MIDI/MSC; HID hosta wylaczony tylko przy podziale flasha flashera (FS_KONIEC 272490496), w innych szkicach-hostach
  (rejestrator FNAC-28) 2 interfejsy - wymaga flagi -DFS_KONIEC={build.fs_end} w platform.local.txt (od 24.12.2026); bufory CDC RX 4096 / TX 1024; wylaczone LINE_CONTROL i LINE_CODING
  przy podlaczeniu (DTR/RTS steruje program Pico - na ESP32-S3 to linie resetu i bootloadera).
  Szkice w trybie urzadzenia dostaja oryginalne wartosci
- src/arduino/cdc/Adafruit_USBH_CDC.cpp         - blad Adafruit: warunek kompilacji CFG_TUH_MSC zamiast
  CFG_TUH_CDC (bez MSC znikal host CDC -> undefined reference Adafruit_USBH_CDC)

WiFi (od 25.12.2026):
- src/WiFiServer.cpp - _accept(): przy pelnej puli TCP (5) lwIP wola accept z pcb NULL i ERR_MEM; oryginal robi wtedy
  ClientContext(NULL) i tcp_backlog_delayed(NULL) -> asercja lwIP -> panic w przerwaniu Ethernetu (zlapane debuggerem na xiao,
  1.08.t). Poprawka: przy NULL / bledzie zwraca ERR_MEM (polaczenie odrzucone, klient ponowi). Ten sam blad jest w 6.5.0.

lwIP_w5500 (od 25.12.2026, flasher 1.08.za):
- src/utility/w5500.cpp - Wiznet5500::end() czekal na zamkniecie gniazda bez limitu czasu; zawieszony uklad (SPI czyta 0xFF)
  wieszal rdzen az do watchdoga zamiast pozwolic szkicowi zresetowac modul. Teraz najwyzej 100 ms. Ten sam blad jest w 6.5.0.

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
(foldery Adafruit_TinyUSB_Arduino, lwIP_Ethernet, WiFi i lwIP_w5500 nakladaja sie na istniejace, podmieniaja 8 plikow).

## Sposob B (patch), w folderze libraries
    patch -p1 --dry-run < core_fixes_632.patch     (sprawdzenie)
    patch -p1 < core_fixes_632.patch
Cofniecie:
    patch -p1 -R < core_fixes_632.patch
Na Windows `patch` jest w Git for Windows (Git Bash).

## Historia
- 28.12.2026: + cdc_host.c (wznawianie odbioru), hcd_rp2040.c (PID po bledzie sekwencji); poprawiony plik .patch
  (sekcja w5500.cpp byla w nim dwa razy - `patch` zatrzymywal sie na drugiej).
- 29.12.2026: rp2040_usb.c - pomijanie przestarzalego sygnalu bufora (assert rp2040_usb.c:298 po wznowieniu odbioru,
  4 restarty Pico hfox w 2 h przy brownoutach wezla).
