// =========================================================================
// WERSJA PLIKU: 1.07.c  (rdzen arduino-pico 6.3.2 + platform.local.txt z blokada LittleFS)
// Pomyslodawca projektu: Rafal Cichosz (rpc)
// ---- PRZELACZNIKI KOMPILACJI (od 1.05.c): 1 = funkcja w programie, 0 = bez niej (mniej flasha; kod, komendy LoRa i sekcja strony znikaja)
#define FUNKCJA_POWMAN    1   // gleboki sen Pico (POWMAN) - ok. 5-7 KB
#define FUNKCJA_MODBUS    1   // Modbus RTU RS485 (GP0-GP2) - ok. 3-4 KB
#define FUNKCJA_TERMOSTAT 1   // termostat na GP15 - ok. 1,5-2 KB
// Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
// Pico 2 W jako host USB dla wezlow Meshtastic ESP32-S3 (np. Heltec V4, XIAO ESP32-S3)
//   - podgląd logów w przeglądarce (Wi-Fi AP)
//   - reset / bootloader przez DTR/RTS
//   - test bootloadera (SYNC, typ układu, MAC)
//   - FLASHOWANIE: pakiet (factory + ota + littlefs) wysłany skryptem
//     wyslij_firmware.py, zapis do LittleFS z CRC, pełne kasowanie,
//     zapis skompresowany (protokół esptool), weryfikacja MD5 w ESP32
//
// Arduino IDE (rdzeń Arduino-Pico / earlephilhower):
//   Rdzeń:      arduino-pico 6.3.2 + poprawki (paczka arduino-pico-6.3.2-core-fixes: TinyUSB host, lwIP_Ethernet)
//               + platform.local.txt (blokada LittleFS) + boards.local.txt (podzial flasha) - wszystko w folderze 6.3.2
//               (6.5.0 odrzucony: zawieszenia hosta USB; aktualizacja rdzenia w IDE kasuje te pliki)
//   Płytka:     Raspberry Pi Pico 2W
//   USB Stack:  Adafruit TinyUSB Host (native)
//   Flash Size: 4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB) - od 1.07.a, opcja z boards.local.txt
//               (po dodaniu pliku: Narzedzia -> Reload Board Data i ponowny wybor Flash Size)
//               Uklad: program 1016 KB | duzy LittleFS 2,75 MB (logi, starty, pakiet) | ustawienia 128 KB na stale | EEPROM 8 KB
//               Ze starym 1MB/3MB program dziala, ale ostrzega. Z 1.06.x i starszych najpierw 1.07.a (przenosi ustawienia).
//   Pozostale:  CPU 150 MHz, IP/Bluetooth Stack "IPv4 Only", Optimize "Small (-Os)", Debug Port/Level wylaczone
//
// Ustawienia domyslne: Wi-Fi AP "FlasherMeshtasticPico2W" (haslo 12345678) -> http://192.168.4.1/
//   (przy pierwszym uzyciu Pico wymusza zmiane hasla AP i hasla dostepu)
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Adafruit_TinyUSB.h>
#include <pico/mutex.h>
#include <hardware/watchdog.h>
#include <hardware/timer.h>
#include <hardware/irq.h>
#ifndef timer_hw
#define timer_hw timer0_hw                         // RP2350: domyslny timer (straznik rdzenia 0)
#endif
#include <hardware/structs/watchdog.h>
#include <hardware/structs/usb.h>
#include <hardware/resets.h>
#include <hardware/structs/powman.h>
#include <hardware/gpio.h>
#include <hardware/pio.h>
#include <hardware/clocks.h>
#include <pico/mutex.h>
#include <pico/unique_id.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <DNSServer.h>
#include <lwip/apps/mdns.h>                      // od 1.06: natywny mDNS z lwIP (zamiast LEAmDNS ok. 15 KB) - kazdy interfejs, tez Ethernet
#include <PicoOTA.h>
#include <HTTPClient.h>
// ---- Maly LittleFS (od 0.48): ostatnie 64 KB obszaru programu (1 MB), przed duzym LittleFS.
// Ustawienia, zdarzenia Pico i male pliki stanu - niezalezne od pakietu, logow wezla i formatowania duzego FS.
// Kopia ustawien zostaje tez w duzym FS (gdyby maly zostal skasowany). Program Pico musi byc mniejszy niz ok. 950 KB (Arduino: max 1040384 B - 64 KB = 974848 B).
// Od 1.07.a: podzial na 3 (boards.local.txt "4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)"): maly FS 128 KB NA STALE za duzym FS
// (przed EEPROM), poza obszarem programu - granice program/duzy FS mozna potem przesuwac bez przenoszenia ustawien.
// Stary podzial (1MB/3MB): maly FS jak dotad - 64 KB pod duzym FS; przy pierwszym starcie z nowym podzialem ustawienia sa przenoszone.
extern uint8_t _FS_start;
extern uint8_t _FS_end;
extern uint8_t __flash_binary_end __attribute__((weak));
#define MALY_FS_ROZM_STARY (64 * 1024)
#define UKLAD3 ((uintptr_t)&_FS_end == 0x103DE000u)      // koniec duzego FS = 4 MB - 8 KB EEPROM - 128 KB ustawien
// makra, nie funkcje: funkcja tutaj przesunelaby automatyczne prototypy Arduino przed definicje typow (bledy kompilacji)
#define MALY_START (UKLAD3 ? &_FS_end : &_FS_start - MALY_FS_ROZM_STARY)
#define MALY_ROZM  (UKLAD3 ? 128u * 1024u : (uint32_t)MALY_FS_ROZM_STARY)
FS MalyFS = FS(FSImplPtr(new littlefs_impl::LittleFSImpl(MALY_START, MALY_ROZM, 256, 4096, 4)));
static bool malyOk = false;
static const char* const MALY_PLIKI[] = { "/settings.txt", "/settings.tmp", "/zd_a.txt", "/zd_b.txt", "/plytka.txt", "/mail.txt", "/reset.why", "/node.info", "/upd.txt", "/sesje.tmp", "/por.bin", "/napr.bin", "/wzorzec.bin", "/frazy.bin", "/aw.bin" };
#include <WiFiClientSecure.h>                      // SMTP przez TLS (logi mailem)
#include <hardware/adc.h>
#include <pico/cyw43_arch.h>
#include <hardware/sync.h>
#include <hardware/spi.h>
#include <pico/async_context_threadsafe_background.h>   // od 0.97.n: diagnostyka - ktory rdzen trzyma blokade lwIP
extern "C" async_context_t* __getEthernetContext();
volatile async_context_threadsafe_background_t* lwipCtx = nullptr;
#include <W5500lwIP.h>                             // Ethernet W5500 (lwIP, wbudowane w arduino-pico)
#include <W5100lwIP.h>
#include <lwip/netif.h>                           // od 0.94: dzierzawa DHCP (czas waznosci adresu) przed mailem
#include <lwip/dhcp.h>
#include <lwip/etharp.h>                          // wezly w AP Pico: MAC -> IP z tablicy ARP                             // Ethernet W5100S (WIZnet Ethernet HAT)
#ifndef CYW43_WL_GPIO_VBUS_PIN
#define CYW43_WL_GPIO_VBUS_PIN 2                      // Pico W / Pico 2 W: wykrywanie VBUS na GPIO2 ukladu CYW43
#endif

// ---- Typy zdefiniowane na górze (wymóg Arduino IDE) ----
struct Step { uint8_t lines; uint16_t delayAfter; };   // lines: bit0 = DTR, bit1 = RTS

// Pakiet firmware (format tworzony przez wyslij_firmware.py)
struct __attribute__((packed)) PkgHdr {
  char     magic[4];     // "MTPK"
  uint8_t  version;      // 1
  uint8_t  count;        // liczba obrazów
  uint16_t reserved;
  uint32_t eraseEnd;     // koniec obszaru do skasowania (z tablicy partycji)
  uint32_t flashSize;    // rozmiar flasha dla SPI_SET_PARAMS
};
struct __attribute__((packed)) PkgEnt {
  uint32_t offset;       // adres w flashu ESP32
  uint32_t size;         // rozmiar po rozpakowaniu
  uint32_t csize;        // rozmiar skompresowany (zlib)
  uint32_t dataPos;      // położenie danych w pliku pakietu
  uint8_t  md5[16];      // MD5 danych nieskompresowanych
  char     name[32];
};

// ---- Konfiguracja ----
// Ustawienia domyslne (przywracane przytrzymaniem BOOTSEL przez 30 s)
const char*  DEF_AP_SSID  = "FlasherMeshtasticPico2W";
const char*  DEF_AP_PASS  = "12345678";
const char*  DEF_TOKEN    = "MojeBezpieczneHaslo123";
const char*  SETTINGS_PATH = "/settings.txt";
const char*  MDNS_NAME    = "pico-flasher";         // w trybie STA: http://pico-flasher.local
// ch: numer kanalu Meshtastic z komendami; senders: dozwoleni nadawcy (hex, po przecinku; puste = wszyscy)
// cmd[]: nazwy komend LoRa (zmieniane na stronie): wlacz, uspij, AP wlacz, AP wylacz, temperatura
static const char* const CMD_KEYS[5] = { "cmd_on", "cmd_sleep", "cmd_ap_on", "cmd_ap_off", "cmd_temp" };
static const char* const CMD_DEF[5]  = { "WLACZ_PICO", "USPIJ_PICO", "WLACZ_TRYB_AP", "WYLACZ_TRYB_AP", "TEMP_PICO" };
// od 0.73: komendy krytyczne z nazwa do zmiany (krt[i] puste = nazwa domyslna; zmieniona - domyslna przestaje dzialac, HELP pokazuje "?")
static const char* const KRT_DEF[8] = { "AKTUALIZUJ_INTERNET", "POBIERZ_INTERNET", "DOWNGRADE", "WGRAJ_PEWNY", "USUN_PAKIET", "INNA_PLYTKA", "PORT_WEZLA", "RESTART_PICO" };
static const char* const STALE_KOM[13] = { "HELP", "WERSJE", "USPIJ_POWMAN", "SOL", "STRONA", "ZASOBY", "WYSLIJ_LOGI", "TERMOSTAT", "MODBUS", "PAKIETY", "KASUJ_NVS", "PRZYWROC_KOPIE", "AWARIA" };
// brakOdp: minuty ciszy wezla do odzyskiwania (0 = wylaczone); rstPin: GPIO impulsu resetu wezla (-1 = brak), rstHigh: aktywny stan wysoki
struct Settings { String picoId, apSsid, apPass, tokSol, tokHash, staSsid, staPass, senders, url; bool tokSlabe; bool sta; int ch; bool logOn; String cmd[5]; String krt[8]; String loraAdr; bool adrWymag;
                  int brakOdp, rstPin, rstSek; bool rstHigh;
                  int ochr;   // od 1.02.d: poziom ochrony 0 min (tylko zapis), 1 sredni (USB/RTS/impuls, konfiguracja), 2 max (+ wgranie pakietu), 3 wylaczona (od 1.02.k)
                  int autoLim;   // od 1.02.k: limit wgran autonaprawy - 0 raz do potwierdzenia, 1 najwyzej raz na dobe
                  String pmTime; int pmCzuw;
                  float vKor, vProg;
                  String ipAllow; String netTest; String pkgKlucz; String syslog; bool slStart; uint8_t pryw;   // od 1.02.m: serwer syslog (adres[:port], puste = wylaczony), wysylanie pelnych startow wezla
                  uint32_t dgDo, mtCzas, mtCzasP;
                  String netMode; int ethMod, ethSpi; bool ethInt; int ethPred; int ethMacTryb; String ethMac; bool logApiAuto; bool strona; int hop; bool zasLora; bool logFlash; bool zewFlash; int xfSpi; String logFiltr; String mailSerwer, mailLogin, mailHaslo, mailDo; bool mailOn; bool plytka; int mailOkres; bool mailAlarm;
                  int termZr, termBrakMin; float termZal, termWyl, termPop; bool termBrakZal, termNisko;   // termostat GP15
                  bool mbOn; int mbBaud, mbOdpyt, mbWysyl, termMb; String mb[8];                          // Modbus RTU (RS485)                  // tryb sieci: "wifi" (domyslnie) albo "brak" (Wi-Fi wylaczone; awaryjnie LoRa)
                  String staIp, staMask, staGw, staDns;
                  String ethIp, ethMask, ethGw, ethDns;
                  String fwOst; String nazwa; bool mqttProxy; bool logBezMqtt; bool logBezNoCh; bool kopiaUst; bool mqttDown; bool wezelOk; bool apMqtt, apTls, apNtp, apMcast; String apBroker, apWez; bool strazWer; bool ruchMq; String ruchBroker, ruchFiltr, ruchUser, ruchHaslo, ruchKorzen; } cfg;                 // fwOst: ostatnia znana wersja firmware wezla (anti-rollback, gdy API nie odpowiada)   // staly adres w trybie STA (staIp puste = DHCP)     // dgDo: downgrade dozwolony do (unix); mtCzas: czas ostatniego przyjetego mtnod.txt              // ipAllow: dozwolone adresy klientow w trybie STA (puste = wszystkie)          // VSYS: korekta pomiaru (V) i prog ostrzezenia (V, 0 = wylaczony)   // POWMAN: "0" / "12" (co 12 h) / "6,18" (o godzinach) / "5m" (test); czuwanie min
struct Sesja { String id, ip, kto, k; uint32_t last; uint64_t lic, okno; };   // k: klucz sesji (hex); lic/okno: liczniki podpisanych zadan          // sesja logowania przegladarki (od 0.29)
struct Proba { String ip; uint8_t n, nr; uint32_t blokDo; };   // bledne hasla z danego IP
// struktury posrednika MQTT i wezlow w AP (tutaj - przed prototypami funkcji tworzonymi przez Arduino)
struct MqUst { bool en, proxy, tls, json; char adres[64], user[48], haslo[64], root[48]; };
struct MqMsg { char topic[112]; uint16_t len; bool ret; uint8_t d[384]; };
struct ApWez { uint8_t mac[6]; IPAddress ip; int8_t wezel; uint32_t widz, pierw; uint8_t arp; };   // wezel: -1 nie sprawdzony, 0 nie, 1 tak; pierw: kiedy sie pojawil
struct ApFwd { uint16_t port; uint8_t mac[6]; uint32_t doMs; WiFiServer* srv; WiFiClient a, b; bool akt; uint32_t odMs; };   // a: z sieci, b: do wezla
struct ApMq { WiFiClient a; WiFiClient bp; WiFiClientSecure bt; Client* b; bool akt; String kto; };
const char* PICO_BIN = "pico.bin";                 // aktualizacja programu Pico (przed restartem)
static const char* upPath = "/fw.pkg";             // dokad trafia odbierany plik (pakiet albo aktualizacja Pico)
// Stan Wi-Fi: 0 = wlaczone wg ustawien, 1 = uspione (Wi-Fi wylaczone), 2 = staly AP dla wezlow (UDP)
static volatile int  wifiState = 0;
static volatile int  wifiReq = -1;                 // zadanie zmiany stanu Wi-Fi (z komendy LoRa), wykonuje rdzen 0
static uint32_t lastStaTry = 0;
static uint8_t  staFails = 0;                      // nieudane proby STA od startu (szybkie ponowienia na poczatku)
static const uint32_t STA_RETRY_MS = 4UL * 3600UL * 1000UL;
// Komenda tekstowa z LoRa (kanal prywatny): wykrywana w logu, odpowiedz wysyla rdzen 1
static volatile uint32_t txtId = 0, txtFrom = 0; static volatile int txtCh = -1;
// Kolejka wiadomosci LoRa (odpowiedzi, raporty): wysyla rdzen 1, najwczesniejsza pierwsza, min. 5 s odstepu
struct LoraMsg { char txt[201]; uint32_t at, born; bool needName; };
struct Sha256 { uint32_t h[8]; uint8_t buf[64]; uint64_t len; size_t n; };   // podpis mtnod.txt (u gory - prototypy Arduino)
// Kompresja logow (od 0.44) - typy u gory (prototypy Arduino)
#define LZ_MAX 32768
#define LZ_HASH_BITS 13
struct LzOut { uint8_t buf[512]; int n; uint32_t bits; int nb; void (*flush)(const uint8_t*, int, void*); void* ctx; uint32_t total; };
struct LzIn { int (*rd)(void*); void* ctx; uint32_t bits; int nb; bool eof; };
struct MbDef { char nazwa[16]; uint8_t adr, fn, typ, pole, kan; uint16_t reg; float mn, off; bool ok, lora; };   // Modbus (u gory - prototypy Arduino)
struct MbPole { const char* n; uint8_t nr; const char* jedn; bool uint; };
struct MbTx { volatile bool czeka; uint8_t ch; uint8_t len; uint8_t buf[150]; };
struct B64 { Client* c; uint8_t in[3]; int n; char out[1024]; int o; int kol; uint32_t razem; bool surowe; };   // surowe: bez base64, do strony (sendContent)   // base64 do maila (u gory - prototypy Arduino)
// wpis powtarzalny (np. ponowne proby polaczenia): najwyzej raz na 10 min z danego miejsca w kodzie - mniej zapisow do flasha
#define LOG_RZADKO(...) do { static uint32_t _o = 0; static uint16_t _p = 0; \
  if (!_o || millis() - _o > 600000UL) { if (_p > 1) logf("[PICO] (pominieto %u podobnych wpisow)\n", (unsigned)_p); logf(__VA_ARGS__); _o = millis() | 1; _p = 0; } else _p++; } while (0)
// jawne deklaracje (Arduino nie zawsze sam je dopisze przy dlugich tekstach strony)
void loadPkgMode(); String termTxt(); String mbTxt(); bool mailWl(); String mbUstTxt(); bool mbSprawdz(const Settings& n, String& err);
static void b64Koniec(B64& b); String naprOdliczTxt(bool krotko); String zasobyTxt(); uint32_t stos0Wolne(); bool pmFwOp(); static void petlaTik(int c, bool obieg = true);
// POWMAN_TIME: "0" = bez timera (tylko pin), "12" = co 12 h (1-168), "6,18" = o tych godzinach (0-23, max 6;
// jedna godzina z przecinkiem, np. "6,"), "5m" = co 5 minut (1-1440, do testow)
struct KopiaHdr { char mag[4]; uint8_t wer, ile[4], region, r[2]; uint32_t nonce, len, czas; uint8_t sha[32]; char fw[24]; uint8_t klucz[8]; };   // klucz: poczatek SHA-256 klucza prywatnego (wykrycie ustawien fabrycznych)   // od 1.03.a: naglowek /kopia.bin (przed pierwsza funkcja)
struct PkgMoz { bool jest, fw, pelny, konf, podzial; };   // od 1.02.k: co pakiet pozwala zrobic (przed pierwsza funkcja - IDE wstawia tam prototypy)
static bool pmTimeOk(const String& t) {
  if (t == "0") return true;
  if (!t.length() || t.length() > 20) return false;
  if (t.endsWith("m")) { String n = t.substring(0, t.length() - 1); for (char c : n) if (!isdigit(c)) return false;
                         return n.length() && n.toInt() >= 5 && n.toInt() <= 1440; }   // min. 5 min
  if (t.indexOf(',') < 0) { for (char c : t) if (!isdigit(c)) return false; return t.toInt() >= 1 && t.toInt() <= 168; }
  int cnt = 0, i = 0;
  while (i < (int)t.length()) {
    int j = t.indexOf(',', i); if (j < 0) j = t.length();
    String h = t.substring(i, j);
    if (h.length()) { for (char c : h) if (!isdigit(c)) return false; if (h.toInt() > 23) return false; cnt++; }
    i = j + 1;
  }
  return cnt >= 1 && cnt <= 6;
}
static bool gpioOk(int p) { return p == -1 || (p >= 0 && p <= 22) || (p >= 26 && p <= 28); }   // GP23-25, 29: modul Wi-Fi
// Modul Ethernet (od 0.40 do wyboru w ustawieniach):
//  0 = W5500-mini na SPI1:              SCK GP10, MOSI GP11, MISO GP12, CS GP13, RST GP9,  INT GP8
//  1 = WIZnet Ethernet HAT (W5100S) SPI0: SCK GP18, MOSI GP19, MISO GP16, CS GP17, RST GP20, INT GP21
struct EthPiny { const char* nazwa; int sck, mosi, miso, cs, rst, irq, od, doo; };
static const EthPiny ETH_MOD[2] = { { "W5500-mini (SPI1: GP8-13)", 10, 11, 12, 13, 9, 8, 8, 13 },
                                    { "WIZnet Ethernet HAT W5100S (SPI0: GP16-21)", 18, 19, 16, 17, 20, 21, 16, 21 } };
static bool ethPinZajety(int p, int mod) { return p >= ETH_MOD[mod].od && p <= ETH_MOD[mod].doo; }
static Wiznet5500lwIP* e55 = nullptr;
static Wiznet5100lwIP* e51 = nullptr;
// Od 1.00.h: MAC Ethernetu nadaje Pico (uklady W5500/W5100S nie maja fabrycznego). Bez tego biblioteka rdzenia wyliczala go
// sama i przy ponownym uruchomieniu modulu z wlaczonym Wi-Fi wychodzil inny (test 16.12: 96:70:A8:92:.. i 96:70:A8:99:..)
// -> router dawal nowy adres. Tryb 0 = staly z identyfikatora Pico (domyslnie), 1 = losowy przy kazdym starcie Pico,
// 2 = wlasny z ustawien. Zawsze unicast i administrowany lokalnie (pierwszy bajt x2/x6/xA/xE) - nie koliduje z fabrycznymi.
static uint8_t ethMacB[6]; static bool ethMacOk = false;
static bool macZTekstu(const String& t, uint8_t* m) {   // "AA:BB:CC:DD:EE:FF", "AA-BB-..", "AABBCCDDEEFF"
  int n = 0; uint8_t b = 0; int pol = 0;
  for (size_t i = 0; i < t.length(); i++) {
    char c = t[i]; int v;
    if (c >= '0' && c <= '9') v = c - '0'; else if (c >= 'a' && c <= 'f') v = c - 'a' + 10; else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
    else if (c == ':' || c == '-' || c == ' ') continue; else return false;
    b = (b << 4) | v;
    if (++pol == 2) { if (n >= 6) return false; m[n++] = b; b = 0; pol = 0; }
  }
  if (n != 6 || pol) return false;
  if (m[0] & 0x01) return false;                       // multicast - nie
  bool zera = true; for (int i = 0; i < 6; i++) if (m[i]) zera = false;
  return !zera;
}
static String macEthText(const uint8_t* m) { char b[20]; snprintf(b, sizeof(b), "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]); return b; }
static void ethMacUstaw() {
  if (cfg.ethMacTryb == 2 && macZTekstu(cfg.ethMac, ethMacB)) { ethMacOk = true; return; }
  if (cfg.ethMacTryb == 1) {                           // losowy: raz na start Pico (ponowne uruchomienia modulu - ten sam)
    for (int i = 0; i < 6; i += 2) { uint32_t x = rp2040.hwrand32(); ethMacB[i] = x; ethMacB[i + 1] = x >> 8; }
  } else {                                             // staly: FNV-1a 64 z identyfikatora sprzetowego Pico (+ "ETH")
    pico_unique_board_id_t u; pico_get_unique_board_id(&u);
    uint64_t h = 1469598103934665603ULL;
    const char* sol = "ETH-MAC";
    for (const char* c = sol; *c; c++) { h ^= (uint8_t)*c; h *= 1099511628211ULL; }
    for (size_t i = 0; i < sizeof(u.id); i++) { h ^= u.id[i]; h *= 1099511628211ULL; }
    for (int i = 0; i < 6; i++) ethMacB[i] = h >> (8 * i);
  }
  ethMacB[0] = (ethMacB[0] & 0xFC) | 0x02;             // unicast + administrowany lokalnie
  ethMacOk = true;
}
struct EthSel {                                       // jeden interfejs dla obu ukladow
  bool begin() { const uint8_t* m = ethMacOk ? ethMacB : nullptr; return e55 ? e55->begin(m) : e51 ? e51->begin(m) : false; }
  void config(IPAddress a, IPAddress b, IPAddress c, IPAddress d) { if (e55) e55->config(a, b, c, d); else if (e51) e51->config(a, b, c, d); }
  bool connected() { return e55 ? e55->connected() : e51 ? e51->connected() : false; }
  IPAddress localIP() { return e55 ? e55->localIP() : e51 ? e51->localIP() : IPAddress(); }
  int link() { EthernetLinkStatus l = e55 ? e55->linkStatus() : e51 ? e51->linkStatus() : Unknown; return l == LinkON ? 1 : l == LinkOFF ? 0 : -1; }
  void end() { if (e55) e55->end(); else if (e51) e51->end(); }
  void spi(int hz) { if (e55) e55->setSPISpeed(hz); else if (e51) e51->setSPISpeed(hz); }
  IPAddress gatewayIP() { return e55 ? e55->gatewayIP() : e51 ? e51->gatewayIP() : IPAddress(); }   // od 0.97.s
  netif* nf() { return e55 ? e55->getNetIf() : e51 ? e51->getNetIf() : nullptr; }
  void setDefault() { LWIPMutex m; if (e55) e55->setDefault(true); else if (e51) e51->setDefault(true); }   // od 1.00.i
};
static EthSel eth;
#define ethP (e55 || e51)
static bool ethInit = false;                        // modul Ethernet wykryty i uruchomiony
static bool ethWyl = false;                         // interfejs wylaczony po utracie lacza (nadzor Ethernetu)
static bool wifiZapas = false;                      // tryb eth: Wi-Fi wlaczone zastepczo, bo Ethernet nie dziala
static bool ethAwaria = false;                      // od 0.97.s: straznik Ethernetu - adres jest, ale brama nie odpowiada mimo resetu modulu
// Port wezla TCP 4403: przezroczyste API Meshtastic (aplikacja / CLI --host / VCOM) przez USB wezla.
// Bufory miedzy rdzeniami: rdzen 0 (siec) <-> rdzen 1 (USB). Jeden producent i jeden odbiorca na bufor.
static const uint32_t RING_MASK = 16383;
struct Ring {                                       // metody zamiast funkcji - bez auto-prototypow Arduino
  uint8_t* b = nullptr; volatile uint32_t h = 0, t = 0;   // od 1.03.a: polowy wspolnego bufora chunkBuf (tylko w czasie sesji)
  uint32_t wolne() { return RING_MASK - ((h - t) & RING_MASK); }
  uint32_t put(const uint8_t* d, uint32_t n) {
    uint32_t hh = h, f = wolne(); if (n > f) n = f;
    for (uint32_t i = 0; i < n; i++) b[(hh + i) & RING_MASK] = d[i];
    __dmb(); h = (hh + n) & RING_MASK; return n;
  }
  uint32_t get(uint8_t* d, uint32_t mx) {
    uint32_t hh = h; __dmb(); uint32_t tt = t, n = (hh - tt) & RING_MASK; if (n > mx) n = mx;
    for (uint32_t i = 0; i < n; i++) d[i] = b[(tt + i) & RING_MASK];
    __dmb(); t = (tt + n) & RING_MASK; return n;
  }
};
static Ring brUp, brDown;                           // brUp: klient -> wezel, brDown: wezel -> klient
// Od 1.03.a: WSPOLNY BUFOR 64 KB (chunkBuf): odbior pakietu, sesja 4403 (2 x 16 KB), kompresja/rozpakowanie logu, kopia ustawien.
// Jeden wlasciciel naraz (mutex miedzy rdzeniami); kto nie dostanie - odmowa albo zapas (malloc). Oddanie po sesji 4403 dopiero,
// gdy rdzen 1 obrocil petle 2 razy po zgaszeniu brActive (nie pisze juz do pierscieni).
enum { WSP_WOLNY = 0, WSP_UPLOAD = 1, WSP_4403 = 2, WSP_LOG = 3, WSP_KOPIA = 4 };
auto_init_mutex(wspMtx);
static volatile uint8_t wspKto = 0; static volatile uint32_t c1Obr = 0;
static bool wspWez(uint8_t kto) {
  if (!mutex_try_enter(&wspMtx, nullptr)) return false;
  bool ok = wspKto == WSP_WOLNY || wspKto == kto; if (ok) wspKto = kto;
  mutex_exit(&wspMtx); return ok;
}
static void wspOddaj(uint8_t kto) { mutex_enter_blocking(&wspMtx); if (wspKto == kto) wspKto = WSP_WOLNY; mutex_exit(&wspMtx); }
static const size_t CHUNK_MAX = 65536;
alignas(4) static uint8_t chunkBuf[CHUNK_MAX];        // wspolny (WSP_*): odbior pakietu, 4403, log, kopia ustawien
void lfsFormatZKopia();                              // od 1.03.a: awaryjny format duzego LittleFS z zachowaniem kopii ustawien wezla
static volatile bool brActive = false;
static uint32_t brKoniecMs = 0;                      // od 1.02.q: koniec ostatniej sesji 4403 (zmiany zaraz po niej = przez Pico)              // klient polaczony (rdzen 1 przekazuje dane)
static volatile bool brKoniecApi = false;           // po sesji 4403: wyslac wezlowi "disconnect" (rdzen 1)
static uint64_t brUntil = 0;                        // port wlaczony do (sekundy od startu Pico), 0 = wylaczony
static volatile uint32_t brLost = 0;
bool usbWriteAll(const uint8_t* d, size_t len);
static uint8_t brSt = 0, brHdr[4]; static uint16_t brRest = 0; static bool brDrop = false;
static volatile uint32_t brMqPom = 0, brRamekUp = 0, brKbDown = 0, brPelny = 0;   // statystyka sesji 4403
static volatile bool brWezRst = false;
static volatile uint32_t brRebootMs = 0;            // rdzen 1: wezel zapowiedzial restart ("Reboot in" / "Rebooting")               // rdzen 1: wezel zrestartowal sie w trakcie sesji 4403
// Start wezla: od ESP-ROM do gotowosci mija ok. 15-20 s. Klient 4403 i uslugi Pico, ktore pytaja wezel (wlasna sesja API,
// raporty i komendy LoRa, Modbus, MQTT do wezla, straznik), czekaja: 15 s po "PowerFSM init" (po niej wezel jeszcze
// uruchamia Bluetooth, czujniki, telemetrie), a gdy tej linii nie ma (inna wersja firmware) - 30 s od ESP-ROM; najwyzej 45 s.
static volatile uint32_t wezStartMs = 0, wezSetupMs = 0;
static bool wezelStartuje() {
  uint32_t a = wezStartMs, b = wezSetupMs, t = millis();
  if (!a || t - a > 45000) return false;
  return b ? t - b < 15000 : t - a < 30000;
}               // ToRadio.mqttClientProxyMessage od klienta - pominiete
// Aplikacja (telefon/Desktop) widzi w wezle wlaczony proxy_to_client i sama laczy sie z brokerem,
// a potem wpycha do wezla caly ruch z msh/... - wezel w trakcie konfiguracji to odrzuca, laczem USB
// idzie zalew i odpowiedzi na zapis ustawien nie zdazaja (Limit czasu). Ramki z polem 6 nie przepuszczamy.
static void brDoWezla(const uint8_t* b, uint32_t n) {   // rdzen 1: klient -> wezel z filtrem
  uint8_t o[320]; uint32_t k = 0;
  for (uint32_t i = 0; i < n; i++) {
    uint8_t c = b[i];
    switch (brSt) {
      case 0: if (c == 0x94) { brHdr[0] = c; brSt = 1; } else o[k++] = c; break;
      case 1: if (c == 0xC3) { brHdr[1] = c; brSt = 2; } else { o[k++] = 0x94; if (c != 0x94) { o[k++] = c; brSt = 0; } } break;
      case 2: brHdr[2] = c; brSt = 3; break;
      case 3: brHdr[3] = c; brRest = ((uint16_t)brHdr[2] << 8) | c;
              if (!brRest || brRest > 512) { memcpy(o + k, brHdr, 4); k += 4; brSt = 0; } else brSt = 4; break;
      case 4: brDrop = (c == 0x32);
              if (brDrop) brMqPom++; else { memcpy(o + k, brHdr, 4); k += 4; o[k++] = c; brRamekUp++; }
              brSt = --brRest ? 5 : 0; break;
      default: if (!brDrop) o[k++] = c; if (--brRest == 0) brSt = 0; break;
    }
    if (k >= 300) { usbWriteAll(o, k); k = 0; }
  }
  if (k) usbWriteAll(o, k);
}                // bajty utracone (klient nie nadazal)
WiFiServer brSrv(4403);
static LoraMsg loraQ[8]; static volatile uint8_t loraQn = 0;
static bool loraQPrzedFlash = false;                  // od 0.97.g: wolno wyslac odpowiedz LoRa, choc fwState=1 (flashowanie zlecone, jeszcze nie ruszylo)
auto_init_mutex(loraQMtx);
// Komenda odebrana na rdzeniu 1 (tekst calej wiadomosci), wykonywana na rdzeniu 0 (ustawienia, Wi-Fi)
static char cmdBuf[201]; static volatile uint32_t cmdFrom = 0; static volatile bool cmdPending = false;
static char nodeLong[41] = "", nodeShort[16] = "", nodeFw[40] = "";   // nazwa i wersja firmware wezla (API)  // nazwa wlasnego wezla z node_info (API)
static const uint32_t BOOT_REPORT_MS = 120000;     // raport o wlaczeniu zasilania: 2 min po polaczeniu z wezlem
static volatile bool bootReportWanted = false;     // start Pico z wlaczenia zasilania
static volatile bool wezStartWidziany = false;     // od 1.00.j: Pico widzialo start wezla (tez urwany) od wlasnego startu
static volatile bool resetNodeAfterUpdate = false; // po aktualizacji programu Pico: jednorazowy reset wezla (RTS)
static String dlPiasek;                            // piasek z komendy POBIERZ_INTERNET (czesc klucza podpisu mtnod.txt)
static int  dlReq = -1;                             // pobieranie z internetu: 0 pelna, 1 aktualizacja, 2 pico (rdzen 0)
static bool updReq = false; static String pewnyCo;  // od 0.71: WGRAJ_PEWNY:FULL|UPDATE|KONFIG|OTA                         // AKTUALIZUJ_INTERNET (rdzen 0)
static uint32_t pendingFlashAt = 0;                 // start wgrywania po wyslaniu odpowiedzi LoRa
bool urlOk(const String& u);
void netService();
static uint32_t crc32Calc(uint32_t crc, const uint8_t* d, size_t n);
static const uint32_t LORA_REPORT_UPD_MS = 30000;  // raport po samej aktualizacji: wezel dopiero wystartowal
static const uint32_t LORA_REPORT_CFG_MS = 15000;  // raport po konfiguracji: wezel juz po restarcie i czekaniu
static bool staActive = false;                     // polaczony jako klient z siecia (STA)
String myIp();
bool ethUp();
void pbkdf2(const char* pw, size_t pl, const uint8_t* salt, size_t sl, uint8_t out[32]);
static void hmacSha256(const char* key, size_t kl, const char* msg, size_t ml, uint8_t out[32]);
// Jawne deklaracje (nie polegamy na automatycznych prototypach Arduino)
bool saveSettings();
void cfgZRdzenia1(const char* fw, bool wezelOk);
bool apiProbe();
static void shaInit(Sha256& s);
static void shaUpd(Sha256& s, const uint8_t* d, size_t n);
static void shaFin(Sha256& s, uint8_t out[32]);
bool pmActive();
void rstPinIdle();
bool pmBootselOff();
void plannedReboot();
void pmEarlyBoot();
void pmLoadState();
static void pmSetFlag(bool on);
void pmExtend();
bool pmBusy();
void loraCmdService();
String nodeRecover(uint32_t cisza, const char* pref);
String hexStr(const uint8_t* b, size_t n);
bool hexBytes(const String& h, uint8_t* out, size_t n);
static bool ctEq(const String& a, const String& b);
static bool cfgxOdszyfruj(File& f, uint32_t pos, uint32_t len, String& err);
bool sendConfigAny(File& f, const PkgEnt& en, bool afterFlash);
void tokUstaw(const String& haslo);
void picoIdNowy();
static String obciazenieTxt();
String stanTxt(bool pkg, bool pkgOk, uint32_t fsWolne, uint32_t fsCaly);
bool saveSettings();
String ethTxt();
bool ethStart(); void ethPinyWczesnie();
bool netEth();
void ethPowerDown(bool bezSter = false);                // od 0.97: uspienie modulu Ethernet (POWMAN, tryb sieci "brak")
bool netWifi();
void bridgeService();
String brTxt();
bool brCzas(String v, uint32_t& sek);
void brWlacz(uint32_t sek, const String& kto);
String vsysTxt();
bool domyslneHasla();
bool staIpOk(const String& ip, const String& mk, const String& gw, const String& dn);
bool ipLoraParse(String v, String& ip, String& mk, String& gw, String& dn);
String ipTxt(const String& ip, const String& mk, const String& gw, const String& dn);
void sesjeKasuj();
void vsysService(bool start = false);
bool apiConnect();
void parseCmdLine(const char* l);
void heltecText(const uint8_t* in, int n);
void loraCmd(const char* msg, uint32_t from, uint32_t id);
void queueLora(const String& txt, uint32_t delayMs, bool needName = false);
static volatile int lcIdx = -1;                      // od 0.74: komenda krytyczna wywolana zmieniona nazwa (odpowiedz podaje te nazwe)
bool nazwaOk(const String& v); String krtTxt(); String loraAdres();
void apWezService();
void wezelOkService();
void usbPowrotService();
void sesjePrzywroc(bool wolno);
String apTxt();
void handleApWez();
String brTxtCzas(uint32_t sek);
void mqttService();
String mqttTxt(); String ruchTxt(); void ruchService(); void mdnsService();
void mqDolService();
void xfWykryj();
String xfTxt();
String netTxt();
void xfUstaw(const char* skad);
void xfZegar();
String xfTestReczny();
bool senderAllowed(uint32_t from);
const char*  PKG_PATH     = "/fw.pkg";
const char*  PKG_OK_PATH  = "/fw.ok";     // znacznik: pakiet kompletny i zweryfikowany
const char*  PKG_TMP      = "/fw.new";    // odbior na zewnetrzny flash: nowy pakiet, poki stary jeszcze jest (od 0.61)
const char*  DL_INFO_PATH = "/dl.info";   // co pobrano z internetu: typ|wersja|rozmiar|crc
const char*  PICO_DL_PATH = "/pico_dl.bin";  // program Pico pobrany z internetu (czeka na AKTUALIZUJ_INTERNET)
const char*  PICO_LORA_FLAG = "/pico_lora.txt";
const char*  UPD_OCZEK = "/upd.txt";             // maly FS: znacznik kompilacji wgrywanego programu (sprawdzany po starcie)  // aktualizacja Pico z LoRa: po restarcie potwierdz przez LoRa

// ---- Komunikacja między rdzeniami ----
// reqCmd: 1 reset RTS, 2 bootloader, 4 restart hosta, 5 test bootloadera, 6 flashowanie, 7 konfiguracja, 8 test pinu resetu, 9 PIN BT, 10 sonda ciszy (od 1.03.d), 11 kasowanie NVS wezla (od 1.03.e)
static volatile uint8_t  reqCmd = 0;
static volatile bool flTylkoOta = false;            // od 0.65: z pelnego pakietu tylko obraz OTA (bez kasowania)
static volatile bool flTylkoApp = false;            // od 0.66: z pelnego (podzielonego) pakietu sam program - aktualizacja bez kasowania
static volatile bool flBezCfg = false;              // od 0.87: pakiet aktualizacji bez konfiguracji z pakietu (przycisk "Aktualizuj program")
static volatile bool pkgWgranyFlag = false;         // rdzen 1 -> 0: pakiet wgrany w calosci (zapis w opisie slotu)
static volatile uint32_t core1Beat = 0;
// Rdzen 1 (USB) bez obiegu > 1 s. Zapis na flash i odczyt BOOTSEL z rdzenia 0 czekaja, az rdzen 1 sie zatrzyma
// (idleOtherCore) - gdy rdzen 1 utknal w przerwaniu USB, rdzen 0 stanalby razem z nim. Wtedy zapisy czekaja.
static volatile bool usbRatunek = false, c1Restart = false;   // ratunek rdzenia 1 (core1Check): odbudowa hosta USB / twardy restart rdzenia
static volatile uint32_t c1StartMs = 0;              // kiedy rdzen 1 zostal uruchomiony od nowa (ratunek) - przez 20 s bez restartow hosta USB
static bool c1Cichy() { uint32_t b = core1Beat; return get_core_num() == 0 && (int32_t)(millis() - b) > 1000; }

// Stan flashowania (zapisywany przez rdzeń 1, czytany przez stronę)
// fwState: 0 brak, 1 trwa, 2 OK, 3 błąd
static volatile uint8_t fwState = 0;
static volatile int     fwPct = 0;
static char             fwMsg[200] = "brak";
static String           upIp;                // adres, ktory rozpoczal odbior (/fw_begin)
static String           upTresc;                  // od 0.66: CRC zawartosci pakietu ze skryptu (do pomijania identycznych)
static volatile bool    upActive = false;   // trwa przyjmowanie pakietu firmware (od 0.97.t volatile - czytany tez przez rdzen 1)
static uint32_t         upLastMs = 0;       // ostatni fragment (przerwany odbior wygasa po 60 s)
static uint32_t upTotal = 0, upTotalCrc = 0, upNext = 0;

// Tryb API Meshtastic (ramki 0x94 0xC3) - tylko na czas wysylania konfiguracji
static const uint32_t   CFG_OFFSET = 0xFFFFFFFF;   // wpis pakietu z konfiguracja (nie flashowany)
static const uint32_t   INFO_OFFSET = 0xFFFFFFFE;  // wpis z opisem pakietu (nie flashowany)
static const uint32_t   CFGP_OFFSET = 0xFFFFFFFC;  // konfiguracja zaszyfrowana kluczem Pico (od 0.63)
static const uint32_t   CFGX_OFFSET = 0xFFFFFFFD;  // konfiguracja ZASZYFROWANA (pakiet z serwera, od 0.40)
const char* CFGX_KEY_PATH = "/cfgx.key";            // klucz do niej (z hasla i piasku przy pobraniu)
const char* CFGX_DEC_PATH = "/cfg.dec";             // odszyfrowana konfiguracja - tylko na czas wysylania
const char* PKG_INFO_PATH  = "/pkg.info";          // opis pakietu zapisanego na Pico
const char* PKG_META_PATH  = "/pkg.meta";          // od 0.65: nr kolejny, wgrany w calosci, pewny
const char* NODE_INFO_PATH = "/node.info";         // co i kiedy wgrano do wezla
static char opTime[24] = "";
static String pkgMode = "";                        // tryb pakietu z opisu ("aktualizacja (sam program)", "pelna instalacja...")                       // czas zlecenia (z komputera / przegladarki)
static volatile uint32_t ackId = 0;                // potwierdzenie komendy (Routing.request_id)
static volatile uint8_t  ackErr = 0;
static const uint8_t API_DISC[] = { 0x94, 0xC3, 0x00, 0x02, 0x20, 0x01 };   // ToRadio.disconnect
static const uint8_t API_HB[]   = { 0x94, 0xC3, 0x00, 0x02, 0x3A, 0x00 };   // ToRadio.heartbeat (wezel nie zamyka sesji po 15 min)
// Stala sesja API (od 0.48): Pico zostaje klientem API wezla, wiec wezel przekazuje kazda odebrana wiadomosc jako pakiet
// z trescia. Firmware 2.8.x nie zawsze wypisuje "Received text msg" w logu - komendy LoRa nie moga zalezec od logu.
static volatile bool apiStala = false;
static const uint8_t API_WANTCFG[] = { 0x94, 0xC3, 0x00, 0x03, 0x18, 0xB9, 0x60 };   // want_config_id = 12345
static volatile bool     apiMode = false;
static volatile uint32_t apiNodeNum = 0;    // z my_info (FromRadio)
static volatile float nodeTemp = 0; static volatile uint32_t nodeTempMs = 0;   // temperatura z telemetrii srodowiskowej wezla (log "Send: ... temperature=")
#define XF_MISO 4                                     // DO  (pin 6)
#define XF_CS   5                                     // CS  (pin 7)
#define XF_SCK  6                                     // CLK (pin 9)
#define XF_MOSI 7                                     // DI  (pin 10)
static bool xfOk = false; static uint8_t xfId[3] = {0, 0, 0}; static uint32_t xfRozm = 0; static char xfNazwa[40] = "";
#define TERM_PIN 15                                  // wyjscie termostatu: GP15 (pin 20)
static volatile int32_t nodeHw = -1;        // hw_model wezla (DeviceMetadata / User wlasnego wezla); -1 = nieznany
static char nodeEnv[48] = "", nodeDev[36] = "";   // my_info: pio_env (firmware, np. heltec-v4) i device_id (egzemplarz ukladu, hex)
// security z FromRadio.config: 0 nieznane, 1 debug_log_api wlaczone, 2 wylaczone (kopia surowa - do ponownego wyslania z flaga)
static volatile uint8_t secStan = 0; static uint8_t secRaw[300]; static uint16_t secLen = 0; static bool secManaged = false, secKlucz = false;
static volatile int8_t chPskLen[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
// Posrednik MQTT (od 0.55): ustawienia MQTT wezla z FromRadio.moduleConfig (rdzen 1) i kolejki wiadomosci miedzy rdzeniami.
// Haslo brokera tylko w RAM - nigdzie nie zapisywane ani pokazywane.
static MqUst mqWez; static volatile uint32_t mqWezSeq = 0;
static char chNazwa[8][13]; static volatile int8_t chDown[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };   // nazwa kanalu, downlink (1/0)
static volatile int8_t loraUsePreset = -1; static volatile int8_t loraPreset = 0;
static MqMsg mqUp[6], mqDn[6]; static uint8_t mqUpN = 0, mqDnN = 0;
static volatile uint32_t mqWGore = 0, mqWDol = 0, mqUtrac = 0;
auto_init_mutex(mqMtx);
static bool mqttW(const char* p) { return (p[0] | 32) == 'm' && (p[1] | 32) == 'q' && (p[2] | 32) == 't' && (p[3] | 32) == 't'; }
static bool maMqtt(const char* p, size_t n) {         // linia modulu MQTT: znacznik watku "[mqtt]" albo tresc zaczyna sie od "MQTT"
  for (size_t i = 0; i + 6 <= n; i++) if (p[i] == '[' && mqttW(p + i + 1) && p[i + 5] == ']') return true;   // (nazwy wezli z "MQTT" zostaja)
  for (size_t i = 0; i + 6 <= n; i++) if (p[i] == ']' && p[i + 1] == ' ' && mqttW(p + i + 2)) return true;
  return n >= 4 && mqttW(p);
}
static bool maNoCh(const char* p, size_t n) {          // "No channel found for decoding" - pakiet kanalu bez klucza w wezle
  static const char W[] = "No channel found for decoding"; const size_t L = sizeof(W) - 1;
  for (size_t i = 0; i + L <= n; i++) if (p[i] == 'N' && !memcmp(p + i, W, L)) return true;
  return false;
}
static void mqDodaj(MqMsg* q, uint8_t& n, const char* topic, size_t tl, const uint8_t* d, size_t dl, bool ret) {   // pod mqMtx
  if (tl >= sizeof(q[0].topic) || dl > sizeof(q[0].d)) { mqUtrac++; return; }
  if (n == 6) { memmove(q, q + 1, 5 * sizeof(MqMsg)); n = 5; mqUtrac++; }   // pelna kolejka - najstarsza wypada
  MqMsg& m = q[n++]; memcpy(m.topic, topic, tl); m.topic[tl] = 0; memcpy(m.d, d, dl); m.len = dl; m.ret = ret;
}   // dlugosc klucza kanalow wezla (-1 = nieznana)
static volatile bool     apiConfigDone = false;
static volatile uint32_t apiFrames = 0;
static volatile uint32_t logNodeNum = 0;    // z linii logu "Use nodenum 0x..."
static volatile bool nodeBootSeen = false; static bool wnbOdRazu = false;   // po resecie: przyszedl ESP-ROM albo "Booted," (gdy linia "Use nodenum" zginie na USB)
static volatile uint32_t lastRxMs = 0;
static volatile uint32_t wezDlMs = 0;                // od 1.02.z: wezel wypisal "waiting for download" (stoi w trybie programowania)
static volatile uint32_t usbRomMs = 0, usbEntryMs = 0;  // start wezla: ESP-ROM i "entry 0x..." (okno sprawdzania zaciecia USB)
static volatile bool usbBaner = false;                   // baner Meshtastic doszedl - start przeszedl przez przelaczenie USB
static volatile uint8_t usbStEtap = 0; static volatile char usbStPow = '-'; static volatile uint32_t usbStPowMs = 0;   // od 1.02.s: diagnoza szybkiego odzyskania USB
static volatile uint32_t lastApiUse = 0;           // ostatnie polaczenie API z wezlem
static uint32_t pmApiAgoBoot = 0xFFFFFFFFUL;          // POWMAN: sekundy od ostatniego kontaktu API w chwili pobudki
// Sekundy od ostatniego kontaktu API z wezlem (takze sprzed snu POWMAN); 0xFFFFFFFF = nieznane
uint32_t apiAgoSec() {
  if (lastApiUse) return (millis() - lastApiUse) / 1000;
  if (pmApiAgoBoot != 0xFFFFFFFFUL) return pmApiAgoBoot + millis() / 1000;
  return 0xFFFFFFFFUL;
}
// ---- POWMAN (gleboki sen Pico) ----
#define PM_FLAG_PATH "/powman.on"                     // tryb POWMAN wlaczony (przezywa zanik zasilania)
static bool pmOn = false;                               // tryb POWMAN wlaczony (plik PM_FLAG_PATH)
static uint32_t pmDeadline = 0;                         // koniec czuwania (millis), 0 = brak
static uint32_t pmSleepAt = 0;
static bool pmBtnUsed = false;                          // BOOTSEL wylaczyl POWMAN - puszczenie bez restartu wezla
#define PM_WAKE_PIN  14                               // wejscie wybudzenia (z GPIO wezla, 4,7 kOhm do GND)
#define PM_MAGIC     0x504D                           // znacznik w rejestrze scratch POWMAN (16 bitow)
static volatile bool pmPark = false, core1Parked = false;    // rdzen 1 ma sie zatrzymac przed snem
static volatile uint8_t usbHostReq = 0;            // rdzen 0 prosi rdzen 1 o restart hosta USB (1 = zwykly, 2 = wymuszony takze przy "pustej" linii)
static volatile bool pmCheckReq = false, pmCheckDone = false; // sprawdzenie wezla przed snem (rdzen 1)
static bool pmWoke = false, pmByPin = false, pmByTimer = false;
static uint32_t pmSleptMs = 0, pmPlanSec = 0, pmCycle = 0;
static uint32_t pmDiagRst = 0, pmDiagWhy = 0, pmDiagScr = 0;   // diagnostyka pobudki
#define PM_STATE_PATH "/powman.st"                     // dane snu (czas, plan, cykl) - zapas dla scratch POWMAN
static volatile bool     fsReady = false;
static volatile bool     setupKoniec = false;         // rdzen 0 skonczyl setup() (LittleFS nie jest bezpieczny przy jednoczesnym uzyciu z 2 rdzeni)
const char* CFG_PENDING_PATH = "/cfg.pending";     // (do 0.39) konfiguracja do wyslania po restarcie Pico
// Dziennik etapow flashowania (od 0.40): "etap|proba|czas" - po restarcie Pico (watchdog, zanik zasilania)
// niedokonczony etap jest ponawiany (max 3 proby): 1 = zapis obrazow (firmware, OTA, LittleFS - od poczatku), 2 = konfiguracja
const char* ETAP_PATH = "/flash.etap";
void logf(const char* fmt, ...);
String readFileStr(const char* path);
void flushLogToFlash(const char* powod, bool wymus = false);
static void etapZapisz(int etap, int proba) {
  bool ok = false;
  for (int i = 0; i < 3 && !ok; i++) {                 // zapis z kontrola odczytem; ponowienie przy chwilowym bledzie
    if (i) delay(50);
    File f = LittleFS.open(ETAP_PATH, "w");
    if (f) { f.printf("%d|%d|%s|%s%s", etap, proba, opTime, flTylkoApp ? "a" : "", flBezCfg ? "b" : ""); f.close(); }   // od 0.87: tryb (a sam program z podzialu, b bez konfiguracji) - wznowienie w tym samym trybie
    String t = readFileStr(ETAP_PATH); ok = t.startsWith(String(etap) + "|" + String(proba) + "|");
  }
  const char* nazwa = etap == 1 ? ((flTylkoApp || flBezCfg) ? "etap 1 - zapis programu (aktualizacja)" : "etap 1 - zapis obrazow (firmware, OTA, LittleFS)") : "etap 2 - konfiguracja";
  if (proba > 0)                                        // wznowienie po restarcie Pico: etap z dziennika, nie od poczatku
    logf("[FLASH] Dziennik: wznowienie - %s, ponowienie %d/3%s%s\n", nazwa, proba,
         etap == 2 ? " (obrazy zapisane i sprawdzone MD5 przed restartem Pico)" : "", ok ? "" : " - BLAD ZAPISU DZIENNIKA!");
  else
    logf("[FLASH] Dziennik: %s%s rozpoczety%s\n", etap == 2 ? "etap 1 potwierdzony (MD5 wszystkich obrazow OK); " : "",
         nazwa, ok ? "" : " - BLAD ZAPISU DZIENNIKA!");
  flushLogToFlash(etap == 1 ? "etap 1 flashowania" : "etap 2 flashowania", true);   // log przetrwa zanik zasilania w trakcie
}
static int etapProba = 0;                            // ktora proba po restarcie (0 = zwykle zlecenie)
// Dziennik odczytany w setup() na rdzeniu 0 (zanim rdzen 1 zacznie uzywac LittleFS - plik nie jest bezpieczny z 2 rdzeni naraz)
static volatile int etapStart = 0, etapStartProba = 0; static volatile bool etapPkgOk = false; static char etapStartCzas[24] = ""; static char etapStartTryb[4] = "";
static const uint32_t CFG_BOOT_WAIT_MS = 60000;    // pierwszy start wezla: klucze, zapis plikow, GPS, BT
static const uint32_t CFG_RETRY_WAIT_MS = 30000;   // przed ponowieniem konfiguracji
static const uint32_t ACK_TIMEOUT_MS = 8000;       // np. zmiana regionu LoRa przestawia radio - trwa
#define PICO_VER "1.07"
#include "skrypt_py.h"                               // wyslij_firmware.py do pobrania ze strony
constexpr bool verEq(const char* a, const char* b) { return *a == *b && (*a == 0 || verEq(a + 1, b + 1)); }
static_assert(verEq(SKRYPT_PY_WERSJA, PICO_VER),
              "skrypt_py.h ma inna wersje niz program Pico - uzyj skrypt_py.h z tej samej wersji co .ino");
const char PICO_VER_TAG[] = "PICOVER=" PICO_VER;
const char PICO_BLD_TAG[] = "PICOBLD=" __DATE__ " " __TIME__;   // znacznik kompilacji: po aktualizacji Pico sprawdza, czy dziala nowy program    // znacznik w pliku .bin - skrypt odczytuje z niego wersje
const char* PICO_VERSION = PICO_VER_TAG + 8;
#define PICO_POPR "c"                                // od 0.97.b: litera poprawki - tylko informacja (porownania wersji, skrypt i pakiety: sam PICO_VER)
const char PICO_WYSW[] = PICO_VER "." PICO_POPR;      // wersja do wyswietlania: 1.00.a (bez litery: samo PICO_VER)
static volatile uint32_t picoRebootAt = 0;         // zaplanowany restart Pico (przycisk / skrypt)
static volatile bool picoRebootFw = false;          // od 0.97: restart do wgrania nowego programu Pico (tylko on wylacza tryb POWMAN)

// Slad ostatniego kroku w rejestrze watchdoga (przetrwa restart z watchdoga)
static const uint32_t CRUMB_MAGIC = 0x50494331;
#define PLANNED_MAGIC 0x52455354u   // watchdog scratch[2]: restart na zadanie (nie zawieszenie)
#define PLANNED_WIP   0x52455350u   // od 0.86: restart na zadanie w toku (zapis logow przed restartem) - watchdog wtedy to nie zawieszenie
// watchdog scratch[6], scratch[7] (od 0.86): PC i LR rdzenia 0 probkowane co 10 ms na przerwaniu zegarowym (straznik)
// watchdog scratch[5]: 0xB007nnnn - ile restartow z watchdoga z rzedu (niezleconych) krotko po starcie (od 0.62)
static bool xfAwaryjnie = false;      // >= 3 takie restarty: start bez zewnetrznego flasha
enum { CR_IDLE = 0, CR_USB_DEINIT, CR_USB_INIT, CR_BOOTWAIT, CR_API, CR_CFG, CR_FLASH, CR_REBOOTWAIT, CR_UPLOAD, CR_BR_USB, CR_USB_READ, CR_USB_TASK, CR_USB_STALL, CR_ETAP_FS };
static const char* const CRUMB_NAMES[] = { "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12", "R13" };   // od 1.04.a: opisy w KODY.md
// Slad rdzenia 0 (siec) - osobny rejestr (scratch[3]), przezywa restart z watchdoga: co robil rdzen 0, gdy stanal
enum { C0_PRACA = 0, C0_MQTT_DNS, C0_MQTT_TCP, C0_MQTT_CONNACK, C0_AP_MQTT, C0_MAIL, C0_STRONA, C0_BRIDGE, C0_BR_WRITE, C0_APWEZ,
       C0_SIEC, C0_LOGFLASH, C0_MODBUS, C0_MQTT, C0_INNE, C0_LORA, C0_ZDARZ, C0_POWMAN, C0_PLYTKA, C0_USBPOWROT, C0_MAIL_HTTP, C0_ETHSTRAZ };
static const char* const C0_NAZWY[] = { "S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10", "S11", "S12", "S13", "S14", "S15", "S16", "S17", "S18", "S19", "S20", "S21" };   // od 1.04.a: opisy w KODY.md
// od 0.87: w trakcie wysylki maila (mailService) strona i skrypt dostaja od razu 503 "zajete" zamiast czekac do przekroczenia czasu
static bool mailBlad = false; static const char* mailBladPowod = "";   // od 0.94: przerwanie zapisu maila (zerwane polaczenie, brak postepu, limit czasu)
static uint32_t mailPostepMs = 0, mailWysylkaMs = 0;
static bool dlHttpWl = false; static uint32_t dlGot = 0, dlSize = 0, dlHttpMs = 0;   // od 0.97: pobieranie z internetu w toku (strona: 503 z postepem)
static bool mailHttpWl = false;                        // tylko z mailService (petla rdzenia 0), nigdy z wnetrza obslugi zapytania
static uint16_t mailOdrz = 0;                          // ile zapytan odrzucono w czasie tej wysylki
static uint32_t mailHttpMs = 0, mailHttpStart = 0;
static volatile bool c1Cisza = false;               // rdzen 1 bez bicia > 7 s - watchdog nie karmiony (bit 0x8000 w sladzie)
static volatile uint32_t c1Ratunek = 0;              // proby ratowania rdzenia 1 w tym epizodzie: 0x4000 reset kontrolera USB, 0x2000 restart rdzenia 1
// od 0.85: przy C0_STRONA bity 5-10 sladu = numer adresu strony (STRONY[]), zeby po watchdogu bylo wiadomo, ktore zapytanie stanelo
static const char* const STRONY[] = { "?", "/", "/p", "/l.js", "/status", "/log", "/picolog", "/download", "/download_pico", "/download_flash",
  "/download_flash_gz", "/download_flash_zip", "/download_boot", "/download_script", "/settings", "/apwez", "/reinit", "/hreset", "/hboot",
  "/chiptest", "/pm_off", "/rst_test", "/pkg_crc", "/logcollect", "/settings_reset", "/auth", "/hello", "/auth2", "/downgrade", "/mail_wyslij",
  "/plytka_zgoda", "/nvs_kasuj", "/xftest", "/pkg_tresc", "/pakiety", "/pakiet_akcja", "/pakiet_usun", "/wezel_zapomnij", "/logout", "/fw_begin", "/fw_chunk",
  "/fw_end", "/fw_flash", "/fw_status", "/cfg_send", "/info", "/ap_off", "/pico_reboot", "/napr_odblokuj", "/wzorzec_od_nowa", "/awaria_stop", "/kopia_usun", "/kopia_przyjmij", "/kopia_przywroc" };
static const uint32_t STRONY_N = sizeof(STRONY) / sizeof(STRONY[0]);
static inline void crumb0(uint32_t c) { watchdog_hw->scratch[3] = 0xC0DE0000u | (c1Cisza ? 0x8000u : 0) | c1Ratunek | c; }
static inline void crumb(uint32_t c, uint32_t extra = 0) {
  watchdog_hw->scratch[0] = c | (extra << 8); watchdog_hw->scratch[1] = CRUMB_MAGIC;
}
void readHeltec();

Adafruit_USBH_Host USBHost;
Adafruit_USBH_CDC  SerialHost;
WebServer server(80);
DNSServer dnsServer;                                   // captive portal: kazda nazwa -> adres Pico
static void c0Strona() {                               // od 0.85: numer adresu obslugiwanej strony do sladu rdzenia 0
  String u = server.uri(); uint32_t i = 0;
  for (uint32_t j = 1; j < STRONY_N; j++) if (u == STRONY[j]) { i = j; break; }
  watchdog_hw->scratch[3] = (watchdog_hw->scratch[3] & ~0x7E0u) | (i << 5);
}

// =========================================================================
// Log w pamięci (ostatnie 96 KB; do flasha trafia skompresowany w kawalkach po 32 KB)
// =========================================================================
static const size_t LOG_SIZE = 98304;
static char   logBuf[LOG_SIZE];
static size_t logHead = 0;
static bool   logWrapped = false;
static volatile bool     heltecMounted = false;
static volatile uint32_t totalBytes = 0;
static volatile uint32_t nodeLines = 0;          // linie logu wezla (tekst i log_record) - do wykrywania ciszy
auto_init_mutex(logMtx);

static volatile uint32_t logTotal = 0;      // ile bajtow trafilo do logu od startu (do przyrostowego podgladu)
// Starty wezla (zapis tylko gdy po ESP-ROM byl baner MESHTASTIC): od linii "ESP-ROM:", baneru "//\\ E S H T /\\ S T / C" (MESHTASTIC) albo "Booted, wake cause" przez 60 s, osobno od logu biezacego.
// Zapis na flash (rdzen 0): /boot_a.txt = ostatni start, /boot_b.txt = poprzedni.
static const size_t BOOT_SIZE = 40960;   // od 1.02.q: 40 KB (starty 21-30 KB) - RAM na wykrywanie dostepu          // ruchliwe miejsce: wiecej pakietow w trakcie startu
static char bootBuf[BOOT_SIZE]; static volatile size_t bootLen = 0;
static volatile uint8_t bootStan = 0;            // 0 nic, 1 zbieranie, 2 gotowe do zapisu
static volatile uint32_t bootStartMs = 0;
static volatile bool bootRom = false;            // zbieranie zaczelo sie od ESP-ROM (pelny poczatek)
static volatile bool bootMesh = false;           // byl baner MESHTASTIC - pelny start (sam ESP-ROM albo "Booted" nie wystarcza)
static volatile uint32_t rstWezlaMs = 0;
static volatile uint32_t wezRestMs = 0; static volatile uint16_t wezRestIle = 0; static volatile bool wezRestPlan = false;   // od 1.01.c: ostatni start wezla (tablica stanu)
// Od 1.02.l: znaczniki startu wezla (analiza zapisanego startu) - uczenie wzorca dla wersji firmware
struct WzStart { uint16_t bity; uint16_t hw; uint16_t nvs; char ver[32]; char fem[16]; bool pelny, region, brak; };
static WzStart wzS; static volatile bool wzNowy = false;
static volatile uint32_t otaMs = 0;                      // od 1.02.l: wezel w OTA Loaderze (aktualizacja Wi-Fi/BLE poza Pico)
static volatile uint32_t otaUsbMs = 0;                   // od 1.02.s: trwa OTA (zapowiedz albo loader) - do banera nowego firmware bez restartow hosta USB z powodu ciszy
static bool otaUsbTrwa() { uint32_t t = otaUsbMs; return t && millis() - t < 300000UL; }
static volatile uint32_t wlascOpMs = 0;
static char dSekcje[48] = ""; static volatile uint32_t dSekcjeMs = 0;   // od 1.02.t: nazwy sekcji z "Set config: X" (rdzen 1) do opisu zmiany                  // od 1.02.t: operacja wlasciciela poza Pico (ustawienia fabryczne) - obrona wstrzymana 10 min
static volatile bool fabrTrwa = false;              // od 1.02.t: wezel po ustawieniach fabrycznych, konfiguracja jeszcze nie przywrocona
// Obrona wstrzymana: OTA z aplikacji, 10 min po restarcie/poleceniu wlasciciela, a po ustawieniach fabrycznych az do wgrania konfiguracji
// z Pico (najdluzej 24 h) - wezel z ustawieniami domyslnymi to stan zamierzony, nie awaria (procedury naprawy po fabrycznych jeszcze nie ma).
// Od 1.03.a: tryb awaryjny wezla (petla restartow, tryb programowania, brak programu) - wszystkie inne procedury stoja.
// Slady z rdzenia 1 (starty/znikniecia, awarie, baner), decyzje i kroki na rdzeniu 0 (awService).
static volatile uint8_t awEtap = 0;                      // 0 brak; kroki opisane przy awService
static volatile uint32_t awTikMs = 0, awLanStart = 0, awBanerMs = 0, awTikIle = 0;
static volatile uint16_t awLan = 0, awLanCrash = 0, awPustyIle = 0; static volatile uint8_t awZglos = 0;
static volatile uint32_t awPin = 0;                      // PIN BT do wyslania przez rdzen 1 (zerowany po uzyciu)
static inline bool awTrwa() { return awEtap != 0; }
// Od 1.04.d: krok NVS w trybie awaryjnym i straznik wersji. nvsWynik: wynik kasowania NVS z rdzenia 1 (1 OK, -1 nie). wzSpadekMs: start
// wezla z nizsza wersja niz poprzednio (linia startu - tylko wybor kolejnosci krokow, nie wyzwalacz). swZmMs/swStara/swNowa: zmiana wersji z API.
static volatile int8_t nvsWynik = 0; static uint32_t wzSpadekMs = 0;
static volatile uint32_t apiOstMs = 0, mtLogMs = 0;     // od 1.05.c: ostatnia ramka API Meshtastic / linia w formacie logu Meshtastic (tylko wstrzymuje)
static uint32_t swZmMs = 0; static char swStara[24] = "", swNowa[24] = ""; static String swStan;   // swStan: oczekujace dzialanie straznika wersji (wiersz Wezel)
// Od 1.04.e: przywracanie ustawien wezla z kopii. Rdzen 0 odszyfrowuje kopie do chunkBuf (WSP_KOPIA), rdzen 1 (reqCmd 12) wysyla
// przez API: begin_edit, set_config / set_module_config / set_channel / set_owner, commit_edit (wezel zapisuje i restartuje sie).
static volatile uint16_t kpN = 0; static volatile int8_t kpWynik = 0; static volatile bool kpKoniec = false; static volatile uint8_t kpIle = 0;
static bool kopiaUzyt(String* pow, uint8_t poz); static String kopiaPrzywrocStart(const char* kto, uint8_t poz);
// Od 1.05.a: dwie kopie - A biezaca (/kopia.bin, po legalnej zmianie) i B pewna (/kopiaB.bin, A po 24 h spokojnej pracy).
// Porownanie ustawien z A co godzine i po legalnej sesji; zmiana bez legalnego dostepu = NIEAUTORYZOWANA (przywrocenie z kopii).
// (od 1.06 katarynka liczona z LocalStats - patrz nizej; telIntMin: interwal telemetrii z ustawien wezla, s)
static bool kpPewna = false;                             // wybor pliku dla kopiaUzyt / kopiaPrzywrocStart (B)
// Od 1.06: katarynka liczona z LocalStats wezla (num_packets_tx - num_tx_relay = wlasne nadania radiem) minus wiadomosci wyslane przez Pico.
// 1.05.a liczyl wlasna telemetrie z API - ale wezel co minute daje klientowi API telemetrie "tylko do telefonu" (bez radia): 64/h = falszywy alarm.
struct LocStat { uint32_t ms, up, tx, rx, dupe, relay, relayAnul, online; float chUtil, airTx; };
static volatile LocStat lst = {};
static volatile uint32_t picoTxIle = 0;               // wiadomosci wyslane przez Pico przez wezel (to tez wlasne nadania wezla)
static uint16_t telIntMin = 0; static uint32_t kpRestMs = 0;
// Od 1.06: pakiety z API do brokera (ruch MQTT): 'P' = MeshPacket portow 3/4/70/71 na biezaco, 'N' = NodeInfo z bazy wezla przy polaczeniu API.
// Rdzen 1 dokleja, rdzen 0 wysyla. Przepelnienie = liczone jako utracone (np. zrzut bazy, gdy broker jeszcze niepolaczony).
static uint8_t ruchQ[16384]; static uint32_t ruchQw = 0, ruchQr = 0, ruchQutr = 0; auto_init_mutex(ruchQMtx);
static void ruchDodaj(char typ, const uint8_t* d, size_t n) {
  if (!cfg.ruchMq || !n || n > 1000) return;
  mutex_enter_blocking(&ruchQMtx);
  if (sizeof(ruchQ) - (ruchQw - ruchQr) < n + 3) ruchQutr++;
  else { const uint8_t h[3] = { (uint8_t)typ, (uint8_t)n, (uint8_t)(n >> 8) };
         for (int i = 0; i < 3; i++) ruchQ[ruchQw++ % sizeof(ruchQ)] = h[i];
         for (size_t i = 0; i < n; i++) ruchQ[ruchQw++ % sizeof(ruchQ)] = d[i]; }
  mutex_exit(&ruchQMtx);
}
static uint8_t kpZad = 0, kpEtap = 0; static uint32_t kpAlarmMs = 0; static String kpCo;
static bool kpPodejrz = false;   // od 1.05.c: alarm po starcie Pico - zalegalizowac moze tylko legalna ZMIANA albo Przyjmij, nie samo polaczenie   // poz: 0 scisle, 1 + kopia z nowszej wersji, 2 wszystko (wymus)
// Od 1.03.d zasada: napisy Meshtastic w logu to tylko podpowiedz - nie uruchamiaja naprawy (moga ja najwyzej wstrzymac).
// Decyduja: uklad/ROM/bootloader (ESP-ROM, rst:, Guru Meditation, No bootable app), zachowanie USB i odpowiedzi API (protobuf).
// wezZywyMs - wezel pracuje: ramka API, baner albo dane po 60 s od startu bez restartu (dziala tez bez baneru, na kazdej wersji).
static volatile uint32_t wezZywyMs = 0, apiRegMs = 0, fabrKandMs = 0; static volatile uint8_t apiReg = 0;
// Od 1.03.e: kasowanie obszaru NVS wezla (parowania BT, certyfikat HTTPS, licznik restartow; konfiguracja Meshtastic zostaje).
// nvsWgrMs: znacznik "skasuj NVS przy najblizszym wgraniu" (24 h, jednorazowo; po zapisie obrazow, przed restartem).
static volatile uint32_t nvsWgrMs = 0;
static inline bool nvsWgr() { uint32_t t = nvsWgrMs; return t && millis() - t < 86400000UL; }   // apiReg: LoRaConfig.region z API (0 = UNSET)
// Od 1.03.a: rodzaj portu USB wezla. To zalezy od firmware, nie od plytki (XIAO: 2.7.26 = TinyUSB 2886:0059, 2.8.4 = 303A:1001).
// Sprzetowy USB-Serial/JTAG ESP32-S3 = dokladnie 303A:1001; mostki USB-UART (CP210x, CH34x, FTDI, PL2303) - klasyczne DTR/RTS;
// wszystko inne = port programowy (TinyUSB, takze z VID 303A i innym PID) - 1200 bd + sekwencja Arduino.
static inline bool usbMostek(uint16_t v) { return v == 0x10C4 || v == 0x1A86 || v == 0x0403 || v == 0x067B; }
// Od 1.03.c: port 303A:1001, ktory ucichl i ozyl po otwarciu (DTR) - firmware OTG z domyslnym ID arduino-esp32. Do zmiany ID / wgrania.
static volatile bool usbOtg1001 = false;
static inline bool usbProg(uint16_t v, uint16_t p) { return v && !usbMostek(v) && (!(v == 0x303A && p == 0x1001) || usbOtg1001); }
static void awTik() {                                    // rdzen 1: nieplanowany start albo znikniecie wezla
  uint32_t t = millis() | 1;
  if (!awTikMs || t - awTikMs > 180000UL) { awLan = 0; awLanCrash = 0; awLanStart = t; }   // 3 min spokoju przerywa serie
  awLan++; awTikIle++; awTikMs = t;
}
static bool obronaWstrzymana() { uint32_t w = wlascOpMs; return awTrwa() || otaUsbTrwa() || (w && (millis() - w < 600000UL || (fabrTrwa && millis() - w < 86400000UL))); }
// od 1.02.t: cisza na USB w OTA jest normalna tylko krotko - po 60 s bez bajtu laczu USB prawdopodobnie sie zawiesilo (sobota 10:05: wezel
// wstal na nowym firmware, a logi wrocily dopiero po 6 min) - wtedy zwykle odzyskiwanie hosta USB (zapisy do wezla i tak wstrzymane)
static bool otaCiszaOk() { uint32_t r = lastRxMs; return otaUsbTrwa() && r && millis() - r < 60000UL; }
static volatile uint32_t wezZapMs = 0;   // od 1.02.k: wezel zapowiedzial restart ("Reboot in N seconds" - zmiana ustawien, komenda) - start planowany
// Od 1.02.a: autonaprawa etap 2 (obserwacja) - slady z rdzenia 1, ocena w naprawaService (rdzen 0)
static volatile uint32_t naprRestT[3] = {0, 0, 0}; static volatile uint8_t naprRestI = 0;   // ostatnie nieplanowane starty wezla (od 1.02.m tylko awarie programu)
// Od 1.02.m: przyczyna startu z linii "rst:0x.." ESP-ROM - awaria programu liczy sie do petli restartow, zasilanie/USB nie
static volatile uint32_t rstCzekaMs = 0; static volatile uint16_t rstZasil = 0, rstAwaria = 0;
static volatile uint32_t rxLoraIle = 0;                  // od 1.02.m: linie "Lora RX" z logu wezla (zdrowie radia w pracy)
static volatile uint32_t naprCrashT[2] = {0, 0}; static volatile uint8_t naprCrashI = 0;    // awarie firmware w logu (Guru Meditation itp.)
static volatile uint32_t naprFabrMs = 0;                                                    // start wezla z regionem UNSET (ustawienia fabryczne)
static volatile uint8_t naprFabrRodz = 0;    // od 1.02.g: 0 reset celowy (pliki wczytane), 1 utrata plikow (No /prefs, Installing default), 2 pierwszy start po wgraniu
static volatile bool naprBootBrak = false, naprBootWgr = false;                           // w biezacym starcie: brak plikow prefs / start po wgraniu z Pico
static volatile uint32_t naprPustyMs = 0;                                                   // od 1.02.g: "No bootable app partitions" (wezel bez firmware)
static volatile uint16_t naprStrazNic = 0, naprC1 = 0;                                      // straznik bez skutku / ratowanie rdzenia 1
static volatile uint32_t naprZnikT[3] = {0, 0, 0}; static volatile uint8_t naprZnikI = 0;   // od 1.02.f: nieplanowane znikniecia wezla z USB
static volatile uint32_t naprRadioT[2] = {0, 0}; static volatile uint8_t naprRadioI = 0;   // od 1.02.f: blad startu radia LoRa
static volatile uint32_t usbRestMs = 0;                                                     // ostatni restart hosta USB (znikniecie planowane)
static bool porNowy = false, porGotowe = false; static uint8_t porDoba = 0;                 // od 1.02.f: starty Pico od zasilania w 24 h
static String czasTxt(uint32_t s); String naprawyTxt(); void naprawaService(); void naprOdblokuj(const char* kto); void wzOdNowa(const char* kto);
static const char* const OCHR_TXT[4] = { "MIN", "SREDNI", "MAX", "WYLACZONA" };             // od 1.02.d: poziom ochrony; od 1.02.k + wylaczona
static inline const char* ochrTxt(int x) { return OCHR_TXT[x >= 0 && x < 4 ? x : 1]; }
static char naprMail[100] = "";                                                            // od 1.02.k: autonaprawa nie pomogla - mail z logami (powod)
void naprawaZapis(uint8_t wynik, const String& opis);                                       // wynik: 0 pomoglo, 1 nie pomoglo, 2 zrobilbym, 3 zrobilbym-niemozliwe, 4 info, 5 wykonuje
static bool nodeRstUsun = false;                // po aktualizacji: plik NODE_RST_PATH do usuniecia po starcie wezla         // reset wezla (RTS) - zaraz potem przychodzi start
// Zapis na flash zatrzymuje drugi rdzen (USB) na czas kasowania/programowania - w trakcie startu wezla
// gubily sie wtedy linie logu (np. "Use nodenum"). Zapisy, ktore moga poczekac, odkladamy na koniec startu.
static volatile bool dlKrokiTrwa = false;            // od 0.97.t volatile (czyta tez rdzen 1); od 0.97: pobieranie z internetu krokami - zapis logow wezla na flash wstrzymany
static bool flashCzeka() {
  uint32_t t = millis();
  return dlKrokiTrwa || c1Cichy() || (rstWezlaMs && t - rstWezlaMs < 5000) || (bootStan == 1 && t - bootStartMs < 60000);
}
static void bootAppend(const char* d, size_t n) {
  if (bootStan != 1) return;
  size_t k = BOOT_SIZE - bootLen; if (n > k) n = k;
  memcpy(bootBuf + bootLen, d, n); bootLen += n;
}
static bool logLock() {
  if (__get_current_exception() != 0) return mutex_try_enter(&logMtx, nullptr);
  return mutex_enter_timeout_ms(&logMtx, 2);
}
void logAppend(const char* data, size_t len) {
  if (!logLock()) return;
  bootAppend(data, len);
  logTotal += len;
  for (size_t i = 0; i < len; i++) {
    logBuf[logHead++] = data[i];
    if (logHead >= LOG_SIZE) { logHead = 0; logWrapped = true; }
  }
  mutex_exit(&logMtx);
}
// Osobny, mały bufor tylko na komunikaty Pico ([PICO]/[ESP]/[FLASH])
static const size_t PLOG_SIZE = 12288;
static char   plogBuf[PLOG_SIZE];
static size_t plogHead = 0;
static bool   plogWrapped = false;
static uint32_t plogTotal = 0, plogSaved = 0;
static uint32_t zdBlad = 0;                         // nieudane zapisy zdarzen (brak miejsca na malym FS)
static volatile uint32_t zasPauza = 0;               // dluga operacja strony (pobieranie logow) - kontrola zasobow pomija 15 s
void logZwolnij(uint32_t potrzeba, FS* gdzie = &LittleFS);
void nlUsunWszystkie(const char* przed);
void mailPrzedAktualizacja(bool picoUpd);
void strazStart();
static const char* strazObszar(uint32_t a);
void strazIrqNazwa(uint32_t k, char* o, size_t n);
// ---- od 0.91: seria probek straznika (oba rdzenie) i HardFault w RAM, ktory przetrwa restart z watchdoga ----
// Sekcja .uninitialized_data nie jest zerowana przy starcie. Na poczatku setup() kopia (strazSnapshot), potem od zera.
#define STRAZ_N 32                                    // probki co 10 ms: ostatnie 320 ms przed zawieszeniem
#define STRAZ_MAGIC 0x5354525Au
#define HF_MAGIC 0x48464C54u
struct StrazRam { uint32_t magic, i0, i1, lr1; uint32_t r0[STRAZ_N], r1[STRAZ_N];
                  uint32_t hfMagic, hfPc, hfLr, hfXpsr, hfCfsr, hfHfsr, hfAdr, hfCore;
                  uint32_t gpioLo, gpioHi;
                  uint32_t stos0[24];
                  uint32_t hfR[8], hfStos[24];
                  uint32_t lw1N, lw1i, lw1Pc[4], lw1Lr[4]; };   // od 1.05.b: bez pulapki IRQ 21
// od 0.97.c: .noinit (za .bss, ok. 380 KB od poczatku RAM) - w .uninitialized_data (0x20000110) probki nie przetrwaly restartu
// (prawdopodobnie nadpisuje je program startowy OTA, ktory przy kazdym starcie dziala pierwszy i uzywa poczatku RAM)
static volatile StrazRam strazRam __attribute__((section(".noinit")));
static StrazRam strazKopia; static bool strazKopiaOk = false;
// od 1.02.o: assert() z newlib/SDK/biblioteki - zamiast stania w petli z BKPT (pomysl z Meshtastic main-rp2xx0.cpp): zapis pliku, linii,
// funkcji i warunku w RAM .noinit i natychmiastowy restart; po starcie wpis w zdarzeniach
#define AS_MAGIC 0x41535254u
struct AsRam { uint32_t magic, linia, rdzen, lr; char plik[40], fn[32], war[48]; };
static volatile AsRam asRam __attribute__((section(".noinit")));
static String hex8(uint32_t v);
static volatile int strazAlarm1 = -1;                 // alarm straznika rdzenia 1 (od 0.93)
static volatile bool strazGotowe = false, strazC1On = false;
void strazPokaz(int c, const char* kiedy, bool zywe);
void strazSnapshot();
void hfPokaz();
void strazStart1();
uint32_t nlRozmiar();                                 // suma rozmiarow kawalkow logow wezla
uint32_t miejsceNaPakiet(bool picoUpd);
String logiFlashTxt();
void nlInit();      // zdarzenia Pico: ile bajtow od startu / ile zapisano do flasha
static const char* bootReason = "?";

// ---- Czas: NTP (ntp.task.gda.pl) w trybie STA; bez internetu - godzina z logu wezla (bez daty) ----
static volatile bool     nodeTimeOk = false;      // znana godzina z logu wezla (Meshtastic zna czas z sieci LoRa)
static volatile uint32_t nodeTodSec = 0, nodeTodMs = 0;
static bool timeFromNtp() { return time(nullptr) > 1700000000; }
// "RRRR-MM-DD GG:MM:SS"; nieznane elementy jako znaki zapytania
void nowStr(char* b, size_t n) {
  if (timeFromNtp()) {
    time_t t = time(nullptr); struct tm tmv; localtime_r(&t, &tmv);
    strftime(b, n, "%Y-%m-%d %H:%M:%S", &tmv);
  } else if (nodeTimeOk) {
    uint32_t sec = (nodeTodSec + (millis() - nodeTodMs) / 1000) % 86400;
    snprintf(b, n, "?\?\?\?-?\?-?\? %02lu:%02lu:%02lu", (unsigned long)(sec / 3600), (unsigned long)(sec / 60 % 60), (unsigned long)(sec % 60));
  } else snprintf(b, n, "?\?\?\?-?\?-?\? ?\?:?\?:?\?");
}

// Od 1.02.t: tryb prywatnosci logow (strona, podglad, flash, mail, syslog, MQTT): 1 = PIN/hasla, klucze (ciagi hex i base64), adresy e-mail
// gwiazdkami; 2 = jak 1 + nazwy domen (np. serwer poczty, sysloga, MQTT). Sam adres wysylki maila i ustawienia sie nie zmieniaja.
static bool prDomenaKon(const char* p, size_t n) {       // koncowka domeny z listy (bez plikow typu .proto/.bin/.yaml)
  static const char* const T[] = {"pl", "com", "net", "org", "eu", "de", "uk", "io", "info", "biz", "app", "dev", "cloud", "online", "me", "local", "lan", "home"};
  for (const char* t : T) if (strlen(t) == n && !strncasecmp(p, t, n)) return true;
  return false;
}
static void maskPryw(char* l) {
  uint8_t lv = cfg.pryw; if (!lv) return;
  for (char* p = l; *p; p++) {                        // e-mail: *******@******.**
    if (*p != '@' || p == l) continue;
    char* a = p; while (a > l && (isalnum((unsigned char)a[-1]) || strchr("._%+-", a[-1]))) a--;
    char* b = p + 1; while (isalnum((unsigned char)*b) || *b == '.' || *b == '-') b++;
    if (a == p || !memchr(p + 1, '.', b - p - 1)) continue;
    for (char* r = a; r < b; r++) if (*r != '@' && *r != '.') *r = '*';
    p = b - 1;
  }
  bool publ = strstr(l, "Pubkey") || strstr(l, "public key") || strstr(l, "Public key") ||
              strstr(l, "hash") || strstr(l, "OTA_PROC: CMD") || strstr(l, "md5") || strstr(l, "MD5") || strstr(l, "SHA");   // od 1.02.y: sumy kontrolne firmware nie sa tajne (diagnostyka OTA)   // od 1.02.u: klucz publiczny jest jawny - bez maskowania
  for (char* p = l; *p && !publ; ) {                   // klucze: 16+ bajtow hex rozdzielonych spacja ("4d 33 af ...") albo ciag base64 40+ znakow
    char* q = p; int bajty = 0;
    while (isxdigit((unsigned char)q[0]) && isxdigit((unsigned char)q[1]) && (q[2] == ' ' || q[2] == 0 || q[2] == '\n')) { bajty++; q += q[2] == ' ' ? 3 : 2; }
    if (bajty >= 16) { for (char* r = p; r < q; r++) if (*r != ' ' && *r != '\n') *r = '*'; p = q; continue; }
    q = p; while (isalnum((unsigned char)*q) || *q == '+' || *q == '/' || *q == '=') q++;
    if (q - p >= 40) { bool cyf = false, lit = false; for (char* r = p; r < q; r++) { if (isdigit((unsigned char)*r)) cyf = true; else if (isalpha((unsigned char)*r)) lit = true; }
      if (cyf && lit) for (char* r = p; r < q; r++) *r = '*'; }
    p = q > p ? q : p + 1;
  }
  if (strstr(l, "assword") || strstr(l, "haslo=") || strstr(l, "pass=") || strstr(l, " psk=") || strstr(l, "fixed_pin")) {   // wartosc po "=" / ":" w takich liniach
    auto przed = [&](const char* p, const char* w) { size_t k = strlen(w); const char* a = p - (p - l > 10 ? 10 : p - l);
      for (const char* q = a; q + k <= p; q++) if (!strncasecmp(q, w, k)) return true; return false; };   // slowo tuz przed "=" / ":"
    for (char* p = l; *p; p++) if ((*p == '=' || *p == ':') && (przed(p, "ass") || przed(p, "psk") || przed(p, "pin") || przed(p, "haslo")))
      for (char* r = p + 1 + (p[1] == ' '); *r && *r != ' ' && *r != ',' && *r != '\n'; r++) *r = '*';
  }
  for (char* p = strstr(l, "://"); p; p = strstr(p + 3, "://"))   // od 1.04.h: host w adresie URL (np. ADRES_URL - skad Pico pobiera firmware) juz od poziomu 1
    for (char* r = p + 3; *r && *r != '/' && *r != ':' && *r != ' ' && *r != '\n' && *r != '\r'; r++) if (*r != '.') *r = '*';
  if (lv < 2) return;
  static const char* const SS[] = {"ssid=", "ssid: ", "SSID: ", "SSID ", "access point ", "siec Wi-Fi "};   // od 1.02.u: nazwa sieci Wi-Fi
  for (const char* k : SS) for (char* p = strstr(l, k); p; p = strstr(p + 1, k)) {
    char* r = p + strlen(k); if (*r == '\'' || *r == '"') r++;
    for (; *r && *r != ' ' && *r != ',' && *r != '\'' && *r != '"' && *r != ')' && *r != '\n' && *r != '\r'; r++) *r = '*';
  }
  for (char* p = l; *p; ) {                           // domeny: slowo.slowo(.slowo).tld z listy
    char* a = p; if (!(isalnum((unsigned char)*a)) || (a > l && (isalnum((unsigned char)a[-1]) || a[-1] == '-' || a[-1] == '.'))) { p++; continue; }
    char* b = a; int kropki = 0; char* ost = nullptr;
    while (isalnum((unsigned char)*b) || *b == '-' || (*b == '.' && isalnum((unsigned char)b[1]))) { if (*b == '.') { kropki++; ost = b + 1; } b++; }
    if (kropki && ost && prDomenaKon(ost, b - ost) && !isdigit((unsigned char)*a)) for (char* r = a; r < b; r++) if (*r != '.') *r = '*';
    p = b > p ? b : p + 1;
  }
}

void logText(const char* s) {
  static char pmB[2][640];                            // od 1.02.t: kopia do maskowania (tryb prywatnosci) - osobna dla kazdego rdzenia, nie na stosie
  char* pm = pmB[get_core_num() & 1];
  if (cfg.pryw && strlen(s) < sizeof(pmB[0])) { strcpy(pm, s); maskPryw(pm); s = pm; }
  size_t n = strlen(s);
  logAppend(s, n);
  char now[24]; nowStr(now, sizeof(now));
  if (!logLock()) return;
  char ts[48];
  int tn = snprintf(ts, sizeof(ts), "[%s | %lus] ", now, (unsigned long)(millis() / 1000));
  for (int k = 0; k < tn; k++) { plogBuf[plogHead++] = ts[k]; plogTotal++; if (plogHead >= PLOG_SIZE) { plogHead = 0; plogWrapped = true; } }
  for (size_t i = 0; i < n; i++) {
    if (s[i] == '\n' && i == 0) continue;                  // pomiń pusty wiersz na początku
    plogBuf[plogHead++] = s[i]; plogTotal++;
    if (plogHead >= PLOG_SIZE) { plogHead = 0; plogWrapped = true; }
  }
  mutex_exit(&logMtx);
}
void logf(const char* fmt, ...) {
  char m[320];
  va_list ap; va_start(ap, fmt); int n = vsnprintf(m, sizeof(m), fmt, ap); va_end(ap);
  if (n >= (int)sizeof(m) && fmt[strlen(fmt) - 1] == '\n') { m[sizeof(m) - 2] = '\n'; m[sizeof(m) - 1] = 0; }   // obciete - zachowaj koniec linii
  logText(m);
}
void fwSet(int pct, const char* fmt, ...) {
  char m[200];
  va_list ap; va_start(ap, fmt); vsnprintf(m, sizeof(m), fmt, ap); va_end(ap);
  strncpy(fwMsg, m, sizeof(fwMsg) - 1);
  __dmb();                                             // od 0.97.t: rdzen 0 nie zobaczy nowego procentu ze starym tekstem
  fwPct = pct;
  logf("[FLASH] %s\n", m);
}

// =========================================================================
// DTR/RTS
// =========================================================================
static volatile uint8_t cdcIdx = 0xFF;
static const Step SEQ_RESET[] = { {0x02, 200}, {0x00, 0} };
static const Step SEQ_BOOT[]  = { {0x00, 100}, {0x01, 100}, {0x03, 0}, {0x02, 100}, {0x00, 0} };
static const Step* seq = nullptr;
static uint8_t seqLen = 0, seqPos = 0;
static volatile bool xferBusy = false;
static uint32_t nextAt = 0, sentAt = 0;

void xferDone(tuh_xfer_t* xfer) { (void)xfer; xferBusy = false; }

void startSeq(const Step* s, uint8_t n, const char* name) {
  if (cdcIdx == 0xFF) { logText("\n[PICO] Brak ESP32-S3 - polecenie pominiete\n"); return; }
  seq = s; seqLen = n; seqPos = 0; nextAt = millis(); xferBusy = false;
  logf("\n[PICO] Start sekwencji: %s\n", name);
}

void runSeq() {
  if (!seq) return;
  if (xferBusy) {
    if (millis() - sentAt > 1000) { xferBusy = false; logText("[PICO] Brak potwierdzenia polecenia\n"); }
    return;
  }
  if ((int32_t)(millis() - nextAt) < 0) return;
  if (seqPos >= seqLen || cdcIdx == 0xFF) { seq = nullptr; logText("[PICO] Sekwencja zakonczona\n"); return; }
  const Step& st = seq[seqPos++];
  xferBusy = true; sentAt = millis();
  if (!tuh_cdc_set_control_line_state(cdcIdx, st.lines, xferDone, 0)) {
    xferBusy = false; logText("[PICO] Nie udalo sie wyslac polecenia\n");
  }
  nextAt = millis() + st.delayAfter;
}

// =========================================================================
// Callbacki TinyUSB (bez blokujacych operacji i logowania z poziomu IRQ)
// =========================================================================
static volatile uint8_t usbEvFlag = 0;   // bit 0: cdc mount, bit 1: cdc umount; od 1.03.c bit 4: port programowy otwarty (DTR), bit 5: otwarcie nieudane
static volatile uint16_t usbLastVid = 0, usbLastPid = 0;

// Od 1.02.y: przelaczenie wezla z programowym USB w tryb programowania - polecenia wysylane juz w chwili zgloszenia sie
// wezla (callback montowania), bo firmware w petli restartow moze przestac odpowiadac po ulamku sekundy. Tylko gdy
// uzbrojone przez progUsbDoRom() (przycisk "Bootloader wezla" / wgrywanie) - nigdy w zwyklej pracy.
static volatile bool progUsbUzbr = false, progUsbWym = false;   // od 1.03.c wym: przelaczanie takze portu wygladajacego na sprzetowy (metoda zapasowa)
static volatile uint8_t progUsbKrok = 0, progUsbIdx = 0xFF, progUsbWyn = 0;   // wyn: bit 0 = 1200 bd, bity 1-5 = kroki linii
static volatile uint32_t progUsbMs = 0;
static const uint8_t PROG_LINIE[5] = { 0x00, 0x02, 0x03, 0x01, 0x00 };          // (DTR,RTS): (0,0) (0,1) (1,1) (1,0) (0,0)
static void progUsbCb(tuh_xfer_t* x) {
  if (x->result == XFER_RESULT_SUCCESS) progUsbWyn |= (uint8_t)(1u << progUsbKrok);
  uint8_t k = ++progUsbKrok;
  if (k <= 5 && progUsbIdx != 0xFF) tuh_cdc_set_control_line_state(progUsbIdx, PROG_LINIE[k - 1], progUsbCb, 0);
  else if (k == 6 && progUsbIdx != 0xFF) { static const uint8_t zero = 0; tuh_cdc_write(progUsbIdx, &zero, 1); tuh_cdc_write_flush(progUsbIdx); }   // na zapas: jeden bajt po 1200 bd (niektore sterowniki CDC)
}

static void dtrCb(tuh_xfer_t* x) { if (x->result != XFER_RESULT_SUCCESS) usbEvFlag |= 32; }

extern "C" {
void tuh_mount_cb(uint8_t daddr) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(daddr, &vid, &pid);
  usbLastVid = vid; usbLastPid = pid;
  if (!(vid == 0x303A && pid == 0x1001)) usbOtg1001 = false;
  usbEvFlag |= 4;
}
void tuh_umount_cb(uint8_t daddr) {
  (void)daddr;
  usbEvFlag |= 8;
}
void tuh_cdc_mount_cb(uint8_t idx) {
  SerialHost.mount(idx);
  tuh_itf_info_t inf; uint16_t v = 0, pr = 0;
  bool jest = tuh_cdc_itf_get_info(idx, &inf) && tuh_vid_pid_get(inf.daddr, &v, &pr);
  if (!progUsbUzbr && jest && usbProg(v, pr))         // od 1.03.c: port programowy wysyla dane tylko przy DTR=1 (jak po otwarciu w terminalu).
    usbEvFlag |= tuh_cdc_set_control_line_state(idx, 0x01, dtrCb, 0) ? 16 : 32;   // Jedno polecenie DTR=1 RTS=0 - RTS nieruszany (sekwencja Arduino)
  if (progUsbUzbr) {                                   // od 1.02.y: od razu 1200 bd + sekwencja Arduino (lancuch w progUsbCb)
    if (jest && (usbProg(v, pr) || progUsbWym)) {
      progUsbIdx = idx; progUsbKrok = 0; progUsbWyn = 0; progUsbMs = millis() | 1;
      if (!tuh_cdc_set_baudrate(idx, 1200, progUsbCb, 0)) progUsbIdx = 0xFF;
    }
  }
  cdcIdx = idx;
  heltecMounted = true;
  usbEvFlag |= 1;
}
void tuh_cdc_umount_cb(uint8_t idx) {
  SerialHost.umount(idx);
  if (idx == cdcIdx) cdcIdx = 0xFF;
  if (idx == progUsbIdx) progUsbIdx = 0xFF;            // od 1.02.y
  seq = nullptr; xferBusy = false;
  heltecMounted = false;
  if (brActive) { brActive = false; brWezRst = true; }
  usbEvFlag |= 2;
}
bool hcd_port_connect_status(uint8_t rhport);
}


// Czy na linii USB jest fizycznie urzadzenie (podciagniete D+/D-), niezaleznie od logow i enumeracji.
// Rejestr SIE_STATUS.SPEED w trybie host: 0 = brak urzadzenia, 1 = LS, 2 = FS.
bool usbDevicePresent() { return (usb_hw->sie_status & USB_SIE_STATUS_SPEED_BITS) != 0; }
bool restartUsbHost(bool force = false);
static bool wezelOkJest = false;
static bool mailOnJest = false;                     // w ustawieniach byl wpis mail_on (migracja: wlaczony, gdy jest serwer)                    // w ustawieniach byl wpis wezel_ok (migracja)
static bool picoUpdBoot = false;                        // start zaraz po aktualizacji programu Pico
#define USBFIX_PATH "/usbfix.once"
#define NODE_RST_PATH "/node_rst.pend"                 // po aktualizacji Pico: reset wezla jeszcze nie zrobiony

// Od 0.97.i: wyciek spinlockow TinyUSB. tuh_rhport_init zajmuje 3 (critical_section_init), tuh_deinit zwalnia tylko 2
// (blokada _usbh_spin zostaje zajeta) -> kazdy restart hosta USB = -1 spinlock. Do zajecia jest ich tylko 8, wiec po ok.
// 5 restartach w jednej sesji Pico panic "No spinlocks are available" na rdzeniu 1 (H11, pierwszy start wezla po wgraniu).
// Naprawa: zapamietac spinlocki zajete przez start hosta i po tuh_deinit zwolnic te, ktore nadal sa zajete (stara blokada
// nieuzywana - nowy start hosta zajmuje swoja).
static uint32_t usbSpinMaska = 0;
static uint32_t spinZajete() {
  uint32_t m = 0;
  for (uint i = PICO_SPINLOCK_ID_CLAIM_FREE_FIRST; i <= PICO_SPINLOCK_ID_CLAIM_FREE_LAST; i++) if (spin_lock_is_claimed(i)) m |= 1u << i;
  return m;
}
static int spinWolne() {
  int n = 0; uint32_t m = spinZajete();
  for (uint i = PICO_SPINLOCK_ID_CLAIM_FREE_FIRST; i <= PICO_SPINLOCK_ID_CLAIM_FREE_LAST; i++) if (!(m & (1u << i))) n++;
  return n;
}
static void usbSpinZwolnij() {                          // wolac PO tuh_deinit
  uint32_t m = usbSpinMaska & spinZajete();
  for (uint i = 0; i < 32; i++) if (m & (1u << i)) spin_lock_unclaim(i);
  usbSpinMaska = 0;
}
static uint32_t usbSpinPrzed = 0;
static void usbSpinStart() { usbSpinPrzed = spinZajete(); }                         // tuz przed tusb_init / USBHost.begin
static void usbSpinKoniec() { usbSpinMaska = spinZajete() & ~usbSpinPrzed; }        // tuz po

// Restart hosta USB tylko gdy jest urzadzenie: wielokrotne restarty przy pustej linii zawieszaly
// TinyUSB (rdzen 1 stawal, watchdog restartowal Pico) - sprawdzone w testach 0.26.
bool restartUsbHost(bool force) {
  if (!usbDevicePresent() && !force) {
    logText("[PICO] #P001\n");
    return false;
  }
  logText(force && !usbDevicePresent() ? "\n[PICO] Restart hosta USB (wymuszony przyciskiem, linia pusta)...\n" : "\n[PICO] Restart hosta USB...\n");
  if (c1StartMs && millis() - c1StartMs < 20000) {     // rdzen 1 dopiero co uruchomiony od nowa (host USB swiezy) - bez kolejnego restartu
    logText("[PICO] #P002\n");
    return false;
  }
  usbRestMs = millis() | 1;
  crumb(CR_USB_DEINIT);
  irq_set_enabled(USBCTRL_IRQ, false);                 // bez przerwan USB w trakcie zatrzymania hosta
  tuh_deinit(0);
  usbSpinZwolnij();
  cdcIdx = 0xFF; heltecMounted = false;
  usb_hw->main_ctrl = 0;                               // kontroler USB od zera - bez zaleglych przerwan z poprzedniej sesji
  reset_block(RESETS_RESET_USBCTRL_BITS);              // (bez tego tusb_init potrafil zawiesic rdzen 1 przy wezle w trakcie startu)
  delayMicroseconds(50);
  unreset_block_wait(RESETS_RESET_USBCTRL_BITS);
  delay(200);
  tusb_rhport_init_t rh = {};
  rh.role  = TUSB_ROLE_HOST;
  rh.speed = TUSB_SPEED_AUTO;
  crumb(CR_USB_INIT);
  usbSpinStart();
  tusb_init(0, &rh);
  usbSpinKoniec();
  logf("[PICO] #P003 %d\n", spinWolne());
  return true;
}

// =========================================================================
// Narzędzia blokujące dla rdzenia 1 (czekając, cały czas obsługują USB)
// =========================================================================
void usbWait(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { core1Beat = millis(); USBHost.task(); }
}

bool setLinesBlocking(uint8_t lines) {
  if (cdcIdx == 0xFF) return false;
  xferBusy = true;
  if (!tuh_cdc_set_control_line_state(cdcIdx, lines, xferDone, 0)) { xferBusy = false; return false; }
  uint32_t t0 = millis();
  while (xferBusy && millis() - t0 < 500) { core1Beat = millis(); USBHost.task(); }
  return !xferBusy;
}

bool runSeqBlocking(const Step* s, uint8_t n) {
  if (s == SEQ_RESET) { logNodeNum = 0; nodeBootSeen = false; }                 // przed resetem: "Use nodenum" z nowego startu moze przyjsc juz w trakcie czekania
  for (uint8_t i = 0; i < n; i++) {
    if (!setLinesBlocking(s[i].lines)) return false;
    usbWait(s[i].delayAfter);
  }
  return true;
}

static void sondaCisza();
// Od 1.03.c: cichy port 303A:1001 - moze to firmware OTG z domyslnym ID (dane tylko przy DTR=1). Na 3 s DTR=1 (bez RTS - bez resetu);
// dane = port programowy (DTR zostaje), cisza = DTR z powrotem 0 (na porcie sprzetowym DTR przy resecie wlacza tryb programowania).
static bool sondaDtr() {                               // rdzen 1
  if (cdcIdx == 0xFF || !(usbLastVid == 0x303A && usbLastPid == 0x1001) || usbOtg1001) return false;
  logText("[PICO] #P004\n");
  setLinesBlocking(0x01); usbWait(3000);
  if (cdcIdx != 0xFF && SerialHost.available() > 0) {
    usbOtg1001 = true;
    logText("[PICO] #P005\n");
    return true;
  }
  setLinesBlocking(0x00); logText("[PICO] Otwarcie portu bez skutku\n");
  return false;
}
void drainUsb() {
  uint8_t b;
  if (cdcIdx == 0xFF) return;                          // od 1.02.j: bez wezla - available() na nieprawidlowym indeksie (TU_ASSERT)
  while (SerialHost.available() > 0) SerialHost.read(&b, 1);
}

// =========================================================================
// Protokół bootloadera ESP32 (SLIP + komendy, jak esptool, tryb ROM)
// =========================================================================
enum : uint8_t {
  ESP_FLASH_BEGIN = 0x02, ESP_FLASH_END = 0x04, ESP_SYNC = 0x08, ESP_WRITE_REG = 0x09, ESP_READ_REG = 0x0A,
  ESP_SPI_SET_PARAMS = 0x0B, ESP_SPI_ATTACH = 0x0D,
  ESP_DEFL_BEGIN = 0x10, ESP_DEFL_DATA = 0x11, ESP_DEFL_END = 0x12, ESP_MD5 = 0x13
};
static const uint32_t ESP_BLOCK = 0x400;   // rozmiar bloku zapisu w trybie ROM

static inline void put32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

bool usbWriteAll(const uint8_t* d, size_t len) {
  if (d == API_DISC) apiStala = false;                // rozlaczenie konczy stala sesje (wroci ja apiStalaService)
  // od 1.02.t: w czasie OTA z aplikacji (Wi-Fi/BLE) nic nie wysylamy do wezla - program OTA nie odbiera z USB, zalegly zapis
  // wisial w kontrolerze USB i przy restarcie wezla po "OTA Success" konczyl sie HardFaultem w przerwaniu USB (hcd_rp2040, epx_switch_ep)
  if (otaUsbTrwa() && fwState != 1) return false;
  uint32_t t0 = millis();
  while (len) {
    if (cdcIdx == 0xFF || millis() - t0 > 3000) return false;   // jak w 0.55 (sprawdzone przy flashowaniu wezla)
    uint32_t w = tuh_cdc_write(cdcIdx, d, len);
    d += w; len -= w;
    tuh_cdc_write_flush(cdcIdx);
    core1Beat = millis();
    USBHost.task();
  }
  return true;
}

bool espSend(uint8_t cmd, const uint8_t* data, uint16_t len, uint32_t chk) {
  static uint8_t out[2 * (8 + 16 + ESP_BLOCK) + 4];
  uint8_t hdr[8] = { 0x00, cmd, (uint8_t)(len & 0xFF), (uint8_t)(len >> 8) };
  put32(hdr + 4, chk);
  size_t o = 0;
  out[o++] = 0xC0;
  auto put = [&](uint8_t b) {
    if (b == 0xC0)      { out[o++] = 0xDB; out[o++] = 0xDC; }
    else if (b == 0xDB) { out[o++] = 0xDB; out[o++] = 0xDD; }
    else                  out[o++] = b;
  };
  for (int i = 0; i < 8; i++) put(hdr[i]);
  for (uint16_t i = 0; i < len; i++) put(data[i]);
  out[o++] = 0xC0;
  return usbWriteAll(out, o);
}

// Parser odpowiedzi SLIP
static uint8_t rxFrame[256];
static size_t  rxLen = 0;
static bool    rxIn = false, rxEsc = false;
void espParserReset() { rxLen = 0; rxIn = false; rxEsc = false; }

// Zwraca: 1 = OK, 0 = brak odpowiedzi (timeout), -1 = bootloader zgłosił błąd
int espRecv(uint8_t cmd, uint32_t timeoutMs, uint32_t* value, uint8_t* dataOut, size_t* dataLen) {
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    core1Beat = millis();
    USBHost.task();
    if (cdcIdx == 0xFF) return 0;
    uint8_t b;
    while (SerialHost.available() > 0 && SerialHost.read(&b, 1) == 1) {
      if (b == 0xC0) {
        if (rxIn && rxLen >= 8 && rxFrame[0] == 0x01 && rxFrame[1] == cmd) {
          uint16_t size = rxFrame[2] | (rxFrame[3] << 8);
          if (size + 8 > rxLen) size = rxLen - 8;
          const uint8_t* d = rxFrame + 8;
          size_t sb = (size >= 4) ? 4 : 2;                     // bajty statusu na końcu danych
          size_t pos = (size >= sb) ? size - sb : 0;
          uint8_t status = d[pos], err = d[pos + 1];
          if (value) *value = rxFrame[4] | (rxFrame[5] << 8) | (rxFrame[6] << 16) | ((uint32_t)rxFrame[7] << 24);
          if (dataOut && dataLen) { size_t n = pos < *dataLen ? pos : *dataLen; memcpy(dataOut, d, n); *dataLen = n; }
          rxIn = true; rxLen = 0; rxEsc = false;
          if (status != 0) { logf("[ESP] Komenda 0x%02X: blad 0x%02X\n", cmd, err); return -1; }
          return 1;
        }
        rxIn = true; rxLen = 0; rxEsc = false;
        continue;
      }
      if (!rxIn) continue;
      if (rxEsc) { b = (b == 0xDC) ? 0xC0 : (b == 0xDD) ? 0xDB : b; rxEsc = false; }
      else if (b == 0xDB) { rxEsc = true; continue; }
      if (rxLen < sizeof(rxFrame)) rxFrame[rxLen++] = b;
    }
  }
  return 0;
}

int espCmd(uint8_t cmd, const uint8_t* data, uint16_t len, uint32_t chk, uint32_t timeoutMs,
           uint32_t* value = nullptr, uint8_t* dataOut = nullptr, size_t* dataLen = nullptr) {
  if (!espSend(cmd, data, len, chk)) return 0;
  return espRecv(cmd, timeoutMs, value, dataOut, dataLen);
}

bool espReadReg(uint32_t addr, uint32_t* val) {
  uint8_t d[4]; put32(d, addr);
  return espCmd(ESP_READ_REG, d, 4, 0, 1000, val) == 1;
}

bool espWriteReg(uint32_t addr, uint32_t val) {
  uint8_t d[16]; put32(d, addr); put32(d + 4, val); put32(d + 8, 0xFFFFFFFF); put32(d + 12, 0);
  return espCmd(ESP_WRITE_REG, d, 16, 0, 1000) == 1;
}
// ESP32-S3 przez USB-Serial/JTAG: watchdogi RTC (RWDT) i SWD nie sa kasowane przy wejsciu w bootloader.
// Gdy wezel nie ma dzialajacego programu (bootloader 2. stopnia uzbroil RWDT i wpadl w petle restartow),
// RWDT resetuje uklad po ~9 s flashowania. Jak esptool: wylacz RWDT, SWD na automatyczne karmienie.
void espWylaczWatchdogi() {
  const uint32_t B = 0x60008000;                    // RTC_CNTL (ESP32-S3)
  bool ok = espWriteReg(B + 0xB0, 0x50D83AA1) && espWriteReg(B + 0x98, 0) && espWriteReg(B + 0xB0, 0);
  uint32_t swd = 0;
  ok = ok && espWriteReg(B + 0xB8, 0x8F1D312A) && espReadReg(B + 0xB4, &swd) && espWriteReg(B + 0xB4, swd | (1UL << 31)) && espWriteReg(B + 0xB8, 0);
  logText(ok ? "[ESP] Watchdogi RTC ESP32-S3 wylaczone na czas flashowania\n" : "[ESP] UWAGA: nie udalo sie wylaczyc watchdogow RTC ESP32-S3\n");
}
// Od 1.02.z: firmware z TinyUSB (arduino-esp32) wchodzi w tryb programowania po 1200 bd, ustawiajac flage FORCE_DOWNLOAD_BOOT
// (RTC_CNTL_OPTION1, bit 0). Flaga przetrwa reset RTS - wezel wraca do "waiting for download" az do odlaczenia zasilania.
// Jak esptool (hard_reset, arduino-esp32 #6762): przed resetem kasujemy ja (zapis z maska). Wywolywac tylko po SYNC.
void espZwolnijStartProg() {
  const uint32_t OPT1 = 0x6000812C;
  uint32_t v = 0;
  if (!espReadReg(OPT1, &v)) { logText("[ESP] UWAGA: odczyt flagi startu do bootloadera nieudany\n"); return; }
  if (!(v & 1)) return;
  uint8_t d[16]; put32(d, OPT1); put32(d + 4, 0); put32(d + 8, 1); put32(d + 12, 0);
  bool ok = espCmd(ESP_WRITE_REG, d, 16, 0, 1000) == 1;
  logText(ok ? "[ESP] Skasowana flaga startu do bootloadera (po 1200 bd) - wezel wystartuje z programu\n"
             : "[ESP] UWAGA: nie skasowano flagi startu do bootloadera - wezel zostanie w trybie programowania do odlaczenia zasilania\n");
}

// Od 1.02.y: wezel z programowym portem USB (firmware z TinyUSB, np. Seeed 2886:0059 zamiast sprzetowego 303A:1001).
// Sekwencja DTR/RTS sprzetowego portu tu nie dziala - linie obsluguje sam firmware (arduino-esp32 USBCDC): restart do trybu
// programowania po ustawieniu 1200 bd albo po sekwencji (DTR,RTS) = (0,1) -> (1,1) -> (1,0) -> (0,0). Dziala tylko, gdy firmware
// zyje (np. w petli restartow - kilka s na obrot), wiec kilka prob, kazda zaraz po pojawieniu sie wezla na USB.
static const Step SEQ_ARD[] = { {0x00, 40}, {0x02, 40}, {0x03, 40}, {0x01, 40}, {0x00, 0} };
static const Step SEQ_KLAS[] = { {0x02, 100}, {0x01, 50}, {0x00, 0} };   // od 1.03.c: mostek USB-UART z auto-resetem (esptool ClassicReset)
static bool progUsbDoRomI(int proby);
static bool progUsbDoRom(int proby) {
  rstWezlaMs = millis() | 1;                           // od 1.03.b: przelaczanie to planowane znikniecie z USB (nie "znika 3 razy", nie petla)
  progUsbUzbr = true; progUsbMs = 0;
  bool ok = progUsbDoRomI(proby);
  progUsbUzbr = false;
  return ok;
}
static bool progUsbDoRomI(int proby) {
  for (int pr = 1; pr <= proby; pr++) {
    uint32_t t0 = millis();
    while (cdcIdx == 0xFF && millis() - t0 < 15000) usbWait(20);
    if (progUsbMs) {                                    // proba wyslana juz przy zgloszeniu wezla (callback montowania)
      usbWait(200);
      logf("[ESP] #E001 %s|%d\n", (progUsbWyn & 1) ? "potwierdzone" : "bez potwierdzenia",
           __builtin_popcount(progUsbWyn >> 1));
      progUsbMs = 0;
    }
    if (cdcIdx == 0xFF) { logf("[ESP] #E002 %d|%d\n", pr, proby); continue; }
    if (!progUsbWym && !usbProg(usbLastVid, usbLastPid)) { logf("[ESP] #E003 %04X|%04X\n", usbLastVid, usbLastPid); return true; }
    usbWait(150);
    logf("[ESP] #E004 %04X|%04X|%d|%d\n", usbLastVid, usbLastPid, pr, proby);
    bool ok1 = false;
    if (cdcIdx != 0xFF) {
      xferBusy = true;
      if (tuh_cdc_set_baudrate(cdcIdx, 1200, xferDone, 0)) { uint32_t t1 = millis(); while (xferBusy && millis() - t1 < 500) usbWait(5); ok1 = !xferBusy; }
      xferBusy = false;
    }
    usbWait(100);
    bool ok2 = cdcIdx != 0xFF && runSeqBlocking(SEQ_ARD, 5);
    logf("[ESP] #E005 %s|%s\n", ok1 ? "potwierdzone" : "bez potwierdzenia", ok2 ? "potwierdzona" : "bez potwierdzenia");
    t0 = millis(); bool znikl = cdcIdx == 0xFF;
    while (millis() - t0 < 8000) { usbWait(20); if (cdcIdx == 0xFF) znikl = true; else if (znikl) break; }
    if (cdcIdx != 0xFF && znikl) usbWait(300);
    if (cdcIdx != 0xFF && (progUsbWym ? znikl : !usbProg(usbLastVid, usbLastPid))) { logf("[ESP] #E006 %04X|%04X\n", usbLastVid, usbLastPid); return true; }
  }
  logText("[ESP] #E007\n");
  return false;
}

// Wejście w bootloader + SYNC. Od 1.03.c lancuch prob: metoda wg ID portu, a bez SYNC druga metoda (ID nie zawsze mowi prawde:
// firmware OTG bywa 303A:1001 jak port sprzetowy, nieznany mostek wyglada na port programowy). Zla metoda jest nieszkodliwa.
static bool espSync() {
  usbWait(300);
  drainUsb();
  uint8_t sync[36] = { 0x07, 0x07, 0x12, 0x20 };
  memset(sync + 4, 0x55, 32);
  for (int i = 1; i <= 10; i++) {
    if (cdcIdx == 0xFF) usbWait(500);
    logf("[ESP] SYNC proba %d...\n", i);
    if (espCmd(ESP_SYNC, sync, sizeof(sync), 0, 300) == 1) {
      usbWait(100);
      drainUsb();
      espParserReset();
      logText("[ESP] SYNC OK\n");
      espWylaczWatchdogi();
      return true;
    }
  }
  return false;
}
bool espEnterAndSync() {
  espParserReset();
  if (cdcIdx == 0xFF) return false;
  static const char* const MET[3] = { "sprzetowa DTR/RTS (USB-JTAG)", "programowa (1200 bd + sekwencja Arduino)", "klasyczna DTR/RTS (mostek z auto-resetem)" };
  uint16_t v = usbLastVid, p = usbLastPid;
  bool most = usbMostek(v), prog = usbProg(v, p), id1001 = v == 0x303A && p == 0x1001;
  const uint8_t m[2] = { (uint8_t)(most ? 2 : prog ? 1 : 0), (uint8_t)(most ? 0 : prog ? 2 : 1) };
  for (int i = 0; i < 2; i++) {
    if (i) { logf("[ESP] Brak SYNC - druga metoda: %s\n", MET[m[i]]); uint32_t t0 = millis(); while (cdcIdx == 0xFF && millis() - t0 < 10000) usbWait(20); }
    if (cdcIdx == 0xFF) break;
    espParserReset();
    bool ok;
    if (m[i] == 1) {
      progUsbWym = id1001; usbOtg1001 = false;          // port 303A:1001: po 1200 bd wraca z tym samym ID (ROM) - liczy sie zniknieciem
      ok = progUsbDoRom(i ? 2 : 8); progUsbWym = false;
      if (ok && usbLastPid != 0x1001) logText("[ESP] #E008\n");
      else if (ok) ok = runSeqBlocking(SEQ_BOOT, 5);
    } else ok = m[i] == 2 ? runSeqBlocking(SEQ_KLAS, 3) : runSeqBlocking(SEQ_BOOT, 5);
    if (ok && espSync()) {
      if (i && m[i] == 1 && id1001) logText("[ESP] #E009\n");
      else if (i) logf("[ESP] Port %04X:%04X: zadzialala metoda %s\n", v, p, MET[m[i]]);
      return true;
    }
  }
  logf("[ESP] BLAD: brak odpowiedzi na SYNC (%s). %s\n", "obie metody",
       most ? "Mostek bez linii reset/BOOT (sam TX/RX) albo wezel bez zasilania - przytrzymaj BOOT i podlacz zasilanie"
            : "Przytrzymaj BOOT na wezle i podlacz zasilanie");
  return false;
}

FS& fsP(const char* p); String infoLine(const String& all, const char* prefix);
// Od 1.03.e: polozenie NVS z tablicy partycji pakietu (linia "partycje: nvs 0x9000 0x5000; ...") i rozmiar flasha z naglowka.
static bool partGdzie(const char* nazwa, uint32_t& off, uint32_t& len, uint32_t& fsz, String& err) {   // od 1.06.c: dowolna partycja (nvs, otadata)
  String pp = infoLine(readFileStr(PKG_INFO_PATH), "partycje:"), wz = String(nazwa) + " 0x";
  int i = pp.indexOf(wz);
  if (i < 0) { err = "brak tablicy partycji w pakiecie (potrzebny pakiet ze skryptu 0.66+)"; return false; }
  char* e; off = strtoul(pp.c_str() + i + wz.length() - 2, &e, 16); len = strtoul(e, nullptr, 16);
  File f = fsP(PKG_PATH).open(PKG_PATH, "r"); PkgHdr h; bool ok = f && f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && !memcmp(h.magic, "MTPK", 4);
  if (f) f.close();
  fsz = ok ? h.flashSize : 0;
  if (!ok || !fsz || !len || len > 0x40000 || off < 0x8000 || off + len > fsz) { err = String("niepoprawne polozenie ") + nazwa + " w pakiecie"; return false; }
  return true;
}
static bool nvsGdzie(uint32_t& off, uint32_t& len, uint32_t& fsz, String& err) { return partGdzie("nvs", off, len, fsz, err); }
static bool nvsKasujRom(uint32_t off, uint32_t len, uint32_t fsz) {   // rdzen 1, wezel w trybie programowania (po SYNC)
  uint8_t p[24] = {0};
  if (espCmd(ESP_SPI_ATTACH, p, 8, 0, 3000) != 1) return false;
  put32(p, 0); put32(p + 4, fsz); put32(p + 8, 0x10000); put32(p + 12, 0x1000); put32(p + 16, 0x100); put32(p + 20, 0xFFFF);
  if (espCmd(ESP_SPI_SET_PARAMS, p, 24, 0, 3000) != 1) return false;
  put32(p, len); put32(p + 4, 0); put32(p + 8, ESP_BLOCK); put32(p + 12, off); put32(p + 16, 0);   // ROM kasuje obszar przy FLASH_BEGIN
  bool ok = espCmd(ESP_FLASH_BEGIN, p, 20, 0, 10000) == 1;
  logf("[ESP] Kasowanie NVS wezla 0x%06lX-0x%06lX: %s\n", (unsigned long)off, (unsigned long)(off + len), ok ? "OK - parowania BT, certyfikat HTTPS i licznik restartow wezel utworzy od nowa (konfiguracja zostaje)" : "BLAD");
  return ok;
}
static void nvsKasujTeraz() {                          // rdzen 1 (reqCmd 11): samo kasowanie, bez wgrywania
  uint32_t off, len, fsz; String err;
  if (!nvsGdzie(off, len, fsz, err)) { logf("[PICO] Kasowanie NVS odrzucone: %s\n", err.c_str()); nvsWynik = -1; return; }
  logText("\n[PICO] ===== KASOWANIE NVS WEZLA =====\n");
  wlascOpMs = millis() | 1;                            // operacja wlasciciela - obrona wstrzymana 10 min
  bool ok = espEnterAndSync() && nvsKasujRom(off, len, fsz);
  espZwolnijStartProg(); nvsWynik = ok ? 1 : -1;
  wezDlMs = 0; rstWezlaMs = millis() | 1;
  runSeqBlocking(SEQ_RESET, 2);
  queueLora(String("PICO: kasowanie NVS wezla ") + (ok ? "OK - parowania BT do odnowienia" : "NIEUDANE"), 0);
  logText("[PICO] ===== KONIEC KASOWANIA NVS =====\n\n");
}

// =========================================================================
// Test bootloadera (bez zapisu)
// =========================================================================
void bootloaderTest() {
  logText("\n[PICO] ===== TEST BOOTLOADERA =====\n");
  if (cdcIdx == 0xFF) { logText("[PICO] Brak ESP32-S3\n"); return; }
  if (espEnterAndSync()) {
    uint32_t magic = 0;
    if (espReadReg(0x40001000, &magic))
      logf("[PICO] Uklad: 0x%08lX %s\n", (unsigned long)magic, magic == 0x9 ? "= ESP32-S3" : "(nieznany)");
    uint32_t mac0 = 0, mac1 = 0;
    if (espReadReg(0x60007044, &mac0) && espReadReg(0x60007048, &mac1))
      logf("[PICO] MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           (unsigned)((mac1 >> 8) & 0xFF), (unsigned)(mac1 & 0xFF),
           (unsigned)(mac0 >> 24), (unsigned)((mac0 >> 16) & 0xFF),
           (unsigned)((mac0 >> 8) & 0xFF), (unsigned)(mac0 & 0xFF));
    espZwolnijStartProg();
  }
  wezDlMs = 0;
  rstWezlaMs = millis() | 1;                           // od 1.03.b: planowane
  logText("[PICO] Restart ESP32-S3 do normalnej pracy (RTS)...\n");
  runSeqBlocking(SEQ_RESET, 2);
  logText("[PICO] ===== KONIEC TESTU =====\n\n");
}

// =========================================================================
// FLASHOWANIE pakietu z LittleFS
// =========================================================================
static uint32_t timeoutPerMb(uint32_t msPerMb, uint32_t bytes) {
  uint32_t t = (uint32_t)(((uint64_t)msPerMb * bytes) / (1024 * 1024));
  return t < 3000 ? 3000 : t;
}

static bool flWBoot = false;                         // flashowanie doszlo do wejscia w bootloader (wezel zatrzymany)
static bool flRuszony = false;                       // od 0.97.w: zaczelo sie kasowanie/zapis flasha wezla (moze zostac bez programu)
bool flashFail(const char* msg) {
  // Od 0.97.w: po rozpoczeciu kasowania/zapisu dziennik ZOSTAJE. Przy zaniku zasilania Pico (przetwornica do 1.8 V) zyje dluzej
  // niz wezel, widzi blad USB i wczesniej kasowalo dziennik - po powrocie zasilania nie bylo czego wznawiac (test 10.12).
  if (flRuszony && LittleFS.exists(ETAP_PATH))
    logText("[FLASH] Dziennik zachowany - wezel mogl zostac bez programu; po restarcie Pico (np. po zaniku zasilania) wgrywanie bedzie ponowione (najwyzej 3 razy)\n");
  else LittleFS.remove(ETAP_PATH);
  fwSet(fwPct, "BLAD: %s", msg);
  fwState = 3;
  logText(flWBoot ? "[FLASH] ESP32-S3 zostaje w trybie bootloadera - mozna ponowic flashowanie.\n"
                  : "[FLASH] Wezel nietkniety (blad przed wejsciem w bootloader) - dziala dalej na dotychczasowym firmware.\n");
  return false;
}


// =========================================================================
// Konfiguracja: ramki ToRadio z pakietu (MTCF), numer wezla podmieniany na biezacy
// =========================================================================
static bool pbVarint(const uint8_t*& p, const uint8_t* e, uint64_t& v) {
  v = 0;
  for (int s = 0; s < 64 && p < e; s += 7) { uint8_t b = *p++; v |= (uint64_t)(b & 0x7F) << s; if (!(b & 0x80)) return true; }
  return false;
}
static bool pbSkip(const uint8_t*& p, const uint8_t* e, uint8_t wt) {
  uint64_t v;
  switch (wt) {
    case 0: return pbVarint(p, e, v);
    case 1: if (e - p < 8) return false; p += 8; return true;
    case 2: if (!pbVarint(p, e, v) || v > (uint64_t)(e - p)) return false; p += v; return true;
    case 5: if (e - p < 4) return false; p += 4; return true;
    default: return false;
  }
}
// Pole tekstowe nr 'fld' z podwiadomosci [p, e)
static void pbLogString(const uint8_t* p, const uint8_t* e, uint32_t fld, const char* prefix) {
  while (p < e) {
    uint64_t t; if (!pbVarint(p, e, t)) return;
    if ((t >> 3) == fld && (t & 7) == 2) {
      uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) return;
      char m[200]; size_t n = L < sizeof(m) - 1 ? L : sizeof(m) - 1;
      memcpy(m, p, n); m[n] = 0;
      logf("%s%s\n", prefix, m);
      return;
    }
    if (!pbSkip(p, e, t & 7)) return;
  }
}
// Pole tekstowe nr 'fld' z podwiadomosci [p, e) do bufora
static void pbStr(const uint8_t* p, const uint8_t* e, uint32_t fld, char* out, size_t n);
// Od 0.97.t: napis czytany przez rdzen 0 (strona, mail) - najpierw do bufora lokalnego, do wspolnego tylko przy zmianie
// (rzadko) i jednym memcpy z bariera. Wczesniej pbStr pisal wprost do wspolnego bufora - rdzen 0 mogl trafic na pol napisu.
static void pbStrWsp(const uint8_t* p, const uint8_t* e, uint32_t fld, char* out, size_t n) {
  char t[64]; if (n > sizeof(t)) n = sizeof(t);
  memcpy(t, out, n); t[n - 1] = 0;                     // brak pola w ramce = bez zmian (jak pbStr)
  pbStr(p, e, fld, t, n);
  if (strcmp(t, out)) { memcpy(out, t, strlen(t) + 1); __dmb(); }
}
static void pbStr(const uint8_t* p, const uint8_t* e, uint32_t fld, char* out, size_t n) {
  while (p < e) {
    uint64_t t; if (!pbVarint(p, e, t)) return;
    if ((t >> 3) == fld && (t & 7) == 2) {
      uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) return;
      size_t k = L < n - 1 ? L : n - 1; memcpy(out, p, k); out[k] = 0; return;
    }
    if (!pbSkip(p, e, t & 7)) return;
  }
}
// Pole liczbowe (varint) nr 'fld' z podwiadomosci [p, e); -1 = brak
static int64_t pbU(const uint8_t* p, const uint8_t* e, uint32_t fld) {
  while (p < e) {
    uint64_t t; if (!pbVarint(p, e, t)) return -1;
    if ((t >> 3) == fld && (t & 7) == 0) { uint64_t v; return pbVarint(p, e, v) ? (int64_t)v : -1; }
    if (!pbSkip(p, e, t & 7)) return -1;
  }
  return -1;
}
// Odebrana ramka FromRadio
// Od 1.03.a: kopia ustawien wezla - w czasie zbierania (kopiaZb) ramki FromRadio config (5), moduleConfig (9), channel (10)
// i wlasny node_info (4, wlasciciel) trafiaja w calosci do chunkBuf (2 B dlugosci + ramka). Tylko rdzen 1.
static volatile bool kopiaZb = false, kopiaWymus = false; static volatile uint16_t kopiaN = 0; static volatile uint8_t kopiaIle[4] = {0, 0, 0, 0}, kopiaStan = 0;
static void kopiaDodaj(const uint8_t* d, uint16_t n) {
  const uint8_t *p = d, *e = d + n; int k = -1;
  while (p < e) {
    uint64_t tag; if (!pbVarint(p, e, tag)) return;
    uint32_t f = tag >> 3; uint8_t w = tag & 7;
    if (f == 1 && w == 0) { uint64_t v; if (!pbVarint(p, e, v)) return; continue; }   // FromRadio.id
    if (w != 2) return;
    if (f == 5) k = 0; else if (f == 9) k = 1; else if (f == 10) k = 2;
    else if (f == 4) { uint64_t L, t2, num = 0; const uint8_t* q = p; if (pbVarint(q, e, L) && pbVarint(q, e, t2) && t2 == 0x08 && pbVarint(q, e, num) && num == apiNodeNum && apiNodeNum) k = 3; }
    break;
  }
  if (k < 0 || kopiaN + 2u + n > CHUNK_MAX) return;
  chunkBuf[kopiaN] = n >> 8; chunkBuf[kopiaN + 1] = n & 0xFF; memcpy(chunkBuf + kopiaN + 2, d, n); kopiaN += 2 + n;
  if (kopiaIle[k] < 255) kopiaIle[k]++;
}
static void lstParsuj(const uint8_t* p, size_t n) {   // od 1.06: Telemetry.local_stats (6): liczniki wezla
  const uint8_t* e = p + n;
  while (p < e) {
    uint64_t t; if (!pbVarint(p, e, t)) return;
    if ((t >> 3) == 6 && (t & 7) == 2) {
      uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) return;
      const uint8_t *q = p, *qe = p + L; uint32_t v[15] = { 0 }; float f2 = 0, f3 = 0;
      while (q < qe) {
        uint64_t t2; if (!pbVarint(q, qe, t2)) return;
        uint32_t f = (uint32_t)(t2 >> 3);
        if ((t2 & 7) == 0) { uint64_t x; if (!pbVarint(q, qe, x)) return; if (f < 15) v[f] = (uint32_t)x; }
        else if ((t2 & 7) == 5 && qe - q >= 4) { float x; memcpy(&x, q, 4); q += 4; if (f == 2) f2 = x; else if (f == 3) f3 = x; }
        else if (!pbSkip(q, qe, t2 & 7)) return;
      }
      lst.up = v[1]; lst.tx = v[4]; lst.rx = v[5]; lst.online = v[7]; lst.dupe = v[9]; lst.relay = v[10]; lst.relayAnul = v[11];
      lst.chUtil = f2; lst.airTx = f3; lst.ms = millis() | 1;
      return;
    }
    if (!pbSkip(p, e, t & 7)) return;
  }
}
void apiFrame(const uint8_t* d, uint16_t n) {
  apiFrames++; wezZywyMs = apiOstMs = millis() | 1;
  if (kopiaZb) kopiaDodaj(d, n);
  const uint8_t *p = d, *e = d + n;
  while (p < e) {
    uint64_t tag; if (!pbVarint(p, e, tag)) return;
    uint32_t fld = tag >> 3; uint8_t wt = tag & 7;
    if (wt == 2 && (fld == 2 || fld == 3 || fld == 4 || fld == 5 || fld == 6 || fld == 9 || fld == 10 || fld == 13 || fld == 14 || fld == 16)) {
      uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) return;
      const uint8_t *q = p, *qe = p + L; p += L;
      if (fld == 4) ruchDodaj('N', q, (size_t)L);       // od 1.06: NodeInfo z bazy wezla (przy polaczeniu API) - ruch MQTT
      if (fld == 2) {                                   // packet: potwierdzenia (ROUTING_APP) i wiadomosci tekstowe
        const uint8_t* pkS = q; size_t pkL = (size_t)L;
        uint32_t pFrom = 0, pId = 0, pTo = 0; uint64_t pCh = 0;
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 1 && (t2 & 7) == 5 && qe - q >= 4) { pFrom = q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24); q += 4; continue; }
          if ((t2 >> 3) == 6 && (t2 & 7) == 5 && qe - q >= 4) { pId = q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24); q += 4; continue; }
          if ((t2 >> 3) == 2 && (t2 & 7) == 5 && qe - q >= 4) { pTo = q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24); q += 4; continue; }
          if ((t2 >> 3) == 7 && (t2 & 7) == 5 && qe - q >= 4) {          // rx_time: zegar wezla (z sieci LoRa / GPS)
            uint32_t rt = q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24); q += 4;
            if (rt > 1700000000 && !timeFromNtp()) {
              struct timeval tv = { (time_t)rt, 0 }; settimeofday(&tv, nullptr);
              char b[24]; nowStr(b, sizeof(b)); logf("[PICO] Data i godzina z sieci LoRa: %s\n", b);
            }
            continue;
          }
          if ((t2 >> 3) == 3 && (t2 & 7) == 0) { if (!pbVarint(q, qe, pCh)) break; continue; }
          if ((t2 >> 3) == 4 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            const uint8_t *d2 = q, *de = q + L2;
            uint64_t port = 0; uint32_t req = 0; uint8_t err = 0;
            const uint8_t* txt = nullptr; size_t txtLen = 0;
            while (d2 < de) {
              uint64_t t3; if (!pbVarint(d2, de, t3)) break;
              uint32_t f3 = t3 >> 3; uint8_t w3 = t3 & 7;
              if (f3 == 1 && w3 == 0) { if (!pbVarint(d2, de, port)) break; }
              else if (f3 == 6 && w3 == 5 && de - d2 >= 4) { req = d2[0] | (d2[1] << 8) | (d2[2] << 16) | ((uint32_t)d2[3] << 24); d2 += 4; }
              else if (f3 == 2 && w3 == 2) {               // payload: Routing (error_reason 3) albo tekst
                uint64_t L3; if (!pbVarint(d2, de, L3) || L3 > (uint64_t)(de - d2)) break;
                const uint8_t *r = d2, *re = d2 + L3; d2 += L3;
                txt = r; txtLen = L3;
                while (r < re) {
                  uint64_t t4; if (!pbVarint(r, re, t4)) break;
                  if ((t4 >> 3) == 3 && (t4 & 7) == 0) { uint64_t v; if (pbVarint(r, re, v)) err = (uint8_t)v; break; }
                  if (!pbSkip(r, re, t4 & 7)) break;
                }
              } else if (!pbSkip(d2, de, w3)) break;
            }
            if (port == 5 && req) { ackErr = err; ackId = req; }
            if (port == 67 && pFrom && pFrom == apiNodeNum && txt && txtLen) lstParsuj(txt, txtLen);   // od 1.06: LocalStats (katarynka, ruch MQTT)
            if (port == 3 || port == 4 || port == 70 || port == 71) ruchDodaj('P', pkS, pkL);   // od 1.06: pozycja, NodeInfo, traceroute, NeighborInfo - ruch MQTT
            // Wiadomosc tekstowa przekazana przez wezel (gdy Pico jest klientem API) -> komenda
            if (port == 1 && txt && txtLen && pFrom && (int)pCh == cfg.ch && chSecure(true)) {
              char m[201]; size_t k = 0;
              for (; k < txtLen && k < sizeof(m) - 1 && txt[k] != '\r' && txt[k] != '\n'; k++) m[k] = txt[k];
              m[k] = 0;
              loraCmd(m, pFrom, pId);
            }
            break;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
      } else if (fld == 3) {                                   // my_info: my_node_num, device_id (12), pio_env (13)
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 1 && (t2 & 7) == 0) { uint64_t v; if (pbVarint(q, qe, v)) { apiNodeNum = (uint32_t)v;
            if (!logNodeNum && apiNodeNum) logNodeNum = apiNodeNum; }   // od 0.97: po restarcie Pico (wezel bez restartu) numer z API - inaczej adres @xxxx nieznany i komendy ginely
            continue; }
          if (((t2 >> 3) == 12 || (t2 >> 3) == 13) && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            if ((t2 >> 3) == 13 && L2 && L2 < sizeof(nodeEnv)) {
              bool ok = true; for (uint64_t i = 0; i < L2; i++) if (q[i] < 33 || q[i] > 126) ok = false;
              if (ok) { char t[sizeof(nodeEnv)]; for (uint64_t i = 0; i < L2; i++) t[i] = tolower(q[i]); t[L2] = 0;   // od 0.97.t: przez bufor lokalny
                        if (strcmp(t, nodeEnv)) { memcpy(nodeEnv, t, L2 + 1); __dmb(); } }
            } else if ((t2 >> 3) == 12 && L2 && L2 <= 16) {
              // od 0.97.p: najpierw do bufora lokalnego - snprintf po bajcie chwilowo skracal nodeDev (zero na koncu),
              // a plytkaService (drugi rdzen) widzial krotszy napis -> falszywe "inny egzemplarz wezla"
              char t[sizeof(nodeDev)]; for (uint64_t i = 0; i < L2; i++) snprintf(t + i * 2, 3, "%02x", q[i]);
              if (strcmp(t, nodeDev)) memcpy(nodeDev, t, L2 * 2 + 1);
            }
            q += L2; continue;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
      } else if (fld == 10) {                                  // channel: indeks i dlugosc klucza (PSK) - bez zapisu klucza
        uint64_t idx = 0; int pskLen = 0; bool rola = false; uint64_t role = 0; char nz[13] = ""; bool dn = false;
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 1 && (t2 & 7) == 0) { if (!pbVarint(q, qe, idx)) break; continue; }
          if ((t2 >> 3) == 3 && (t2 & 7) == 0) { if (!pbVarint(q, qe, role)) break; rola = true; continue; }
          if ((t2 >> 3) == 2 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            const uint8_t *s2 = q, *se = q + L2; q += L2;
            while (s2 < se) {
              uint64_t t3; if (!pbVarint(s2, se, t3)) break;
              if ((t3 >> 3) == 2 && (t3 & 7) == 2) { uint64_t L3; if (!pbVarint(s2, se, L3) || L3 > (uint64_t)(se - s2)) break; pskLen = (int)L3; s2 += L3; continue; }
              if ((t3 >> 3) == 3 && (t3 & 7) == 2) { uint64_t L3; if (!pbVarint(s2, se, L3) || L3 > (uint64_t)(se - s2)) break;
                                                      size_t k = L3 < sizeof(nz) - 1 ? L3 : sizeof(nz) - 1; memcpy(nz, s2, k); nz[k] = 0; s2 += L3; continue; }
              if ((t3 >> 3) == 6 && (t3 & 7) == 0) { uint64_t v; if (!pbVarint(s2, se, v)) break; dn = v; continue; }
              if (!pbSkip(s2, se, t3 & 7)) break;
            }
            continue;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
        if (idx < 8) chPskLen[idx] = (rola && role == 0) ? 0 : (int8_t)pskLen;   // kanal wylaczony = brak klucza
        if (idx < 8) { int8_t d = (rola && role == 0) ? 0 : dn; mutex_enter_blocking(&mqMtx);
          if (strcmp(chNazwa[idx], nz) || chDown[idx] != d) { strcpy(chNazwa[idx], nz); chDown[idx] = d; mqWezSeq++; }   // tylko zmiana (powtorka konfiguracji = bez zmian)
          mutex_exit(&mqMtx); }
      } else if (fld == 5) {                                   // config: security (pole 8) - stan debug_log_api_enabled; lora (pole 6) - preset (nazwa kanalu MQTT)
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 6 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            int64_t up = pbU(q, q + L2, 1), pr = pbU(q, q + L2, 2);
            int8_t nu = up > 0 ? 1 : 0, np = pr > 0 ? (int8_t)pr : 0;
            if (nu != loraUsePreset || np != loraPreset) { loraUsePreset = nu; loraPreset = np; mqWezSeq++; }
            { int64_t rg = pbU(q, q + L2, 7); apiReg = rg > 0 ? (uint8_t)rg : 0; apiRegMs = millis() | 1; }   // od 1.03.d: region (brak pola = UNSET)
            q += L2; continue;
          }
          if ((t2 >> 3) == 8 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            const uint8_t *s2 = q, *se = q + L2; q += L2;
            bool dbg = false, man = false, kl = false;
            while (s2 < se) {
              uint64_t t3; if (!pbVarint(s2, se, t3)) break;
              uint32_t f3 = t3 >> 3; uint8_t w3 = t3 & 7;
              if (w3 == 0 && (f3 == 4 || f3 == 6)) { uint64_t v; if (!pbVarint(s2, se, v)) break; if (f3 == 4) man = v; else dbg = v; continue; }
              if (f3 == 2 && w3 == 2) { uint64_t L3; if (!pbVarint(s2, se, L3) || L3 > (uint64_t)(se - s2)) break; kl = (L3 == 32); s2 += L3; continue; }
              if (!pbSkip(s2, se, w3)) break;
            }
            secManaged = man; secKlucz = kl;
            if (L2 <= sizeof(secRaw)) { memcpy(secRaw, se - L2, L2); secLen = L2; } else secLen = 0;
            secStan = dbg ? 1 : 2;
            continue;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
      } else if (fld == 9) {                                   // moduleConfig: tylko mqtt (pole 1) - dla posrednika MQTT
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 1 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            const uint8_t *s2 = q, *se = q + L2; q += L2;
            MqUst u; memset(&u, 0, sizeof(u));
            pbStr(s2, se, 2, u.adres, sizeof(u.adres)); pbStr(s2, se, 3, u.user, sizeof(u.user));
            pbStr(s2, se, 4, u.haslo, sizeof(u.haslo)); pbStr(s2, se, 8, u.root, sizeof(u.root));
            u.en = pbU(s2, se, 1) > 0; u.json = pbU(s2, se, 6) > 0; u.tls = pbU(s2, se, 7) > 0; u.proxy = pbU(s2, se, 9) > 0;
            mutex_enter_blocking(&mqMtx); if (!mqWezSeq || memcmp(&mqWez, &u, sizeof(u))) { mqWez = u; mqWezSeq++; } mutex_exit(&mqMtx);
            continue;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
      } else if (fld == 14) {                                  // mqttClientProxyMessage: wezel publikuje przez Pico
        const uint8_t *tp = nullptr, *dd = nullptr; uint64_t tl = 0, dl = 0, ret = 0;
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          uint32_t f2 = t2 >> 3, w2 = t2 & 7;
          if (w2 == 2 && f2 >= 1 && f2 <= 3) { uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
                                               if (f2 == 1) { tp = q; tl = L2; } else { dd = q; dl = L2; } q += L2; continue; }
          if (f2 == 4 && w2 == 0) { if (!pbVarint(q, qe, ret)) break; continue; }
          if (!pbSkip(q, qe, w2)) break;
        }
        if (tp && cfg.mqttProxy) { mutex_enter_blocking(&mqMtx); mqDodaj(mqUp, mqUpN, (const char*)tp, tl, dd, dl, ret); mutex_exit(&mqMtx); }
      } else if (fld == 13) {                                  // metadata: wersja firmware wezla
        pbStrWsp(q, qe, 1, nodeFw, sizeof(nodeFw));
        int64_t hw = pbU(q, qe, 9); if (hw >= 0) nodeHw = (int32_t)hw;   // hw_model
      } else if (fld == 4) {                                   // node_info: nazwa wlasnego wezla
        uint64_t num = 0; const uint8_t *u = nullptr, *ue = nullptr;
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          if ((t2 >> 3) == 1 && (t2 & 7) == 0) { if (!pbVarint(q, qe, num)) break; continue; }
          if ((t2 >> 3) == 2 && (t2 & 7) == 2) {
            uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
            u = q; ue = q + L2; q += L2; continue;
          }
          if (!pbSkip(q, qe, t2 & 7)) break;
        }
        if (u && num && (uint32_t)num == apiNodeNum) { pbStrWsp(u, ue, 2, nodeLong, sizeof(nodeLong)); pbStrWsp(u, ue, 3, nodeShort, sizeof(nodeShort));
                                                      int64_t hw = pbU(u, ue, 5); if (hw >= 0) nodeHw = (int32_t)hw; }
      } else if (fld == 6) {                                   // log_record -> linia jak w zwyklym logu tekstowym
        const uint8_t* msg = nullptr; uint32_t mlen = 0, tsec = 0, lvl = 0; char src[24] = "";
        while (q < qe) {
          uint64_t t2; if (!pbVarint(q, qe, t2)) break;
          uint32_t f2 = t2 >> 3, w2 = t2 & 7;
          if (f2 == 1 && w2 == 2) { uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break; msg = q; mlen = L2; q += L2; }
          else if (f2 == 2 && w2 == 5 && qe - q >= 4) { tsec = q[0] | (q[1] << 8) | (q[2] << 16) | ((uint32_t)q[3] << 24); q += 4; }
          else if (f2 == 4 && w2 == 0) { uint64_t v; if (!pbVarint(q, qe, v)) break; lvl = v; }
          else if (f2 == 3 && w2 == 2) { uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
                                         uint32_t k = L2 < sizeof(src) - 1 ? L2 : sizeof(src) - 1; memcpy(src, q, k); src[k] = 0; q += L2; }
          else if (!pbSkip(q, qe, w2)) break;
        }
        // szum po kazdym polaczeniu API (odtwarzanie kolejki pakietow dla klienta) - pomijamy
        static const char* const SZUM[] = { "replay packet to phone", "phone downloaded packet", "Tell client new packets" };
        bool szum = false;
        for (auto z : SZUM) { size_t zl = strlen(z); if (msg && mlen >= zl && !memcmp(msg, z, zl)) szum = true; }
        if (msg && cfg.logBezMqtt && ((strlen(src) == 4 && mqttW(src)) || (mlen >= 4 && mqttW((const char*)msg)))) szum = true;   // opcja: bez wpisow MQTT
        if (msg && cfg.logBezNoCh && maNoCh((const char*)msg, mlen)) szum = true;                                              // opcja: bez "No channel found"
        if (msg && !szum) {
          const char* lv = lvl >= 50 ? "CRIT " : lvl >= 40 ? "ERROR" : lvl >= 30 ? "WARN " : lvl >= 20 ? "INFO " : lvl >= 10 ? "DEBUG" : lvl ? "TRACE" : "";
          char pre[64]; int pl;
          if (tsec > 1700000000UL) { time_t tt = tsec; struct tm tmv; gmtime_r(&tt, &tmv);   // wezel podaje juz czas lokalny
            pl = snprintf(pre, sizeof(pre), "%s | %02d:%02d:%02d [%s] ", lv, tmv.tm_hour, tmv.tm_min, tmv.tm_sec, src); }
          else pl = snprintf(pre, sizeof(pre), "%s | [%s] ", lv, src);
          if (pl > 0) heltecText((const uint8_t*)pre, pl < (int)sizeof(pre) ? pl : (int)sizeof(pre) - 1);
          heltecText(msg, (int)mlen);
          if (!mlen || msg[mlen - 1] != '\n') { static const uint8_t nl = '\n'; heltecText(&nl, 1); }
        }
      }
      else pbLogString(q, qe, 4, "[WEZEL] ");                     // client_notification.message
    } else if (fld == 7 && wt == 0) { uint64_t v; pbVarint(p, e, v); apiConfigDone = true; }
    else if (!pbSkip(p, e, wt)) return;
  }
}

void usbStallService();
void apiPump(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { core1Beat = millis(); petlaTik(1, false); USBHost.task(); readHeltec(); usbStallService(); }   // USB obslugiwane - to obieg rdzenia 1
}

// ---- Opis pakietu i historia wgran (pliki tekstowe na Pico) ----
// (funkcje malego FS tutaj, nie przy #include - inaczej prototypy Arduino trafiaja przed definicje struktur)
// Od 1.02.m: przyczyna startu ESP32-S3 (kod rst z ESP-ROM). Awaria programu (watchdogi, programowy restart bez zapowiedzi)
// liczy sie do petli restartow; zasilanie (power-on, brownout, glitch) i reset przez USB - tylko wpis, bez naprawy firmware.
static const char* rstNazwa(int k) {
  switch (k) { case 0x1: return "POWERON"; case 0x3: return "SW_SYS"; case 0x5: return "DEEPSLEEP"; case 0x7: return "TG0WDT_SYS"; case 0x8: return "TG1WDT_SYS";
    case 0x9: return "RTCWDT_SYS"; case 0xb: return "TG0WDT_CPU"; case 0xc: return "RTC_SW_CPU"; case 0xd: return "RTCWDT_CPU"; case 0xf: return "BROWN_OUT";
    case 0x10: return "RTCWDT_RTC"; case 0x11: return "TG1WDT_CPU"; case 0x12: return "SUPER_WDT"; case 0x13: return "GLITCH_RTC"; case 0x15: return "USB_UART_RESET";
    case 0x16: return "USB_JTAG_RESET"; case 0x17: return "POWER_GLITCH"; default: return "?"; }
}
void rstPolicz(int k) {                                  // rdzen 1, w chwili rozpoznania startu
  bool zasil = k == 0x1 || k == 0xf || k == 0x13 || k == 0x17, usb = k == 0x15 || k == 0x16, sen = k == 0x5;
  if (sen) return;
  if (zasil || usb) {
    rstZasil++;
    logf("[ANALIZA] #N001 %x|%s|%s\n", k, rstNazwa(k), zasil ? "zasilanie albo kabel" : "reset przez USB (host/kabel)");
    return;
  }
  rstAwaria++; naprRestT[naprRestI % 3] = millis() | 1; naprRestI++; awTik();
  if (k < 0) logText("[ANALIZA] #N002\n");
  else logf("[ANALIZA] #N003 %x|%s\n", k, rstNazwa(k));
}
static bool naMalym(const char* p) { for (const char* m : MALY_PLIKI) if (!strcmp(p, m)) return true; return false; }
// Pakiet wezla (od 0.61): na zewnetrznym flashu, gdy aktywny (nowy pakiet zawsze tam); stary pakiet z flasha
// wewnetrznego zostaje tam do przyjecia nowego. Uklad wylaczony -> pakiet z ukladu niewidoczny.
extern FS XfFS; extern uint8_t xfStan;
static bool naPakiet(const char* p) { return p == PKG_PATH || p == PKG_INFO_PATH || p == PKG_OK_PATH || p == PKG_META_PATH || !strcmp(p, PKG_PATH) || !strcmp(p, PKG_INFO_PATH) || !strcmp(p, PKG_OK_PATH) || !strcmp(p, PKG_META_PATH); }
static volatile bool pkgNaXf = false;              // gdzie lezy pakiet - ustalane tylko na rdzeniu 0 przy zmianach (pytania o pakiet nie dotykaja ukladu)
FS& pkgFs() { return pkgNaXf && xfStan == 1 ? XfFS : LittleFS; }
static uint32_t pklGen = 1;                          // od 0.79: zmiana pakietow -> lista pakietow liczona od nowa (inaczej z pamieci)
static inline void pklZmiana() { pklGen++; }
void pkgUstalGdzie() { pklZmiana(); pkgNaXf = xfStan == 1 && (XfFS.exists(PKG_PATH) || !LittleFS.exists(PKG_PATH)); }
// od 0.75: rdzen 1 czyta pakiet z flasha wewnetrznego (wgrywanie / konfiguracja) - LittleFS nie jest bezpieczny dla dwoch rdzeni naraz,
// wiec rdzen 0 w tym czasie nie dotyka duzego LittleFS (strona, lista pakietow, raporty, zapis logow wezla) - dane z ostatniego odczytu
static bool lfsZajety() { return fwState == 1 && !pkgNaXf && get_core_num() == 0; }
static void lfsInfo(FSInfo& fi) {
  static FSInfo c; static bool jest = false;
  if (lfsZajety() && jest) { fi = c; return; }
  LittleFS.info(fi); c = fi; jest = true;
}
FS& fsP(const char* p) { if (p == PKG_TMP || !strcmp(p, PKG_TMP)) return XfFS; if (naPakiet(p)) return pkgFs(); return malyOk && naMalym(p) ? MalyFS : LittleFS; }
void pkgUsunWewn() { for (const char* f : { PKG_OK_PATH, PKG_PATH, PKG_INFO_PATH, PKG_META_PATH }) LittleFS.remove(f); pkgUstalGdzie(); }   // tylko flash wewnetrzny
void pkgUsunWszedzie() {                              // pakiet wezla z obu miejsc (przed nowym / na zadanie)
  for (const char* f : { PKG_OK_PATH, PKG_PATH, PKG_INFO_PATH, PKG_META_PATH }) { LittleFS.remove(f); if (xfStan == 1) XfFS.remove(f); }
  pkgUstalGdzie();
}
String readFileStr(const char* path);
String infoLine(const String& all, const char* prefix);
// ---- Dwa pakiety na zewnetrznym flashu (od 0.65) ----
// Slot 1 = pliki pakietu jak dotad (na nim dzialaja wszystkie operacje), slot 2 = drugi pakiet (tylko na ukladzie).
// Operacja na slocie 2 = najpierw zamiana nazw (szybka, bez kopiowania). Opis slotu: nr kolejny, wgrany, pewny.
// Przy nowym pakiecie zostaje tylko pakiet "pewny" - maksymalnie dwa pakiety.
static const char* const S2P[4] = { "/fw2.pkg", "/fw2.ok", "/pkg2.info", "/pkg2.meta" };
static const char* CFGX2_KEY = "/cfgx2.key";
static const char* WEZEL_PART = "/wezel.part";        // od 0.66: rozklad partycji ostatnio zainstalowanego w calosci firmware
bool slot2Jest() { return xfStan == 1 && XfFS.exists(S2P[0]); }
String metaTxt(int s) {
  if (s == 1) return readFileStr(PKG_META_PATH);
  if (xfStan != 1) return "";
  File f = XfFS.open(S2P[3], "r"); if (!f) return "";
  String t = f.readString(); f.close(); return t;
}
long metaInt(int s, const char* k) { String l = infoLine(metaTxt(s), k); return l.length() ? l.substring(strlen(k)).toInt() : 0; }
void metaZapisz(int s, long nr, bool wgr, bool pew) {
  pklZmiana();
  const char* p = s == 1 ? PKG_META_PATH : S2P[3];
  String tr = infoLine(metaTxt(s), "tresc=");          // CRC zawartosci (bez opisu) zostaje - odczyt przed otwarciem do zapisu
  File o = (s == 1 ? fsP(PKG_META_PATH) : XfFS).open(p, "w");
  if (o) { o.printf("nr=%ld\nwgrany=%d\npewny=%d\n%s\n", nr, wgr ? 1 : 0, pew ? 1 : 0, tr.c_str()); o.close(); }
}
void metaUstawTresc(int s, const String& t) {          // od 0.66: CRC zawartosci pakietu (obrazy + konfiguracja, bez opisu) ze skryptu
  pklZmiana();
  String m = metaTxt(s); int i = m.indexOf("tresc="); if (i >= 0) { int e = m.indexOf('\n', i); m.remove(i, e < 0 ? m.length() - i : e - i + 1); }
  if (t.length()) m += "tresc=" + t + "\n";
  File o = (s == 1 ? fsP(PKG_META_PATH) : XfFS).open(s == 1 ? PKG_META_PATH : S2P[3], "w"); if (o) { o.print(m); o.close(); }
}
void slot2Usun() { pklZmiana(); if (xfStan == 1) for (const char* p : S2P) XfFS.remove(p); LittleFS.remove(CFGX2_KEY); }
void loadPkgMode();
bool slotyZamien();
// Od 1.06.d: slot 1 (/fw.pkg) pusty, a slot 2 (zew. flash) kompletny - np. po aktualizacji Pico, ktora formatuje duzy LittleFS.
// Wszystkie sprawdzenia "jest pakiet" patrza na slot 1, wiec slot 2 przechodzi na jego miejsce (zamiana nazw na zew. flashu).
void pkgSlot1Uzupelnij() {
  if (upActive || fwState == 1 || xfStan != 1 || fsP(PKG_PATH).exists(PKG_PATH) || !XfFS.exists(S2P[0]) || !XfFS.exists(S2P[1])) return;
  pkgUstalGdzie();
  if (pkgNaXf && slotyZamien()) logText("[PICO] Pakiet z drugiego miejsca na zewnetrznym flashu przeniesiony na pierwsze (pierwsze bylo puste)\n");
}
bool slotyZamien() {                                   // slot 1 <-> slot 2 (oba na ukladzie)
  pklZmiana();
  if (xfStan != 1 || !pkgNaXf) return false;
  const char* a[4] = { PKG_PATH, PKG_OK_PATH, PKG_INFO_PATH, PKG_META_PATH };
  for (int i = 0; i < 4; i++) {
    bool ea = XfFS.exists(a[i]), eb = XfFS.exists(S2P[i]);
    if (ea && !XfFS.rename(a[i], "/slot.swp")) return false;
    if (eb) XfFS.rename(S2P[i], a[i]);
    if (ea) XfFS.rename("/slot.swp", S2P[i]);
  }
  bool ka = LittleFS.exists(CFGX_KEY_PATH), kb = LittleFS.exists(CFGX2_KEY);   // klucz konfiguracji z serwera idzie z pakietem
  if (ka) LittleFS.rename(CFGX_KEY_PATH, "/cfgx.swp");
  if (kb) LittleFS.rename(CFGX2_KEY, CFGX_KEY_PATH);
  if (ka) LittleFS.rename("/cfgx.swp", CFGX2_KEY);
  pkgUstalGdzie(); loadPkgMode();
  return true;
}
void pkgPrzedNowym() {                                 // przed nowym pakietem (skrypt, internet)
  pklZmiana();
  if (xfStan != 1) return;
  XfFS.remove("/slot.swp");
  if (slot2Jest() && !metaInt(2, "pewny=")) slot2Usun();
  if (pkgNaXf && XfFS.exists(PKG_PATH) && metaInt(1, "pewny=")) {
    slot2Usun(); slotyZamien();
    logText("[PICO] Pakiet oznaczony jako pewny zostaje (drugi pakiet na zewnetrznym flashu)\n");
  }
}
long pkgNastNr() { long a = metaInt(1, "nr="), b = slot2Jest() ? metaInt(2, "nr=") : 0; return (a > b ? a : b) + 1; }
String readFileStr(const char* path) {
  File f = fsP(path).open(path, "r"); if (!f) return "";
  String s = f.readString(); f.close(); return s;
}
String infoLine(const String& all, const char* prefix) {          // pierwsza linia zaczynajaca sie od prefix
  int p = all.startsWith(prefix) ? 0 : all.indexOf(String("\n") + prefix);
  if (p < 0) return "";
  if (p > 0) p++;
  int e = all.indexOf('\n', p);
  String r = e < 0 ? all.substring(p) : all.substring(p, e);
  r.trim(); return r;                                  // od 1.04.c: bez \r (pliki pisane println)
}
String opTimeStr() {
  return opTime[0] ? String(opTime) : String("czas nieznany (uptime Pico ") + String(millis() / 1000) + " s)";
}
// fw: wgrano firmware; cfg: wgrano konfiguracje; erased: pelne kasowanie (stara konfiguracja zniknela)
void noteNodeInfo(bool fw, bool cfg, bool erased) {
  String pkg = readFileStr(PKG_INFO_PATH), old = readFileStr(NODE_INFO_PATH);
  String fwPart = infoLine(old, "FW|"), cfgPart = infoLine(old, "CFG|"), otaPart = infoLine(old, "OTA|");
  fwPart.trim(); cfgPart.trim(); otaPart.trim();        // od 1.04.c: bez \r z println - przy kazdym zapisie przybywalo pustych linii
  bool tylkoOta = flTylkoOta || infoLine(pkg, "tryb:").indexOf("tylko OTA") >= 0;   // samo OTA nie zmienia wpisu o firmware
  if (fw && !tylkoOta) {
    fwPart = "FW|" + opTimeStr() + ": ";
    if (flTylkoApp) fwPart += infoLine(pkg, "firmware:") + " ; tryb: aktualizacja z pakietu - sam program (bez kasowania)";   // od 0.75: OTA i LittleFS nietkniete
    else for (const char* k : { "firmware:", "ota:", "littlefs:", "tryb:" }) {
      String l = infoLine(pkg, k); if (l.length()) fwPart += l + " ; ";
    }
  }
  if (fw && !flTylkoApp) {
    String o = infoLine(pkg, "ota:");
    if (o.length()) otaPart = "OTA|" + opTimeStr() + ": " + o;              // OTA pamietane osobno - aktualizacja go nie zmienia
    else if (erased) otaPart = "OTA|" + opTimeStr() + ": brak (flash skasowany)";
    if (erased && !cfg) cfgPart = "CFG|" + opTimeStr() + ": ustawienia fabryczne (flash skasowany)";
  }
  if (cfg) cfgPart = "CFG|" + opTimeStr() + ": " + infoLine(pkg, "konfiguracja:");
  File f = fsP(NODE_INFO_PATH).open(NODE_INFO_PATH, "w");
  if (f) { if (fwPart.length()) f.println(fwPart); if (otaPart.length()) f.println(otaPart); if (cfgPart.length()) f.println(cfgPart); f.close(); }
}

// Kanal komend musi byc prywatny z kluczem 256-bit (32 bajty). Publiczny / domyslny / krotki klucz = komendy
// ignorowane i nic nie jest wysylane (kazdy w zasiegu moglby sterowac Pico i czytac odpowiedzi).
bool chSecure(bool przyKomendzie) {
  static int8_t last = -2;
  int ch = cfg.ch; int8_t k = (ch >= 0 && ch < 8) ? chPskLen[ch] : -1;
  bool ok = (k == 32);
  if (k != last) {
    last = k;
    if (ok) logf("[PICO] Kanal komend %d: prywatny, klucz 256-bit - OK\n", ch);
    else if (k < 0) logf("[PICO] Kanal komend %d: jeszcze brak danych z wezla - komendy i raporty LoRa wstrzymane do odczytu kanalow\n", ch);   // od 0.97.v: stan nieznany to nie alarm
    else logf("[PICO] *** Kanal komend %d NIE jest bezpieczny (%s) - komendy LoRa ignorowane, raporty LoRa wylaczone. Ustaw kanal prywatny z kluczem 256-bit ***\n",
              ch, k < 0 ? "brak informacji z wezla" : k == 0 ? "kanal wylaczony albo bez szyfrowania" :
                  k == 1 ? "klucz domyslny/prosty (kanal publiczny)" : k == 16 ? "klucz tylko 128-bit" : "nietypowy klucz");
  }
  if (!ok && przyKomendzie) logText(k < 0 ? "[PICO] Komenda LoRa odrzucona - kanaly jeszcze nieodczytane z wezla (wyslij ponownie za chwile)\n"
                                         : "[PICO] Komenda LoRa odrzucona - kanal komend nie jest prywatny z kluczem 256-bit\n");
  return ok;
}

// Wyslanie wiadomosci tekstowej na kanal (broadcast) przez API wezla
static size_t putVar(uint8_t* b, uint32_t v) { size_t n = 0; while (v >= 0x80) { b[n++] = (v & 0x7F) | 0x80; v >>= 7; } b[n++] = v; return n; }
bool apiSendText(int ch, const char* text, bool connected = false) {
  if (cdcIdx == 0xFF || (fwState == 1 && !loraQPrzedFlash)) return false;
  if (!connected && !apiStala && !apiConnect()) { apiMode = false; logText("[PICO] Odpowiedz LoRa: wezel nie odpowiada\n"); return false; }
  if (ch != cfg.ch || !chSecure(false)) { apiMode = false; logText("[PICO] Wiadomosc LoRa NIE wyslana - kanal nie jest prywatny z kluczem 256-bit\n"); return false; }
  uint8_t data[220], pkt[240], tr[250], fr[260];
  size_t tl = strlen(text); if (tl > 200) tl = 200;
  size_t d = 0; data[d++] = 0x08; data[d++] = 0x01; data[d++] = 0x12; d += putVar(data + d, tl); memcpy(data + d, text, tl); d += tl;
  size_t p = 0; pkt[p++] = 0x15; put32(pkt + p, 0xFFFFFFFF); p += 4;               // to = broadcast
  pkt[p++] = 0x18; pkt[p++] = (uint8_t)ch;                                          // channel
  pkt[p++] = 0x22; p += putVar(pkt + p, d); memcpy(pkt + p, data, d); p += d;       // decoded
  pkt[p++] = 0x35; put32(pkt + p, 0x50000000 | (millis() & 0x0FFFFFFF)); p += 4;    // id
  pkt[p++] = 0x48; pkt[p++] = (uint8_t)constrain(cfg.hop, 0, 7);                  // hop_limit z ustawien (domyslnie 3; bez pola = 0)
  size_t t = 0; tr[t++] = 0x0A; t += putVar(tr + t, p); memcpy(tr + t, pkt, p); t += p;  // ToRadio.packet
  fr[0] = 0x94; fr[1] = 0xC3; fr[2] = t >> 8; fr[3] = t & 0xFF; memcpy(fr + 4, tr, t);
  bool ok = usbWriteAll(fr, t + 4); if (ok) picoTxIle++;   // od 1.06: odliczane w katarynce
  apiPump(1500);
  apiMode = false;          // bez "disconnect": wezel dalej przekazuje wiadomosci (komendy) jako pakiety
  logf("[PICO] Odpowiedz LoRa (kanal %d): %s\n", ch, (strstr(text, "ustawiono") && strstr(text, "PWD")) ? "(zmiana hasla - tresc ukryta)" : text);
  return ok;
}

// Stala sesja API: utrzymanie (heartbeat co 5 min) i ponowne polaczenie po restarcie wezla, sesji 4403 albo flashowaniu.
// Tylko gdy wezel ma debug_log_api_enabled (inaczej sesja API zatrzymalaby logi tekstowe).
static uint32_t apiStalaProba = 0;                   // ostatnia proba stalej sesji (0 = mozna od razu)
static void apiStalaService() {                       // rdzen 1
  static uint32_t hbMs = 0; uint32_t &probaMs = apiStalaProba; static bool zgl = false;
  if (!heltecMounted || fwState == 1 || brActive || brKoniecApi) { apiStala = false; return; }   // po 4403: najpierw disconnect, potem wlasna sesja
  if (obronaWstrzymana()) { apiStala = false; return; }   // od 1.02.t: OTA z aplikacji / ustawienia fabryczne - bez sesji API (wlasciciel pracuje na wezle)
  if (secStan == 0 && !cfg.logApiAuto) {              // opcja auto wylaczona - stan debug_log_api trzeba sprawdzic samemu
    static uint32_t spr = 0;
    if (spr && millis() - spr < 60000UL) return;
    spr = millis() | 1;
    if (apiConnect()) { if (secStan == 1) { apiStala = true; apiMode = false; return; } usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(200); }
    apiMode = false;
    return;
  }
  if (secStan == 2) {                                  // tryb awaryjny: wezel bez debug_log_api_enabled (nie da sie wlaczyc)
    static uint32_t pollMs = 0; static bool zglA = false;   // krotkie polaczenie co 30 s: wezel oddaje zalegle pakiety (komendy),
    if (pollMs && millis() - pollMs < 30000UL) return;       // potem "disconnect" - logi tekstowe wracaja (przerwa ok. 1-2 s)
    pollMs = millis() | 1;
    if (!zglA) { logText("[PICO] #P006\n"); zglA = true; }
    if (apiConnect()) { apiPump(300); usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(200); }
    apiMode = false;
    return;
  }
  if (secStan != 1) return;
  if (apiStala) {
    if (millis() - hbMs > 300000UL) { usbWriteAll(API_HB, sizeof(API_HB)); hbMs = millis(); }
    return;
  }
  if (probaMs && millis() - probaMs < 60000UL) return;
  if (bootStartMs && millis() - bootStartMs < 45000UL) return;   // wezel jeszcze startuje (Wi-Fi, MQTT, zapis bazy) - sesja API pozniej
  probaMs = millis() | 1;
  if (apiConnect()) {
    apiStala = true; hbMs = millis();
    logText(zgl ? "[PICO] Stala sesja API z wezlem - polaczona ponownie\n" : "[PICO] Stala sesja API z wezlem - komendy LoRa odbierane z pakietow (niezaleznie od logu)\n"); zgl = true;
  }
  apiMode = false;
}
// security.debug_log_api_auto_enabled: po podlaczeniu wezla sprawdz security.debug_log_api_enabled; gdy wylaczone -
// wyslij te sama sekcje security (klucze bez zmian) z wlaczona flaga. Wezel zapisuje i restartuje sie (jednorazowo).
// Bez tego kazda odpowiedz LoRa Pico (tryb API) zatrzymuje logi tekstowe wezla do jego restartu.
static void logApiService() {
  static bool prevMnt = false; static uint32_t tMnt = 0; static uint8_t prob = 0, wlProb = 0; static bool zgloszone = false;
  if (heltecMounted != prevMnt) { prevMnt = heltecMounted; tMnt = millis(); if (heltecMounted) { secStan = 0; zgloszone = false; } }
  static int prevFw = -1;                               // flashowanie idzie na tym samym rdzeniu - tej funkcji w trakcie nie widac,
  if (fwState != prevFw || fwState == 1) {              // wiec kazda zmiana stanu flashowania = stan security nieaktualny
    prevFw = fwState; secStan = 0; zgloszone = false; prob = 0; tMnt = millis(); return;   // sprawdz od nowa 20 s po koncu
  }
  if (!cfg.logApiAuto || !heltecMounted || fwState == 1 || brActive || millis() - tMnt < 20000) return;
  if (bootStartMs && millis() - bootStartMs < 45000UL) return;   // wezel jeszcze startuje - polaczenie API pozniej
  if (secStan == 0) {                                   // jeszcze nie znamy: jedno polaczenie API po starcie wezla
    if (prob >= 4) return;
    prob++;
    if (apiConnect()) {
      if (secStan == 1) { apiStala = true; apiMode = false; }            // logi ida jako LogRecord - zostajemy klientem API
      else if (secStan != 2) { usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); apiMode = false; }
    }
    else apiMode = false;
    if (secStan == 0) { tMnt = millis(); return; }      // brak odpowiedzi - ponow za 20 s
  }
  if (secStan == 1) { if (!zgloszone) { logText("[PICO] #P007\n"); zgloszone = true; } return; }
  if (zgloszone) return;
  zgloszone = true;
  if (wlProb >= 2) { apiMode = false; logText("[PICO] #P008\n"); return; }
  if (secManaged) { logText("[PICO] #P009\n"); return; }
  if (!secLen || !secKlucz || !apiNodeNum) { logText("[PICO] #P010\n"); return; }
  // SecurityConfig bez pola 6 + "debug_log_api_enabled = true"
  apiMode = false;
  static uint8_t sec[310]; size_t sl = 0; const uint8_t *p = secRaw, *e = secRaw + secLen;
  while (p < e) {
    const uint8_t* st = p; uint64_t t; if (!pbVarint(p, e, t)) break;
    bool pomin = ((t >> 3) == 6);
    if (!pbSkip(p, e, t & 7)) break;
    if (!pomin) { memcpy(sec + sl, st, p - st); sl += p - st; }
  }
  sec[sl++] = 0x30; sec[sl++] = 0x01;
  static uint8_t adm[330], pkt[350], tr[360], fr[370]; size_t a = 0, d = 0, k = 0, t = 0;
  adm[a++] = 0x92; adm[a++] = 0x02;                     // AdminMessage.set_config (34)
  { static uint8_t c[320]; size_t cl = 0; c[cl++] = 0x42; cl += putVar(c + cl, sl); memcpy(c + cl, sec, sl); cl += sl;   // Config.security (8)
    a += putVar(adm + a, cl); memcpy(adm + a, c, cl); a += cl; }
  static uint8_t dat[340]; dat[d++] = 0x08; dat[d++] = 0x06; dat[d++] = 0x12; d += putVar(dat + d, a); memcpy(dat + d, adm, a); d += a;   // ADMIN_APP
  pkt[k++] = 0x15; put32(pkt + k, apiNodeNum); k += 4;                    // to = wlasny wezel
  pkt[k++] = 0x22; k += putVar(pkt + k, d); memcpy(pkt + k, dat, d); k += d;
  pkt[k++] = 0x35; put32(pkt + k, 0x51000000 | (millis() & 0x00FFFFFF)); k += 4;
  tr[t++] = 0x0A; t += putVar(tr + t, k); memcpy(tr + t, pkt, k); t += k;
  fr[0] = 0x94; fr[1] = 0xC3; fr[2] = t >> 8; fr[3] = t & 0xFF; memcpy(fr + 4, tr, t);
  logText("[PICO] #P011\n");
  if (!apiMode && !apiConnect()) { apiMode = false; logText("[PICO] #P012\n"); zgloszone = false; return; }
  wlProb++;
  bool ok = usbWriteAll(fr, t + 4);
  apiPump(1500); usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); apiMode = false;
  memset(secRaw, 0, sizeof(secRaw)); memset(sec, 0, sizeof(sec)); memset(adm, 0, sizeof(adm)); memset(fr, 0, sizeof(fr)); memset(tr, 0, sizeof(tr)); memset(pkt, 0, sizeof(pkt)); memset(dat, 0, sizeof(dat)); secLen = 0;  // klucz prywatny nie zostaje w RAM
  logf("[PICO] Wlaczenie debug_log_api_enabled %s\n", ok ? "wyslane - czekam na restart wezla" : "- BLAD wysylania");
  if (!ok) zgloszone = false;
}

bool cfgFail(const char* msg) {
  apiMode = false;
  fwSet(fwPct, "BLAD konfiguracji: %s", msg);
  fwState = 3;
  return false;
}


// Polaczenie API: want_config_id -> my_info z numerem wezla
// Od 1.03.d: USB milczy - najpierw otwarcie portu (303A:1001), potem pytanie API. Odpowiedz = wezel pracuje (wezZywyMs), bez restartu hosta.
static void sondaCisza() {                             // rdzen 1
  if (sondaDtr() || cdcIdx == 0xFF || apiStala) return;
  if (apiConnect()) { usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(200); logText("[PICO] #P013\n"); }
  else logText("[PICO] USB bez logow i API nie odpowiada\n");
  apiMode = false;
}
bool apiConnect() {
  if (brActive) return false;                          // port wezla 4403 zajety przez klienta
  crumb(CR_API);
  uint32_t apiPrzedC = lastApiUse;                     // od 1.06.d: brak odpowiedzi = wezel nie wszedl w tryb API - nie wstrzymuje straznika ciszy
  lastApiUse = millis();
  if (fwState == 1) fwSet(fwPct < 92 ? 92 : fwPct, "Polaczenie API z wezlem");   // poza operacja (np. odpowiedz LoRa) bez wpisu - nie nadpisuje wyniku
  apiNodeNum = 0; apiConfigDone = false; apiFrames = 0;
  apiMode = true;
  for (int i = 0; i < 3 && !apiNodeNum; i++) {
    if (!usbWriteAll(API_WANTCFG, sizeof(API_WANTCFG))) { lastApiUse = apiPrzedC; return false; }
    uint32_t t0 = millis();
    while (millis() - t0 < 8000 && !apiNodeNum) apiPump(50);
  }
  if (!apiNodeNum) { lastApiUse = apiPrzedC; return false; }   // test 22.12 heltec: pytania API co 10 min przesuwaly straznika ciszy bez konca
  uint32_t t0 = millis();
  while (millis() - t0 < 20000 && !apiConfigDone) apiPump(50);   // odbior biezacej konfiguracji
  apiPump(500);
  zasPauza = millis();                                 // czekanie na konfiguracje (do kilkunastu s) to nie przeciazenie
  return true;
}

// Od 1.03.a (rdzen 1): tryb awaryjny po pelnej instalacji bez konfiguracji - Bluetooth na staly PIN (awPin, policzony na rdzeniu 0).
// Config.bluetooth (7): enabled = 1, mode = FIXED_PIN (1), fixed_pin. Wezel zapisze i zrestartuje sie. PIN nie trafia do logu.
void awPinWyslij() {
  uint32_t pin = awPin; awPin = 0;
  if (!pin) return;
  rstWezlaMs = millis() | 1;                           // restart po zmianie ustawien - planowany
  bool ok = apiConnect() && apiNodeNum;
  if (ok) {
    uint8_t in[12], c[16], adm[24], dat[32], pkt[48], tr[56], fr[64]; size_t il = 0, cl = 0, a = 0, d = 0, k = 0, t = 0;
    in[il++] = 0x08; in[il++] = 0x01; in[il++] = 0x10; in[il++] = 0x01; in[il++] = 0x18; il += putVar(in + il, pin);
    c[cl++] = 0x3A; cl += putVar(c + cl, il); memcpy(c + cl, in, il); cl += il;                       // Config.bluetooth
    adm[a++] = 0x92; adm[a++] = 0x02; a += putVar(adm + a, cl); memcpy(adm + a, c, cl); a += cl;      // AdminMessage.set_config
    dat[d++] = 0x08; dat[d++] = 0x06; dat[d++] = 0x12; d += putVar(dat + d, a); memcpy(dat + d, adm, a); d += a;   // ADMIN_APP
    pkt[k++] = 0x15; put32(pkt + k, apiNodeNum); k += 4;
    pkt[k++] = 0x22; k += putVar(pkt + k, d); memcpy(pkt + k, dat, d); k += d;
    pkt[k++] = 0x35; put32(pkt + k, 0x51000000 | (millis() & 0x00FFFFFF)); k += 4;
    tr[t++] = 0x0A; t += putVar(tr + t, k); memcpy(tr + t, pkt, k); t += k;
    fr[0] = 0x94; fr[1] = 0xC3; fr[2] = t >> 8; fr[3] = t & 0xFF; memcpy(fr + 4, tr, t);
    ok = usbWriteAll(fr, t + 4);
    apiPump(1500); usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300);
    memset(in, 0, sizeof(in)); memset(c, 0, sizeof(c)); memset(adm, 0, sizeof(adm)); memset(dat, 0, sizeof(dat)); memset(pkt, 0, sizeof(pkt)); memset(tr, 0, sizeof(tr)); memset(fr, 0, sizeof(fr));
  }
  apiMode = false; pin = 0;
  logText(ok ? "[AWARIA] Bluetooth wezla: staly PIN awaryjny ustawiony (liczony z hasla strony Pico: wyslij_firmware.py --pokaz-pin)\n"
             : "[AWARIA] Nie udalo sie ustawic PIN-u Bluetooth (wezel nie odpowiada przez API)\n");
}

// Od 1.04.e (rdzen 1, reqCmd 12): ustawienia z kopii (chunkBuf: [2 B dlugosci][ramka FromRadio]...) do wezla przez API.
// Config: bez sessionkey (9) i device_ui (10); node_info -> set_owner (User). Jedna transakcja begin/commit - jeden restart wezla.
void kopiaPrzywrocC1() {
  uint16_t n = kpN; uint8_t* m = (uint8_t*)malloc(1600); bool ok = m && n && apiConnect() && apiNodeNum; uint8_t ile = 0;
  auto wyslij = [&](uint32_t pole, const uint8_t* d, size_t l) -> bool {   // d == nullptr: pole bool = true
    if (l > 340) return false;
    uint8_t *adm = m, *dat = m + 400, *pkt = m + 800, *fr = m + 1200; size_t a = 0, dd = 0, k = 0, t = 0;
    a += putVar(adm, (pole << 3) | (d ? 2 : 0)); if (d) { a += putVar(adm + a, l); memcpy(adm + a, d, l); a += l; } else adm[a++] = 1;
    dat[dd++] = 0x08; dat[dd++] = 0x06; dat[dd++] = 0x12; dd += putVar(dat + dd, a); memcpy(dat + dd, adm, a); dd += a;   // ADMIN_APP
    pkt[k++] = 0x15; put32(pkt + k, apiNodeNum); k += 4;
    pkt[k++] = 0x22; k += putVar(pkt + k, dd); memcpy(pkt + k, dat, dd); k += dd;
    pkt[k++] = 0x35; put32(pkt + k, 0x51000000 | (millis() & 0x00FFFFFF)); k += 4;
    fr[4] = 0x0A; t = 1; t += putVar(fr + 4 + t, k); memcpy(fr + 4 + t, pkt, k); t += k;
    fr[0] = 0x94; fr[1] = 0xC3; fr[2] = t >> 8; fr[3] = t & 0xFF;
    bool w = usbWriteAll(fr, t + 4); apiPump(250); return w;
  };
  if (ok) {
    rstWezlaMs = millis() | 1;                         // restart po commit - planowany
    ok = wyslij(64, nullptr, 0);                       // begin_edit_settings
    for (size_t o = 0; ok && o + 2 <= n;) {
      uint16_t l = (chunkBuf[o] << 8) | chunkBuf[o + 1]; const uint8_t *p = chunkBuf + o + 2, *e = p + l; o += 2 + l; if (o > n) break;
      while (p < e) {
        uint64_t tag; if (!pbVarint(p, e, tag)) break;
        if ((tag & 7) == 0) { uint64_t v; if (!pbVarint(p, e, v)) break; continue; }
        if ((tag & 7) != 2) break;
        uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) break;
        const uint8_t *q = p, *qe = p + L; p += L; uint32_t f = tag >> 3, pole = 0;
        if (f == 5) { const uint8_t* r = q; uint64_t t2; if (pbVarint(r, qe, t2) && (t2 >> 3) != 9 && (t2 >> 3) != 10) pole = 34; }
        else if (f == 9) pole = 35; else if (f == 10) pole = 33;
        else if (f == 4) { while (q < qe) { uint64_t t2; if (!pbVarint(q, qe, t2)) break;
            if ((t2 >> 3) == 2 && (t2 & 7) == 2) { uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break; qe = q + L2; pole = 32; break; }
            if (!pbSkip(q, qe, t2 & 7)) break; } }
        if (pole) { if (wyslij(pole, q, qe - q)) ile++; else ok = false; }
        break;
      }
    }
    if (ok) ok = wyslij(65, nullptr, 0);               // commit_edit_settings - zapis i restart wezla
    apiPump(1500); usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300);
  }
  apiMode = false;
  if (m) { memset(m, 0, 1600); free(m); }
  memset(chunkBuf, 0, n); kpIle = ile; kpWynik = ok ? 1 : -1; kpN = 0; kpKoniec = true;
}

// Rozlaczenie API i czekanie na restart wezla (linia "Use nodenum" w logu)
bool apiWaitReboot(uint32_t prevNode) {
  crumb(CR_REBOOTWAIT);
  apiPump(1500);
  usbWriteAll(API_DISC, sizeof(API_DISC));
  apiPump(300);
  apiMode = false;
  uint32_t t0 = millis(); bool cisza = false; nodeBootSeen = false;
  while (millis() - t0 < 15000 && !logNodeNum) {
    apiPump(100);
    // wezel juz wystartowal (ESP-ROM), a USB zamilklo na 4 s: restart hosta od razu - wczesny restart sie udaje,
    // pozny (po kilkudziesieciu s ciszy) potrafil zawiesic rdzen 1 (testy 0.56 i 0.62)
    if (nodeBootSeen && lastRxMs && millis() - lastRxMs > 4000) { cisza = true; break; }
  }
  if (!logNodeNum) {                                   // logi stanely - odzyskanie USB i odczyt numeru przez API
    logText(cisza ? "[CFG] Po restarcie wezla USB milczy 4 s - restart hosta od razu\n" : "[CFG] Brak logow po restarcie wezla\n");
    wnbOdRazu = cisza;
    if (!waitNodeBoot()) return false;
    apiPump(5000);
    if (!logNodeNum) {
      if (!apiConnect()) { logText("[CFG] Wezel nie odpowiada po restarcie\n"); apiMode = false; return false; }
      logNodeNum = apiNodeNum;
      usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); apiMode = false;
    }
  }
  apiPump(1500);                                      // od 0.94: linia "Old node num ... now ..." przychodzi tuz po "Use nodenum"
  logf("[CFG] #C001 %08lX|%s\n", (unsigned long)logNodeNum,
       logNodeNum != prevNode ? " (inny niz przed restartem)" : "");
  return true;
}

// Czeka na start Meshtastic po resecie. Jesli USB milczy (zdarza sie po flashowaniu),
// restartuje host USB - jak odlaczenie i podlaczenie kabla.
// Po resecie wezla: chwila na start, potem restart hosta USB (jak odlaczenie kabla) i czekanie na logi.
// Bez tego odbior z ESP32-S3 czasem staje po starcie nowego programu.
bool waitNodeBoot() {
  crumb(CR_BOOTWAIT);
  bool odRazu = wnbOdRazu; wnbOdRazu = false;          // ustawione przez apiWaitReboot: wezel wystartowal i USB milczy
  lastRxMs = 0;                                      // logNodeNum zerowany przed resetem (runSeqBlocking/rstPulse)
  // Najpierw bez restartu hosta: restart w trakcie wylaczania/wlaczania USB przez startujacy wezel
  // (pierwszy start po kasowaniu) potrafil zawiesic TinyUSB -> watchdog (test 0.40)
  // Start potwierdza linia "Use nodenum" (logNodeNum); same plynace logi tego nie dowodza (Debug log = logi zawsze)
  if (!odRazu) { uint32_t t0 = millis();
    while (millis() - t0 < 10000) {
      apiPump(100);
      if (millis() - t0 > 3000 && cdcIdx != 0xFF && lastRxMs && millis() - lastRxMs < 2000 && (logNodeNum || (nodeBootSeen && millis() - t0 > 6000))) {
        if (logNodeNum) logf("[PICO] #P014 %08lX\n", (unsigned long)logNodeNum);
        else logText("[PICO] #P015\n");
        return true;
      }
    }
    if (cdcIdx != 0xFF && lastRxMs && millis() - lastRxMs < 2000) {
      logText("[PICO] #P016\n");
      return true;
    } }
  for (int k = 0; k < 2; k++) {
    logf("[PICO] Restart hosta USB po starcie wezla%s\n", k ? " (ponownie)" : "");
    restartUsbHost();
    crumb(CR_BOOTWAIT);
    lastRxMs = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 40000) {
      apiPump(100);
      if (cdcIdx != 0xFF && lastRxMs && millis() - lastRxMs < 2000) {
        logText("[PICO] Logi z wezla plyna\n");
        return true;
      }
    }
  }
  logText("[PICO] #P017\n");
  return false;
}

bool sendConfig(File& f, const PkgEnt& en, bool afterFlash);
// Konfiguracja zaszyfrowana (pakiet z serwera): "MTX1" + nonce(16) + szyfrogram + znacznik(32).
// Strumien: blok i = HMAC(Ksz, nonce || i), znacznik = HMAC(Kmac, nonce || szyfrogram) - sprawdzany przed odszyfrowaniem.
static bool cfgxOdszyfruj(File& f, uint32_t pos, uint32_t len, String& err) {
  if (len < 4 + 16 + 32 + 8 || len > 16384) { err = "niepoprawny rozmiar zaszyfrowanej konfiguracji"; return false; }
  String kh = readFileStr(CFGX_KEY_PATH); kh.trim();
  uint8_t ks[32], km[32], tag[32], blk[32];
  if (kh.length() != 128 || !hexBytes(kh.substring(0, 64), ks, 32) || !hexBytes(kh.substring(64), km, 32)) { err = "brak klucza konfiguracji - pobierz pakiet ponownie"; return false; }
  uint8_t* b = (uint8_t*)malloc(len);
  if (!b) { err = "brak pamieci"; return false; }
  if (!f.seek(pos) || f.read(b, len) != len || memcmp(b, "MTX1", 4) != 0) { free(b); err = "uszkodzona zaszyfrowana konfiguracja"; return false; }
  uint32_t cl = len - 20 - 32;
  hmacSha256((const char*)km, 32, (const char*)b + 4, 16 + cl, tag);
  if (!ctEq(hexStr(tag, 32), hexStr(b + len - 32, 32))) { free(b); err = "konfiguracja nie przeszla kontroli (inny piasek / haslo?)"; return false; }
  uint8_t in[20]; memcpy(in, b + 4, 16);
  for (uint32_t o = 0, i = 0; o < cl; o += 32, i++) {
    in[16] = i >> 24; in[17] = i >> 16; in[18] = i >> 8; in[19] = i;
    hmacSha256((const char*)ks, 32, (const char*)in, 20, blk);
    for (uint32_t j = 0; j < 32 && o + j < cl; j++) b[20 + o + j] ^= blk[j];
  }
  File d = LittleFS.open(CFGX_DEC_PATH, "w");
  bool ok = d && d.write(b + 20, cl) == cl;
  if (d) d.close();
  memset(b, 0, len); free(b);
  if (!ok) { LittleFS.remove(CFGX_DEC_PATH); err = "blad zapisu"; return false; }
  return true;
}
// ---- Konfiguracja w pakiecie zaszyfrowana kluczem Pico (od 0.63) ----
// Po weryfikacji pakietu Pico szyfruje w miejscu blok konfiguracji (klucze prywatne, PSK kanalow) - moduł zewnetrznego
// flasha da sie wyjac. Ten sam rozmiar: strumien blok i = HMAC(K, crc|rozmiar|"MTCFPICO"|i), wpis dostaje offset CFGP.
// Klucz K: losowy, tylko w ustawieniach Pico (nigdy nie pokazywany). Integralnosc: CRC pakietu liczone po odszyfrowaniu.
static bool pkgKlucz(uint8_t k[32]) {
  if (cfg.pkgKlucz.length() == 64 && hexBytes(cfg.pkgKlucz, k, 32)) return true;
  for (int i = 0; i < 8; i++) { uint32_t r = rp2040.hwrand32(); memcpy(k + 4 * i, &r, 4); }
  cfg.pkgKlucz = hexStr(k, 32); saveSettings();
  logText("[PICO] Utworzono klucz Pico do szyfrowania konfiguracji w pakietach\n");
  return true;
}
static void cfgpStrumien(const uint8_t k[32], uint32_t crc, uint32_t rozm, uint32_t off, uint8_t* d, size_t n) {
  uint8_t in[20], blk[32]; uint32_t bi = 0xFFFFFFFF;
  memcpy(in, &crc, 4); memcpy(in + 4, &rozm, 4); memcpy(in + 8, "MTCFPICO", 8);
  for (size_t j = 0; j < n; j++) {
    uint32_t p = off + j, b = p / 32;
    if (b != bi) { bi = b; in[16] = b >> 24; in[17] = b >> 16; in[18] = b >> 8; in[19] = b; hmacSha256((const char*)k, 32, (const char*)in, 20, blk); }
    d[j] ^= blk[p % 32];
  }
}
// Szyfrowanie W TRAKCIE ODBIORU (od 0.64): kazdy kawalek przed zapisem. Zmiana gotowego pliku w srodku zmusza
// LittleFS do przepisania calej reszty pliku (kopia przy zapisie) - przy 1,8 MB to ~30 s i watchdog.
// Warunek: naglowek z tabela w pierwszym kawalku (pozycja 0). Inaczej pakiet zostaje jawny (bez szyfrowania).
static struct { bool akt; uint32_t crc, rozm, cp, cl; uint8_t k[32]; } cfgpS;
static void cfgpStart(uint32_t crc, uint32_t rozm) { memset(&cfgpS, 0, sizeof(cfgpS)); cfgpS.akt = pkgKlucz(cfgpS.k); cfgpS.crc = crc; cfgpS.rozm = rozm; }
static bool cfgpStop() { bool z = cfgpS.akt && cfgpS.cl; memset(&cfgpS, 0, sizeof(cfgpS)); return z; }
static void cfgpKawalek(uint8_t* d, size_t n, uint32_t pos) {
  if (!cfgpS.akt) return;
  if (pos == 0) {
    PkgHdr h; cfgpS.cl = 0;
    if (n < sizeof(h)) { cfgpS.akt = false; return; }
    memcpy(&h, d, sizeof(h));
    uint32_t tl = sizeof(h) + h.count * sizeof(PkgEnt);
    if (memcmp(h.magic, "MTPK", 4) || h.count > 8 || n < tl) { cfgpS.akt = false; return; }
    for (int i = 0; i < h.count; i++) {
      PkgEnt e; memcpy(&e, d + sizeof(h) + i * sizeof(PkgEnt), sizeof(e));
      if (e.offset == CFG_OFFSET && e.csize && e.csize <= 16384 && e.dataPos >= tl && e.dataPos + e.csize <= cfgpS.rozm) {
        cfgpS.cp = e.dataPos; cfgpS.cl = e.csize; e.offset = CFGP_OFFSET;
        memcpy(d + sizeof(h) + i * sizeof(PkgEnt), &e, sizeof(e)); break;
      }
    }
    if (!cfgpS.cl) { cfgpS.akt = false; return; }      // brak jawnej konfiguracji (albo CFGX z serwera)
  }
  if (!cfgpS.cl) return;
  uint32_t cp = cfgpS.cp, ce = cfgpS.cp + cfgpS.cl;
  if (pos < ce && pos + n > cp) {
    uint32_t a = pos > cp ? pos : cp, z = pos + n < ce ? pos + n : ce;
    cfgpStrumien(cfgpS.k, cfgpS.crc, cfgpS.rozm, a - cp, d + (a - pos), z - a);
  }
}
// Odszyfrowanie bloku CFGP do pliku tymczasowego (jak konfiguracja z serwera)
static bool cfgpOdszyfruj(File& f, const PkgEnt& en, String& err) {
  String exp = readFileStr(PKG_OK_PATH); exp.trim();
  uint32_t crc = strtoul(exp.c_str(), nullptr, 16), rozm = f.size();
  if (!exp.length() || !en.csize || en.csize > 16384) { err = "brak danych do odszyfrowania konfiguracji"; return false; }
  uint8_t k[32];
  if (!(cfg.pkgKlucz.length() == 64 && hexBytes(cfg.pkgKlucz, k, 32))) { err = "brak klucza Pico - konfiguracja zaszyfrowana na innym Pico, wyslij pakiet ponownie"; return false; }
  uint8_t* b = (uint8_t*)malloc(en.csize); if (!b) { err = "brak pamieci"; return false; }
  bool ok = f.seek(en.dataPos) && f.read(b, en.csize) == (int)en.csize;
  if (ok) cfgpStrumien(k, crc, rozm, 0, b, en.csize);
  memset(k, 0, 32);
  if (ok && memcmp(b, "MTCF", 4)) { ok = false; err = "konfiguracja zaszyfrowana kluczem innego Pico - wyslij pakiet ponownie"; }
  else if (!ok) err = "odczyt konfiguracji z pakietu";
  if (ok) { File d = LittleFS.open(CFGX_DEC_PATH, "w"); ok = d && d.write(b, en.csize) == en.csize; if (d) d.close(); if (!ok) err = "blad zapisu"; }
  memset(b, 0, en.csize); free(b);
  return ok;
}
bool sendConfigAny(File& f, const PkgEnt& en, bool afterFlash) {
  if (en.offset != CFGX_OFFSET && en.offset != CFGP_OFFSET) return sendConfig(f, en, afterFlash);
  String err;
  if (!(en.offset == CFGP_OFFSET ? cfgpOdszyfruj(f, en, err) : cfgxOdszyfruj(f, en.dataPos, en.csize, err))) { LittleFS.remove(CFGX_DEC_PATH); return cfgFail(err.c_str()); }
  File d = LittleFS.open(CFGX_DEC_PATH, "r");
  PkgEnt e2 = en; e2.offset = CFG_OFFSET; e2.dataPos = 0; e2.size = e2.csize = d ? d.size() : 0;
  bool ok = d && sendConfig(d, e2, afterFlash);
  if (d) d.close();
  LittleFS.remove(CFGX_DEC_PATH);                        // odszyfrowana konfiguracja nie zostaje na Pico
  return ok;
}
bool sendConfig(File& f, const PkgEnt& en, bool afterFlash) {
  struct __attribute__((packed)) { char magic[4]; uint8_t ver, count; uint16_t res; char name[40]; } ch;
  if (!f.seek(en.dataPos) || f.read((uint8_t*)&ch, sizeof(ch)) != sizeof(ch) ||
      memcmp(ch.magic, "MTCF", 4) != 0 || ch.ver != 2) return cfgFail("niepoprawny blok konfiguracji (zbuduj pakiet nowym skryptem)");
  ch.name[39] = 0;

  if (cdcIdx == 0xFF) return cfgFail("brak ESP32-S3 na USB");

  if (!apiConnect()) return cfgFail("wezel nie odpowiada w trybie API");
  logf("[CFG] #C002 %08lX|%lu|%s|%u\n",
       (unsigned long)apiNodeNum, (unsigned long)apiFrames, ch.name, ch.count);

  static uint8_t buf[520];
  int okCnt = 0, badCnt = 0;
  for (int i = 0; i < ch.count; i++) {
    struct __attribute__((packed)) { uint8_t flags, nameLen; uint16_t toOff, idOff, len; } fh;
    char nm[41] = {0};
    if (f.read((uint8_t*)&fh, sizeof(fh)) != sizeof(fh) || fh.len > sizeof(buf) || fh.len < 8 || fh.nameLen > 40 ||
        4u + fh.toOff + 4u > fh.len || 4u + fh.idOff + 4u > fh.len || f.read(buf, fh.len) != fh.len ||
        f.read((uint8_t*)nm, fh.nameLen) != fh.nameLen) return cfgFail("uszkodzona ramka");
    put32(buf + 4 + fh.toOff, apiNodeNum);
    uint32_t id0 = buf[4 + fh.idOff] | (buf[5 + fh.idOff] << 8) | (buf[6 + fh.idOff] << 16) | ((uint32_t)buf[7 + fh.idOff] << 24);
    bool last = (i == ch.count - 1);
    bool restart = (fh.flags & 0x02) && !last;
    if (last || restart) logNodeNum = 0;                // commit -> restart wezla
    fwSet(92 + 7 * (i + 1) / ch.count, "Konfiguracja %d/%d: %s", i + 1, ch.count, nm);
    crumb(CR_CFG, i + 1);

    // Wyslanie z potwierdzeniem; bez potwierdzenia - do 3 prob (z nowym id). Commit wysylany raz.
    bool acked = false;
    for (int proba = 0; proba < 3 && !acked; proba++) {
      uint32_t id = id0 ^ ((uint32_t)proba << 24);
      put32(buf + 4 + fh.idOff, id);
      ackId = 0;
      if (!usbWriteAll(buf, fh.len)) return cfgFail("zapis USB");
      uint32_t t1 = millis();
      while (millis() - t1 < ACK_TIMEOUT_MS && ackId != id) apiPump(20);
      if (ackId == id) {
        acked = true;
        if (ackErr && proba > 0) {     // pierwsza proba zwykle doszla, tylko potwierdzenie sie spoznilo
          okCnt++;
          logf("[CFG] #C003 %d|%s|%u\n", i + 1, nm, ackErr);
        }
        else if (ackErr == 8) {          // NO_RESPONSE: komenda przyjeta, wezel nie odeslal odpowiedzi (np. region LoRa)
          okCnt++; logf("[CFG] #C004 %d|%s\n", i + 1, nm);
        }
        else if (ackErr) { badCnt++; logf("[CFG] %d. %s: ODRZUCONE przez wezel (blad %u)\n", i + 1, nm, ackErr); }
        else okCnt++;
      } else if (last || restart) break;
      else logf("[CFG] %d. %s: brak potwierdzenia, proba %d/3\n", i + 1, nm, proba + 1);
    }
    if (!acked) {
      if (last || restart) logf("[CFG] #C005 %d|%s\n", i + 1, nm);
      else { badCnt++; logf("[CFG] %d. %s: NIE DOSZLO\n", i + 1, nm); }
    }
    apiPump(150);
    if (restart) {                                       // dalsze komendy dopiero po restarcie
      fwSet(fwPct, "Czekam na restart wezla przed kolejnymi komendami");
      uint32_t prev = apiNodeNum;
      if (!apiWaitReboot(prev)) return cfgFail("wezel nie wystartowal po zapisie");
      apiPump(10000);
      if (!apiConnect()) return cfgFail("brak API po restarcie");
    }
  }
  logf("[CFG] Potwierdzone komendy: %d/%d, nieudane: %d\n", okCnt, ch.count, badCnt);
  fwSet(99, "Konfiguracja wyslana, czekam na restart wezla");
  apiWaitReboot(apiNodeNum);
  if (badCnt) { char m[48]; snprintf(m, sizeof(m), "%d z %d komend nie przeszlo", badCnt, ch.count); return cfgFail(m); }
  return true;
}

// Raport LoRa po wgraniu (na kanale komend), wysylany z opoznieniem przez rdzen 1
String fwVersionFromPkg() {
  String l = infoLine(readFileStr(PKG_INFO_PATH), "firmware:");
  if (l.length() < 11) return String("?");
  l = l.substring(10); int sp = l.indexOf(' '); return sp > 0 ? l.substring(0, sp) : l;
}
void queueLora(const String& txt, uint32_t delayMs, bool needName) {
  bool ok = false;
  mutex_enter_blocking(&loraQMtx);
  if (loraQn < sizeof(loraQ) / sizeof(loraQ[0])) {
    LoraMsg& m = loraQ[loraQn++];
    String t = (cfg.nazwa != MDNS_NAME && txt.startsWith("PICO:")) ? "PICO " + cfg.nazwa + ":" + txt.substring(5) : txt;   // kilka Pico w sieci - kto pisze
    for (int i = 0; i < 8; i++) if (cfg.krt[i].length()) t.replace(KRT_DEF[i], i == lcIdx ? cfg.krt[i] : String("?"));   // zmienione nazwy: w odpowiedzi ta uzyta, poza nia "?"
    strncpy(m.txt, t.c_str(), sizeof(m.txt) - 1); m.txt[sizeof(m.txt) - 1] = 0;
    m.born = millis(); m.at = m.born + delayMs; m.needName = needName; ok = true;
  }
  mutex_exit(&loraQMtx);
  if (!ok) logText("[PICO] Kolejka LoRa pelna - wiadomosc pominieta\n");
  else if (delayMs) logf("[PICO] Wiadomosc LoRa za %lu s: %s\n", (unsigned long)(delayMs / 1000), needName ? "start wezla" : txt.c_str());
}
void queueLoraReport(const String& txt, uint32_t delayMs) { queueLora(txt, delayMs); }
// Czas startu Pico (= wlaczenia zasilania wezla)
String bootTimeStr() {
  uint32_t up = millis() / 1000; char b[48];
  if (timeFromNtp()) { time_t t = time(nullptr) - up; struct tm tmv; localtime_r(&t, &tmv); strftime(b, sizeof(b), "%Y-%m-%d %H:%M", &tmv); return b; }
  if (nodeTimeOk) {
    uint32_t sec = (nodeTodSec + (millis() - nodeTodMs) / 1000 + 86400 - up % 86400) % 86400;
    snprintf(b, sizeof(b), "o %02lu:%02lu (data nieznana)", (unsigned long)(sec / 3600), (unsigned long)(sec / 60 % 60)); return b;
  }
  return String("(czas nieznany, ") + String(up / 60) + " min temu)";
}
// Wysylanie kolejki (rdzen 1): najwczesniej zaplanowana wiadomosc, co najmniej 5 s odstepu
void loraQService() {
  static uint32_t lastSent = 0;
  if (!loraQn || seq || (fwState == 1 && !loraQPrzedFlash) || millis() - lastSent < 5000) return;
  int best = -1; LoraMsg m;
  mutex_enter_blocking(&loraQMtx);
  for (int i = 0; i < loraQn; i++) if (best < 0 || (int32_t)(loraQ[i].at - loraQ[best].at) < 0) best = i;
  m = loraQ[best];
  bool due = (int32_t)(millis() - m.at) >= 0;
  bool drop = due && cdcIdx == 0xFF && millis() - m.at > 900000;     // 15 min bez wezla - porzuc
  bool go = due && (cdcIdx != 0xFF || drop);
  if (go) { for (int i = best + 1; i < loraQn; i++) loraQ[i - 1] = loraQ[i]; loraQn--; }
  mutex_exit(&loraQMtx);
  if (!go) return;
  if (drop) { logText("[PICO] Wiadomosc LoRa porzucona - brak wezla na USB\n"); return; }
  if (m.needName) {                                      // tresc z wersja firmware odczytana teraz z wezla
    if (!apiConnect()) { apiMode = false; logText("[PICO] WERSJE: wezel nie odpowiada\n"); lastSent = millis(); return; }
    String t = m.txt; t.replace("%FW%", nodeFw[0] ? nodeFw : "nieznana");
    apiSendText(cfg.ch, t.c_str(), true);
  } else apiSendText(cfg.ch, m.txt);
  lastSent = millis();
}
// Raport o wlaczeniu zasilania: odliczanie 2 min od polaczenia z wezlem, potem nazwa wezla (API)
// i czekanie do 8 min na date z NTP albo z sieci LoRa (rx_time pakietow); potem wysylka tak czy inaczej
void bootReportService() {
  static uint8_t st = 0, tries = 0; static uint32_t t0 = 0;
  if (!bootReportWanted || st == 3 || fwState == 1 || seq) return;
  if (st == 0) {
    if (!heltecMounted || cdcIdx == 0xFF) return;
    st = 1; t0 = millis(); logText("[PICO] Wezel podlaczony - raport o wlaczeniu zasilania za 2 min\n"); return;
  }
  if (st == 1) {
    if (millis() - t0 < BOOT_REPORT_MS) return;
    if (!apiConnect()) {
      apiMode = false;
      if (++tries >= 10) { st = 3; logText("[PICO] Raport o zasilaniu: wezel nie odpowiada - rezygnuje\n"); }
      else t0 = millis() - BOOT_REPORT_MS + 60000;            // ponow za minute
      return;
    }
    st = 2; t0 = millis();
    if (!timeFromNtp()) logText("[PICO] Raport o zasilaniu: czekam na date z sieci LoRa (max 8 min)\n");
  }
  if (st == 2) {
    if (!timeFromNtp() && millis() - t0 < 480000) return;
    char id[12]; snprintf(id, sizeof(id), "!%08lx", (unsigned long)apiNodeNum);
    String who = nodeLong[0] ? String("'") + nodeLong + "' (" + (nodeShort[0] ? String(nodeShort) + ", " : String("")) + id + ")" : String(id);
    // od 1.00.j: "i wezel" tylko gdy Pico widzialo start wezla. Bez tego nic nie przesadzamy: wezel mogl dzialac dalej
    // (zanik samego Pico, test 17.12) albo wystartowac, zanim Pico podnioslo host USB
    queueLora(wezStartWidziany ? String("PICO: podano zasilanie - Pico i wezel ") + who + " wystartowaly " + bootTimeStr()
                               : String("PICO: Pico wystartowalo po zaniku zasilania ") + bootTimeStr() + ", wezel " + who + " odpowiada", 0);
    st = 3;
  }
}

// Wysyla sama konfiguracje zapisana w pakiecie (przycisk na stronie / skrypt)
bool configFromPackage() {
  fwState = 1;
  fwSet(0, "Wysylanie konfiguracji z pakietu");
  if (brActive) return cfgFail("port wezla 4403 zajety - rozlacz klienta albo PORT_WEZLA:0");
  if (!pkgCrcOk()) {                                    // pamiec flash Pico mogla uszkodzic pakiet od czasu odbioru
    logText("[PICO] Pakiet USZKODZONY w pamieci Pico (CRC niezgodne) - konfiguracja nie wyslana\n");
    return cfgFail("pakiet uszkodzony w pamieci Pico (CRC) - wyslij/pobierz ponownie");
  }
  File f = fsP(PKG_PATH).open(PKG_PATH, "r");
  if (!f) return cfgFail("brak pakietu na Pico");
  PkgHdr h;
  if (f.read((uint8_t*)&h, sizeof(h)) != sizeof(h) || memcmp(h.magic, "MTPK", 4) != 0 || h.count > 8) {
    f.close(); return cfgFail("niepoprawny pakiet");
  }
  PkgEnt e; bool found = false;
  for (int i = 0; i < h.count && !found; i++)
    if (f.read((uint8_t*)&e, sizeof(e)) == sizeof(e) && (e.offset == CFG_OFFSET || e.offset == CFGX_OFFSET || e.offset == CFGP_OFFSET)) found = true;
  if (!found) { f.close(); return cfgFail("w pakiecie nie ma konfiguracji"); }
  bool ok = sendConfigAny(f, e, false);
  f.close();
  if (ok) { wlascOpMs = 0; fabrTrwa = false; }                              // od 1.02.t: konfiguracja przywrocona z Pico - koniec wstrzymania obrony po ustawieniach fabrycznych
  queueLoraReport(ok ? String("PICO: konfiguracja wgrana OK") : String("PICO: BLAD konfiguracji - ") + fwMsg, LORA_REPORT_CFG_MS);
  if (!ok) return false;
  noteNodeInfo(false, true, false);
  fwSet(100, "KONFIGURACJA WYSLANA");
  fwState = 2;
  return true;
}

// Ponowna kontrola CRC pakietu tuz przed wgraniem (pakiet mogl lezec na Pico kilka dni)
bool pkgCrcPlik(const char* sc, uint32_t expCrc, uint32_t* ile);
bool pkgCrcOk() {
  String exp = readFileStr(PKG_OK_PATH); exp.trim();
  if (!exp.length()) return false;
  return pkgCrcPlik(PKG_PATH, strtoul(exp.c_str(), nullptr, 16), nullptr);
}
// CRC pakietu w postaci jawnej (wpis CFGP jako CFG, konfiguracja odszyfrowana w locie); ile = liczba bajtow pliku
bool pkgCrcPlik(const char* sc, uint32_t expCrc, uint32_t* ile) {
  static uint8_t vb[1024];
  if (ile) *ile = 0;
  File f = fsP(sc).open(sc, "r"); if (!f) return false;
  uint32_t rozm = f.size();
  // naglowek + tabela: wpis CFGP liczony jako CFG (postac jawna); dane konfiguracji odszyfrowane w locie
  uint32_t cp = 0, cl = 0; uint8_t k[32]; bool szyfr = false;
  size_t hl = 0; PkgHdr h;
  if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && !memcmp(h.magic, "MTPK", 4) && h.count <= 8) {
    memcpy(vb, &h, sizeof(h)); hl = sizeof(h);
    for (int i = 0; i < h.count; i++) {
      PkgEnt e; if (f.read((uint8_t*)&e, sizeof(e)) != sizeof(e)) break;
      if (e.offset == CFGP_OFFSET) { szyfr = true; cp = e.dataPos; cl = e.csize; e.offset = CFG_OFFSET; }
      memcpy(vb + hl, &e, sizeof(e)); hl += sizeof(e);
    }
  }
  if (szyfr && !(cfg.pkgKlucz.length() == 64 && hexBytes(cfg.pkgKlucz, k, 32))) { f.close(); return false; }
  uint32_t crc = crc32Calc(0xFFFFFFFF, vb, hl), pos = hl; size_t n;
  f.seek(hl);
  while ((n = f.read(vb, sizeof(vb))) > 0) {
    if (szyfr && pos < cp + cl && pos + n > cp) {
      uint32_t a = pos > cp ? pos : cp, z = (pos + n < cp + cl) ? pos + n : cp + cl;
      cfgpStrumien(k, expCrc, rozm, a - cp, vb + (a - pos), z - a);
    }
    crc = crc32Calc(crc, vb, n); pos += n; core1Beat = millis();
    if (get_core_num() == 0) rp2040.wdt_reset();
  }
  f.close(); memset(k, 0, 32);
  if (ile) *ile = pos;
  return (~crc) == expCrc;
}
// ---- Wersje (od 0.29): wgrywanie tylko tej samej albo nowszej wersji; starsza tylko z wlaczonym downgrade (24 h, jednorazowo).
// Porownanie liczbowe kolejnych czesci: 2.8.3.f99f888 -> 2, 8, 3 (skrot commita pomijany); 0.29 < 0.30 < 1.0.
int verCmp(const String& a, const String& b) {
  unsigned ia = 0, ib = 0;
  for (int k = 0; k < 5; k++) {
    long x = 0, y = 0; bool ha = false, hb = false;
    while (ia < a.length() && isdigit(a[ia])) { x = x * 10 + (a[ia] - '0'); ia++; ha = true; }
    while (ib < b.length() && isdigit(b[ib])) { y = y * 10 + (b[ib] - '0'); ib++; hb = true; }
    if (!ha && !hb) break;
    if (x != y) return x < y ? -1 : 1;
    bool da = ia < a.length() && a[ia] == '.', db = ib < b.length() && b[ib] == '.';
    if (da) ia++; else ia = a.length();
    if (db) ib++; else ib = b.length();
  }
  return 0;
}
bool downgradeOk() {
  time_t t = time(nullptr);
  return cfg.dgDo && t > 1700000000 && (uint32_t)t < cfg.dgDo;
}
void downgradeUstaw(bool wl) {
  time_t t = time(nullptr);
  cfg.dgDo = (wl && t > 1700000000) ? (uint32_t)t + 86400UL : 0;
  saveSettings();
}
String downgradeTxt() {
  if (!downgradeOk()) return "wylaczony";
  time_t t = cfg.dgDo; struct tm tmv; localtime_r(&t, &tmv);
  char b[40]; strftime(b, sizeof(b), "DOZWOLONY do %d.%m %H:%M", &tmv); return b;
}
// Poprawny format wersji przed zapamietaniem: "2.7.15" + opcjonalnie ".hash" / "-alpha" (max 40 znakow)
bool wersjaPoprawna(const String& v) {
  if (v.length() < 5 || v.length() > 40 || !isdigit(v[0])) return false;
  int grupy = 0, i = 0, n = v.length();
  while (grupy < 3) {
    int st = i; while (i < n && isdigit(v[i])) i++;
    if (i == st || i - st > 4) return false;           // pusta albo za dluga liczba
    grupy++;
    if (grupy < 3) { if (i >= n || v[i] != '.') return false; i++; }
  }
  for (; i < n; i++) if (!isalnum(v[i]) && v[i] != '.' && v[i] != '-' && v[i] != '_') return false;
  return true;
}
// Sprawdzenie przed wgraniem: starsza wersja -> odmowa, chyba ze downgrade wlaczony (wtedy zuzyty)
bool wersjaDozwolona(const String& nowa, const String& obecna, const char* co, String& err) {
  if (!nowa.length() || nowa == "?" || !obecna.length()) {
    logf("[PICO] %s: nie mozna porownac wersji (nowa '%s', obecna '%s') - przepuszczam\n", co, nowa.c_str(), obecna.c_str());
    return true;
  }
  if (verCmp(nowa, obecna) >= 0) return true;
  if (downgradeOk()) {
    logf("[PICO] %s: DOWNGRADE %s -> %s (przelacznik wlaczony - teraz zuzyty)\n", co, obecna.c_str(), nowa.c_str());
    downgradeUstaw(false);
    return true;
  }
  err = String(co) + " " + nowa + " jest starszy niz obecny " + obecna + " - aby wgrac: DOWNGRADE:TAK (LoRa) albo przycisk na stronie";
  logf("[PICO] Odrzucono: %s\n", err.c_str());
  return false;
}

// ---- Kontrola plytki (od 0.46): firmware z pakietu (platformioTarget, np. heltec-v4) musi byc tym samym,
// co zglasza wezel przez API (my_info.pio_env). Wezel nie odpowiada -> ostatnia zapamietana nazwa.
// Inne -> odmowa; jednorazowa zgoda (1 h): strona, skrypt --inna-plytka albo LoRa INNA_PLYTKA:nazwa.
// Ustawienie "Kontrola plytki" (strona/skrypt) wylacza ja na stale - np. po przelozeniu Pico do innego wezla.
const char* PLYTKA_PATH = "/plytka.txt";            // env=<pio_env>\ndev=<device_id>\nhw=<hw_model>
static String plEnv, plDev; static int plHwZ = -1;   // zapamietane (rdzen 0)
static char plZgoda[48] = ""; static volatile uint32_t plZgodaMs = 0;   // zgoda na jedno wgranie innego firmware
String celZLinii(const String& l) {                  // "firmware: 2.8.3.x (heltec-v4), plik ..." -> heltec-v4
  int s0 = l.indexOf("firmware:"); if (s0 < 0) return "";
  int a = l.indexOf('(', s0), b = l.indexOf(')', a + 1); if (a < 0 || b < 0) return "";
  String t = l.substring(a + 1, b); t.trim(); t.toLowerCase();
  if (t == "none" || t.length() > 46) return "";
  return t;
}
String celZPakietu() { return celZLinii(infoLine(readFileStr(PKG_INFO_PATH), "firmware:")); }
void plytkaWczytaj() {
  String s = readFileStr(PLYTKA_PATH), e = infoLine(s, "env="), d = infoLine(s, "dev="), h = infoLine(s, "hw=");
  plEnv = e.length() > 4 ? e.substring(4) : String(""); plDev = d.length() > 4 ? d.substring(4) : String("");
  plHwZ = h.length() > 3 ? h.substring(3).toInt() : -1;
}
static void plytkaZapisz() {
  File o = fsP(PLYTKA_PATH).open(PLYTKA_PATH, "w"); if (!o) return;
  o.printf("env=%s\ndev=%s\nhw=%d\n", plEnv.c_str(), plDev.c_str(), plHwZ); o.close();
}
String plytkaTxt() {
  String p = fsP(PKG_OK_PATH).exists(PKG_OK_PATH) ? celZPakietu() : String("");
  return String("kontrola ") + (cfg.plytka ? "wlaczona" : "WYLACZONA") + "; wezel zglasza " +
         (nodeEnv[0] ? String(nodeEnv) : plEnv.length() ? plEnv + " (zapamietane)" : String("? (brak danych)")) +
         (nodeHw >= 0 ? ", model " + String((int)nodeHw) : String("")) + "; pakiet na Pico: " + (p.length() ? p : String("brak firmware"));
}
void plytkaService() {                               // rdzen 0, co 2 s: zapamietaj, co zglasza wezel
  static uint32_t t = 0; if (millis() - t < 2000) return; t = millis();
  if (!fsReady || fwState == 1 || upActive) return;
  bool zm = false;
  if (nodeEnv[0] && plEnv != nodeEnv) {
    logf("[PICO] Wezel zglasza firmware %s%s\n", nodeEnv, plEnv.length() ? (" (bylo " + plEnv + ")").c_str() : "");
    plEnv = nodeEnv; zm = true;
  }
  if (nodeDev[0] && plDev != nodeDev) {
    if (plDev.length()) logf("[PICO] UWAGA: inny egzemplarz wezla (device_id %s, bylo %s) - wymieniony wezel?\n", nodeDev, plDev.c_str());
    plDev = nodeDev; zm = true;
  }
  if (nodeHw >= 0 && nodeHw != plHwZ) { plHwZ = nodeHw; zm = true; }
  if (zm) plytkaZapisz();
}
bool plytkaZgoda(const String& c0, String& odp) {   // strona, skrypt, LoRa
  String c = c0; c.trim(); c.toLowerCase();
  bool zly = !c.length() || c.length() > 46;
  for (char z : c) if (!isalnum(z) && z != '-' && z != '_' && z != '.') zly = true;
  if (zly) { odp = "nazwa firmware: litery, cyfry, - _ . (np. heltec-v4)"; return false; }
  String p = fsP(PKG_OK_PATH).exists(PKG_OK_PATH) ? celZPakietu() : String("");
  if (p.length() && p != c) { odp = "pakiet na Pico jest dla " + p + " - podaj dokladnie te nazwe"; return false; }
  strlcpy(plZgoda, c.c_str(), sizeof(plZgoda)); plZgodaMs = millis() | 1;
  logf("[PICO] Kontrola plytki: zgoda na jedno wgranie %s (1 h)\n", c.c_str());
  odp = "zgoda na JEDNO wgranie " + c + " przez 1 h";
  return true;
}
// przedOdbiorem: sprawdzenie przy /fw_begin (naglowki od skryptu) - zgoda INNA_PLYTKA nie jest wtedy zuzywana,
// model plytki z naglowka (pHwPodany), bo opisu pakietu jeszcze nie ma.
bool plytkaOk(const String& cel, String& err, int pHwPodany = -2, bool przedOdbiorem = false) {   // pio_env ORAZ hw_model, gdy znane
  if (!cfg.plytka) { if (przedOdbiorem) return true; logf("[PICO] Kontrola plytki wylaczona w ustawieniach - wgrywam %s bez sprawdzenia\n", cel.c_str()); return true; }
  String jest = nodeEnv[0] ? String(nodeEnv) : plEnv;
  String l = pHwPodany == -2 ? infoLine(readFileStr(PKG_INFO_PATH), "plytka_hw:") : String("");
  int pHw = pHwPodany != -2 ? pHwPodany : l.length() > 11 ? l.substring(11).toInt() : -1, wHw = nodeHw >= 0 ? (int)nodeHw : plHwZ;
  bool envZnany = jest.length() > 0, hwZnany = pHw > 0 && wHw >= 0;
  if (!envZnany && !hwZnany) {
    if (przedOdbiorem) return true;
    logf("[PICO] Kontrola plytki: UWAGA - brak nazwy firmware (pio_env) i modelu plytki - wgrywam %s bez sprawdzenia\n", cel.c_str());
    return true;
  }
  if (!nodeEnv[0] && plEnv.length()) logf("[PICO] Kontrola plytki: wezel nie odpowiada - porownuje z zapamietanym %s\n", plEnv.c_str());
  bool envOk = !envZnany || jest == cel, hwOk = !hwZnany || pHw == wHw;
  if (envOk && hwOk) {
    if (przedOdbiorem) return true;
    logf("[PICO] Kontrola plytki: %s - zgodne (nazwa: %s, model: %s)\n", cel.c_str(), envZnany ? "tak" : "brak danych",
         hwZnany ? String(wHw).c_str() : "brak danych");
    return true;
  }
  String co = !envOk ? "wezel " + jest : String("");
  if (!hwOk) co += String(co.length() ? ", " : "") + "model wezla " + String(wHw) + " / pakietu " + String(pHw);
  if (plZgodaMs && millis() - plZgodaMs < 3600000UL && cel == plZgoda) {
    if (przedOdbiorem) return true;                   // zgoda zostaje na wgranie
    plZgodaMs = 0; plZgoda[0] = 0;
    logf("[AUDYT] Kontrola plytki: wgrywam %s mimo niezgodnosci (%s) - jednorazowa zgoda\n", cel.c_str(), co.c_str());
    queueLora("PICO: wgrywam " + cel + " mimo kontroli plytki (" + co + ") - zgoda", 0);
    return true;
  }
  err = "inna plytka: pakiet " + cel + ", " + co + ". Zgoda (1 h, raz): INNA_PLYTKA:" + cel;
  logf("[PICO] Odrzucono%s: %s\n", przedOdbiorem ? " przed odbiorem pakietu (nic nie usunieto)" : "", err.c_str());
  return false;
}

// Usuniecie pakietu firmware z Pico (strona, skrypt --usun-pakiet, LoRa USUN_PAKIET:TAK) - zwalnia miejsce na logi.
// Domyslnie pakiet zostaje jako awaryjne firmware do ponownego wgrania.
bool pakietUsun(String& odp) {
  pklZmiana();
  if (metaInt(1, "pewny=")) { odp = "pakiet jest oznaczony jako pewny - najpierw zdejmij oznaczenie"; return false; }
  if (fwState == 1 || upActive) { odp = "trwa wgrywanie albo odbior pakietu"; return false; }
  if (LittleFS.exists(ETAP_PATH)) { odp = "przerwane wgrywanie - pakiet potrzebny do dokonczenia"; return false; }
  if (!fsP(PKG_PATH).exists(PKG_PATH)) { odp = "na Pico nie ma pakietu"; return false; }
  File f = fsP(PKG_PATH).open(PKG_PATH, "r"); uint32_t kb = f ? f.size() / 1024 : 0; if (f) f.close();
  String opis = infoLine(readFileStr(PKG_INFO_PATH), "firmware:");
  pkgUsunWszedzie();
  if (slot2Jest()) slotyZamien();                     // drugi pakiet (od 0.65) staje sie pierwszym
  loadPkgMode();
  fwState = 0; fwPct = 0; strcpy(fwMsg, "brak");      // wynik ostatniego flashowania dotyczyl usunietego pakietu
  odp = "usuniety pakiet (" + String(kb) + " KB" + (opis.length() ? ", " + opis : String("")) + ") - wiecej miejsca na logi wezla";
  logf("[PICO] Pakiet firmware %s\n", odp.c_str());
  return true;
}
// ---- Lista pakietow i operacje na nich (od 0.65; strona, skrypt --pakiety/--z-pakietu/--oznacz-pewny, LoRa) ----
// Kolejnosc: 1 = ostatnio przyjety, 2 = starszy. kt: "1", "2", "ostatni", "pewny".
static int pkgKolejnosc(int o[2]) {
  bool j1 = fsP(PKG_PATH).exists(PKG_PATH), j2 = slot2Jest();
  if (j1 && j2) { bool p = metaInt(1, "nr=") >= metaInt(2, "nr="); o[0] = p ? 1 : 2; o[1] = p ? 2 : 1; return 2; }
  if (j1) { o[0] = 1; return 1; }
  if (j2) { o[0] = 2; return 1; }
  return 0;
}
static int pkgSlotZ(const String& kt) {
  int o[2], n = pkgKolejnosc(o);
  if (kt == "ostatni" || kt == "1") return n >= 1 ? o[0] : 0;
  if (kt == "2") return n >= 2 ? o[1] : 0;
  if (kt == "pewny") { for (int i = 0; i < n; i++) if (metaInt(o[i], "pewny=")) return o[i]; }
  return 0;
}
static String slotPlik(int s, int i) {                  // i: 0 pakiet, 1 znacznik OK, 2 opis
  const char* a[3] = { PKG_PATH, PKG_OK_PATH, PKG_INFO_PATH };
  if (s == 1) { if (i == 2) return readFileStr(PKG_INFO_PATH); return fsP(a[i]).exists(a[i]) ? "1" : ""; }
  if (i == 2) { File f = XfFS.open(S2P[2], "r"); String t = f ? f.readString() : String(""); if (f) f.close(); return t; }
  return XfFS.exists(S2P[i]) ? "1" : "";
}
static bool slotPelny(const String& info) {            // pelna instalacja z OTA i konfiguracja
  return infoLine(info, "tryb:").indexOf("pelna") >= 0 && infoLine(info, "ota:").length() && infoLine(info, "konfiguracja:").length();
}
static bool pklSwiezy = false;                       // strona po zmianie stanu albo klik "odswiez": lista na pewno z ukladu
String pakietLista(bool krotka) {                       // wiersze: nr|pewny|wgrany|flagi(P pelny,O ota,C konf.,A aktualizacja,T tylko OTA)|opis
  static String ost[2]; static uint32_t gen[2] = {0, 0}, ms[2] = {0, 0};   // od 0.79: lista z pamieci, dopoki pakiety sie nie zmienily (odczyt z ukladu trwa)
  int k = krotka ? 1 : 0;
  if (fwState == 1 || upActive) return (!k && !gen[k]) ? String("#") : ost[k];   // odbior, CRC, wgrywanie, konfiguracja - tylko lista z pamieci; od 0.97.b: "#" = jeszcze nie policzona (strona: po zakonczeniu)
  if (gen[k] == pklGen && millis() - ms[k] < 600000UL && !pklSwiezy) return ost[k];
  pklSwiezy = false; gen[k] = pklGen; ms[k] = millis();
  String& w = ost[k]; w = "";
  int o[2], n = pkgKolejnosc(o);
  for (int i = 0; i < n; i++) {
    int s = o[i]; String info = slotPlik(s, 2), fw = infoLine(info, "firmware:"), tr = infoLine(info, "tryb:"), ut = infoLine(info, "pakiet utworzony:");
    int c = fw.indexOf(", plik"); if (c > 0) fw = fw.substring(0, c);
    File f = (s == 1 ? fsP(PKG_PATH) : XfFS).open(s == 1 ? PKG_PATH : S2P[0], "r"); uint32_t kb = f ? f.size() / 1024 : 0; if (f) f.close();
    bool pew = metaInt(s, "pewny="), wgr = metaInt(s, "wgrany=");
    if (krotka) { String v = fw.length() > 10 ? fw.substring(10) : String("?"); int sp = v.indexOf(' '); if (sp > 0) v = v.substring(0, sp);
      w += String(w.length() ? "; " : "") + (i + 1) + ") " + v + (tr.indexOf("pelna") >= 0 ? " pelny" : "") + (pew ? " PEWNY" : "") + (wgr ? " wgrany" : ""); continue; }
    String op = String(i == 0 ? "ostatni" : "starszy") + (pew ? ", PEWNY" : "") + " - " + (fw.length() > 10 ? fw.substring(10) : String("bez firmware")) +
                (tr.length() > 6 ? ", " + tr.substring(6) : String("")) + (ut.length() > 18 ? ", utworzony " + ut.substring(18) : String("")) +
                ", " + kb + " KB" + (wgr ? ", wgrany OK" : "") + (slotPlik(s, 1).length() ? "" : ", NIEKOMPLETNY") +
                (s == 1 && !pkgNaXf ? ", flash wewnetrzny" : "");
    String fl = String(slotPelny(info) ? "P" : "") + (infoLine(info, "ota:").length() ? "O" : "") + (infoLine(info, "konfiguracja:").length() ? "C" : "") +
                (tr.indexOf("aktualizacja") >= 0 ? "A" : "") + (tr.indexOf("tylko OTA") >= 0 ? "T" : "") + (infoLine(info, "podzial:").length() ? "U" : "");
    w += String(i + 1) + "|" + (pew ? "1" : "0") + "|" + (wgr ? "1" : "0") + "|" + fl + "|" + op + "\n";
  }
  return w;
}
// Wynik: 0 OK, 1 odmowa, 2 potrzebne potwierdzenie (oznaczenie pakietu, ktory nie byl wgrany w calosci)
int pakietAkcjaK(const String& kt, const String& co, bool wymus, String& odp) {
  if (fwState == 1 || upActive) { odp = "trwa wgrywanie albo odbior pakietu"; return 1; }
  int s = pkgSlotZ(kt);
  if (!s) { odp = kt == "pewny" ? "zaden pakiet nie jest oznaczony jako pewny" : "nie ma takiego pakietu (lista: --pakiety)"; return 1; }
  if (co == "usun") {
    if (metaInt(s, "pewny=")) { odp = "pakiet jest oznaczony jako pewny - najpierw zdejmij oznaczenie"; return 1; }
    if (s == 2) { String fw = infoLine(slotPlik(2, 2), "firmware:"); int c = fw.indexOf(", plik"); if (c > 0) fw = fw.substring(0, c);
      slot2Usun(); odp = "pakiet usuniety (" + fw + ")"; logf("[PICO] %s\n", odp.c_str()); return 0; }
    return pakietUsun(odp) ? 0 : 1;
  }
  if (s == 2 && !slotyZamien()) { odp = "nie mozna przelaczyc pakietu (zewnetrzny flash)"; return 1; }
  String info = readFileStr(PKG_INFO_PATH);
  if (co == "pewny" || co == "odznacz") {
    if (co == "odznacz" && !metaInt(1, "pewny=")) { odp = "pakiet " + kt + " nie byl oznaczony jako pewny"; return 1; }
    if (co == "pewny") {
      if (!pkgNaXf) { odp = "pakiet pewny tylko na zewnetrznym flashu"; return 1; }
      if (!slotPelny(info)) { odp = "pewny moze byc tylko pelny pakiet (factory + OTA + konfiguracja)"; return 1; }
      if (!metaInt(1, "wgrany=")) {
        String v = fwVersionFromPkg(), nw = nodeFw[0] ? String(nodeFw) : cfg.fwOst, err;
        if (!wymus) { odp = "ten pakiet nie byl wgrany w calosci z Pico"; return 2; }
        if (v != nw) { odp = "wersja na wezle (" + (nw.length() ? nw : String("nieznana")) + ") inna niz w pakiecie (" + v + ")"; return 1; }
        String cel = celZPakietu(); if (cel.length() && !plytkaOk(cel, err)) { odp = err; return 1; }
      }
      if (slot2Jest() && metaInt(2, "pewny=")) metaZapisz(2, metaInt(2, "nr="), metaInt(2, "wgrany="), false);
    }
    metaZapisz(1, metaInt(1, "nr="), metaInt(1, "wgrany="), co == "pewny");
    odp = co == "pewny" ? "pakiet oznaczony jako pewny (zostaje przy nowych pakietach)" : "zdjete oznaczenie pewny";
    logf("[PICO] Pakiet %s: %s\n", fwVersionFromPkg().c_str(), odp.c_str()); return 0;
  }
  if (!fsP(PKG_OK_PATH).exists(PKG_OK_PATH)) { odp = "pakiet niekompletny lub niezweryfikowany"; return 1; }
  if (!heltecMounted) { odp = "ESP32-S3 nie jest podlaczony"; return 1; }
  if (co == "ota" && infoLine(info, "ota:").length() == 0) { odp = "w pakiecie nie ma OTA"; return 1; }
  if (co == "update" && infoLine(info, "podzial:").length() == 0) { odp = "pakiet bez osobnego obrazu programu (utworz go skryptem 0.66+)"; return 1; }
  if (co != "wgraj" && co != "ota" && co != "cfg" && co != "update" && co != "prog") { odp = "nieznana operacja"; return 1; }
  if (co == "prog" && infoLine(info, "tryb:").indexOf("aktualizacja") < 0) { odp = "sam program bez konfiguracji: tylko pakiet aktualizacji (pelna instalacja zawsze z konfiguracja)"; return 1; }
  if (co == "update" || co == "ota") {                  // sam program / samo OTA: rozklad partycji wezla musi byc ten sam
    String pp = infoLine(info, "partycje:"), pw; { File f = (xfStan == 1 ? XfFS : LittleFS).open(WEZEL_PART, "r"); if (f) { pw = f.readString(); f.close(); } } pw.trim();
    if (pp.length() && pw.length() && pp != pw) { odp = "rozklad partycji w pakiecie inny niz na wezle - potrzebna pelna instalacja"; return 1; }
    if (pp.length() && !pw.length()) logText("[PICO] #P018\n");
  }
  { char t[24]; nowStr(t, sizeof(t)); strncpy(opTime, t, sizeof(opTime) - 1); }
  flTylkoOta = co == "ota"; flTylkoApp = co == "update"; flBezCfg = co == "prog";
  odp = String(co == "cfg" ? "wysylanie ustawien z pakietu " : co == "ota" ? "wgrywanie samego OTA z pakietu " : co == "update" ? "aktualizacja programu z pakietu " : co == "prog" ? "aktualizacja programu (bez konfiguracji) z pakietu " : "wgrywanie calego pakietu ") +
        fwVersionFromPkg() + " uruchomione";
  logf("[PICO] %s\n", odp.c_str());                  // przed startem rdzenia 1 (kolejnosc wpisow)
  fwState = 1; fwPct = 0; strcpy(fwMsg, "zlecone");
  reqCmd = co == "cfg" ? 7 : 6;
  return 0;
}
bool pakietAkcja(const String& kt, const String& co, bool wymus, String& odp) { return pakietAkcjaK(kt, co, wymus, odp) == 0; }
void pkgOstatniNa1() { if (!upActive && fwState != 1 && pkgSlotZ("ostatni") == 2) slotyZamien(); }   // przyciski bez wyboru = ostatni pakiet

bool flashPackage() {
  fwState = 1; flWBoot = false; flRuszony = false;
  fwSet(0, "Kontrola pakietu (CRC)");
  if (brActive) return flashFail("port wezla 4403 zajety - rozlacz klienta albo PORT_WEZLA:0");
  if (!pkgCrcOk()) {
    fsP(PKG_OK_PATH).remove(PKG_OK_PATH);
    logText("[PICO] Pakiet USZKODZONY w pamieci Pico (CRC niezgodne) - wezel nietkniety\n");
    queueLora("PICO: BLAD - pakiet uszkodzony w pamieci Pico, wezel nietkniety. Pobierz/wyslij ponownie", 0);
    return flashFail("pakiet uszkodzony w pamieci Pico (CRC) - wyslij/pobierz ponownie");
  }
  if (!flTylkoOta) {                                    // samo OTA: firmware wezla bez zmian - bez kontroli wersji
    String nowa = fwVersionFromPkg(), err;
    if (((nowa != "?" && !nodeFw[0]) || !nodeEnv[0]) && heltecMounted) apiProbe();      // wersja dzialajaca na wezle (API)
    String obecna = nodeFw;
    if (obecna.length() && !wersjaPoprawna(obecna)) { logf("[PICO] #P019 %s\n", obecna.c_str()); obecna = ""; }
    if (obecna.length() && obecna != cfg.fwOst) cfgZRdzenia1(obecna.c_str(), false);   // zapamietaj ostatnia znana (zapis na rdzeniu 0)
    if (!obecna.length() && wersjaPoprawna(cfg.fwOst)) {      // wezel nie odpowiada: porownanie z ostatnia znana wersja
      obecna = cfg.fwOst;
      logf("[PICO] #P020 %s\n", obecna.c_str());
    }
    if (awTrwa()) logf("[AWARIA] Tryb awaryjny - bez kontroli wersji (wezel %s, pakiet %s)\n", obecna.length() ? obecna.c_str() : "?", nowa.c_str());
    else if (!wersjaDozwolona(nowa, obecna, "Firmware", err)) {
      queueLora("PICO: BLAD - " + err, 0);
      return flashFail("starsza wersja firmware - wlacz downgrade (24 h)");
    }
  }
  {
    String cel = celZPakietu(), err;
    if (cel.length() && !plytkaOk(cel, err)) {
      queueLora("PICO: BLAD - " + err, 0);
      return flashFail(err.c_str());
    }
  }
  fwSet(0, "Start flashowania");

  File f = fsP(PKG_PATH).open(PKG_PATH, "r");
  if (!f) return flashFail("brak pakietu na Pico");

  PkgHdr h;
  if (f.read((uint8_t*)&h, sizeof(h)) != sizeof(h) || memcmp(h.magic, "MTPK", 4) != 0 || h.version != 1 ||
      h.count == 0 || h.count > 8) { f.close(); return flashFail("niepoprawny pakiet"); }
  PkgEnt e[8];
  for (int i = 0; i < h.count; i++)
    if (f.read((uint8_t*)&e[i], sizeof(PkgEnt)) != sizeof(PkgEnt)) { f.close(); return flashFail("uszkodzony pakiet"); }

  uint32_t totalC = 0;
  int cfgIdx = -1, nFlash = 0; bool maOta = false;
  for (int i = 0; i < h.count; i++) {
    e[i].name[31] = 0;
    if (e[i].offset == INFO_OFFSET) continue;
    if (!strcmp(e[i].name, "ota")) maOta = true;
    if (flTylkoOta && strcmp(e[i].name, "ota")) { e[i].offset = INFO_OFFSET; continue; }   // pomijany (tez konfiguracja)
    if (flTylkoApp && strcmp(e[i].name, "app") && strcmp(e[i].name, "otadata-czysc")) { e[i].offset = INFO_OFFSET; continue; }
    if ((e[i].offset == CFG_OFFSET || e[i].offset == CFGX_OFFSET || e[i].offset == CFGP_OFFSET) && flBezCfg) {   // od 0.87: "Aktualizuj program" - ustawienia wezla zostaja
      logText("[FLASH] Konfiguracja z pakietu pominieta (sam program - ustawienia wezla zostaja)\n"); e[i].offset = INFO_OFFSET; continue; }
    if (e[i].offset == CFG_OFFSET || e[i].offset == CFGX_OFFSET || e[i].offset == CFGP_OFFSET) { cfgIdx = i; logf("[FLASH] Konfiguracja%s: %lu B\n", e[i].offset == CFGX_OFFSET ? " (zaszyfrowana)" : "", (unsigned long)e[i].size); continue; }
    logf("[FLASH] Obraz %d: %s @0x%06lX, %lu B (skompresowany %lu B)\n", i + 1, e[i].name,
         (unsigned long)e[i].offset, (unsigned long)e[i].size, (unsigned long)e[i].csize);
    totalC += e[i].csize;
    nFlash++;
  }

  if (cdcIdx == 0xFF) { f.close(); return flashFail("brak ESP32-S3 na USB"); }
  if (flTylkoApp) {
    if (!nFlash) { f.close(); return flashFail("w pakiecie nie ma osobnego obrazu programu"); }
    h.eraseEnd = 0; logText("[FLASH] Tryb: aktualizacja z pakietu - sam program (bez kasowania, ustawienia zostaja)\n");
  }
  if (flTylkoOta) {
    if (!nFlash) { f.close(); return flashFail("w pakiecie nie ma obrazu OTA"); }
    h.eraseEnd = 0; logText("[FLASH] Tryb: tylko OTA z pakietu (bez kasowania, firmware i ustawienia bez zmian)\n");
  }

  if (nFlash == 0) {                                     // sama konfiguracja, bez flashowania
    bool ok = cfgIdx >= 0 && sendConfigAny(f, e[cfgIdx], false);
    f.close();
    if (cfgIdx >= 0) queueLoraReport(ok ? String("PICO: konfiguracja wgrana OK") : String("PICO: BLAD konfiguracji - ") + fwMsg, LORA_REPORT_CFG_MS);
    if (!ok) return cfgIdx >= 0 ? false : flashFail("pusty pakiet");
    noteNodeInfo(false, true, false);
    fwSet(100, "KONFIGURACJA WYSLANA");
    fwState = 2;
    return true;
  }

  if (!flTylkoOta) { crumb(CR_ETAP_FS); etapZapisz(1, etapProba); crumb(CR_FLASH); }           // od teraz wezel moze zostac bez programu - ponowimy po restarcie Pico
  fwSet(1, "Wejscie w bootloader"); flWBoot = true;
  crumb(CR_FLASH);
  if (!espEnterAndSync()) { f.close(); return flashFail("bootloader nie odpowiada"); }

  // SPI_ATTACH (ROM: 8 bajtów zer)
  uint8_t p[24] = {0};
  if (espCmd(ESP_SPI_ATTACH, p, 8, 0, 3000) != 1) { f.close(); return flashFail("SPI_ATTACH"); }

  // SPI_SET_PARAMS: id, rozmiar, blok 64K, sektor 4K, strona 256, maska statusu
  put32(p, 0); put32(p + 4, h.flashSize); put32(p + 8, 0x10000); put32(p + 12, 0x1000);
  put32(p + 16, 0x100); put32(p + 20, 0xFFFF);
  if (espCmd(ESP_SPI_SET_PARAMS, p, 24, 0, 3000) != 1) { f.close(); return flashFail("SPI_SET_PARAMS"); }

  flRuszony = true;                                   // od 0.97.w: od tej chwili flash wezla jest zmieniany
  // Pełne kasowanie: FLASH_BEGIN na całym obszarze (ROM kasuje przy BEGIN).
  // eraseEnd == 0 -> aktualizacja bez pełnego kasowania (kasowane są tylko obszary zapisywanych obrazów).
  if (h.eraseEnd > 0) {
    fwSet(2, "Kasowanie flasha 0x0-0x%06lX (moze potrwac kilka minut)", (unsigned long)h.eraseEnd);
    put32(p, h.eraseEnd); put32(p + 4, 0); put32(p + 8, ESP_BLOCK); put32(p + 12, 0); put32(p + 16, 0);
    if (espCmd(ESP_FLASH_BEGIN, p, 20, 0, timeoutPerMb(30000, h.eraseEnd) + 5000) != 1) {
      f.close(); return flashFail("kasowanie flasha");
    }
    fwSet(10, "Flash skasowany");
  } else {
    fwSet(10, "Bez pelnego kasowania (aktualizacja)");
  }

  // Zapis obrazów
  static uint8_t pay[16 + ESP_BLOCK];
  uint32_t sentC = 0; bool zapApp = false, otaJest = false;   // od 1.06.c: czy zapisano sam program bez obszaru otadata
  for (int i = 0; i < h.count; i++) {
    if (e[i].offset >= CFGP_OFFSET) continue;         // konfiguracja / opis - nie do flasha
    if (!strcmp(e[i].name, "app")) zapApp = true;
    if (!strcmp(e[i].name, "otadata-czysc") || !strcmp(e[i].name, "boot") || !strcmp(e[i].name, "factory")) otaJest = true;
    uint32_t eraseBlocks = (e[i].size + ESP_BLOCK - 1) / ESP_BLOCK;
    uint32_t numBlocks   = (e[i].csize + ESP_BLOCK - 1) / ESP_BLOCK;
    put32(p, eraseBlocks * ESP_BLOCK); put32(p + 4, numBlocks); put32(p + 8, ESP_BLOCK);
    put32(p + 12, e[i].offset); put32(p + 16, 0);
    fwSet(fwPct, "Zapis %s: przygotowanie", e[i].name);
    if (espCmd(ESP_DEFL_BEGIN, p, 20, 0, timeoutPerMb(30000, eraseBlocks * ESP_BLOCK) + 3000) != 1) {
      f.close(); return flashFail("DEFL_BEGIN");
    }
    if (!f.seek(e[i].dataPos)) { f.close(); return flashFail("odczyt pakietu"); }

    int lastPct = -1;
    for (uint32_t seqNo = 0; seqNo < numBlocks; seqNo++) {
      uint32_t n = e[i].csize - seqNo * ESP_BLOCK;
      if (n > ESP_BLOCK) n = ESP_BLOCK;
      if (f.read(pay + 16, n) != (int)n) { f.close(); return flashFail("odczyt pakietu"); }
      put32(pay, n); put32(pay + 4, seqNo); put32(pay + 8, 0); put32(pay + 12, 0);
      uint32_t chk = 0xEF;
      for (uint32_t k = 0; k < n; k++) chk ^= pay[16 + k];
      int r = espCmd(ESP_DEFL_DATA, pay, 16 + n, chk, 10000);
      if (r != 1) {
        char m[64]; snprintf(m, sizeof(m), "zapis %s, blok %lu/%lu", e[i].name,
                             (unsigned long)seqNo + 1, (unsigned long)numBlocks);
        f.close(); return flashFail(m);
      }
      sentC += n;
      int pct = 10 + (int)((uint64_t)sentC * (cfgIdx >= 0 ? 78 : 85) / totalC);
      if (pct != lastPct && (pct % 5 == 0)) { fwSet(pct, "Zapis %s: %lu/%lu blokow", e[i].name,
                                                    (unsigned long)seqNo + 1, (unsigned long)numBlocks); }
      lastPct = pct;
    }

    // Weryfikacja MD5 liczona przez ESP32 z zawartości flasha
    fwSet(fwPct, "Weryfikacja MD5: %s", e[i].name);
    put32(p, e[i].offset); put32(p + 4, e[i].size); put32(p + 8, 0); put32(p + 12, 0);
    uint8_t md5r[40]; size_t md5len = sizeof(md5r);
    if (espCmd(ESP_MD5, p, 16, 0, timeoutPerMb(10000, e[i].size) + 3000, nullptr, md5r, &md5len) != 1) {
      f.close(); return flashFail("odczyt MD5");
    }
    char expect[33];
    for (int k = 0; k < 16; k++) snprintf(expect + 2 * k, 3, "%02x", e[i].md5[k]);
    char got[33] = {0};
    if (md5len >= 32) { memcpy(got, md5r, 32); for (int k = 0; k < 32; k++) got[k] = tolower(got[k]); }
    else { for (size_t k = 0; k < md5len && k < 16; k++) snprintf(got + 2 * k, 3, "%02x", md5r[k]); }
    if (strcmp(expect, got) != 0) {
      logf("[FLASH] MD5 oczekiwane %s, w ESP32 %s\n", expect, got);
      f.close(); return flashFail("niezgodne MD5");
    }
    logf("[FLASH] MD5 OK (%s)\n", got);
  }
  // Od 1.06.c: sam program (aktualizacja) - czyszczenie otadata. Przerwane OTA zostawia tam wybor partycji loadera
  // (test 22.12: program wgrany, MD5 OK, a wezel dalej startowal do "OTA Loader ... Waiting for client"). Puste otadata = start z app0;
  // NVS i LittleFS (ustawienia, klucze) nieruszane. Polozenie z tablicy partycji pakietu; bez niej - tylko ostrzezenie.
  if (h.eraseEnd == 0 && zapApp && !otaJest && !flTylkoOta) {
    uint32_t o, l, z; String er;
    if (!partGdzie("otadata", o, l, z, er) || l > 0x4000) logf("[FLASH] otadata nie wyczyszczone (%s) - po przerwanym OTA wezel moze dalej startowac do loadera\n", er.length() ? er.c_str() : "nietypowy rozmiar");
    else { put32(p, l); put32(p + 4, 0); put32(p + 8, ESP_BLOCK); put32(p + 12, o); put32(p + 16, 0);
      bool ok = espCmd(ESP_FLASH_BEGIN, p, 20, 0, 10000) == 1;
      logf("[FLASH] Czyszczenie otadata 0x%06lX-0x%06lX: %s\n", (unsigned long)o, (unsigned long)(o + l),
           ok ? "OK - wezel wystartuje z app0 (wybor partycji po OTA skasowany, ustawienia zostaja)" : "BLAD - po przerwanym OTA wezel moze dalej startowac do loadera"); }
  }
  if (cfgIdx >= 0) { crumb(CR_ETAP_FS); etapZapisz(2, 0); crumb(CR_FLASH); }                   // obrazy OK; gdyby Pico padlo przy starcie wezla - konfiguracja po restarcie
  else if (!flTylkoOta) { LittleFS.remove(ETAP_PATH); logText("[FLASH] Dziennik: etap 1 potwierdzony - obrazy zweryfikowane, koniec\n"); }
  if (nvsWgr()) {                                       // od 1.03.e: znacznik "skasuj NVS przy najblizszym wgraniu"
    nvsWgrMs = 0; uint32_t o, l, z; String er;
    if (h.eraseEnd > 0) logText("[FLASH] NVS: pelna instalacja skasowala caly flash - znacznik kasowania NVS zuzyty\n");
    else if (nvsGdzie(o, l, z, er)) nvsKasujRom(o, l, z);
    else logf("[FLASH] NVS nie skasowane: %s\n", er.c_str());
  }
  espZwolnijStartProg();                                // od 1.02.z: inaczej po 1200 bd wezel wraca do "waiting for download"
  wezDlMs = 0; usbOtg1001 = false;                      // od 1.03.c: nowy firmware - rodzaj portu 303A:1001 do ponownego rozpoznania
  fwSet(cfgIdx >= 0 ? 89 : 98, "Restart do nowego firmware (RTS)");
  runSeqBlocking(SEQ_RESET, 2);
  fwSet(cfgIdx >= 0 ? 90 : 99, "Czekam na start wezla");
  bool up = waitNodeBoot();
  if (cfgIdx < 0) {
    f.close();
    if (!up) logText("[FLASH] UWAGA: brak logow z wezla po starcie - obraz zapisany i zweryfikowany, ale wezel nie pracuje (ocena naprawy po obserwacji)\n");
    noteNodeInfo(true, false, h.eraseEnd > 0);
    // po pelnym kasowaniu bez konfiguracji wezel nie ma regionu ani kanalu - raportu nie da sie wyslac
    if (h.eraseEnd == 0)
    {
      String info = readFileStr(PKG_INFO_PATH), o = infoLine(info, "ota:");
      String co = flTylkoOta || infoLine(info, "tryb:").indexOf("tylko OTA") >= 0
                  ? String("PICO: OTA ") + (o.length() > 5 ? o.substring(5, o.indexOf(' ', 5) > 0 ? o.indexOf(' ', 5) : o.length()) : String("?")) + " wgrane"
                  : String("PICO: aktualizacja FW ") + fwVersionFromPkg() + (flTylkoApp ? " (sam program)" : "");
      queueLoraReport(co + (up ? " OK" : ", brak logow wezla"), LORA_REPORT_UPD_MS);
    }
    { String v = fwVersionFromPkg(); cfgZRdzenia1(!flTylkoOta && wersjaPoprawna(v) ? v.c_str() : nullptr, true); }   // wezel zarejestrowany (udane wgranie)
    if (up) fwSet(100, "ZAKONCZONE POMYSLNIE"); else fwSet(100, "ZAKONCZONE - obraz zapisany, wezel po starcie milczy");   // od 1.06.c: bez "pomyslnie" przy ciszy
    fwState = 2;
    return true;
  }
  logText("[FLASH] Firmware wgrany i zweryfikowany. Teraz konfiguracja.\n");
  { String v = fwVersionFromPkg(); if (wersjaPoprawna(v)) cfgZRdzenia1(v.c_str(), false); }
  fwSet(91, "Czekam %lu s na pierwszy start wezla (klucze, zapis ustawien)", (unsigned long)(CFG_BOOT_WAIT_MS / 1000));
  apiPump(CFG_BOOT_WAIT_MS);
  bool ok = sendConfigAny(f, e[cfgIdx], false);
  if (!ok) {                                            // jedna powtorka: reset wezla + restart USB + dluzsza przerwa
    logText("[CFG] Konfiguracja nieudana - ponawiam: reset wezla, restart USB\n");
    fwState = 1;
    fwSet(91, "Ponowienie: reset wezla");
    runSeqBlocking(SEQ_RESET, 2);
    waitNodeBoot();
    fwSet(91, "Ponowienie: czekam %lu s na start wezla", (unsigned long)(CFG_RETRY_WAIT_MS / 1000));
    apiPump(CFG_RETRY_WAIT_MS);
    ok = sendConfigAny(f, e[cfgIdx], false);
  }
  LittleFS.remove(ETAP_PATH);
  logText(ok ? "[FLASH] Dziennik: etap 2 potwierdzony - konfiguracja wyslana, koniec\n" : "[FLASH] Dziennik: etap 2 nieudany - zamkniety (blad zgloszony)\n");
  f.close();
  noteNodeInfo(true, ok, h.eraseEnd > 0);
  queueLoraReport(String("PICO: FW ") + fwVersionFromPkg() + (ok ? " + konfiguracja OK" : " OK, BLAD konfiguracji"), LORA_REPORT_CFG_MS);
  if (!ok) return false;
  if (h.eraseEnd > 0 && maOta) pkgWgranyFlag = true;   // pelny pakiet wgrany - mozna go oznaczyc jako pewny
  fwSet(100, "ZAKONCZONE POMYSLNIE (firmware + konfiguracja)");
  fwState = 2;
  return true;
}

// =========================================================================
// RDZEŃ 0: Wi-Fi + strona WWW + przyjmowanie pakietu
// =========================================================================
// Mala strona logowania (od 0.54): pelna strona (/p) wczytuje sie dopiero po zalogowaniu - mniej pracy dla Pico
// Od 0.88: do programu trafia strona skompresowana (strona_gz.h); od 1.02.v bez komentarzy i Zopfli, generowana przy kompilacji.
#include "strona_gz.h"
static_assert(verEq(STRONA_GZ_WERSJA, PICO_VER), "strona_gz.h z innej wersji niz program - sprawdz hook zrob_zasoby.py w platform.local.txt");
// Od 1.02.v: zrodlo strony w folderze strona\ (logowanie.js, logowanie.html, strona.html) - strona_gz.h robi sam
// narzedzia\zrob_zasoby.py przy kazdej kompilacji (hook w platform.local.txt).

// Od 0.97.h: odswiezenie strony w trakcie odpowiedzi (zerwany klient) - kazdy zapis biblioteki czekal do 5 s, naglowek + kawalek
// przed karmieniem watchdoga = ponad 8 s -> restart Pico (rdzen 0 w ClientContext::write / sleep_until). Teraz 3 s na zapis.
static const uint32_t WWW_ZAPIS_MS = 3000;
// Od 0.88: odpowiedz skompresowana gzip z pamieci programu - tak samo jak skrypt (dlugosc + kawalki po 2 KB)
void sendGz(const char* typ, const uint8_t* d, size_t len) {
  server.client().setTimeout(WWW_ZAPIS_MS);           // od 0.97.h: strona bez logowania tez krotszy zapis
  server.sendHeader("Content-Encoding", "gzip");
  server.setContentLength(len);
  server.send(200, typ, "");
  for (size_t o = 0; o < len; o += 2048) { server.sendContent((const char*)d + o, len - o < 2048 ? len - o : 2048); rp2040.wdt_reset(); }
}
void handleRoot(bool strona) {
  server.sendHeader("Connection", "close");
  if (upActive) { server.send(503, "text/html; charset=utf-8",
    "<meta charset='utf-8'><meta http-equiv='refresh' content='30'><body style='background:#111;color:#eee;font-family:sans-serif'>"
    "<h3>Trwa odbior pliku na Pico</h3>Strona odswiezy sie sama co 30 s. Nie klikaj nic - to spowalnia transmisje.</body>"); return; }
  server.sendHeader("Content-Security-Policy", "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; "
                    "connect-src 'self'; img-src 'self' data: blob:; frame-ancestors 'none'; form-action 'self'; base-uri 'none'");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("Referrer-Policy", "no-referrer");
  static const String etag = String("\"") + PICO_VER + "-" + __DATE__ + "-" + __TIME__ + "\"";
  String et = etag; et.replace(" ", "_"); et += strona ? "p" : "l";
  server.sendHeader("Cache-Control", "no-cache, private");   // od 0.69: bez pobierania 66 KB przy kazdym wejsciu (zawsze z kontrola u Pico)
  server.sendHeader("ETag", et);
  if (server.header("If-None-Match") == et) { server.send(304, "text/html", ""); return; }
  if (strona) sendGz("text/html", PAGE_GZ, sizeof(PAGE_GZ));   // od 0.88: strona skompresowana (przegladarka rozpakowuje sama)
  else        sendGz("text/html", LOGIN_GZ, sizeof(LOGIN_GZ));
}

const char* fwStateName() {
  switch (fwState) { case 1: return "TRWA"; case 2: return "OK"; case 3: return "BLAD"; default: return "BRAK"; }
}

// ---- Napiecie zasilania VSYS: ADC3 = GPIO29 (dzielnik 1:3). Pin wspoldzielony z ukladem Wi-Fi (CYW43),
// wiec pomiar pod blokada sterownika - tak jak w przykladzie pico-sdk (adc/read_vsys).
static float vsysStart = 0, vsysLast = 0, vsysMin = 0;   // vsysMin od 1.01: najnizszy pomiar od startu
static uint32_t vsysLastMs = 0, vsysWarnMs = 0;
float readVsys() {
  static bool adcOk = false;
  if (!adcOk) { adc_init(); adcOk = true; }
  cyw43_thread_enter();
  cyw43_arch_gpio_get(CYW43_WL_GPIO_VBUS_PIN);          // uklad Wi-Fi obudzony - linia wolna
  adc_gpio_init(29);
  adc_select_input(3);
  adc_fifo_setup(true, false, 0, false, false);
  adc_run(true);
  for (int i = 0; i < 8; i++) (void)adc_fifo_get_blocking();     // pierwsze probki bywaja zanizone
  uint32_t sum = 0;
  for (int i = 0; i < 32; i++) sum += adc_fifo_get_blocking();
  adc_run(false); adc_fifo_drain(); adc_fifo_setup(false, false, 0, false, false);
  cyw43_thread_exit();
  return (sum / 32.0f) * 3.0f * 3.3f / 4096.0f + cfg.vKor;
}
String vsysTxt() {
  if (vsysLast <= 0) return "?";
  char b[48];
  snprintf(b, sizeof(b), "%.2f V%s", vsysLast, (cfg.vProg > 0 && vsysLast < cfg.vProg) ? " NISKIE" : "");
  return b;
}
// start = pomiar przy starcie (przed Wi-Fi); potem co 10 min. Ostrzezenie najwyzej raz na godzine.
void vsysService(bool start) {
  if (!start && millis() - vsysLastMs < 600000UL) return;
  vsysLastMs = millis();
  vsysLast = readVsys();
  if (vsysLast > 0 && (!vsysMin || vsysLast < vsysMin)) vsysMin = vsysLast;
  if (start) { vsysStart = vsysLast; logf("[PICO] Zasilanie VSYS przy starcie: %.2f V (korekta %+.2f V)\n", vsysLast, cfg.vKor); }
  if (cfg.vProg > 0 && vsysLast < cfg.vProg && (!vsysWarnMs || millis() - vsysWarnMs > 3600000UL)) {
    vsysWarnMs = millis();
    logf("[PICO] *** NISKIE NAPIECIE zasilania: %.2f V (prog %.2f V) - wezel moze sie nie uruchamiac albo resetowac ***\n", vsysLast, cfg.vProg);
    char m[80];
    snprintf(m, sizeof(m), "PICO: niskie napiecie zasilania %.2f V (prog %.2f V)", vsysLast, cfg.vProg);
    queueLora(m, 120000);
  }
}

void handleStatus() {
  static FSInfo fi; static uint32_t fiMs = 0;           // od 0.77: strona pyta co 2 s - przeglad LittleFS najwyzej co 10 s
  if (!fiMs || (millis() - fiMs > 10000UL && fwState != 1 && !upActive)) { lfsInfo(fi); fiMs = millis() | 1; }   // w trakcie odbioru / wgrywania / CRC - ostatnia wartosc
  bool zaj = lfsZajety();                                // wgrywanie z flasha wewnetrznego: pakiet jest i jest sprawdzony
  bool s2 = slot2Jest(), s2Ok = s2 && XfFS.exists(S2P[1]);   // od 1.06.c: drugi slot (zewn. flash) tez jest pakietem - po aktualizacji Pico
                                                       // slot 1 z duzego LittleFS znika, a status i kafelek pisaly "brak pakietu"
  bool pkg = zaj || fsP(PKG_PATH).exists(PKG_PATH) || s2;
  bool pkgOk = zaj || fsP(PKG_OK_PATH).exists(PKG_OK_PATH) || s2Ok;
  // 3 wiersze: wezel | Pico i siec | zasoby i logi (wersja Pico zawsze na koncu - skrypt jej szuka)
  String w1 = String(" | ESP32-S3: ") + (heltecMounted ? (bootStan == 1 ? "PODLACZONY, trwa start wezla" : "PODLACZONY") : "brak") +
             " | odebrano: " + String(totalBytes) +
             " | zlacze USB: " + (hcd_port_connect_status(0) ? "wykryte urzadzenie" : "puste") +
             (nodeEnv[0] || plEnv.length() ? " | plytka: " + (nodeEnv[0] ? String(nodeEnv) : plEnv + " (zapamietana)") +
               ((nodeHw >= 0 || plHwZ >= 0) ? ", model " + String(nodeHw >= 0 ? (int)nodeHw : plHwZ) : String("")) : String("")) +
             " | pakiet: " + (pkg ? (pkgOk ? "KOMPLETNY" + (pkgMode.length() ? " (" + pkgMode + ")" : String("")) : "NIEKOMPLETNY") : "brak") +
             " | FLASH: " + fwStateName() + " " + String(fwPct) + "% " + fwMsg +
             (upActive ? " | odbior " + String((unsigned long)upNext) + "/" + String((unsigned long)upTotal) : String("")) +
             (brUntil ? " | port wezla 4403: " + brTxt() : String("")) +
             (downgradeOk() ? " | downgrade " + downgradeTxt() + ", zostalo " + czasTxt((uint32_t)(cfg.dgDo - (uint32_t)time(nullptr))) : String("")) +
             (plZgodaMs && millis() - plZgodaMs < 3600000UL ? " | inna plytka " + String(plZgoda) + ", zostalo " +   // od 1.06.d: przycisk na stronie pokazuje stan
               String((3600000UL - (millis() - plZgodaMs) + 59999UL) / 60000UL) + " min" : String(""));
  String w2 = String(" | Pico: ") + cfg.nazwa + (staActive ? " | Wi-Fi STA " + cfg.staSsid + ", RSSI " + String(WiFi.RSSI()) + " dBm"
                         : " | Wi-Fi AP " + cfg.apSsid + ", klienci: " + String(WiFi.softAPgetStationNum())) +
             " | IP " + myIp() +
             (netEth() ? " | Ethernet " + ethTxt() : String("")) +
             " | temp Pico " + String(analogReadTemp(), 1) + " C" +
             " | zasilanie " + vsysTxt() +
             " | start Pico: " + bootReason +
             (FUNKCJA_TERMOSTAT && cfg.termZr ? " | " + termTxt() : String("")) +
             (FUNKCJA_MODBUS && cfg.mbOn ? " | " + mbTxt() : String("")) +
             (wifiState == 2 ? String(" | TRYB AP DLA WEZLOW (tymczasowo z LoRa, w ustawieniach ") + (cfg.sta ? "STA" : "AP") + ")" : String("")) +
             (domyslneHasla() ? " | UWAGA: DOMYSLNE LUB ZA KROTKIE HASLA - zmien token i haslo AP w Ustawieniach" : "");
  FSInfo mi; if (malyOk) MalyFS.info(mi);
  String w3 = " | FS: " + String((unsigned long)(fi.usedBytes / 1024)) + "/" + String((unsigned long)(fi.totalBytes / 1024)) + " KB" +
             (malyOk ? " (ustawienia/zdarzenia " + String((unsigned long)(mi.usedBytes / 1024)) + "/" + String((unsigned long)(mi.totalBytes / 1024)) + " KB" + (zdBlad ? ", BLEDY ZAPISU ZDARZEN: " + String(zdBlad) : String("")) + ")" : String(" (BEZ MALEGO FS)")) +
             obciazenieTxt() + " | " + xfTxt() + mqttTxt() + ruchTxt() + netTxt() + apTxt() +
             " | logi: " + (cfg.logOn ? "zbierane" : "WYLACZONE") + logiFlashTxt() +
             (mailWl() ? String(" | logi mailem: ") + (cfg.mailOkres == -1 ? "tylko na zadanie" : cfg.mailOkres == -2 ? "przyrostowo" : cfg.mailOkres == 1 ? "restart + codziennie" : cfg.mailOkres == 7 ? "restart + co tydzien" : "po restarcie") + (cfg.logFlash && cfg.mailOkres != -1 ? (cfg.mailOkres == -2 ? " (po 1/3 miejsca i przed rotacja)" : " + po 1/3 miejsca") : "") : String("")) +
             " | uptime: " + String(millis() / 1000) + " s | wersja Pico " + PICO_VERSION + (PICO_POPR[0] ? String(" popr. ") + PICO_POPR : String("")) + " | kompilacja " + (PICO_BLD_TAG + 8) + " | skrypt " + SKRYPT_PY_SHA16;   // od 0.89: poczatek SHA-256 wbudowanego skryptu
  String s = w1.substring(3) + "\n" + w2.substring(3) + "\n" + w3.substring(3) +
             stanTxt(pkg, pkgOk, (uint32_t)(fi.totalBytes - fi.usedBytes), (uint32_t)fi.totalBytes);   // od 1.01: tablica stanu (wiersze "@")
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", s);
}

// Kopia fragmentu logu: od pozycji 'since' (liczonej od startu) do konca. Kopiowanie pod mutexem (memcpy),
// skladanie odpowiedzi juz poza nim - rdzen 1 (USB) nie czeka.
String logSince(uint32_t since, uint32_t* posOut, uint32_t maxN = 0xFFFFFFFF) {   // podglad strony: najwyzej maxN ostatnich bajtow
  mutex_enter_blocking(&logMtx);
  uint32_t total = logTotal;
  uint32_t avail = logWrapped ? LOG_SIZE : logHead;
  uint32_t n = (since <= total && total - since <= avail) ? total - since : avail;
  if (n > maxN) n = maxN;
  char* tmp = (char*)malloc(n + 1);
  if (tmp) {
    size_t start = (logHead + LOG_SIZE - n) % LOG_SIZE;
    size_t first = (start + n <= LOG_SIZE) ? n : LOG_SIZE - start;
    memcpy(tmp, logBuf + start, first);
    memcpy(tmp + first, logBuf, n - first);
    tmp[n] = 0;
  }
  mutex_exit(&logMtx);
  if (posOut) *posOut = total;
  if (!tmp) return String("");
  String out(tmp); free(tmp);
  return out;
}
void handleLog() {
  server.sendHeader("Connection", "close");
  if (upActive) { server.send(200, "text/plain", ""); return; }
  uint32_t since = server.hasArg("since") ? strtoul(server.arg("since").c_str(), nullptr, 10) : 0xFFFFFFFF;
  uint32_t pos;
  String body = logSince(since, &pos, 24576);
  // pierwsza linia: nowa pozycja; F = pelny log (klient czysci okno), P = przyrost
  bool full = !(since <= pos && pos - since == body.length());
  server.send(200, "text/plain; charset=utf-8", String(full ? "F" : "P") + String(pos) + "\n" + body);
}
String picoLogSnapshot() {
  String out;
  out.reserve(PLOG_SIZE + 1);
  mutex_enter_blocking(&logMtx);
  if (plogWrapped) for (size_t i = plogHead; i < PLOG_SIZE; i++) out += plogBuf[i];
  for (size_t i = 0; i < plogHead; i++) out += plogBuf[i];
  mutex_exit(&logMtx);
  return out;
}
void handlePicoLog() {
  server.sendHeader("Connection", "close");
  if (upActive) { server.send(200, "text/plain", "(trwa odbior pakietu - podglad wstrzymany)"); return; }
  server.send(200, "text/plain; charset=utf-8", picoLogSnapshot());
}

void zdFlushPub();
void handleDownloadPico() {                         // zdarzenia z flasha (takze sprzed restartow), inaczej z RAM
  server.sendHeader("Content-Disposition", "attachment; filename=\"pico_zdarzenia.txt\"");
  if (fwState == 1 || upActive || !fsReady) {
    server.send(200, "text/plain; charset=utf-8", "===== ZDARZENIA PICO (start: " + String(bootReason) + ") =====\n" + picoLogSnapshot());
    return;
  }
  zdFlushPub();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  static char b[2048];
  for (const char* fn : { "/zd_b.txt", "/zd_a.txt" }) {
    File f = fsP(fn).open(fn, "r"); if (!f) continue;
    int n; while ((n = f.read((uint8_t*)b, sizeof(b))) > 0) { server.sendContent(b, n); rp2040.wdt_reset(); }
    f.close();
  }
  server.sendContent("");
}

void handleDownload() {                             // strumieniowo (96 KB logu nie kopiujemy w calosci do RAM)
  server.sendHeader("Content-Disposition", "attachment; filename=\"pico_log.txt\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  server.sendContent("===== ZDARZENIA PICO (start: " + String(bootReason) + ") =====\n" + picoLogSnapshot() + "\n===== LOG (ESP32-S3 + Pico) =====\n");
  static char b[2048];
  mutex_enter_blocking(&logMtx);
  uint32_t avail = logWrapped ? LOG_SIZE : logHead, start = logTotal - avail;
  mutex_exit(&logMtx);
  for (uint32_t pos = start;;) {                     // kawalkami po 2 KB, kazdy kopiowany pod mutexem
    mutex_enter_blocking(&logMtx);
    uint32_t tot = logTotal, av = logWrapped ? LOG_SIZE : logHead;
    if (tot - pos > av) pos = tot - av;                  // nadpisane w trakcie - przeskocz do najstarszego
    uint32_t n = tot - pos; if (n > sizeof(b)) n = sizeof(b);
    size_t st = (logHead + LOG_SIZE - (tot - pos)) % LOG_SIZE, f = st + n <= LOG_SIZE ? n : LOG_SIZE - st;
    memcpy(b, logBuf + st, f); memcpy(b + f, logBuf, n - f);
    mutex_exit(&logMtx);
    if (!n || pos >= start + avail + 65536) break;       // koniec (dane dopisane w trakcie: najwyzej 64 KB wiecej)
    server.sendContent(b, n); pos += n; rp2040.wdt_reset();
  }
  server.sendContent("");
  zasPauza = millis();
}

// --- Odbiór pakietu firmware KAWAŁKAMI (każdy z własnym CRC, zły kawałek = ponowna wysyłka) ---
static size_t   chunkLen = 0;
static bool     chunkOverflow = false;
static uint32_t chunkExpCrc = 0, chunkOffset = 0;
static int      chunkResult = 0;          // 0 brak, 1 OK, 2 zły token, 3 zły offset, 4 złe CRC, 5 błąd zapisu, 6 za duży
static File     upFile;                   // plik pakietu otwarty przez cały odbiór
static uint32_t chunkT0 = 0, sumRxMs = 0, sumWrMs = 0, sumChunks = 0;   // diagnostyka prędkości

static uint32_t crc32Calc(uint32_t crc, const uint8_t* d, size_t n) {   // crc startuje od 0xFFFFFFFF
  for (size_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (int j = 0; j < 8; j++) crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : crc >> 1;
  }
  return crc;
}

// ---- Logowanie (od 0.29): przegladarka - haslo raz, potem sesja (ciasteczko sid); skrypt - naglowek X-Auth-Token.
// Blokada po 5 blednych haslach z jednego IP (60 s, potem 2x dluzej, max 15 min), lista dozwolonych IP w trybie STA,
// wymuszona zmiana domyslnych / krotkich hasel (strona i AP).
static Sesja sesje[6];
struct Powitanie { String ip, np; uint32_t t; };
static Powitanie hello[8];               // jednorazowe liczby logowania (30 s)
static String audKto = "?", audK = "";  // audK: klucz biezacej sesji (zmiana hasla)
static char opKto[48] = "";                          // kto zlecil biezaca operacje na firmware (wynik w dzienniku); od 0.97.q tablica (pisana takze z rdzenia 1)
static void opKtoUstaw(const char* t) { strncpy(opKto, t, sizeof(opKto) - 1); opKto[sizeof(opKto) - 1] = 0; }
static const uint32_t SESJA_MS = 30UL * 60000UL;   // wygasa po 30 min bezczynnosci
static Proba proby[32];
static bool ctEq(const String& a, const String& b) {   // porownanie w stalym czasie (bez wczesnego wyjscia)
  size_t la = a.length(), lb = b.length(), m = la > lb ? la : lb;
  uint8_t d = (la != lb);
  for (size_t i = 0; i < m; i++) d |= (uint8_t)((i < la ? a[i] : 0) ^ (i < lb ? b[i] : 0));
  return d == 0;
}
void sesjeKasuj() { for (auto& x : sesje) x.id = ""; }
// Sesje przez planowany restart (aktualizacja Pico, restart z przycisku/skryptu): zapis tuz przed restartem na malym FS,
// po starcie przywrocone tylko przy restarcie programowym/na zadanie (nie po zaniku zasilania) i od razu usuniete.
const char* SESJE_TMP = "/sesje.tmp";
void sesjeZapiszRestart() {
  File f = fsP(SESJE_TMP).open(SESJE_TMP, "w"); if (!f) return;
  for (auto& x : sesje) if (x.id.length() && millis() - x.last < SESJA_MS)
    f.printf("%s|%s|%s|%s|%llu|%llu\n", x.id.c_str(), x.ip.c_str(), x.kto.c_str(), x.k.c_str(), (unsigned long long)x.lic, (unsigned long long)x.okno);
  f.close();
}
void sesjePrzywroc(bool wolno) {
  if (!fsP(SESJE_TMP).exists(SESJE_TMP)) return;
  int n = 0;
  if (wolno) {
    File f = fsP(SESJE_TMP).open(SESJE_TMP, "r");
    while (f && f.available() && n < (int)(sizeof(sesje) / sizeof(sesje[0]))) {
      String l = f.readStringUntil('\n'); String p[6]; int k = 0;
      for (int i = 0; i < 6; i++) { int j = l.indexOf('|', k); p[i] = j < 0 ? l.substring(k) : l.substring(k, j); k = j + 1; if (j < 0 && i < 5) { p[0] = ""; break; } }
      if (p[0].length() != 32 || !p[3].length()) continue;
      Sesja& s = sesje[n++]; s.id = p[0]; s.ip = p[1]; s.kto = p[2]; s.k = p[3]; s.lic = strtoull(p[4].c_str(), nullptr, 10); s.okno = strtoull(p[5].c_str(), nullptr, 10); s.last = millis();
    }
    if (f) f.close();
  }
  fsP(SESJE_TMP).remove(SESJE_TMP);
  if (n) logf("[PICO] Przywrocono %d %s logowania po planowanym restarcie (bez ponownego hasla)\n", n, n == 1 ? "sesje" : (n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14)) ? "sesje" : "sesji");
}
bool domyslneHasla() { return cfg.tokSlabe || !cfg.tokHash.length() || cfg.apPass == DEF_AP_PASS || cfg.apPass.length() < 12; }
static String klientIp() { return server.client().remoteIP().toString(); }
static bool ipDozwolone(const String& ip) {
  if ((!staActive && !ethUp()) || !cfg.ipAllow.length()) return true;   // tylko AP: bez filtra (dostep awaryjny przy Pico)
  bool apOn = wifiState == 2 || (wifiState == 0 && !staActive);
  if (apOn && ip.startsWith("192.168.4.")) return true;    // klient wlasnego AP Pico
  int st = 0;
  while (st <= (int)cfg.ipAllow.length()) {
    int k = cfg.ipAllow.indexOf(',', st); if (k < 0) k = cfg.ipAllow.length();
    String e = cfg.ipAllow.substring(st, k); st = k + 1;
    if (!e.length()) continue;
    if (e.endsWith("*")) { if (ip.startsWith(e.substring(0, e.length() - 1))) return true; }
    else if (ip == e) return true;
  }
  return false;
}
// Odmowa dla adresu spoza listy - wpis w zdarzeniach najwyzej raz na 10 min dla danego IP (strona odpytuje co kilka s)
// Alarm mailem: bledne hasla i dostep spoza listy IP - zbierane 2 min, mail najwyzej co 15 min
struct AlarmWpis { char ip[40]; char co[40]; uint16_t n; char czas[24]; };
static AlarmWpis alarmy[8]; static uint8_t alarmIle = 0; static uint32_t alarmOdMs = 0;
static void alarmDodaj(const String& ip, const String& co) {
  if (!cfg.mailAlarm) return;
  for (uint8_t i = 0; i < alarmIle; i++) if (!strcmp(alarmy[i].ip, ip.c_str()) && co == alarmy[i].co) { alarmy[i].n++; return; }
  if (alarmIle >= 8) return;
  AlarmWpis& a = alarmy[alarmIle++];
  strlcpy(a.ip, ip.c_str(), sizeof(a.ip)); strlcpy(a.co, co.c_str(), sizeof(a.co)); a.n = 1; nowStr(a.czas, sizeof(a.czas));
  if (!alarmOdMs) alarmOdMs = millis() | 1;
}
static void ipOdmowa(const String& ip) {
  alarmDodaj(ip, "adres spoza listy IP_DOZWOLONE");
  static String ost[4]; static uint32_t ostMs[4]; static uint8_t k = 0;
  for (int i = 0; i < 4; i++) if (ost[i] == ip && millis() - ostMs[i] < 600000UL) return;
  ost[k] = ip; ostMs[k] = millis(); k = (k + 1) & 3;
  logf("[PICO] Odmowa dostepu dla %s - adres spoza listy IP_DOZWOLONE\n", ip.c_str());
}
static int probaDla(const String& ip, bool utworz) {     // indeks w proby[] albo -1 (int, nie wskaznik - prototypy Arduino)
  int wolna = -1, najst = -1;
  for (int i = 0; i < 32; i++) {
    if (proby[i].ip == ip) return i;
    if (!proby[i].ip.length() && wolna < 0) wolna = i;
    bool aktywna = proby[i].blokDo && (int32_t)(millis() - proby[i].blokDo) < 0;   // trwajaca blokada - nie nadpisywac
    if (!aktywna && (najst < 0 || proby[i].blokDo < proby[najst].blokDo)) najst = i;
  }
  if (!utworz) return -1;
  int i = wolna >= 0 ? wolna : najst;
  if (i < 0) return -1;                                    // same aktywne blokady - nowy adres traktowany jak zablokowany
  proby[i].ip = ip; proby[i].n = 0; proby[i].nr = 0; proby[i].blokDo = 0;
  return i;
}
static uint32_t blokadaSek(const String& ip) {
  int i = probaDla(ip, false);
  if (i < 0) {                                             // nieznany adres: zablokowany tylko gdy tablica pelna aktywnych blokad
    for (auto& x : proby) if (!x.ip.length() || !x.blokDo || (int32_t)(millis() - x.blokDo) >= 0) return 0;
    return 60;
  }
  if (!proby[i].blokDo || (int32_t)(millis() - proby[i].blokDo) >= 0) return 0;
  return (proby[i].blokDo - millis()) / 1000 + 1;
}
static String klientTyp() { return server.header("X-Klient") == "skrypt" || (server.uri() != "/auth" && server.header("X-Auth-Token").length()) ? "skrypt" : "strona"; }
static void zlaProba(const String& ip) {
  int pi = probaDla(ip, true);
  if (pi < 0) { logf("[AUDYT] %s %s LOGIN BLAD - tablica blokad pelna, adres zablokowany\n", ip.c_str(), klientTyp().c_str()); return; }
  Proba& p = proby[pi];
  logf("[AUDYT] %s %s LOGIN BLAD - zle haslo (%u/5)\n", ip.c_str(), klientTyp().c_str(), (unsigned)(p.n + 1));
  alarmDodaj(ip, "bledne haslo (" + klientTyp() + ")");
  if (++p.n < 5) return;
  p.n = 0; if (p.nr < 4) p.nr++;
  uint32_t sek = 60UL << (p.nr - 1); if (sek > 900) sek = 900;
  p.blokDo = millis() + sek * 1000UL;
  logf("[PICO] *** Blokada logowania z %s na %lu s (5 blednych hasel) ***\n", ip.c_str(), (unsigned long)sek);
  alarmDodaj(ip, "BLOKADA " + String(sek) + " s po 5 blednych haslach");
  queueLora("PICO: blokada logowania z " + ip + " na " + String(sek) + " s - bledne hasla", 30000);
}
static void dobraProba(const String& ip) { int i = probaDla(ip, false); if (i >= 0) { proby[i].n = 0; proby[i].nr = 0; proby[i].blokDo = 0; } }
static String sidZCiastka() {                       // najpierw X-Sid z karty (kazda karta ma wlasna sesje), potem ciasteczko
  String h = server.header("X-Sid"); if (h.length() == 32) return h;
  String c = server.header("Cookie"); int p = c.indexOf("sid=");
  return p < 0 ? String("") : c.substring(p + 4, p + 36);
}
// Sesja z ciasteczka albo naglowek X-Auth-Token (skrypt). Bledny naglowek liczy sie do blokady.
// Podpis zadania (od 0.40): X-Licznik + X-Podpis = HMAC(K, metoda\nsciezka\nlicznik\n + argumenty posortowane
// "nazwa=wartosc\n" + wybrane naglowki "Nazwa:wartosc\n"). Licznik: okno 64 - bez powtorek, dopuszcza rownolegle zadania.
static bool licOk(int si, uint64_t n) {             // indeks sesji (nie referencja - prototypy Arduino)
  Sesja& x = sesje[si];
  if (n > x.lic) { uint64_t d = n - x.lic; x.okno = d >= 64 ? 0 : (x.okno << d); x.okno |= 1; x.lic = n; return true; }
  uint64_t d = x.lic - n;
  if (d >= 64 || (x.okno & (1ULL << d))) return false;
  x.okno |= 1ULL << d; return true;
}
static const char* const PODP_NAGL[] = { "X-Offset", "X-Chunk-CRC", "X-Chunk-SHA", "X-Total-Size", "X-Total-CRC", "X-Target", "X-Time" };
static int podpisPowod = 0;                          // 1 = zly podpis, 2 = licznik powtorzony/za stary, 3 = za duzo pol (do diagnostyki)
static bool podpisOk(int si) {
  Sesja& x = sesje[si];
  podpisPowod = 1;
  String ns = server.header("X-Licznik"), ps = server.header("X-Podpis");
  uint8_t K[32], P[32];
  if (!ns.length() || ps.length() != 64 || !hexBytes(x.k, K, 32)) return false;
  for (char c : ns) if (!isdigit(c)) return false;
  String m = String(server.method() == HTTP_POST ? "POST" : "GET") + "\n" + server.uri() + "\n" + ns + "\n";
  static const int PODP_MAX = 160;                      // od 1.02.n: 160 (ustawienia 1.02.m maja ok. 100 pol - przy 96 zapis ustawien byl odrzucany)
  int idx[PODP_MAX], k = 0;
  for (int i = 0; i < server.args(); i++) if (server.argName(i) != "plain") {
    if (k >= PODP_MAX) { logf("[AUDYT] zadanie %s ma za duzo pol (ponad %d) - odrzucone\n", server.uri().c_str(), PODP_MAX); podpisPowod = 3; return false; }   // nadmiar pol = odrzucenie
    idx[k++] = i; }
  for (int i = 1; i < k; i++) { int v = idx[i], j = i - 1; while (j >= 0 && server.argName(idx[j]) > server.argName(v)) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = v; }
  for (int i = 0; i < k; i++) m += server.argName(idx[i]) + "=" + server.arg(idx[i]) + "\n";
  for (const char* h : PODP_NAGL) { String v = server.header(h); if (v.length()) m += String(h) + ":" + v + "\n"; }
  hmacSha256((const char*)K, 32, m.c_str(), m.length(), P);
  if (!ctEq(hexStr(P, 32), ps)) return false;
  // to samo zadanie sprawdzane drugi raz (np. tokenOk + authOk w jednej obsludze) - tylko w tym samym polaczeniu
  static String ostPs; static uint32_t ostMs = 0; static uint16_t ostPort = 0;
  uint16_t port = server.client().remotePort();
  if (ps == ostPs && port == ostPort && millis() - ostMs < 2000) return true;
  if (!licOk(si, strtoull(ns.c_str(), nullptr, 10))) {
    podpisPowod = 2;
    logf("[AUDYT] %s licznik %s odrzucony (ostatni %llu) - strona ponowi zadanie\n", x.kto.c_str(), ns.c_str(), (unsigned long long)x.lic);
    return false;
  }
  podpisPowod = 0;
  ostPs = ps; ostMs = millis(); ostPort = port;
  return true;
}
// Wazna sesja z ciasteczka (bez podpisu - zwykle wejscie na /p z przegladarki). Same dane i tak wymagaja podpisu.
static bool sesjaZCiastka() {
  String ip = klientIp(), sid = sidZCiastka();
  if (sid.length() != 32 || blokadaSek(ip)) return false;
  for (auto& x : sesje) if (x.id.length() && millis() - x.last < SESJA_MS && x.ip == ip && ctEq(sid, x.id)) return true;
  return false;
}
static bool tokenOk() {
  String ip = klientIp();
  if (!ipDozwolone(ip) || blokadaSek(ip)) return false;
  String sid = sidZCiastka(), t = server.header("X-Auth-Token");
  bool tSid = t.length() == 32; for (char c : t) if (!isxdigit(c)) tSid = false;   // skrypt od 0.39: sesja w naglowku
  if (tSid) sid = t;
  if (sid.length() == 32)
    for (int si = 0; si < 6; si++) { Sesja& x = sesje[si];
      if (x.id.length() && millis() - x.last < SESJA_MS && x.ip == ip && ctEq(sid, x.id)) {
        if (!podpisOk(si)) {                              // sesja bez waznego podpisu: podsluchany identyfikator nic nie da
          static uint32_t lastLog = 0;
          if (podpisPowod == 1 && millis() - lastLog > 10000) { lastLog = millis(); logf("[AUDYT] %s %s ODRZUCONE - brak lub zly podpis zadania %s\n", ip.c_str(), x.kto.c_str(), server.uri().c_str()); }
          return false;
        }
        x.last = millis(); audKto = x.kto; audK = x.k; return true; } }
  if (tSid || !t.length()) return false;             // wygasla sesja - bez liczenia do blokady
  zlaProba(ip);
  return false;
}
// Dziennik operacji (forensyka): "[AUDYT] IP kto OPERACJA" - bez odpytywania stanu (status, logi na zywo)
static void audytOp(const String& ip) {
  static const char* const OP[][2] = {
    {"/download", "POBRANIE LOGU WEZLA"}, {"/download_pico", "POBRANIE ZDARZEN PICO"}, {"/download_flash", "POBRANIE LOGU FLASH"}, {"/download_flash_gz", "POBRANIE LOGU FLASH (gz)"}, {"/download_flash_zip", "POBRANIE LOGU FLASH (zip)"}, {"/download_boot", "POBRANIE STARTOW WEZLA"},
    {"/download_script", "POBRANIE SKRYPTU"}, {"/reinit", "RESTART HOSTA USB"}, {"/hreset", "RESET WEZLA"},
    {"/hboot", "BOOTLOADER WEZLA"}, {"/chiptest", "TEST BOOTLOADERA"}, {"/pm_off", "POWMAN WYLACZ"}, {"/rst_test", "TEST PINU RESETU"},
    {"/logcollect", "ZBIERANIE LOGOW"}, {"/settings_reset", "USTAWIENIA DOMYSLNE"}, {"/downgrade", "DOWNGRADE"},
    {"/fw_begin", "WYSYLANIE PAKIETU START"}, {"/fw_end", "WYSYLANIE PAKIETU KONIEC"}, {"/fw_flash", "FLASH START"},
    {"/cfg_send", "KONFIGURACJA WEZLA START"}, {"/ap_off", "KONIEC TRYBU AP"}, {"/pico_reboot", "RESTART PICO"},
    {"/mail_wyslij", "LOGI MAILEM"}, {"/plytka_zgoda", "KONTROLA PLYTKI"}, {"/wezel_zapomnij", "ZAPOMNIJ WEZEL"}, {"/pakiet_usun", "USUNIECIE PAKIETU"}, {"/pakiet_akcja", "OPERACJA NA PAKIECIE"}, {"/napr_odblokuj", "AUTONAPRAWA ODBLOKUJ"}, {"/wzorzec_od_nowa", "WZORZEC STARTU OD NOWA"}, {"/awaria_stop", "TRYB AWARYJNY PRZERWIJ"}, {"/nvs_kasuj", "KASOWANIE NVS WEZLA"}, {"/kopia_usun", "KOPIA USTAWIEN USUN"}, {"/kopia_przywroc", "KOPIA USTAWIEN PRZYWROC"}, {"/kopia_przyjmij", "KOPIA USTAWIEN PRZYJMIJ"} };
  String u = server.uri(), op;
  if (u == "/settings" && server.method() == HTTP_POST) {
    op = "ZMIANA USTAWIEN";
    if (server.args() <= 6) { op += ":"; for (int i = 0; i < server.args(); i++) if (server.argName(i) != "plain") op += " " + server.argName(i); }
  } else for (auto& o : OP) if (u == o[0]) { op = o[1]; break; }
  if (!op.length()) return;
  if (u == "/fw_flash" || u == "/cfg_send" || u == "/fw_end" || u == "/pakiet_akcja") opKtoUstaw((ip + " " + audKto).c_str());
  if (u == "/pakiet_akcja") op += ": " + server.arg("co") + " " + server.arg("kt");
  logf("[AUDYT] %s %s %s\n", ip.c_str(), audKto.c_str(), op.c_str());
}
static bool uriBezZmianyHasel() {      // dostepne mimo domyslnych hasel - zeby dalo sie je zmienic
  String u = server.uri();
  return u == "/settings" || u == "/status" || u == "/logout";
}
// Pelna kontrola z odpowiedzia: 403 (IP), 429 (blokada), 401 (haslo), 403 (domyslne hasla)
static bool authOk() {
  c0Strona();
  server.client().setTimeout(WWW_ZAPIS_MS);           // od 0.97.h: zapis do przegladarki najwyzej 3 s (zamiast 5 s) - patrz WWW_ZAPIS_MS
  String ip = klientIp();
  server.sendHeader("Connection", "close");
  if (mailHttpWl) {                                   // od 0.87: wysylka maila w toku - nic poza odpowiedzia "zajete"
    if (mailOdrz < 65535) mailOdrz++;
    uint32_t s = (millis() - mailHttpStart) / 1000; uint32_t za = s < 45 ? 50 - s : 10;
    server.sendHeader("Retry-After", String(za));
    server.send(503, "text/plain", "Pico zajete - wysylka maila w toku (" + String(s) + " s), sprobuj za ok. " + String(za) + " s");
    return false;
  }
  if (dlHttpWl) {                                     // od 0.97: pobieranie z internetu w toku - tylko odpowiedz "zajete" z postepem
    server.sendHeader("Retry-After", "30");
    server.send(503, "text/plain", "Pico zajete - pobieranie z internetu " + String((unsigned long)(dlGot / 1024)) + "/" + String((unsigned long)(dlSize / 1024)) + " KB, sprobuj za chwile");
    return false;
  }
  if (!ipDozwolone(ip)) { ipOdmowa(ip); server.send(403, "text/plain", "Adres IP " + ip + " niedozwolony (lista w Ustawieniach)"); return false; }
  uint32_t b = blokadaSek(ip);
  if (b) { server.send(429, "text/plain", "Za duzo blednych hasel - sprobuj za " + String(b) + " s"); return false; }
  if (!tokenOk()) { server.send(401, "text/plain", podpisPowod == 2 ? "Wymagane haslo (licznik)" : "Wymagane haslo"); podpisPowod = 0; return false; }
  if (domyslneHasla() && !uriBezZmianyHasel()) {
    server.send(403, "text/plain", "Najpierw ustaw nowe haslo strony (token) i haslo AP: min. 12 znakow, inne niz domyslne (Ustawienia na stronie)");
    return false;
  }
  audytOp(ip);
  return true;
}
static bool needAuth() {
  c0Strona();
  if (upActive) {                                   // odbior pliku: nic innego nie obslugujemy (szybka odmowa)
    server.sendHeader("Connection", "close");
    uint32_t cisza = (millis() - upLastMs) / 1000, zw = cisza < 180 ? 180 - cisza : 1;   // od 0.97: kiedy przerwany odbior zostanie zwolniony
    server.sendHeader("Retry-After", String(cisza > 10 ? (zw < 30 ? zw : 30) : 30));
    server.send(503, "text/plain", "Trwa odbior pliku - odbior " + String((unsigned long)upNext) + "/" + String((unsigned long)upTotal) +
                (cisza > 10 ? " (brak kawalkow od " + String(cisza) + " s - przerwany odbior zostanie zwolniony za " + String(zw) + " s)" : String("")));
    return false;
  }
  return authOk();
}
static uint32_t hdrHex(const char* name) {
  String c = server.header(name);
  if (c.startsWith("0x") || c.startsWith("0X")) c = c.substring(2);
  return strtoul(c.c_str(), NULL, 16);
}

// POST /fw_begin  (X-Total-Size, X-Total-CRC)
void handleFwBegin() {
  rp2040.wdt_reset();
  if (!authOk()) return;
  if (fwState == 1)  { logText("[PICO] Wysylanie pakietu odrzucone - trwa flashowanie wezla (nic nie zmieniono)\n");   // od 0.97.v: audyt START bez tej linii mylil
                       server.send(409, "text/plain", "Trwa flashowanie"); return; }
  if (upActive) {                                     // od 0.97: poprzedni odbior przerwany (np. Ctrl+C w skrypcie)
    if (klientIp() != upIp && millis() - upLastMs < 180000) { logText("[PICO] Wysylanie pakietu odrzucone - trwa odbior z innego adresu\n"); server.send(409, "text/plain", "Trwa odbior pakietu z innego adresu - sprobuj pozniej"); return; }
    upActive = false; if (upFile) upFile.close(); fsP(upPath).remove(upPath);
    logf("[PICO] Przerwany odbior porzucony (%lu KB) - nowy pakiet od poczatku\n", (unsigned long)(upNext / 1024));
  }
  upTotal    = strtoul(server.header("X-Total-Size").c_str(), NULL, 10);
  upTotalCrc = hdrHex("X-Total-CRC");
  bool picoUpd = server.header("X-Target") == "pico";
  if (!picoUpd && server.header("X-Plytka").length()) {   // kontrola plytki od razu - przed usunieciem starego pakietu i logow
    String err, hw = server.header("X-Plytka-Hw");
    if (!plytkaOk(server.header("X-Plytka"), err, hw.length() ? hw.toInt() : -1, true)) {
      server.send(409, "text/plain", "Odrzucone przed wysylaniem (nic nie usunieto): " + err); return;
    }
  }
  const bool naXf = !picoUpd && xfStan == 1;          // pakiet wezla na zewnetrzny flash (od 0.61)
  const uint32_t FS_REZERWA = naXf ? 512 * 1024 : 96 * 1024;   // zostaje wolne po calym pakiecie (uklad: od 0.80 512 KB)
  {                                                   // najpierw sprawdzenie miejsca - przy odmowie nic nie jest usuwane
    uint32_t mozna = miejsceNaPakiet(picoUpd);
    if (upTotal == 0 || upTotal + FS_REZERWA > mozna) {
      char m[200];
      snprintf(m, sizeof(m), "Za malo miejsca na Pico: pakiet %lu KB + rezerwa %lu KB, a nawet po usunieciu starego pakietu i logow wezla bedzie %lu KB. Nic nie usunieto.",
               (unsigned long)(upTotal / 1024), (unsigned long)(FS_REZERWA / 1024), (unsigned long)(mozna / 1024));
      logf("[PICO] %s\n", m);
      server.send(507, "text/plain", m); return;
    }
  }
  if (picoUpd || !naXf) mailPrzedAktualizacja(picoUpd);   // niewyslane logi wezla mailem, zanim znikna (0.86: aktualizacja Pico, od 0.90 tez pakiet firmware)
  // Przed aktualizacja Pico: usun pakiet ESP i pliki pomocnicze (zostaja ustawienia i historia)
  bool tymcz = false;                                 // pakiet na uklad: gdy zmiesci sie obok starego - stary zostaje do weryfikacji nowego
  if (naXf) pkgPrzedNowym();                          // pakiet pewny -> drugi slot, niepewny drugi usuniety
  if (naXf) {
    XfFS.remove(PKG_TMP);
    FSInfo xi; XfFS.info(xi);
    tymcz = (uint32_t)(xi.totalBytes - xi.usedBytes) + nlRozmiar() >= upTotal + FS_REZERWA && fsP(PKG_PATH).exists(PKG_PATH);
  }
  if (picoUpd) pkgUsunWewn();                         // aktualizacja Pico: pakiet wezla na zewnetrznym flashu zostaje
  else if (!tymcz) pkgUsunWszedzie();
  LittleFS.remove(DL_INFO_PATH);                     // pobranie z internetu nieaktualne
  LittleFS.remove(CFGX_KEY_PATH); LittleFS.remove(ETAP_PATH);
  if (picoUpd) { LittleFS.remove(CFG_PENDING_PATH); LittleFS.remove(PICO_BIN); }
  upPath = picoUpd ? PICO_BIN : tymcz ? PKG_TMP : PKG_PATH;
  if (tymcz) logText("[PICO] Nowy pakiet do pliku tymczasowego na zewnetrznym flashu - poprzedni pakiet zostaje do weryfikacji nowego\n");
  if (!picoUpd && !naXf) nlUsunWszystkie("pakietu firmware");   // pakiet wezla na flash wewnetrzny: logi wezla z niego usuwane przed odbiorem
  if (picoUpd) nlUsunWszystkie("aktualizacji Pico");   // od 0.86: obowiazkowo (logi i tak znikaja przy formatowaniu po aktualizacji); logi na zewnetrznym flashu zostaja
  FS& cel = naXf ? XfFS : LittleFS;
  if (upTotal) logZwolnij(upTotal + FS_REZERWA, &cel);  // miejsce kosztem najstarszych logow wezla (na ukladzie: tylko tyle, ile trzeba)
  FSInfo fi; cel.info(fi);
  uint32_t freeB = (uint32_t)(fi.totalBytes - fi.usedBytes);
  if (upTotal == 0 || upTotal + FS_REZERWA > freeB) {
    logf("[PICO] Pakiet %lu B nie zmiesci sie (wolne %lu B)\n", (unsigned long)upTotal, (unsigned long)freeB);
    server.send(507, "text/plain", "Za malo miejsca na Pico"); return;
  }
  if (upFile) upFile.close();
  upFile = fsP(upPath).open(upPath, "w");
  if (!upFile && !naXf && malyOk && fwState != 1) {                           // uszkodzony duzy FS: format (ustawienia i zdarzenia sa na malym FS) i druga proba
    lfsFormatZKopia();
    logText("[PICO] Nie mozna utworzyc pliku w LittleFS - duzy FS sformatowany (ustawienia na malym FS i kopia ustawien wezla zachowane)\n");
    upFile = LittleFS.open(upPath, "w");
  }
  if (!upFile) { server.send(500, "text/plain", "Nie mozna utworzyc pliku"); return; }
  if (!wspWez(WSP_UPLOAD)) { upFile.close(); fsP(upPath).remove(upPath); server.send(409, "text/plain", "Bufor Pico zajety (sesja 4403 albo kopia ustawien) - sprobuj za chwile"); return; }   // od 1.03.a
  upNext = 0; upActive = true; upIp = klientIp(); upLastMs = millis();
  fwState = 0; fwPct = 0; strcpy(fwMsg, "odbior pakietu");
  String miejsce = naXf ? String("zewnetrzny flash ") + xfNazwa + " " + String(xfRozm >> 20) + " MB" + (tymcz ? " (poprzedni pakiet zostaje do weryfikacji nowego)" : "")
                        : String("flash wewnetrzny Pico");
  if (picoUpd) cfgpStop(); else cfgpStart(upTotalCrc, upTotal);
  upTresc = picoUpd ? String("") : server.header("X-Tresc"); upTresc.trim(); if (upTresc.length() > 8) upTresc = "";
  logf("\n[PICO] Odbior %s: %lu B, CRC %08lX -> %s\n", picoUpd ? "AKTUALIZACJI PICO" : "pakietu",
       (unsigned long)upTotal, (unsigned long)upTotalCrc, miejsce.c_str());
  server.sendHeader("X-Miejsce", miejsce);               // skrypt pokazuje, dokad idzie pakiet
  server.send(200, "text/plain", "OK 0");
}

// POST /fw_chunk  (multipart, X-Offset, X-Chunk-CRC) - dane w RAM, zapis dopiero po zgodnym CRC
void handleFwChunkData() {
  HTTPUpload& up = server.upload();
  rp2040.wdt_reset();
  if (up.status == UPLOAD_FILE_START) {
    chunkLen = 0; chunkOverflow = false; chunkResult = 0;
    chunkT0 = millis();
    chunkOffset = strtoul(server.header("X-Offset").c_str(), NULL, 10);
    chunkExpCrc = hdrHex("X-Chunk-CRC");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (chunkLen + up.currentSize > CHUNK_MAX) { chunkOverflow = true; return; }
    memcpy(chunkBuf + chunkLen, up.buf, up.currentSize);
    chunkLen += up.currentSize;
  }
}

static bool chunkShaOk() {
  uint8_t d[32]; Sha256 s; shaInit(s); shaUpd(s, chunkBuf, chunkLen); shaFin(s, d);
  return ctEq(hexStr(d, 32), server.header("X-Chunk-SHA"));
}
void handleFwChunkDone() {
  rp2040.wdt_reset();
  if (!tokenOk() || !upActive || klientIp() != upIp) chunkResult = 2;   // fragmenty tylko od tego, kto zaczal
  else if (chunkOverflow)            chunkResult = 6;
  else if (chunkOffset != upNext)    chunkResult = 3;
  else if ((~crc32Calc(0xFFFFFFFF, chunkBuf, chunkLen)) != chunkExpCrc) chunkResult = 4;
  else if (!chunkShaOk()) chunkResult = 4;                 // skrot SHA-256 z podpisanego naglowka (CRC da sie podrobic)
  else {
    uint32_t tw = millis();
    sumRxMs += tw - chunkT0;
    if (upPath != PICO_BIN) cfgpKawalek(chunkBuf, chunkLen, chunkOffset);   // konfiguracja szyfrowana przed zapisem
    size_t w = upFile ? upFile.write(chunkBuf, chunkLen) : 0;
    sumWrMs += millis() - tw; sumChunks++;
    if (w != chunkLen) chunkResult = 5;
    else { upNext += chunkLen; chunkResult = 1; upLastMs = millis(); }
  }
  switch (chunkResult) {
    case 1: {
      int pct = upTotal ? (int)((uint64_t)upNext * 100 / upTotal) : 0;
      if (pct / 10 != (int)((uint64_t)(upNext - chunkLen) * 100 / (upTotal ? upTotal : 1)) / 10)
        { logf("[PICO] Odebrano %lu/%lu KB (%d%%) - sredni czas kawalka: odbior z sieci %lu ms, zapis %s %lu ms\n",
               (unsigned long)(upNext / 1024), (unsigned long)(upTotal / 1024), pct,
               (unsigned long)(sumChunks ? sumRxMs / sumChunks : 0), &fsP(upPath) == &XfFS ? "zew. flash" : "flash", (unsigned long)(sumChunks ? sumWrMs / sumChunks : 0));
          sumRxMs = sumWrMs = sumChunks = 0; }
      server.send(200, "text/plain", "OK " + String((unsigned long)upNext));
      break;
    }
    case 2: server.send(401, "text/plain", "Brak autoryzacji albo brak /fw_begin"); break;
    case 3: server.send(409, "text/plain", "NEXT " + String((unsigned long)upNext)); break;
    case 4: logf("[PICO] Zle CRC kawalka @%lu - ponowienie\n", (unsigned long)chunkOffset);
            server.send(400, "text/plain", "CRC kawalka niezgodne"); break;
    case 5: upActive = false; if (upFile) upFile.close();
            if (malyOk && fwState != 1) {              // uszkodzony duzy FS: format (ustawienia i zdarzenia sa na malym FS)
              lfsFormatZKopia();
              logText("[PICO] BLAD zapisu kawalka do LittleFS - duzy FS sformatowany (ustawienia na malym FS i kopia ustawien wezla zachowane), ponow wysylanie\n");
              server.send(500, "text/plain", "Blad zapisu - duzy FS naprawiony, ponow wysylanie");
            } else { logText("[PICO] BLAD zapisu kawalka do LittleFS\n"); server.send(500, "text/plain", "Blad zapisu"); }
            break;
    default: server.send(413, "text/plain", "Kawalek za duzy"); break;
  }
}

// POST /fw_end - kontrola CRC całego pliku ODCZYTANEGO z pamięci Pico
// Wyciaga opis (wpis INFO) z pakietu do /pkg.info
void savePkgInfo() {
  File f = fsP(PKG_PATH).open(PKG_PATH, "r"); if (!f) return;
  PkgHdr h; PkgEnt e; bool found = false;
  if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.count <= 8)
    for (int i = 0; i < h.count && !found; i++)
      if (f.read((uint8_t*)&e, sizeof(e)) == sizeof(e) && e.offset == INFO_OFFSET && e.size < 2000) found = true;
  File o = fsP(PKG_INFO_PATH).open(PKG_INFO_PATH, "w");
  if (o) {
    if (found && f.seek(e.dataPos)) { for (uint32_t k = 0; k < e.size; k++) { int c = f.read(); if (c < 0) break; o.write((uint8_t)c); } }
    else o.print("(pakiet bez opisu - zbudowany starszym skryptem)");
    o.close();
  }
  f.close();
}

void loadPkgMode() {
  String l = fsP(PKG_OK_PATH).exists(PKG_OK_PATH) ? infoLine(readFileStr(PKG_INFO_PATH), "tryb:") : String("");
  pkgMode = l.length() > 6 ? l.substring(6) : String("");
  pkgMode.trim();
}

void handleInfo() {
  bool zaj = lfsZajety();                              // od 0.75: w trakcie wgrywania z flasha wewnetrznego bez czytania LittleFS
  String pkg = zaj ? String("(trwa wgrywanie - opis po zakonczeniu)") : fsP(PKG_OK_PATH).exists(PKG_OK_PATH) ? readFileStr(PKG_INFO_PATH) : String("brak kompletnego pakietu");
  String node = zaj ? String("(trwa wgrywanie)") : readFileStr(NODE_INFO_PATH);
  node.replace("FW|", "Firmware wgrany ");
  node.replace("CFG|", "Konfiguracja wgrana ");
  node.replace("OTA|", "OTA wgrane ");
  node.replace("\r", "");
  while (node.indexOf("\n\n") >= 0) node.replace("\n\n", "\n");   // od 1.04.b: bez pustych linii
  node.trim();
  char nn[12] = ""; if (logNodeNum) snprintf(nn, sizeof(nn), ", !%08lx", (unsigned long)logNodeNum);   // WEZEL TERAZ: czyta skrypt (downgrade, --wgrane-wersje); strona go ukrywa
  String wez = nodeFw[0] ? String("firmware ") + nodeFw + (nodeLong[0] ? String(", ") + nodeLong + (nodeShort[0] ? String(" / ") + nodeShort : String("")) : String("")) +
               String(nn) : String("brak odczytu (wezel jeszcze nie polaczony przez API)");
  String prog;                                         // rozmiar programu Pico wobec limitu (koniec obszaru programu minus maly FS)
  if (&__flash_binary_end) {
    uint32_t uz = &__flash_binary_end - (uint8_t*)XIP_BASE, lim = (UKLAD3 ? &_FS_start : &_FS_start - MALY_FS_ROZM_STARY) - (uint8_t*)XIP_BASE;
    prog = "program " + String(uz / 1024) + " KB z " + String(lim / 1024) + " KB (zapas " + String(uz < lim ? (lim - uz) / 1024 : 0) + " KB" +
           (uz < lim ? String(")") : String(") - ZA DUZY, maly FS wylaczony")) + ", maly FS " + (malyOk ? "wlaczony" : "WYLACZONY") +
           (UKLAD3 ? ", podzial flasha: 3 partycje" : ", STARY podzial flasha - wybierz w IDE Flash Size z cfg 128KB");
  } else prog = "rozmiar programu nieznany";
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", "PICO " + String(PICO_WYSW) + ": " + prog + "\n\n" + naprawyTxt() + "\nWEZEL TERAZ (wedlug wezla):\n" + wez + "\n\nPAKIET NA PICO:\n" + pkg + "\n\nOSTATNIO WGRANE DO WEZLA:\n" + (node.length() ? node : String("brak danych")));
}

// Czy plik to program tego projektu: w .bin musi byc znacznik "PICOVER=" (PICO_VER_TAG, od 0.23).
// Chroni przed wgraniem przez pomylke innego programu (Pico stracilby Wi-Fi i strone).
String picoBinTag(const char* path, const char* TAG, size_t ML) {   // tekst po znaczniku w pliku programu Pico (do ML znakow)
  File f = LittleFS.open(path, "r"); if (!f) return "";
  const size_t TL = strlen(TAG);
  uint8_t b[512 + 48]; size_t keep = 0, n; String v;
  while (!v.length() && (n = f.read(b + keep, 512)) > 0) {
    size_t tot = keep + n;
    for (size_t i = 0; i + TL + ML <= tot || (i + TL <= tot && n < 512); i++)
      if (memcmp(b + i, TAG, TL) == 0) { for (size_t j = i + TL; j < tot && b[j] && j < i + TL + ML; j++) v += (char)b[j]; break; }
    keep = tot < TL + ML ? tot : TL + ML;
    memmove(b, b + tot - keep, keep);
    rp2040.wdt_reset();
  }
  f.close();
  return v;
}
String picoBinVer(const char* path) { return picoBinTag(path, "PICOVER=", 16); }   // wersja z pliku programu Pico
static void updOczekZapisz(const char* path) {     // przed wgraniem: zapamietaj znacznik kompilacji nowego programu
  String b = picoBinTag(path, "PICOBLD=", 20);
  File m = fsP(UPD_OCZEK).open(UPD_OCZEK, "w"); if (m) { m.print(b); m.close(); }
}
bool picoBinOk(const char* path) {
  static const char TAG[] = "PICOVER=";
  const size_t TL = sizeof(TAG) - 1;
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  uint8_t b[512 + 16]; size_t keep = 0, n; bool ok = false;
  if (f.read(b, 4) == 4 && memcmp(b, "UF2\n", 4) == 0) {        // plik .uf2 (format dla BOOTSEL), nie .bin - wgrany zepsulby Pico
    f.close(); logText("[PICO] Plik aktualizacji to .uf2 - potrzebny .bin\n"); return false;
  }
  f.seek(0);
  while (!ok && (n = f.read(b + keep, 512)) > 0) {
    size_t tot = keep + n;
    for (size_t i = 0; i + TL <= tot; i++) if (memcmp(b + i, TAG, TL) == 0) { ok = true; break; }
    keep = tot < TL - 1 ? tot : TL - 1;
    memmove(b, b + tot - keep, keep);
    rp2040.wdt_reset();
  }
  f.close();
  return ok;
}

void handleFwEnd() {
  pklZmiana();
  rp2040.wdt_reset();
  if (!authOk()) return;
  if (!upActive) { server.send(409, "text/plain", "Brak /fw_begin"); return; }
  if (klientIp() != upIp) { server.send(409, "text/plain", "Odbior rozpoczety z innego adresu"); return; }
  if (upNext != upTotal)       { server.send(409, "text/plain", "NEXT " + String((unsigned long)upNext)); return; }
  if (upFile) upFile.close();
  uint32_t crc = 0xFFFFFFFF, tot = 0; bool crcOk;
  if (upPath == PICO_BIN) {
    File f = LittleFS.open(upPath, "r"); size_t n;
    while (f && (n = f.read(chunkBuf, 4096)) > 0) { crc = crc32Calc(crc, chunkBuf, n); tot += n; rp2040.wdt_reset(); }
    if (f) f.close();
    crcOk = (~crc) == upTotalCrc;
  } else crcOk = pkgCrcPlik(upPath, upTotalCrc, &tot);
  upActive = false;
  bool zaszyfr = upPath != PICO_BIN && cfgpStop();
  if (tot != upTotal || !crcOk) {
    fsP(upPath).remove(upPath);
    logf("[PICO] Kontrola calego pakietu NIEZGODNA (odczytano %u B) - usuniety\n", (unsigned)tot);
    server.send(400, "text/plain", "CRC calego pakietu niezgodne - pakiet usuniety");
    return;
  }
  if (upPath == PICO_BIN && !picoBinOk(PICO_BIN)) {
    LittleFS.remove(PICO_BIN);
    logText("[PICO] Odrzucono plik aktualizacji Pico - to nie jest program Pico2W flasher (brak znacznika PICOVER)\n");
    server.send(400, "text/plain", "To nie jest program Pico2W flasher (brak znacznika wersji) - odrzucony, Pico zostaje przy obecnym programie");
    return;
  }
  if (upPath == PICO_BIN) {
    String err;
    if (!wersjaDozwolona(picoBinVer(PICO_BIN), PICO_VERSION, "Program Pico", err)) {
      LittleFS.remove(PICO_BIN);
      server.send(400, "text/plain", err);
      return;
    }
  }
  if (upPath == PICO_BIN) {                          // aktualizacja Pico: zlec wgranie i restart
    { File m = LittleFS.open(PICO_LORA_FLAG, "w"); if (m) { m.print(PICO_WYSW); m.close(); } }   // potwierdzenie LoRa po starcie
    updOczekZapisz(PICO_BIN);
    picoOTA.begin();
    picoOTA.addFile(PICO_BIN);
    picoOTA.commit();
    logf("[PICO] Aktualizacja Pico %u B zweryfikowana - restart i wgranie\n", (unsigned)tot);
    picoRebootFw = true; picoRebootAt = millis() + 1500;
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "OK aktualizacja Pico zweryfikowana - Pico wgrywa ja i restartuje sie (ok. 30 s)");
    return;
  }
  if (upPath == PKG_TMP) {                           // nowy pakiet zweryfikowany - dopiero teraz zastepuje poprzedni
    pkgUsunWszedzie();
    if (!XfFS.rename(PKG_TMP, PKG_PATH)) {
      XfFS.remove(PKG_TMP); upPath = PKG_PATH;
      logText("[PICO] Zewnetrzny flash: nie mozna zamienic pakietu (blad zapisu) - pakiet usuniety, wyslij ponownie\n");
      server.send(500, "text/plain", "Blad zamiany pakietu na zewnetrznym flashu - wyslij ponownie"); return;
    }
    upPath = PKG_PATH; pkgUstalGdzie();
    logText("[PICO] Poprzedni pakiet zastapiony nowym (zweryfikowanym)\n");
  }
  if (zaszyfr) logText("[PICO] Konfiguracja w pakiecie zaszyfrowana kluczem Pico\n");
  metaZapisz(1, pkgNastNr(), false, false); metaUstawTresc(1, upTresc);
  { File m = fsP(PKG_OK_PATH).open(PKG_OK_PATH, "w"); if (m) { m.print(upTotalCrc, HEX); m.close(); } }
  savePkgInfo();
  loadPkgMode();
  fwState = 0; fwPct = 0; strcpy(fwMsg, "pakiet gotowy");
  logf("[PICO] Pakiet kompletny i zweryfikowany z pamieci: %u B, CRC OK\n", (unsigned)tot);
  server.send(200, "text/plain", "OK pakiet " + String((unsigned long)tot) + " B, CRC zgodne" + (pkgNaXf ? String(", na zewnetrznym flashu ") + xfNazwa : String(", na flashu wewnetrznym Pico")));
}

void handleFwFlash() {
  if (!authOk()) return;
  pkgOstatniNa1();
  if (fwState == 1)                 { server.send(409, "text/plain", "Flashowanie juz trwa"); return; }
  if (!fsP(PKG_PATH).exists(PKG_PATH))   { server.send(404, "text/plain", "Brak pakietu na Pico"); return; }
  if (!fsP(PKG_OK_PATH).exists(PKG_OK_PATH)){ server.send(409, "text/plain", "Pakiet niekompletny lub niezweryfikowany - wyslij ponownie"); return; }
  if (!heltecMounted)               { server.send(409, "text/plain", "ESP32-S3 nie jest podlaczony"); return; }
  strncpy(opTime, server.header("X-Time").c_str(), sizeof(opTime) - 1);
  flTylkoOta = false; flTylkoApp = false; flBezCfg = false;
  fwState = 1; fwPct = 0; strcpy(fwMsg, "zlecone");
  reqCmd = 6;
  server.send(200, "text/plain", "Flashowanie uruchomione");
}

void handleCfgSend() {
  if (!authOk()) return;
  pkgOstatniNa1();
  if (fwState == 1)                 { server.send(409, "text/plain", "Trwa inna operacja"); return; }
  if (!fsP(PKG_OK_PATH).exists(PKG_OK_PATH)){ server.send(409, "text/plain", "Brak kompletnego pakietu na Pico"); return; }
  if (!heltecMounted)               { server.send(409, "text/plain", "ESP32-S3 nie jest podlaczony"); return; }
  strncpy(opTime, server.header("X-Time").c_str(), sizeof(opTime) - 1);
  fwState = 1; fwPct = 0; strcpy(fwMsg, "zlecone");
  reqCmd = 7;
  server.send(200, "text/plain", "Wysylanie konfiguracji uruchomione");
}

void handleFwStatus() {
  // Format dla skryptu: STAN|procent|komunikat
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", String(fwStateName()) + "|" + String(fwPct) + "|" + fwMsg);
}

// ---- Ustawienia (plik tekstowy klucz=wartosc) ----
static bool ustPrzeniesione = false;                // ustawienia zmienione przy wczytaniu - zapisac
void loadSettings() {
  cfg.apSsid = DEF_AP_SSID; cfg.apPass = DEF_AP_PASS; cfg.tokSol = cfg.tokHash = ""; cfg.tokSlabe = true;
  cfg.staSsid = ""; cfg.staPass = ""; cfg.sta = false; cfg.ch = 1; cfg.senders = ""; cfg.url = ""; cfg.logOn = true;
  cfg.brakOdp = 15; cfg.rstPin = 22; cfg.rstSek = 5; cfg.rstHigh = false; cfg.ochr = 1; cfg.autoLim = 0;   // od 1.00.c domyslnie TPS2553 (impuls 0 V)
  cfg.pmTime = "0"; cfg.pmCzuw = 30; cfg.vKor = 0; cfg.vProg = 0; cfg.ipAllow = ""; cfg.syslog = ""; cfg.slStart = true; cfg.pryw = 1; cfg.netTest = "google.com"; cfg.dgDo = 0; cfg.mtCzas = 0; cfg.mtCzasP = 0xFFFFFFFFu; cfg.netMode = "wifi"; cfg.ethMod = 0; cfg.ethSpi = 10; cfg.ethInt = true; cfg.ethPred = 0; cfg.ethMacTryb = 0; cfg.ethMac = ""; cfg.xfSpi = 20; cfg.logApiAuto = true; cfg.zasLora = true; cfg.logFlash = true; cfg.zewFlash = true; cfg.logFiltr = ""; cfg.mailSerwer = cfg.mailLogin = cfg.mailHaslo = cfg.mailDo = ""; cfg.mailOn = false; cfg.plytka = true; cfg.mailOkres = 7; cfg.mailAlarm = true; cfg.termZr = 0; cfg.termZal = 2; cfg.termWyl = 5; cfg.termPop = 0; cfg.termBrakMin = 30; cfg.termBrakZal = false; cfg.termNisko = false;
  cfg.mbOn = false; cfg.mbBaud = 9600; cfg.mbOdpyt = 30; cfg.mbWysyl = 15; cfg.termMb = 1; for (auto& m : cfg.mb) m = ""; cfg.strona = true; cfg.hop = 3; cfg.staIp = cfg.staMask = cfg.staGw = cfg.staDns = "";
  cfg.ethIp = cfg.ethMask = cfg.ethGw = cfg.ethDns = ""; cfg.fwOst = ""; cfg.picoId = ""; cfg.nazwa = MDNS_NAME; cfg.mqttProxy = false; cfg.logBezMqtt = true; cfg.logBezNoCh = false; cfg.kopiaUst = true; cfg.strazWer = true; cfg.mqttDown = false; cfg.wezelOk = false; cfg.apMqtt = cfg.apTls = cfg.apNtp = cfg.apMcast = false; cfg.apBroker = "loranet.pl:1883"; cfg.apWez = ""; cfg.ruchMq = false; cfg.ruchBroker = cfg.ruchFiltr = cfg.ruchUser = cfg.ruchHaslo = ""; cfg.ruchKorzen = "meshlog";
  for (int i = 0; i < 5; i++) cfg.cmd[i] = CMD_DEF[i];
  for (auto& k : cfg.krt) k = ""; cfg.loraAdr = ""; cfg.adrWymag = false;
  File f = fsP(SETTINGS_PATH).open(SETTINGS_PATH, "r");
  if (!f && malyOk) { f = LittleFS.open(SETTINGS_PATH, "r"); if (f) logText("[PICO] Ustawienia: brak na malym FS - odtworzone z kopii w duzym\n"); }
  if (!f) { logText("[PICO] Ustawienia: BRAK PLIKU - uzywam domyslnych\n"); tokUstaw(DEF_TOKEN); picoIdNowy(); return; }
  static bool juzW = false; if (!juzW) logText("[PICO] Ustawienia wczytane z pliku\n"); juzW = true;   // po aktualizacji wczytywane 2x - wpis raz
  bool sprzed047 = true;                               // plik bez ustawien termostatu = zapisany przed 0.47
  while (f.available()) {
    String l = f.readStringUntil('\n'); l.trim();
    int e = l.indexOf('='); if (e < 1) continue;
    String k = l.substring(0, e), v = l.substring(e + 1);
    if (k == "term_zr") sprzed047 = false;
    if (k == "ap_ssid" && v.length()) cfg.apSsid = v;
    else if (k == "ap_pass" && v.length() >= 8) cfg.apPass = v;
    else if (k == "tok_sol" && v.length() == 32) cfg.tokSol = v;
    else if (k == "tok_hash" && v.length() == 64) cfg.tokHash = v;
    else if (k == "tok_slabe") cfg.tokSlabe = v == "1";
    else if (k == "sta_ssid") cfg.staSsid = v;
    else if (k == "sta_pass") cfg.staPass = v;
    else if (k == "sta") cfg.sta = (v == "1");
    else if (k == "ch") cfg.ch = constrain(v.toInt(), 0, 7);
    else if (k == "senders") cfg.senders = v;
    else if (k == "url") cfg.url = v;
    else if (k == "log") cfg.logOn = (v != "0");
    else if (k == "brak_odp") cfg.brakOdp = constrain(v.toInt(), 0, 1440);
    else if (k == "ochrona") cfg.ochr = constrain(v.toInt(), 0, 3);
    else if (k == "auto_lim") cfg.autoLim = constrain(v.toInt(), 0, 1);
    else if (k == "rst_pin") {}                         // od 0.55 pin resetu staly: GP22
    else if (k == "rst_sek") cfg.rstSek = constrain(v.toInt(), 1, 60);
    else if (k == "rst_hi") cfg.rstHigh = (v != "0");
    else if (k == "pm_time" && pmTimeOk(v)) cfg.pmTime = v;
    else if (k == "pm_czuw") cfg.pmCzuw = constrain(v.toInt(), 1, 240);
    else if (k == "v_kor") cfg.vKor = constrain(v.toFloat(), -1.0f, 1.0f);
    else if (k == "v_prog") cfg.vProg = constrain(v.toFloat(), 0.0f, 5.5f);
    else if (k == "ip_allow") cfg.ipAllow = v;
    else if (k == "net_test") cfg.netTest = v;
    else if (k == "syslog") cfg.syslog = v;
    else if (k == "syslog_start") cfg.slStart = v != "0";
    else if (k == "prywatnosc") cfg.pryw = (uint8_t)constrain(v.toInt(), 0, 2);
    else if (k == "pkg_key") cfg.pkgKlucz = v;
    else if (k == "dg_do") cfg.dgDo = strtoul(v.c_str(), nullptr, 10);
    else if (k == "mt_czas") cfg.mtCzas = strtoul(v.c_str(), nullptr, 10);
    else if (k == "mt_czas_pico") cfg.mtCzasP = strtoul(v.c_str(), nullptr, 10);   // od 0.97.d: osobny znacznik dla programu Pico
    else if (k == "eth_mod") cfg.ethMod = v.toInt() == 1 ? 1 : 0;
    else if (k == "xf_spi") { int x = v.toInt(); cfg.xfSpi = (x == 4 || x == 10 || x == 30) ? x : 20; }
    else if (k == "eth_int") cfg.ethInt = v.toInt() != 0;
    else if (k == "eth_pred") { int x = v.toInt(); cfg.ethPred = (x == 10 || x == 100 || x == 11 || x == 101) ? x : 0; }
    else if (k == "eth_mac_tryb") { int x = v.toInt(); cfg.ethMacTryb = (x == 1 || x == 2) ? x : 0; }
    else if (k == "eth_mac") cfg.ethMac = v;
    else if (k == "eth_spi") { int x = v.toInt(); cfg.ethSpi = (x == 4 || x == 20 || x == 30) ? x : 10; }
    else if (k == "log_api_auto") cfg.logApiAuto = (v != "0");
    else if (k == "mqtt_proxy") cfg.mqttProxy = (v == "1");
    else if (k == "log_mqtt_pomin") cfg.logBezMqtt = (v == "1");
    else if (k == "log_noch_pomin") cfg.logBezNoCh = (v == "1");
    else if (k == "kopia_ust") cfg.kopiaUst = (v == "1");
    else if (k == "straz_wer") cfg.strazWer = (v == "1");   // od 1.04.d
    else if (k == "mqtt_down") cfg.mqttDown = (v == "1");
    else if (k == "ap_mqtt") cfg.apMqtt = (v == "1");
    else if (k == "ap_tls") cfg.apTls = (v == "1");
    else if (k == "ap_ntp") cfg.apNtp = (v == "1");
    else if (k == "ap_mcast") cfg.apMcast = (v == "1");
    else if (k == "ap_broker") cfg.apBroker = v;
    else if (k == "ap_wez") cfg.apWez = v;
    else if (k == "ruch_mqtt") cfg.ruchMq = (v == "1");
    else if (k == "ruch_broker") cfg.ruchBroker = v;
    else if (k == "ruch_filtr") cfg.ruchFiltr = v;
    else if (k == "ruch_user") cfg.ruchUser = v;
    else if (k == "ruch_haslo") cfg.ruchHaslo = v;
    else if (k == "ruch_korzen") cfg.ruchKorzen = v;
    else if (k == "zas_lora") cfg.zasLora = (v != "0");
    else if (k == "log_flash") cfg.logFlash = (v != "0");
    else if (k == "zew_flash") cfg.zewFlash = (v != "0");
    else if (k == "log_filtr") cfg.logFiltr = v;
    else if (k == "mail_serwer") cfg.mailSerwer = v;
    else if (k == "mail_on") { cfg.mailOn = (v == "1"); mailOnJest = true; }
    else if (k == "mail_login") cfg.mailLogin = v;
    else if (k == "mail_haslo") cfg.mailHaslo = v;
    else if (k == "mail_do") cfg.mailDo = v;
    else if (k == "plytka") cfg.plytka = (v != "0");
    else if (k == "mail_okres") cfg.mailOkres = v.toInt();
    else if (k == "mail_alarm") cfg.mailAlarm = (v != "0");
    else if (k == "term_zr") cfg.termZr = constrain(v.toInt(), 0, 3);
    else if (k == "term_zal") cfg.termZal = v.toFloat();
    else if (k == "term_wyl") cfg.termWyl = v.toFloat();
    else if (k == "term_pop") cfg.termPop = v.toFloat();
    else if (k == "term_brak_min") cfg.termBrakMin = v.toInt();
    else if (k == "term_brak") cfg.termBrakZal = (v == "1");
    else if (k == "term_nisko") cfg.termNisko = (v == "1");
    else if (k == "mb_on") cfg.mbOn = (v == "1");
    else if (k == "mb_baud") cfg.mbBaud = v.toInt();
    else if (k == "mb_odpyt") cfg.mbOdpyt = v.toInt();
    else if (k == "mb_wysyl") cfg.mbWysyl = v.toInt();
    else if (k == "term_mb") cfg.termMb = constrain(v.toInt(), 1, 8);
    else if (k.length() == 3 && k.startsWith("mb") && k[2] >= '1' && k[2] <= '8') cfg.mb[k[2] - '1'] = v;
    else if (k == "strona") cfg.strona = (v != "0");
    else if (k == "hop") cfg.hop = constrain(v.toInt(), 0, 7);
    else if (k == "net_mode") cfg.netMode = (v == "brak" || v == "eth" || v == "oba") ? v : String("wifi");
    else if (k == "sta_ip") cfg.staIp = v;
    else if (k == "sta_mask") cfg.staMask = v;
    else if (k == "sta_gw") cfg.staGw = v;
    else if (k == "sta_dns") cfg.staDns = v;
    else if (k == "eth_ip") cfg.ethIp = v;
    else if (k == "fw_ost") cfg.fwOst = v;
    else if (k == "wezel_ok") { cfg.wezelOk = (v == "1"); wezelOkJest = true; }
    else if (k == "eth_mask") cfg.ethMask = v;
    else if (k == "eth_gw") cfg.ethGw = v;
    else if (k == "eth_dns") cfg.ethDns = v;
    else if (k == "nazwa") { v.toLowerCase(); if (nazwaOk(v)) cfg.nazwa = v; }
    else if (k.length() == 4 && k.startsWith("krt") && k[3] >= '0' && k[3] <= '7') cfg.krt[k[3] - '0'] = v;
    else if (k == "lora_adr") cfg.loraAdr = v;
    else if (k == "adr_wymag") cfg.adrWymag = v == "1";
    else for (int i = 0; i < 5; i++) if (k == CMD_KEYS[i] && v.length()) cfg.cmd[i] = v;
  }
  f.close();
  (void)sprzed047; (void)mailOnJest;                   // od 1.05.b: migracje ze starych wersji usuniete
  if (!cfg.tokHash.length() || !cfg.tokSol.length()) tokUstaw(String(DEF_TOKEN));   // brak skrotu: haslo domyslne
  picoIdNowy();
  static bool juzId = false;
  if (!juzId) { logf("[PICO] Identyfikator Pico: %s\n", cfg.picoId.c_str()); if (cfg.nazwa != MDNS_NAME) logf("[PICO] Nazwa Pico: %s\n", cfg.nazwa.c_str()); juzId = true; }
}
static void apS(String& t, const char* fmt, ...) {      // printf do String (ustawienia)
  char b[512]; va_list v; va_start(v, fmt); vsnprintf(b, sizeof(b), fmt, v); va_end(v); t += b;
}
// Zapis bezpieczny: plik tymczasowy, sprawdzenie rozmiaru, podmiana - brak miejsca albo zanik zasilania nie ucina pliku.
static bool zapiszBezp(FS& fs, const char* path, const String& t) {
  const char* TMP = "/settings.tmp";
  File f = fs.open(TMP, "w"); if (!f) return false;
  size_t n = f.print(t); f.close();
  File c = fs.open(TMP, "r"); size_t z = c ? c.size() : 0; if (c) c.close();
  if (!n || n != t.length() || z != n) { fs.remove(TMP); return false; }
  if (!fs.rename(TMP, path)) { fs.remove(path); if (!fs.rename(TMP, path)) return false; }
  return true;
}
void ustawUsun() { MalyFS.remove(SETTINGS_PATH); LittleFS.remove(SETTINGS_PATH); }   // ustawienia domyslne: oba miejsca
// od 0.97.q: zmiany cfg z rdzenia 1 (wgrywanie) przekazywane rdzeniowi 0 - cfg ma pola String, zmiana z dwoch rdzeni
// naraz moze zepsuc sterte. Rdzen 1 tylko zostawia zlecenie, rdzen 0 zmienia cfg i zapisuje (cfgZRdzenia1Usluga w loop).
static char c1FwOst[40]; static volatile bool c1FwReq = false, c1OkReq = false;
void cfgZRdzenia1(const char* fw, bool wezelOk) {
  if (get_core_num() == 0) { if (fw) cfg.fwOst = fw; if (wezelOk) cfg.wezelOk = true; saveSettings(); return; }
  if (fw) { strncpy(c1FwOst, fw, sizeof(c1FwOst) - 1); c1FwOst[sizeof(c1FwOst) - 1] = 0; __dmb(); c1FwReq = true; }
  if (wezelOk) c1OkReq = true;
}
static void cfgZRdzenia1Usluga() {
  bool z = false;
  if (c1FwReq) { __dmb(); cfg.fwOst = c1FwOst; c1FwReq = false; z = true; }
  if (c1OkReq) { cfg.wezelOk = true; c1OkReq = false; z = true; }
  if (z) saveSettings();
}
bool saveSettings() {
  String t; t.reserve(3072);
  apS(t, "ap_ssid=%s\nap_pass=%s\ntok_sol=%s\ntok_hash=%s\ntok_slabe=%d\nsta=%d\nsta_ssid=%s\nsta_pass=%s\nch=%d\nsenders=%s\nlog=%d\n",
           cfg.apSsid.c_str(), cfg.apPass.c_str(), cfg.tokSol.c_str(), cfg.tokHash.c_str(), cfg.tokSlabe ? 1 : 0, cfg.sta ? 1 : 0, cfg.staSsid.c_str(),
           cfg.staPass.c_str(), cfg.ch, cfg.senders.c_str(), cfg.logOn ? 1 : 0);
  for (int i = 0; i < 5; i++) apS(t, "%s=%s\n", CMD_KEYS[i], cfg.cmd[i].c_str());
  for (int i = 0; i < 8; i++) apS(t, "krt%d=%s\n", i, cfg.krt[i].c_str());
  apS(t, "lora_adr=%s\nadr_wymag=%d\n", cfg.loraAdr.c_str(), cfg.adrWymag ? 1 : 0);
  apS(t, "url=%s\n", cfg.url.c_str());
  apS(t, "brak_odp=%d\nrst_pin=%d\nrst_sek=%d\nrst_hi=%d\nochrona=%d\nauto_lim=%d\n", cfg.brakOdp, cfg.rstPin, cfg.rstSek, cfg.rstHigh ? 1 : 0, cfg.ochr, cfg.autoLim);
  apS(t, "pm_time=%s\npm_czuw=%d\n", cfg.pmTime.c_str(), cfg.pmCzuw);
  apS(t, "v_kor=%.2f\nv_prog=%.2f\n", cfg.vKor, cfg.vProg);
  apS(t, "ip_allow=%s\n", cfg.ipAllow.c_str());
  apS(t, "net_test=%s\nsyslog=%s\nsyslog_start=%d\nprywatnosc=%d\n", cfg.netTest.c_str(), cfg.syslog.c_str(), cfg.slStart ? 1 : 0, cfg.pryw);
  if (cfg.pkgKlucz.length()) apS(t, "pkg_key=%s\n", cfg.pkgKlucz.c_str());   // tylko w pliku ustawien - nigdy na stronie / w skrypcie
  apS(t, "dg_do=%lu\nmt_czas=%lu\nmt_czas_pico=%lu\n", (unsigned long)cfg.dgDo, (unsigned long)cfg.mtCzas, (unsigned long)cfg.mtCzasP);
  apS(t, "eth_spi=%d\neth_int=%d\neth_pred=%d\neth_mac_tryb=%d\neth_mac=%s\n", cfg.ethSpi, cfg.ethInt ? 1 : 0, cfg.ethPred, cfg.ethMacTryb, cfg.ethMac.c_str());
  apS(t, "xf_spi=%d\n", cfg.xfSpi);
  apS(t, "eth_mod=%d\nlog_api_auto=%d\nzas_lora=%d\nlog_flash=%d\nstrona=%d\nhop=%d\n", cfg.ethMod, cfg.logApiAuto ? 1 : 0, cfg.zasLora ? 1 : 0, cfg.logFlash ? 1 : 0, cfg.strona ? 1 : 0, cfg.hop);
  apS(t, "zew_flash=%d\n", cfg.zewFlash ? 1 : 0);
  t += "log_filtr="; t += cfg.logFiltr; t += "\n";
  apS(t, "mail_on=%d\nmail_serwer=%s\nmail_login=%s\nmail_haslo=%s\nmail_do=%s\n", cfg.mailOn ? 1 : 0, cfg.mailSerwer.c_str(), cfg.mailLogin.c_str(), cfg.mailHaslo.c_str(), cfg.mailDo.c_str());
  apS(t, "plytka=%d\nmail_okres=%d\nmail_alarm=%d\n", cfg.plytka ? 1 : 0, cfg.mailOkres, cfg.mailAlarm ? 1 : 0);
  apS(t, "term_zr=%d\nterm_zal=%.1f\nterm_wyl=%.1f\nterm_pop=%.1f\nterm_brak_min=%d\nterm_brak=%d\nterm_nisko=%d\n", cfg.termZr, cfg.termZal, cfg.termWyl,
           cfg.termPop, cfg.termBrakMin, cfg.termBrakZal ? 1 : 0, cfg.termNisko ? 1 : 0);
  apS(t, "mb_on=%d\nmb_baud=%d\nmb_odpyt=%d\nmb_wysyl=%d\nterm_mb=%d\n", cfg.mbOn ? 1 : 0, cfg.mbBaud, cfg.mbOdpyt, cfg.mbWysyl, cfg.termMb);
  for (int i = 0; i < 8; i++) apS(t, "mb%d=%s\n", i + 1, cfg.mb[i].c_str());
  apS(t, "net_mode=%s\nsta_ip=%s\nsta_mask=%s\nsta_gw=%s\nsta_dns=%s\n", cfg.netMode.c_str(), cfg.staIp.c_str(),
           cfg.staMask.c_str(), cfg.staGw.c_str(), cfg.staDns.c_str());
  apS(t, "eth_ip=%s\neth_mask=%s\neth_gw=%s\neth_dns=%s\nfw_ost=%s\n", cfg.ethIp.c_str(), cfg.ethMask.c_str(), cfg.ethGw.c_str(), cfg.ethDns.c_str(), cfg.fwOst.c_str());
  apS(t, "wezel_ok=%d\nlog_noch_pomin=%d\nmqtt_down=%d\nkopia_ust=%d\nstraz_wer=%d\n", cfg.wezelOk ? 1 : 0, cfg.logBezNoCh ? 1 : 0, cfg.mqttDown ? 1 : 0, cfg.kopiaUst ? 1 : 0, cfg.strazWer ? 1 : 0);
  apS(t, "nazwa=%s\nmqtt_proxy=%d\nlog_mqtt_pomin=%d\n", cfg.nazwa.c_str(), cfg.mqttProxy ? 1 : 0, cfg.logBezMqtt ? 1 : 0);
  apS(t, "ap_mqtt=%d\nap_tls=%d\nap_ntp=%d\nap_mcast=%d\nap_broker=%s\nap_wez=%s\n", cfg.apMqtt ? 1 : 0, cfg.apTls ? 1 : 0, cfg.apNtp ? 1 : 0,
      cfg.apMcast ? 1 : 0, cfg.apBroker.c_str(), cfg.apWez.c_str());
  apS(t, "ruch_mqtt=%d\nruch_broker=%s\nruch_filtr=%s\nruch_user=%s\nruch_haslo=%s\nruch_korzen=%s\n", cfg.ruchMq ? 1 : 0, cfg.ruchBroker.c_str(), cfg.ruchFiltr.c_str(), cfg.ruchUser.c_str(), cfg.ruchHaslo.c_str(), cfg.ruchKorzen.c_str());
  bool ok = zapiszBezp(fsP(SETTINGS_PATH), SETTINGS_PATH, t);
  if (malyOk) zapiszBezp(LittleFS, SETTINGS_PATH, t);  // kopia w duzym FS (gdyby maly zostal skasowany)
  if (!ok) logText("[PICO] Ustawienia: zapis niepelny (brak miejsca?) - zostaja poprzednie\n");
  return ok;
}
void handleSettingsGet() {      // hasel nie odsylamy
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", String("ap_ssid=") + cfg.apSsid + "\nsta=" + (cfg.sta ? "1" : "0") +
              "\nsta_ssid=" + cfg.staSsid + "\nch=" + String(cfg.ch) + "\nsenders=" + cfg.senders + "\nurl=" + cfg.url + "\n" +
              CMD_KEYS[0] + "=" + cfg.cmd[0] + "\n" + CMD_KEYS[1] + "=" + cfg.cmd[1] + "\n" + CMD_KEYS[2] + "=" + cfg.cmd[2] +
              "\n" + CMD_KEYS[3] + "=" + cfg.cmd[3] + "\n" + CMD_KEYS[4] + "=" + cfg.cmd[4] + "\n" + krtTxt() +
              "brak_odp=" + cfg.brakOdp + "\nrst_pin=" + cfg.rstPin + "\nrst_sek=" + cfg.rstSek + "\nrst_hi=" + (cfg.rstHigh ? "1" : "0") + "\nochrona=" + cfg.ochr + "\nauto_lim=" + cfg.autoLim + "\n" +
              "pm_time=" + cfg.pmTime + "\npm_czuw=" + cfg.pmCzuw + "\npm_on=" + (pmActive() ? "1" : "0") + "\n" +
              "v_kor=" + String(cfg.vKor, 2) + "\nv_prog=" + String(cfg.vProg, 2) + "\nip_allow=" + cfg.ipAllow + "\nnet_test=" + cfg.netTest + "\nsyslog=" + cfg.syslog + "\nsyslog_start=" + (cfg.slStart ? "1" : "0") + "\nprywatnosc=" + String(cfg.pryw) + "\nnet_mode=" + cfg.netMode + "\neth_mod=" + String(cfg.ethMod) + "\nxf_spi=" + String(cfg.xfSpi) + "\neth_spi=" + String(cfg.ethSpi) + "\neth_int=" + (cfg.ethInt ? "1" : "0") + "\neth_pred=" + String(cfg.ethPred) + "\neth_mac_tryb=" + String(cfg.ethMacTryb) + "\neth_mac=" + cfg.ethMac + "\neth_mac_akt=" + (ethMacOk ? macEthText(ethMacB) : String("")) + "\nlog_api_auto=" + (cfg.logApiAuto ? "1" : "0") + "\nzas_lora=" + (cfg.zasLora ? "1" : "0") + "\nlog_flash=" + (cfg.logFlash ? "1" : "0") + "\nzew_flash=" + (cfg.zewFlash ? "1" : "0") + "\nxf_txt=" + xfTxt() + "\nlog_filtr=" + cfg.logFiltr + "\nmail_on=" + (cfg.mailOn ? "1" : "0") + "\nmail_serwer=" + cfg.mailSerwer + "\nmail_login=" + cfg.mailLogin + "\nmail_do=" + cfg.mailDo + "\nmail_haslo=" + (cfg.mailHaslo.length() ? "(ustawione)" : "") + "\nplytka=" + (cfg.plytka ? "1" : "0") + "\nmail_okres=" + String(cfg.mailOkres) + "\nmail_alarm=" + (cfg.mailAlarm ? "1" : "0") +
         "\nterm_zr=" + String(cfg.termZr) + "\nterm_zal=" + String(cfg.termZal, 1) + "\nterm_wyl=" + String(cfg.termWyl, 1) + "\nterm_pop=" + String(cfg.termPop, 1) +
         "\nterm_brak_min=" + String(cfg.termBrakMin) + "\nterm_brak=" + (cfg.termBrakZal ? "1" : "0") + "\nterm_nisko=" + (cfg.termNisko ? "1" : "0") +
         "\nmb_on=" + (cfg.mbOn ? "1" : "0") + "\nmb_baud=" + String(cfg.mbBaud) + "\nmb_odpyt=" + String(cfg.mbOdpyt) + "\nmb_wysyl=" + String(cfg.mbWysyl) +
         "\nterm_mb=" + String(cfg.termMb) + mbUstTxt() + "\nhop=" + String(cfg.hop) + "\nstrona=" + (cfg.strona ? "1" : "0") +
              "\nsta_ip=" + cfg.staIp + "\nsta_mask=" + cfg.staMask + "\nsta_gw=" + cfg.staGw + "\nsta_dns=" + cfg.staDns +
              "\neth_ip=" + cfg.ethIp + "\neth_mask=" + cfg.ethMask + "\neth_gw=" + cfg.ethGw + "\neth_dns=" + cfg.ethDns +
              "\nnazwa=" + cfg.nazwa + "\nmqtt_proxy=" + (cfg.mqttProxy ? "1" : "0") + "\nlog_noch_pomin=" + (cfg.logBezNoCh ? "1" : "0") + "\nkopia_ust=" + (cfg.kopiaUst ? "1" : "0") + "\nfunkcje=" + (FUNKCJA_POWMAN ? "P" : "") + (FUNKCJA_MODBUS ? "M" : "") + (FUNKCJA_TERMOSTAT ? "T" : "") + "\nstraz_wer=" + (cfg.strazWer ? "1" : "0") + "\nmqtt_down=" + (cfg.mqttDown ? "1" : "0") + "\nlog_mqtt_pomin=" + (cfg.logBezMqtt ? "1" : "0") +
              "\nap_mqtt=" + (cfg.apMqtt ? "1" : "0") + "\nap_tls=" + (cfg.apTls ? "1" : "0") + "\nap_ntp=" + (cfg.apNtp ? "1" : "0") +
              "\nap_mcast=" + (cfg.apMcast ? "1" : "0") + "\nap_broker=" + cfg.apBroker + "\nruch_mqtt=" + (cfg.ruchMq ? "1" : "0") + "\nruch_broker=" + cfg.ruchBroker + "\nruch_filtr=" + cfg.ruchFiltr + "\nruch_user=" + cfg.ruchUser + "\nruch_haslo=" + (cfg.ruchHaslo.length() ? "(ustawione)" : "") + "\nruch_korzen=" + cfg.ruchKorzen + "\nipw=" + ipTxt(cfg.staIp, cfg.staMask, cfg.staGw, cfg.staDns) + "\nipe=" + ipTxt(cfg.ethIp, cfg.ethMask, cfg.ethGw, cfg.ethDns) + "\nport_wezla=" + brTxt() + "\n");
}
String krtTxt() { String t; for (int i = 0; i < 8; i++) t += "krt" + String(i) + "=" + cfg.krt[i] + "\n";
  // od 0.97: adres, na ktory Pico faktycznie odpowiada (z ustawien albo z numeru wezla), i pelny ID wezla
  char pe[12] = ""; if (logNodeNum) snprintf(pe, sizeof(pe), "!%08lx", (unsigned long)logNodeNum);
  String akt = "@" + loraAdres() + (cfg.loraAdr.length() ? String(" (z ustawien)") : logNodeNum ? " (z wezla " + String(pe) + ")" : String(" (numer wezla jeszcze nieznany - nazwa Pico)"));
  if (logNodeNum) akt += String("; dziala tez ") + "@" + String(pe + 5) + " i @" + String(pe + 1);
  return t + "lora_adr=" + cfg.loraAdr + "\nadr_wymag=" + (cfg.adrWymag ? "1" : "0") + "\nlora_adr_akt=" + akt + "\n"; }
static bool komZastrzezona(const String& v) { for (auto k : STALE_KOM) if (v == k) return true; for (auto k : KRT_DEF) if (v == k) return true; return false; }
String loraAdres() {                                   // adres LoRa: z ustawien, inaczej 4 ostatnie znaki numeru wezla (jak krotka nazwa w Meshtastic)
  if (cfg.loraAdr.length()) return cfg.loraAdr;
  static uint32_t ost = 0; if (logNodeNum) ost = logNodeNum;
  if (!ost) return cfg.nazwa;
  char h[6]; snprintf(h, sizeof(h), "%04lx", (unsigned long)(ost & 0xFFFF)); return h;
}
bool nazwaOk(const String& v) {                       // nazwa w sieci: male litery, cyfry, myslnik; 1-24 znaki; nie zaczyna/konczy sie myslnikiem
  if (v.length() < 1 || v.length() > 24 || v[0] == '-' || v[v.length() - 1] == '-') return false;
  for (char c : v) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  return true;
}
static char hostN[32];                              // nazwa w DHCP (Wi-Fi i Ethernet) - bufor staly (biblioteka moze trzymac wskaznik)
static void hostUstaw() { snprintf(hostN, sizeof(hostN), "%s", cfg.nazwa.c_str()); }
bool urlOk(const String& u) {
  return (u.startsWith("http://") || u.startsWith("https://")) && u.length() > 10 && u.length() <= 190 && u.indexOf(' ') < 0;
}
void handleSettingsPost() {
  if (fwState == 1) { server.send(409, "text/plain", "Trwa flashowanie - zmiana ustawien zablokowana"); return; }
  Settings n = cfg;
  if (server.hasArg("ap_ssid") && server.arg("ap_ssid").length()) n.apSsid = server.arg("ap_ssid");
  if (server.hasArg("ap_pass") && server.arg("ap_pass").length()) n.apPass = server.arg("ap_pass");
  String tokErr;                                       // nowe haslo: skrot liczony u klienta, zaszyfrowany kluczem sesji
  if (server.hasArg("token") && server.arg("token").length()) tokErr = "Odswiez strone / zaktualizuj skrypt (haslo nie jest juz wysylane jawnie)";
  if (server.hasArg("tok_hash_x") && server.arg("tok_hash_x").length()) {
    String sol = server.arg("tok_sol"), x = server.arg("tok_hash_x"); int dl = server.arg("tok_len").toInt();
    uint8_t K[32], xb[32], m[32], hb[32], hd[32], sb[16];
    if (!audK.length() || !hexBytes(audK, K, 32)) tokErr = "Zmiana hasla wymaga zalogowania (sesja)";
    else if (!hexBytes(sol, sb, 16) || !hexBytes(x, xb, 32)) tokErr = "Niepoprawne dane nowego hasla";
    else {
      String z = "zmiana:" + sol; hmacSha256((const char*)K, 32, z.c_str(), z.length(), m);
      for (int i = 0; i < 32; i++) hb[i] = xb[i] ^ m[i];
      pbkdf2(DEF_TOKEN, strlen(DEF_TOKEN), sb, 16, hd);
      if (dl < 12 || !memcmp(hb, hd, 32)) tokErr = "Haslo strony: min. 12 znakow i inne niz domyslne";
      else { n.tokSol = sol; n.tokHash = hexStr(hb, 32); n.tokSlabe = false; }
    }
  }
  if (server.hasArg("sta"))      n.sta = server.arg("sta") == "1";
  if (server.hasArg("sta_ssid")) n.staSsid = server.arg("sta_ssid");
  if (server.hasArg("sta_pass") && server.arg("sta_pass").length()) n.staPass = server.arg("sta_pass");
  if (server.hasArg("ch"))      n.ch = constrain(server.arg("ch").toInt(), 0, 7);
  if (server.hasArg("senders")) { n.senders = server.arg("senders"); n.senders.replace(" ", ""); n.senders.toLowerCase(); }
  if (server.hasArg("url"))     { n.url = server.arg("url"); n.url.trim(); }
  if (server.hasArg("brak_odp")) n.brakOdp = server.arg("brak_odp").toInt();
  if (server.hasArg("ochrona"))  n.ochr = constrain(server.arg("ochrona").toInt(), 0, 3);
  if (server.hasArg("auto_lim")) n.autoLim = constrain(server.arg("auto_lim").toInt(), 0, 1);
  n.rstPin = 22;                                        // pin resetu wezla staly (GP22)
  if (server.hasArg("rst_sek"))  n.rstSek = server.arg("rst_sek").toInt();
  if (server.hasArg("rst_hi"))   n.rstHigh = server.arg("rst_hi") != "0";
  if (server.hasArg("pm_time"))  { n.pmTime = server.arg("pm_time"); n.pmTime.trim(); n.pmTime.replace(" ", ""); if (!n.pmTime.length()) n.pmTime = "0"; }
  if (server.hasArg("pm_czuw"))  n.pmCzuw = server.arg("pm_czuw").toInt();
  if (server.hasArg("v_kor"))    { String t = server.arg("v_kor"); t.replace(",", "."); n.vKor = t.toFloat(); }
  if (server.hasArg("net_mode")) n.netMode = server.arg("net_mode");
  if (server.hasArg("eth_mod"))  n.ethMod = server.arg("eth_mod") == "1" ? 1 : 0;
  if (server.hasArg("xf_spi"))   { int x = server.arg("xf_spi").toInt(); n.xfSpi = (x == 4 || x == 10 || x == 30) ? x : 20; }
  if (server.hasArg("eth_int"))  n.ethInt = server.arg("eth_int") != "0";
  if (server.hasArg("eth_pred")) { int x = server.arg("eth_pred").toInt(); n.ethPred = (x == 10 || x == 100 || x == 11 || x == 101) ? x : 0; }
  if (server.hasArg("eth_mac_tryb")) { int x = server.arg("eth_mac_tryb").toInt(); n.ethMacTryb = (x == 1 || x == 2) ? x : 0; }
  if (server.hasArg("eth_mac")) { String t = server.arg("eth_mac"); t.trim(); uint8_t mm[6];
    if (!t.length() || macZTekstu(t, mm)) n.ethMac = t.length() ? macEthText(mm) : String("");   // zly wpis - zostaje poprzedni
    if (n.ethMacTryb == 2 && !n.ethMac.length()) n.ethMacTryb = 0; }   // wlasny bez adresu = staly z ID Pico
  if (server.hasArg("eth_spi"))  { int x = server.arg("eth_spi").toInt(); n.ethSpi = (x == 4 || x == 20 || x == 30) ? x : 10; }
  if (server.hasArg("log_api_auto")) n.logApiAuto = server.arg("log_api_auto") != "0";
  if (server.hasArg("mqtt_proxy")) n.mqttProxy = server.arg("mqtt_proxy") == "1";
  if (server.hasArg("log_mqtt_pomin")) n.logBezMqtt = server.arg("log_mqtt_pomin") == "1";
  if (server.hasArg("log_noch_pomin")) n.logBezNoCh = server.arg("log_noch_pomin") == "1";
  if (server.hasArg("kopia_ust")) n.kopiaUst = server.arg("kopia_ust") == "1";
  if (server.hasArg("straz_wer")) n.strazWer = server.arg("straz_wer") == "1";
  if (server.hasArg("mqtt_down")) n.mqttDown = server.arg("mqtt_down") == "1";
  if (server.hasArg("ap_mqtt"))  n.apMqtt = server.arg("ap_mqtt") == "1";
  if (server.hasArg("ap_tls"))   n.apTls = server.arg("ap_tls") == "1";
  if (server.hasArg("ap_ntp"))   n.apNtp = server.arg("ap_ntp") == "1";
  if (server.hasArg("ap_mcast")) n.apMcast = server.arg("ap_mcast") == "1";
  if (server.hasArg("ap_broker")) { n.apBroker = server.arg("ap_broker"); n.apBroker.trim(); }
  if (server.hasArg("ruch_mqtt")) n.ruchMq = server.arg("ruch_mqtt") == "1";
  if (server.hasArg("ruch_broker")) { n.ruchBroker = server.arg("ruch_broker"); n.ruchBroker.trim(); }
  if (server.hasArg("ruch_user")) { n.ruchUser = server.arg("ruch_user"); n.ruchUser.trim(); if (!n.ruchUser.length()) n.ruchHaslo = ""; }   // bez uzytkownika = bez hasla
  if (server.hasArg("ruch_haslo") && server.arg("ruch_haslo").length()) n.ruchHaslo = server.arg("ruch_haslo");   // jak haslo maila: puste = bez zmian, nigdy nie pokazywane
  if (server.hasArg("ruch_korzen")) { n.ruchKorzen = server.arg("ruch_korzen"); n.ruchKorzen.trim(); if (!n.ruchKorzen.length()) n.ruchKorzen = "meshlog"; }
  if (server.hasArg("ruch_filtr")) { n.ruchFiltr = server.arg("ruch_filtr"); n.ruchFiltr.replace("\r", ""); n.ruchFiltr.replace("\n", ";"); n.ruchFiltr.trim(); }
  if (server.hasArg("zas_lora")) n.zasLora = server.arg("zas_lora") != "0";
  if (server.hasArg("log_flash")) n.logFlash = server.arg("log_flash") != "0";
  if (server.hasArg("zew_flash")) n.zewFlash = server.arg("zew_flash") != "0";
  if (server.hasArg("log_filtr")) { n.logFiltr = server.arg("log_filtr"); n.logFiltr.trim(); if (n.logFiltr.length() > 200) n.logFiltr = n.logFiltr.substring(0, 200); }
  if (server.hasArg("mail_serwer")) { n.mailSerwer = server.arg("mail_serwer"); n.mailSerwer.trim(); }
  if (server.hasArg("mail_login"))  { n.mailLogin = server.arg("mail_login"); n.mailLogin.trim(); }
  if (server.hasArg("mail_haslo") && server.arg("mail_haslo").length()) n.mailHaslo = server.arg("mail_haslo");
  if (server.hasArg("mail_do"))     { n.mailDo = server.arg("mail_do"); n.mailDo.replace(" ", ""); }
  if (server.hasArg("plytka")) n.plytka = server.arg("plytka") != "0";
  if (server.hasArg("mail_on")) n.mailOn = server.arg("mail_on") == "1";
  if (server.hasArg("mail_okres")) n.mailOkres = server.arg("mail_okres").toInt();
  if (server.hasArg("mail_alarm")) n.mailAlarm = server.arg("mail_alarm") != "0";
  { auto fl = [](const char* k, float& d) { if (server.hasArg(k)) { String t = server.arg(k); t.replace(",", "."); d = t.toFloat(); } };
    fl("term_zal", n.termZal); fl("term_wyl", n.termWyl); fl("term_pop", n.termPop); }
  if (server.hasArg("term_zr")) n.termZr = server.arg("term_zr").toInt();
  if (server.hasArg("term_brak_min")) n.termBrakMin = server.arg("term_brak_min").toInt();
  if (server.hasArg("term_brak")) n.termBrakZal = server.arg("term_brak") == "1";
  if (server.hasArg("term_nisko")) n.termNisko = server.arg("term_nisko") == "1";
  if (server.hasArg("mb_on")) n.mbOn = server.arg("mb_on") == "1";
  if (server.hasArg("mb_baud")) n.mbBaud = server.arg("mb_baud").toInt();
  if (server.hasArg("mb_odpyt")) n.mbOdpyt = server.arg("mb_odpyt").toInt();
  if (server.hasArg("mb_wysyl")) n.mbWysyl = server.arg("mb_wysyl").toInt();
  if (server.hasArg("term_mb")) n.termMb = server.arg("term_mb").toInt();
  for (int i = 0; i < 8; i++) { String k = "mb" + String(i + 1); if (server.hasArg(k)) { n.mb[i] = server.arg(k); n.mb[i].trim(); } }
  if (server.hasArg("hop")) n.hop = constrain(server.arg("hop").toInt(), 0, 7);
  if (server.hasArg("strona")) n.strona = server.arg("strona") != "0";   // strona (pole Strona WWW) i skrypt (--ustaw STRONA=WYL)
  if (server.hasArg("sta_ip"))   { n.staIp = server.arg("sta_ip"); n.staIp.trim(); }
  if (server.hasArg("sta_mask")) { n.staMask = server.arg("sta_mask"); n.staMask.trim(); }
  if (server.hasArg("sta_gw"))   { n.staGw = server.arg("sta_gw"); n.staGw.trim(); }
  if (server.hasArg("sta_dns"))  { n.staDns = server.arg("sta_dns"); n.staDns.trim(); }
  if (server.hasArg("eth_ip"))   { n.ethIp = server.arg("eth_ip"); n.ethIp.trim(); }
  if (server.hasArg("eth_mask")) { n.ethMask = server.arg("eth_mask"); n.ethMask.trim(); }
  if (server.hasArg("eth_gw"))   { n.ethGw = server.arg("eth_gw"); n.ethGw.trim(); }
  if (server.hasArg("eth_dns"))  { n.ethDns = server.arg("eth_dns"); n.ethDns.trim(); }
  if (server.hasArg("nazwa"))    { n.nazwa = server.arg("nazwa"); n.nazwa.trim(); n.nazwa.toLowerCase(); if (!n.nazwa.length()) n.nazwa = MDNS_NAME; }
  if (server.hasArg("ip_allow")) { n.ipAllow = server.arg("ip_allow"); n.ipAllow.replace(" ", ""); }
  if (server.hasArg("net_test")) { n.netTest = server.arg("net_test"); n.netTest.trim(); }
  if (server.hasArg("syslog")) { n.syslog = server.arg("syslog"); n.syslog.trim(); }
  if (server.hasArg("syslog_start")) n.slStart = server.arg("syslog_start") != "0";
  if (server.hasArg("prywatnosc")) n.pryw = (uint8_t)constrain(server.arg("prywatnosc").toInt(), 0, 2);
  if (server.hasArg("v_prog"))   { String t = server.arg("v_prog"); t.replace(",", "."); n.vProg = t.toFloat(); }
  bool pwSet = server.hasArg("port_wezla"), pwBad = false; uint32_t pwSek = 0;   // port wezla 4403 (bez zapisu do pliku)
  if (pwSet) pwBad = !brCzas(server.arg("port_wezla"), pwSek);
  String ipErr;                                        // IPW / IPE ze skryptu - ten sam format co w LoRa
  if (server.hasArg("ipw") && !ipLoraParse(server.arg("ipw"), n.staIp, n.staMask, n.staGw, n.staDns)) ipErr = "IPW";
  if (server.hasArg("ipe") && !ipLoraParse(server.arg("ipe"), n.ethIp, n.ethMask, n.ethGw, n.ethDns)) ipErr = "IPE";
  for (int i = 0; i < 5; i++)
    if (server.hasArg(CMD_KEYS[i]) && server.arg(CMD_KEYS[i]).length()) { n.cmd[i] = server.arg(CMD_KEYS[i]); n.cmd[i].trim(); n.cmd[i].toUpperCase(); }
  for (int i = 0; i < 8; i++) { String a = "krt" + String(i); if (server.hasArg(a)) { n.krt[i] = server.arg(a); n.krt[i].trim(); n.krt[i].toUpperCase(); } }
  if (server.hasArg("lora_adr")) { n.loraAdr = server.arg("lora_adr"); n.loraAdr.trim(); n.loraAdr.toLowerCase(); }
  if (server.hasArg("adr_wymag")) n.adrWymag = server.arg("adr_wymag") == "1";
  String err;
  if (pwBad) err = "PORT_WEZLA: 0 (wylaczony) albo czas np. 30m, 2h, 1d (max 7d)";
  else if (ipErr.length()) err = ipErr + ": podaj ip/maska,brama[,dns] np. 192.168.1.40/24,192.168.1.1 albo - (DHCP)";
  else if (n.apSsid.length() > 32 || n.staSsid.length() > 32) err = "SSID moze miec max 32 znaki";
  else if (n.apPass.length() < 8 || n.apPass.length() > 63) err = "Haslo AP: 8-63 znaki";
  else if (n.apPass == DEF_AP_PASS || n.apPass.length() < 12) err = "Haslo AP: min. 12 znakow i inne niz domyslne";
  else if (tokErr.length()) err = tokErr;
  else if (n.ipAllow.length() > 120) err = "Dozwolone IP: max 120 znakow";
  else if (n.syslog.length() > 63 || [&]() { for (char ch : n.syslog) if (!isalnum((unsigned char)ch) && ch != '.' && ch != '-' && ch != ':') return true; return false; }())
    err = "Syslog: adres albo nazwa serwera, opcjonalnie :port (domyslnie 514), max 63 znaki; puste = wylaczony";
  else if (n.netTest.length() > 63 || [&]() { for (char ch : n.netTest) if (!isalnum((unsigned char)ch) && ch != '.' && ch != '-') return true; return false; }())
    err = "Sprawdzanie internetu: nazwa (np. google.com), max 63 znaki, tylko litery, cyfry, kropka i myslnik; puste = wylaczone";
  else if (n.netMode != "wifi" && n.netMode != "brak" && n.netMode != "eth" && n.netMode != "oba") err = "Tryb sieci: wifi, eth, oba albo brak";
  else if (!staIpOk(n.staIp, n.staMask, n.staGw, n.staDns)) err = "Staly adres Wi-Fi (STA): podaj poprawne IP, maske i brame (DNS opcjonalnie), albo zostaw IP puste (DHCP)";
  else if (!staIpOk(n.ethIp, n.ethMask, n.ethGw, n.ethDns)) err = "Staly adres Ethernet: podaj poprawne IP, maske i brame (DNS opcjonalnie), albo zostaw IP puste (DHCP)";
  else if (n.sta && !n.staSsid.length()) err = "Tryb STA wymaga nazwy sieci";
  else if (n.sta && n.staPass.length() && n.staPass.length() < 8) err = "Haslo sieci STA: min. 8 znakow";
  else if (n.senders.length() && n.senders.indexOf(',') < 0) err = "Filtr wezlow: puste (wszyscy) albo min. 2 wezly";
  else if (n.url.length() && !urlOk(n.url)) err = "Adres mtnod.txt: http://... albo https://..., max 190 znakow, bez spacji";
  else if (n.brakOdp != 0 && (n.brakOdp < 5 || n.brakOdp > 1440)) err = "Brak odpowiedzi wezla: 0 (wylaczone) albo 5-1440 min";
  else if (!gpioOk(n.rstPin)) err = "Pin resetu: -1 (brak), GP0-GP22 albo GP26-GP28";
  else if (xfOk && n.rstPin >= XF_MISO && n.rstPin <= XF_MOSI) err = "GP4-GP7 zajmuje zewnetrzny flash - pin resetu wezla ustaw na inny (np. GP22)";
  else if ((n.netMode == "eth" || n.netMode == "oba") && ethPinZajety(n.rstPin, n.ethMod))
    err = String("Pin resetu GP") + n.rstPin + " zajety przez modul Ethernet " + ETH_MOD[n.ethMod].nazwa + " - wybierz inny (np. GP22)";
  else if (n.rstSek < 1 || n.rstSek > 60) err = "Czas impulsu resetu: 1-60 s";
  else if (!pmTimeOk(n.pmTime)) err = "POWMAN pobudka: 0, co ile godzin (1-168), godziny np. 6,18 albo minuty np. 30m (min. 5m)";
  else if (n.pmCzuw < 1 || n.pmCzuw > 240) err = "POWMAN czuwanie: 1-240 min";
  else if (n.vKor < -1.0f || n.vKor > 1.0f) err = "Korekta napiecia: od -1.00 do 1.00 V";
  else if (n.vProg != 0 && (n.vProg < 3.0f || n.vProg > 5.5f)) err = "Prog napiecia: 0 (wylaczony) albo 3.00-5.50 V";
  else if (n.mailSerwer.length() > 100 || n.mailSerwer.indexOf(' ') >= 0) err = "Serwer SMTP: np. smtp.gmail.com albo serwer:port, max 100 znakow";
  else if (n.termZr < 0 || n.termZr > 3) err = "Termostat: zrodlo 0 (wylaczony), 1 (Pico), 2 (czujnik wezla) albo 3 (odczyt Modbus)";
  else if (n.termZr == 3 && (n.termMb < 1 || n.termMb > 8 || !n.mbOn)) err = "Termostat z Modbus: wlacz Modbus i wybierz odczyt 1-8";
  else if (n.mbBaud != 2400 && n.mbBaud != 4800 && n.mbBaud != 9600 && n.mbBaud != 19200 && n.mbBaud != 38400 && n.mbBaud != 57600 && n.mbBaud != 115200)
    err = "Modbus: predkosc 2400-115200";
  else if (n.mbOdpyt < 5 || n.mbOdpyt > 3600) err = "Modbus: odpytywanie co 5-3600 s";
  else if (n.mbWysyl < 0 || n.mbWysyl > 1440) err = "Modbus: wysylanie do sieci co 0 (nie wysylaj) - 1440 min";
  else if (n.mbOn && n.rstPin >= 0 && n.rstPin <= 2) err = "Modbus uzywa GP0-GP2 - pin resetu wezla ustaw na inny (np. GP22)";
  else if (FUNKCJA_MODBUS && !mbSprawdz(n, err)) {}
  else if (n.termZr && (n.termZal < -40 || n.termZal > 100 || n.termWyl < -40 || n.termWyl > 100 || fabsf(n.termZal - n.termWyl) < 0.5f))
    err = "Termostat: progi -40..100 C, roznica (histereza) min. 0.5 C";
  else if (n.termZr && (n.termBrakMin < 1 || n.termBrakMin > 1440)) err = "Termostat: brak odczytu po 1-1440 min";
  else if (n.termPop < -20 || n.termPop > 20) err = "Termostat: poprawka czujnika Pico -20..20 C";
  else if (n.termZr && n.rstPin == TERM_PIN) err = "Termostat uzywa GP15 - pin resetu wezla ustaw na inny (np. GP22)";
  else if (n.mailOkres != 0 && n.mailOkres != 1 && n.mailOkres != 7 && n.mailOkres != -1 && n.mailOkres != -2) err = "Komplet logow mailem: 7 (co tydzien), 1 (codziennie), 0 (tylko po restarcie wezla), -2 (bez kompletow, tylko przyrost) albo -1 (tylko na zadanie)";
  else if (n.mailLogin.length() > 100 || n.mailHaslo.length() > 100) err = "Login i haslo maila: max 100 znakow";
  else if (n.mailDo.length() > 150 || (n.mailDo.length() && n.mailDo.indexOf('@') < 1)) err = "Odbiorca maila: adres e-mail (kilka po przecinku), max 150 znakow";
  else if (n.mailOn && !n.mailSerwer.length()) err = "Mail wlaczony: brak serwera SMTP (np. smtp.gmail.com) - uzupelnij albo wylacz modul maila";
  else if (n.mailOn && n.mailLogin.indexOf('@') < 1) err = "Mail wlaczony: login musi byc pelnym adresem e-mail nadawcy (np. pico.komin@gmail.com)";
  else if (n.mailOn && !n.mailHaslo.length()) err = "Mail wlaczony: brak hasla skrzynki nadawcy (haslo aplikacji)";
  else if (n.mailOn && !n.mailDo.length()) err = "Mail wlaczony: brak adresu odbiorcy (pole 'Logi mailem: do kogo')";
  for (char c : n.ipAllow) if (!isdigit(c) && c != '.' && c != ',' && c != '*') err = "Dozwolone IP: cyfry, kropki, przecinki i * (np. 192.168.1.98,192.168.1.*)";
  for (const String* v : { &n.apSsid, &n.apPass, &n.staSsid, &n.staPass, &n.senders, &n.url, &n.ipAllow,
                          &n.cmd[0], &n.cmd[1], &n.cmd[2], &n.cmd[3], &n.cmd[4], &n.logFiltr,
                          &n.mailSerwer, &n.mailLogin, &n.mailHaslo, &n.mailDo }) {
    if (v->indexOf('=') == 0) err = "Niedozwolony znak";
    for (char c : *v) if ((uint8_t)c < 32 || c == 127) err = "Niedozwolony znak sterujacy";   // m.in. \r \n NUL
  }
  for (int i = 0; i < 5 && !err.length(); i++) {
    if (n.cmd[i].length() < 3 || n.cmd[i].length() > 20 || n.cmd[i].indexOf(' ') >= 0 ||
        n.cmd[i].indexOf(':') >= 0 || n.cmd[i].indexOf('=') >= 0) err = "Komenda: 3-20 znakow, bez spacji, ':' i '='";
    if (komZastrzezona(n.cmd[i])) err = "Komenda " + n.cmd[i] + ": nazwa zastrzezona (komenda o stalej nazwie albo domyslna nazwa komendy krytycznej)";
    for (int j = 0; j < i; j++) if (n.cmd[i] == n.cmd[j]) err = "Komendy musza byc rozne";
  }
  for (int i = 0; i < 8 && !err.length(); i++) {          // nazwy komend krytycznych: puste = domyslna
    const String& k = n.krt[i]; if (!k.length()) continue;
    bool zn = k.length() >= 3 && k.length() <= 20; for (char c : k) if (!isalnum((uint8_t)c) && c != '_') zn = false;
    if (!zn) err = String("Nazwa zamiast ") + KRT_DEF[i] + ": 3-20 znakow, tylko litery A-Z, cyfry i _";
    else if (komZastrzezona(k)) err = String("Nazwa zamiast ") + KRT_DEF[i] + ": " + k + " jest zastrzezona";
    for (int j = 0; j < 5 && !err.length(); j++) if (k == n.cmd[j]) err = "Nazwa " + k + " jest juz uzyta";
    for (int j = 0; j < i && !err.length(); j++) if (k == n.krt[j]) err = "Nazwa " + k + " jest juz uzyta";
  }
  if (!err.length() && n.loraAdr.length() && !nazwaOk(n.loraAdr)) err = "Adres LoRa: jak nazwa Pico - male litery a-z, cyfry, myslnik (puste = nazwa Pico)";
  if (!err.length() && n.ruchMq && (!n.ruchBroker.length() || n.ruchBroker.length() > 63 || n.ruchBroker.indexOf(' ') >= 0)) err = "Ruch do MQTT: podaj adres brokera w sieci lokalnej, np. 192.168.1.10:1883";
  if (!err.length()) { bool ok = n.ruchKorzen.length() <= 24 && n.ruchKorzen != "msh";   // "msh" = korzen MQTT samego Meshtastic - nie mieszac
    for (char ch : n.ruchKorzen) if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) ok = false;
    if (!ok) err = "Ruch do MQTT: korzen tematu 1-24 znaki (litery, cyfry, _ -), nie \"msh\" (korzen Meshtastic)"; }
  if (!err.length() && (n.ruchUser.length() > 64 || n.ruchHaslo.length() > 64)) err = "Ruch do MQTT: uzytkownik i haslo najwyzej 64 znaki";
  if (!err.length() && n.ruchFiltr.length() > 500) err = "Ruch do MQTT: lista pomijanych linii najwyzej 500 znakow";
  if (!err.length() && n.apMqtt && (!n.apBroker.length() || n.apBroker.length() > 63 || n.apBroker.indexOf(' ') >= 0)) err = "Broker dla wezlow w AP: podaj adres, np. loranet.pl:1883";
  if (!err.length() && !nazwaOk(n.nazwa)) err = "Nazwa Pico: 1-24 znaki, tylko male litery a-z, cyfry i myslnik (nie na poczatku ani na koncu), np. dach-dom";
  if (err.length()) { server.send(400, "text/plain", err); return; }
  bool wifiZmiana = n.nazwa != cfg.nazwa || n.apSsid != cfg.apSsid || n.apPass != cfg.apPass || n.sta != cfg.sta ||
                    n.staSsid != cfg.staSsid || n.staPass != cfg.staPass || n.netMode != cfg.netMode || (netEth() && (n.ethMod != cfg.ethMod || n.ethSpi != cfg.ethSpi || n.ethInt != cfg.ethInt || n.ethPred != cfg.ethPred || n.ethMacTryb != cfg.ethMacTryb || n.ethMac != cfg.ethMac)) ||
                    n.staIp != cfg.staIp || n.staMask != cfg.staMask || n.staGw != cfg.staGw || n.staDns != cfg.staDns ||
                    (netEth() && (n.ethIp != cfg.ethIp || n.ethMask != cfg.ethMask || n.ethGw != cfg.ethGw || n.ethDns != cfg.ethDns));
  int staryPin = cfg.rstPin;
  bool hasloZm = n.tokHash != cfg.tokHash;
  if (hasloZm) { sesjeKasuj(); logf("[AUDYT] %s %s ZMIANA HASLA STRONY\n", klientIp().c_str(), audKto.c_str()); }
  String pref = hasloZm ? "HASLO STRONY ZMIENIONE - wszyscy zostali wylogowani, zaloguj sie NOWYM haslem.\n\n" : "";
  bool staryXf = cfg.zewFlash; int staryXfSpi = cfg.xfSpi; bool vKorZm = fabsf(n.vKor - cfg.vKor) > 0.001f;
  // od 0.97.t: podmiana ustawien pod blokada kolejki LoRa - rdzen 1 czyta cfg.nazwa / cfg.krt w queueLora pod ta sama
  // blokada; bez niej przypisanie Stringow (zwolnienie starej pamieci) w trakcie odczytu = odwolanie do zwolnionej pamieci
  mutex_enter_blocking(&loraQMtx); cfg = n; mutex_exit(&loraQMtx);
  if (!saveSettings()) { server.send(500, "text/plain", "Blad zapisu"); return; }
  if (vKorZm) vsysLastMs = millis() - 600000UL;        // od 1.02.s: nowa korekta napiecia - pomiar od razu (bez czekania 10 min)
  if (staryXfSpi != cfg.xfSpi && (upActive || fwState == 1)) { xfZegar(); pref += "Zewnetrzny flash: nowa predkosc SPI bez testu (trwa odbior/wgrywanie)\n\n"; }
  else if (staryXfSpi != cfg.xfSpi) {                  // nowa predkosc SPI: od razu wykrycie i test (bez restartu Pico)
    logf("[PICO] Zewnetrzny flash: SPI %d MHz - test\n", cfg.xfSpi);
    pref += xfTestReczny() + "\n\n";
  }
  if (staryXf != cfg.zewFlash && !(upActive || fwState == 1)) xfUstaw("ustawienia");   // w trakcie wgrywania - po restarcie Pico
  if (pwSet) brWlacz(pwSek, "strona/skrypt z " + klientIp());
  if (!wifiZmiana) {                                   // bez zmian Wi-Fi: zmiany dzialaja od razu, bez restartu Pico
    if (staryPin != cfg.rstPin) { if (staryPin >= 0) pinMode(staryPin, INPUT); rstPinIdle(); }
    else rstPinIdle();                                 // stan aktywny mogl sie zmienic
    logText("[PICO] Zapisano nowe ustawienia - dzialaja od razu (bez restartu)\n");
    server.send(200, "text/plain", pref + "Zapisano. Zmiany dzialaja od razu (Wi-Fi bez zmian - bez restartu Pico).");
    return;
  }
  logText("[PICO] Zapisano nowe ustawienia Wi-Fi - restart Pico\n");
  picoRebootAt = millis() + 1500;
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", pref + "Zapisano. Pico uruchomi sie ponownie za chwile.\n" +
              (n.sta ? String("Tryb STA: polacz sie z siecia '") + n.staSsid + "' i wejdz na http://" + n.nazwa +
                       ".local (albo adres z routera).\nJesli Pico nie polaczy sie w 30 s, wroci do trybu AP '" + n.apSsid + "'."
                     : String("Tryb AP: polacz sie z siecia '") + n.apSsid + "' i wejdz na http://192.168.4.1"));
}

static bool ledSt = false;                         // stan diody (wspolny z wifiOff)
// Dioda: Wi-Fi wlaczone = miga wolno (1 s / 1 s), odbior/flashowanie = miga szybko, uspienie = zgaszona
void ledService() {
  static uint32_t last = 0; bool& st = ledSt;
  if (millis() - last < 125) return;
  last = millis();
  if (wifiState == 1 && fwState != 1) return;      // uspione: radio wylaczone, dioda (przez CYW43) tez
  bool want = (fwState == 1 || upActive) ? ((millis() / 125) & 1) : ((millis() / 1000) & 1);
  if (want != st) { st = want; digitalWrite(LED_BUILTIN, st ? HIGH : LOW); }
}

// ---- Kompresja logow (od 0.44): gzip (deflate, staly Huffman, LZ77 z haszem) - maly RAM, zwykly plik .gz
// Koder: wejscie <= 32 KB na jeden czlon gzip; slownik = biezacy czlon (odleglosci < 32 KB).
// Dekoder: tylko bloki ze stalym Huffmanem i bloki niekompresowane (tak koduje Pico); wyjscie <= LZ_MAX bajtow.
static void lzByte(LzOut& o, uint8_t b) { o.buf[o.n++] = b; o.total++; if (o.n == (int)sizeof(o.buf)) { o.flush(o.buf, o.n, o.ctx); o.n = 0; } }
static void lzBits(LzOut& o, uint32_t v, int n) {          // bity LSB-first
  o.bits |= v << o.nb; o.nb += n;
  while (o.nb >= 8) { lzByte(o, (uint8_t)o.bits); o.bits >>= 8; o.nb -= 8; }
}
static void lzHuff(LzOut& o, uint32_t code, int len) {     // kod Huffmana MSB-first
  uint32_t r = 0; for (int i = 0; i < len; i++) { r = (r << 1) | (code & 1); code >>= 1; }
  lzBits(o, r, len);
}
static void lzLit(LzOut& o, int v) {
  if (v < 144) lzHuff(o, 0x30 + v, 8); else if (v < 256) lzHuff(o, 0x190 + v - 144, 9);
  else if (v < 280) lzHuff(o, v - 256, 7); else lzHuff(o, 0xC0 + v - 280, 8);
}
static const uint16_t LZ_LBASE[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const uint8_t  LZ_LEXT[29]  = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const uint16_t LZ_DBASE[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const uint8_t  LZ_DEXT[30]  = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static void lzMatch(LzOut& o, int len, int dist) {
  int i = 28; while (LZ_LBASE[i] > len) i--;
  lzLit(o, 257 + i); if (LZ_LEXT[i]) lzBits(o, len - LZ_LBASE[i], LZ_LEXT[i]);
  int d = 29; while (LZ_DBASE[d] > dist) d--;
  lzHuff(o, d, 5); if (LZ_DEXT[d]) lzBits(o, dist - LZ_DBASE[d], LZ_DEXT[d]);
}
// Jeden czlon gzip z danych d[0..n) (n <= LZ_MAX). hash: bufor (1 << LZ_HASH_BITS) uint16_t. Zwraca rozmiar wyjscia.
static uint32_t lzGzip(const uint8_t* d, uint32_t n, uint16_t* hash, void (*flush)(const uint8_t*, int, void*), void* ctx, uint32_t crc) {
  LzOut o; o.n = 0; o.bits = 0; o.nb = 0; o.flush = flush; o.ctx = ctx; o.total = 0;
  static const uint8_t hdr[10] = {0x1f, 0x8b, 8, 0, 0, 0, 0, 0, 0, 3};
  for (int i = 0; i < 10; i++) lzByte(o, hdr[i]);
  lzBits(o, 1, 1); lzBits(o, 1, 2);                        // BFINAL=1, BTYPE=01 (staly Huffman)
  for (int i = 0; i < (1 << LZ_HASH_BITS); i++) hash[i] = 0xFFFF;
  uint32_t p = 0;
  while (p < n) {
    int bestLen = 0, bestDist = 0;
    if (p + 3 <= n) {
      uint32_t h = ((d[p] << 16 | d[p + 1] << 8 | d[p + 2]) * 2654435761u) >> (32 - LZ_HASH_BITS);
      uint16_t c = hash[h]; hash[h] = (uint16_t)p;
      if (c != 0xFFFF && c < p) {
        uint32_t mx = n - p; if (mx > 258) mx = 258;
        uint32_t l = 0; while (l < mx && d[c + l] == d[p + l]) l++;
        if (l >= 3) { bestLen = l; bestDist = p - c; }
      }
    }
    if (bestLen) {
      lzMatch(o, bestLen, bestDist);
      for (uint32_t k = 1; k < (uint32_t)bestLen && p + k + 3 <= n; k++) {   // dopisz pozycje wewnatrz dopasowania
        uint32_t h = ((d[p + k] << 16 | d[p + k + 1] << 8 | d[p + k + 2]) * 2654435761u) >> (32 - LZ_HASH_BITS);
        hash[h] = (uint16_t)(p + k);
      }
      p += bestLen;
    } else { lzLit(o, d[p]); p++; }
  }
  lzLit(o, 256);                                           // koniec bloku
  if (o.nb) lzBits(o, 0, 8 - o.nb);
  crc = ~crc;
  for (int i = 0; i < 4; i++) lzByte(o, (uint8_t)(crc >> (8 * i)));
  for (int i = 0; i < 4; i++) lzByte(o, (uint8_t)(n >> (8 * i)));
  if (o.n) o.flush(o.buf, o.n, o.ctx);
  return o.total;
}
// ---- Dekoder: czyta czlon gzip przez rd(), rozpakowuje do out (>= LZ_MAX + 258). Zwraca dlugosc albo -1 (koniec/blad).
static int lzGetBit(LzIn& in) {
  if (!in.nb) { int c = in.rd(in.ctx); if (c < 0) { in.eof = true; return 0; } in.bits = c; in.nb = 8; }
  int b = in.bits & 1; in.bits >>= 1; in.nb--; return b;
}
static uint32_t lzGetBits(LzIn& in, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v |= (uint32_t)lzGetBit(in) << i; return v; }
static int lzSym(LzIn& in) {                               // symbol stalego Huffmana (kod MSB-first)
  int c = 0; for (int i = 0; i < 7; i++) c = (c << 1) | lzGetBit(in);
  if (c <= 23) return 256 + c;
  c = (c << 1) | lzGetBit(in);
  if (c >= 0x30 && c <= 0xBF) return c - 0x30;
  if (c >= 0xC0 && c <= 0xC7) return 280 + c - 0xC0;
  c = (c << 1) | lzGetBit(in);
  return 144 + c - 0x190;
}
static int lzGunzip(LzIn& in, uint8_t* out) {
  in.bits = 0; in.nb = 0; in.eof = false;
  uint8_t h[10]; for (int i = 0; i < 10; i++) { int c = in.rd(in.ctx); if (c < 0) return -1; h[i] = c; }
  if (h[0] != 0x1f || h[1] != 0x8b || h[2] != 8 || h[3] != 0) return -1;   // tylko czlony bez dodatkowych pol (jak zapisuje Pico)
  uint32_t n = 0; int fin = 0;
  while (!fin) {
    fin = lzGetBit(in); int typ = lzGetBits(in, 2);
    if (in.eof) return -1;
    if (typ == 0) {                                        // blok niekompresowany
      in.nb = 0; uint32_t len = lzGetBits(in, 16); lzGetBits(in, 16);
      for (uint32_t i = 0; i < len; i++) { int c = in.rd(in.ctx); if (c < 0 || n >= LZ_MAX + 258) return -1; out[n++] = c; }
    } else if (typ == 1) {
      for (;;) {
        int s = lzSym(in); if (in.eof) return -1;
        if (s < 256) { if (n >= LZ_MAX + 258) return -1; out[n++] = s; }
        else if (s == 256) break;
        else {
          s -= 257; if (s > 28) return -1;
          uint32_t len = LZ_LBASE[s] + lzGetBits(in, LZ_LEXT[s]);
          int ds = 0; for (int i = 0; i < 5; i++) ds = (ds << 1) | lzGetBit(in);
          if (ds > 29) return -1;
          uint32_t dist = LZ_DBASE[ds] + lzGetBits(in, LZ_DEXT[ds]);
          if (dist > n || n + len > LZ_MAX + 258 || in.eof) return -1;
          for (uint32_t i = 0; i < len; i++) { out[n] = out[n - dist]; n++; }
        }
      }
    } else return -1;
  }
  in.nb = 0;
  for (int i = 0; i < 8; i++) if (in.rd(in.ctx) < 0) return -1;   // CRC32 i ISIZE (sprawdzi je gzip/skrypt)
  return n;
}

// ---- Logi na flashu (od 0.44)
// Logi wezla: kawalki po <= 32 KB tekstu, kazdy jako osobny plik .gz w /nl (kompresja ok. 5x). Zajmuja wolne miejsce
// do zapasu NL_REZERWA; najstarsze kawalki usuwane, gdy brak miejsca (takze przed przyjeciem pakietu firmware).
// Zdarzenia Pico: /zd_a.txt + /zd_b.txt (2 x 32 KB) - krytyczne, nigdy nie usuwane dla pakietow.
// Zapis nigdy w trakcie odbioru pakietu / flashowania / konfiguracji (zapis na flash wstrzymuje oba rdzenie).
static const uint32_t NL_REZERWA_WEW = 256 * 1024;    // wolne miejsce, ktorego logi wezla nie zajmuja (flash wewnetrzny)
// Gdzie leza logi wezla (od 0.60): flash wewnetrzny (LittleFS) albo zewnetrzny W25Q (XfFS), gdy jest aktywny.
extern FS XfFS;
static FS* nlFs = &LittleFS;
static void mailZapiszStan();
static uint32_t nlRezerwa() { return nlFs == &LittleFS ? NL_REZERWA_WEW : 512 * 1024; }   // od 0.80: na ukladzie 512 KB (bylo 64 KB) - LittleFS przy prawie pelnym ukladzie zwalnia zapis
#define NL_REZERWA nlRezerwa()
static const uint32_t NL_KAWALEK = 32000;             // tekst na jeden plik .gz
const char* ZD_A = "/zd_a.txt";                      // zdarzenia Pico: biezacy
const char* ZD_B = "/zd_b.txt";                      // poprzedni
static uint32_t nlFirst = 0, nlNext = 0, nlBytes = 0; // pliki /nl/<nr>.gz: najstarszy, nastepny numer, suma rozmiarow
uint32_t nlRozmiar() { return nlBytes; }
static uint32_t pobrNr[2] = { 0, 0 };                // od 1.06: log wezla pobrany do kawalka (0 strona, 1 skrypt) - "od ostatniego pobrania"
static bool pobrPrzerw = false;                      // od 1.06: pobieranie przerwane (klient nie odbiera)
static uint32_t mailNr = 0;                           // logi mailem: pierwszy niewyslany kawalek /nl/<nr>.gz
static uint32_t mailStartMs = 0;                      // restart wezla -> komplet logow mailem (po 2 min)
static uint32_t rstPlanMs = 0;                         // od 1.00.d: reset wezla zlecony przez Pico (po aktualizacji Pico) - inny powod maila
static bool mailStartPlan = false;
bool mailWl() { return cfg.mailOn && cfg.mailSerwer.length() && cfg.mailLogin.length() && cfg.mailDo.length(); }
static uint32_t nlRawSesja = 0, nlGzSesja = 0;        // od startu: tekst i .gz zapisane do flasha (szacunek godzin)
static uint32_t flogSaved = 0, flogLastMs = 0;
static void nlNazwa(char* b, uint32_t nr) { snprintf(b, 24, "/nl/%08lu.gz", (unsigned long)nr); }
void nlInit() {                                       // po zamontowaniu LittleFS: odczytaj zakres plikow
  LittleFS.remove("/log_a.txt"); LittleFS.remove("/log_b.txt");   // format do 0.41 (tekst) - niepotrzebny
  nlFs->mkdir("/nl");
  nlFirst = 0xFFFFFFFF; nlNext = 0; nlBytes = 0;
  Dir d = nlFs->openDir("/nl");
  while (d.next()) {
    uint32_t nr = strtoul(d.fileName().c_str(), nullptr, 10);
    if (nr < nlFirst) nlFirst = nr;
    if (nr + 1 > nlNext) nlNext = nr + 1;
    nlBytes += d.fileSize();
  }
  if (nlFirst == 0xFFFFFFFF) nlFirst = nlNext;
}
static uint32_t nlWolne() { FSInfo fi; if (!nlFs->info(fi)) return 0; return (uint32_t)(fi.totalBytes - fi.usedBytes); }   // miejsce na logi wezla (pelny przeglad FS)
// od 0.84: spis wolnego miejsca w RAM - jeden przeglad FS (kalibracja), potem doliczanie/odejmowanie przy zapisie i usuwaniu
// kawalkow logu. Kalibracja: po starcie, po zmianie pakietow i co godzine, tylko w spokojnej chwili (bez odbioru/wgrywania).
// Po zaniku zasilania nic nie trzeba odtwarzac - spis liczy sie od nowa jednym przegladem.
static uint32_t nlKalWolne = 0, nlKalMs = 0, nlKalGen = 0; static int32_t nlDelta = 0; static bool nlKalOk = false;
static inline uint32_t blokiB(uint32_t z) { return (z + 4095) / 4096 * 4096; }   // plik zajmuje pelne bloki 4 KB
static volatile uint32_t xfKarmDo = 0;               // koniec okna karmienia watchdoga przy przegladzie ukladu (0 = brak)
static void nlKalibruj() {
  rp2040.wdt_reset(); uint32_t t0 = millis();
  xfKarmDo = (millis() + 30000UL) | 1;                 // przeglad ukladu: watchdog karmiony z odczytu (najwyzej 30 s)
  nlKalWolne = nlWolne();
  xfKarmDo = 0; rp2040.wdt_reset();
  nlDelta = 0; nlKalOk = true; nlKalMs = millis() | 1; nlKalGen = pklGen;
  uint32_t ms = millis() - t0;
  if (ms > 3000) { static uint32_t ostMs = 0; if (!ostMs || millis() - ostMs > 86400000UL) { ostMs = millis() | 1;
    logf("[PICO] #P021 %lu\n", (unsigned long)ms); } }
}
static uint32_t nlWolneSzac() {
  if (!nlKalOk) nlKalibruj();
  int64_t w = (int64_t)nlKalWolne + nlDelta; return w < 0 ? 0 : (uint32_t)w;
}
static void nlUsunNajstarszy() {
  char fn[24]; nlNazwa(fn, nlFirst);
  File f = nlFs->open(fn, "r"); uint32_t z = 0; if (f) { z = f.size(); f.close(); nlBytes = nlBytes > z ? nlBytes - z : 0; }
  if (nlFs->remove(fn) && z) nlDelta += blokiB(z);
  if (mailWl() && nlFirst >= mailNr) {                 // kawalek, ktory nie poszedl mailem
    static uint32_t ost = 0;
    if (!ost || millis() - ost > 3600000UL) { ost = millis() | 1; logText("[MAIL] UWAGA: usuniety najstarszy kawalek logu wezla, ktory nie zostal wyslany mailem\n"); }
  }
  nlFirst++;
}
static uint32_t fsWolne() { FSInfo fi; lfsInfo(fi); return (uint32_t)(fi.totalBytes - fi.usedBytes); }
// Zmiana miejsca logow wezla (wlaczenie / wylaczenie zewnetrznego flasha). Numeracja kawalkow ciagla (mail).
// Przejscie na zewnetrzny: stare logi z flasha wewnetrznego sa usuwane (miejsce na pakiet firmware).
void nlPrzelacz(bool naXf) {
  FS* nowy = naXf ? &XfFS : &LittleFS;
  if (nowy == nlFs) return;
  nlKalOk = false;                                     // inny FS - spis od nowa
  if (fsReady && !naXf && nlFs == &XfFS) flushLogToFlash("logi na flash wewnetrzny");   // bufor RAM zapisany jeszcze na uklad (na wewnetrzny - nie: trafi od razu na uklad)
  uint32_t sFirst = nlFirst, sNext = nlNext;
  FS* stary = nlFs; nlFs = nowy; nlInit();
  struct ZapiszMail { ~ZapiszMail() { mailZapiszStan(); } } zm;   // stan wysylki mailem w nowym miejscu logow
  if (nlNext < sNext) {                               // w nowym miejscu starsze kawalki (zostaja) albo pusto: numeracja dalej
    if (nlFirst >= nlNext) nlFirst = sNext;
    nlNext = sNext;
  }
  uint32_t kop = 0, kopKb = 0;
  // od 1.02.n: w obie strony - najnowsze logi (do 256 KB, na wewnetrzny najwyzej pol wolnego miejsca) przenies do nowego miejsca.
  // Ze starego miejsca kawalki znikaja: z wewnetrznego usuwane tu, zewnetrzny czysci xfCzysc (format programowy) po wylaczeniu.
  bool zXf = stary == &XfFS && xfStan == 1;          // uklad jeszcze zamontowany (xfUstaw zmienia stan po przelaczeniu)
  if (((stary == &LittleFS && naXf) || (zXf && !naXf)) && sNext > sFirst) {
    uint32_t lim = 256UL * 1024; if (!naXf) { uint32_t w = fsWolne() / 2; if (w < lim) lim = w; }
    uint32_t od = sNext, suma = 0; char fn[24];
    while (od > sFirst) {
      nlNazwa(fn, od - 1); File f = stary->open(fn, "r"); uint32_t z = f ? f.size() : 0; if (f) f.close();
      if (suma + z > lim) break; suma += z; od--;
    }
    static uint8_t b[1024];
    for (uint32_t nr = od; nr < sNext; nr++) {
      nlNazwa(fn, nr); File a = stary->open(fn, "r"); if (!a) continue;
      File c = nowy->open(fn, "w"); bool ok = (bool)c; uint32_t z = 0;
      int n; while (ok && (n = a.read(b, sizeof(b))) > 0) { ok = c.write(b, n) == (size_t)n; z += n; }
      a.close(); if (c) c.close();
      if (!ok) { nowy->remove(fn); continue; }
      nlBytes += z; kop++; kopKb += z; if (nr < nlFirst) nlFirst = nr; rp2040.wdt_reset();
    }
    kopKb /= 1024;
    if (naXf) {
      Dir d; String n[16]; int k;
      do { k = 0; d = LittleFS.openDir("/nl"); while (k < 16 && d.next()) n[k++] = "/nl/" + d.fileName(); for (int q = 0; q < k; q++) LittleFS.remove(n[q]); rp2040.wdt_reset(); } while (k == 16);
    }
  }
  if (mailNr < nlFirst) mailNr = nlFirst;
  String przen = kop ? String(" (z flasha ") + (naXf ? "wewnetrznego" : "zewnetrznego") + " przeniesiono najnowsze " + kop + " kawalkow, " + kopKb + " KB; starsze usuniete)" : String("");
  if (naXf) logf("[PICO] Logi wezla: zapis na zewnetrzny flash%s\n", przen.c_str());
  else logf("[PICO] Logi wezla: zapis na flash wewnetrzny (zewnetrzny niedostepny albo wylaczony)%s\n", przen.c_str());
}
// Zwolnij miejsce (pakiet firmware): usuwa najstarsze logi wezla, az wolne >= potrzeba. Zdarzenia i starty zostaja.
void logZwolnij(uint32_t potrzeba, FS* gdzie) {       // szybko: pelne liczenie wolnego miejsca (przeglad calego FS) co 16 plikow, nie po kazdym
  if (nlFs != gdzie) return;                          // logi wezla leza gdzie indziej - nic do zwolnienia
  nlKalibruj();                                       // przed pakietem: dokladnie (jeden przeglad), dalej ze spisu
  uint32_t ile = 0, t0 = millis();
  while (nlFirst < nlNext && nlWolneSzac() < potrzeba) { nlUsunNajstarszy(); ile++; rp2040.wdt_reset(); }
  if (ile) { logf("[PICO] Logi wezla: zwalnianie miejsca %lu ms\n", (unsigned long)(millis() - t0)); }
  if (ile) logf("[PICO] Logi wezla: usunieto %lu najstarszych kawalkow na pakiet (zostalo %lu KB)\n", (unsigned long)ile, (unsigned long)(nlBytes / 1024));
}
static bool nlFiltr(const char* l, size_t n) {         // linia zawiera ktorys fragment z ustawienia "Filtr logow"
  if (!cfg.logFiltr.length()) return false;
  const char* f = cfg.logFiltr.c_str();
  while (*f) {
    const char* e = strchr(f, ';'); size_t fl = e ? (size_t)(e - f) : strlen(f);
    while (fl && *f == ' ') { f++; fl--; }
    while (fl && f[fl - 1] == ' ') fl--;
    if (fl && fl <= n) for (size_t i = 0; i + fl <= n; i++) if (!memcmp(l + i, f, fl)) return true;
    if (!e) break; f = e + 1;
  }
  return false;
}
void zdFlushPub();
static void lzDoPliku(const uint8_t* b, int n, void* ctx) { ((File*)ctx)->write(b, n); }
static uint32_t zdOdMaila = 0;                        // od 0.82: bajty zdarzen Pico zapisane od ostatniego maila z logami (mail, zanim rotacja je usunie)
static void zdFlush() {                               // zdarzenia Pico do /zd_a.txt (krytyczne, male)
  if (c1Cichy()) return;                               // rdzen 1 nie odpowiada - zapis na flash zablokowalby rdzen 0
  static bool naglowek = false;
  mutex_enter_blocking(&logMtx);
  uint32_t tot = plogTotal, av = plogWrapped ? PLOG_SIZE : plogHead;
  uint32_t n = tot - plogSaved; if (n > av) n = av;
  char* t = n ? (char*)malloc(n) : nullptr;
  if (t) { size_t st = (plogHead + PLOG_SIZE - n) % PLOG_SIZE, f = st + n <= PLOG_SIZE ? n : PLOG_SIZE - st;
           memcpy(t, plogBuf + st, f); memcpy(t + f, plogBuf, n - f); }
  mutex_exit(&logMtx);
  if (!t) return;
  File a = fsP(ZD_A).open(ZD_A, "a");
  if (a) {
    bool ok = true;
    if (!naglowek) { char now[24], h[128]; nowStr(now, sizeof(now));
                     int hl = snprintf(h, sizeof(h), "\n===== ZDARZENIA PICO - start %s (%s), wersja %s =====\n", now, bootReason, PICO_WYSW);
                     ok = a.write((const uint8_t*)h, hl) == (size_t)hl; if (ok) naglowek = true; }
    if (ok) ok = a.write((const uint8_t*)t, n) == n;   // zapis nieudany (brak miejsca) - wpisy zostaja w RAM do nastepnej proby
    if (ok) { plogSaved = tot; zdOdMaila += n; }
    size_t sz = a.size(); a.close();
    if (!ok) zdBlad++;
    if (sz > (malyOk ? 12288u : 32768u) || !ok) { fsP(ZD_B).remove(ZD_B); fsP(ZD_A).rename(ZD_A, ZD_B); }   // maly FS: 2 x 12 KB, zapas miejsca
  }
  free(t);
}
// Od 0.97.t: zapis logow na flash najwyzej jeden naraz. Rdzen 1 wola go w trakcie flashowania (dziennik etapow, wymus);
// rdzen 0 wtedy zwykle i tak konczy od razu (fwState == 1), ale wspolne zmienne logow (flogSaved, nlNext, nlFirst ...)
// nie moga byc zmieniane z dwoch rdzeni naraz. Zwykly zapis: jesli trwa inny - pomijany (logi zostaja w RAM do nastepnego);
// wymuszony: czeka najwyzej 5 s (ponizej watchdoga).
static void flushLogToFlashImpl(const char* powod, bool wymus);
auto_init_recursive_mutex(flushMtx);
void flushLogToFlash(const char* powod, bool wymus) {
  bool ok = wymus ? recursive_mutex_enter_timeout_ms(&flushMtx, 5000) : recursive_mutex_try_enter(&flushMtx, nullptr);
  if (!ok) return;
  flushLogToFlashImpl(powod, wymus);
  recursive_mutex_exit(&flushMtx);
}
static void flushLogToFlashImpl(const char* powod, bool wymus) {
  if (c1Cichy()) return;                               // rdzen 1 nie odpowiada - zapis na flash zablokowalby rdzen 0
  if (!wymus && (fwState == 1 || upActive)) return;   // wymus: etapy flashowania (log musi przetrwac zanik zasilania)
  if (!fsReady) return;
  flogLastMs = millis();
  zdFlush();
  if (!cfg.logFlash || (brActive && !wymus)) { flogSaved = logTotal; return; }
  if (lfsZajety() && nlFs == &LittleFS) return;        // logi wezla na tym samym LittleFS co czytany pakiet - zapis po wgrywaniu (log zostaje w RAM)  // opcja: logi wezla tylko w RAM; sesja 4403: logi tylko na stronie (luka na flashu)
  const bool wl = wspWez(WSP_LOG);                     // od 1.03.a: wspolny bufor (tekst 32 KB + hash 16 KB), zapas: malloc
  char* t = wl ? (char*)chunkBuf : (char*)malloc(NL_KAWALEK + 200);
  uint16_t* hash = wl ? (uint16_t*)(chunkBuf + 32768) : (uint16_t*)malloc((1 << LZ_HASH_BITS) * sizeof(uint16_t));
  for (int kaw = 0; t && hash && kaw < 4; kaw++) {     // najwyzej 4 kawalki naraz (96 KB bufora)
    char now[24]; nowStr(now, sizeof(now));
    int h = snprintf(t, 200, "\n===== zapis %s (%s), uptime %lus =====\n", now, powod, (unsigned long)(millis() / 1000));
    mutex_enter_blocking(&logMtx);
    uint32_t tot = logTotal, av = logWrapped ? LOG_SIZE : logHead;
    if (tot - flogSaved > av) flogSaved = tot - av;     // nadpisane w RAM zanim zapisane - od najstarszego dostepnego
    uint32_t n = tot - flogSaved; if (n > NL_KAWALEK) n = NL_KAWALEK;
    size_t st = (logHead + LOG_SIZE - (tot - flogSaved)) % LOG_SIZE, f = st + n <= LOG_SIZE ? n : LOG_SIZE - st;
    memcpy(t + h, logBuf + st, f); memcpy(t + h + f, logBuf, n - f);
    mutex_exit(&logMtx);
    if (!n) break;
    uint32_t uzyte = n;                                  // okresowy zapis: do konca ostatniej pelnej linii (reszta pozniej)
    bool okres = !strcmp(powod, "bufor RAM pelny") || !strcmp(powod, "co godzine");
    if (n == NL_KAWALEK || okres) { while (uzyte && t[h + uzyte - 1] != '\n') uzyte--; if (!uzyte) uzyte = n; }
    uint32_t w = h;                                      // filtr linii (opcja)
    for (uint32_t i = 0; i < uzyte;) {
      uint32_t e = i; while (e < uzyte && t[h + e] != '\n') e++;
      uint32_t ln = e - i + (e < uzyte ? 1 : 0);
      if (!nlFiltr(t + h + i, e - i)) { memmove(t + w, t + h + i, ln); w += ln; }
      i += ln;
    }
    flogSaved += uzyte;
    uint32_t potrzeba = NL_REZERWA + w / 2 + 8192;
    // od 0.83: wolne miejsce liczone raz na zapis (przeglad ukladu trwa), potem doliczane/odejmowane - wczesniej przeglad
    // przy kazdym usunietym kawalku: rotacja kilkuset KB na ukladzie konczyla sie watchdogiem
    while (nlFirst < nlNext && nlWolneSzac() < potrzeba) { nlUsunNajstarszy(); rp2040.wdt_reset(); }
    { static uint32_t wymKalMs = 0;                       // spis mowi "brak" - dokladny przeglad, najwyzej raz na minute (pelny flash: nie w kolko)
      if (nlWolneSzac() < potrzeba && (!wymKalMs || millis() - wymKalMs > 60000UL)) { wymKalMs = millis() | 1; nlKalibruj(); } }
    if (nlWolneSzac() < potrzeba) {
      static uint32_t brakMs = 0;
      if (!brakMs || millis() - brakMs > 3600000UL) { brakMs = millis() | 1; logText("[PICO] Logi wezla: brak miejsca we flashu - kawalek pominiety\n"); }
      break;
    }
    char fn[24]; nlNazwa(fn, nlNext);
    File o = nlFs->open(fn, "w"); if (!o) break;
    uint32_t gz = lzGzip((const uint8_t*)t, w, hash, lzDoPliku, &o, crc32Calc(0xFFFFFFFF, (const uint8_t*)t, w));
    o.close(); nlNext++; nlBytes += gz; nlRawSesja += w; nlGzSesja += gz;
    nlDelta -= blokiB(gz);                               // od 0.84: spis miejsca
    if (tot - flogSaved < (okres ? NL_KAWALEK : 1024)) break;   // reszta poczeka (zapis okresowy: tylko pelne kawalki - bez malych plikow po 1-2 KB)
    rp2040.wdt_reset();
  }
  if (wl) wspOddaj(WSP_LOG); else { free(t); free(hash); }
}
void zdFlushPub() { if (fsReady) zdFlush(); }
static uint32_t nlWolneMail();
String logiFlashTxt() {                               // pasek stanu: ile logu wezla we flashu i na ile godzin
  if (!cfg.logFlash) return " | logi wezla: tylko RAM";
  String t = " | logi wezla flash: " + String(nlBytes / 1024) + " KB";
  uint32_t up = millis() / 1000;
  if (nlGzSesja > 16384 && up > 1800) {
    float kbh = (float)nlGzSesja / 1024.0f / (up / 3600.0f);
    uint32_t nw = nlWolneMail(), wolneNaLogi = nw > NL_REZERWA ? nw - NL_REZERWA : 0;   // od 0.83: z pamieci (co 60 s), nie przy kazdym zapytaniu strony
    t += " (~" + String(nlBytes / 1024.0f / kbh, 1) + " h, miejsce na ~" + String((nlBytes + wolneNaLogi) / 1024.0f / kbh, 1) + " h, kompresja " +
         String(nlRawSesja / (float)nlGzSesja, 1) + "x)";
  }
  return t;
}
// Od 1.02.l: znaczniki z pelnego startu wezla (ustalone z logow Heltec V4 2.8.x): 5 plikow prefs "Loaded", linia FEM,
// S:B (hwVendor, wersja, plytka), NVS z wpisami, region ustawiony, radio wystartowalo. Nieznane linie nigdy nie alarmuja.
static const char* const WZ_NAZWY[10] = { "nodes.proto", "device.proto", "config.proto", "module.proto", "channels.proto",
                                          "linia FEM", "linia S:B", "NVS z wpisami", "region ustawiony", "radio wystartowalo" };
static const char* bufSzukaj(const char* b, size_t n, const char* s) {
  size_t k = strlen(s); if (!k || n < k) return nullptr;
  for (size_t i = 0; i + k <= n; i++) if (b[i] == s[0] && !memcmp(b + i, s, k)) return b + i;
  return nullptr;
}
static void wzAnaliza(const char* b, size_t n) {
  WzStart w; memset(&w, 0, sizeof(w)); w.pelny = true;
  static const char* const PF[5] = { "Loaded /prefs/nodes.proto", "Loaded /prefs/device.proto", "Loaded /prefs/config.proto", "Loaded /prefs/module.proto", "Loaded /prefs/channels.proto" };
  for (int i = 0; i < 5; i++) if (bufSzukaj(b, n, PF[i])) w.bity |= 1u << i;
  const char* p = bufSzukaj(b, n, "LoRa FEM");
  if (p) { w.bity |= 1u << 5; const char* d = p; while (d > b && *(d - 1) != '\n' && p - d < 60) d--;   // "Detected KCT8103L LoRa FEM"
    const char* q = bufSzukaj(d, p - d, "Detected "); if (q) { q += 9; size_t l = p - q; while (l && q[l - 1] == ' ') l--; if (l >= sizeof(w.fem)) l = sizeof(w.fem) - 1; memcpy(w.fem, q, l); } }
  p = bufSzukaj(b, n, "S:B:");
  if (p) { w.bity |= 1u << 6; w.hw = atoi(p + 4); const char* c = (const char*)memchr(p + 4, ',', 8);
    if (c) { c++; size_t l = 0; while (l < sizeof(w.ver) - 1 && c + l < b + n && c[l] != ',' && c[l] != '\n' && c[l] != '\r') l++; memcpy(w.ver, c, l); } }
  p = bufSzukaj(b, n, "NVS: UsedEntries ");
  if (p) { w.nvs = atoi(p + 17); if (w.nvs) w.bity |= 1u << 7; else w.brak = true; } else w.nvs = 0xFFFF;
  p = bufSzukaj(b, n, "Wanted region "); if (p) { const char* u = bufSzukaj(p, (b + n) - p < 80 ? (b + n) - p : 80, "using "); if (u && memcmp(u + 6, "UNSET", 5)) { w.bity |= 1u << 8; w.region = true; } }
  if (bufSzukaj(b, n, "init success") || bufSzukaj(b, n, "init result 0")) w.bity |= 1u << 9;
  wzS = w;
}
const char* BOOT_A = "/boot_a.txt";               // ostatni start wezla
const char* BOOT_B = "/boot_b.txt";               // poprzedni
// Od 1.02.l: syslog - kazda linia zdarzen Pico (bufor plogBuf) przez UDP do serwera (RFC 3164, local0.info). Rdzen 0.
// Kopia pomocnicza: UDP bez potwierdzen - zdarzenia na flashu i maile zostaja pewne. Tylko LAN/VPN.
static int32_t slBootPoz = -1;   // od 1.02.m: pozycja w /boot_a.txt do wyslania (-1 = nic)
static WiFiUDP slU; static uint32_t slPoz = 0; static IPAddress slIp; static uint16_t slPort = 514; static String slCfg; static uint32_t slDnsMs = 0;
static void syslogService() {
  if (!cfg.syslog.length() || fwState == 1 || upActive) { slPoz = plogTotal; return; }   // wylaczony / wgrywanie - bez zaleglosci
  if (slCfg != cfg.syslog) { slCfg = cfg.syslog; slIp = IPAddress(); slDnsMs = 0; slPoz = plogTotal > PLOG_SIZE ? plogTotal - PLOG_SIZE : 0; }
  if (!slIp.isSet()) {
    if (slDnsMs && millis() - slDnsMs < 60000) return; slDnsMs = millis() | 1;
    String h = slCfg; int c = h.indexOf(':'); slPort = 514; if (c > 0) { slPort = h.substring(c + 1).toInt(); if (!slPort) slPort = 514; h = h.substring(0, c); }
    if (!slIp.fromString(h) && !WiFi.hostByName(h.c_str(), slIp, 2000)) { slIp = IPAddress(); return; }
  }
  char ln[400]; int ile = 0;                             // od 1.02.m: na stosie (RAM globalny ponizej progu IDE)
  if (slBootPoz >= 0 && cfg.slStart && fsReady) {      // od 1.02.m: pelny start wezla z pliku, porcjami po 10 linii
    File f = LittleFS.open(BOOT_A, "r");
    if (!f || (size_t)slBootPoz >= f.size()) slBootPoz = -1;
    else {
      f.seek(slBootPoz);
      while (ile < 10 && f.available()) {
        int k = f.readBytesUntil('\n', ln, sizeof(ln) - 1); slBootPoz = f.position(); ln[k] = 0;
        if (k && ln[k - 1] == '\r') ln[--k] = 0;
        if (!k) continue;
        if (!slU.beginPacket(slIp, slPort)) break;
        slU.printf("<134>%s: [START] %s", cfg.nazwa.c_str(), ln); slU.endPacket(); ile++;
      }
      if (!f.available()) slBootPoz = -1;
    }
    if (f) f.close();
    if (ile) return;                                     // zdarzenia w nastepnym obiegu
  }
  while (ile < 15) {
    mutex_enter_blocking(&logMtx);
    uint32_t tot = plogTotal, av = plogWrapped ? PLOG_SIZE : plogHead;
    bool urw = false; if (tot - slPoz > av) { slPoz = tot - av; urw = true; }   // nadpisane w buforze - pomijamy (z urwana linia)
    int k = 0; bool cala = false;
    for (uint32_t i = slPoz; i < tot && k < (int)sizeof(ln) - 1; i++) {
      char ch = plogBuf[(plogHead + PLOG_SIZE - (tot - i)) % PLOG_SIZE];
      if (ch == '\n') { cala = true; break; }
      ln[k++] = ch;
    }
    mutex_exit(&logMtx);
    if (!cala && k < (int)sizeof(ln) - 1) break;         // linia jeszcze niepelna - poczekaj
    slPoz += k + (cala ? 1 : 0); ln[k] = 0;
    if (!k || urw) continue;
    if (!slU.beginPacket(slIp, slPort)) break;
    slU.printf("<134>%s: %s", cfg.nazwa.c_str(), ln); slU.endPacket(); ile++;
  }
}
void logFlashService() {
  if (!fsReady) return;
  if (bootStan == 1 && (millis() - bootStartMs > 60000 || bootLen >= BOOT_SIZE)) bootStan = 2;
  if (bootStan == 2) wezStartWidziany = true;
  if (bootStan == 2 && !bootMesh && !bootRom) {      // urywek bez ESP-ROM (np. log zlapany w trakcie startu po starcie Pico) - nie zapisujemy
    bootStan = 0;
    logText("[PICO] #P022\n");
  }
  if (bootStan == 2 && fwState != 1 && !upActive) {   // zapis poza flashowaniem/odbiorem (LittleFS z rdzenia 1)
    LittleFS.remove(BOOT_B); LittleFS.rename(BOOT_A, BOOT_B);
    File f = LittleFS.open(BOOT_A, "w");
    static const char NIEPELNY[] = "(NIEPELNY START: po ESP-ROM nie doszedl baner Meshtastic - poczatek zginal, np. przy zacieciu USB; dalej to, co doszlo)\n";
    if (f) { mutex_enter_blocking(&logMtx);
      const char* nl = (const char*)memchr(bootBuf, '\n', bootLen); size_t h = nl ? nl - bootBuf + 1 : 0;   // dopisek pod naglowkiem
      f.write((const uint8_t*)bootBuf, h); if (!bootMesh) f.write((const uint8_t*)NIEPELNY, sizeof(NIEPELNY) - 1);
      f.write((const uint8_t*)bootBuf + h, bootLen - h); mutex_exit(&logMtx); f.close(); }
    if (cfg.syslog.length() && cfg.slStart) slBootPoz = 0;   // od 1.02.m: start do sysloga
    if (bootMesh && bootRom && !wzNowy) { mutex_enter_blocking(&logMtx); wzAnaliza(bootBuf, bootLen); mutex_exit(&logMtx); wzNowy = true; }   // od 1.02.l
    bootStan = 0;
    logf(bootMesh ? "[PICO] Start wezla zapisany osobno (%u B) - przycisk Pobierz starty wezla\n"
                  : "[PICO] Start wezla zapisany osobno jako NIEPELNY (%u B, bez baneru - poczatek zginal) - przycisk Pobierz starty wezla\n", (unsigned)bootLen);
    // Od 1.00.d: start po resecie zleconym przez Pico (po aktualizacji) - mail tylko z pelnym startem i z jasnym powodem;
    // niepelny (poczatek zgubil restart hosta USB) zostaje do pobrania, bez maila - i tak poszedl mail "przed aktualizacja Pico".
    bool plan = rstPlanMs && millis() - rstPlanMs < 180000UL;
    rstPlanMs = 0;
    if (plan && !bootMesh) logText("[PICO] #P023\n");
    else if (brActive || brWezRst || (brKoniecMs && millis() - brKoniecMs < 120000UL) || awTrwa()) {   // od 1.03.a: restart w sesji 4403 (praca wlasciciela)
      static uint32_t zgl = 0; if (!zgl || millis() - zgl > 3600000UL) { zgl = millis() | 1;   // albo w trybie awaryjnym - bez maila "po restarcie"
        logText(awTrwa() ? "[PICO] Start wezla w trybie awaryjnym - bez maila po restarcie (raport po zakonczeniu)\n" : "[PICO] Start wezla w sesji 4403 - bez maila po restarcie\n"); } }
    else if (!mailStartMs) { mailStartMs = millis() | 1; mailStartPlan = plan; }   // komplet logow mailem po restarcie wezla
  }
  if (millis() - flogLastMs > 3600000UL && !flashCzeka()) flushLogToFlash("co godzine");
  else if (logTotal - flogSaved > NL_KAWALEK && (!flashCzeka() || logTotal - flogSaved > 2 * NL_KAWALEK)) flushLogToFlash("bufor RAM pelny");   // w trakcie startu wezla do 64 KB czeka w RAM (bufor 96 KB)
}
// skrypt z pamieci programu, w kawalkach (bez zmian - adres Pico i token podaje sie przy uruchomieniu)
void handleDownloadScript() {
  const size_t len = sizeof(SKRYPT_PY_GZ);            // skrypt trzymany skompresowany (gzip) - przegladarka i requests rozpakowuja same
  server.sendHeader("Content-Disposition", "attachment; filename=\"wyslij_firmware.py\"");
  server.sendHeader("Content-Encoding", "gzip");
  server.setContentLength(len);
  server.send(200, "text/x-python; charset=utf-8", "");
  for (size_t o = 0; o < len; o += 2048) { server.sendContent((const char*)SKRYPT_PY_GZ + o, len - o < 2048 ? len - o : 2048); rp2040.wdt_reset(); }
  logText("[PICO] Pobrano skrypt wyslij_firmware.py " SKRYPT_PY_WERSJA "\n");
}
void handleDownloadBoot() {
  if (lfsZajety()) { server.sendHeader("Connection", "close"); server.send(409, "text/plain; charset=utf-8", "Trwa wgrywanie z flasha Pico - pobierz po zakonczeniu"); return; }   // od 0.75                         // dwa ostatnie starty wezla: najpierw ostatni
  server.sendHeader("Content-Disposition", "attachment; filename=\"pico_starty_wezla.txt\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  if (bootStan) server.sendContent("(trwa zbieranie albo zapis kolejnego startu wezla - pobierz ponownie za minute)\n\n");
  static char b[2048]; bool cos = false;
  for (const char* fn : { BOOT_A, BOOT_B }) {
    File f = LittleFS.open(fn, "r"); if (!f) continue; cos = true;
    int n; while ((n = f.read((uint8_t*)b, sizeof(b))) > 0) { server.sendContent(b, n); rp2040.wdt_reset(); }
    f.close(); server.sendContent("\n\n");
  }
  if (!cos) server.sendContent("Brak zapisanego startu wezla (zapis po kazdym starcie z banerem Meshtastic, 60 s od ESP-ROM).\n");
  server.sendContent("");
}
void handleDownload();
struct WdtDlugi { WdtDlugi() { rp2040.wdt_begin(16000); } ~WdtDlugi() { rp2040.wdt_begin(8000); } };   // od 1.05.d tutaj (wczesniej przy mailu)
static void mailZapiszStan();
static void pobrWyslij(const char* d, size_t n) {    // od 1.06: zapis do przegladarki/skryptu; zastoj > 4 s = przerwanie pobierania (bez restartu Pico)
  if (pobrPrzerw || !n) return;
  if (!server.client().connected()) { pobrPrzerw = true; return; }
  uint32_t t0 = millis(); server.sendContent(d, n); rp2040.wdt_reset();
  if (millis() - t0 > 4000) { pobrPrzerw = true; server.client().stop();
    logText("[PICO] Pobieranie logu przerwane: odbiorca nie przyjmowal danych ponad 4 s (Pico bez restartu) - pobierz ponownie\n"); }
}
static bool pobrZakres(uint8_t kto, uint32_t& od, uint32_t& doNr) {   // od 1.06: ?nowe=1 - od ostatniego pobrania; false = nic nowego (204)
  od = nlFirst; doNr = nlNext;
  if (server.arg("nowe") != "1") return true;
  od = pobrNr[kto]; if (od > doNr) od = nlFirst;
  if (od < nlFirst) { server.sendHeader("X-Log-Luka", "1"); od = nlFirst; }   // czesc usunieta (rotacja) przed pobraniem
  return od < doNr;
}
void handleDownloadFlash() {
  WdtDlugi wdtDlugi;                                   // od 1.05.d: duzy log z zewnetrznego flasha - pojedynczy zapis do wolnej przegladarki potrafil czekac > 8 s (watchdog)
  if (lfsZajety()) { server.sendHeader("Connection", "close"); server.send(409, "text/plain; charset=utf-8", "Trwa wgrywanie z flasha Pico - pobierz po zakonczeniu"); return; }   // od 0.75                        // strona: caly log wezla - RAM dopisany do flasha, potem rozpakowane .txt
  if (!cfg.logFlash || !fsReady) { handleDownload(); return; }   // logi tylko w RAM
  flushLogToFlash("pobranie");
  server.sendHeader("Content-Disposition", "attachment; filename=\"pico_log_wezla.txt\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  const bool wl = wspWez(WSP_LOG);                     // od 1.03.a
  uint8_t* out = wl ? chunkBuf : (uint8_t*)malloc(LZ_MAX + 300);
  if (!out) { server.sendContent("(za malo RAM na rozpakowanie - pobierz skryptem --logi)\n"); server.sendContent(""); return; }
  static uint8_t rb[1024]; struct Rd { File* f; int n, p; } r;
  auto rdF = [](void* c) -> int { Rd* q = (Rd*)c; if (q->p >= q->n) { q->n = q->f->read(rb, sizeof(rb)); q->p = 0; if (q->n <= 0) return -1; } return rb[q->p++]; };
  for (uint32_t nr = nlFirst; nr < nlNext; nr++) {
    char fn[24]; nlNazwa(fn, nr);
    File f = nlFs->open(fn, "r"); if (!f) continue;
    r.f = &f; r.n = 0; r.p = 0;
    LzIn in; in.rd = rdF; in.ctx = &r;
    int n; while ((n = lzGunzip(in, out)) >= 0) { server.sendContent((const char*)out, n); rp2040.wdt_reset(); }
    f.close();
  }
  if (wl) wspOddaj(WSP_LOG); else free(out);
  server.sendContent("");
  zasPauza = millis();
}
static uint32_t mailZip(B64& b, uint32_t od, uint32_t doNr);
void handleDownloadFlashZip() {
  WdtDlugi wdtDlugi;                                   // od 1.05.d: watchdog 22.12 08:13 w /download_flash_zip (rdzen 0 w delay zapisu do klienta)
  if (lfsZajety()) { server.sendHeader("Connection", "close"); server.send(409, "text/plain; charset=utf-8", "Trwa wgrywanie z flasha Pico - pobierz po zakonczeniu"); return; }   // od 0.75                     // strona: caly log wezla jako ZIP z gotowych kawalkow .gz (bez rozpakowywania - ok. 5x mniej danych)
  if (!cfg.logFlash || !fsReady) { handleDownload(); return; }
  flushLogToFlash("pobranie");
  uint8_t kto = server.arg("kto") == "w" ? 1 : 0; uint32_t od, doNr;
  if (!pobrZakres(kto, od, doNr)) { server.sendHeader("Connection", "close"); server.send(204, "text/plain", ""); return; }
  char nm[64], dt[24]; nowStr(dt, sizeof(dt));
  for (char* p = dt; *p; p++) if (*p == ' ' || *p == ':') *p = (*p == ' ' ? '_' : '-');
  snprintf(nm, sizeof(nm), "attachment; filename=\"pico_log_wezla_%s.zip\"", dt);
  server.sendHeader("Content-Disposition", nm);
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/zip", "");
  B64 b; b.c = nullptr; b.n = b.o = b.kol = 0; b.razem = 0; b.surowe = true;
  pobrPrzerw = false;
  mailZip(b, od, doNr);
  b64Koniec(b);
  if (!pobrPrzerw) server.sendContent("");
  if (!pobrPrzerw && server.client().connected()) { pobrNr[kto] = doNr; mailZapiszStan(); }   // od 1.06: znacznik tylko po pelnym pobraniu
  zasPauza = millis();
}
void handleDownloadFlashGz() {
  WdtDlugi wdtDlugi;                                   // od 1.05.d: j.w.
  if (lfsZajety()) { server.sendHeader("Connection", "close"); server.send(409, "text/plain; charset=utf-8", "Trwa wgrywanie z flasha Pico - pobierz po zakonczeniu"); return; }   // od 0.75                      // skrypt: surowe .gz (kolejne czlony gzip) - rozpakowuje skrypt
  if (!cfg.logFlash) { server.send(200, "application/gzip", ""); return; }   // pusta odpowiedz = skrypt bierze log z RAM
  flushLogToFlash("pobranie");
  uint8_t kto = server.arg("kto") == "s" ? 0 : 1; uint32_t od, doNr;   // od 1.06: skrypt (domyslnie) i strona maja osobne znaczniki
  if (!pobrZakres(kto, od, doNr)) { server.sendHeader("Connection", "close"); server.send(204, "text/plain", ""); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=\"pico_log_flash.gz\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/gzip", "");
  static uint8_t b[2048]; pobrPrzerw = false;
  for (uint32_t nr = od; nr < doNr && !pobrPrzerw; nr++) {
    char fn[24]; nlNazwa(fn, nr);
    File f = nlFs->open(fn, "r"); if (!f) continue;
    int n; while (!pobrPrzerw && (n = f.read(b, sizeof(b))) > 0) pobrWyslij((const char*)b, n);
    f.close();
  }
  if (!pobrPrzerw) server.sendContent("");
  if (!pobrPrzerw && server.client().connected()) { pobrNr[kto] = doNr; mailZapiszStan(); }
  zasPauza = millis();
}

// ---- Zewnetrzny flash SPI (wykrywanie od 0.55, system plikow od 0.58). Stale piny GP4-GP7 (piny 6, 7, 9, 10; GND pin 8, 3V3 pin 36).
// SPI na PIO (od 0.58): te same piny, transmisja robiona sprzetowo przez blok PIO - szybko (zegar z ustawienia ZEW_FLASH_SPI: 4/10/20/30 MHz, domyslnie 20) i niezaleznie od
// sprzetowych SPI0/SPI1 (modul Ethernet: W5500-mini SPI1, nakladka W5100S SPI0 na GP16-19). CS sterowany zwyklym GPIO.
// Obsluga tylko na rdzeniu 0 (siec, pliki). Zapis do zewnetrznego ukladu NIE wstrzymuje rdzeni (to nie jest pamiec programu).
// Na ukladzie osobny LittleFS (biblioteka lfs z pakietu arduino-pico, wlasne funkcje odczytu/zapisu/kasowania).

// Program PIO (jak spi_cpha0 z pico-examples): "out pins,1 side 0 [1]" / "in pins,1 side 1 [1]" - SPI tryb 0, 8 bitow
static const uint16_t xfPioInstr[] = { 0x6101, 0x5101 };
static const pio_program_t xfPioProg = { xfPioInstr, 2, -1 };
static PIO xfPio = nullptr; static uint xfSm = 0, xfOff = 0;
// od 0.97.q: jedna blokada (rekurencyjna) dla WSZYSTKICH systemow plikow - LittleFS wewnetrzny, maly i zewnetrzny uklad.
// W rdzeniu 6.3.2 LittleFS nie jest odporny na dwa rdzenie (poprawione w 6.4.0, #3574) - rdzen 1 zapisuje etapy/node.info
// i czyta pakiet przy wgrywaniu, rdzen 0 w tym czasie pisze logi, zdarzenia, maila. Blokada na czas JEDNEGO wywolania lfs_*
// ("na przemian kawalek"), nigdy na czas czekania na siec albo USB. Ta sama blokada co uklad zewnetrzny (XfLock) - bez ryzyka
// zakleszczenia dwoch blokad. Inicjowana statycznie (przed setup/setup1).
auto_init_recursive_mutex(xfMtx); static volatile bool xfMtxOk = true;
struct XfLock { bool z; XfLock() : z(xfMtxOk) { if (z) recursive_mutex_enter_blocking(&xfMtx); } ~XfLock() { if (z) recursive_mutex_exit(&xfMtx); } };
// Opakowania lfs_* (wzor: rdzen 6.5.0, libraries/LittleFS/src/wrap_lfs). WYMAGAJA flag linkera -Wl,--wrap=lfs_... w
// platform.local.txt (compiler.c.elf.extra_flags). Bez nich kompilacja konczy sie bledem "undefined reference to __real_lfs_..."
// - celowo: program bez blokady sie nie zbuduje. Tylko funkcje uzywane przez LittleFS.h i ten program.
struct LfsLock { LfsLock() { recursive_mutex_enter_blocking(&xfMtx); } ~LfsLock() { recursive_mutex_exit(&xfMtx); } };
extern "C" {
int __real_lfs_mount(lfs_t * lfs,const struct lfs_config * config);
int __wrap_lfs_mount(lfs_t * lfs,const struct lfs_config * config) { LfsLock _l; return __real_lfs_mount(lfs, config); }
int __real_lfs_unmount(lfs_t * lfs);
int __wrap_lfs_unmount(lfs_t * lfs) { LfsLock _l; return __real_lfs_unmount(lfs); }
int __real_lfs_format(lfs_t * lfs,const struct lfs_config * config);
int __wrap_lfs_format(lfs_t * lfs,const struct lfs_config * config) { LfsLock _l; return __real_lfs_format(lfs, config); }
int __real_lfs_remove(lfs_t * lfs,const char * path);
int __wrap_lfs_remove(lfs_t * lfs,const char * path) { LfsLock _l; return __real_lfs_remove(lfs, path); }
int __real_lfs_rename(lfs_t * lfs,const char * oldpath,const char * newpath);
int __wrap_lfs_rename(lfs_t * lfs,const char * oldpath,const char * newpath) { LfsLock _l; return __real_lfs_rename(lfs, oldpath, newpath); }
int __real_lfs_stat(lfs_t * lfs,const char * path,struct lfs_info * info);
int __wrap_lfs_stat(lfs_t * lfs,const char * path,struct lfs_info * info) { LfsLock _l; return __real_lfs_stat(lfs, path, info); }
lfs_ssize_t __real_lfs_getattr(lfs_t * lfs,const char * path,uint8_t type,void * buffer,lfs_size_t size);
lfs_ssize_t __wrap_lfs_getattr(lfs_t * lfs,const char * path,uint8_t type,void * buffer,lfs_size_t size) { LfsLock _l; return __real_lfs_getattr(lfs, path, type, buffer, size); }
int __real_lfs_setattr(lfs_t * lfs,const char * path,uint8_t type,const void * buffer,lfs_size_t size);
int __wrap_lfs_setattr(lfs_t * lfs,const char * path,uint8_t type,const void * buffer,lfs_size_t size) { LfsLock _l; return __real_lfs_setattr(lfs, path, type, buffer, size); }
int __real_lfs_mkdir(lfs_t * lfs,const char * path);
int __wrap_lfs_mkdir(lfs_t * lfs,const char * path) { LfsLock _l; return __real_lfs_mkdir(lfs, path); }
lfs_ssize_t __real_lfs_fs_size(lfs_t * lfs);
lfs_ssize_t __wrap_lfs_fs_size(lfs_t * lfs) { LfsLock _l; return __real_lfs_fs_size(lfs); }
int __real_lfs_file_open(lfs_t * lfs,lfs_file_t * file,const char * path,int flags);
int __wrap_lfs_file_open(lfs_t * lfs,lfs_file_t * file,const char * path,int flags) { LfsLock _l; return __real_lfs_file_open(lfs, file, path, flags); }
int __real_lfs_file_opencfg(lfs_t * lfs,lfs_file_t * file,const char * path,int flags,const struct lfs_file_config * config);
int __wrap_lfs_file_opencfg(lfs_t * lfs,lfs_file_t * file,const char * path,int flags,const struct lfs_file_config * config) { LfsLock _l; return __real_lfs_file_opencfg(lfs, file, path, flags, config); }
int __real_lfs_file_close(lfs_t * lfs,lfs_file_t * file);
int __wrap_lfs_file_close(lfs_t * lfs,lfs_file_t * file) { LfsLock _l; return __real_lfs_file_close(lfs, file); }
int __real_lfs_file_sync(lfs_t * lfs,lfs_file_t * file);
int __wrap_lfs_file_sync(lfs_t * lfs,lfs_file_t * file) { LfsLock _l; return __real_lfs_file_sync(lfs, file); }
lfs_ssize_t __real_lfs_file_read(lfs_t * lfs,lfs_file_t * file,void * buffer,lfs_size_t size);
lfs_ssize_t __wrap_lfs_file_read(lfs_t * lfs,lfs_file_t * file,void * buffer,lfs_size_t size) { LfsLock _l; return __real_lfs_file_read(lfs, file, buffer, size); }
lfs_ssize_t __real_lfs_file_write(lfs_t * lfs,lfs_file_t * file,const void * buffer,lfs_size_t size);
lfs_ssize_t __wrap_lfs_file_write(lfs_t * lfs,lfs_file_t * file,const void * buffer,lfs_size_t size) { LfsLock _l; return __real_lfs_file_write(lfs, file, buffer, size); }
lfs_soff_t __real_lfs_file_seek(lfs_t * lfs,lfs_file_t * file,lfs_soff_t off,int whence);
lfs_soff_t __wrap_lfs_file_seek(lfs_t * lfs,lfs_file_t * file,lfs_soff_t off,int whence) { LfsLock _l; return __real_lfs_file_seek(lfs, file, off, whence); }
int __real_lfs_file_truncate(lfs_t * lfs,lfs_file_t * file,lfs_off_t size);
int __wrap_lfs_file_truncate(lfs_t * lfs,lfs_file_t * file,lfs_off_t size) { LfsLock _l; return __real_lfs_file_truncate(lfs, file, size); }
lfs_soff_t __real_lfs_file_tell(lfs_t * lfs,lfs_file_t * file);
lfs_soff_t __wrap_lfs_file_tell(lfs_t * lfs,lfs_file_t * file) { LfsLock _l; return __real_lfs_file_tell(lfs, file); }
lfs_soff_t __real_lfs_file_size(lfs_t * lfs,lfs_file_t * file);
lfs_soff_t __wrap_lfs_file_size(lfs_t * lfs,lfs_file_t * file) { LfsLock _l; return __real_lfs_file_size(lfs, file); }
int __real_lfs_dir_open(lfs_t * lfs,lfs_dir_t * dir,const char * path);
int __wrap_lfs_dir_open(lfs_t * lfs,lfs_dir_t * dir,const char * path) { LfsLock _l; return __real_lfs_dir_open(lfs, dir, path); }
int __real_lfs_dir_close(lfs_t * lfs,lfs_dir_t * dir);
int __wrap_lfs_dir_close(lfs_t * lfs,lfs_dir_t * dir) { LfsLock _l; return __real_lfs_dir_close(lfs, dir); }
int __real_lfs_dir_read(lfs_t * lfs,lfs_dir_t * dir,struct lfs_info * info);
int __wrap_lfs_dir_read(lfs_t * lfs,lfs_dir_t * dir,struct lfs_info * info) { LfsLock _l; return __real_lfs_dir_read(lfs, dir, info); }
int __real_lfs_dir_rewind(lfs_t * lfs,lfs_dir_t * dir);
int __wrap_lfs_dir_rewind(lfs_t * lfs,lfs_dir_t * dir) { LfsLock _l; return __real_lfs_dir_rewind(lfs, dir); }
}
uint8_t xfStan = 0;                            // 0 brak ukladu, 1 aktywny, 2 wylaczony w ustawieniach, 3 uszkodzony (wylaczony), 4 za maly
static bool xfLfsOn = false;
static lfs_t xfLfs; static struct lfs_config xfLc;
static uint8_t xfRb[256], xfPb[256], xfLa[512], xfFb[256];   // od 0.85: lookahead 512 B = 4096 blokow (cale 16 MB) - przy prawie pelnym ukladzie LittleFS nie przeglada go co kilka zapisow
static const uint32_t XF_BLOK = 4096, XF_MIN = 1024UL * 1024;   // blok = sektor 4 KB; mniejszych ukladow nie uzywamy

static float xfDzielnikMHz(int mhz) { return (float)clock_get_hz(clk_sys) / (4.0f * mhz * 1000000.0f); }   // 4 takty PIO na bit
static float xfDzielnik() { return xfDzielnikMHz(cfg.xfSpi); }
static void xfZegarMHz(int mhz) { if (xfPio) { pio_sm_set_clkdiv(xfPio, xfSm, xfDzielnikMHz(mhz)); pio_sm_clkdiv_restart(xfPio, xfSm); } }
void xfZegar() { xfZegarMHz(cfg.xfSpi); }
static void xfPioStop() {
  if (!xfPio) return;
  pio_sm_set_enabled(xfPio, xfSm, false);
  xfPio->input_sync_bypass &= ~(1u << XF_MISO);
  pio_remove_program_and_unclaim_sm(&xfPioProg, xfPio, xfSm, xfOff);
  xfPio = nullptr;
}
static bool xfPioStart() {
  if (xfPio) return true;
  if (!pio_claim_free_sm_and_add_program_for_gpio_range(&xfPioProg, &xfPio, &xfSm, &xfOff, XF_MISO, 4, true)) { xfPio = nullptr; return false; }
  pio_sm_config c = pio_get_default_sm_config();
  sm_config_set_wrap(&c, xfOff, xfOff + 1);
  sm_config_set_sideset(&c, 1, false, false);
  sm_config_set_out_pins(&c, XF_MOSI, 1);
  sm_config_set_in_pins(&c, XF_MISO);
  sm_config_set_sideset_pins(&c, XF_SCK);
  sm_config_set_out_shift(&c, false, true, 8);         // MSB pierwszy, autopull co 8 bitow
  sm_config_set_in_shift(&c, false, true, 8);          // autopush co 8 bitow
  sm_config_set_clkdiv(&c, xfDzielnik());
  pio_sm_set_pins_with_mask(xfPio, xfSm, 0, (1u << XF_SCK) | (1u << XF_MOSI));
  pio_sm_set_pindirs_with_mask(xfPio, xfSm, (1u << XF_SCK) | (1u << XF_MOSI), (1u << XF_SCK) | (1u << XF_MOSI) | (1u << XF_MISO));
  pio_gpio_init(xfPio, XF_MOSI); pio_gpio_init(xfPio, XF_SCK); pio_gpio_init(xfPio, XF_MISO);
  gpio_pull_down(XF_MISO);                             // bez ukladu czyta 0 -> "brak"
  xfPio->input_sync_bypass |= 1u << XF_MISO;           // odczyt DO bez 2 taktow synchronizatora - szybsze predkosci SPI
  pio_sm_init(xfPio, xfSm, xfOff, &c);
  pio_sm_set_enabled(xfPio, xfSm, true);
  return true;
}
// Wyslanie n bajtow (tx = nullptr: 0xFF) z jednoczesnym odbiorem (rx = nullptr: odrzucony)
static void xfXfer(const uint8_t* tx, uint8_t* rx, size_t n) {
  io_rw_8* txf = (io_rw_8*)&xfPio->txf[xfSm]; io_rw_8* rxf = (io_rw_8*)&xfPio->rxf[xfSm];
  size_t tr = n, rr = n; uint32_t t0 = time_us_32();
  while (tr || rr) {
    if (tr && !pio_sm_is_tx_fifo_full(xfPio, xfSm)) { *txf = tx ? *tx++ : 0xFF; tr--; t0 = time_us_32(); }
    if (rr && !pio_sm_is_rx_fifo_empty(xfPio, xfSm)) { uint8_t b = *rxf; if (rx) *rx++ = b; rr--; t0 = time_us_32(); }
    if (time_us_32() - t0 > 20000) {                  // nic sie nie rusza 20 ms: PIO od nowa, blad odczytu zamiast zawieszenia
      pio_sm_set_enabled(xfPio, xfSm, false); pio_sm_clear_fifos(xfPio, xfSm); pio_sm_restart(xfPio, xfSm);
      pio_sm_exec(xfPio, xfSm, pio_encode_jmp(xfOff)); pio_sm_set_enabled(xfPio, xfSm, true);
      if (rx) memset(rx, 0xFF, rr);
      return;
    }
  }
}
static inline void xfCsL() { gpio_put(XF_CS, 0); }
static inline void xfCsH() { gpio_put(XF_CS, 1); }
static void xfCmd(uint8_t c) { xfCsL(); xfXfer(&c, nullptr, 1); xfCsH(); }
static void xfCmdAdr(uint8_t c, uint32_t a) {
  uint8_t h[4] = { c, (uint8_t)(a >> 16), (uint8_t)(a >> 8), (uint8_t)a }; xfXfer(h, nullptr, 4);
}
static bool xfCzekaj(uint32_t ms) {                    // czeka, az uklad skonczy zapis/kasowanie (bit BUSY)
  uint32_t t0 = millis();
  for (;;) {
    uint8_t q[2] = { 0x05, 0xFF }, o[2]; xfCsL(); xfXfer(q, o, 2); xfCsH();
    if (!(o[1] & 1)) return true;
    if (millis() - t0 > ms) return false;
    delayMicroseconds(50);
  }
}
static bool xfCzytaj(uint32_t a, void* buf, size_t n) {
  xfCsL(); xfCmdAdr(0x03, a); xfXfer(nullptr, (uint8_t*)buf, n); xfCsH(); return true;
}
static bool xfPisz(uint32_t a, const void* buf, size_t n) {   // zapis stronami po 256 B
  const uint8_t* p = (const uint8_t*)buf;
  while (n) {
    size_t k = 256 - (a & 255); if (k > n) k = n;
    xfCmd(0x06);                                       // WREN
    xfCsL(); xfCmdAdr(0x02, a); xfXfer(p, nullptr, k); xfCsH();
    if (!xfCzekaj(20)) return false;
    a += k; p += k; n -= k;
  }
  return true;
}
static bool xfKasuj(uint32_t a) {                      // sektor 4 KB
  xfCmd(0x06); xfCsL(); xfCmdAdr(0x20, a); xfCsH(); return xfCzekaj(1000);
}
// od 0.84: w czasie przegladu ukladu (spis miejsca) watchdog karmiony z odczytu - przeglad duzego/wolnego ukladu moze trwac
// dluzej niz 8 s. Tylko w oknie przegladu i najwyzej 30 s: zapetlony system plikow nie zablokuje watchdoga na zawsze.
// od 0.85: takze przy kazdej innej operacji na ukladzie z rdzenia 0 (zapis i usuwanie logow, rotacja) - LittleFS przy prawie
// pelnym ukladzie sam przeglada go, szukajac wolnych blokow. Ciagla praca ukladu karmi watchdoga najwyzej 30 s (przerwa > 1 s = od nowa).
static int xfLRead(const struct lfs_config*, lfs_block_t b, lfs_off_t o, void* buf, lfs_size_t n) {
  if (get_core_num() == 0) {
    static uint32_t k = 0, pocz = 0, ost = 0; uint32_t t = millis();
    if (t - ost > 1000) pocz = t;
    ost = t;
    bool okno = xfKarmDo && (int32_t)(xfKarmDo - t) > 0;
    if ((okno || t - pocz < 30000UL) && t - k > 200) { k = t; rp2040.wdt_reset(); }
  }
  return xfCzytaj(b * XF_BLOK + o, buf, n) ? 0 : LFS_ERR_IO;
}
static int xfLProg(const struct lfs_config*, lfs_block_t b, lfs_off_t o, const void* buf, lfs_size_t n) { return xfPisz(b * XF_BLOK + o, buf, n) ? 0 : LFS_ERR_IO; }
static int xfLErase(const struct lfs_config*, lfs_block_t b) { return xfKasuj(b * XF_BLOK) ? 0 : LFS_ERR_IO; }
static int xfLSync(const struct lfs_config*) { return 0; }

static bool xfPinyWolne() { return cfg.rstPin < XF_MISO || cfg.rstPin > XF_MOSI; }   // pin resetu wezla nie moze byc na GP4-7
static void xfPinyZwolnij() {
  xfPioStop();
  gpio_disable_pulls(XF_MISO); for (int p = XF_MISO; p <= XF_MOSI; p++) { gpio_init(p); gpio_set_dir(p, GPIO_IN); }
}
static void xfCzytajId() {
  uint8_t q[4] = { 0x9F, 0xFF, 0xFF, 0xFF }, o[4];
  xfCsL(); xfXfer(q, o, 4); xfCsH();                   // JEDEC ID
  for (int i = 0; i < 3; i++) xfId[i] = o[i + 1];
}
static bool xfIdOk() { return !(xfId[0] == 0x00 || xfId[0] == 0xFF || xfId[2] < 0x11 || xfId[2] > 0x20); }
void xfWykryj() {
  nlPrzelacz(false);                                   // logi wezla na flash wewnetrzny na czas wykrywania
  if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
  xfOk = false; xfRozm = 0; xfNazwa[0] = 0; xfStan = 0; pkgNaXf = false;
  if (!xfPinyWolne()) { logf("[PICO] #P024 %d\n", cfg.rstPin); return; }
  XfLock _l;                                           // PIO nie moze byc ruszane, gdy drugi rdzen czyta z ukladu
  gpio_init(XF_CS); gpio_set_dir(XF_CS, GPIO_OUT); gpio_put(XF_CS, 1);
  if (!xfPioStart()) { logText("[PICO] #P025\n"); xfPinyZwolnij(); return; }
  delayMicroseconds(50);
  xfCmd(0x66); xfCmd(0x99); delayMicroseconds(100);   // reset ukladu
  xfCmd(0xAB); delayMicroseconds(50);                  // wybudzenie z uspienia
  xfCzytajId();
  uint8_t m = xfId[0], t = xfId[1], c = xfId[2];
  if (!xfIdOk() && cfg.xfSpi > 4) {                    // za szybko dla tego polaczenia? sprawdz wolniej (10, potem 4 MHz)
    int stary = cfg.xfSpi; uint8_t zle[3] = { m, t, c };
    for (int v : { 20, 10, 4 }) {
      if (v >= stary) continue;
      xfZegarMHz(v); xfCzytajId();
      if (xfIdOk()) {
        cfg.xfSpi = v; saveSettings();
        logf("[PICO] #P026 %d|%02X|%02X|%02X|%d\n",
             stary, zle[0], zle[1], zle[2], v);
        break;
      }
    }
    if (!xfIdOk()) xfZegarMHz(cfg.xfSpi);
    m = xfId[0]; t = xfId[1]; c = xfId[2];
  }
  if (!xfIdOk()) {
    logf("[PICO] #P027 %02X|%02X|%02X\n", m, t, c);
    xfPinyZwolnij();
    return;
  }
  uint32_t r = 1UL << c;                               // pojemnosc w bajtach (np. 0x18 = 16 MB)
  if (r > 16UL * 1024 * 1024) r = 16UL * 1024 * 1024;  // wieksze uklady: uzywane pierwsze 16 MB (adresowanie 3-bajtowe)
  const char* prod = m == 0xEF ? "Winbond" : m == 0xC8 ? "GigaDevice" : m == 0xC2 ? "Macronix" : m == 0x20 ? "XMC/Micron" :
                     m == 0x9D ? "ISSI" : m == 0x1F ? "Adesto" : m == 0x0B ? "XTX" : m == 0x5E ? "Zbit" : m == 0x85 ? "Puya" : m == 0x68 ? "Boya" : "nieznany";
  uint32_t mbit = (1UL << c) / 131072UL;
  if (m == 0xEF) snprintf(xfNazwa, sizeof(xfNazwa), "Winbond W25Q%lu", (unsigned long)mbit);
  else if (m == 0xC8) snprintf(xfNazwa, sizeof(xfNazwa), "GigaDevice GD25Q%lu", (unsigned long)mbit);
  else snprintf(xfNazwa, sizeof(xfNazwa), "%s %lu Mbit", prod, (unsigned long)mbit);
  xfRozm = r; xfOk = true;
  logf("[PICO] #P028 %s|%lu|%02X|%02X|%02X|%d\n", xfNazwa, (unsigned long)((1UL << c) >> 20), m, t, c, cfg.xfSpi);
}

static int xfMontuj() {
  XfLock _l;
  memset(&xfLc, 0, sizeof(xfLc));
  xfLc.read = xfLRead; xfLc.prog = xfLProg; xfLc.erase = xfLErase; xfLc.sync = xfLSync;
  xfLc.read_size = 16; xfLc.prog_size = 256; xfLc.block_size = XF_BLOK; xfLc.block_count = xfRozm / XF_BLOK;
  xfLc.block_cycles = 500; xfLc.cache_size = 256; xfLc.lookahead_size = lfs_min((lfs_size_t)sizeof(xfLa), (lfs_size_t)(((xfRozm / XF_BLOK + 63) / 64) * 8));
  xfLc.read_buffer = xfRb; xfLc.prog_buffer = xfPb; xfLc.lookahead_buffer = xfLa;
  return lfs_mount(&xfLfs, &xfLc);
}
static bool xfFormatuj() {
  XfLock _l;
  if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
  if (lfs_format(&xfLfs, &xfLc) != 0) return false;
  return xfMontuj() == 0;
}
// System plikow na W25Q jako zwykly obiekt FS (File/Dir jak LittleFS) - logi wezla, pozniej pakiety. Tylko rdzen 0.
class XfFile : public fs::FileImpl {
  lfs_file_t f; struct lfs_file_config fc; uint8_t buf[256]; bool otw = false; char nm[48];
public:
  bool otworz(const char* p, int fl) {
    XfLock _l;
    memset(&fc, 0, sizeof(fc)); fc.buffer = buf; strncpy(nm, p, sizeof(nm) - 1); nm[sizeof(nm) - 1] = 0;
    otw = lfs_file_opencfg(&xfLfs, &f, p, fl, &fc) >= 0; return otw;
  }
  ~XfFile() override { XfLock _l; close(); }
  size_t write(const uint8_t* b, size_t n) override { XfLock _l; if (!otw || !xfLfsOn) return 0; lfs_ssize_t r = lfs_file_write(&xfLfs, &f, b, n); return r < 0 ? 0 : (size_t)r; }
  int read(uint8_t* b, size_t n) override { XfLock _l; if (!otw || !xfLfsOn) return -1; lfs_ssize_t r = lfs_file_read(&xfLfs, &f, b, n); return r < 0 ? -1 : (int)r; }
  void flush() override { XfLock _l; if (otw && xfLfsOn) lfs_file_sync(&xfLfs, &f); }
  bool seek(uint32_t pos, fs::SeekMode m) override {
    XfLock _l;
    if (!otw) return false;
    int w = m == fs::SeekSet ? LFS_SEEK_SET : m == fs::SeekCur ? LFS_SEEK_CUR : LFS_SEEK_END;
    return lfs_file_seek(&xfLfs, &f, (lfs_soff_t)pos, w) >= 0;
  }
  size_t position() const override { XfLock _l; return otw ? (size_t)lfs_file_tell(&xfLfs, (lfs_file_t*)&f) : 0; }
  size_t size() const override { XfLock _l; return otw ? (size_t)lfs_file_size(&xfLfs, (lfs_file_t*)&f) : 0; }
  bool truncate(uint32_t s) override { XfLock _l; return otw && lfs_file_truncate(&xfLfs, &f, s) >= 0; }
  void close() override { XfLock _l; if (otw) { if (xfLfsOn) lfs_file_close(&xfLfs, &f); otw = false; } }
  const char* name() const override { XfLock _l; const char* s = strrchr(nm, '/'); return s ? s + 1 : nm; }
  const char* fullName() const override { XfLock _l; return nm; }
  bool isFile() const override { XfLock _l; return otw; }
  bool isDirectory() const override { XfLock _l; return false; }
};
static fs::FileImplPtr xfOtworzPlik(const char* p, fs::OpenMode om, fs::AccessMode am) {
  if (!xfLfsOn || !p) return nullptr;
  int fl = (am & fs::AM_WRITE) ? ((am & fs::AM_READ) ? LFS_O_RDWR : LFS_O_WRONLY) : LFS_O_RDONLY;
  if (om & fs::OM_CREATE) fl |= LFS_O_CREAT;
  if (om & fs::OM_TRUNCATE) fl |= LFS_O_TRUNC;
  if (om & fs::OM_APPEND) fl |= LFS_O_APPEND;
  auto f = std::make_shared<XfFile>();
  if (!f->otworz(p, fl)) return nullptr;
  return f;
}
class XfDir : public fs::DirImpl {
  lfs_dir_t d; struct lfs_info inf; bool otw = false, ma = false; char sc[40];
public:
  bool otworz(const char* p) { XfLock _l; strncpy(sc, p, sizeof(sc) - 1); sc[sizeof(sc) - 1] = 0; otw = lfs_dir_open(&xfLfs, &d, p) >= 0; return otw; }
  ~XfDir() override { XfLock _l; if (otw && xfLfsOn) lfs_dir_close(&xfLfs, &d); }
  fs::FileImplPtr openFile(fs::OpenMode om, fs::AccessMode am) override {
    if (!ma) return nullptr; char p[96]; snprintf(p, sizeof(p), "%s/%s", strcmp(sc, "/") ? sc : "", inf.name); return xfOtworzPlik(p, om, am);
  }
  const char* fileName() override { XfLock _l; return ma ? inf.name : ""; }
  size_t fileSize() override { XfLock _l; return ma ? inf.size : 0; }
  bool isFile() const override { XfLock _l; return ma && inf.type == LFS_TYPE_REG; }
  bool isDirectory() const override { XfLock _l; return ma && inf.type == LFS_TYPE_DIR; }
  bool next() override {
    XfLock _l;
    if (!otw || !xfLfsOn) return false;
    for (;;) {
      if (lfs_dir_read(&xfLfs, &d, &inf) <= 0) { ma = false; return false; }
      if (strcmp(inf.name, ".") && strcmp(inf.name, "..")) { ma = true; return true; }
    }
  }
  bool rewind() override { XfLock _l; ma = false; return otw && lfs_dir_rewind(&xfLfs, &d) >= 0; }
};
class XfFSImpl : public fs::FSImpl {
public:
  bool setConfig(const fs::FSConfig&) override { XfLock _l; return true; }
  bool begin() override { XfLock _l; return xfLfsOn; }
  void end() override {}
  bool format() override { XfLock _l; bool ok = xfFormatuj(); if (ok) xfLfsOn = true; return ok; }
  bool info(fs::FSInfo& i) override {
    XfLock _l;
    if (!xfLfsOn) return false;
    lfs_ssize_t u = lfs_fs_size(&xfLfs);
    i.totalBytes = xfRozm; i.usedBytes = u > 0 ? (size_t)u * XF_BLOK : 0; i.blockSize = XF_BLOK; i.pageSize = 256; i.maxOpenFiles = 4; i.maxPathLength = 48;
    return true;
  }
  fs::FileImplPtr open(const char* p, fs::OpenMode om, fs::AccessMode am) override { XfLock _l; return xfOtworzPlik(p, om, am); }
  bool exists(const char* p) override { XfLock _l; struct lfs_info inf; return xfLfsOn && lfs_stat(&xfLfs, p, &inf) >= 0; }
  fs::DirImplPtr openDir(const char* p) override {
    if (!xfLfsOn) return nullptr;
    auto d = std::make_shared<XfDir>(); if (!d->otworz(p && *p ? p : "/")) return nullptr; return d;
  }
  bool rename(const char* a, const char* b) override { XfLock _l; return xfLfsOn && lfs_rename(&xfLfs, a, b) >= 0; }
  bool remove(const char* p) override { XfLock _l; return xfLfsOn && lfs_remove(&xfLfs, p) >= 0; }
  bool mkdir(const char* p) override { XfLock _l; if (!xfLfsOn) return false; int r = lfs_mkdir(&xfLfs, p); return r >= 0 || r == LFS_ERR_EXIST; }
  bool rmdir(const char* p) override { XfLock _l; return remove(p); }
  bool stat(const char*, fs::FSStat*) override { XfLock _l; return false; }
};
FS XfFS = FS(FSImplPtr(new XfFSImpl()));
// Test zapisu i odczytu na systemie plikow: 8 KB wzoru, odczyt i porownanie, usuniecie pliku
static bool xfTestRW() {
  XfLock _l;
  static const char* P = "/xftest.bin";
  struct lfs_file_config fc; memset(&fc, 0, sizeof(fc)); fc.buffer = xfFb;
  lfs_file_t f; uint8_t b[256]; uint32_t ziarno = micros() | 1;
  if (lfs_file_opencfg(&xfLfs, &f, P, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC, &fc) < 0) return false;
  bool ok = true; uint32_t z = ziarno;
  for (int k = 0; k < 32 && ok; k++) { for (int i = 0; i < 256; i++) { z = z * 1103515245u + 12345u; b[i] = z >> 24; } ok = lfs_file_write(&xfLfs, &f, b, 256) == 256; }
  if (lfs_file_close(&xfLfs, &f) < 0) ok = false;
  if (ok && lfs_file_opencfg(&xfLfs, &f, P, LFS_O_RDONLY, &fc) >= 0) {
    z = ziarno;
    for (int k = 0; k < 32 && ok; k++) {
      if (lfs_file_read(&xfLfs, &f, b, 256) != 256) { ok = false; break; }
      for (int i = 0; i < 256; i++) { z = z * 1103515245u + 12345u; if (b[i] != (uint8_t)(z >> 24)) { ok = false; break; } }
    }
    lfs_file_close(&xfLfs, &f);
  } else ok = false;
  lfs_remove(&xfLfs, P);
  return ok;
}
// Uruchomienie systemu plikow na ukladzie: montowanie (nie da sie -> formatowanie), test; blad -> formatowanie i drugi test;
// dalej blad -> uklad wylaczony (xfStan 3) do test-zew-flash. Zwraca opis do zdarzen / strony / skryptu.
String xfUruchom(const char* skad) {
  if (!xfOk) { xfStan = 0; return "brak ukladu na GP4-GP7"; }
  if (xfRozm < XF_MIN) { xfStan = 4; return String(xfNazwa) + ": za maly (min. 1 MB) - nieuzywany"; }
  if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
  String opis; uint32_t t0 = millis();
  bool ok = xfMontuj() == 0, sformat = false;
  if (ok) { xfLfsOn = true; ok = xfTestRW(); if (!ok) { lfs_unmount(&xfLfs); xfLfsOn = false; } }
  if (!ok && cfg.xfSpi > 4) {                          // blad przy duzej predkosci: zanim cokolwiek skasujemy - proba na 4 MHz
    xfZegarMHz(4);
    if (xfMontuj() == 0) { xfLfsOn = true; ok = xfTestRW(); if (!ok) { lfs_unmount(&xfLfs); xfLfsOn = false; } }
    if (ok) { opis += String("przy SPI ") + cfg.xfSpi + " MHz bledy - ustawiono 4 MHz; "; cfg.xfSpi = 4; saveSettings(); }
    else xfZegarMHz(cfg.xfSpi);
  }
  if (ok) { lfs_unmount(&xfLfs); xfLfsOn = false; }   // dalej jak dotad: montowanie i test
  ok = xfMontuj() == 0;
  if (!ok) { opis += "brak systemu plikow - formatowanie; "; ok = xfFormatuj(); sformat = true; }
  if (ok) { xfLfsOn = true; ok = xfTestRW(); }
  if (!ok && !sformat) {
    opis += "blad testu - formatowanie; ";
    ok = xfFormatuj(); if (ok) { xfLfsOn = true; ok = xfTestRW(); }
  }
  if (ok && (sformat || opis.length())) {               // po formatowaniu: odmontowanie, ponowne montowanie i test (zamiast restartu)
    lfs_unmount(&xfLfs); xfLfsOn = false;
    ok = xfMontuj() == 0; if (ok) { xfLfsOn = true; ok = xfTestRW(); }
    opis += ok ? "ponowne montowanie OK; " : "ponowne montowanie - blad; ";
  }
  if (!ok) {
    if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
    xfStan = 3; opis += "USZKODZONY - wylaczony (sprawdz polaczenia, potem test-zew-flash)";
  } else { xfStan = 1; opis += "test zapisu/odczytu OK - wlaczony"; }
  nlPrzelacz(xfStan == 1); pkgUstalGdzie();
  logf("[PICO] Zewnetrzny flash (%s): %s %lu MB: %s (%lu ms)\n", skad, xfNazwa, (unsigned long)(xfRozm >> 20), opis.c_str(), (unsigned long)(millis() - t0));
  return String(xfNazwa) + " " + String(xfRozm >> 20) + " MB: " + opis;
}
// od 1.02.n: wylaczony uklad czyszczony programowo (format LittleFS - nowy, pusty spis; bez kasowania calego ukladu),
// zeby po ponownym wlaczeniu nie wracaly stare pakiety i logi. Przy starcie Pico z wylaczonym ukladem - tylko gdy nie jest pusty.
static void xfCzysc(const char* skad) {
  if (xfRozm < XF_MIN) return;
  bool mont = xfLfsOn || xfMontuj() == 0; xfLfsOn = mont;
  size_t kopN = 0; const bool kopWl = mont && wspWez(WSP_KOPIA);   // od 1.03.a: kopia ustawien wezla przechodzi na flash wewnetrzny
  if (kopWl) { XfLock _l; lfs_file_t f;
    if (lfs_file_open(&xfLfs, &f, "/kopia.bin", LFS_O_RDONLY) == 0) { lfs_ssize_t r = lfs_file_read(&xfLfs, &f, chunkBuf, CHUNK_MAX); if (r > 0) kopN = r; lfs_file_close(&xfLfs, &f); } }
  uint16_t pk = 0, nl = 0, inne = 0;
  if (mont) {
    lfs_dir_t d; struct lfs_info i;
    { XfLock _l;
      if (lfs_dir_open(&xfLfs, &d, "/") == 0) {
        while (lfs_dir_read(&xfLfs, &d, &i) > 0) {
          if (!strcmp(i.name, ".") || !strcmp(i.name, "..")) continue;
          if (!strcmp(i.name, "nl")) continue;
          size_t ln = strlen(i.name);
          if (ln > 4 && !strcmp(i.name + ln - 4, ".pkg")) pk++; else if (!strstr(i.name, "fw") && !strstr(i.name, "pkg")) inne++;
        }
        lfs_dir_close(&xfLfs, &d);
      }
      if (lfs_dir_open(&xfLfs, &d, "/nl") == 0) {
        while (lfs_dir_read(&xfLfs, &d, &i) > 0) if (i.type == LFS_TYPE_REG) nl++;
        lfs_dir_close(&xfLfs, &d);
      }
    }
    if (!pk && !nl && !inne) { lfs_unmount(&xfLfs); xfLfsOn = false; if (kopWl) wspOddaj(WSP_KOPIA); return; }   // pusty - nic do roboty
  }
  uint32_t t0 = millis();
  bool ok = xfFormatuj();
  if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
  LittleFS.remove(CFGX2_KEY);                          // klucz konfiguracji drugiego pakietu (pakiet byl na ukladzie)
  if (!LittleFS.exists(PKG_PATH)) LittleFS.remove(CFGX_KEY_PATH);
  if (kopN) { File k = LittleFS.open("/kopia.bin", "w"); bool kz = k && k.write(chunkBuf, kopN) == kopN; if (k) k.close();
              if (!kz) LittleFS.remove("/kopia.bin"); memset(chunkBuf, 0, kopN);
              logText(kz ? "[PICO] Kopia ustawien wezla przeniesiona z zewnetrznego flasha na wewnetrzny\n" : "[PICO] Kopia ustawien wezla: przeniesienie nieudane - nowa powstanie po 10 min\n"); }
  if (kopWl) wspOddaj(WSP_KOPIA);
  if (ok) logf("[PICO] Zewnetrzny flash (%s): wyczyszczony programowo - format, usunieto pakiety: %u, kawalki logow wezla: %u, inne pliki: %u (%lu ms)\n",
               skad, pk, nl, inne, (unsigned long)(millis() - t0));
  else logf("[PICO] Zewnetrzny flash (%s): czyszczenie programowe nieudane (format) - stare dane moga wrocic po wlaczeniu\n", skad);
}
// Start Pico i zmiana ustawienia ZEW_FLASH
void xfUstaw(const char* skad) {
  if (!xfOk) return;
  if (!cfg.zewFlash) {
    bool bylAkt = xfStan == 1;
    if (xfStan != 2) logf("[PICO] Zewnetrzny flash: wylaczony w ustawieniach (%s)\n", skad);
    nlPrzelacz(false);                                 // najnowsze logi z ukladu na flash wewnetrzny (uklad jeszcze zamontowany)
    xfStan = 2; pkgUstalGdzie();
    if (bylAkt || !strcmp(skad, "start")) xfCzysc(skad);
    else if (xfLfsOn) { lfs_unmount(&xfLfs); xfLfsOn = false; }
    return;
  }
  if (xfStan != 1) xfUruchom(skad);
}
// test-zew-flash (strona, skrypt): wykrycie od nowa, test; wynik OK wlacza uklad (ZEW_FLASH = AUTO)
String xfTestReczny() {
  xfAwaryjnie = false;
  xfWykryj();
  if (!xfOk) return "Zewnetrzny flash: brak ukladu na GP4-GP7 (sprawdz polaczenia: DO-GP4, CS-GP5, CLK-GP6, DI-GP7, 3V3, GND)";
  String w = xfUruchom("test-zew-flash");
  if (xfStan == 1 && !cfg.zewFlash) { cfg.zewFlash = true; saveSettings(); w += " (ustawienie: AUTO)"; }
  return "Zewnetrzny flash: " + w;
}
// od 0.77: przeglad zajetosci ukladu (kilka sekund przy pelnym ukladzie) w tle co 2 min, nie przy zapytaniu strony
static uint32_t xfUz = 0, xfUzMs = 0;
static uint32_t nlWolneSzac();
static void xfUzService() {
  if (xfStan != 1) return;
  if (nlFs == &XfFS && nlKalOk) { uint32_t w = nlWolneSzac(); xfUz = xfRozm > w ? xfRozm - w : 0; xfUzMs = millis() | 1; return; }   // od 0.84: ze spisu
  if (fwState == 1 || upActive || (xfUzMs && millis() - xfUzMs < 120000UL)) return;
  XfLock _l; lfs_ssize_t u = lfs_fs_size(&xfLfs); xfUz = u > 0 ? (uint32_t)u * XF_BLOK : 0; xfUzMs = millis() | 1;
}
String xfTxt() {
  if (xfAwaryjnie) return "zew. flash: WYLACZONY AWARYJNIE (3 restarty z watchdoga po starcie) - wlacza test-zew-flash";
  if (!xfOk) return "zew. flash: brak";
  String s = String("zew. flash: ") + xfNazwa + " " + String(xfRozm >> 20) + " MB, ";
  if (xfStan == 1) return s + "aktywny (zajete " + (xfUzMs ? String(xfUz >> 10) : String("?")) + " z " + String(xfRozm >> 10) + " KB)";
  return s + (xfStan == 2 ? "wylaczony w ustawieniach" : xfStan == 3 ? "USZKODZONY - wylaczony (test-zew-flash)" : xfStan == 4 ? "za maly (min. 1 MB)" : "nieuruchomiony");
}
// ---- Posrednik MQTT (od 0.55): MQTT Client Proxy ze standardowego firmware Meshtastic.
// Wezel (MQTT wlaczone + proxy_to_client_enabled) oddaje wiadomosci MQTT przez API -> Pico publikuje u brokera (rdzen 0),
// wiadomosci z subskrypcji (kanaly z downlink) Pico oddaje wezlowi przez API (rdzen 1). Wlasny prosty klient MQTT 3.1.1, QoS 0.
// ---- Dostep do internetu (od 0.59). Bez sprawdzania, dopoki wszystko dziala. Gdy usluga internetowa (MQTT, mail,
// pobieranie z internetu) ma blad: jeden test nazwy z ustawienia INTERNET_TEST (DNS sieci + polaczenie TCP 443).
// Test nie odpowiada -> brak internetu: MQTT, mail i pobieranie wstrzymane, ponowne testy po 1, 2, 5, potem co 10 min.
// Test odpowiada -> internet jest, nie dziala tylko ta usluga (ma wlasne coraz rzadsze proby). Kroki krotkie, watchdog karmiony.
static bool netBrak = false; static uint32_t netBrakOd = 0, netNastMs = 0, netOstTestMs = 0; static uint8_t netKrok = 0;
static String netTestOpis;
bool netDostep() { return !netBrak || !cfg.netTest.length(); }
static bool netTestTeraz() {
  if (!(staActive || ethUp())) return false;
  IPAddress ip; rp2040.wdt_reset(); crumb0(C0_SIEC);
  bool ok = WiFi.hostByName(cfg.netTest.c_str(), ip, 2000);           // DNS sieci (router / dostawca), najwyzej 2 s
  rp2040.wdt_reset();
  if (ok) { WiFiClient c; c.setTimeout(1500); ok = c.connect(ip, 443); c.stop(); }   // router potrafi podac adres z pamieci bez internetu
  rp2040.wdt_reset(); netOstTestMs = millis() | 1;
  netTestOpis = ok ? cfg.netTest + " odpowiada (" + ip.toString() + ")" : cfg.netTest + " nie odpowiada";
  return ok;
}
// Wywolanie przez usluge po bledzie polaczenia. true = internet jest (blad tylko tej uslugi).
bool netProblem(const char* usluga) {
  if (!cfg.netTest.length()) return true;                                   // sprawdzanie wylaczone - jak dotad
  if (netBrak) return false;
  if (netOstTestMs && millis() - netOstTestMs < 30000UL) return true;        // test przed chwila wypadl dobrze
  if (netTestTeraz()) { LOG_RZADKO("[SIEC] %s: blad polaczenia, ale internet jest (%s) - tylko ta usluga ponowi pozniej\n", usluga, netTestOpis.c_str()); return true; }
  netBrak = true; netBrakOd = millis() | 1; netKrok = 0; netNastMs = millis() + 60000UL;
  logf("[SIEC] Brak internetu (%s, po bledzie: %s) - MQTT, mail i pobieranie wstrzymane, sprawdzam ponownie za 1 min\n", netTestOpis.c_str(), usluga);
  return false;
}
static void mqWznow();
static void mailWznow();
void internetService() {                               // rdzen 0: tylko gdy stwierdzono brak internetu
  if (!netBrak) return;
  if (!cfg.netTest.length()) { netBrak = false; return; }
  if ((int32_t)(millis() - netNastMs) < 0) return;
  if (netTestTeraz()) {
    uint32_t min = (millis() - netBrakOd) / 60000UL;
    netBrak = false;
    logf("[SIEC] Internet wrocil po %lu min (%s) - uslugi wznowione\n", (unsigned long)min, netTestOpis.c_str());
    mqWznow(); mailWznow();
    if (!timeFromNtp()) NTP.begin("ntp.task.gda.pl", "pool.ntp.org");    // czas z NTP w tle
    return;
  }
  static const uint32_t K[] = { 60000UL, 120000UL, 300000UL, 600000UL };
  if (netKrok < 3) netKrok++;
  netNastMs = millis() + K[netKrok];
}
String netTxt() {
  if (!netBrak) return "";
  return String(" | internet: BRAK od ") + (millis() - netBrakOd) / 60000UL + " min (MQTT/mail/pobieranie wstrzymane)";
}
static WiFiClient mqPlain; static WiFiClientSecure mqTls; static Client* mqCl = nullptr;
static bool mqPol = false; static uint32_t mqProbaMs = 0, mqOdstep = 0, mqOdbMs = 0, mqPingMs = 0, mqUzSeq = 0;
static uint8_t mqRx[600]; static uint16_t mqRxN = 0; static uint32_t mqPomin = 0;
static String mqBlad, mqHost, mqTematy; static uint16_t mqPort = 0;
static void mqWznow() { mqProbaMs = 0; mqOdstep = 0; }   // internet wrocil - proba od razu
static const char* mqPreset(int p) {
  static const char* const N[] = { "LongFast", "LongSlow", "VLongSlow", "MediumSlow", "MediumFast", "ShortSlow", "ShortFast", "LongMod", "ShortTurbo", "LongTurbo" };
  return p >= 0 && p < 10 ? N[p] : "Custom";
}
static bool mqLaczBezpiecznie(Client* c, const String& host, uint16_t port) {   // DNS i polaczenie w krotkich krokach - watchdog (8 s) karmiony
  IPAddress ip; rp2040.wdt_reset(); crumb0(C0_MQTT_DNS);
  if (!ip.fromString(host) && !WiFi.hostByName(host.c_str(), ip, 4000)) { crumb0(C0_PRACA); return false; }   // nazwa -> adres (najwyzej 4 s)
  rp2040.wdt_reset(); crumb0(C0_MQTT_TCP);
  bool ok = c->connect(host.c_str(), port);                  // nazwa juz w pamieci DNS (TLS potrzebuje nazwy - SNI)
  rp2040.wdt_reset(); crumb0(C0_PRACA); return ok;
}
static size_t mqStr(uint8_t* b, const char* t) { size_t n = strlen(t); b[0] = n >> 8; b[1] = n & 0xFF; memcpy(b + 2, t, n); return n + 2; }
static size_t mqDl(uint8_t* b, uint32_t n) { size_t i = 0; do { uint8_t x = n & 0x7F; n >>= 7; b[i++] = x | (n ? 0x80 : 0); } while (n); return i; }
static bool mqWyslij(uint8_t typ, const uint8_t* d, size_t n) {
  uint8_t h[5]; h[0] = typ; size_t k = 1 + mqDl(h + 1, n);
  return mqCl && mqCl->write(h, k) == k && (!n || mqCl->write(d, n) == n);
}
static void mqRozlacz(const String& why) {
  if (mqCl) { if (mqPol) { static const uint8_t dc[2] = { 0xE0, 0x00 }; mqCl->write(dc, 2); } mqCl->stop(); }
  if (mqPol) LOG_RZADKO("[MQTT] Rozlaczono z %s (%s)\n", mqHost.c_str(), why.c_str());
  mqPol = false; mqCl = nullptr; mqRxN = 0; mqPomin = 0; mqBlad = why;
}
static void mqOdebrany(uint8_t h, const uint8_t* b, size_t n) {     // pelny pakiet od brokera
  uint8_t typ = h >> 4;
  if (typ != 3 || n < 2) return;                                   // tylko PUBLISH (PINGRESP/SUBACK - tylko znak zycia)
  size_t tl = (b[0] << 8) | b[1]; if (2 + tl > n) return;
  size_t o = 2 + tl; uint8_t qos = (h >> 1) & 3;
  if (qos) { if (o + 2 > n) return; uint8_t pa[2] = { b[o], b[o + 1] }; o += 2; if (qos == 1) mqWyslij(0x40, pa, 2); }
  mutex_enter_blocking(&mqMtx); mqDodaj(mqDn, mqDnN, (const char*)b + 2, tl, b + o, n - o, h & 1); mutex_exit(&mqMtx);
  mqWDol++;
}
static bool mqPolacz(const MqUst& u) {
  String a = u.adres[0] ? String(u.adres) : String("mqtt.meshtastic.org");
  int c = a.lastIndexOf(':'); mqPort = u.tls ? 8883 : 1883;
  if (c > 0) { mqPort = a.substring(c + 1).toInt(); a = a.substring(0, c); }
  mqHost = a;
  const char* user = u.adres[0] ? u.user : "meshdev"; const char* pass = u.adres[0] ? u.haslo : "large4cats";   // domyslny broker Meshtastic
  if (u.tls) { mqTls.setInsecure(); mqTls.setTimeout(5000); mqCl = &mqTls; } else { mqPlain.setTimeout(4000); mqCl = &mqPlain; }
  LOG_RZADKO("[MQTT] Lacze z %s:%u%s\n", mqHost.c_str(), mqPort, u.tls ? " (TLS)" : "");
  if (!mqLaczBezpiecznie(mqCl, mqHost, mqPort)) { mqCl = nullptr; mqBlad = "brak polaczenia z serwerem (DNS albo port)"; return false; }
  uint8_t b[256]; size_t n = 0; char id[24];
  snprintf(id, sizeof(id), "!%08lx", (unsigned long)apiNodeNum);   // jak wezel: identyfikator !xxxxxxxx
  n += mqStr(b + n, "MQTT"); b[n++] = 4;
  b[n++] = 0x02 | (user[0] ? 0x80 : 0) | (pass[0] ? 0x40 : 0); b[n++] = 0; b[n++] = 60;   // czysta sesja, keepalive 60 s
  n += mqStr(b + n, id); if (user[0]) n += mqStr(b + n, user); if (pass[0]) n += mqStr(b + n, pass);
  if (!mqWyslij(0x10, b, n)) { mqCl->stop(); mqCl = nullptr; mqBlad = "blad wysylania"; return false; }
  uint32_t t0 = millis(); uint8_t ack[4]; size_t k = 0; crumb0(C0_MQTT_CONNACK);
  while (k < 4 && millis() - t0 < 8000) { int x = mqCl->read(); if (x >= 0) ack[k++] = x; else { delay(5); rp2040.wdt_reset(); } }
  crumb0(C0_PRACA);
  if (k < 4 || ack[0] != 0x20) { mqCl->stop(); mqCl = nullptr; mqBlad = "broker nie odpowiada"; return false; }
  if (ack[3]) { mqCl->stop(); mqCl = nullptr;
    mqBlad = ack[3] == 4 || ack[3] == 5 ? "broker odrzucil uzytkownika/haslo" : "broker odrzucil polaczenie (kod " + String(ack[3]) + ")"; return false; }
  // subskrypcje: kanaly z downlink + PKI (jak firmware wezla); bez downlinku - tylko PKI
  String root = u.root[0] ? String(u.root) : String("msh"), tem[10]; int nt = 0;
  mutex_enter_blocking(&mqMtx);
  for (int i = 0; i < 8 && nt < 8 && cfg.mqttDown; i++) if (chDown[i] == 1) {   // downlink tylko gdy wlaczony w Pico
    String nm = chNazwa[i][0] ? String(chNazwa[i]) : String(loraUsePreset == 0 ? "Custom" : mqPreset(loraPreset));
    tem[nt++] = root + "/2/e/" + nm + "/+";
  }
  mutex_exit(&mqMtx);
  if (nt) tem[nt++] = root + "/2/e/PKI/+";              // PKI tylko przy kanale z downlinkiem (jak firmware wezla) - inaczej caly ruch PKI kraju szedlby do wezla
  n = 0; b[n++] = 0; b[n++] = 1; mqTematy = "";
  for (int i = 0; i < nt; i++) { if (n + tem[i].length() + 3 > sizeof(b)) break; n += mqStr(b + n, tem[i].c_str()); b[n++] = 0;
                                 mqTematy += (i ? ", " : "") + tem[i]; }
  if (nt) mqWyslij(0x82, b, n); else mqTematy = cfg.mqttDown ? "brak (w wezle zaden kanal nie ma downlinku - tylko wysylka do brokera)" : "brak (downlink wylaczony w Pico - tylko wysylka do brokera)";
  mqPol = true; mqOdbMs = mqPingMs = millis(); mqBlad = "";
  LOG_RZADKO("[MQTT] Polaczono z %s:%u, subskrypcje: %s\n", mqHost.c_str(), mqPort, mqTematy.c_str());
  return true;
}
void mqttService() {                                  // rdzen 0
  if (!cfg.mqttProxy) { if (mqPol || mqCl) mqRozlacz("posrednik wylaczony"); mqBlad = ""; return; }
  if (!(staActive || ethUp())) { if (mqPol) mqRozlacz("brak sieci"); return; }
  MqUst u; uint32_t sq; mutex_enter_blocking(&mqMtx); u = mqWez; sq = mqWezSeq; mutex_exit(&mqMtx);
  if (!sq) { mqBlad = "czekam na ustawienia MQTT wezla"; return; }
  if (!u.en || !u.proxy) { if (mqPol) mqRozlacz("w wezle wylaczone"); mqBlad = !u.en ? "w wezle wylaczone MQTT" : "w wezle wylaczone proxy_to_client"; return; }
  static bool ostDown = cfg.mqttDown;
  if (ostDown != cfg.mqttDown) { ostDown = cfg.mqttDown; if (mqPol) { mqRozlacz("zmiana opcji downlink"); mqProbaMs = 0; mqOdstep = 0; } }
  if (mqPol && sq != mqUzSeq && !brActive) { mqRozlacz("zmiana ustawien wezla"); mqProbaMs = 0; mqOdstep = 0; }   // zmiana w trakcie 4403 - po sesji
  if (!mqPol) {
    if (brActive) return;                               // sesja 4403: bez laczenia (blokuje rdzen 0 = przekazywanie danych klientowi)
    if (!netDostep()) { mqBlad = "brak internetu"; return; }   // czeka na powrot internetu (internetService)
    if (mqProbaMs && millis() - mqProbaMs < mqOdstep) return;
    mqProbaMs = millis() | 1; mqUzSeq = sq;
    if (!mqPolacz(u) && !netProblem("MQTT")) { mqBlad = "brak internetu"; return; }
    if (!mqPol) { mqOdstep = mqOdstep ? min(mqOdstep * 2, 300000UL) : 15000UL;
                        LOG_RZADKO("[MQTT] %s:%u - %s, ponowna proba za %lu s\n", mqHost.c_str(), mqPort, mqBlad.c_str(), mqOdstep / 1000); return; }
    mqOdstep = 0;
  }
  if (!mqCl->connected()) { mqRozlacz("serwer zamknal polaczenie"); return; }
  int av = mqCl->available();                       // odbior
  if (av > 0) {
    if (mqPomin) { uint8_t t[64]; while (mqPomin && mqCl->available() > 0) { int r = mqCl->read(t, min((uint32_t)sizeof(t), mqPomin)); if (r <= 0) break; mqPomin -= r; } }
    else { int r = mqCl->read(mqRx + mqRxN, sizeof(mqRx) - mqRxN); if (r > 0) mqRxN += r; }
    mqOdbMs = millis();
    while (mqRxN >= 2) {
      uint32_t dl = 0, mn = 1; size_t i = 1; bool ok = false;
      while (i < mqRxN && i <= 4) { dl += (mqRx[i] & 0x7F) * mn; mn <<= 7; if (!(mqRx[i++] & 0x80)) { ok = true; break; } }
      if (!ok) break;
      if (i + dl > sizeof(mqRx)) { mqPomin = i + dl - mqRxN; mqRxN = 0; break; }   // za duzy - pomijamy
      if (mqRxN < i + dl) break;
      mqOdebrany(mqRx[0], mqRx + i, dl);
      memmove(mqRx, mqRx + i + dl, mqRxN - i - dl); mqRxN -= i + dl;
    }
  }
  for (int k = 0; k < 6; k++) {                     // wysylka wiadomosci od wezla
    MqMsg m; bool jest = false;
    mutex_enter_blocking(&mqMtx); if (mqUpN) { m = mqUp[0]; memmove(mqUp, mqUp + 1, (mqUpN - 1) * sizeof(MqMsg)); mqUpN--; jest = true; } mutex_exit(&mqMtx);
    if (!jest) break;
    static uint8_t b[sizeof(m.topic) + sizeof(m.d) + 2]; size_t n = mqStr(b, m.topic); memcpy(b + n, m.d, m.len); n += m.len;
    if (!mqWyslij(0x30 | (m.ret ? 1 : 0), b, n)) { mqRozlacz("blad wysylania"); return; }
    mqWGore++;
  }
  if (millis() - mqPingMs > 30000UL) { mqWyslij(0xC0, nullptr, 0); mqPingMs = millis(); }   // PINGREQ co 30 s zawsze - odpowiedz (PINGRESP) to znak zycia brokera
  if (millis() - mqOdbMs > 90000UL) mqRozlacz("broker nie odpowiada (90 s)");
}
String mqttTxt() {
  if (!cfg.mqttProxy) return "";
  if (mqPol) return " | MQTT: " + mqHost + " polaczony (do brokera " + String(mqWGore) + ", do wezla " + String(mqWDol) +
                    (mqUtrac ? ", utracone " + String(mqUtrac) : String("")) + ")";
  return " | MQTT: " + (mqBlad.length() ? mqBlad : String("laczenie")) + (mqOdstep && mqProbaMs ? ", proba za " + String((mqOdstep - min(mqOdstep, millis() - mqProbaMs)) / 1000) + " s" : String(""));
}
// ---- Od 1.06: ruch pakietow wezla do brokera MQTT w sieci rpc (NAS): linie logu wezla bez smieci (temat .../rx) i liczniki (.../stat).
// Osobne polaczenie (nie posrednik MQTT wezla). Bez TLS, broker w LAN/VPN. Uzytkownik/haslo opcjonalnie (decyzja rpc 22.12: haslo zapisane jak haslo maila,
// nigdy pokazywane ani logowane; zalecany osobny uzytkownik brokera z prawem tylko publikacji mesh/#).
// Twarda blokada w kodzie, niezalezna od filtra: linie z kluczami/PSK/haslami nie wychodza, tresc wiadomosci (msg=...) jest wycinana.
// Pico niczego nie rozbiera - parsowanie na NAS. Znacznik czasu = chwila odczytu linii z bufora przez rdzen 0 (ms, czas NTP).
static const char RUCH_FILTR_DOM[] = "enqueue for send;Completed sending;Forwarding to phone;Routing sniffing;Delivering;handleReceived;"
  "Use AES;Expand short PSK;Use channel;Packet RX:;Sort took;Battery;Heap;MemAudit;Map report;"
  "WiFi;Wi-Fi;Screen;Opening /prefs;Save /prefs;WarmStore;Rehydrated;Node status update";
static WiFiClient ruchCl; static bool ruchPol = false; static String ruchBlad, ruchTemat;
static uint32_t ruchPos = 0, ruchProbaMs = 0, ruchOdstep = 0, ruchPingMs = 0, ruchStatMs = 0, ruchLinie = 0, ruchUtrac = 0, ruchZabl = 0;
static bool ruchPisz(const uint8_t* d, size_t n) { return ruchCl.write(d, n) == n; }
static bool ruchPub(const String& tem, const char* d, size_t n) {   // PUBLISH QoS 0
  size_t tl = tem.length(); uint8_t h[6]; h[0] = 0x30; size_t k = 1 + mqDl(h + 1, 2 + tl + n);
  uint8_t tlb[2] = { (uint8_t)(tl >> 8), (uint8_t)tl };
  return ruchPisz(h, k) && ruchPisz(tlb, 2) && ruchPisz((const uint8_t*)tem.c_str(), tl) && (!n || ruchPisz((const uint8_t*)d, n));
}
static void ruchRozlacz(const char* why) {
  if (ruchPol) { static const uint8_t dc[2] = { 0xE0, 0 }; ruchCl.write(dc, 2); LOG_RZADKO("[MQTT] Ruch: rozlaczono z brokerem (%s)\n", why); }
  ruchCl.stop(); ruchPol = false; ruchBlad = why;
}
static bool ruchZawiera(const char* s, const char* z, bool wlk) {   // wlk: bez rozrozniania wielkosci liter
  size_t n = strlen(z); if (!n) return false;
  for (; *s; s++) if (wlk ? !strncasecmp(s, z, n) : !strncmp(s, z, n)) return true;
  return false;
}
static bool ruchBlokada(const char* l) {             // twarda blokada (filtr w ustawieniach jej nie wylacza)
  static const char* const Z[] = { "aes key", "psk", "public key", "private key", "privkey", "admin key", "passkey", "password", "haslo" };
  for (auto z : Z) if (ruchZawiera(l, z, true)) return true;
  return false;
}
static bool ruchOdrzuc(const char* l) {              // lista pomijanych linii (fragmenty po ";"); "-" = nic nie pomijaj
  const char* f = cfg.ruchFiltr.length() ? cfg.ruchFiltr.c_str() : RUCH_FILTR_DOM;
  if (f[0] == '-' && !f[1]) return false;
  char frag[64];
  while (*f) { const char* e = strchr(f, ';'); size_t n = e ? (size_t)(e - f) : strlen(f);
    if (n && n < sizeof(frag)) { memcpy(frag, f, n); frag[n] = 0; if (ruchZawiera(l, frag, false)) return true; }
    if (!e) break; f = e + 1; }
  return false;
}
static size_t ruchCzytaj(char* out, size_t max) {   // nowe bajty bufora logu od ruchPos (utracone liczone, gdy bufor zdazyl sie nadpisac)
  mutex_enter_blocking(&logMtx);
  uint32_t total = logTotal, avail = logWrapped ? LOG_SIZE : logHead, n = total - ruchPos;
  if (n > avail) { ruchUtrac += n - avail; ruchPos = total - avail; n = avail; }
  if (n > max) n = max;
  size_t start = (logHead + LOG_SIZE - (total - ruchPos)) % LOG_SIZE;
  for (size_t i = 0; i < n; i++) out[i] = logBuf[(start + i) % LOG_SIZE];
  mutex_exit(&logMtx);
  ruchPos += n; return n;
}
static bool ruchLinia(char* l, size_t n) {           // false = blad zapisu do brokera
  while (n && (l[n - 1] == '\r' || l[n - 1] == ' ')) l[--n] = 0;
  if (n < 8 || !strchr("DIWETC", l[0]) || !memchr(l, '|', 8)) return true;   // tylko linie logu wezla (nie wpisy Pico)
  if (ruchBlokada(l)) { ruchZabl++; return true; }
  if (ruchOdrzuc(l)) return true;
  char* m = strstr(l, "msg="); if (m) { m[4] = 0; n = (size_t)(m + 4 - l); }   // tresc wiadomosci tekstowej - nigdy
  char b[640]; int k;
  if (timeFromNtp()) { struct timeval tv; gettimeofday(&tv, nullptr); k = snprintf(b, sizeof(b), "%lu%03lu ", (unsigned long)tv.tv_sec, (unsigned long)(tv.tv_usec / 1000)); }
  else k = snprintf(b, sizeof(b), "u%lu ", (unsigned long)millis());
  size_t c = n < sizeof(b) - k ? n : sizeof(b) - k; memcpy(b + k, l, c);
  if (!ruchPub(ruchTemat + "rx", b, k + c)) return false;
  ruchLinie++; return true;
}
void ruchService() {                                  // rdzen 0
  if (!cfg.ruchMq || !cfg.ruchBroker.length()) { if (ruchPol) ruchRozlacz("wylaczone"); ruchBlad = ""; return; }
  if (!(staActive || ethUp())) { if (ruchPol) ruchRozlacz("brak sieci"); return; }
  if (!ruchPol) {
    if (brActive) return;                             // sesja 4403: bez laczenia (blokowaloby rdzen 0)
    if (ruchProbaMs && millis() - ruchProbaMs < ruchOdstep) return;
    ruchProbaMs = millis() | 1;
    String h = cfg.ruchBroker; uint16_t port = 1883; int c = h.lastIndexOf(':');
    if (c > 0) { port = h.substring(c + 1).toInt(); h = h.substring(0, c); }
    ruchCl.setTimeout(1500);
    if (!mqLaczBezpiecznie(&ruchCl, h, port)) ruchBlad = "brak polaczenia z brokerem " + cfg.ruchBroker;
    else {
      uint8_t b[220], hd[5], ack[4]; size_t n = 0, a = 0; char id[32];
      bool us = cfg.ruchUser.length() > 0, hs = us && cfg.ruchHaslo.length() > 0;   // od 1.06: logowanie do brokera (haslo jak przy mailu - tylko w ustawieniach, nigdy w logach)
      snprintf(id, sizeof(id), "pico-%s", cfg.picoId.length() ? cfg.picoId.c_str() : "ruch");
      n += mqStr(b + n, "MQTT"); b[n++] = 4; b[n++] = 0x02 | (us ? 0x80 : 0) | (hs ? 0x40 : 0); b[n++] = 0x01; b[n++] = 0x2C; n += mqStr(b + n, id);   // czysta sesja, keepalive 300 s (od 1.06.b: dlugie pobranie logu blokuje rdzen 0 > 90 s)
      if (us) n += mqStr(b + n, cfg.ruchUser.c_str()); if (hs) n += mqStr(b + n, cfg.ruchHaslo.c_str());
      hd[0] = 0x10; size_t k = 1 + mqDl(hd + 1, n);
      if (ruchPisz(hd, k) && ruchPisz(b, n)) { uint32_t t0 = millis();
        while (a < 4 && millis() - t0 < 4000) { int x = ruchCl.read(); if (x >= 0) ack[a++] = x; else { delay(5); rp2040.wdt_reset(); } } }
      if (a == 4 && ack[0] == 0x20 && !ack[3]) {
        ruchPol = true; ruchBlad = ""; ruchOdstep = 0; ruchPingMs = ruchStatMs = millis();
        mutex_enter_blocking(&logMtx); ruchPos = logTotal; mutex_exit(&logMtx);   // od teraz (bez zaleglego bufora)
        logf("[MQTT] Ruch: polaczono z brokerem %s - tematy %s/<ID wezla>/rx, stat, pkt, wezly\n", cfg.ruchBroker.c_str(), cfg.ruchKorzen.c_str());
        return;
      }
      ruchCl.stop(); ruchBlad = (a == 4 && ack[0] == 0x20) ? (ack[3] == 4 || ack[3] == 5 ? String("broker odrzucil uzytkownika/haslo") : "broker odrzucil polaczenie (kod " + String(ack[3]) + ")") : String("broker nie odpowiada");
    }
    ruchOdstep = ruchOdstep ? min(ruchOdstep * 2, 300000UL) : 15000UL;
    LOG_RZADKO("[MQTT] Ruch: %s - ponowna proba za %lu s\n", ruchBlad.c_str(), ruchOdstep / 1000);
    return;
  }
  if (!ruchCl.connected()) { ruchRozlacz("broker zamknal polaczenie"); return; }
  while (ruchCl.available() > 0) ruchCl.read();      // PINGRESP i inne - nieistotne
  if (!apiNodeNum) {                                  // ID wezla jeszcze nieznane (przed API) - linie czekaja w buforze logu, tylko PINGREQ
    if (millis() - ruchPingMs >= 30000UL) { static const uint8_t pr0[2] = { 0xC0, 0 }; if (!ruchPisz(pr0, 2)) ruchRozlacz("blad zapisu do brokera"); ruchPingMs = millis(); }
    return; }
  { char tm[40]; snprintf(tm, sizeof(tm), "%s/!%08lx/", cfg.ruchKorzen.length() ? cfg.ruchKorzen.c_str() : "meshlog", (unsigned long)apiNodeNum); ruchTemat = tm; }   // temat wg wezla, nie Pico; korzen z ustawien (domyslnie meshlog)
  for (int k = 0; k < 8; k++) {                       // pakiety z API: kolejka rdzenia 1
    static uint8_t pk[1000]; static char hx[2040]; char typ; size_t n = 0;
    mutex_enter_blocking(&ruchQMtx);
    if (ruchQw - ruchQr >= 3) { typ = (char)ruchQ[ruchQr % sizeof(ruchQ)]; n = ruchQ[(ruchQr + 1) % sizeof(ruchQ)] | (ruchQ[(ruchQr + 2) % sizeof(ruchQ)] << 8);
      for (size_t i = 0; i < n; i++) pk[i] = ruchQ[(ruchQr + 3 + i) % sizeof(ruchQ)];
      ruchQr += 3 + n; }
    mutex_exit(&ruchQMtx);
    if (!n) break;
    int h; if (timeFromNtp()) { struct timeval tv; gettimeofday(&tv, nullptr); h = snprintf(hx, sizeof(hx), "%lu%03lu ", (unsigned long)tv.tv_sec, (unsigned long)(tv.tv_usec / 1000)); }
    else h = snprintf(hx, sizeof(hx), "u%lu ", (unsigned long)millis());
    static const char HX[] = "0123456789abcdef";
    for (size_t i = 0; i < n && h + 2 < (int)sizeof(hx); i++) { hx[h++] = HX[pk[i] >> 4]; hx[h++] = HX[pk[i] & 15]; }
    if (!ruchPub(ruchTemat + (typ == 'N' ? "wezly" : "pkt"), hx, h)) { ruchRozlacz("blad zapisu do brokera"); return; }
    ruchPingMs = millis();
  }
  static char lin[700], wej[1024]; static size_t nL = 0;
  size_t ile = ruchCzytaj(wej, sizeof(wej));
  for (size_t i = 0; i < ile; i++) {
    char ch = wej[i];
    if (ch == '\n') { lin[nL] = 0; size_t d = nL; nL = 0; if (!ruchLinia(lin, d)) { ruchRozlacz("blad zapisu do brokera"); return; } }
    else if (nL < sizeof(lin) - 1) lin[nL++] = ch;
  }
  uint32_t t = millis();
  if (ile) ruchPingMs = t;
  if (t - ruchStatMs >= 300000UL) { ruchStatMs = t;     // co 5 min: LocalStats wezla i liczniki Pico
    char s[420];
    int k = snprintf(s, sizeof(s), "{\"pico\":\"%s\",\"czas\":%lu,\"lst_wiek_s\":%lu,\"uptime\":%lu,\"tx\":%lu,\"rx\":%lu,\"dupe\":%lu,\"relay\":%lu,\"relay_anul\":%lu,"
      "\"online\":%lu,\"chutil_x100\":%ld,\"airtx_x100\":%ld,\"pico_tx\":%lu,\"linie\":%lu,\"utracone_B\":%lu,\"zablokowane\":%lu,\"pkt_utracone\":%lu}", cfg.nazwa.c_str(),
      timeFromNtp() ? (unsigned long)time(nullptr) : 0UL, lst.ms ? (unsigned long)((t - lst.ms) / 1000) : 0UL, (unsigned long)lst.up,
      (unsigned long)lst.tx, (unsigned long)lst.rx, (unsigned long)lst.dupe, (unsigned long)lst.relay, (unsigned long)lst.relayAnul,
      (unsigned long)lst.online, (long)(lst.chUtil * 100), (long)(lst.airTx * 100), (unsigned long)picoTxIle,
      (unsigned long)ruchLinie, (unsigned long)ruchUtrac, (unsigned long)ruchZabl, (unsigned long)ruchQutr);
    if (!ruchPub(ruchTemat + "stat", s, k)) { ruchRozlacz("blad zapisu do brokera"); return; }
    ruchPingMs = t; }
  if (t - ruchPingMs >= 30000UL) { static const uint8_t pr[2] = { 0xC0, 0 }; if (!ruchPisz(pr, 2)) { ruchRozlacz("blad zapisu do brokera"); return; } ruchPingMs = t; }
}
String ruchTxt() {
  if (!cfg.ruchMq) return "";
  if (ruchPol) return " | ruch MQTT: " + cfg.ruchBroker + " (linie " + String(ruchLinie) + (ruchUtrac ? ", utracone " + String(ruchUtrac) + " B" : String("")) + ")";
  return " | ruch MQTT: " + (ruchBlad.length() ? ruchBlad : String("laczenie"));
}
// Od 1.06: natywny mDNS z lwIP (zamiast LEAmDNS): nazwa.local na kazdym interfejsie z adresem - Wi-Fi STA, AP i Ethernet.
// Wywolania mdns_resp_* ida przez opakowania rdzenia (blokada lwIP). Zanik interfejsu: lwIP sam zdejmuje go z mDNS.
static struct netif* mdnsNet[3] = { nullptr, nullptr, nullptr };
void mdnsService() {
  static uint32_t tik = 0; static bool init = false; static String nazwa;
  if (millis() - tik < 2000) return; tik = millis();
  if (!init) { mdns_resp_init(); init = true; nazwa = cfg.nazwa; }
  if (nazwa != cfg.nazwa) { for (auto& m : mdnsNet) if (m) { mdns_resp_remove_netif(m); m = nullptr; } nazwa = cfg.nazwa; }   // zmiana nazwy Pico
  for (auto& m : mdnsNet) if (m) {                     // interfejs zniknal albo stracil adres
    bool jest = false;
    for (struct netif* n = netif_list; n; n = n->next) if (n == m && netif_is_up(n) && netif_is_link_up(n) && !ip4_addr_isany_val(*netif_ip4_addr(n))) jest = true;
    if (!jest) { mdns_resp_remove_netif(m); m = nullptr; }
  }
  for (struct netif* n = netif_list; n; n = n->next) {
    if ((n->name[0] == 'l' && n->name[1] == 'o') || !netif_is_up(n) || !netif_is_link_up(n) || ip4_addr_isany_val(*netif_ip4_addr(n))) continue;
    bool juz = false; for (auto m : mdnsNet) if (m == n) juz = true;
    if (juz) continue;
    for (auto& m : mdnsNet) if (!m) {
      if (mdns_resp_add_netif(n, nazwa.c_str()) == ERR_OK) {
        mdns_resp_add_service(n, nazwa.c_str(), "_http", DNSSD_PROTO_TCP, 80, nullptr, nullptr);
        m = n; logf("[PICO] mDNS: http://%s.local (interfejs %c%c, %s)\n", nazwa.c_str(), n->name[0], n->name[1], ip4addr_ntoa(netif_ip4_addr(n)));
      }
      break;
    }
  }
}
void mqDolService() {                                // rdzen 1: wiadomosci z brokera do wezla (ToRadio.mqttClientProxyMessage)
  if (!mqDnN || !heltecMounted || fwState == 1 || brActive || cdcIdx == 0xFF) return;
  if (!apiStala && !apiConnect()) { apiMode = false; return; }    // bez stalej sesji: krotkie polaczenie, cala kolejka naraz
  for (int k = 0; k < 6; k++) {
    static MqMsg m; bool jest = false;
    mutex_enter_blocking(&mqMtx); if (mqDnN) { m = mqDn[0]; memmove(mqDn, mqDn + 1, (mqDnN - 1) * sizeof(MqMsg)); mqDnN--; jest = true; } mutex_exit(&mqMtx);
    if (!jest) break;
    static uint8_t pm[520], fr[530]; size_t tl = strlen(m.topic), p = 0, t = 0;
    if (tl + m.len + 16 > 500) { mqUtrac++; continue; }            // ramka API max 512 B
    pm[p++] = 0x0A; p += putVar(pm + p, tl); memcpy(pm + p, m.topic, tl); p += tl;
    pm[p++] = 0x12; p += putVar(pm + p, m.len); memcpy(pm + p, m.d, m.len); p += m.len;
    if (m.ret) { pm[p++] = 0x20; pm[p++] = 1; }
    fr[0] = 0x94; fr[1] = 0xC3; t = 4; fr[t++] = 0x32; t += putVar(fr + t, p); memcpy(fr + t, pm, p); t += p;
    fr[2] = (t - 4) >> 8; fr[3] = (t - 4) & 0xFF;
    usbWriteAll(fr, t);
  }
  if (!apiStala) { apiPump(500); apiMode = false; }
}
// ---- Modbus RTU (od 0.48): RS485 na UART0 - GP0 TX, GP1 RX, GP2 DE/RE (stan wysoki = nadawanie).
// Do 8 odczytow: nazwa;adres;funkcja(3/4);rejestr;typ;mnoznik;offset;pole;kanal;do_sieci(1/0). Odpytywanie bez blokowania petli,
// wartosci na stronie, LoRa MODBUS, termostat (zrodlo 3) i telemetria srodowiskowa Meshtastic (pola per kanal).
#define MB_DE 2
static const MbPole MB_POLA[] = { {"-",0,"",false}, {"temperature",1,"C",false}, {"relative_humidity",2,"%",false},
  {"barometric_pressure",3,"hPa",false}, {"gas_resistance",4,"MOhm",false}, {"voltage",5,"V",false}, {"current",6,"mA",false},
  {"iaq",7,"",true}, {"distance",8,"mm",false}, {"lux",9,"lx",false}, {"white_lux",10,"lx",false}, {"ir_lux",11,"lx",false},
  {"uv_lux",12,"lx",false}, {"wind_direction",13,"st",true}, {"wind_speed",14,"m/s",false}, {"weight",15,"kg",false},
  {"wind_gust",16,"m/s",false}, {"wind_lull",17,"m/s",false}, {"radiation",18,"uR/h",false}, {"rainfall_1h",19,"mm",false},
  {"rainfall_24h",20,"mm",false}, {"soil_moisture",21,"%",true}, {"soil_temperature",22,"C",false} };
static const char* const MB_TYPY[] = { "u16", "s16", "u32", "s32", "f32", "u32r", "s32r", "f32r" };
static MbDef mbDef[8];
static float mbVal[8]; static uint32_t mbMs[8]; static uint16_t mbBledy[8]; static bool mbZgl[8];
static MbTx mbTx[4];                                 // telemetria do wyslania przez API (rdzen 1)
static bool mbParsujJeden(const String& s, MbDef& d, String* err) {
  memset(&d, 0, sizeof(d));
  if (!s.length()) return true;
  String f[10]; int n = 0, p = 0;                     // 10. pole (opcjonalne): 1 = wysylac do sieci, 0 = nie
  while (n < 10) { int k = s.indexOf(';', p); f[n++] = k < 0 ? s.substring(p) : s.substring(p, k); if (k < 0) break; p = k + 1; }
  if (n < 9) { if (err) *err = "za malo pol (nazwa;adres;funkcja;rejestr;typ;mnoznik;offset;pole;kanal)"; return false; }
  for (auto& x : f) x.trim();
  strlcpy(d.nazwa, f[0].c_str(), sizeof(d.nazwa));
  long a = f[1].toInt(), fn = f[2].toInt(), r = f[3].startsWith("0x") || f[3].startsWith("0X") ? strtol(f[3].c_str(), nullptr, 16) : f[3].toInt(), k = f[8].toInt();   // rejestr: liczba albo 0x..
  if (r >= 300001 && r <= 365536) { fn = 4; r -= 300001; } else if (r >= 400001 && r <= 465536) { fn = 3; r -= 400001; }   // zapis z dokumentacji
  else if (r >= 30001 && r <= 39999) { fn = 4; r -= 30001; } else if (r >= 40001 && r <= 49999) { fn = 3; r -= 40001; }
  int t = -1; for (int i = 0; i < 8; i++) if (f[4] == MB_TYPY[i]) t = i;
  int pl = -1; for (int i = 0; i < (int)(sizeof(MB_POLA) / sizeof(MB_POLA[0])); i++) if (f[7] == MB_POLA[i].n) pl = i;
  f[5].replace(",", "."); f[6].replace(",", ".");
  if (!d.nazwa[0]) { if (err) *err = "brak nazwy"; return false; }
  if (a < 1 || a > 247) { if (err) *err = "adres 1-247"; return false; }
  if (fn != 3 && fn != 4) { if (err) *err = "funkcja 3 albo 4"; return false; }
  if (r < 0 || r > 65535 || !f[3].length()) { if (err) *err = "rejestr 0-65535"; return false; }
  if (t < 0) { if (err) *err = "typ u16/s16/u32/s32/f32 (+r)"; return false; }
  if (pl < 0) { if (err) *err = "nieznane pole Meshtastic"; return false; }
  if (k < 0 || k > 7) { if (err) *err = "kanal 0-7"; return false; }
  d.adr = a; d.fn = fn; d.reg = r; d.typ = t; d.pole = pl; d.kan = k;
  d.mn = f[5].length() ? f[5].toFloat() : 1; d.off = f[6].toFloat(); d.ok = true; d.lora = !(n >= 10 && f[9] == "0");
  return true;
}
bool mbSprawdz(const Settings& n, String& err) {     // walidacja przy zapisie ustawien
  for (int i = 0; i < 8; i++) {
    MbDef d; String e;
    if (n.mb[i].length() > 90) { err = "Modbus odczyt " + String(i + 1) + ": za dlugi"; return false; }
    if (!mbParsujJeden(n.mb[i], d, &e)) { err = "Modbus odczyt " + String(i + 1) + ": " + e; return false; }
  }
  return true;
}
String mbUstTxt() { String s; for (int i = 0; i < 8; i++) s += "\nmb" + String(i + 1) + "=" + cfg.mb[i]; return s; }
static uint16_t mbCrc(const uint8_t* b, int n) {
  uint16_t c = 0xFFFF;
  for (int i = 0; i < n; i++) { c ^= b[i]; for (int j = 0; j < 8; j++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1; }
  return c;
}
static bool mbSwiezy(int i) { return mbMs[i] && millis() - mbMs[i] < (uint32_t)cfg.mbOdpyt * 3000UL + 5000; }
String mbTxt() {                                     // stan dla strony i LoRa
  if (!cfg.mbOn) return "modbus wylaczony";
  String s = "modbus:"; bool jest = false;
  for (int i = 0; i < 8; i++) {
    if (!mbDef[i].ok) continue;
    jest = true;
    s += String(" ") + mbDef[i].nazwa + " " + (mbSwiezy(i) ? String(mbVal[i], 1) + MB_POLA[mbDef[i].pole].jedn : String("BLAD")) + ",";
  }
  if (!jest) return "modbus: brak odczytow w ustawieniach";
  s.remove(s.length() - 1);
  return s;
}
static void mbTelemetria() {                         // co cfg.mbWysyl min: pola per kanal -> Telemetry.environment_metrics
  for (int ch = 0; ch < 8; ch++) {
    uint8_t env[120]; size_t e = 0; String opis;
    for (int i = 0; i < 8; i++) {
      const MbDef& d = mbDef[i];
      if (!d.ok || !d.lora || !d.pole || d.kan != ch || !mbSwiezy(i) || e > sizeof(env) - 8) continue;
      const MbPole& p = MB_POLA[d.pole];
      if (p.uint) { e += putVar(env + e, (uint32_t)p.nr << 3); e += putVar(env + e, mbVal[i] < 0 ? 0 : (uint32_t)lroundf(mbVal[i])); }
      else { e += putVar(env + e, ((uint32_t)p.nr << 3) | 5); float v = mbVal[i]; memcpy(env + e, &v, 4); e += 4; }
      opis += String(" ") + p.n + "=" + String(mbVal[i], 2);
    }
    if (!e) continue;
    MbTx* t = nullptr; for (auto& x : mbTx) if (!x.czeka) { t = &x; break; }
    if (!t) { logText("[MODBUS] Kolejka telemetrii pelna - pomijam\n"); return; }
    size_t n = 0;
    if (timeFromNtp()) { t->buf[n++] = 0x0D; uint32_t tt = (uint32_t)time(nullptr); memcpy(t->buf + n, &tt, 4); n += 4; }   // time (fixed32)
    t->buf[n++] = 0x1A; n += putVar(t->buf + n, e); memcpy(t->buf + n, env, e); n += e;                                  // environment_metrics
    t->ch = ch; t->len = n; t->czeka = true;
    logf("[MODBUS] Telemetria na kanal %d:%s\n", ch, opis.c_str());
  }
}
void modbusService() {                               // rdzen 0, bez blokowania
  static bool init = false; static int baud = 0; static uint8_t idx = 0, stan = 0, oczek = 0, rxN = 0, rx[16];
  static uint32_t t0 = 0, cykl = 0, wysl = 0;
  if (!cfg.mbOn) { if (init) { Serial1.end(); pinMode(MB_DE, INPUT); init = false; logText("[MODBUS] Wylaczony - GP0-GP2 zwolnione\n"); } return; }
  if (!init || baud != cfg.mbBaud) {
    Serial1.setTX(0); Serial1.setRX(1); Serial1.begin(cfg.mbBaud);
    pinMode(MB_DE, OUTPUT); digitalWrite(MB_DE, LOW);
    init = true; baud = cfg.mbBaud; stan = 0; idx = 0; cykl = 0; wysl = millis();
    logf("[MODBUS] Wlaczony: %d bit/s 8N1, odpytywanie co %d s, do sieci co %d min\n", cfg.mbBaud, cfg.mbOdpyt, cfg.mbWysyl);
  }
  if (cfg.mbWysyl > 0 && millis() - wysl >= (uint32_t)cfg.mbWysyl * 60000UL) { wysl = millis(); mbTelemetria(); }
  if (stan == 0) {
    if (idx == 0) {
      if (cykl && millis() - cykl < (uint32_t)cfg.mbOdpyt * 1000UL) return;
      cykl = millis() | 1;
      for (int i = 0; i < 8; i++) mbParsujJeden(cfg.mb[i], mbDef[i], nullptr);   // ustawienia mogly sie zmienic
    }
    while (idx < 8 && !mbDef[idx].ok) idx++;
    if (idx >= 8) { idx = 0; return; }
    const MbDef& d = mbDef[idx];
    uint8_t cnt = d.typ >= 2 ? 2 : 1, q[8] = { d.adr, d.fn, (uint8_t)(d.reg >> 8), (uint8_t)d.reg, 0, cnt, 0, 0 };
    uint16_t c = mbCrc(q, 6); q[6] = c & 0xFF; q[7] = c >> 8;
    while (Serial1.available()) Serial1.read();
    digitalWrite(MB_DE, HIGH); Serial1.write(q, 8); Serial1.flush(); digitalWrite(MB_DE, LOW);
    oczek = 5 + cnt * 2; rxN = 0; t0 = millis(); stan = 1;
    return;
  }
  while (Serial1.available() && rxN < sizeof(rx)) rx[rxN++] = Serial1.read();
  const MbDef& d = mbDef[idx];
  bool wyj = rxN >= 5 && (rx[1] & 0x80);
  const char* blad = nullptr; char bb[40];
  if (rxN >= oczek || wyj) {
    uint8_t n = wyj ? 5 : oczek; uint16_t c = mbCrc(rx, n - 2);
    if (rx[n - 2] != (c & 0xFF) || rx[n - 1] != (c >> 8)) blad = "blad CRC (zaklocenia, predkosc, zly adres?)";
    else if (wyj) { snprintf(bb, sizeof(bb), "wyjatek Modbus %u (zly rejestr/funkcja?)", rx[2]); blad = bb; }
    else if (rx[0] != d.adr || rx[1] != d.fn || rx[2] != oczek - 5) blad = "odpowiedz nie pasuje do zapytania";
    else {
      const uint8_t* b = rx + 3; uint16_t w1 = (b[0] << 8) | b[1], w2 = (b[2] << 8) | b[3];
      float raw;
      if (d.typ == 0) raw = w1; else if (d.typ == 1) raw = (int16_t)w1;
      else {
        bool odw = d.typ >= 5; uint32_t u = odw ? ((uint32_t)w2 << 16) | w1 : ((uint32_t)w1 << 16) | w2;
        uint8_t t = odw ? d.typ - 3 : d.typ;      // 2 u32, 3 s32, 4 f32
        if (t == 2) raw = u; else if (t == 3) raw = (int32_t)u; else memcpy(&raw, &u, 4);
      }
      mbVal[idx] = raw * d.mn + d.off; mbMs[idx] = millis();
      if (mbZgl[idx]) { mbZgl[idx] = false; logf("[MODBUS] Odczyt %d (%s) znowu dziala: %.2f\n", idx + 1, d.nazwa, mbVal[idx]); }
    }
  } else if (millis() - t0 > 300) blad = rxN ? "niepelna odpowiedz" : "brak odpowiedzi (adres, A/B, zasilanie czujnika?)";
  else return;
  if (blad) {
    mbBledy[idx]++;
    if (!mbZgl[idx]) { mbZgl[idx] = true; logf("[MODBUS] Odczyt %d (%s, adres %u, rejestr %u): %s\n", idx + 1, d.nazwa, d.adr, d.reg, blad); }
  }
  stan = 0; idx++;
}
// Wyslanie danych na porcie (np. 67 = TELEMETRY_APP) przez API wezla - rdzen 1
bool apiSendData(int ch, uint8_t port, const uint8_t* pl, size_t len) {
  if (cdcIdx == 0xFF || fwState == 1 || len > 180) return false;
  if (!apiConnect()) { apiMode = false; return false; }
  uint8_t data[200], pkt[230], tr[240], fr[250];
  size_t d = 0; data[d++] = 0x08; data[d++] = port; data[d++] = 0x12; d += putVar(data + d, len); memcpy(data + d, pl, len); d += len;
  size_t p = 0; pkt[p++] = 0x15; put32(pkt + p, 0xFFFFFFFF); p += 4;
  pkt[p++] = 0x18; pkt[p++] = (uint8_t)ch;
  pkt[p++] = 0x22; p += putVar(pkt + p, d); memcpy(pkt + p, data, d); p += d;
  pkt[p++] = 0x35; put32(pkt + p, 0x60000000 | (millis() & 0x0FFFFFFF)); p += 4;
  pkt[p++] = 0x48; pkt[p++] = (uint8_t)constrain(cfg.hop, 0, 7);
  size_t t = 0; tr[t++] = 0x0A; t += putVar(tr + t, p); memcpy(tr + t, pkt, p); t += p;
  fr[0] = 0x94; fr[1] = 0xC3; fr[2] = t >> 8; fr[3] = t & 0xFF; memcpy(fr + 4, tr, t);
  bool ok = usbWriteAll(fr, t + 4); if (ok) picoTxIle++;   // od 1.06: odliczane w katarynce
  apiPump(1500); apiMode = false;
  return ok;
}
void mbTxService() {                                 // rdzen 1: telemetria Modbus do wezla
  for (auto& x : mbTx) {
    if (!x.czeka) continue;
    if (!heltecMounted || fwState == 1 || brActive) return;
    if (!apiSendData(x.ch, 67, x.buf, x.len)) logf("[MODBUS] Telemetria na kanal %d NIE wyslana - wezel nie odpowiada\n", x.ch);
    x.czeka = false;
    return;                                          // jedna na obieg petli
  }
}

// ---- Termostat (od 0.47): GP15 sterowany temperatura Pico albo czujnika wezla, histereza z dwoch progow.
// zalacz < wylacz -> grzanie (zalacz ponizej, wylacz powyzej); zalacz > wylacz -> chlodzenie (wentylator).
static bool termStan = false, termOdczytOk = false; static float termT = NAN; static uint32_t termZmMs = 0;
static void termWyjscie(bool zal) { digitalWrite(TERM_PIN, (zal != cfg.termNisko) ? HIGH : LOW); }
String termTxt() {
  if (!cfg.termZr) return "termostat wylaczony";
  bool grz = cfg.termZal < cfg.termWyl;
  char b[150];
  snprintf(b, sizeof(b), "termostat GP15 (%s): %s, %s %s, zal %s %.1f C, wyl %s %.1f C", grz ? "grzanie" : "chlodzenie", termStan ? "ZALACZONY" : "wylaczony",
           cfg.termZr == 1 ? "Pico" : cfg.termZr == 3 ? "Modbus" : "wezel", termOdczytOk ? (String(termT, 1) + " C").c_str() : "BRAK ODCZYTU",
           grz ? "<=" : ">=", cfg.termZal, grz ? ">=" : "<=", cfg.termWyl);
  return b;
}
void termService() {                                 // rdzen 0, co 5 s
  static uint32_t t = 0; static int prevZr = -1; static bool brakZgl = false;
  if (millis() - t < 5000) return; t = millis();
  if (cfg.termZr != prevZr) {                        // zmiana zrodla: pin przejmowany albo zwalniany
    if (!cfg.termZr) { termStan = false; if (prevZr > 0) { pinMode(TERM_PIN, INPUT); logText("[TERMO] Termostat wylaczony - GP15 zwolniony\n"); } }
    else { pinMode(TERM_PIN, OUTPUT); termStan = false; termWyjscie(false); termZmMs = 0; logf("[TERMO] Termostat wlaczony: %s\n", termTxt().c_str()); }
    prevZr = cfg.termZr; termT = NAN;
  }
  if (!cfg.termZr) return;
  float v = NAN; uint32_t wiek = 0;
  if (cfg.termZr == 1) v = analogReadTemp() + cfg.termPop;
  else if (cfg.termZr == 3) { int i = constrain(cfg.termMb, 1, 8) - 1; if (mbMs[i]) { v = mbVal[i]; wiek = millis() - mbMs[i]; } }
  else if (nodeTempMs) { v = nodeTemp; wiek = millis() - nodeTempMs; }
  termOdczytOk = !isnan(v) && wiek < (uint32_t)cfg.termBrakMin * 60000UL;
  if (termOdczytOk) termT = isnan(termT) || cfg.termZr != 1 ? v : termT * 0.8f + v * 0.2f;   // czujnik Pico wygladzony
  bool chce = termStan;
  if (!termOdczytOk) {
    chce = cfg.termBrakZal;
    if (!brakZgl) {
      brakZgl = true;
      const char* zr = cfg.termZr == 1 ? "Pico" : cfg.termZr == 3 ? "Modbus" : "wezel";
      if (isnan(v)) logf("[TERMO] Brak odczytu temperatury (%s) - jeszcze zadnego pomiaru - wyjscie %s (stan awaryjny)\n", zr, chce ? "zalaczone" : "wylaczone");
      else logf("[TERMO] Brak odczytu temperatury (%s) od ponad %d min - wyjscie %s (stan awaryjny)\n", zr, cfg.termBrakMin, chce ? "zalaczone" : "wylaczone");
    }
  } else {
    brakZgl = false;
    bool grz = cfg.termZal < cfg.termWyl;
    if (grz) { if (termT <= cfg.termZal) chce = true; else if (termT >= cfg.termWyl) chce = false; }
    else     { if (termT >= cfg.termZal) chce = true; else if (termT <= cfg.termWyl) chce = false; }
  }
  if (chce != termStan && (!termZmMs || millis() - termZmMs >= 60000UL)) {          // min. 1 min miedzy przelaczeniami
    termStan = chce; termWyjscie(chce); termZmMs = millis() | 1;
    logf("[TERMO] GP15 %s (temperatura %s)\n", chce ? "ZALACZONY" : "wylaczony", termOdczytOk ? (String(termT, 1) + " C").c_str() : "brak odczytu");
  }
  termWyjscie(termStan);                              // na wypadek zmiany "stan aktywny" w ustawieniach
}

// ---- Logi mailem (od 0.46): SMTP z TLS (port 465). Wysylka wszystkich logow: wezla (niewyslane kawalki .gz),
// zdarzen Pico i startow wezla - automatycznie, zanim najstarsze logi wezla zostana usuniete (rotacja), albo przyciskiem.
const char* MAIL_PATH = "/mail.txt";                 // nr=<pierwszy niewyslany kawalek>
static volatile bool mailTeraz = false;              // na zadanie: przycisk, skrypt --logi-mail, LoRa WYSLIJ_LOGI
static bool mailZLory = false;                       // wynik odeslac przez LoRa
static uint32_t mailProbaMs = 0, mailLoraMs = 0;
static void mailWznow() { mailProbaMs = 0; }
static uint32_t mailSzybB = 0;                       // od 0.97: predkosc ostatniego wiekszego maila (B/s) - do szacunku czasu
String mailSzacunek() {                              // komplet na zadanie: logi wezla (juz skompresowane) + zdarzenia Pico
  uint32_t kb = nlRozmiar() / 1024 + 40;
  String s = "ok. " + (kb >= 1024 ? String(kb / 1024.0f, 1) + " MB" : String((unsigned long)kb) + " KB");
  if (mailSzybB) { uint32_t t = (uint32_t)((uint64_t)kb * 1024 / mailSzybB) + 5;
    s += t >= 90 ? ", potrwa ok. " + String((unsigned long)((t + 30) / 60)) + " min" : ", potrwa ok. " + String((unsigned long)t) + " s"; }
  return s;
}
static const char* MAIL_GR = "PicoGranicaMIME0046";
static uint32_t mailPelnyT = 0, mailPelnyMs = 0;     // ostatni komplet: czas (NTP, s) albo millis (bez NTP)
static void mailZapiszStan();
static bool mailStanOk = false;                      // od 0.67: stan wysylki wczytany z miejsca logow (po starcie zew. flasha)
static FS& mailFs() { return nlFs == &LittleFS ? fsP(MAIL_PATH) : *nlFs; }   // logi na ukladzie: stan razem z nimi (przezywa aktualizacje Pico)
// od 0.97.q: bez zewnetrznego flasha stan na malym LittleFS (0.97.p mial blad: nlFs nigdy nie jest pusty, wiec stan trafial
// na duzy LittleFS formatowany przy aktualizacji Pico - raport dzienny/tygodniowy szedl po kazdej aktualizacji)
void mailWczytaj() {
  String s; { File f = mailFs().open(MAIL_PATH, "r"); if (f) { s = f.readString(); f.close(); } }
  if (!s.length()) s = readFileStr(MAIL_PATH);         // przejscie ze starszej wersji (stan na flashu wewnetrznym)
  String l = infoLine(s, "nr="), p = infoLine(s, "pelny=");
  mailNr = l.length() > 3 ? strtoul(l.c_str() + 3, nullptr, 10) : nlNext;   // brak stanu: bez ponownej wysylki starych logow
  if (mailNr > nlNext) { mailNr = nlFirst; mailZapiszStan(); }   // po aktualizacji Pico duzy FS sformatowany - numeracja kawalkow od nowa
  mailPelnyT = p.length() > 6 ? strtoul(p.c_str() + 6, nullptr, 10) : 0;
  for (int i = 0; i < 2; i++) { String q = infoLine(s, i ? "pobw=" : "pobs=");   // od 1.06: "od ostatniego pobrania" (brak = od najstarszego)
    pobrNr[i] = q.length() > 5 ? strtoul(q.c_str() + 5, nullptr, 10) : nlFirst; if (pobrNr[i] > nlNext) pobrNr[i] = nlFirst; }
}
static void mailZapiszStan() {
  if (!mailStanOk) return;                             // przed wczytaniem wlasciwego stanu (start) - nie nadpisywac
  File o = mailFs().open(MAIL_PATH, "w"); if (o) { o.printf("nr=%lu\npelny=%lu\npobs=%lu\npobw=%lu\n", (unsigned long)mailNr, (unsigned long)mailPelnyT, (unsigned long)pobrNr[0], (unsigned long)pobrNr[1]); o.close(); }
}
uint32_t miejsceNaPakiet(bool picoUpd) {           // wolne + to, co Pico usunie przed odbiorem (stary pakiet, logi wezla; starty wezla zostaja)
  if (!picoUpd && xfStan == 1) {                      // pakiet na zewnetrzny flash: wolne + stary pakiet na ukladzie + wszystkie logi wezla
    auto r = [](const char* fn) -> uint32_t { File f = XfFS.open(fn, "r"); uint32_t z = f ? f.size() : 0; if (f) f.close(); return z; };
    FSInfo fi; XfFS.info(fi);
    uint32_t s1 = metaInt(1, "pewny=") ? 0 : r(PKG_PATH) + r(PKG_INFO_PATH) + r(PKG_OK_PATH);   // pewny zostaje
    uint32_t s2 = slot2Jest() && !metaInt(2, "pewny=") ? r(S2P[0]) + r(S2P[1]) + r(S2P[2]) : 0;
    return (uint32_t)(fi.totalBytes - fi.usedBytes) + s1 + s2 + nlBytes;
  }
  auto rozm = [](const char* fn) -> uint32_t { File f = LittleFS.open(fn, "r"); uint32_t z = f ? f.size() : 0; if (f) f.close(); return z; };
  return fsWolne() + rozm(PKG_PATH) + rozm(PKG_INFO_PATH) + rozm(PKG_OK_PATH) + (nlFs == &LittleFS ? nlBytes : 0)
         + (picoUpd ? rozm(PICO_BIN) : 0);
}
void nlUsunWszystkie(const char* przed) {           // przed pakietem wezla / aktualizacja Pico; zapis na flash wraca sam po wgraniu
  if (nlFs != &LittleFS) return;                      // logi na zewnetrznym flashu zostaja (pakiet ma caly flash wewnetrzny)
  if (nlFirst >= nlNext) return;                      // (w trakcie odbioru i wgrywania stoi, poza etapami flashowania)
  flushLogToFlash("przed pakietem");
  uint32_t kb = nlBytes / 1024, ile = nlNext - nlFirst;
  mailNr = nlNext;                                    // celowe usuniecie (komunikat nizej) - bez ostrzezenia "nie wyslany mailem"
  uint32_t t0 = millis(), k = 0;
  while (nlFirst < nlNext) { nlUsunNajstarszy(); if (!(++k & 15)) rp2040.wdt_reset(); }
  logf("[PICO] Logi wezla: usuwanie %lu ms\n", (unsigned long)(millis() - t0));
  mailNr = nlNext; mailZapiszStan();
  logf("[PICO] Logi wezla: usunieto wszystkie (%lu %s, %lu KB) przed odbiorem %s%s\n", (unsigned long)ile,
       ile == 1 ? "kawalek" : (ile % 10 >= 2 && ile % 10 <= 4 && (ile % 100 < 12 || ile % 100 > 14)) ? "kawalki" : "kawalkow", (unsigned long)kb, przed,
       strstr(przed, "Pico") ? " (starty wezla i zdarzenia poszly mailem; starty skasuje aktualizacja Pico)" : " (starty wezla zostaja)");
}
static bool mailOkresMinal() {                       // raport z kompletem co cfg.mailOkres dni
  if (cfg.mailOkres <= 0) return false;
  uint32_t okres = (uint32_t)cfg.mailOkres * 86400UL;
  if (timeFromNtp() && mailPelnyT) return (uint32_t)time(nullptr) - mailPelnyT >= okres;
  return millis() - mailPelnyMs >= okres * 1000UL;     // bez czasu z NTP: od startu Pico / ostatniego kompletu
}
// Od 0.87: w trakcie maila co 200 ms obsluga przychodzacych zapytan - authOk() odpowiada 503 "zajete" (bez zmian stanu);
// strony bez logowania (/, /hello) dzialaja normalnie. Slad C0_MAIL_HTTP: watchdog w tym miejscu bedzie rozpoznany.
// Od 0.97: polaczenie TLS (uzgadnianie + czekanie na dane) moze blokowac dluzej niz watchdog 8 s bez karmienia -
// watchdog XIAO 7.12 09:51: PC w __udivmoddi4 (millis() w petli czekania BearSSL) podczas maila przed pobraniem.
// Na czas takich polaczen watchdog 30 s; wlasne limity (mailStraz 30 s, pobieranie 20 s bez danych) koncza zawieszone.
// od 0.97.e: RP2350 - watchdog najwyzej ok. 16,7 s (licznik 24-bit, 1 us); 30000 dawalo w praktyce ok. 16,7 s albo mniej
static void mailHttp() {
  if (!mailHttpWl || millis() - mailHttpMs < 200) return;
  mailHttpMs = millis();
  uint32_t s3 = watchdog_hw->scratch[3];
  crumb0(C0_MAIL_HTTP); rp2040.wdt_reset();
  server.handleClient();
  watchdog_hw->scratch[3] = s3; rp2040.wdt_reset();
}
// Od 0.94: przy zerwanym polaczeniu kazdy zapis czekal 20 s (cala wysylka do 10 min) - pierwszy blad konczy zapisy maila
static void mailStraz(bool zapisOk) {
  if (mailBlad) return;
  if (zapisOk) mailPostepMs = millis();
  const char* p = !zapisOk ? "zapis do serwera nieudany (polaczenie zerwane)"
                : millis() - mailPostepMs > 30000 ? "brak postepu wysylki przez 30 s"
                : millis() - mailWysylkaMs > 240000 ? "przekroczony limit 4 min"
                : (!staActive && !ethUp()) ? "Pico stracilo adres sieci" : nullptr;
  if (p) { mailBlad = true; mailBladPowod = p; }
}
static void b64Flush(B64& b) {
  if (b.o) {
    if (b.surowe) pobrWyslij(b.out, b.o);              // od 1.06: przerwanie przy zastoju zamiast watchdoga
    else { if (!mailBlad) mailStraz(b.c->write((const uint8_t*)b.out, b.o) == (size_t)b.o); if (!mailBlad) mailHttp(); }
    b.o = 0;
  }
  rp2040.wdt_reset();
}
// Od 0.94: ile sekund zostalo z dzierzawy DHCP Ethernetu (0xFFFFFFFF = nie dotyczy / nie wiadomo)
static struct dhcp* ethDhcp() {
  if (!ethUp() || cfg.ethIp.length()) return nullptr;
  uint32_t a = (uint32_t)eth.localIP();
  for (struct netif* n = netif_list; n; n = n->next) if (ip4_addr_get_u32(netif_ip4_addr(n)) == a) return netif_dhcp_data(n);
  return nullptr;
}
static uint32_t ethDzierzawaS() {
  struct dhcp* d = ethDhcp();
  if (!d || !d->t0_timeout) return 0xFFFFFFFFu;
  return d->lease_used >= d->t0_timeout ? 0 : (uint32_t)(d->t0_timeout - d->lease_used) * 60u;   // takty po 60 s (DHCP_COARSE_TIMER_SECS)
}
static String ethDzierzawaTxt() {
  struct dhcp* d = ethDhcp();
  return d && d->offered_t0_lease ? ", dzierzawa " + String((unsigned long)(d->offered_t0_lease / 60)) + " min" : String("");
}
static void b64Put(B64& b, char ch) { b.out[b.o++] = ch; b.razem++; if (b.o == (int)sizeof(b.out)) b64Flush(b); }
static void b64Grp(B64& b, const uint8_t* s, int n) {
  static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  uint32_t v = ((uint32_t)s[0] << 16) | (n > 1 ? (uint32_t)s[1] << 8 : 0) | (n > 2 ? s[2] : 0);
  b64Put(b, A[(v >> 18) & 63]); b64Put(b, A[(v >> 12) & 63]);
  b64Put(b, n > 1 ? A[(v >> 6) & 63] : '='); b64Put(b, n > 2 ? A[v & 63] : '=');
  if ((b.kol += 4) >= 76) { b64Put(b, '\r'); b64Put(b, '\n'); b.kol = 0; }
}
static void b64Dane(B64& b, const uint8_t* d, size_t n) {
  if (b.surowe) { for (size_t i = 0; i < n; i++) { b.out[b.o++] = d[i]; b.razem++; if (b.o == (int)sizeof(b.out)) b64Flush(b); } return; }
  for (size_t i = 0; i < n; i++) { b.in[b.n++] = d[i]; if (b.n == 3) { b64Grp(b, b.in, 3); b.n = 0; } }
}
static void b64Koniec(B64& b) {
  if (b.surowe) { b64Flush(b); return; }
  if (b.n) b64Grp(b, b.in, b.n);
  b.n = 0; if (b.kol) { b64Put(b, '\r'); b64Put(b, '\n'); b.kol = 0; }
  b64Flush(b);
}
static String b64Txt(const String& t) {              // krotkie teksty (AUTH LOGIN)
  static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String o; const uint8_t* s = (const uint8_t*)t.c_str(); int n = t.length();
  for (int i = 0; i < n; i += 3) {
    uint32_t v = ((uint32_t)s[i] << 16) | (i + 1 < n ? (uint32_t)s[i + 1] << 8 : 0) | (i + 2 < n ? s[i + 2] : 0);
    o += A[(v >> 18) & 63]; o += A[(v >> 12) & 63]; o += i + 1 < n ? A[(v >> 6) & 63] : '='; o += i + 2 < n ? A[v & 63] : '=';
  }
  return o;
}
static int smtpOdp(Client& c, String& ost) {         // kod odpowiedzi (ostatnia linia wieloliniowej), -1 = brak
  uint32_t t0 = millis(); String l;
  while (millis() - t0 < 20000) {
    rp2040.wdt_reset();
    if (!c.available()) { if (!c.connected()) return -1; mailHttp(); delay(5); continue; }
    char ch = c.read();
    if (ch == '\n') {
      l.trim(); ost = l;
      if (l.length() >= 4 && l[3] == '-') { l = ""; continue; }
      return l.length() >= 3 ? l.substring(0, 3).toInt() : -1;
    }
    if (l.length() < 200) l += ch;
  }
  return -1;
}
static bool smtpCmd(Client& c, const String& cmd, int ok, String& err, const char* co) {
  if (cmd.length()) { c.print(cmd); c.print("\r\n"); }
  String o; int k = smtpOdp(c, o);
  if (k == ok || (ok == 250 && k == 251)) return true;
  err = String(co) + ": " + (k < 0 ? String("brak odpowiedzi serwera") : o);
  return false;
}
static void mailZal(Client& c, const char* nazwa, const char* typ) {
  c.printf("--%s\r\nContent-Type: %s; name=\"%s\"\r\nContent-Transfer-Encoding: base64\r\nContent-Disposition: attachment; filename=\"%s\"\r\n\r\n",
           MAIL_GR, typ, nazwa, nazwa);
}
static void mailPlik(B64& b, const char* fn) {
  File f = fsP(fn).open(fn, "r"); if (!f) return;
  static uint8_t buf[1536]; int n;
  while ((n = f.read(buf, sizeof(buf))) > 0) b64Dane(b, buf, n);
  f.close();
}
static void mailRam(B64& b) {                        // log wezla z RAM (gdy logi tylko w RAM), kawalkami pod mutexem
  static uint8_t buf[1536];
  mutex_enter_blocking(&logMtx);
  uint32_t avail = logWrapped ? LOG_SIZE : logHead, pos = logTotal - avail, end = logTotal;
  mutex_exit(&logMtx);
  while (pos < end) {
    mutex_enter_blocking(&logMtx);
    uint32_t tot = logTotal, av = logWrapped ? LOG_SIZE : logHead;
    if (tot - pos > av) pos = tot - av;
    uint32_t n = end - pos; if (n > sizeof(buf)) n = sizeof(buf);
    size_t st = (logHead + LOG_SIZE - (tot - pos)) % LOG_SIZE, f = st + n <= LOG_SIZE ? n : LOG_SIZE - st;
    memcpy(buf, logBuf + st, f); memcpy(buf + f, logBuf, n - f);
    mutex_exit(&logMtx);
    b64Dane(b, buf, n); pos += n;
  }
}
// ZIP z gotowych kawalkow .gz bez przepakowania: gzip i ZIP maja te sama kompresje (deflate).
// Z pliku .gz: dane = bajty [10, rozmiar-8), CRC32 i dlugosc po rozpakowaniu = ostatnie 8 bajtow.
static const uint32_t MAIL_ZIP_MAX = 1000000UL;       // rotacja/komplet: najwyzej tyle danych .gz w jednym mailu
struct ZipPoz { uint32_t nr, crc, csz, usz; };
static uint32_t zipOff = 0;                            // bajty ZIP wyslane (przesuniecia w spisie)
static void zipU16(B64& b, uint16_t v) { uint8_t x[2] = { (uint8_t)v, (uint8_t)(v >> 8) }; b64Dane(b, x, 2); zipOff += 2; }
static void zipU32(B64& b, uint32_t v) { uint8_t x[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) }; b64Dane(b, x, 4); zipOff += 4; }
static void zipNazwa(char* b, uint32_t nr) { snprintf(b, 32, "log_wezla_%08lu.txt", (unsigned long)nr); }
static void zipCzas(uint16_t& t, uint16_t& d) {       // czas DOS (lokalny); bez NTP: 1980-01-01
  t = 0; d = (0 << 9) | (1 << 5) | 1;
  if (!timeFromNtp()) return;
  time_t x = time(nullptr); struct tm l; localtime_r(&x, &l);
  t = (l.tm_hour << 11) | (l.tm_min << 5) | (l.tm_sec / 2);
  d = ((l.tm_year - 80) << 9) | ((l.tm_mon + 1) << 5) | l.tm_mday;
}
// Wysyla ZIP z kawalkow od..doNr-1. Zwraca liczbe plikow w ZIP (0 = brak pamieci albo plikow).
static uint32_t mailZip(B64& b, uint32_t od, uint32_t doNr) {
  uint32_t ile = doNr > od ? doNr - od : 0; if (!ile) return 0;
  ZipPoz* z = (ZipPoz*)malloc(ile * sizeof(ZipPoz)); if (!z) return 0;
  static uint8_t buf[1536]; uint16_t tm, dt; zipCzas(tm, dt);
  uint32_t n = 0; zipOff = 0;
  for (uint32_t nr = od; nr < doNr; nr++) {
    char fn[24]; nlNazwa(fn, nr);
    File f = nlFs->open(fn, "r"); if (!f) continue;
    uint32_t sz = f.size(); uint8_t h[10], t8[8];
    if (sz < 18 || f.read(h, 10) != 10 || h[0] != 0x1f || h[1] != 0x8b || h[2] != 8 || h[3] != 0 ||
        !f.seek(sz - 8) || f.read(t8, 8) != 8) { f.close(); continue; }   // tylko czlony gzip zapisane przez Pico
    ZipPoz& q = z[n];
    q.nr = nr; q.csz = sz - 18;
    q.crc = t8[0] | (uint32_t)t8[1] << 8 | (uint32_t)t8[2] << 16 | (uint32_t)t8[3] << 24;
    q.usz = t8[4] | (uint32_t)t8[5] << 8 | (uint32_t)t8[6] << 16 | (uint32_t)t8[7] << 24;
    char nm[32]; zipNazwa(nm, nr); uint16_t nl = strlen(nm);
    zipU32(b, 0x04034b50); zipU16(b, 20); zipU16(b, 0); zipU16(b, 8); zipU16(b, tm); zipU16(b, dt);
    zipU32(b, q.crc); zipU32(b, q.csz); zipU32(b, q.usz); zipU16(b, nl); zipU16(b, 0);
    b64Dane(b, (const uint8_t*)nm, nl); zipOff += nl;
    f.seek(10); uint32_t zost = q.csz;
    while (zost) { int k = f.read(buf, zost < sizeof(buf) ? zost : sizeof(buf)); if (k <= 0) break; b64Dane(b, buf, k); zipOff += k; zost -= k; }
    f.close();
    if (zost) { free(z); return 0; }                   // plik urwany w trakcie (nie powinno sie zdarzyc) - ZIP bylby zly
    n++;                                               // przesuniecia naglowkow wyliczane w spisie z tych samych rozmiarow
  }
  uint32_t cdOd = zipOff, off = 0;
  for (uint32_t i = 0; i < n; i++) {
    char nm[32]; zipNazwa(nm, z[i].nr); uint16_t nl = strlen(nm);
    zipU32(b, 0x02014b50); zipU16(b, 20); zipU16(b, 20); zipU16(b, 0); zipU16(b, 8); zipU16(b, tm); zipU16(b, dt);
    zipU32(b, z[i].crc); zipU32(b, z[i].csz); zipU32(b, z[i].usz); zipU16(b, nl); zipU16(b, 0); zipU16(b, 0);
    zipU16(b, 0); zipU16(b, 0); zipU32(b, 0); zipU32(b, off);
    b64Dane(b, (const uint8_t*)nm, nl); zipOff += nl;
    off += 30 + nl + z[i].csz;
  }
  uint32_t cdLen = zipOff - cdOd;
  zipU32(b, 0x06054b50); zipU16(b, 0); zipU16(b, 0); zipU16(b, n); zipU16(b, n); zipU32(b, cdLen); zipU32(b, cdOd); zipU16(b, 0);
  free(z);
  return n;
}
// tryb 0: rotacja - tylko niewyslany log wezla; 1: komplet (niewyslany log wezla + zdarzenia + starty);
// 2: przycisk - caly log wezla z flasha + zdarzenia + starty
// tryb 3: alarm logowania - sama tresc z lista prob, bez zalacznikow
bool mailWyslij(int tryb, const char* powod, const String& rodzaj, String& err) {
  bool wszystko = tryb == 2, komplet = tryb == 1 || tryb == 2, alarm = tryb == 3;
  if (!mailWl()) { err = cfg.mailOn ? "brak ustawien (serwer SMTP, login, odbiorca)" : "modul maila wylaczony w ustawieniach"; return false; }
  if (!staActive && !ethUp()) { err = "brak dostepu do internetu (Pico w trybie AP)"; return false; }
  if (!cfg.mailHaslo.length()) { err = "brak hasla skrzynki w ustawieniach"; return false; }
  flushLogToFlash("mail");                           // RAM -> flash (i zdarzenia)
  uint32_t t0 = millis(), od = wszystko || mailNr < nlFirst ? nlFirst : mailNr, doNr = nlNext;
  if (cfg.logFlash && !wszystko && !alarm) {          // rotacja/komplet: ZIP najwyzej ok. 1 MB, reszta w nastepnym mailu
    uint32_t suma = 0;
    for (uint32_t nr = od; nr < nlNext; nr++) {
      char fn[24]; nlNazwa(fn, nr); File f = nlFs->open(fn, "r"); uint32_t z = f ? f.size() : 0; if (f) f.close();
      if (suma && suma + z > MAIL_ZIP_MAX) { doNr = nr; break; }
      suma += z;
    }
  }
  String host = cfg.mailSerwer; int port = 465, dw = host.lastIndexOf(':');
  if (dw > 0) { port = host.substring(dw + 1).toInt(); host = host.substring(0, dw); }
  {                                                   // od 0.94 (0.96: bez czekania): dzierzawa DHCP prawie wygasla - lwIP odnawia sama w polowie
    uint32_t z = ethDzierzawaS();                     // (np. przy 10 min co 5 min); ponizej 2 min = odnowienia nie bylo - mail pozniej
    if (z < 120) { err = "odlozony: dzierzawa adresu DHCP wygasa za " + String((unsigned long)z) + " s (router nie odnowil)"; return false; }
  }
  WdtDlugi wdtDlugi;                                  // od 0.97: TLS z serwerem poczty moze czekac dluzej niz 8 s
  WiFiClientSecure cl; cl.setInsecure(); cl.setTimeout(12000);   // od 0.97.e: krocej niz watchdog 16 s   // szyfrowanie bez sprawdzania certyfikatu (jak przy pobieraniu)
  mailBlad = false; mailBladPowod = ""; mailWysylkaMs = mailPostepMs = millis();
  rp2040.wdt_reset();
  if (!cl.connect(host.c_str(), port)) { err = "brak polaczenia TLS z " + host + ":" + port; zasPauza = millis(); return false; }
  bool ok = smtpCmd(cl, "", 220, err, "powitanie") && smtpCmd(cl, "EHLO pico2w", 250, err, "EHLO") &&
            smtpCmd(cl, "AUTH LOGIN", 334, err, "AUTH") && smtpCmd(cl, b64Txt(cfg.mailLogin), 334, err, "login") &&
            smtpCmd(cl, b64Txt(cfg.mailHaslo), 235, err, "logowanie (login/haslo)") &&
            smtpCmd(cl, "MAIL FROM:<" + cfg.mailLogin + ">", 250, err, "nadawca");
  String doKogo = cfg.mailDo; doKogo.replace(";", ",");
  for (int p = 0; ok && p < (int)doKogo.length();) {
    int k = doKogo.indexOf(',', p); if (k < 0) k = doKogo.length();
    String a = doKogo.substring(p, k); a.trim(); p = k + 1;
    if (a.length()) ok = smtpCmd(cl, "RCPT TO:<" + a + ">", 250, err, "odbiorca");
  }
  if (ok) ok = smtpCmd(cl, "DATA", 354, err, "DATA");
  uint32_t kb = 0;
  if (ok) {
    char teraz[24]; nowStr(teraz, sizeof(teraz));
    String nazwa = nodeLong[0] ? String(nodeLong) : String("wezel");
    String temat = (cfg.nazwa != MDNS_NAME ? "[Pico " + cfg.nazwa + " – " + nazwa + "] " : "[Pico " + nazwa + "] ") + rodzaj + " – " + teraz;   // np. [Pico rp pico2w heltec] Logi po restarcie węzła – 2026-11-23 10:00
    cl.printf("From: %s <%s>\r\nTo: %s\r\nSubject: =?UTF-8?B?%s?=\r\n", (cfg.nazwa != MDNS_NAME ? cfg.nazwa : String("Pico2W flasher")).c_str(), cfg.mailLogin.c_str(), doKogo.c_str(), b64Txt(temat).c_str());
    if (timeFromNtp()) { time_t t = time(nullptr); struct tm g; gmtime_r(&t, &g); char d[40]; strftime(d, sizeof(d), "%a, %d %b %Y %H:%M:%S +0000", &g); cl.printf("Date: %s\r\n", d); }
    cl.printf("MIME-Version: 1.0\r\nContent-Type: multipart/mixed; boundary=\"%s\"\r\n\r\n--%s\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n", MAIL_GR, MAIL_GR);
    cl.printf("Pico2W flasher %s (wezel: %s, firmware %s, IP Pico %s).\r\n", PICO_WYSW, nazwa.c_str(), nodeFw[0] ? nodeFw : "?", myIp().c_str());
    cl.printf("Powod: %s\r\n", powod);
    if (alarm) {
      cl.print("\r\nProby dostepu do strony/skryptu Pico (czas pierwszej, adres IP, co, ile razy):\r\n");
      for (uint8_t i = 0; i < alarmIle; i++) cl.printf("  %s  %s  %s  x%u\r\n", alarmy[i].czas, alarmy[i].ip, alarmy[i].co, (unsigned)alarmy[i].n);
      cl.print("\r\nPo 5 blednych haslach Pico blokuje adres (1, 2, 4, 8, potem 15 min). Jesli to nie Ty - sprawdz siec i zmien hasla.\r\n");
    } else cl.print("Zasoby: " + zasobyTxt() + "\r\nPamiec: " + xfTxt() + "\r\n");
    if (cfg.logFlash && !alarm) cl.printf("Log wezla: kawalki %lu-%lu (ZIP, w srodku log_wezla_<nr>.txt)%s\r\n", (unsigned long)od, (unsigned long)(doNr ? doNr - 1 : 0),
                                          doNr < nlNext && !wszystko ? " - dalsze kawalki w nastepnym mailu" : "");
    cl.print("\r\n");
    B64 b; b.c = &cl; b.n = b.o = b.kol = 0; b.razem = 0; b.surowe = false; bool zipOk = true;
    if (alarm) {}
    else if (cfg.logFlash && doNr > od) {           // ZIP z gotowych kawalkow .gz (bez przepakowania), w srodku pliki .txt
      char zn[64], dt[20] = "";                      // data wysylki + numery kawalkow: pliki sortuja sie po kolei, luki widac
      if (timeFromNtp()) { time_t t = time(nullptr); struct tm l; localtime_r(&t, &l); strftime(dt, sizeof(dt), "%Y-%m-%d_%H%M_", &l); }
      snprintf(zn, sizeof(zn), "pico_log_wezla_%s%08lu-%08lu.zip", dt, (unsigned long)od, (unsigned long)(doNr - 1));
      mailZal(cl, zn, "application/zip");
      if (!mailZip(b, od, doNr)) { err = "brak pamieci albo uszkodzony kawalek logu (ZIP)"; zipOk = false; }
    } else if (cfg.logFlash) {
      mailZal(cl, "pico_log_wezla_brak_nowych.txt", "text/plain");
      { static const char BN[] = "Brak nowych kawalkow logu wezla.\r\n"; b64Dane(b, (const uint8_t*)BN, sizeof(BN) - 1); }
    } else {
      mailZal(cl, "pico_log_wezla.txt", "text/plain");
      mailRam(b);
    }
    if (!alarm) b64Koniec(b);
    if (!alarm) {                                    // od 0.66: zdarzenia Pico i starty wezla w kazdym mailu z logami (male pliki)
      mailZal(cl, "pico_zdarzenia.txt", "text/plain"); mailPlik(b, "/zd_b.txt"); mailPlik(b, "/zd_a.txt"); b64Koniec(b);
      mailZal(cl, "pico_starty_wezla.txt", "text/plain"); mailPlik(b, BOOT_A); mailPlik(b, BOOT_B); b64Koniec(b);
    }
    cl.printf("--%s--\r\n", MAIL_GR);
    kb = b.razem * 3 / 4 / 1024;
    if (mailBlad) { ok = false; err = String("wysylka przerwana: ") + mailBladPowod; }   // od 0.94: bez "." - serwer porzuci list, logi zostaja
    else ok = zipOk && smtpCmd(cl, ".", 250, err, "wysylka");   // ZIP zly: bez "." - serwer porzuci list
  }
  if (ok) smtpCmd(cl, "QUIT", 221, err, "QUIT");
  cl.stop();
  zasPauza = millis();
  if (!ok) return false;
  if (alarm) {
    uint8_t ileIp = 0;                                // rozne adresy IP (jeden adres moze miec kilka wpisow: zle haslo, blokada)
    for (uint8_t i = 0; i < alarmIle; i++) { bool byl = false; for (uint8_t j = 0; j < i; j++) if (!strcmp(alarmy[i].ip, alarmy[j].ip)) byl = true; if (!byl) ileIp++; }
    logf("[MAIL] Wyslano alarm logowania do %s (%u %s, %u wpis%s)\n", doKogo.c_str(), (unsigned)ileIp, ileIp == 1 ? "adres IP" : "adresy IP",
         (unsigned)alarmIle, alarmIle == 1 ? "" : "y");
    return true;
  }
  if (cfg.logFlash && doNr > mailNr) mailNr = doNr;
  if (komplet) { mailPelnyMs = millis(); if (timeFromNtp()) mailPelnyT = (uint32_t)time(nullptr); }
  mailZapiszStan();
  { uint32_t ms = millis() - t0; if (kb >= 200 && ms > 1000) mailSzybB = (uint32_t)((uint64_t)kb * 1024 * 1000 / ms); }
  logf("[MAIL] Wyslano %s do %s (%s; %lu KB, %lu s)\n", komplet ? "komplet logow" : "log wezla", doKogo.c_str(), powod,
       (unsigned long)kb, (unsigned long)((millis() - t0) / 1000));
  return true;
}
// Zapomnij wezel (strona): po przelozeniu Pico do innego wezla - historia, logi i dane starego wezla znikaja.
// Zostaja: ustawienia, zdarzenia Pico i pakiet.
void wezelZapomnij() {
  flushLogToFlash("zapomnij wezel");
  for (const char* f : { NODE_INFO_PATH, PLYTKA_PATH, MAIL_PATH, BOOT_A, BOOT_B }) fsP(f).remove(f);
  mailNr = nlNext;                                    // bez ostrzezen o niewyslanych kawalkach
  while (nlFirst < nlNext) nlUsunNajstarszy();
  nlInit(); mailNr = pobrNr[0] = pobrNr[1] = nlFirst; nlBytes = 0;
  plEnv = plDev = ""; plHwZ = -1; nodeEnv[0] = nodeDev[0] = 0; nodeFw[0] = 0; nodeHw = -1;
  cfg.fwOst = ""; saveSettings();
  logText("[PICO] Zapomniano wezel: historia wgran, ostatnia wersja firmware, nazwa firmware, logi i starty wezla usuniete\n");
}
// Prog wysylki logu wezla: 1/3 miejsca na logi (zajete + wolne ponad rezerwe), min. 100 KB, max. jeden ZIP (ok. 1 MB)
// od 0.77: wolne miejsce na logi dla maila - przeglad systemu plikow (na zewnetrznym ukladzie kilkaset ms - kilka s) najwyzej co 60 s;
// wczesniej liczone w kazdym obiegu petli rdzenia 0 - na Heltecu z ukladem petla obracala sie raz na sekunde, strona czekala
static uint32_t nlWolneMail() { return nlWolneSzac(); }   // od 0.84: ze spisu (bez przegladu)
static uint32_t mailProg() {
  uint32_t wl = nlWolneMail(), miejsce = nlBytes + (wl > NL_REZERWA ? wl - NL_REZERWA : 0), p = miejsce / 3;
  return p < 102400UL ? 102400UL : p > MAIL_ZIP_MAX ? MAIL_ZIP_MAX : p;
}
static uint32_t mailNiewyslane() {                    // szacunek: srednia wielkosc kawalka x liczba niewyslanych
  uint32_t od = mailNr < nlFirst ? nlFirst : mailNr;
  if (nlNext <= od || nlNext <= nlFirst) return 0;
  return (uint32_t)((uint64_t)nlBytes * (nlNext - od) / (nlNext - nlFirst));
}
static uint32_t mailOdlozMs = 0;                     // od 0.97: mail odlozony (dzierzawa DHCP) - kazdy rodzaj ponawiany po 60 s
void mailService() {                                 // rdzen 0
  if (!fsReady || fwState == 1 || upActive || pmFwOp() || brActive) return;   // brActive: wysylka (kilka-kilkanascie s) wstrzymalaby przekazywanie 4403
  if (mailOdlozMs && millis() - mailOdlozMs < 60000UL) return;
  mailOdlozMs = 0;
  static uint32_t alarmMailMs = 0;
  int tryb = -1; const char* powod = ""; String rodzaj;
  if (mailTeraz) { tryb = 2; powod = mailZLory ? "na zadanie (LoRa WYSLIJ_LOGI)" : "na zadanie (strona albo skrypt)"; rodzaj = "Logi na żądanie"; }
  else {
    if (!mailWl()) return;
    if (flashCzeka()) return;                                                // start wezla: mail (zapis logu na flash) po nim
    static uint32_t chkMs = 0;                                               // od 0.77: warunki maila automatycznego co 5 s, nie w kazdym obiegu
    if (chkMs && millis() - chkMs < 5000UL) return;
    chkMs = millis() | 1;
    if (mailProbaMs && millis() - mailProbaMs < 900000UL) return;            // po bledzie ponowna proba za 15 min
    bool pelnyNiedawno = mailPelnyMs && millis() - mailPelnyMs < 3600000UL;   // komplet najwyzej raz na godzine
    if (alarmIle && millis() - alarmOdMs > 120000UL && (!alarmMailMs || millis() - alarmMailMs > 900000UL)) {
      tryb = 3; powod = "nieudane proby dostepu do Pico";
      uint8_t ileIp = 0;                                                      // rozne adresy (ten sam IP moze miec kilka wpisow)
      for (uint8_t i = 0; i < alarmIle; i++) { bool byl = false; for (uint8_t j = 0; j < i; j++) if (!strcmp(alarmy[i].ip, alarmy[j].ip)) byl = true; if (!byl) ileIp++; }
      rodzaj = ileIp == 1 ? "ALARM: nieudane logowanie z " + String(alarmy[0].ip) : "ALARM: nieudane logowania z " + String(ileIp) + " adresów";
    }
    else if (naprMail[0]) { tryb = 1; powod = naprMail; rodzaj = "ALARM: autonaprawa nie pomogła"; }   // od 1.02.k: takze przy mailu tylko na zadanie
    else if (cfg.mailOkres == -1) return;                                     // -1: logi automatycznie nie, tylko na zadanie
    else if (cfg.mailOkres != -2 && mailStartMs && millis() - mailStartMs > 120000UL && !pelnyNiedawno) { tryb = 1; powod = mailStartPlan ? "restart wezla zlecony przez Pico (po aktualizacji Pico)" : "restart wezla";
      rodzaj = mailStartPlan ? "Logi po restarcie węzła (zleconym po aktualizacji Pico)" : "Logi po restarcie węzła"; }   // -2 (od 0.81): bez kompletow, tylko przyrost
    else if (!pelnyNiedawno && mailOkresMinal()) {
      tryb = 1; powod = cfg.mailOkres == 1 ? "raport dzienny" : "raport tygodniowy";
      rodzaj = cfg.mailOkres == 1 ? "Raport dzienny – logi" : "Raport tygodniowy – logi";
    }
    else if (zdOdMaila >= (malyOk ? 8192u : 24576u)) {                       // od 0.82: zdarzenia Pico (2 pliki, rotacja) - mail, zanim najstarsze znikna
      tryb = 0; powod = "zebraly sie zdarzenia Pico - wysylka przed ich rotacja"; rodzaj = "Zdarzenia Pico i log węzła";
    }
    else if (cfg.logFlash && mailNiewyslane() >= mailProg()) {
      tryb = 0; powod = "zebrala sie 1/3 miejsca na logi wezla"; rodzaj = "Log węzła";
    }
    else if (cfg.logFlash && mailNr <= nlFirst && nlFirst < nlNext && nlWolneMail() <= NL_REZERWA + 96 * 1024) {
      tryb = 0; powod = "miejsce na logi wezla sie konczy - najstarsze zostana usuniete"; rodzaj = "Log węzła przed rotacją";
    } else return;
  }
  if (!netDostep()) {                                // brak internetu: mail czeka (na zadanie tez - wyjdzie po powrocie)
    if (mailZLory) { mailZLory = false; queueLora("PICO: brak internetu - logi wysle mailem po jego powrocie", 0); }
    return;
  }
  mailTeraz = false; mailProbaMs = millis() | 1;
  String err;
  bool lora = mailZLory && tryb == 2; if (tryb == 2) mailZLory = false;
  mailOdrz = 0; mailHttpStart = millis(); mailHttpWl = true;
  bool wyslany = mailWyslij(tryb, powod, rodzaj, err);
  mailHttpWl = false;
  if (mailOdrz) logf("[MAIL] W czasie wysylki odrzucono %u zapyta%s strony/skryptu (odpowiedz: Pico zajete)\n", (unsigned)mailOdrz, mailOdrz == 1 ? "nie" : "n");
  if (wyslany) {
    mailProbaMs = 0; if (tryb == 1 || tryb == 2) { mailStartMs = 0; mailStartPlan = false; }
    if (tryb != 3) zdOdMaila = 0;                    // zdarzenia poszly w zalaczniku
    if (tryb == 3) { alarmIle = 0; alarmOdMs = 0; alarmMailMs = millis() | 1; }
    if (powod == naprMail) naprMail[0] = 0;        // od 1.02.k: alarm autonaprawy wyslany
    if (lora) queueLora("PICO: logi wyslane mailem do " + cfg.mailDo, 0);
    return;
  }
  if (err.startsWith("odlozony")) {                  // od 0.96: bez BLAD; od 0.97: kazdy rodzaj (tez na zadanie) ponawiany za 60 s
    LOG_RZADKO("[MAIL] Mail %s %s - ponowie za 1 min\n", powod, err.c_str());
    mailOdlozMs = millis() | 1; mailProbaMs = 0;
    if (tryb == 2) { mailTeraz = true; if (lora) mailZLory = true; }   // zadanie zostaje (strona, skrypt, LoRa)
    static uint32_t loraInfoMs = 0;
    if (lora && (!loraInfoMs || millis() - loraInfoMs > 600000UL)) { loraInfoMs = millis() | 1; queueLora("PICO: mail odlozony (adres sieci nieodnowiony) - wysle sam, gdy sie da", 0); }
    return;
  }
  logf("[MAIL] BLAD (%s): %s\n", powod, err.c_str());
  if (err.startsWith("brak polaczenia") && !netProblem("mail")) { if (tryb == 2) mailTeraz = true; return; }   // brak internetu: po powrocie od nowa
  if (lora) { queueLora("PICO: BLAD WYSLIJ_LOGI - " + err, 0); return; }
  if (tryb < 2 && (!mailLoraMs || millis() - mailLoraMs > 86400000UL)) {
    mailLoraMs = millis() | 1;
    queueLora("PICO: BLAD MAIL - " + err + (tryb == 0 ? ". Najstarsze logi wezla moga zostac usuniete" : String("")), 0);
  }
}

// Od 0.86: przed aktualizacja Pico (logi wezla na flashu wewnetrznym) - niewyslane logi mailem, potem i tak sa usuwane.
// Od 0.90 tak samo przed odbiorem pakietu firmware na flash wewnetrzny (Pico bez zewnetrznego flasha, np. XIAO).
// Wolane z obslugi /fw_begin - skrypt czeka na odpowiedz do 240 s, mail trwa zwykle 20-50 s.
void mailPrzedAktualizacja(bool picoUpd) {
  if (nlFs != &LittleFS || nlFirst >= nlNext || mailNr >= nlNext || !mailWl()) return;
  const char* co = picoUpd ? "aktualizacja Pico" : "pakietem firmware";
  if (!netDostep()) {                                 // od 1.00.j: slad w zdarzeniach (wczesniej logi znikaly bez wpisu)
    logf("[MAIL] Brak internetu przed %s - niewyslane logi wezla (%u kawalkow) zostana usuniete bez wysylki\n",
         co, (unsigned)(nlNext - (mailNr > nlFirst ? mailNr : nlFirst)));
    return;
  }
  String err; rp2040.wdt_reset();
  logf("[PICO] Przed %s: wysylam mailem niewyslane logi wezla (potem zostana usuniete)\n", co);
  // od 1.00.i: do 3 prob co 10 s - pojedyncza chwilowa odmowa TLS serwera poczty kasowala logi bez wysylki
  // (logi i tak musza zniknac: po aktualizacji Pico LittleFS jest formatowany, pakiet wezla zajmuje ich miejsce)
  bool ok = false; int prob = 0; const uint32_t t0 = millis();
  for (int proba = 1; proba <= 3 && !ok; proba++) {
    if (proba > 1) {
      if (millis() - t0 > 120000) break;              // skrypt czeka na /fw_begin do 240 s - bez ponowien po dlugiej nieudanej probie
      logf("[MAIL] Proba %d/3 za 10 s (poprzednia: %s)\n", proba, err.c_str());
      for (int i = 0; i < 20; i++) { delay(500); rp2040.wdt_reset(); }
      if (!netDostep()) break;
    }
    err = ""; prob++;
    ok = mailWyslij(1, picoUpd ? "przed aktualizacja Pico" : "przed pakietem firmware",
                    picoUpd ? "Logi przed aktualizacją Pico" : "Logi przed pakietem firmware", err);
    rp2040.wdt_reset();
  }
  if (!ok)
    logf("[MAIL] BLAD (przed %s, prob: %d): %s - logi zostana usuniete bez wysylki\n", co, prob, err.c_str());
  rp2040.wdt_reset();
}

// BOOTSEL: krotkie nacisniecie (< 2 s) = restart wezla ESP32-S3 (RTS),
// przytrzymanie 30 s = ustawienia domyslne Pico + restart Pico. W trakcie flashowania nieaktywny.
void checkBootselReset() {
  static uint32_t held = 0, lastChk = 0;
  static bool zgloszony = false;
  if (millis() - lastChk < 250) return;                 // odczyt BOOTSEL wstrzymuje rdzen 1 (idleOtherCore) - nie za czesto
  lastChk = millis();
  if (fwState == 1 || brUntil || brActive || brWezRst || wezelStartuje() || c1Cichy()) { held = 0; return; }   // sesja 4403 / start wezla / rdzen 1 nie odpowiada: bez wstrzymywania rdzenia 1
  if (BOOTSEL) {
    pmBootselOff();
    if (!held) { held = millis(); zgloszony = false; }
    else if (!zgloszony && millis() - held > 3000) { zgloszony = true; logText("[PICO] BOOTSEL trzymany - po 30 s ustawienia domyslne\n"); }
    if (millis() - held > 30000) {
      ustawUsun();
      { File r = fsP("/reset.why").open("/reset.why", "w"); if (r) { r.print("przytrzymanie BOOTSEL 30 s"); r.close(); } }
      logText("[PICO] BOOTSEL 30 s - przywrocono ustawienia domyslne\n");
      flushLogToFlash("reset ustawien");
      delay(200);
      plannedReboot();
    }
  } else if (held) {
    uint32_t d = millis() - held;
    held = 0;
    if (pmBtnUsed) pmBtnUsed = false;                      // nacisniecie wylaczylo POWMAN - bez restartu wezla
    else if (d < 2000) { logText("[PICO] BOOTSEL krotko - restart wezla ESP32-S3\n"); reqCmd = 1; }
    else if (d < 30000) logText("[PICO] BOOTSEL puszczony przed 30 s - bez zmian\n");
  }
}

// Wi-Fi: STA (z powrotem do AP, gdy brak polaczenia) albo AP
// Staly adres STA: wszystkie pola puste albo IP + maska + brama poprawne (DNS opcjonalnie - domyslnie brama)
bool staIpOk(const String& ip, const String& mk, const String& gw, const String& dn) {
  if (!ip.length()) return true;
  IPAddress a;
  return a.fromString(ip) && a.fromString(mk) && a.fromString(gw) && (!dn.length() || a.fromString(dn));
}
// LoRa IPW/IPE: "ip/maska,brama[,dns]" (maska jako 24 albo 255.255.255.0), "-" = DHCP (puste pola)
bool ipLoraParse(String v, String& ip, String& mk, String& gw, String& dn) {
  v.replace(" ", ""); ip = mk = gw = dn = "";
  if (!v.length() || v == "-" || v == "dhcp" || v == "DHCP") return true;
  int sl = v.indexOf('/'), c1 = v.indexOf(','), c2 = c1 < 0 ? -1 : v.indexOf(',', c1 + 1);
  if (sl < 1 || c1 < 0 || sl > c1) return false;
  ip = v.substring(0, sl); mk = v.substring(sl + 1, c1);
  gw = c2 < 0 ? v.substring(c1 + 1) : v.substring(c1 + 1, c2);
  if (c2 >= 0) dn = v.substring(c2 + 1);
  if (mk.indexOf('.') < 0) {                           // prefiks /24 -> 255.255.255.0
    bool num = mk.length() > 0 && mk.length() <= 2; for (char ch : mk) if (!isdigit(ch)) num = false;
    int n = num ? mk.toInt() : -1;
    if (n < 1 || n > 30) return false;
    uint32_t m = 0xFFFFFFFFu << (32 - n);
    mk = String(m >> 24) + "." + String((m >> 16) & 255) + "." + String((m >> 8) & 255) + "." + String(m & 255);
  }
  return staIpOk(ip, mk, gw, dn);
}
// adres w formacie IPW/IPE: "ip/maska,brama[,dns]" albo "-" (DHCP)
String ipTxt(const String& ip, const String& mk, const String& gw, const String& dn) {
  if (!ip.length()) return "-";
  return ip + "/" + mk + "," + gw + (dn.length() ? "," + dn : String(""));
}
void startWifi() {
  struct ZasP { ~ZasP() { zasPauza = millis(); } } zasP;   // laczenie Wi-Fi trwa do kilkunastu s - to nie przeciazenie
  lastStaTry = millis();
  WiFi.noLowPowerMode();          // bez oszczedzania energii radia: szybszy transfer, mniejsze opoznienia
  bool sprobuj = false;
  uint32_t limit = 30000;
  if (cfg.sta && cfg.staSsid.length()) {
    WiFi.mode(WIFI_STA);
    // Skan bywa pusty tuz po starcie radia - do 3 prob. Gdy sieci nie widac, i tak krotka proba polaczenia
    // (siec ukryta albo skan ja przeoczyl), dopiero potem AP.
    bool widoczna = false;
    for (int s = 0; s < 3 && !widoczna; s++) {
      int n = WiFi.scanNetworks();
      for (int i = 0; i < n && !widoczna; i++) widoczna = (WiFi.SSID(i) == cfg.staSsid);
      rp2040.wdt_reset(); pmBootselOff();
      if (!widoczna) delay(500);
    }
    if (!widoczna) { logf("[PICO] Wi-Fi STA: sieci '%s' nie widac w skanie - krotka proba polaczenia\n", cfg.staSsid.c_str()); limit = 12000; }
    sprobuj = true;
  }
  if (sprobuj) {
    hostUstaw(); WiFi.setHostname(hostN);
    if (cfg.staIp.length()) {                          // staly adres zamiast DHCP
      IPAddress ip, mk, gw, dn;
      ip.fromString(cfg.staIp); mk.fromString(cfg.staMask); gw.fromString(cfg.staGw);
      if (!cfg.staDns.length() || !dn.fromString(cfg.staDns)) dn = gw;
      WiFi.config(ip, dn, gw, mk);
      logf("[PICO] Wi-Fi STA: staly adres %s, maska %s, brama %s, DNS %s\n", cfg.staIp.c_str(), cfg.staMask.c_str(), cfg.staGw.c_str(), dn.toString().c_str());
    }
    // Kilka podejsc w oknie czasowym: routery z "band steering" (np. MikroTik) odrzucaja
    // pierwsze proby na 2,4 GHz, zeby urzadzenie przeszlo na 5 GHz - Pico ma tylko 2,4 GHz.
    logf("[PICO] Wi-Fi STA: lacze z '%s'...\n", cfg.staSsid.c_str());
    uint32_t t0 = millis();
    int podejscie = 0;
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < limit) {
      podejscie++;
      WiFi.begin(cfg.staSsid.c_str(), cfg.staPass.c_str());
      uint32_t t1 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t1 < 7000 && millis() - t0 < limit) { delay(200); rp2040.wdt_reset(); pmBootselOff(); }
      if (WiFi.status() != WL_CONNECTED) {
        logf("[PICO] Wi-Fi STA: podejscie %d bez polaczenia (status %d) - ponawiam\n", podejscie, (int)WiFi.status());
        WiFi.disconnect(); delay(1000); rp2040.wdt_reset();
      }
    }
    if (WiFi.status() == WL_CONNECTED) {
      staActive = true; staFails = 0;
      logf("[PICO] Wi-Fi STA polaczone: IP %s, RSSI %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
      setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();     // czas polski (z letnim)
      NTP.begin("ntp.task.gda.pl", "pool.ntp.org");
      NTP.waitSet([]() { rp2040.wdt_reset(); }, 5000);
      { char b[24]; nowStr(b, sizeof(b)); logf("[PICO] Czas z NTP: %s\n", timeFromNtp() ? b : "brak odpowiedzi serwera"); }
      return;
    }
    staFails++;
    logf("[PICO] Wi-Fi STA: brak polaczenia w %lu s (status %d) - uruchamiam AP; kolejna proba za %s, gdy nikt nie jest podlaczony\n",
         (unsigned long)(limit / 1000), (int)WiFi.status(), staFails <= 6 ? "5 min" : "4 h");
    WiFi.disconnect();
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(cfg.apSsid.c_str(), cfg.apPass.c_str());
  dnsServer.start(53, "*", WiFi.softAPIP());
  logf("[PICO] Wi-Fi AP '%s', IP %s\n", cfg.apSsid.c_str(), WiFi.softAPIP().toString().c_str());
}
void wifiOff() {
  zasPauza = millis();
  digitalWrite(LED_BUILTIN, LOW); ledSt = false;     // po wybudzeniu ledService zapali ja ponownie
  if (!staActive) dnsServer.stop();
  WiFi.disconnect(); WiFi.end();
  staActive = false;
  logText(cfg.netMode == "eth" && ethUp() ? "[PICO] Wi-Fi wylaczone (dziala Ethernet)\n" : "[PICO] Wi-Fi wylaczone (uspienie)\n");
}
void startApOnly() {
  if (staActive) { WiFi.disconnect(); staActive = false; }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(cfg.apSsid.c_str(), cfg.apPass.c_str());
  dnsServer.start(53, "*", WiFi.softAPIP());
  logf("[PICO] Staly AP '%s' dla wezlow (UDP), IP %s\n", cfg.apSsid.c_str(), WiFi.softAPIP().toString().c_str());
}
// Wykonanie zadan Wi-Fi (rdzen 0) + ponowna proba STA co 4 h, gdy dziala zastepczy AP
void wifiService() {
  int r = wifiReq;
  if (r >= 0) {
    wifiReq = -1;
    if (r == 3) {                                            // zmiana ustawien Wi-Fi z LoRa - restart w biezacym stanie
      if (wifiState != 1) {
        logText("[PICO] Restart Wi-Fi po zmianie ustawien\n");
        wifiOff(); staFails = 0; lastStaTry = millis();
        if (wifiState == 2) startApOnly(); else startWifi();
      }
    } else if (r != wifiState) {
      if (wifiState != 1) wifiOff();
      wifiState = r;
      if (r == 0) { lastStaTry = millis(); startWifi(); }
      else if (r == 2) startApOnly();
    }
  }
  // Ponowne proby STA: pierwsze 6 co 5 min (chwilowy problem z siecia/routerem), potem co 4 h.
  // Tylko gdy nikt nie jest podlaczony do AP Pico.
  uint32_t odstep = staFails <= 6 ? 300000UL : STA_RETRY_MS;
  if (wifiState == 0 && cfg.sta && !staActive && millis() - lastStaTry > odstep && WiFi.softAPgetStationNum() == 0) {
    lastStaTry = millis();
    logf("[PICO] Ponowna proba polaczenia STA (proba %u)\n", staFails + 1);
    dnsServer.stop();
    startWifi();
  }
}

String myIp() { return staActive ? WiFi.localIP().toString() : ethUp() ? eth.localIP().toString() : WiFi.softAPIP().toString(); }   // Wi-Fi STA, Ethernet, AP
bool netEth()  { return cfg.netMode == "eth" || cfg.netMode == "oba"; }
bool netWifi() { return cfg.netMode == "wifi" || cfg.netMode == "oba"; }
bool ethUp() { return ethInit && ethP && !ethWyl && eth.connected(); }
String ethTxt() {
  if (!netEth()) return "wylaczony";
  if (!ethInit || !ethP) return String("brak modulu ") + ETH_MOD[cfg.ethMod].nazwa;
  if (eth.link() == 0) return "brak lacza (kabel)";
  if (!eth.connected()) return "brak adresu (DHCP)";
  return "IP " + eth.localIP().toString() + (cfg.ethIp.length() ? " (staly)" : " (DHCP)");
}
// ---- Port wezla TCP 4403 ----
static uint64_t upSek() { return time_us_64() / 1000000ULL; }
// Czas wlaczenia: 0 = wylacz; liczba z m / h / d (bez jednostki = godziny), max 7 dni - potem sesja wygasa
bool brCzas(String v, uint32_t& sek) {
  v.trim(); v.toLowerCase(); v.replace(" ", "");
  if (v == "0") { sek = 0; return true; }
  if (!v.length()) return false;
  char u = v[v.length() - 1]; uint32_t mn = 3600;
  if (u == 'm') mn = 60; else if (u == 'h') mn = 3600; else if (u == 'd') mn = 86400; else if (!isdigit(u)) return false;
  String num = isdigit(u) ? v : v.substring(0, v.length() - 1);
  if (!num.length() || num.length() > 6) return false;
  for (char c : num) if (!isdigit(c)) return false;
  uint64_t t = (uint64_t)num.toInt() * mn;
  if (t == 0 || t > 7ULL * 86400) return false;
  sek = (uint32_t)t; return true;
}
String brTxtCzas(uint32_t z) {                        // czas trwania: 2d 3h / 1h 20m / 15m
  return z >= 86400 ? String(z / 86400) + "d " + String((z % 86400) / 3600) + "h"
       : z >= 3600 ? String(z / 3600) + "h " + String((z % 3600) / 60) + "m" : String((z + 59) / 60) + "m";
}
String brTxt() {
  if (!brUntil) return "wylaczony";
  uint64_t now = upSek(); uint32_t zost = brUntil > now ? (uint32_t)(brUntil - now) : 0;
  String t = zost >= 86400 ? String(zost / 86400) + "d " + String((zost % 86400) / 3600) + "h"
           : zost >= 3600 ? String(zost / 3600) + "h " + String((zost % 3600) / 60) + "m" : String((zost + 59) / 60) + "m";
  if (timeFromNtp()) { time_t k = time(nullptr) + zost; struct tm tm; localtime_r(&k, &tm); char b[20];
    strftime(b, sizeof(b), zost >= 86400 ? "%Y-%m-%d %H:%M" : "%H:%M", &tm); t += String(" (do ") + b + ")"; }
  return "wlaczony, zostalo " + t + (brActive ? ", POLACZONY" : "");
}
static WiFiClient brCl;
static uint32_t brOd = 0;
static void brRozlacz(const char* why, bool wymus = false) {   // wymus: rdzen 1 juz zgasil brActive (restart wezla)
  if (!brActive && !wymus) return;
  brKoniecMs = millis() | 1;
  brKoniecApi = true;                                  // najpierw flaga: bez niej rdzen 1 moglby w tej chwili polaczyc wlasna sesje API
  brActive = false; delay(5);                          // rdzen 1 przestaje przekazywac dane
                                                       // klient (np. aplikacja) czesto nie konczy sesji API - wezel trzymalby pakiety
                                                       // "do telefonu" az do przepelnienia kolejki (ToPhone queue full)
  brCl.stop();
  flogSaved = logTotal;                                // logi wezla z sesji tylko na stronie - na flash nie (luka)
  lastApiUse = millis();                               // wezel zostal w trybie API - straznik nie restartuje USB od razu
  logf("[PICO] Port wezla 4403: rozlaczono (%s), sesja %lu min%s - wracam do zwyklej pracy\n", why,
       (unsigned long)((millis() - brOd) / 60000), (String(brLost ? ", utracono " + String((unsigned long)brLost) + " B" : "") +
       (brMqPom ? ", pominieto " + String((unsigned long)brMqPom) + " wiadomosci MQTT od aplikacji" : "") +
       ", do wezla " + String((unsigned long)brRamekUp) + " ramek, z wezla " + String((unsigned long)(brKbDown / 1024)) + " KB" +
       (brPelny ? ", bufor do aplikacji pelny " + String((unsigned long)brPelny) + "x (aplikacja/siec wolniejsza niz wezel)" : "")).c_str());
}
void brWlacz(uint32_t sek, const String& kto) {
  if (!sek) {
    brRozlacz("port wylaczony");
    if (brUntil) { brUntil = 0; logf("[PICO] Port wezla 4403 wylaczony (%s)\n", kto.c_str()); }
    return;
  }
  brUntil = upSek() + sek;
  logf("[PICO] Port wezla 4403 wlaczony (%s): %s - tylko siec lokalna\n", kto.c_str(), brTxt().c_str());
}
static bool ipPrywatne(const String& ip) {
  IPAddress a; if (!a.fromString(ip)) return false;
  return a[0] == 10 || (a[0] == 192 && a[1] == 168) || (a[0] == 172 && a[1] >= 16 && a[1] <= 31);
}
void bridgeService() {
  static uint32_t lastOdm = 0;
  if (brUntil && upSek() >= brUntil) {                 // koniec czasu: rozlaczenie i powrot do zwyklej pracy
    brRozlacz("koniec czasu"); brUntil = 0;
    logText("[PICO] Port wezla 4403 wylaczony - uplynal czas\n");
    queueLora("PICO: port wezla 4403 zamkniety (uplynal czas)", 0);
  }
  static bool slucha = false;                          // port 4403 nasluchuje tylko, gdy jest wlaczony - wylaczony jest zamkniety
  if (brUntil && !slucha) { brSrv.begin(); slucha = true; }
  else if (!brUntil && slucha) { brSrv.stop(); slucha = false; }
  WiFiClient nw = slucha ? brSrv.accept() : WiFiClient();
  if (nw) {
    String ip = nw.remoteIP().toString(); const char* odm = nullptr;
    if (!brUntil) odm = "port wylaczony (PORT_WEZLA)";
    else if (!ipPrywatne(ip)) odm = "adres spoza sieci lokalnej";
    else if (!ipDozwolone(ip)) odm = "adres spoza listy IP_DOZWOLONE";
    else if (brActive || brWezRst) odm = "port zajety przez inne polaczenie";
    else if (wezelStartuje()) odm = "wezel startuje - aplikacja polaczy sie ponownie za chwile";
    else if (fwState == 1 || seq || upActive) odm = "trwa operacja na firmware";
    if (!odm) flushLogToFlash("przed sesja 4403");     // logi sprzed sesji na flash - z sesji juz nie (luka); bufor oddany przed sesja
    if (!odm && !wspWez(WSP_4403)) odm = "bufor Pico zajety (kopia ustawien) - aplikacja polaczy sie ponownie";   // od 1.03.a
    if (odm) {
      if (millis() - lastOdm > 60000) { lastOdm = millis(); logf("[PICO] Port wezla 4403: odmowa dla %s - %s\n", ip.c_str(), odm); }
      nw.stop();
    } else {
      brCl = nw; brCl.setNoDelay(true);
      brUp.b = chunkBuf; brDown.b = chunkBuf + 16384;
      brUp.h = brUp.t = 0; brDown.h = brDown.t = 0; brLost = 0; brSt = 0; brRebootMs = 0; brMqPom = 0; brRamekUp = 0; brKbDown = 0; brPelny = 0; __dmb();
      brOd = millis(); brActive = true;
      logf("[PICO] Port wezla 4403: polaczono z %s - wlasne API Pico, raporty LoRa i straznik wstrzymane, logi wezla tylko na stronie (bez zapisu na flash)\n", ip.c_str());
    }
  }
  if (brActive && brRebootMs && millis() - brRebootMs > 1000) {   // 1 s na potwierdzenie zapisu do aplikacji, potem koniec sesji
    brRebootMs = 0; wezStartMs = millis() | 1; wezSetupMs = 0;     // do ESP-ROM i startu - odmowa nowych polaczen
    brRozlacz("wezel zapowiedzial restart - aplikacja polaczy sie ponownie po jego starcie");
    return;
  }
  if (brWezRst) {                                      // restart wezla w sesji: wezel wraca w trybie tekstowym, aplikacja
    brWezRst = false;                                  // (polaczenie TCP trwa) nie wysyla want_config - brak konfiguracji,
                                                       // logi tekstem do aplikacji, "muli". Rozlaczamy jak firmware z Wi-Fi; nowe polaczenie
                                                       // dopiero po starcie wezla (wezelStartuje) - w tym czasie dziala naprawa zaciecia USB
    brRozlacz("wezel sie zrestartowal - aplikacja polaczy sie ponownie po jego starcie", true);   // aplikacja wznowi i pobierze konfiguracje
    return;
  }
  if (!brActive) return;
  if (!brCl.connected()) { brRozlacz("klient sie rozlaczyl"); return; }
  uint8_t b[512];
  for (int k = 0; k < 8; k++) {                        // klient -> wezel
    int av = brCl.available(); uint32_t f = brUp.wolne();
    if (av <= 0 || !f) break;
    int n = brCl.read(b, (size_t)min((uint32_t)av, min((uint32_t)sizeof(b), f)));
    if (n <= 0) break;
    brUp.put(b, n);
  }
  static uint32_t brTxBlokOd = 0;
  uint32_t tb = millis();
  while (millis() - tb < 20) {
    size_t aw = brCl.availableForWrite();
    if (!aw) {
      if (!brTxBlokOd) brTxBlokOd = millis() | 1;
      if (millis() - brTxBlokOd > 3000) { brTxBlokOd = 0; brRozlacz("klient nie odbiera danych"); }
      break;                                           // okno TCP pelne - wracamy do loop(), dane czekaja w brDown (16 KB)
    }
    brTxBlokOd = 0;
    size_t lim = min(aw, (size_t)sizeof(b));
    if (lim > 1360) lim = 1360;                        // ponizej MTU 1420 WireGuard
    uint32_t n = brDown.get(b, lim);
    if (!n) break;
    crumb0(C0_BR_WRITE);
    size_t w = brCl.write(b, n);
    crumb0(C0_BRIDGE);
    brKbDown += w;
    if (w < n) { brRozlacz("blad zapisu TCP do klienta"); return; }
  }
}



// Start W5500: reset, SPI1, staly adres albo DHCP; wykrycie modulu przez begin() (rejestr wersji ukladu)
void ethKonfig(bool log) {                         // staly adres (gdy ustawiony) - przed eth.begin()
  if (!cfg.ethIp.length()) return;
  IPAddress ip, mk, gw, dn;
  ip.fromString(cfg.ethIp); mk.fromString(cfg.ethMask); gw.fromString(cfg.ethGw);
  if (!cfg.ethDns.length() || !dn.fromString(cfg.ethDns)) dn = gw;
  eth.config(ip, dn, gw, mk);
  if (log) logf("[PICO] Ethernet: staly adres %s, maska %s, brama %s, DNS %s\n", cfg.ethIp.c_str(), cfg.ethMask.c_str(), cfg.ethGw.c_str(), dn.toString().c_str());
}
// Stan lacza W5500 wprost z rejestru PHYCFGR (0x002E, blok wspolny) - dziala takze po eth.end(), bez resetu ukladu.
// -1 = nie W5500 albo odczyt niewiarygodny (bit RST musi byc 1).
// Od 0.97: predkosc lacza (AUTO / 100 / 10 Mb/s) wprost w rejestrach PHY, po uruchomieniu modulu.
// Wymuszona predkosc = half duplex: przelacznik z autonegocjacja rozpozna predkosc sam (parallel detection)
// i przyjmie half duplex - full duplex wymuszony tylko po jednej stronie dawal by niedopasowanie (bledy, straty).
String ethPredTxt() {                                  // 10 / 100 = half duplex, 11 / 101 = full duplex
  if (!cfg.ethPred) return "AUTO";
  return String(cfg.ethPred >= 100 ? "100" : "10") + " Mb/s " + ((cfg.ethPred & 1) ? "full duplex" : "half duplex");
}
void ethPredkosc(bool autoTez = false) {               // autoTez: takze AUTO wpisane wprost (powrot z wymuszonej predkosci)
  if ((!cfg.ethPred && !autoTez) || !ethP) return;
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  SPIClass& sp = cfg.ethMod == 0 ? SPI1 : SPI;
  auto ramka = [&](uint8_t b0, uint8_t b1, uint8_t b2, uint8_t d) -> uint8_t {
    sp.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(m.cs, LOW); sp.transfer(b0); sp.transfer(b1); sp.transfer(b2); uint8_t v = sp.transfer(d); digitalWrite(m.cs, HIGH);
    sp.endTransaction(); return v;
  };
  uint8_t po;
  uint32_t irq = save_and_disable_interrupts();
  if (cfg.ethMod == 0) {                              // W5500 PHYCFGR 0x2E: OPMD=1 + OPMDC
    // OPMDC: 010 = 100 HDX, 011 = 100 FDX, 000 = 10 HDX, 001 = 10 FDX (bez autonegocjacji), 111 = AUTO
    // 100 = 100 HDX z autonegocjacja (oglasza tylko 100 half - dogada sie z kazdym switchem). 1.00.a ujednolicila to
    // z W5100S (0x50, bez AN) - test 15.12: brak lacza na zwyklym porcie switcha, wiec od 1.00.c znowu 0x60.
    // W5100S nie ma trybu "AN z jedna predkoscia" - tam 100 half zostaje bez autonegocjacji.
    uint8_t v = cfg.ethPred == 100 ? 0x60 : cfg.ethPred == 101 ? 0x58 : cfg.ethPred == 10 ? 0x40 : cfg.ethPred == 11 ? 0x48 : 0x78;
    ramka(0x00, 0x2E, 0x04, v); busy_wait_us(2000);   // RST=0 - zapis trybu
    ramka(0x00, 0x2E, 0x04, v | 0x80); busy_wait_us(2000);   // RST=1 - PHY od nowa w nowym trybie
    po = ramka(0x00, 0x2E, 0x00, 0x00);
  } else {                                            // W5100S PHYCR0 0x46: 101 = 100 HDX, 111 = 10 HDX; PHYCR1 RST stosuje tryb
    ramka(0xF0, 0x00, 0x72, 0x53);                    // PHYLCKR odblokowanie
    ramka(0xF0, 0x00, 0x46, cfg.ethPred == 100 ? 0x05 : cfg.ethPred == 101 ? 0x04 : cfg.ethPred == 10 ? 0x07 : cfg.ethPred == 11 ? 0x06 : 0x00);
    uint8_t c1 = ramka(0x0F, 0x00, 0x47, 0x00);
    ramka(0xF0, 0x00, 0x47, (c1 & ~0x20) | 0x01);     // reset PHY (bez power down)
    busy_wait_us(2000);
    ramka(0xF0, 0x00, 0x72, 0x00);                    // PHYLCKR blokada
    po = ramka(0x0F, 0x00, 0x3C, 0x00);               // PHYSR0
  }
  restore_interrupts(irq);
  static int zgl = -1;                                // wpis tylko przy zmianie (nadzor Ethernetu wola to po kazdym ponownym uruchomieniu modulu)
  if (cfg.ethPred == zgl) return;
  zgl = cfg.ethPred;
  if (cfg.ethPred) logf("[PICO] Ethernet: lacze %s %s (rejestr 0x%02X)%s%s\n", cfg.ethMod == 0 && cfg.ethPred == 100 ? "ograniczone do" : "wymuszone",
                        ethPredTxt().c_str(), po,
                        (cfg.ethPred & 1) ? " - port switcha tez ustaw recznie na full, inaczej switch przyjmie half i duplex sie nie zgodzi" : "",
                        cfg.ethMod == 1 ? " - W5100S bez autonegocjacji nie ma auto-MDIX: lacze tylko z kablem krosowanym albo portem switcha z auto-MDIX" : "");
  else logText("[PICO] Ethernet: lacze AUTO (autonegocjacja) przywrocone\n");
}
// Od 1.00.a: rejestr modulu wprost po SPI (przerwania wylaczone - lwIP obsluguje modul w przerwaniu). blok: tylko W5500.
static uint8_t ethRd(uint16_t a, uint8_t blok = 0) {
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  SPIClass& sp = cfg.ethMod == 0 ? SPI1 : SPI;
  uint32_t irq = save_and_disable_interrupts();
  sp.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(m.cs, LOW);
  if (cfg.ethMod == 1) { sp.transfer(0x0F); sp.transfer(a >> 8); sp.transfer(a & 0xFF); }
  else { sp.transfer(a >> 8); sp.transfer(a & 0xFF); sp.transfer(blok << 3); }
  uint8_t v = sp.transfer(0x00);
  digitalWrite(m.cs, HIGH);
  sp.endTransaction();
  restore_interrupts(irq);
  return v;
}
// Od 1.00.a: opis lacza z rejestru PHY (predkosc, dupleks, autonegocjacja albo recznie) - do zdarzen przy kazdym adresie
// Od 1.00.c: zaraz po resecie PHY rejestr bywa jeszcze nieustalony ("lacze ?" po powrocie do AUTO) - kilka prob co 50 ms,
// a gdy dalej nic: surowa wartosc rejestru w nawiasie (diagnoza).
static uint8_t ethLaczeSur = 0;
String ethLaczeTxt1();
String ethLaczeTxt() {
  String t;
  for (int i = 0; i < 6; i++) { t = ethLaczeTxt1(); if (t != "?" || !ethInit || !ethP) break; delay(50); rp2040.wdt_reset(); }
  if (t == "?" && ethInit && ethP) { char b[24]; snprintf(b, sizeof(b), "? (rejestr 0x%02X)", ethLaczeSur); t = b; }
  return t;
}
// Od 1.00.d: AUTO, a wyszedl half duplex = partner bez autonegocjacji (port switcha ustawiony recznie) - modul wybiera
// wtedy half wedlug normy; jesli switch ma full, duplex sie nie zgadza (kolizje, bledy CRC przy wiekszym ruchu).
static void ethHalfOstrz(const String& lacze) {
  if (cfg.ethPred || lacze.indexOf("half duplex (AUTO)") < 0) return;
  logText("[PICO] Ethernet: AUTO, a lacze half duplex - port switcha prawdopodobnie ustawiony recznie; jesli tam jest full duplex, "
          "duplex sie nie zgadza (kolizje, bledy CRC) - wlacz autonegocjacje na porcie albo ustaw na nim half\n");
}
String ethLaczeTxt1() {
  if (!ethInit || !ethP) return "?";
  if (cfg.ethMod == 1) {                              // W5100S PHYSR0 0x3C: bit0 LNK, bit1 FSPD (1 = 10), bit2 FDPX (1 = half), bit5 AUTO (1 = wylaczona)
    if ((ethLaczeSur = ethRd(0x0080)) != 0x51) return "?";
    uint8_t s = ethLaczeSur = ethRd(0x003C);
    if (!(s & 0x01)) return "brak";
    return String((s & 0x02) ? "10" : "100") + " Mb/s " + ((s & 0x04) ? "half" : "full") + " duplex" +
           ((s & 0x20) ? " (recznie)" : " (AUTO)");   // od 1.00.f: tryb Pico, nie wynik negocjacji (przy recznym porcie switcha jej nie ma)
  }
  // Od 1.00.d: obecnosc modulu po rejestrze wersji (0x04), nie po PHYCFGR - wartosc 0xFF jest poprawna (AUTO zapisane
  // jako 0xF8 + lacze + 100 Mb/s + full duplex), a 1.00.c brala ja za brak odpowiedzi ("lacze ? (rejestr 0xFF)").
  if ((ethLaczeSur = ethRd(0x0039)) != 0x04) return "?";
  uint8_t s = ethLaczeSur = ethRd(0x002E);            // W5500 PHYCFGR: bit0 LNK, bit1 SPD (1 = 100), bit2 DPX (1 = full), bit6 OPMD, bity 5-3 OPMDC
  if (!(s & 0x80)) return "?";                        // RST=0: PHY w trakcie resetu
  if (!(s & 0x01)) return "brak";
  uint8_t op = (s >> 3) & 7;
  const char* tryb = (!(s & 0x40) || op == 7) ? " (AUTO)" : " (recznie)";   // OPMD=0: tryb z pinow modulu (zwykle AUTO); od 1.00.f krotko
  return String((s & 0x02) ? "100" : "10") + " Mb/s " + ((s & 0x04) ? "full" : "half") + " duplex" + tryb;
}
// Od 1.00.a: wybrany modul nie odpowiada - sprawdzenie, czy na pinach drugiego modulu jest uklad WIZnet (rejestr wersji).
// Tylko informacja w zdarzeniach i LoRa; ustawienie zmienia uzytkownik. Piny drugiego modulu zwalniane po sprawdzeniu.
void ethInnyModul() {
  int inny = cfg.ethMod == 0 ? 1 : 0;
  const EthPiny& m = ETH_MOD[inny];
  if (ethPinZajety(cfg.rstPin, inny)) return;        // pin resetu wezla na pinach drugiego modulu - nie ruszamy
  if (inny == 0) { SPI1.setSCK(m.sck); SPI1.setTX(m.mosi); SPI1.setRX(m.miso); SPI1.begin(); }
  else { SPI.setSCK(m.sck); SPI.setTX(m.mosi); SPI.setRX(m.miso); SPI.begin(); }
  SPIClass& sp = inny == 0 ? SPI1 : SPI;
  pinMode(m.cs, OUTPUT); digitalWrite(m.cs, HIGH);
  pinMode(m.rst, OUTPUT); digitalWrite(m.rst, LOW); delay(50); digitalWrite(m.rst, HIGH); delay(150);
  sp.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(m.cs, LOW);
  if (inny == 1) { sp.transfer(0x0F); sp.transfer(0x00); sp.transfer(0x80); }   // W5100S VERR 0x0080
  else { sp.transfer(0x00); sp.transfer(0x39); sp.transfer(0x00); }              // W5500 VERSIONR 0x0039
  uint8_t v = sp.transfer(0x00);
  digitalWrite(m.cs, HIGH);
  sp.endTransaction();
  sp.end();
  pinMode(m.cs, INPUT); pinMode(m.rst, INPUT);
  if (v != (inny == 1 ? 0x51 : 0x04)) {
    logf("[PICO] Ethernet: na pinach drugiego modulu (%s) tez brak ukladu (odczyt 0x%02X) - sprawdz zasilanie i polaczenia\n", m.nazwa, v);
    return;
  }
  logf("[PICO] Ethernet: wykryto %s - w ustawieniach wybrany jest %s; zmien \"Modul Ethernet\" na stronie i zapisz\n", m.nazwa, ETH_MOD[cfg.ethMod].nazwa);
  queueLora(String("PICO: Ethernet - podlaczony jest ") + (inny == 1 ? "W5100S (HAT)" : "W5500-mini") + ", a w ustawieniach inny modul - zmien ustawienie", 120000);
}
int ethPhyLink() {
  if (cfg.ethMod == 1 && e51) {                       // W5100S (HAT): sterownik nie zglasza lacza - rejestr PHYSR0 (0x003C) wprost po SPI0
    const EthPiny& m = ETH_MOD[1];
    auto rd = [&](uint16_t a) -> uint8_t {
      SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
      digitalWrite(m.cs, LOW);
      SPI.transfer(0x0F); SPI.transfer(a >> 8); SPI.transfer(a & 0xFF);   // ramka W5100S: 0x0F = odczyt, adres 16 bit
      uint8_t v = SPI.transfer(0x00);
      digitalWrite(m.cs, HIGH);
      SPI.endTransaction();
      return v;
    };
    uint32_t irq = save_and_disable_interrupts();     // lwIP obsluguje modul w przerwaniu - nie wchodzimy mu w srodek ramki
    uint8_t ver = rd(0x0080), ph = rd(0x003C);
    restore_interrupts(irq);
    if (ver != 0x51) return -1;                       // VERR W5100S = 0x51; inna wartosc - odczyt niepewny
    return ph & 0x01;                                 // bit LNK: 1 = lacze jest
  }
  if (cfg.ethMod != 0 || !e55) return -1;
  const EthPiny& m = ETH_MOD[0];
  pinMode(m.cs, OUTPUT);
  SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(m.cs, LOW);
  SPI1.transfer(0x00); SPI1.transfer(0x2E); SPI1.transfer(0x00);   // adres 0x002E, blok wspolny, odczyt, tryb VDM
  uint8_t v = SPI1.transfer(0x00);
  digitalWrite(m.cs, HIGH);
  SPI1.endTransaction();
  if (!(v & 0x80) || v == 0xFF) return -1;
  return v & 0x01;
}
// Od 0.97.m: tryb bez INT - biblioteka odpytuje modul z timera; domyslnie co 20 ms (strona mulila). Krotszy okres przez
// funkcje rdzenia arduino-pico (LwipEthernet). Ustawiane przed eth.begin(), tylko gdy INT wylaczone.
void lwipPollingPeriod(int ms) __attribute__((weak));   // weak: brak funkcji w rdzeniu = adres 0, nie blad kompilacji
static const int ETH_ODPYT_MS = 5;

// Od 0.97.l (W5100S), od 1.00.c takze W5500: flagi przerwan modulu inne niz od gniazd (IR bity 7-4: 0x80 konflikt IP,
// 0x40 ICMP cel nieosiagalny, 0x20 PPPoE, 0x10 W5500: magic packet; W5100S IR2: WOL). Maskujemy je w IMR (nie ruszaja
// linii INT) i kasujemy zapisem 1 - kontrola co 30 s. Modul w trybie MACRAW (IP robi lwIP na Pico) i tak podglada ruch
// i sam ustawia te flagi, wiec to informacja o sieci, nie blad Pico. Przy "cel nieosiagalny" modul zapamietuje adres
// i port, ktorych dotyczyl ICMP (UIPR/UPORTR) - idzie do wpisu. Wpis: 3 pierwsze od startu, potem najwyzej raz na 6 h;
// liczniki w raporcie zasobow co 3 h.
static uint32_t ethFlNieos = 0, ethFlInne = 0, ethFlWpisy = 0;
void ethFlagi(bool start) {
  if (!ethInit || !ethP) return;
  const bool w51 = cfg.ethMod == 1;
  if (w51 && !e51) return;
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  SPIClass& sp = w51 ? SPI : SPI1;
  auto tr = [&](uint16_t a, bool zapis, uint8_t d) -> uint8_t {   // W5100S: 0x0F czyt. / 0xF0 zapis; W5500: blok wspolny 0
    sp.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(m.cs, LOW);
    if (w51) { sp.transfer(zapis ? 0xF0 : 0x0F); sp.transfer(a >> 8); sp.transfer(a & 0xFF); }
    else { sp.transfer(a >> 8); sp.transfer(a & 0xFF); sp.transfer(zapis ? 0x04 : 0x00); }
    uint8_t v = sp.transfer(d); digitalWrite(m.cs, HIGH);
    sp.endTransaction(); return v;
  };
  auto rd = [&](uint16_t a) -> uint8_t { return tr(a, false, 0x00); };
  auto wr = [&](uint16_t a, uint8_t d) { tr(a, true, d); };
  const uint16_t aUip = w51 ? 0x002A : 0x0028, aUpo = w51 ? 0x002E : 0x002C;
  uint8_t uip[4] = {0, 0, 0, 0}; uint16_t upo = 0;
  uint32_t irq = save_and_disable_interrupts();       // lwIP obsluguje modul w przerwaniu - nie wchodzimy mu w srodek ramki
  uint8_t ver = w51 ? rd(0x0080) : rd(0x0039), imr = rd(0x0016), ir = rd(0x0015), imr2 = 0, ir2 = 0;
  bool ok = w51 ? ver == 0x51 : ver == 0x04;
  if (ok) {
    if (w51) { imr2 = rd(0x0021); ir2 = rd(0x0020); }
    if (ir & 0x40) { for (int i = 0; i < 4; i++) uip[i] = rd(aUip + i); upo = (uint16_t)(rd(aUpo) << 8) | rd(aUpo + 1); }
    if (imr & 0xF0) wr(0x0016, imr & 0x0F);           // zostaja tylko przerwania gniazd (W5500: IMR i tak 0x00)
    if (w51 && imr2) wr(0x0021, 0x00);
    if (ir & 0xF0) wr(0x0015, ir & 0xF0);             // kasowanie: zapis 1
    if (w51 && ir2) wr(0x0020, ir2);
  }
  restore_interrupts(irq);
  if (!ok) return;
  const char* mod = w51 ? "W5100S" : "W5500";
  static bool imrRaz = false;                         // od 1.00.i: wpis tylko przy pierwszym uruchomieniu modulu po starcie Pico,
  const bool imrInne = (imr & 0xF0) || imr2;          // pozniej (ponowne podniesienie interfejsu) tylko gdy trzeba bylo cos zamaskowac
  if (start && w51 && (!imrRaz || imrInne)) {
    imrRaz = true;
    logf("[PICO] #P030 %02X|%02X|%02X|%02X|%s\n", imr, imr2, ir, ir2,
         imrInne ? " - przerwania inne niz gniazd zamaskowane" : "");
  }
  if (ir & 0x40) { ethFlNieos++; ir &= ~0x40; }        // od 1.06.b: "cel nieosiagalny" w MACRAW (IP modulu 0.0.0.0) dotyczy ruchu lwIP
                                                      // (np. odnowienie DHCP) - tylko licznik w raporcie zasobow, bez wpisu #P031
  ir &= 0x7F;                                         // od 1.00.e: konflikt IP (0x80) kasowany po cichu - w MACRAW modul ma IP 0.0.0.0,
                                                      // wiec kazda sonda ARP (nadawca 0.0.0.0) wyglada na konflikt; flaga bez znaczenia
  if (!(ir & 0xF0) && !ir2) return;
  if ((ir & 0x30) || ir2) ethFlInne++;
  static uint32_t tLog = 0;
  if (ethFlWpisy >= 3 && tLog && millis() - tLog < 6 * 3600000UL) return;
  ethFlWpisy++; tLog = millis() | 1;
  String t;
  if (ir & 0x40) {
    char b[64]; snprintf(b, sizeof(b), "ICMP cel nieosiagalny %u.%u.%u.%u port %u", uip[0], uip[1], uip[2], uip[3], upo);
    if (t.length()) t += ", ";
    t += b;
  }
  if ((ir & 0x30) || ir2) { if (t.length()) t += ", "; t += "inne"; }
  logf("[PICO] #P031 %s|%s|%02X|%s|%lu|%lu|%s\n",
       mod, t.c_str(), ir, ir2 ? (String(" IR2 0x") + String(ir2, HEX)).c_str() : "", (unsigned long)ethFlNieos,
       (unsigned long)ethFlInne, ethFlWpisy == 3 ? "; kolejne wpisy najwyzej co 6 h, liczniki w raporcie zasobow" : "");
}
// Od 1.00.c: liczniki flag do raportu zasobow co 3 h (pusto, gdy zadnej nie bylo)
String ethFlagiTxt() {
  if (!ethFlNieos && !ethFlInne) return "";
  return "; Ethernet flagi: ICMP nieosiagalny " + String(ethFlNieos) + ", inne " + String(ethFlInne);
}
bool ethBeginT() {                                    // begin() z pomiarem - dlugie blokuje petle (watchdog 8 s)
  uint32_t t0 = millis(); bool ok = eth.begin(); uint32_t d = millis() - t0;
  if (cfg.ethInt) gpio_pull_up(ETH_MOD[cfg.ethMod].irq);
  if (ok) { ethPredkosc(); ethFlagi(true); }   // modul po begin() od nowa - tryb lacza ponownie
  if (d > 500) logf("[PICO] #P032 %lu\n", (unsigned long)d);
  return ok;
}
// DIAGNOSTYKA TYMCZASOWA (od 1.02.j, do usuniecia): surowe rejestry PHY i wersji przy zgloszonym braku lacza -
// czy lacze naprawde padlo (PHY bez LNK, wersja OK), czy to zly odczyt SPI (wersja nie ta / 0x00 / 0xFF).
String ethPhyDiag() {
  auto jeden = [&]() -> String {
    uint8_t ph = 0, ver = 0;
    uint32_t irq = save_and_disable_interrupts();
    if (cfg.ethMod == 1 && e51) {
      const EthPiny& m = ETH_MOD[1];
      auto rd = [&](uint16_t a) -> uint8_t { SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0)); digitalWrite(m.cs, LOW);
        SPI.transfer(0x0F); SPI.transfer(a >> 8); SPI.transfer(a & 0xFF); uint8_t v = SPI.transfer(0x00); digitalWrite(m.cs, HIGH); SPI.endTransaction(); return v; };
      ver = rd(0x0080); ph = rd(0x003C);
    } else if (cfg.ethMod == 0 && e55) {
      const EthPiny& m = ETH_MOD[0];
      auto rd = [&](uint16_t a) -> uint8_t { SPI1.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0)); digitalWrite(m.cs, LOW);
        SPI1.transfer(a >> 8); SPI1.transfer(a & 0xFF); SPI1.transfer(0x00); uint8_t v = SPI1.transfer(0x00); digitalWrite(m.cs, HIGH); SPI1.endTransaction(); return v; };
      ver = rd(0x0039); ph = rd(0x002E);
    }
    restore_interrupts(irq);
    char b[24]; snprintf(b, sizeof(b), "PHY %02X/wer %02X", ph, ver); return String(b);
  };
  String r = jeden(); for (int i = 0; i < 3; i++) { delay(20); r += ", " + jeden(); }
  return r + (cfg.ethMod == 0 ? " (W5500: wer 04 = SPI OK, PHY bit0 = LNK, bit7 = rejestr wazny)" : " (W5100S: wer 51 = SPI OK, PHY bit0 = LNK)");
}
// Nadzor Ethernetu (rdzen 0, co 2 s): brak kabla = interfejs wylaczony (adres i trasa zapomniane, odpowiedzi nie gina);
// powrot kabla = interfejs od nowa (DHCP od poczatku); lacze bez adresu przez 30 s = DHCP od nowa. Zdarzenia o wszystkim.
void ethService() {
  static uint32_t tSpr = 0, tBezAdr = 0, tRestart = 0, tProba = 0, tProbaB = 0; static int pLink = -2; static bool pAdr = false, pierwszy = true, proba = false; bool& wyl = ethWyl;
  if (!ethInit || !ethP || millis() - tSpr < 2000) return;
  tSpr = millis();
  { static uint32_t t51 = 0; if (!ethWyl && millis() - t51 >= 30000) { t51 = millis(); ethFlagi(false); } }   // od 0.97.l, W5500 od 1.00.c
  if (wyl) {                                           // interfejs wylaczony po utracie lacza - czekamy na kabel
    if (millis() - tProba < 3000) return;
    tProba = millis();
    int lk = ethPhyLink();                             // W5500: rejestr PHY wprost po SPI (mikrosekundy, bez begin())
    if (lk == -1 || (lk == 0 && cfg.ethMod == 1)) {  // nieczytelny rejestr albo W5100S po end() (PHY moze nie raportowac): proba przez begin() co 30 s
      if (!proba) { if (millis() - tProbaB < 30000) return; tProbaB = millis(); proba = true;
                    eth.config(IPAddress(), IPAddress(), IPAddress(), IPAddress()); ethBeginT(); return; }
      int l2 = eth.link(); if (l2 == -1) l2 = ethPhyLink();
      if (l2 != 1 && !eth.connected()) { if (millis() - tProbaB > 4000) { eth.end(); proba = false; } return; }
      proba = false;
      if (cfg.ethIp.length()) { eth.end(); ethKonfig(false); ethBeginT(); }
    } else if (lk != 1) return;
    else { ethKonfig(false); ethBeginT(); }
    wyl = false;
    pLink = 1; pAdr = false; tBezAdr = tRestart = millis();
    logText(cfg.ethIp.length() ? "[PICO] Ethernet: lacze jest - interfejs wlaczony (staly adres)\n" : "[PICO] Ethernet: lacze jest - interfejs wlaczony, pytam DHCP\n");
    return;
  }
  int lk = eth.link(); bool adr = eth.connected();
  if (lk == -1) lk = ethPhyLink();                    // W5100S: lacze z rejestru PHY
  if (pierwszy) { pierwszy = false; pLink = lk; pAdr = adr; tBezAdr = tRestart = millis(); }
  if (lk == 0) {                                       // brak kabla: adres i trasa znikaja (eth.end), odpowiedzi ida inna droga
    logf("[PICO] Ethernet: brak lacza (kabel odlaczony / switch wylaczony)%s - interfejs wylaczony\n", adr ? ", adres zapomniany" : "");
    logf("[PICO] #P033 %s|%lu|%s\n", ethPhyDiag().c_str(),   // DIAGNOSTYKA TYMCZASOWA
         usbRestMs ? (unsigned long)((millis() - usbRestMs) / 1000) : 0UL, heltecMounted ? "tak" : "nie");
    eth.end(); wyl = true; tProba = millis(); pLink = 0; pAdr = false;
    return;
  }
  pLink = lk;
  if (adr != pAdr) {
    if (adr) {
      String lz = ethLaczeTxt();
      logf("[PICO] Ethernet: adres %s%s, lacze %s\n", eth.localIP().toString().c_str(), cfg.ethIp.length() ? " (staly)" : (" (DHCP" + ethDzierzawaTxt() + ")").c_str(),
           lz.c_str());
      ethHalfOstrz(lz);
      if (!timeFromNtp()) { setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset(); NTP.begin("ntp.task.gda.pl", "pool.ntp.org"); }
    } else logText("[PICO] Ethernet: adres utracony\n");
    pAdr = adr;
  }
  if (adr) tBezAdr = millis();
  else if (millis() - tBezAdr > 30000 && millis() - tRestart > 30000) {   // lacze jest, adresu brak - DHCP od nowa
    tRestart = tBezAdr = millis();
    logText(cfg.ethIp.length() ? "[PICO] Ethernet: ponowne uruchomienie interfejsu\n" : "[PICO] Ethernet: ponawiam DHCP\n");
    eth.end(); ethKonfig(false);
    if (!ethBeginT()) logText("[PICO] Ethernet: modul nie odpowiada po ponownym uruchomieniu\n");
  }
}
// Tryb sieci "eth": Ethernet glowny, Wi-Fi zapasowe. Ethernet bez adresu 60 s -> Wi-Fi (wg ustawien STA/AP);
// Ethernet z adresem stabilnie 30 s -> zastepcze Wi-Fi wylaczone. W danej chwili jedna droga do sieci (bez dwoch
// adresow w tej samej podsieci). Tryb "oba" - bez zmian, oba interfejsy stale.
void ethZapasService() {
  static uint32_t tZmiana = 0; static bool pUp = true, pierwszy = true;
  if (cfg.netMode != "eth" || !ethInit) return;
  bool up = ethUp() && !ethAwaria;                  // od 0.97.s: adres bez dzialajacej sieci (straznik) = Ethernet niedostepny
  if (pierwszy || up != pUp) { pierwszy = false; pUp = up; tZmiana = millis(); if (!ethAwaria) return; }
  if (!up && !wifiZapas && wifiState == 1 && (ethAwaria || millis() - tZmiana > 60000)) {   // awaria ze straznika: od razu (60 s juz minelo)
    wifiZapas = true;
    logText(ethAwaria ? "[PICO] Ethernet: siec nie dziala mimo resetu modulu (straznik) - wlaczam Wi-Fi zapasowe\n"
                      : "[PICO] Ethernet niedostepny od 60 s - wlaczam Wi-Fi zapasowe\n");
    queueLora("PICO: Ethernet niedostepny - dzialam przez Wi-Fi zapasowe", 0);
    wifiReq = 0;
  } else if (up && wifiZapas && wifiState == 0 && millis() - tZmiana > 30000) {
    wifiZapas = false;
    // od 1.00.i: trasa domyslna z powrotem na Ethernet. Biblioteka przejmuje ja tylko, gdy zadnej nie ma - w czasie
    // Wi-Fi zapasowego trase domyslna mialo Wi-Fi, a po jego wylaczeniu nie zostawala zadna: brama (ta sama podsiec)
    // odpowiadala, ale internet (mail TLS, NTP, MQTT) nie - az do restartu Pico (test rpc 16.12: 4 nieudane maile)
    eth.setDefault();
    logf("[PICO] Ethernet wrocil (IP %s) - Wi-Fi zapasowe wylaczam\n", eth.localIP().toString().c_str());
    queueLora("PICO: Ethernet wrocil, IP " + eth.localIP().toString() + " - Wi-Fi zapasowe wylaczone", 0);
    wifiReq = 1;
  }
}
// ---- Od 0.97.s: straznik Ethernetu ----
// Test rpc 0.97.r (XIAO, W5100S): w trakcie odbioru pakietu siec stanela, a program pracowal dalej (komendy LoRa,
// zdarzenia, watchdog karmiony) - strona i skrypt bez polaczenia az do wylaczenia zasilania. Adres zostal, wiec nadzor
// Ethernetu (lacze, DHCP) nic nie widzial, a Wi-Fi zapasowe wlacza sie tylko bez adresu.
// Teraz: ping bramy co 60 s, tylko przez interfejs Ethernet (nie przez Wi-Fi zapasowe). Odbior pakietu stoi 30 s -> test od razu.
// 3 razy bez odpowiedzi (co 15 s - chwilowa przerwa, np. restart routera, nie robi alarmu) i brama nie odpowiada tez na ARP -> diagnoza ukladu do zdarzen, reset modulu (RST),
// Ethernet od nowa (DHCP). Dalej bez odpowiedzi 60 s po resecie -> awaria: Wi-Fi zapasowe (ethZapasService);
// kolejny reset modulu najwczesniej po 10 min. Brama odpowiada na ARP, a na ping nie (zapora routera) -> dalej test przez ARP.
// Zakleszczony lwIP zatrzyma test na blokadzie - wtedy watchdog zrestartuje Pico ze sladem "straznik Ethernetu".
static volatile int8_t ethPingOdp = -1;
static volatile uint16_t ethPingSeq = 0;
static const uint16_t ETH_PING_ID = 0xC0DE;
static u8_t ethPingCb(void*, struct raw_pcb*, struct pbuf* p, const ip_addr_t*) {
  if (p->len < 20) return 0;
  uint16_t hl = (((const uint8_t*)p->payload)[0] & 0x0F) * 4;           // dlugosc naglowka IP
  if (p->len < hl + sizeof(struct icmp_echo_hdr)) return 0;
  const struct icmp_echo_hdr* e = (const struct icmp_echo_hdr*)((const uint8_t*)p->payload + hl);
  if (ICMPH_TYPE(e) != ICMP_ER || e->id != ETH_PING_ID || e->seqno != lwip_htons(ethPingSeq)) return 0;
  ethPingOdp = 1; pbuf_free(p); return 1;
}
static bool ethPing(IPAddress gw, uint32_t tmo) {
  netif* nf = eth.nf(); if (!nf) return false;
  const int N = 16, L = sizeof(struct icmp_echo_hdr) + N;
  struct raw_pcb* pcb = raw_new(IP_PROTO_ICMP); if (!pcb) return false;
  raw_recv(pcb, ethPingCb, nullptr); raw_bind(pcb, IP_ADDR_ANY); raw_bind_netif(pcb, nf);   // tylko przez Ethernet
  struct pbuf* p = pbuf_alloc(PBUF_IP, L, PBUF_RAM);
  if (!p) { raw_remove(pcb); return false; }
  struct icmp_echo_hdr* e = (struct icmp_echo_hdr*)p->payload;
  ICMPH_TYPE_SET(e, ICMP_ECHO); ICMPH_CODE_SET(e, 0); e->chksum = 0; e->id = ETH_PING_ID; e->seqno = lwip_htons(++ethPingSeq);
  for (int i = 0; i < N; i++) ((uint8_t*)e)[sizeof(struct icmp_echo_hdr) + i] = 'a' + i;
  e->chksum = inet_chksum(e, L);
  ip_addr_t a; memset(&a, 0, sizeof(a)); ip_addr_set_ip4_u32_val(a, gw.v4());
  ethPingOdp = -1;
  raw_sendto(pcb, p, &a); pbuf_free(p);
  uint32_t t0 = millis();
  while (ethPingOdp < 0 && millis() - t0 < tmo) { sys_check_timeouts(); delay(2); }
  raw_remove(pcb);
  return ethPingOdp > 0;
}
static bool ethArp(IPAddress gw) {                    // brama odpowiada na zapytanie ARP (kazdy router, bez wzgledu na zapore)
  netif* nf = eth.nf(); if (!nf) return false;
  ip4_addr_t a; ip4_addr_set_u32(&a, gw.v4());
  { LWIPMutex m; etharp_cleanup_netif(nf); etharp_request(nf, &a); }   // tablica ARP od nowa: wpis tylko z biezacej odpowiedzi
  uint32_t t0 = millis();
  while (millis() - t0 < 1500) {
    delay(20);
    LWIPMutex m; struct eth_addr* ea; const ip4_addr_t* ip;
    if (etharp_find_addr(nf, &a, &ea, &ip) >= 0) return true;
  }
  return false;
}
static void ethNaprawa() {                            // reset modulu (RST) i Ethernet od nowa (adres staly albo DHCP)
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  eth.end();
  pinMode(m.rst, OUTPUT); digitalWrite(m.rst, LOW); delay(50); digitalWrite(m.rst, HIGH); delay(150);
  ethKonfig(false);
  if (!ethBeginT()) logText("[PICO] Ethernet: modul nie odpowiada po resecie (straznik)\n");
}
void ethStraz() {
  static uint32_t tNast = 0, tNapr = 0, gwOst = 0; static uint8_t zle = 0; static int8_t tryb = 0;   // tryb: 0 nieznany, 1 ping, 2 ARP
  static bool resetByl = false; static uint16_t naprawy = 0;
  if (!ethInit || !ethP || ethWyl) return;            // brak lacza / interfejs wylaczony - nadzor Ethernetu (ethService)
  uint32_t t = millis();
  if (!tNast) tNast = t + 20000;                      // pierwszy test 20 s po starcie
  if (!eth.connected()) { if ((int32_t)(tNast - t) < 5000) tNast = t + 5000; return; }   // bez adresu: DHCP (ethService); test po powrocie adresu
  static uint32_t stoiOd = 0;                         // jeden test od razu na kazde zatrzymanie odbioru
  if (upActive && t - upLastMs > 30000 && upLastMs != stoiOd && !zle && (int32_t)(tNast - t) > 0) {   // odbior pakietu stoi - test od razu
    stoiOd = upLastMs; tNast = t; logText("[PICO] #P036\n");
  }
  if ((int32_t)(t - tNast) < 0) return;
  IPAddress gw = eth.gatewayIP();
  if (!gw.isSet() || !gw.v4()) { tNast = t + 60000; return; }   // bez bramy (staly adres bez bramy) - nie ma kogo pytac
  if (gw.v4() != gwOst) { gwOst = gw.v4(); tryb = 0; }  // inna brama (DHCP) - sposob testu od nowa
  crumb0(C0_ETHSTRAZ);
  bool ok = tryb == 2 ? ethArp(gw) : ethPing(gw, 1000);
  if (!ok && zle < 200) zle++;
  if (!ok && zle >= 3 && tryb != 2 && ethArp(gw)) {    // brama odpowiada na ARP, a na ping nie - siec dziala, test dalej przez ARP
    tryb = 2; ok = true;
    logf("[PICO] Ethernet: brama %s nie odpowiada na ping (zapora routera?), ale odpowiada na ARP - straznik sieci sprawdza ja przez ARP\n", gw.toString().c_str());
  }
  crumb0(C0_SIEC);
  if (ok) {
    if (!tryb) { tryb = 1; logf("[PICO] Ethernet: straznik sieci - brama %s odpowiada na ping (test co 60 s)\n", gw.toString().c_str()); }
    if (resetByl) {
      logf("[PICO] Ethernet: brama %s znow odpowiada - %lu s po resecie modulu%s\n", gw.toString().c_str(), (unsigned long)((t - tNapr) / 1000), ethAwaria ? " (koniec awarii)" : "");
      if (!ethAwaria) queueLora("PICO: Ethernet stanal - reset modulu pomogl (" + String(naprawy) + ". od startu)", 0);
    }
    zle = 0; resetByl = false; ethAwaria = false; tNast = t + 60000;
    return;
  }
  if (zle < 3) { tNast = t + 15000; return; }         // pojedyncza zgubiona odpowiedz to jeszcze nie awaria (3 proby w ok. 30 s)
  const char* jak = tryb == 2 ? "ARP" : "ping i ARP";
  if (!resetByl || t - tNapr > 600000UL) {                // reset modulu: pierwszy od razu, kolejny najwczesniej po 10 min
    if (!resetByl) logf("[PICO] Ethernet: brama %s nie odpowiada (%s) - siec stanela, adres %s zostal\n", gw.toString().c_str(), jak, eth.localIP().toString().c_str());
    naprawy++; resetByl = true; tNapr = millis();
    logf("[PICO] Ethernet: reset modulu (RST) i uruchomienie od nowa - %u. od startu Pico\n", naprawy);
    ethNaprawa();
    naprawaZapis(0, String("Ethernet: brama nie odpowiada (") + jak + ") - reset modulu, " + String(naprawy) + ". od startu");
    tNast = millis() + 15000;                          // DHCP po resecie
    return;
  }
  if (!ethAwaria && t - tNapr > 60000) {
    ethAwaria = true;
    logf("[PICO] Ethernet: brama %s dalej bez odpowiedzi %lu s po resecie modulu - awaria (kolejny reset za %lu min)\n", gw.toString().c_str(),
         (unsigned long)((t - tNapr) / 1000), (unsigned long)((600000UL - (t - tNapr)) / 60000));
  }
  tNast = t + (ethAwaria ? 60000 : 10000);
}
bool ethStart() {
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  if (ethPinZajety(cfg.rstPin, cfg.ethMod)) {
    logf("[PICO] Ethernet: pin resetu wezla GP%d koliduje z modulem %s - Ethernet nie uruchomiony (zmien pin resetu)\n", cfg.rstPin, m.nazwa);
    return false;
  }
  pinMode(m.rst, OUTPUT); digitalWrite(m.rst, LOW); delay(50); digitalWrite(m.rst, HIGH); delay(150);   // od 0.97.q: 50 ms (bylo 5)
  if (!ethP) {
    // od 0.97.o: obiekt statyczny (rdzen 6.5.0 zabrania new; dziala tez na 6.3.2) w funkcji (tworzony raz, przy pierwszym uruchomieniu, nigdy usuwany)
    if (cfg.ethMod == 1) { SPI.setSCK(m.sck); SPI.setTX(m.mosi); SPI.setRX(m.miso); static Wiznet5100lwIP o51(m.cs, SPI, cfg.ethInt ? m.irq : -1); e51 = &o51; }
    else { SPI1.setSCK(m.sck); SPI1.setTX(m.mosi); SPI1.setRX(m.miso); static Wiznet5500lwIP o55(m.cs, SPI1, cfg.ethInt ? m.irq : -1); e55 = &o55; }
    // od 0.97: przerwanie INT mozna wylaczyc (odpytywanie modulu) - watchdogi XIAO w przerwaniu pinow (IO_IRQ_BANK0, blokada lwIP)
  }
  eth.spi(cfg.ethSpi * 1000000);
  hostUstaw(); WiFi.setHostname(hostN);               // nazwa w DHCP dla Ethernetu (biblioteka bierze wspolna nazwe)
  bool odpSzybko = !cfg.ethInt && lwipPollingPeriod;  // od 0.97.m
  if (odpSzybko) lwipPollingPeriod(ETH_ODPYT_MS);
  logf("[PICO] Ethernet: SPI %d MHz, %s, lacze %s\n", cfg.ethSpi, cfg.ethInt ? "przerwanie INT" : odpSzybko ? (String("bez INT (odpytywanie co ") + ETH_ODPYT_MS + " ms)").c_str() : "bez INT (odpytywanie co 20 ms - brak lwipPollingPeriod w rdzeniu)",
       ethPredTxt().c_str());
  ethKonfig(true);
  ethMacUstaw();                                      // od 1.00.h: staly MAC (patrz ethMacUstaw)
  logf("[PICO] Ethernet: MAC %s (%s)\n", macEthText(ethMacB).c_str(), cfg.ethMacTryb == 2 && cfg.ethMac.length() ? "wlasny" : cfg.ethMacTryb == 1 ? "losowy - nowy przy kazdym starcie Pico, adres z DHCP moze sie zmieniac" : "staly z identyfikatora Pico");
  if (!eth.begin()) { logf("[PICO] Ethernet: nie wykryto modulu %s\n", m.nazwa); ethInnyModul(); return false; }
  ethInit = true;
  ethPredkosc();                                      // od 0.97: AUTO / 100 / 10 Mb/s
  ethFlagi(true);                                     // od 0.97.l (W5100S), od 1.00.c oba moduly
  lwipCtx = (async_context_threadsafe_background_t*)__getEthernetContext();   // od 0.97.n
  if (cfg.ethInt) gpio_pull_up(m.irq);                // od 0.97: pin INT nie wisi w powietrzu (RP2350 domyslnie podciaga w dol), np. w resecie modulu
  // Od 1.00.b: przerwanie pinow (INT modulu -> obsluga lwIP i kontekstu async) ponizej priorytetu przerwan timera.
  // Debugger (14-15.12) pokazal zakleszczenie: przy oddaniu blokady lwIP w przerwaniu pinow SDK uruchamia process_under_lock,
  // ktore probuje dodac alarm do domyslnej puli (16 miejsc); pula pelna (free_head -1, alarm_id -1), bo zuzyte alarmy
  // (m.in. sleep rdzenia 1) zwalnia dopiero przerwanie timera TIMER0_IRQ_3 - a przy rownym priorytecie (0x80) nie moze
  // ono przerwac obslugi pinow -> petla bez konca -> watchdog. Nizszy priorytet pinow pozwala timerowi zwolnic alarmy.
  if (cfg.ethInt) {
    irq_set_priority(IO_IRQ_BANK0, 0xC0);
    logf("[PICO] #P037 %02X|%02X\n",
         irq_get_priority(IO_IRQ_BANK0), irq_get_priority(TIMER0_IRQ_3));
  }
  // Od 1.00.g: najpierw fizyczne lacze (rejestr PHY), dopiero potem adres. Switch ze Spanning Tree trzyma port 15-30 s
  // w stanach listening/learning (lacze jest, ramki nie przechodza) - 1.00.f czekala 15 s na ADRES i przy wymuszonej
  // predkosci brala brak adresu za brak lacza (niepotrzebny powrot do AUTO), a w trybie eth wlaczala Wi-Fi zapasowe.
  auto lacze = []() -> bool { int l = eth.link(); if (l == -1) l = ethPhyLink(); return l == 1; };
  uint32_t t0 = millis();
  while (!lacze() && millis() - t0 < 15000) { delay(100); rp2040.wdt_reset(); }
  if (!lacze() && cfg.ethPred) {                      // od 0.97: wymuszona predkosc bez lacza (np. przelacznik bez 10 Mb/s) - powrot do AUTO na stale
    logf("[PICO] Ethernet: brak lacza przy wymuszonym %s - ustawienie zmienione na AUTO%s\n", ethPredTxt().c_str(),
         cfg.ethMod == 1 ? " (W5100S bez autonegocjacji nie ma auto-MDIX: potrzebny kabel krosowany albo port switcha z auto-MDIX)"
                         : " (sprawdz ustawienie portu na switchu)");
    queueLora("PICO: Ethernet bez lacza przy " + ethPredTxt() + " - wrocilem do AUTO, sprawdz port na switchu", 120000);
    cfg.ethPred = 0; saveSettings(); ethPredkosc(true);
    t0 = millis();
    while (!lacze() && millis() - t0 < 15000) { delay(100); rp2040.wdt_reset(); }
  }
  if (!lacze()) { logf("[PICO] Ethernet: modul %s jest, ale brak lacza w 15 s (kabel / switch) - dziala dalej w tle\n", m.nazwa); return false; }
  t0 = millis();                                      // lacze jest - na adres do 45 s (STP + DHCP)
  while (!eth.connected() && millis() - t0 < 45000) { delay(100); rp2040.wdt_reset(); }
  if (!eth.connected()) { logf("[PICO] Ethernet: lacze jest, ale brak adresu w 45 s (DHCP / Spanning Tree na switchu) - dziala dalej w tle\n"); return false; }
  if (millis() - t0 > 10000) logf("[PICO] Ethernet: adres dopiero po %lu s od lacza - switch ma prawdopodobnie Spanning Tree bez szybkiego portu (PortFast)\n",
                                  (unsigned long)((millis() - t0) / 1000));
  { String lz = ethLaczeTxt();
    logf("[PICO] Ethernet polaczony: IP %s%s, lacze %s\n", eth.localIP().toString().c_str(), cfg.ethIp.length() ? "" : (" (DHCP" + ethDzierzawaTxt() + ")").c_str(),
         lz.c_str());
    ethHalfOstrz(lz); }
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
  NTP.begin("ntp.task.gda.pl", "pool.ntp.org");
  NTP.waitSet([]() { rp2040.wdt_reset(); }, 5000);
  { char b[24]; nowStr(b, sizeof(b)); logf("[PICO] Czas z NTP: %s\n", timeFromNtp() ? b : "brak odpowiedzi serwera"); }
  return true;
}

// Od 0.97.r: osobny stos rdzenia 1 (8 KB ze sterty) - rdzen 0 dostaje 8 KB (SCRATCH_X + SCRATCH_Y) zamiast 4 KB.
// Bez tego rdzen 0 mial tylko 4 KB: mail (TLS) w obsludze /fw_begin + LittleFS + przerwanie lwIP przepelnialy stos
// w strone stosu rdzenia 1 (HardFault 0.97.q: IBUSERR PC 0x04000004 w przerwaniu sieci; wczesniej Heltec: rdzen 1 INVSTATE).
bool core1_separate_stack = true;
static const uint32_t STOS_WZOR = 0xA5A5A5A5u;
static const uint32_t STOS0_DOL = 0x20080000u, STOS0_GORA = 0x20082000u;   // __StackLimit / __StackTop (RP2350, SCRATCH_X+Y) - z .elf
static void stos0Maluj() {                            // na starcie: wolna czesc stosu rdzenia 0 wypelniona wzorem (pomiar zapasu)
  uint32_t sp; asm volatile("mov %0, sp" : "=r"(sp));
  if (sp <= STOS0_DOL + 512 || sp > STOS0_GORA) return;   // inny uklad pamieci - bez malowania
  for (volatile uint32_t* p = (volatile uint32_t*)STOS0_DOL; (uint32_t)p < sp - 256; p++) *p = STOS_WZOR;
}
uint32_t stos0Wolne() {                               // najmniejszy zapas stosu rdzenia 0 od startu (B)
  const volatile uint32_t* p = (const volatile uint32_t*)STOS0_DOL;
  while ((uint32_t)p < STOS0_GORA && *p == STOS_WZOR) p++;
  return (uint32_t)p - STOS0_DOL;
}
void setup() {
  stos0Maluj();                   // od 0.97.r: pomiar zapasu stosu rdzenia 0
  strazSnapshot();                // od 0.91: probki straznika i HardFault sprzed restartu - zanim cokolwiek je nadpisze
  if (FUNKCJA_POWMAN) pmEarlyBoot();   // POWMAN: czy to pobudka ze snu (przed wszystkim, co dotyka rejestrow POWMAN)
  // od 1.07.b: pierwszy start z podzialem na 3 - duzy FS ma nowy rozmiar i zostalby sformatowany przy montowaniu, zanim Pico
  // zobaczy znacznik aktualizacji i kopie ustawien wezla. Odczyt starego duzego FS (stara geometria, bez formatowania) i odtworzenie.
  // Po konwersji stara geometria juz sie nie montuje (inna liczba blokow w superbloku), wiec to dziala tylko raz.
  if (UKLAD3) {
    FS StDuzy = FS(FSImplPtr(new littlefs_impl::LittleFSImpl(&_FS_start, (uint32_t)(0x103FE000u - (uintptr_t)&_FS_start), 256, 4096, 4)));
    StDuzy.setConfig(LittleFSConfig(false));
    if (StDuzy.begin()) {
      size_t kopN = 0; bool upd = StDuzy.exists(PICO_BIN); String lora;
      { File k = StDuzy.open("/kopia.bin", "r"); if (k) { if (k.size() <= CHUNK_MAX) kopN = k.read(chunkBuf, k.size()); k.close(); } }
      { File l = StDuzy.open(PICO_LORA_FLAG, "r"); if (l) { lora = l.readString(); l.close(); } }
      StDuzy.end();
      if (LittleFS.begin()) {
        if (kopN) { File k = LittleFS.open("/kopia.bin", "w"); if (k) { k.write(chunkBuf, kopN); k.close(); } memset(chunkBuf, 0, kopN); }
        if (upd) { File u = LittleFS.open(PICO_BIN, "w"); if (u) { u.print("1"); u.close(); } }   // dalej zwykla sciezka "po aktualizacji Pico"
        if (lora.length()) { File l = LittleFS.open(PICO_LORA_FLAG, "w"); if (l) { l.print(lora); l.close(); } }
      }
    }
  }
  if (!LittleFS.begin()) { logText("[PICO] LittleFS nie dal sie zamontowac - FORMATOWANIE (ustawienia utracone)\n");
                           LittleFS.format(); LittleFS.begin(); }
  {                                                   // maly LittleFS na koncu obszaru programu - tylko gdy program sie nie naklada
    uint8_t* maly = MALY_START;
    bool miejsce = UKLAD3 || !&__flash_binary_end || &__flash_binary_end <= maly;
    if (!UKLAD3) logText("[PICO] UWAGA: program skompilowany ze STARYM podzialem flasha (1MB/3MB) - w IDE wybierz Flash Size \"4MB (Sketch: 1MB, FS: 2.875MB, cfg: 128KB)\"\n");
    if (!miejsce) logf("[PICO] Program Pico za duzy (%lu KB) - maly FS wylaczony, ustawienia i zdarzenia w duzym LittleFS\n",
                       (unsigned long)((&__flash_binary_end - (uint8_t*)XIP_BASE) / 1024));
    else if (MalyFS.begin() || (MalyFS.format() && MalyFS.begin())) {
      malyOk = true;
      if (UKLAD3 && !MalyFS.exists("/settings.txt")) {   // od 1.07.a: jednorazowe przeniesienie ze starego malego FS (64 KB pod duzym FS)
        uint8_t* st = &_FS_start - MALY_FS_ROZM_STARY;
        if (&__flash_binary_end && &__flash_binary_end > st)
          logText("[PICO] Ustawien nie da sie przeniesc ze starego miejsca - program je nadpisal (pominieto wersje 1.07.a) - ustawienia domyslne albo kopia z duzego FS\n");
        else {
          FS Stary = FS(FSImplPtr(new littlefs_impl::LittleFSImpl(st, MALY_FS_ROZM_STARY, 256, 4096, 4)));
          Stary.setConfig(LittleFSConfig(false));       // bez automatycznego formatowania starego miejsca
          if (Stary.begin() && Stary.exists("/settings.txt")) {
            int ile = 0;
            for (const char* fn : MALY_PLIKI) {
              if (!strcmp(fn, "/settings.tmp") || !Stary.exists(fn)) continue;
              File z = Stary.open(fn, "r"), d = MalyFS.open(fn, "w"); bool ok = z && d;
              static uint8_t b[512]; int n; while (ok && (n = z.read(b, sizeof(b))) > 0) ok = d.write(b, n) == (size_t)n;
              if (z) z.close(); if (d) d.close();
              if (ok) ile++; else MalyFS.remove(fn);
            }
            Stary.end();
            logf("[PICO] Podzial flasha na 3 partycje: ustawienia przeniesione na partycje na koncu flasha (%d plikow; stare miejsce zostaje nietkniete)\n", ile);
          } else logText("[PICO] Podzial flasha na 3 partycje: w starym miejscu brak ustawien - start z kopii w duzym FS albo domyslnych\n");
        }
      }
      for (const char* fn : MALY_PLIKI) {             // jednorazowe przeniesienie z duzego FS (ustawienia zostaja tez jako kopia)
        if (MalyFS.exists(fn) || !LittleFS.exists(fn) || !strcmp(fn, "/settings.tmp")) continue;
        File z = LittleFS.open(fn, "r"), d = MalyFS.open(fn, "w");
        if (z && d) {
          if (z.size() > 12288) z.seek(z.size() - 12288);   // zdarzenia: tylko koncowka (maly FS ma 64 KB)
          static uint8_t b[512]; int n; while ((n = z.read(b, sizeof(b))) > 0) d.write(b, n);
        }
        if (z) z.close(); if (d) d.close();
        if (strcmp(fn, "/settings.txt")) LittleFS.remove(fn);
        logf("[PICO] Maly FS: przeniesiono %s\n", fn);
      }
    } else logText("[PICO] Maly FS nie dal sie zamontowac - ustawienia i zdarzenia w duzym LittleFS\n");
  }
  // Znacznik sprzetowy "switched core power-down" w chip_reset NIE kasuje sie przy zwyklym restarcie - po jednej pobudce
  // kazdy kolejny restart (aktualizacja, przycisk) wygladalby jak pobudka. Pobudka = znacznik + plik stanu zapisany tuz przed snem.
  if (pmWoke && !LittleFS.exists(PM_STATE_PATH)) { pmWoke = false; pmByPin = pmByTimer = false; }
  switch (rp2040.getResetReason()) {
    case RP2040::PWRON_RESET:    bootReason = "wlaczenie zasilania"; porNowy = true; break;
    case RP2040::RUN_PIN_RESET:  bootReason = "pin RUN"; break;
    case RP2040::SOFT_RESET:     bootReason = "programowy"; break;
    case RP2040::WDT_RESET:      bootReason = watchdog_hw->scratch[2] == PLANNED_MAGIC ? "restart na zadanie (strona/skrypt/LoRa/BOOTSEL)"
                                            : watchdog_hw->scratch[2] == PLANNED_WIP ? "restart na zadanie (watchdog w trakcie zapisu logow przed restartem)" : "WATCHDOG"; break;
    case RP2040::DEBUG_RESET:    bootReason = "debugger"; break;
    case RP2040::GLITCH_RESET:   bootReason = "GLITCH (zaklocenie zasilania)"; break;
    case RP2040::BROWNOUT_RESET: bootReason = "BROWNOUT (spadek napiecia!)"; break;
    default:                     bootReason = "nieznany"; break;
  }
  // od 1.02.t: po HardFault / assert RP2350 potrafi zglosic restart jako "wlaczenie zasilania" - to nie byl zanik zasilania
  if ((strazRam.magic == STRAZ_MAGIC && strazRam.hfMagic == HF_MAGIC) || asRam.magic == AS_MAGIC) {
    bootReason = asRam.magic == AS_MAGIC ? "assert w programie (restart przez watchdog, szczegoly nizej)" : "HardFault - twardy blad procesora (restart przez watchdog, szczegoly nizej)";
    porNowy = false;
  }
  if (pmWoke) bootReason = pmByPin ? "wybudzenie z POWMAN (pin GP14)" : pmByTimer ? "wybudzenie z POWMAN (timer)" : "wybudzenie z POWMAN";
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();  // czas polski - takze dla czasu z sieci LoRa
  logf("[PICO] Wersja programu Pico: %s (kompilacja %s)\n", PICO_WYSW, PICO_BLD_TAG + 8);   // od 0.97.f: kompilacja przy kazdym starcie (adres.py porownuje z .elf)
  logf("[PICO] Przyczyna startu: %s\n", bootReason);
  bool naZadanie = rp2040.getResetReason() == RP2040::WDT_RESET && (watchdog_hw->scratch[2] == PLANNED_MAGIC || watchdog_hw->scratch[2] == PLANNED_WIP);
  const uint32_t strazRaw = watchdog_hw->scratch[6], strazLr = watchdog_hw->scratch[7];   // slad straznika sprzed restartu (od 0.86)
  const uint32_t strazPc = strazRaw & ~0x0FC00000u, strazIrqK = (strazRaw >> 22) & 0x3Fu;   // od 0.87: bity 22-27 = przerwanie
  watchdog_hw->scratch[6] = 0; watchdog_hw->scratch[7] = 0;
  watchdog_hw->scratch[2] = 0;
  {                                                   // petla restartow: 3 niezlecone restarty z watchdoga z rzedu -> bez zewnetrznego flasha
    uint32_t r = watchdog_hw->scratch[5], n = (r >> 16) == 0xB007u ? (r & 0xFFFFu) : 0;
    n = (rp2040.getResetReason() == RP2040::WDT_RESET && !naZadanie) ? n + 1 : 0;
    watchdog_hw->scratch[5] = 0xB0070000u | (n & 0xFFFFu);
    xfAwaryjnie = n >= 3;
  }
  sesjePrzywroc(naZadanie || rp2040.getResetReason() == RP2040::SOFT_RESET);   // sesje sprzed planowanego restartu (zanik zasilania = brak)
  if (rp2040.getResetReason() == RP2040::WDT_RESET && !naZadanie && !pmWoke) {
    logText("[PICO] *** START PO RESTARCIE Z WATCHDOGA ***\n");
    if (watchdog_hw->scratch[1] == CRUMB_MAGIC) {
      uint32_t c = watchdog_hw->scratch[0] & 0xFF, x = watchdog_hw->scratch[0] >> 8;
      if ((watchdog_hw->scratch[3] & 0xFFFF0000u) == 0xC0DE0000u) { uint32_t z = watchdog_hw->scratch[3] & 0x1F, su = (watchdog_hw->scratch[3] >> 5) & 0x3F;
        logf("[PICO] Rdzen 0 (siec) w tym czasie: %s%s%s\n", z < sizeof(C0_NAZWY) / sizeof(C0_NAZWY[0]) ? C0_NAZWY[z] : "?",
             z == C0_STRONA ? ", adres " : "", z == C0_STRONA ? (su < STRONY_N ? STRONY[su] : "?") : "");
        if (asRam.magic == AS_MAGIC) logText("[PICO] #P038\n");   // od 1.02.o
        else if (strazKopiaOk && strazKopia.hfMagic == HF_MAGIC) logText("[PICO] #P039\n");   // od 0.97.i
        else logf("[PICO] Przyczyna watchdoga: %s\n", (watchdog_hw->scratch[3] & 0x8000u) ? "rdzen 1 (USB) przestal pracowac - rdzen 0 dzialal dalej" : "rdzen 0 (siec) stanal");
        if (watchdog_hw->scratch[3] & 0x1000u)   // od 0.97.t
          logText("[PICO] #P040\n");
        else if (watchdog_hw->scratch[3] & 0x6000u)
          logf("[PICO] #P041 %s\n",
               (watchdog_hw->scratch[3] & 0x2000u) ? "reset kontrolera USB i restart rdzenia 1" : "reset kontrolera USB"); }
      logf("[PICO] Ostatni krok przed zawieszeniem: %s%s\n",
           c < sizeof(CRUMB_NAMES) / sizeof(CRUMB_NAMES[0]) ? CRUMB_NAMES[c] : "?",
           x ? (String(", komenda ") + String(x)).c_str() : "");
    }
    if (strazObszar(strazPc & ~1u))                   // od 0.86: adres z przerwania zegarowego
      logf("[PICO] #P042 %08lX|%s|%08lX|%08lX|%08lX\n",
           (unsigned long)strazPc, strazObszar(strazPc & ~1u), (unsigned long)strazLr, (unsigned long)strazPc, (unsigned long)(strazLr & ~1u));
    else logf("[PICO] #P043 %08lX\n", (unsigned long)strazRaw);
    if (strazObszar(strazPc & ~1u)) {                 // od 0.87: czy rdzen 0 byl wtedy w obsludze przerwania - i ktorego
      char n[96]; strazIrqNazwa(strazIrqK, n, sizeof(n));
      logf("[PICO] Straznik rdzenia 0: %s\n", n);
    }
    if (!strazKopiaOk) logf("[PICO] #P044 %08lX|%lu|%lu|%08lX\n",
                            (unsigned long)strazKopia.magic, (unsigned long)strazKopia.i0, (unsigned long)strazKopia.i1, (unsigned long)(uintptr_t)&strazRam);   // od 0.97.b
    strazPokaz(0, "przed restartem", false);         // od 0.91: cala seria probek (widac petle, nie jeden punkt)
    if (strazKopiaOk) {                               // od 0.97.e: adresy powrotu ze stosu rdzenia 0 (lancuch wywolan)
      String l = "[PICO] Straznik rdzenia 0 - stos (adresy powrotu, od wierzchu):";
      int ile = 0;
      for (int j = 0; j < 24; j++) { uint32_t w = strazKopia.stos0[j];
        if ((w & 1u) && w >= 0x10000000u && w < 0x10400000u) { l += " " + hex8(w); ile++; } }
      logText((l + (ile ? "" : " brak") + "\n").c_str());
    }
    strazPokaz(1, "przed restartem", false);         // od 0.93: rdzen 1 (USB)
  }
  else logText("[PICO] Normalny start\n");
  if (strazKopiaOk && strazKopia.hfMagic == HF_MAGIC) hfPokaz();   // od 0.92: twardy blad procesora przed restartem
  if (asRam.magic == AS_MAGIC) {                       // od 1.02.o: assert przed restartem
    char p[40], f[32], w[48];
    for (size_t i = 0; i < sizeof(p); i++) p[i] = asRam.plik[i]; p[sizeof(p) - 1] = 0;
    for (size_t i = 0; i < sizeof(f); i++) f[i] = asRam.fn[i]; f[sizeof(f) - 1] = 0;
    for (size_t i = 0; i < sizeof(w); i++) w[i] = asRam.war[i]; w[sizeof(w) - 1] = 0;
    logf("[PICO] #P045 %lu|%s|%lu|%s|%s|%08lX\n",
         (unsigned long)asRam.rdzen, p, (unsigned long)asRam.linia, f[0] ? f : "?", w[0] ? w : "?", (unsigned long)asRam.lr);
    asRam.magic = 0;
  }
  if (strazKopiaOk && strazKopia.lw1N) {               // od 0.97.n: rdzen 1 z blokada lwIP przed restartem
    String t = "[PICO] DIAG: przed restartem rdzen 1 trzymal blokade lwIP: " + String(strazKopia.lw1N) + " probek; PC/LR:";
    for (int j = 0; j < 4; j++) if (strazKopia.lw1Pc[j]) t += " " + hex8(strazKopia.lw1Pc[j] & ~0x0FC00000u) + "/" + hex8(strazKopia.lw1Lr[j]);
    logText((t + "\n").c_str());
  }
  if (pmWoke) logText("[PICO] Start po glebokim snie POWMAN\n");
  else if (rp2040.getResetReason() == RP2040::PWRON_RESET || rp2040.getResetReason() == RP2040::BROWNOUT_RESET)
    bootReportWanted = true;                                 // raport o wlaczeniu zasilania (bootReportService)
  crumb(CR_IDLE);

  if (fsP("/reset.why").exists("/reset.why")) { logf("[PICO] Ustawienia domyslne przywrocone wczesniej: %s\n", readFileStr("/reset.why").c_str());
                                       fsP("/reset.why").remove("/reset.why"); }
  bool updNie = false;
  { String oczek = readFileStr(UPD_OCZEK); oczek.trim();   // czy po aktualizacji dziala nowy program (znacznik kompilacji)
    if (fsP(UPD_OCZEK).exists(UPD_OCZEK)) {
      fsP(UPD_OCZEK).remove(UPD_OCZEK);
      if (oczek.length() && oczek != String(PICO_BLD_TAG + 8)) {
        logf("[PICO] *** UWAGA: aktualizacja Pico NIE zostala wgrana - dziala poprzedni program (kompilacja %s, plik mial %s). Wyslij aktualizacje jeszcze raz ***\n", PICO_BLD_TAG + 8, oczek.c_str());
        queueLora("PICO: BLAD - aktualizacja Pico nie wgrana, dziala poprzedni program. Wyslij ponownie", 120000);
        LittleFS.remove(PICO_LORA_FLAG); updNie = true;
      }
    } }
  if (LittleFS.exists(PICO_BIN)) {                   // po aktualizacji programu Pico: czysty LittleFS, ustawienia zostaja
    loadSettings();
    String hist = readFileStr(NODE_INFO_PATH), loraOld = readFileStr(PICO_LORA_FLAG);
    size_t kopN = 0;                                   // od 1.03.a: kopia ustawien wezla przez RAM (chunkBuf jeszcze wolny)
    { File k = LittleFS.open("/kopia.bin", "r"); if (k) { if (k.size() <= CHUNK_MAX) kopN = k.read(chunkBuf, k.size()); k.close(); } }
    LittleFS.format(); LittleFS.begin();
    if (kopN) { File k = LittleFS.open("/kopia.bin", "w"); bool ok = k && k.write(chunkBuf, kopN) == kopN; if (k) k.close();
                memset(chunkBuf, 0, kopN); if (!ok) LittleFS.remove("/kopia.bin"); }
    saveSettings();
    if (loraOld.length()) queueLora(loraOld == PICO_WYSW ? String("PICO: wgrane ponownie ") + PICO_WYSW + " (nowa kompilacja), ustawienia zachowane"   // od 1.00.i
                                                         : String("PICO: zaktualizowane ") + loraOld + " -> " + PICO_WYSW + ", ustawienia zachowane", 120000);
    resetNodeAfterUpdate = true; picoUpdBoot = true;
    { File r = LittleFS.open(NODE_RST_PATH, "w"); if (r) { r.print("1"); r.close(); } }   // przetrwa restart Pico przed resetem wezla                     // wezel pamieta tryb API sprzed aktualizacji - reset = swiezy start i logi
    if (hist.length() && !malyOk) { File h = LittleFS.open(NODE_INFO_PATH, "w"); if (h) { h.print(hist); h.close(); } }
    if (!updNie) logf("[PICO] Program Pico zaktualizowany do wersji %s (kompilacja %s) - duzy LittleFS sformatowany od nowa (ustawienia i zdarzenia na malym zostaja)\n", PICO_WYSW, PICO_BLD_TAG + 8);
  }
  { String t = readFileStr(ETAP_PATH); t.trim();          // dziennik etapow flashowania - odczyt jeszcze bez rdzenia 1
    int p1 = t.indexOf('|'), p2 = t.indexOf('|', p1 + 1);
    if (p1 > 0 && p2 > p1) {
      etapStart = t.substring(0, p1).toInt(); etapStartProba = t.substring(p1 + 1, p2).toInt();
      int p3 = t.indexOf('|', p2 + 1);                      // od 0.87: czwarte pole = tryb (starsze dzienniki bez niego)
      strncpy(etapStartCzas, t.substring(p2 + 1, p3 > p2 ? p3 : t.length()).c_str(), sizeof(etapStartCzas) - 1);
      if (p3 > p2) strncpy(etapStartTryb, t.substring(p3 + 1).c_str(), sizeof(etapStartTryb) - 1);
      etapPkgOk = fsP(PKG_OK_PATH).exists(PKG_OK_PATH);
      logf("[PICO] Dziennik flashowania: przerwany etap %d (%s), dotychczasowe ponowienia %d, pakiet na Pico: %s\n", etapStart,
           etapStart == 1 ? "zapis obrazow" : "konfiguracja", etapStartProba, etapPkgOk ? "jest" : "BRAK");
    } else if (t.length()) logText("[PICO] Dziennik flashowania nieczytelny - pomijam\n");
  }
  nlInit();
  mailWczytaj(); plytkaWczytaj();
  fsReady = true;
  if (LittleFS.exists(NODE_RST_PATH)) resetNodeAfterUpdate = true;   // reset wezla po aktualizacji Pico - obowiazkowy, do skutku
  pmOn = FUNKCJA_POWMAN && LittleFS.exists(PM_FLAG_PATH);
  if (FUNKCJA_POWMAN) pmLoadState();
  loadPkgMode();
  pinMode(LED_BUILTIN, OUTPUT);

  loadSettings();
  if (ustPrzeniesione) { saveSettings(); ustPrzeniesione = false; }   // zmiana przy przejsciu na nowa wersje - zapis na stale
  rstPinIdle();                   // pin resetu wezla w stanie nieaktywnym od startu
  ethPinyWczesnie();               // od 0.97.q: modul Ethernet w resecie, piny w znanym stanie az do ethStart
  if (xfAwaryjnie) logText("[PICO] *** 3 restarty z watchdoga z rzedu krotko po starcie - ZEWNETRZNY FLASH WYLACZONY AWARYJNIE (wlacza go test-zew-flash albo zlecony restart) ***\n");
  else xfWykryj();                // zewnetrzny flash SPI na GP4-7 (jesli jest)
  xfUstaw("start"); pkgUstalGdzie(); pkgSlot1Uzupelnij();   // od 1.06.d: pusty slot 1 po aktualizacji Pico - pakiet ze slotu 2   // system plikow na ukladzie: montowanie / formatowanie / test (ZEW_FLASH = AUTO)
  loadPkgMode();                  // od 1.05.d: tryb pakietu dopiero po montowaniu zewnetrznego flasha (pakiet na ukladzie - wczesniej pusty)
  mailWczytaj(); mailStanOk = true;      // stan wysylki logow mailem z miejsca logow (na ukladzie - po jego starcie)
  if (xfStan == 1 && XfFS.exists(PKG_TMP)) { XfFS.remove(PKG_TMP); logText("[PICO] Usunieto niedokonczony odbior pakietu (plik tymczasowy) - poprzedni pakiet bez zmian\n"); }
  if (fsP(PKG_PATH).exists(PKG_PATH) && !fsP(PKG_OK_PATH).exists(PKG_OK_PATH) && !etapStart) {   // przerwany odbior (np. zanik zasilania)
    uint32_t r = 0; { File f = fsP(PKG_PATH).open(PKG_PATH, "r"); if (f) { r = f.size(); f.close(); } }
    pkgUsunWszedzie(); if (slot2Jest()) slotyZamien(); loadPkgMode();
    logf("[PICO] Usunieto niekompletny pakiet (%lu KB, odbior przerwany) - wyslij go ponownie\n", (unsigned long)(r / 1024));
  }
  if (etapStart && !etapPkgOk && fsP(PKG_OK_PATH).exists(PKG_OK_PATH)) {   // przerwane flashowanie: pakiet na zewnetrznym flashu widac dopiero po jego starcie
    etapPkgOk = true; logText("[PICO] Dziennik flashowania: pakiet jest na zewnetrznym flashu - dokonczenie mozliwe\n");
  }
  strazStart();                   // od 0.86: probkowanie PC/LR rdzenia 0 co 10 ms (slad dla watchdoga)
  rp2040.wdt_begin(8000);         // wczesniej: laczenie STA moze trwac do 30 s (karmione w petli)
  core1Beat = millis();
  vsysService(true);              // napiecie zasilania przed wlaczeniem Wi-Fi
  bool ethOk = netEth() ? ethStart() : false;     // Ethernet tylko w trybie eth / oba (domyslnie wylaczony)
  if (netWifi()) startWifi();
  else if (cfg.netMode == "eth" && !ethOk) {       // Ethernet nie dziala - awaryjnie Wi-Fi wg ustawien AP/STA
    logText("[PICO] Tryb sieci: eth, ale Ethernet niedostepny - awaryjnie wlaczam Wi-Fi\n");
    startWifi(); wifiZapas = true;
  } else {                        // "brak" albo "eth" z dzialajacym Ethernetem: Wi-Fi wylaczone
    wifiState = 1;
    logf("[PICO] Tryb sieci: %s - Wi-Fi wylaczone (awaryjnie: komenda LoRa WLACZ_PICO albo WLACZ_TRYB_AP)\n", cfg.netMode.c_str());
    if (cfg.netMode == "brak") ethPowerDown(true);  // od 0.97: modul Ethernet na plytce uspiony (PHY wylaczony) - pomiar pradu samego Pico
  }

  server.collectHeaders("If-None-Match", "Cookie", "X-Sid", "X-Auth-Token", "X-Klient", "X-Licznik", "X-Podpis", "X-Chunk-SHA", "X-Total-Size", "X-Total-CRC", "X-Offset", "X-Chunk-CRC", "X-Time", "X-Target", "X-Plytka", "X-Plytka-Hw", "X-Tresc");
  server.on("/", []() { c0Strona();                              // strona glowna: adres spoza listy dostaje tylko odmowe
    String ip = klientIp();
    if (!ipDozwolone(ip)) { ipOdmowa(ip); server.sendHeader("Connection", "close"); server.send(403, "text/plain", "Adres IP " + ip + " niedozwolony"); return; }
    if (!cfg.strona) { server.sendHeader("Connection", "close"); server.send(403, "text/plain; charset=utf-8", "Strona Pico wylaczona (LoRa STRONA:WL wlacza). Skrypt dziala."); return; }
    handleRoot(false); });
  server.on("/p", []() { c0Strona();                             // pelna strona (po zalogowaniu)
    String ip = klientIp();
    if (!ipDozwolone(ip)) { ipOdmowa(ip); server.sendHeader("Connection", "close"); server.send(403, "text/plain", "Adres IP " + ip + " niedozwolony"); return; }
    if (!cfg.strona) { server.sendHeader("Connection", "close"); server.send(403, "text/plain; charset=utf-8", "Strona Pico wylaczona"); return; }
    if (!sesjaZCiastka()) {                          // bez zalogowania tylko strona logowania
      server.sendHeader("Location", "/?s=0", true); server.sendHeader("Connection", "close"); server.send(302, "text/plain", ""); return; }
    handleRoot(true); });
  server.on("/l.js", []() { c0Strona();                          // logowanie i kryptografia (wspolne dla obu stron, przegladarka trzyma w pamieci)
    if (!ipDozwolone(klientIp())) { server.send(403, "text/plain", "niedozwolony"); return; }
    if (server.header("If-None-Match") == "\"" PICO_VER "\"") { server.send(304); return; }   // przegladarka ma juz ten plik
    server.sendHeader("ETag", "\"" PICO_VER "\""); server.sendHeader("Cache-Control", "no-cache");
    sendGz("application/javascript; charset=utf-8", LOGJS_GZ, sizeof(LOGJS_GZ)); });
  server.on("/status",        []() { if (needAuth()) handleStatus(); });
  server.on("/log",           []() { if (needAuth()) handleLog(); });
  server.on("/picolog",       []() { if (needAuth()) handlePicoLog(); });
  server.on("/download",      []() { if (needAuth()) handleDownload(); });
  server.on("/download_pico", []() { if (needAuth()) handleDownloadPico(); });
  server.on("/download_flash", []() { if (needAuth()) handleDownloadFlash(); });
  server.on("/download_flash_gz", []() { if (needAuth()) handleDownloadFlashGz(); });
  server.on("/download_flash_zip", []() { if (needAuth()) handleDownloadFlashZip(); });
  server.on("/download_boot",  []() { if (needAuth()) handleDownloadBoot(); });
  server.on("/download_script", []() { if (needAuth()) handleDownloadScript(); });
  server.on("/settings",      HTTP_GET,  []() { if (needAuth()) handleSettingsGet(); });
  server.on("/apwez",                    []() { if (needAuth()) handleApWez(); });
  server.on("/settings",      HTTP_POST, []() { if (needAuth()) handleSettingsPost(); });
  // Akcje wymagaja hasla (X-Auth-Token) i nie dzialaja w trakcie flashowania
  auto akcja = [](uint8_t cmd, const char* opis) {
    if (!authOk()) return;
    if (pmFwOp()) { server.send(409, "text/plain", "Trwa operacja na firmware (wgrywanie, odbior pakietu, pobieranie, aktualizacja Pico) - poczekaj"); return; }   // od 0.97.q: takze odbior/pobieranie (bylo: tylko flashowanie)
    reqCmd = cmd; server.send(200, "text/plain", opis);
  };
  server.on("/reinit",   HTTP_POST, [akcja]() { akcja(4, "Restart hosta USB wykonany"); });
  server.on("/hreset",   HTTP_POST, [akcja]() { akcja(1, "Reset ESP32-S3 wykonany"); });
  server.on("/hboot",    HTTP_POST, [akcja]() { akcja(2, "ESP32-S3 przelaczony w bootloader"); });
  server.on("/chiptest", HTTP_POST, [akcja]() { akcja(5, "Test bootloadera uruchomiony - wynik w zdarzeniach Pico"); });
  if (FUNKCJA_POWMAN) server.on("/pm_off", HTTP_POST, []() { if (!authOk()) return;
    bool byl = pmOn; pmSetFlag(false); pmSleepAt = pmDeadline = 0;
    if (byl) logText("[POWMAN] Tryb POWMAN wylaczony ze strony\n");
    server.send(200, "text/plain", byl ? "Tryb POWMAN wylaczony - Pico pracuje normalnie" : "Tryb POWMAN nie byl wlaczony"); });
  server.on("/rst_test", HTTP_POST, [akcja]() { if (cfg.rstPin < 0) { server.send(400, "text/plain", "Pin resetu wylaczony (-1) - ustaw go w ustawieniach"); return; }
    akcja(8, "Impuls na pinie resetu wyslany - opis w zdarzeniach Pico"); });
  server.on("/pkg_crc",  []() { if (!needAuth()) return; pkgOstatniNa1();
    server.send(200, "text/plain", fsP(PKG_OK_PATH).exists(PKG_OK_PATH) ? readFileStr(PKG_OK_PATH) : String("")); });
  server.on("/logcollect", HTTP_POST, []() { if (!needAuth()) return;
    cfg.logOn = server.arg("on") == "1"; saveSettings();
    logf("[PICO] Zbieranie logow ESP32-S3: %s\n", cfg.logOn ? "WLACZONE" : "WYLACZONE");
    server.send(200, "text/plain", cfg.logOn ? "Zbieranie logow wlaczone" : "Zbieranie logow wylaczone (Pico dalej nasluchuje komend)"); });
  server.on("/settings_reset", HTTP_POST, []() { if (!needAuth()) return;
    if (fwState == 1) { server.send(409, "text/plain", "Trwa flashowanie"); return; }
    ustawUsun();
    { File r = fsP("/reset.why").open("/reset.why", "w"); if (r) { r.print("przycisk 'Ustawienia domyslne' na stronie"); r.close(); } }
    logText("[PICO] Przywrocono ustawienia domyslne (ze strony) - restart\n");
    picoRebootAt = millis() + 1500;
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", String("Ustawienia domyslne. Pico uruchomi sie ponownie jako AP '") + DEF_AP_SSID +
                "', haslo " + DEF_AP_PASS + ", adres http://192.168.4.1"); });
  server.on("/auth",     HTTP_POST, []() {           // stare logowanie haslem - wycofane od 0.40
    server.sendHeader("Connection", "close");
    server.send(410, "text/plain", "Logowanie haslem wycofane - odswiez strone albo zaktualizuj skrypt"); });
  // Logowanie bez wysylania hasla (od 0.40): 1) GET /hello -> sol + jednorazowe np (30 s, przypisane do IP)
  // 2) POST /auth2: nc + p = HMAC(K, "login"), gdzie K = HMAC(skrot_hasla, "K:" + np + ":" + nc); skrot = PBKDF2(haslo, sol)
  server.on("/hello",    HTTP_GET, []() {
    String ip = klientIp();
    server.sendHeader("Connection", "close");
    if (!ipDozwolone(ip)) { ipOdmowa(ip); server.send(403, "text/plain", "Adres IP " + ip + " niedozwolony"); return; }
    uint32_t b = blokadaSek(ip);
    if (b) { server.send(429, "text/plain", "Za duzo blednych hasel - sprobuj za " + String(b) + " s"); return; }
    uint8_t r[16]; for (int i = 0; i < 16; i += 4) { uint32_t x = rp2040.hwrand32(); memcpy(r + i, &x, 4); }
    String np = hexStr(r, 16);
    int w = 0; for (int i = 0; i < 8; i++) { if (hello[i].ip == ip) { w = i; break; } if (hello[i].t < hello[w].t) w = i; }
    hello[w].ip = ip; hello[w].np = np; hello[w].t = millis(); if (!hello[w].t) hello[w].t = 1;
    server.send(200, "text/plain", "sol=" + cfg.tokSol + "\nnp=" + np + "\nwer=" + PICO_VERSION + "\nid=" + cfg.picoId + "\nnazwa=" + cfg.nazwa + "\n"); });
  server.on("/auth2",    HTTP_POST, []() {
    String ip = klientIp(), kto = server.arg("k") == "skrypt" ? "skrypt" : "strona";
    server.sendHeader("Connection", "close");
    if (!ipDozwolone(ip)) { ipOdmowa(ip); server.send(403, "text/plain", "Adres IP " + ip + " niedozwolony"); return; }
    uint32_t b = blokadaSek(ip);
    if (b) { server.send(429, "text/plain", "Za duzo blednych hasel - sprobuj za " + String(b) + " s"); return; }
    String np;
    for (auto& h : hello) if (h.t && h.ip == ip) { if (millis() - h.t < 30000) np = h.np; h.ip = ""; h.np = ""; h.t = 0; }
    String nc = server.arg("nc"), pr = server.arg("p"); uint8_t tmp[32], hb[32];
    if (!np.length() || !hexBytes(nc, tmp, 16) || !hexBytes(pr, tmp, 32)) { server.send(401, "text/plain", "Brak lub wygasle powitanie - zaloguj sie ponownie"); return; }
    if (!hexBytes(cfg.tokHash, hb, 32)) { server.send(500, "text/plain", "Brak skrotu hasla"); return; }
    String m = "K:" + np + ":" + nc; uint8_t K[32], P[32], Q[32];
    hmacSha256((const char*)hb, 32, m.c_str(), m.length(), K);
    hmacSha256((const char*)K, 32, "login", 5, P);
    if (!ctEq(hexStr(P, 32), pr)) { zlaProba(ip); server.send(401, "text/plain", "Zle haslo"); return; }
    dobraProba(ip);
    Sesja* w = &sesje[0];
    for (auto& x : sesje) if (!x.id.length() || millis() - x.last >= SESJA_MS) { w = &x; break; } else if (x.last < w->last) w = &x;
    char id[33];
    for (int i = 0; i < 4; i++) snprintf(id + i * 8, 9, "%08lx", (unsigned long)rp2040.hwrand32());
    w->id = id; w->ip = ip; w->last = millis(); w->kto = kto; w->k = hexStr(K, 32); w->lic = 0; w->okno = 0;
    if (FUNKCJA_POWMAN) pmExtend();
    logf("[AUDYT] %s %s LOGIN OK\n", ip.c_str(), kto.c_str());
    hmacSha256((const char*)K, 32, "pico", 4, Q);           // dowod dla klienta, ze to prawdziwe Pico
    server.sendHeader("Set-Cookie", String("sid=") + id + "; Path=/; HttpOnly; SameSite=Strict");
    server.send(200, "text/plain", String("sid=") + id + "\npico=" + hexStr(Q, 32) + "\nstan=" + (domyslneHasla() ? "ZMIEN" : "OK") + "\n"); });
  server.on("/downgrade", HTTP_POST, []() {         // przelacznik: wlacza na 24 h albo wylacza, gdy wlaczony
    if (!authOk()) return;
    if (downgradeOk()) { downgradeUstaw(false); logText("[PICO] Downgrade wylaczony ze strony\n"); server.send(200, "text/plain", "Downgrade wylaczony"); return; }
    if (time(nullptr) < 1700000000) { server.send(409, "text/plain", "Pico nie ma czasu z NTP - nie mozna wlaczyc"); return; }
    downgradeUstaw(true); logText("[PICO] Downgrade wlaczony ze strony (24 h, jednorazowo)\n");
    server.send(200, "text/plain", "Downgrade " + downgradeTxt() + " - jedno wgranie starszej wersji (wezla albo Pico)"); });
  server.on("/mail_wyslij", HTTP_POST, []() {
    if (!authOk()) return;
    if (!mailWl()) { server.send(409, "text/plain", cfg.mailOn ? "Najpierw ustaw mail w Ustawieniach (serwer SMTP, login, haslo, odbiorca)" : "Modul maila wylaczony - wlacz go w Ustawieniach (Logi mailem: modul)"); return; }
    mailTeraz = true; mailZLory = false;
    server.send(200, "text/plain", "Wysylam logi mailem (" + mailSzacunek() + "). Wynik w zdarzeniach Pico ([MAIL]). W tym czasie Pico odpowiada 'zajete' - strona i skrypt poczekaja.");
  });
  server.on("/plytka_zgoda", HTTP_POST, []() {    // bez cel: stan; cel = nazwa firmware z pakietu -> jednorazowa zgoda na 1 h
    if (!authOk()) return;
    if (server.arg("wylacz") == "1") { bool b = plZgodaMs; plZgodaMs = 0; plZgoda[0] = 0;   // od 1.06.d: wycofanie zgody
      if (b) logText("[PICO] Kontrola plytki: zgoda na inna plytke wycofana\n");
      server.send(200, "text/plain", b ? "Zgoda na inna plytke wycofana" : "Zgody na inna plytke nie bylo"); return; }
    if (!server.arg("cel").length()) { server.send(200, "text/plain", "Kontrola plytki: " + plytkaTxt()); return; }
    String odp;
    if (!plytkaZgoda(server.arg("cel"), odp)) { server.send(409, "text/plain", "Odmowa: " + odp); return; }
    queueLora("PICO: " + odp + " (kontrola plytki, ze strony/skryptu)", 0);
    server.send(200, "text/plain", "Kontrola plytki: " + odp + " (wpis w zdarzeniach, powiadomienie LoRa). Teraz flashuj pakiet.");
  });
  server.on("/xftest", HTTP_POST, []() {            // test-zew-flash: wykrycie, test, przy wyniku OK wlaczenie ukladu
    if (!authOk()) return;
    if (upActive || fwState == 1) { server.send(409, "text/plain", "Trwa odbior pakietu albo wgrywanie - test zewnetrznego flasha pozniej"); return; }
    String w = xfTestReczny();
    server.send(xfStan == 1 ? 200 : 409, "text/plain", w);
  });
  server.on("/pkg_tresc", []() { if (!needAuth()) return;          // "nr crc_zawartosci" dla pakietow na Pico
    int o[2], n = pkgKolejnosc(o); String w;
    for (int i = 0; i < n; i++) { String t = infoLine(metaTxt(o[i]), "tresc="); if (t.length() > 6) w += String(i + 1) + " " + t.substring(6) + "\n"; }
    server.send(200, "text/plain", w); });
  server.on("/pakiety", []() { if (needAuth()) { if (server.hasArg("swiezy")) pklSwiezy = true; server.sendHeader("Connection", "close"); server.send(200, "text/plain", pakietLista(false)); } });
  server.on("/pakiet_akcja", HTTP_POST, []() {
    if (!authOk()) return;
    String odp; int r = pakietAkcjaK(server.arg("kt"), server.arg("co"), server.arg("wymus") == "1", odp);
    if (r == 1) logf("[PICO] Odmowa (%s %s): %s\n", server.arg("co").c_str(), server.arg("kt").c_str(), odp.c_str());
    server.send(r == 0 ? 200 : r == 2 ? 428 : 409, "text/plain", (r == 0 ? "Pico: " : "Odmowa: ") + odp);
  });
  server.on("/wzorzec_od_nowa", HTTP_POST, []() {      // od 1.02.l
    if (!authOk()) return;
    wzOdNowa(("strona/skrypt " + klientIp()).c_str());
    server.send(200, "text/plain", "Wzorzec startu zapomniany - Pico uczy sie z kolejnych 3 dobrych startow wezla");
  });
  server.on("/kopia_przyjmij", HTTP_POST, []() {        // od 1.03.a: obecne ustawienia wezla jako kopia (bez czekania 12 h i bez kontroli)
    if (!authOk()) return;
    if (!cfg.kopiaUst) { server.send(409, "text/plain", "Kopia ustawien wylaczona w ustawieniach"); return; }
    kopiaWymus = true; logf("[PICO] Kopia ustawien wezla: wlasciciel przyjmuje obecne ustawienia (%s) - zrzut za chwile\n", klientIp().c_str());
    server.send(200, "text/plain", "Pico zrobi kopie obecnych ustawien wezla w ciagu minuty (wynik w zdarzeniach)");
  });
  server.on("/kopia_przywroc", HTTP_POST, []() {        // od 1.04.e: ustawienia wezla z kopii (wymus=1: takze z innego modelu plytki)
    if (!authOk()) return;
    kpPewna = server.arg("pewna") == "1";
    String e = kopiaPrzywrocStart(("strona/skrypt " + klientIp()).c_str(), server.arg("wymus") == "1" ? 2 : 0); kpPewna = false;
    if (e.length()) { server.send(409, "text/plain", "Odmowa: " + e); return; }
    wlascOpMs = millis() | 1;
    server.send(200, "text/plain", "Przywracanie ustawien z kopii rozpoczete - wezel zapisze je i zrestartuje sie (wynik w zdarzeniach)");
  });
  server.on("/kopia_usun", HTTP_POST, []() {            // od 1.03.a
    if (!authOk()) return;
    kopiaUsun(("strona/skrypt " + klientIp()).c_str());
    server.send(200, "text/plain", "Kopia ustawien wezla usunieta");
  });
  server.on("/nvs_kasuj", HTTP_POST, []() {            // od 1.03.e: tryb=teraz | wgranie (znacznik na 24 h) | nie (zdjecie znacznika); bez trybu: stan
    if (!authOk()) return;
    String t = server.arg("tryb"); uint32_t o, l, z; String er;
    if (t == "nie") { nvsWgrMs = 0; logText("[PICO] Znacznik kasowania NVS przy wgraniu zdjety\n"); server.send(200, "text/plain", "Znacznik kasowania NVS zdjety"); return; }
    if (t != "teraz" && t != "wgranie") { server.send(200, "text/plain", nvsWgr() ? "NVS zostanie skasowane przy najblizszym wgraniu (do 24 h)" : "Znacznik kasowania NVS nieustawiony"); return; }
    if (t == "wgranie") { nvsWgrMs = millis() | 1; logText("[PICO] Znacznik: kasowanie NVS przy najblizszym wgraniu (24 h)\n");   // polozenie NVS z pakietu w chwili wgrania
      server.send(200, "text/plain", "NVS zostanie skasowane przy najblizszym wgraniu (24 h, jednorazowo)"); return; }
    if (!nvsGdzie(o, l, z, er)) { server.send(409, "text/plain", "Odmowa: " + er); return; }
    if (fwState == 1 || upActive || awTrwa() || reqCmd || cdcIdx == 0xFF) { server.send(409, "text/plain", "Odmowa: wezel niedostepny albo trwa inna operacja"); return; }
    reqCmd = 11; server.send(200, "text/plain", "Kasuje NVS wezla (okolo 30 s) - wynik w zdarzeniach Pico");
  });
  server.on("/awaria_stop", HTTP_POST, []() {           // od 1.03.a
    if (!authOk()) return;
    if (!awTrwa()) { server.send(200, "text/plain", "Tryb awaryjny nie trwa"); return; }
    awStop(("strona/skrypt " + klientIp()).c_str());
    server.send(200, "text/plain", "Tryb awaryjny przerwany - standardowe procedury wracaja");
  });
  server.on("/napr_odblokuj", HTTP_POST, []() {         // od 1.02.k: potwierdzenie - autonaprawa moze znow wgrac pakiet
    if (!authOk()) return;
    naprOdblokuj(("strona/skrypt " + klientIp()).c_str());
    server.send(200, "text/plain", "Limit wgran autonaprawy zdjety");
  });
  server.on("/pakiet_usun", HTTP_POST, []() {
    if (!authOk()) return;
    pkgOstatniNa1(); String odp; bool ok = pakietUsun(odp);
    server.send(ok ? 200 : 409, "text/plain", (ok ? "Pico: " : "Odmowa: ") + odp);
  });
  server.on("/wezel_zapomnij", HTTP_POST, []() {
    if (!authOk()) return;
    if (fwState == 1 || upActive) { server.send(409, "text/plain", "Trwa operacja na firmware - sprobuj pozniej"); return; }
    wezelZapomnij(); cfg.wezelOk = false; saveSettings();
    server.send(200, "text/plain", "Zapomniano wezel. Pico odczyta nowy wezel przy nastepnym polaczeniu z API.");
  });
  server.on("/logout",   HTTP_POST, []() {
    String sid = sidZCiastka();
    for (auto& x : sesje) if (x.id.length() && sid.length() == 32 && ctEq(sid, x.id)) {
      x.id = ""; logf("[AUDYT] %s %s WYLOGOWANIE\n", klientIp().c_str(), x.kto.c_str()); }
    server.sendHeader("Set-Cookie", "sid=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "Wylogowano"); });
  server.on("/fw_begin", HTTP_POST, handleFwBegin);
  server.on("/fw_chunk", HTTP_POST, handleFwChunkDone, handleFwChunkData);
  server.on("/fw_end",   HTTP_POST, handleFwEnd);
  server.on("/fw_flash",  HTTP_POST, handleFwFlash);
  server.on("/fw_status", []() { if (needAuth()) handleFwStatus(); });
  server.on("/cfg_send",  HTTP_POST, handleCfgSend);
  server.on("/info",      []() { if (needAuth()) handleInfo(); });
  server.on("/ap_off", HTTP_POST, []() {             // koniec tymczasowego AP (jak WYLACZ_TRYB_AP z LoRa)
    if (!needAuth()) return;
    logText("[PICO] Strona: koniec tymczasowego trybu AP\n");
    server.send(200, "text/plain", "OK - powrot do trybu z ustawien");
    wifiReq = 0;
  });
  server.on("/pico_reboot", HTTP_POST, []() {
    if (!authOk()) return;
    if (fwState == 1) { server.send(409, "text/plain", "Trwa flashowanie/konfiguracja - restart zablokowany"); return; }
    logText("[PICO] Restart Pico na zadanie\n");
    flushLogToFlash("restart Pico");
    picoRebootAt = millis() + 700;
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "Restart Pico za chwile");
  });
  // Captive portal: telefony/Windows sprawdzaja internet pod roznymi adresami - przekieruj na strone Pico
  server.onNotFound([]() {
    server.sendHeader("Location", String("http://") + myIp() + "/", true);
    server.sendHeader("Connection", "close");
    server.send(302, "text/plain", "");
  });
  server.begin();
  if (!cfg.strona) logText("[PICO] Strona WWW wylaczona - dziala tylko skrypt (LoRa STRONA:WL wlacza)\n");

  core1Beat = millis();
  rp2040.wdt_begin(8000);
}

// =========================================================================
// POWMAN - gleboki sen Pico (stan P1.7: rdzenie, SRAM i XIP bez zasilania). Wybudzenie = pelny start Pico.
// Wzorowane na pico-sdk hardware_powman (BSD-3). Zrodla wybudzenia: timer AON (LPOSC) i poziom wysoki na GP14.
// =========================================================================
bool pmActive() { return pmOn; }
static inline void pmW(volatile uint32_t* r, uint32_t v) { *r = POWMAN_PASSWORD_BITS | (v & 0xffff); }
static inline void pmSet(volatile uint32_t* r, uint32_t b) { hw_set_bits(r, POWMAN_PASSWORD_BITS | b); }
static inline void pmClr(volatile uint32_t* r, uint32_t b) { hw_clear_bits(r, POWMAN_PASSWORD_BITS | b); }
static void pmScr(int i, uint32_t v16) { pmW(&powman_hw->scratch[i], v16 & 0xffff); }
static uint32_t pmScrGet(int i) { return powman_hw->scratch[i] & 0xffff; }
static uint64_t pmGetMs() {
  uint32_t hi = powman_hw->read_time_upper, lo;
  while (true) { lo = powman_hw->read_time_lower; uint32_t h2 = powman_hw->read_time_upper; if (h2 == hi) break; hi = h2; }
  return ((uint64_t)hi << 32) | lo;
}
static void pmSetFlag(bool on) {
  pmOn = on;
  if (on) { File f = LittleFS.open(PM_FLAG_PATH, "w"); if (f) { f.print("1"); f.close(); } pmScr(7, 0); }
  else LittleFS.remove(PM_FLAG_PATH);
}
// Pierwsza rzecz w setup(): czy to pobudka z POWMAN i czym; wylaczenie zrodel wybudzenia
void pmEarlyBoot() {
  pmDiagRst = powman_hw->chip_reset; pmDiagWhy = powman_hw->last_swcore_pwrup; pmDiagScr = powman_hw->scratch[0];
  if (pmScrGet(0) == PM_MAGIC || (pmDiagRst & POWMAN_CHIP_RESET_HAD_SWCORE_PD_BITS)) {
    pmWoke = true;
    uint32_t why = powman_hw->last_swcore_pwrup;
    pinMode(PM_WAKE_PIN, INPUT_PULLDOWN);
    pmByTimer = why & 0x40;
    pmByPin = (why & 0x1E) || (!pmByTimer && digitalRead(PM_WAKE_PIN));
    if (pmScrGet(0) == PM_MAGIC) {
    uint32_t t0 = pmScrGet(3) | (pmScrGet(4) << 16);
    pmSleptMs = (uint32_t)pmGetMs() - t0;
    pmPlanSec = pmScrGet(5) | (pmScrGet(6) << 16);
    pmCycle = pmScrGet(7);
    uint32_t unix0 = pmScrGet(1) | (pmScrGet(2) << 16);
    if (unix0 > 1700000000UL) { struct timeval tv = { (time_t)(unix0 + pmSleptMs / 1000), 0 }; settimeofday(&tv, nullptr); }
    }
    pmScr(0, 0);
  }
  pmClr(&powman_hw->timer, POWMAN_TIMER_PWRUP_ON_ALARM_BITS | POWMAN_TIMER_ALARM_ENAB_BITS);
  pmClr(&powman_hw->inte, POWMAN_INTE_TIMER_BITS);
  pmClr(&powman_hw->pwrup[0], POWMAN_PWRUP0_ENABLE_BITS);
}
// BOOTSEL wcisniety przy wlaczonym trybie POWMAN (przed snem, w czuwaniu, przy laczeniu Wi-Fi) = tryb wylaczony
bool pmBootselOff() {
  if (!pmOn || !fsReady || !BOOTSEL) return false;
  pmSetFlag(false); pmSleepAt = pmDeadline = 0; pmBtnUsed = true;
  logText("[POWMAN] BOOTSEL - tryb POWMAN wylaczony, Pico pracuje normalnie\n");
  return true;
}
// Po zamontowaniu LittleFS: dane snu z pliku (gdy scratch POWMAN nie przetrwal) + diagnostyka
void pmLoadState() {
  if (pmOn || pmWoke) logf("[POWMAN] #W001 %08lx|%lx|%08lx\n",
                          (unsigned long)pmDiagRst, (unsigned long)pmDiagWhy, (unsigned long)pmDiagScr);
  if (pmOn && !pmWoke && (pmDiagRst & POWMAN_CHIP_RESET_HAD_RUN_LOW_BITS)) {      // reset przyciskiem/pinem RUN = czlowiek
    pmSetFlag(false); logText("[POWMAN] Start z pinu RUN (przycisk) - tryb POWMAN wylaczony\n");
  }
  pmBootselOff();
  if (!LittleFS.exists(PM_STATE_PATH)) return;
  String st = readFileStr(PM_STATE_PATH); LittleFS.remove(PM_STATE_PATH);
  unsigned long unix0 = 0, t0 = 0, plan = 0, cyk = 0, apiAgo = 0xFFFFFFFFUL;
  int n = sscanf(st.c_str(), "%lu %lu %lu %lu %lu", &unix0, &t0, &plan, &cyk, &apiAgo);
  if (!pmWoke || n < 4) return;
  uint32_t spal = (uint32_t)pmGetMs() - (uint32_t)t0;
  if (n == 5 && apiAgo != 0xFFFFFFFFUL) pmApiAgoBoot = apiAgo + spal / 1000;
  if (pmCycle) return;                                          // dane snu juz ze scratch
  pmSleptMs = spal; pmPlanSec = plan; pmCycle = cyk;
  if (unix0 > 1700000000UL) { struct timeval tv = { (time_t)(unix0 + pmSleptMs / 1000), 0 }; settimeofday(&tv, nullptr); }
}
// Rzeczywista czestotliwosc LPOSC: timer liczy z LPOSC przy zalozeniu 32768 Hz, porownanie z micros() przez 2 s
static void pmLposcHz(uint32_t hz) {
  pmClr(&powman_hw->timer, POWMAN_TIMER_RUN_BITS);
  pmW(&powman_hw->lposc_freq_khz_int, hz / 1000);
  pmW(&powman_hw->lposc_freq_khz_frac, (hz % 1000) * 65536 / 1000);
  pmSet(&powman_hw->timer, POWMAN_TIMER_USE_LPOSC_BITS);
  pmSet(&powman_hw->timer, POWMAN_TIMER_RUN_BITS);
  uint32_t t0 = millis(); while (!(powman_hw->timer & POWMAN_TIMER_USING_LPOSC_BITS) && millis() - t0 < 100) {}
}
static uint32_t pmMeasureLposc() {
  pmLposcHz(32768);
  uint64_t a = pmGetMs(); uint32_t u0 = micros();
  while (micros() - u0 < 2000000UL) rp2040.wdt_reset();
  uint64_t b = pmGetMs(); uint32_t u1 = micros();
  uint32_t hz = (uint32_t)(32768.0 * (double)(b - a) * 1000.0 / (double)(u1 - u0) + 0.5);
  if (hz < 25000 || hz > 40000) hz = 32768;
  pmLposcHz(hz);
  return hz;
}
// Ile sekund spac i opis nastepnej pobudki
static uint32_t pmNextSleep(String& opis) {
  String t = cfg.pmTime;
  if (t == "0") { opis = "tylko pinem GP14"; return 0; }
  if (t.endsWith("m")) { uint32_t m = t.toInt(); opis = String("za ") + m + " min (test)"; return m * 60; }
  if (t.indexOf(',') < 0) { uint32_t h = t.toInt(); opis = String("za ") + h + " h"; return h * 3600; }
  int godz[6], n = 0, i = 0;
  while (i < (int)t.length() && n < 6) { int j = t.indexOf(',', i); if (j < 0) j = t.length();
    String h = t.substring(i, j); if (h.length()) godz[n++] = h.toInt(); i = j + 1; }
  time_t now = time(nullptr);
  if (now < 1700000000) { uint32_t h = 24 / (n ? n : 1); opis = String("za ") + h + " h (brak godziny - odstep zastepczy)"; return h * 3600; }
  uint32_t best = 0xFFFFFFFF;
  for (int k = 0; k < n; k++) {
    struct tm lt; localtime_r(&now, &lt); lt.tm_hour = godz[k]; lt.tm_min = 0; lt.tm_sec = 0;
    time_t cel = mktime(&lt);
    while (cel < now + 600) { lt.tm_mday++; cel = mktime(&lt); }
    if ((uint32_t)(cel - now) < best) best = cel - now;
  }
  time_t cel = now + best; struct tm c; localtime_r(&cel, &c);
  char b[40]; snprintf(b, sizeof(b), "ok. %02d:%02d", c.tm_hour, c.tm_min); opis = b;
  return best;
}
// Zasypianie: zapis logu, kalibracja LPOSC, zatrzymanie rdzenia 1, Wi-Fi off, zrodla wybudzenia, stan P1.7
// Od 0.97 (kod: rpc): uspienie ukladu Ethernet przed snem POWMAN - PHY wylaczony (pomiar XIAO: 111 -> 53 mA w uspieniu).
// Bez eth.end() (po nim uklad nie przechodzil w uspienie - test rpc). Zapis przy wylaczonych przerwaniach, zeby lwIP nie wszedl
// w srodek ramki SPI (jak w ethPhyLink). Pobudka POWMAN = start od zera, modul resetowany.
// bezSter = true: tryb sieci "brak" - sterownik nie uruchomiony, SPI ustawiane tu (modul na plytce i tak pobiera prad).
// Od 0.97.q: zaraz po wczytaniu ustawien modul Ethernet trzymany w resecie, a piny do niego w znanym stanie, az do ethStart.
// Wczesniej przez 0,5-1 s po starcie Pico piny wisialy jako wejscia (RP2350-E9: wejscie z pull-down potrafi stac na ok. 2 V)
// przy puszczonym RST. Profilaktyka przeciw podwyzszonemu poborowi W5100S po restarcie (pomiar rpc: 218 zamiast 150 mA).
// MISO i INT to wyjscia ukladu - nie sterujemy nimi.
void ethPinyWczesnie() {
  if (!netEth()) return;
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  if (ethPinZajety(cfg.rstPin, cfg.ethMod)) return;   // pin resetu wezla na pinach modulu - ethStart i tak go nie uruchomi
  pinMode(m.rst, OUTPUT); digitalWrite(m.rst, LOW);    // modul w resecie do ethStart
  pinMode(m.cs, OUTPUT); digitalWrite(m.cs, HIGH);     // nie wybrany
  pinMode(m.sck, OUTPUT); digitalWrite(m.sck, LOW);
  pinMode(m.mosi, OUTPUT); digitalWrite(m.mosi, LOW);
}
void ethPowerDown(bool bezSter) {
  if (bezSter ? ethP : (!netEth() || !ethInit || !ethP)) return;
  const EthPiny& m = ETH_MOD[cfg.ethMod];
  if (ethPinZajety(cfg.rstPin, cfg.ethMod) && bezSter) return;   // piny modulu uzyte inaczej - nie ruszamy
  if (bezSter) {
    SPIClassRP2040& s0 = cfg.ethMod == 0 ? SPI1 : SPI;
    s0.setSCK(m.sck); s0.setTX(m.mosi); s0.setRX(m.miso); s0.begin();
  }
  gpio_set_irq_enabled(m.irq, GPIO_IRQ_LEVEL_LOW | GPIO_IRQ_EDGE_FALL, false);
  pinMode(m.cs, OUTPUT); digitalWrite(m.cs, HIGH);
  if (!ethPinZajety(cfg.rstPin, cfg.ethMod)) { pinMode(m.rst, OUTPUT); digitalWrite(m.rst, HIGH); }
  SPIClass& sp = cfg.ethMod == 0 ? SPI1 : SPI;
  gpio_set_function(m.sck, GPIO_FUNC_SPI); gpio_set_function(m.mosi, GPIO_FUNC_SPI); gpio_set_function(m.miso, GPIO_FUNC_SPI);   // jak w kodzie rpc
  auto ramka = [&](uint8_t b0, uint8_t b1, uint8_t b2, uint8_t d) -> uint8_t {
    sp.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(m.cs, LOW); sp.transfer(b0); sp.transfer(b1); sp.transfer(b2); uint8_t v = sp.transfer(d); digitalWrite(m.cs, HIGH);
    sp.endTransaction(); return v;
  };
  uint8_t ver, przed, po;
  uint32_t irq = save_and_disable_interrupts();
  if (cfg.ethMod == 0) {                              // W5500: adres 16 bit + bajt sterujacy (blok wspolny, 0x00 odczyt / 0x04 zapis)
    auto rd = [&](uint16_t a) { return ramka(a >> 8, a & 0xFF, 0x00, 0x00); };
    auto wr = [&](uint16_t a, uint8_t d) { ramka(a >> 8, a & 0xFF, 0x04, d); };
    ver = rd(0x0039); przed = rd(0x002E);             // VERSIONR = 0x04, PHYCFGR
    // Od 0.97.k: OPMDC 110 = Power Down (bylo 111 = AUTO z autonegocjacja - PHY zostawal wlaczony, tylko renegocjowal lacze)
    wr(0x002E, 0x70); busy_wait_us(2000);             // RST=0, OPMD=1, OPMDC=110 - tryb Power Down
    wr(0x002E, 0xF0); busy_wait_us(2000);             // RST=1 - zatwierdzenie trybu
    po = rd(0x002E);
  } else {                                            // W5100S: 0x0F odczyt / 0xF0 zapis + adres 16 bit
    auto rd = [&](uint16_t a) { return ramka(0x0F, a >> 8, a & 0xFF, 0x00); };
    auto wr = [&](uint16_t a, uint8_t d) { ramka(0xF0, a >> 8, a & 0xFF, d); };
    ver = rd(0x0080);                                 // VERR = 0x51
    wr(0x0072, 0x53);                                 // PHYLCKR - odblokowanie PHYCR
    przed = rd(0x0047); wr(0x0047, przed | 0x20);     // PHYCR1 bit 5 = PWDN
    busy_wait_us(500); po = rd(0x0047);
    wr(0x0072, 0x00);                                 // PHYLCKR - blokada
  }
  restore_interrupts(irq);
  if (bezSter) { sp.end(); if (ver != (cfg.ethMod == 0 ? 0x04 : 0x51)) { logf("[PICO] #P046 %s|%02X\n", m.nazwa, ver); } }
  pinMode(m.cs, INPUT_PULLUP);
  if (!ethPinZajety(cfg.rstPin, cfg.ethMod)) pinMode(m.rst, INPUT_PULLUP);
  pinMode(m.sck, INPUT); pinMode(m.mosi, INPUT); pinMode(m.miso, INPUT); pinMode(m.irq, INPUT);
  logf("[%s] Ethernet %s uspiony: ver=0x%02X przed=0x%02X po=0x%02X\n", bezSter ? "PICO" : "POWMAN", m.nazwa, ver, przed, po);
}
bool pmGoSleep() {
  if (pmBusy()) { logText("[POWMAN] Trwa operacja na firmware - nie zasypiam\n"); return false; }   // ostatnia kontrola
  pinMode(PM_WAKE_PIN, INPUT_PULLDOWN); delay(5);
  if (digitalRead(PM_WAKE_PIN)) {
    logText("[POWMAN] GP14 w stanie wysokim - nie zasypiam (pin obudzilby Pico od razu). Ustaw pin wezla na 0.\n");
    return false;
  }
  String opis; uint32_t sek = pmNextSleep(opis);
  uint32_t hz = pmMeasureLposc();
  pmCycle++;
  logf("[POWMAN] Zasypiam (cykl %lu), pobudka %s; LPOSC %lu Hz; wybudzenie pinem GP14\n",
       (unsigned long)pmCycle, opis.c_str(), (unsigned long)hz);
  { uint64_t tf = pmGetMs(); uint32_t uf = time(nullptr) > 1700000000 ? (uint32_t)time(nullptr) : 0;
    File f = LittleFS.open(PM_STATE_PATH, "w");
    if (f) { f.printf("%lu %lu %lu %lu %lu", (unsigned long)uf, (unsigned long)(uint32_t)tf, (unsigned long)sek, (unsigned long)pmCycle,
                     (unsigned long)apiAgoSec()); f.close(); } }
  ethPowerDown();                                     // od 0.97: PHY Ethernetu wylaczony na czas snu
  flushLogToFlash("POWMAN zasypiam");
  hw_clear_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_ENABLE_BITS);   // watchdog wylaczony - rdzen 1 zaraz stanie
  pmPark = true;
  uint32_t t0 = millis(); while (!core1Parked && millis() - t0 < 3000) delay(1);
  wifiOff();
  gpio_init(23); gpio_set_dir(23, GPIO_OUT); gpio_put(23, 0); gpio_pull_down(23);   // CYW43 (Wi-Fi) bez zasilania
  hw_set_bits(&usb_hw->main_ctrl, USB_MAIN_CTRL_PHY_ISO_BITS);
  // dane dla nastepnego startu (scratch POWMAN przezywa sen, 16 bitow na rejestr)
  uint64_t teraz = pmGetMs(); uint32_t unix0 = time(nullptr) > 1700000000 ? (uint32_t)time(nullptr) : 0;
  pmScr(1, unix0); pmScr(2, unix0 >> 16); pmScr(3, (uint32_t)teraz); pmScr(4, (uint32_t)teraz >> 16);
  pmScr(5, sek); pmScr(6, sek >> 16); pmScr(7, pmCycle); pmScr(0, PM_MAGIC);
  for (int i = 0; i < 4; i++) powman_hw->boot[i] = 0;               // bez "wznowienia" - zawsze czysty start
  pmSet(&powman_hw->dbg_pwrcfg, POWMAN_DBG_PWRCFG_IGNORE_BITS);
  pmClr(&powman_hw->seq_cfg, POWMAN_SEQ_CFG_HW_PWRUP_SRAM0_BITS | POWMAN_SEQ_CFG_HW_PWRUP_SRAM1_BITS);
  // wybudzenie pinem: poziom wysoki na GP14
  gpio_set_input_enabled(PM_WAKE_PIN, true); gpio_pull_down(PM_WAKE_PIN);
  pmW(&powman_hw->pwrup[0], (POWMAN_PWRUP0_MODE_VALUE_LEVEL << POWMAN_PWRUP0_MODE_LSB) | POWMAN_PWRUP0_DIRECTION_BITS |
                            (PM_WAKE_PIN << POWMAN_PWRUP0_SOURCE_LSB));
  pmClr(&powman_hw->pwrup[0], POWMAN_PWRUP0_STATUS_BITS);
  pmSet(&powman_hw->pwrup[0], POWMAN_PWRUP0_ENABLE_BITS);
  // wybudzenie timerem
  if (sek) {
    uint64_t al = pmGetMs() + (uint64_t)sek * 1000;
    pmClr(&powman_hw->timer, POWMAN_TIMER_ALARM_ENAB_BITS);
    pmW(&powman_hw->alarm_time_15to0, al); pmW(&powman_hw->alarm_time_31to16, al >> 16);
    pmW(&powman_hw->alarm_time_47to32, al >> 32); pmW(&powman_hw->alarm_time_63to48, al >> 48);
    pmSet(&powman_hw->timer, POWMAN_TIMER_ALARM_BITS);                // skasowanie starego alarmu (bit kasowany zapisem 1)
    pmSet(&powman_hw->timer, POWMAN_TIMER_ALARM_ENAB_BITS | POWMAN_TIMER_PWRUP_ON_ALARM_BITS);
  }
  // zadanie stanu P1.7 (wszystkie przelaczane domeny wylaczone)
  pmClr(&powman_hw->state, POWMAN_STATE_REQ_IGNORED_BITS);
  pmW(&powman_hw->state, (0xFu << POWMAN_STATE_REQ_LSB) & POWMAN_STATE_REQ_BITS);
  bool ok = !(powman_hw->state & (POWMAN_STATE_REQ_IGNORED_BITS | POWMAN_STATE_BAD_SW_REQ_BITS));
  if (ok) { ok = false; for (int i = 0; i < 500; i++) if (powman_hw->state & POWMAN_STATE_WAITING_BITS) { ok = true; break; } }
  if (!ok) { pmScr(0, 0); plannedReboot(); }                          // nie wyszlo - zwykly restart zamiast snu
  noInterrupts();
  while (true) __wfi();
  return true;
}
// Rdzen 1: zatrzymanie przed snem (wolane z loop1)
void pmCore1Park() {
  tuh_deinit(0);
  core1Parked = true;
  noInterrupts();
  while (true) __wfi();
}
// Rdzen 0: logika trybu POWMAN (wolane z loop)
// Cokolwiek zwiazanego z firmware w toku = zakaz snu: flashowanie/konfiguracja wezla, przyjmowanie pakietu lub programu Pico,
// zlecone wgranie z LoRa/internetu, pobieranie z internetu, zaplanowany restart Pico (aktualizacja), sekwencja RTS/bootloader.
bool pmFwOp() {   // operacja na firmware (wylacza tryb POWMAN)
  return fwState == 1 || upActive || pendingFlashAt || dlReq >= 0 || (picoRebootAt && picoRebootFw);
}
bool pmBusy() {   // zakaz snu: operacja na firmware, sekwencja RTS/bootloader, wlaczony port wezla albo zaplanowany restart
  return pmFwOp() || seq != nullptr || brUntil || picoRebootAt;   // od 0.97: zwykly restart nie wylacza trybu POWMAN
}

void pmService() {
  static bool startDone = false;
  if (!startDone && millis() > 3000) {
    startDone = true;
    if (pmWoke) {
      char b[160];
      snprintf(b, sizeof(b), "[POWMAN] Wybudzenie %s po %lu min (plan %lu min), cykl %lu\n",
               pmByPin ? "PINEM GP14" : pmByTimer ? "timerem" : "(przyczyna nieznana)",
               (unsigned long)(pmSleptMs / 60000), (unsigned long)(pmPlanSec / 60), (unsigned long)pmCycle);
      logText(b);
    }
    if (pmOn && pmWoke && pmByPin) {
      pmSetFlag(false);
      logText("[POWMAN] Wybudzenie pinem - tryb POWMAN wylaczony, Pico pracuje normalnie\n");
      queueLora("PICO: wybudzone pinem GP14 - tryb POWMAN wylaczony", 120000);
    } else if (pmOn && pmWoke) {
      pmDeadline = millis() + (uint32_t)cfg.pmCzuw * 60000UL;
      logf("[POWMAN] Czuwanie %d min (Wi-Fi i komendy LoRa dzialaja)\n", cfg.pmCzuw);
    } else if (pmOn) {
      logText("[POWMAN] Start Pico w trybie POWMAN (zasilanie/restart) - zasypiam za 30 s (BOOTSEL = anuluj)\n");
      pmSleepAt = millis() + 30000;
    }
  }
  if (!pmOn) { pmDeadline = pmSleepAt = 0; return; }
  if (pmBusy()) {
    if (!pmFwOp()) { if (pmDeadline) pmDeadline = millis() + 60000; if (pmSleepAt) pmSleepAt = millis() + 60000; return; }
    if (pmOn) {                                     // operacja na firmware: tryb POWMAN wylaczany automatycznie                                     // ponowne wlaczenie tylko swiadomie (USPIJ_POWMAN:TAK)
      pmSetFlag(false); pmSleepAt = pmDeadline = 0;
      logText("[POWMAN] Operacja na firmware - tryb POWMAN wylaczony automatycznie (wlacz ponownie: USPIJ_POWMAN)\n");
      queueLora("PICO: tryb POWMAN wylaczony (operacja na firmware) - wlacz ponownie USPIJ_POWMAN", 0);
    }
    return;
  }
  if (pmDeadline && (int32_t)(millis() - pmDeadline) >= 0) {
    pmDeadline = 0;
    logText("[POWMAN] Koniec czuwania - sprawdzam wezel przed snem\n");
    pmCheckDone = false; pmCheckReq = true;
    uint32_t t0 = millis(); while (!pmCheckDone && millis() - t0 < 600000UL) { rp2040.wdt_reset(); server.handleClient(); delay(20); }
    uint32_t t1 = millis(); while (loraQn && millis() - t1 < 180000UL) { rp2040.wdt_reset(); delay(50); }   // raport LoRa wyslany
    pmSleepAt = millis() + 1000;
  }
  if (pmSleepAt && (int32_t)(millis() - pmSleepAt) >= 0) {
    pmSleepAt = 0;
    if (!pmGoSleep()) pmDeadline = millis() + (uint32_t)cfg.pmCzuw * 60000UL;   // nie wyszlo - kolejne czuwanie
  }
}
// Aktywnosc uzytkownika w czasie czuwania (komenda LoRa, logowanie na strone) przedluza czuwanie
void pmExtend() {
  if (pmOn && pmDeadline) { uint32_t d = millis() + (uint32_t)cfg.pmCzuw * 60000UL; if ((int32_t)(d - pmDeadline) > 0) pmDeadline = d; }
}
String pmStatus() {
  if (!pmOn) return "POWMAN wylaczony";
  String s = "POWMAN wlaczony (pobudka " + cfg.pmTime + ", czuwanie " + cfg.pmCzuw + " min";
  if (pmDeadline) s += String(", do snu ") + ((pmDeadline - millis()) / 60000 + 1) + " min";
  return s + ")";
}

// Restart na zadanie: znacznik w rejestrze watchdoga (przezywa restart), zeby po starcie nie pokazywac "WATCHDOG"
void plannedReboot() { watchdog_hw->scratch[2] = PLANNED_MAGIC; rp2040.reboot(); }

// ---- Straznik rdzenia 0 na przerwaniu zegarowym (od 0.86) ----
// Co 10 ms przerwanie (najwyzszy priorytet) zapisuje PC i LR przerwanego kodu rdzenia 0 do scratch[6] i scratch[7].
// Po restarcie z watchdoga adresy wskazuja funkcje, w ktorej rdzen 0 utknal: arm-none-eabi-addr2line -f -C -e <.elf> PC LR
static volatile int strazAlarm = -1;
extern "C" __attribute__((used)) void __not_in_flash_func(strazZapis)(const uint32_t* ramka) {
  const uint32_t rdz = get_core_num();                // od 0.93: ten sam kod dla obu rdzeni (kazdy ma swoj alarm)
  int a = rdz ? strazAlarm1 : strazAlarm;
  timer_hw->intr = 1u << a;                           // skasowanie przerwania alarmu
  // od 0.87: z xPSR (ramka[7]) numer wyjatku przerwanego kodu - wpisany w wolne bity 22-27 adresu PC
  // (flash 4 MB do 0x103FFFFF, RAM do 0x20081FFF, ROM < 0x8000 - te bity sa zawsze 0). 0 = zwykly kod (nie przerwanie).
  uint32_t ex = ramka[7] & 0x1FFu, k = ex == 0 ? 0 : ex >= 16 ? (ex - 16 < 52 ? ex - 15 : 58)
             : ex == 15 ? 63 : ex == 14 ? 62 : ex == 11 ? 61 : ex == 3 ? 60 : 59;
  const uint32_t v = (ramka[6] & ~0x0FC00000u) | (k << 22);   // PC przerwanego kodu + numer przerwania
  if (rdz == 0) {
    watchdog_hw->scratch[6] = v;                      // PC + przerwanie (rejestr watchdoga - najpewniejszy)
    watchdog_hw->scratch[7] = ramka[5];               // LR przerwanego kodu (kto wywolal; w przerwaniu bywa rejestrem roboczym)
    uint32_t i = strazRam.i0; strazRam.r0[i & (STRAZ_N - 1)] = v; strazRam.i0 = i + 1;   // od 0.91: seria probek
    { const uint32_t* sp = ramka + 8 + ((ramka[7] >> 9) & 1u);          // od 0.97.e: stos przerwanego kodu (ramka 8 slow + wyrownanie)
      uint32_t a = (uint32_t)(uintptr_t)sp;
      if (a >= 0x20000000u && a + 24 * 4 <= 0x20082000u) for (int j = 0; j < 24; j++) strazRam.stos0[j] = sp[j]; }
    if (k == 22) {                                    // od 0.97: przerwanie pinow - ktore piny (W5100S/W5500 INT, CYW43, inne)
      uint32_t lo = 0, hi = 0;
      for (uint r = 0; r < 6; r++) { uint32_t s = io_bank0_hw->proc0_irq_ctrl.ints[r];
        for (uint p = 0; p < 8; p++) if (s & (0xFu << (4 * p))) { uint g = r * 8 + p; if (g < 32) lo |= 1u << g; else hi |= 1u << (g - 32); } }
      strazRam.gpioLo = lo; strazRam.gpioHi = hi;
    }
  } else {
    uint32_t i = strazRam.i1; strazRam.r1[i & (STRAZ_N - 1)] = v; strazRam.i1 = i + 1; strazRam.lr1 = ramka[5];
    volatile async_context_threadsafe_background_t* c = lwipCtx;   // od 0.97.n
    if (c && c->lock_mutex.owner == 1) {
      strazRam.lw1N++;
      bool jest = false; for (int j = 0; j < 4; j++) if (strazRam.lw1Pc[j] == v) jest = true;
      if (!jest) { uint32_t q = strazRam.lw1i & 3; strazRam.lw1Pc[q] = v; strazRam.lw1Lr[q] = ramka[5]; strazRam.lw1i++; }
    }
  }
  timer_hw->alarm[a] = timer_hw->timerawl + 10000;    // nastepna probka za 10 ms
}
extern "C" __attribute__((naked)) void __not_in_flash_func(strazIrq)(void) {
  __asm volatile(
    "mrs r0, msp     \n"                             // ramka wyjatku: r0-r3, r12, lr, pc, xpsr
    "tst lr, #4      \n"                             // bit 2 EXC_RETURN = 1: przerwany kod uzywal PSP
    "beq 1f          \n"
    "mrs r0, psp     \n"
    "1: b strazZapis \n");
}
void strazStart() {                                   // wolane na rdzeniu 0 (przerwanie obslugiwane przez rdzen, ktory je wlaczyl)
  int a = hardware_alarm_claim_unused(false);
  if (a < 0) { logText("[PICO] #P047\n"); return; }
  uint irq = TIMER0_IRQ_0 + a;                        // RP2350: alarmy domyslnego timera (TIMER0)
  strazAlarm = a;
  irq_set_exclusive_handler(irq, strazIrq);
  irq_set_priority(irq, 0);
  timer_hw->alarm[a] = timer_hw->timerawl + 10000;
  hw_set_bits(&timer_hw->inte, 1u << a);
  irq_set_enabled(irq, true);
}
static String hex8(uint32_t v) { char t[12]; snprintf(t, sizeof(t), "0x%08lX", (unsigned long)v); return String(t); }
// Od 0.91: kopia probek i HardFault sprzed restartu, potem obszar od zera (wolane jako pierwsze w setup)
void strazSnapshot() {
  memcpy(&strazKopia, (const void*)&strazRam, sizeof(strazKopia));
  strazKopiaOk = strazKopia.magic == STRAZ_MAGIC && strazKopia.i0 < 0x10000000u && strazKopia.i1 < 0x10000000u;
  memset((void*)&strazRam, 0, sizeof(strazRam)); strazRam.magic = STRAZ_MAGIC;
  strazGotowe = true;                                 // rdzen 1 moze wlaczyc swojego straznika
}
// Seria probek: rozne adresy od najnowszego, ile razy, gdzie (kod / IRQn / wyjatek). zywe = aktualne (przed restartem rdzenia 1)
void strazPokaz(int c, const char* kiedy, bool zywe) {
  uint32_t r[STRAZ_N], n, lr;
  if (zywe) { n = c ? strazRam.i1 : strazRam.i0; lr = strazRam.lr1; for (int j = 0; j < STRAZ_N; j++) r[j] = c ? strazRam.r1[j] : strazRam.r0[j]; }
  else { if (!strazKopiaOk) return; n = c ? strazKopia.i1 : strazKopia.i0; lr = strazKopia.lr1; memcpy(r, c ? strazKopia.r1 : strazKopia.r0, sizeof(r)); }
  if (!n) { logf("[PICO] Straznik rdzenia %d: brak probek %s\n", c, kiedy); return; }
  uint32_t ile = n < STRAZ_N ? n : STRAZ_N, u[STRAZ_N], cnt[STRAZ_N]; int m = 0;
  for (uint32_t j = 0; j < ile; j++) {
    uint32_t v = r[(n - 1 - j) & (STRAZ_N - 1)]; int x = 0;
    while (x < m && u[x] != v) x++;
    if (x == m) { u[m] = v; cnt[m] = 0; m++; }
    cnt[x]++;
  }
  String l = String("[PICO] Straznik rdzenia ") + c + " - probki " + kiedy + " (ostatnie " + ile + " co 10 ms, od najnowszej" +
             (c ? String(", LR ") + hex8(lr) : String("")) + "):";
  uint32_t irqs[STRAZ_N]; int ni = 0;
  for (int x = 0; x < m; x++) {
    uint32_t pc = u[x] & ~0x0FC00000u, k = (u[x] >> 22) & 0x3Fu; char e[40];
    snprintf(e, sizeof(e), " 0x%08lX x%lu [%s%lu]", (unsigned long)pc, (unsigned long)cnt[x], k == 0 ? "kod" : k <= 52 ? "IRQ" : "wyj", (unsigned long)(k == 0 ? 0 : k <= 52 ? k - 1 : k));
    if (k == 0) e[strlen(e) - 2] = ']', e[strlen(e) - 1] = 0;   // [kod] bez numeru
    if (l.length() + strlen(e) > 290) { logText((l + "\n").c_str()); l = String("[PICO] Straznik rdzenia ") + c + " c.d.:"; }
    l += e;
    bool jest = false; for (int y = 0; y < ni; y++) if (irqs[y] == k) jest = true;
    if (k && !jest) irqs[ni++] = k;
  }
  logText((l + "\n").c_str());
  for (int y = 0; y < ni; y++) { char nz[96]; strazIrqNazwa(irqs[y], nz, sizeof(nz)); logf("[PICO] Straznik rdzenia %d: %s\n", c, nz); }
}
// ---- Od 0.92: twardy blad procesora (HardFault) - zapis miejsca bledu i natychmiastowy restart ----
// Bez tego rdzen krecil sie w domyslnej obsludze do watchdoga (8 s), a straznik pokazywal tylko "HardFault".
static void asKopiuj(volatile char* d, size_t n, const char* z) {
  size_t i = 0; if (z) for (; i + 1 < n && z[i]; i++) d[i] = z[i]; d[i] = 0;
}
extern "C" void __assert_func(const char* plik, int linia, const char* fn, const char* war) {
  if (plik) { const char* b = plik; for (const char* q = plik; *q; q++) if (*q == '/' || *q == '\\') b = q + 1; plik = b; }   // sama nazwa pliku
  asKopiuj(asRam.plik, sizeof(asRam.plik), plik); asKopiuj(asRam.fn, sizeof(asRam.fn), fn); asKopiuj(asRam.war, sizeof(asRam.war), war);
  asRam.linia = (uint32_t)linia; asRam.rdzen = get_core_num(); asRam.lr = (uint32_t)(uintptr_t)__builtin_return_address(0);
  asRam.magic = AS_MAGIC;
  watchdog_hw->scratch[2] = 0;                        // nie "restart na zadanie"
  hw_set_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_TRIGGER_BITS);   // restart od razu
  while (true) {}
}
extern "C" { volatile uint32_t hfRegsTmp[8]; }        // od 0.97.g: r4-r11 w chwili bledu (panic() trzyma tu zwykle wskaznik na komunikat)
extern "C" __attribute__((used)) void __not_in_flash_func(hfZapis)(const uint32_t* ramka) {
  volatile uint32_t* scb = (volatile uint32_t*)0xE000ED00u;
  for (int i = 0; i < 8; i++) strazRam.hfR[i] = hfRegsTmp[i];
  { const uint32_t* s = ramka + 8 + ((ramka[7] >> 9) & 1);
    for (int i = 0; i < 24; i++) { uint32_t a = (uint32_t)(s + i); strazRam.hfStos[i] = (a >= 0x20000000u && a < 0x20082000u) ? s[i] : 0; } }
  uint32_t cfsr = scb[0x28 / 4];
  strazRam.hfPc = ramka[6]; strazRam.hfLr = ramka[5]; strazRam.hfXpsr = ramka[7];
  strazRam.hfCfsr = cfsr; strazRam.hfHfsr = scb[0x2C / 4];
  strazRam.hfAdr = (cfsr & 0x8000u) ? scb[0x38 / 4] : (cfsr & 0x80u) ? scb[0x34 / 4] : 0;   // BFAR / MMFAR, gdy wazne
  strazRam.hfCore = get_core_num();
  strazRam.hfMagic = HF_MAGIC;
  watchdog_hw->scratch[2] = 0;                        // nie "restart na zadanie"
  hw_set_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_TRIGGER_BITS);   // restart od razu
  while (true) {}
}
extern "C" __attribute__((naked, used)) void __not_in_flash_func(isr_hardfault)(void) {
  __asm volatile(
    "movw r1, #:lower16:hfRegsTmp \n"               // od 0.97.g: r4-r11 zanim kod C je nadpisze
    "movt r1, #:upper16:hfRegsTmp \n"
    "stmia r1, {r4-r11} \n"
    "mrs r0, msp     \n"                            // ramka wyjatku: r0-r3, r12, lr, pc, xpsr
    "tst lr, #4      \n"
    "beq 1f          \n"
    "mrs r0, psp     \n"
    "1: b hfZapis    \n");
}
void hfPokaz() {
  const StrazRam& h = strazKopia; uint32_t c = h.hfCfsr; String p;
  static const char* const B[] = { "IACCVIOL (wykonanie z zabronionego adresu)", "DACCVIOL (dostep do zabronionego adresu)", "", "MUNSTKERR", "MSTKERR",
    "MLSPERR", "", "", "IBUSERR (blad magistrali przy pobraniu instrukcji)", "PRECISERR (blad magistrali przy dostepie do danych)",
    "IMPRECISERR (blad magistrali, adres niedokladny)", "UNSTKERR", "STKERR (blad stosu przy wejsciu w przerwanie)", "LSPERR", "", "",
    "UNDEFINSTR (nieznana instrukcja)", "INVSTATE (zly stan procesora, np. skok pod zly adres)", "INVPC (zly adres powrotu)", "NOCP (koprocesor)",
    "STKOF (PRZEPELNIENIE STOSU)", "", "", "", "UNALIGNED (niewyrownany dostep)", "DIVBYZERO (dzielenie przez zero)" };
  for (int b = 0; b < 26; b++) if ((c >> b) & 1 && B[b][0]) { if (p.length()) p += ", "; p += B[b]; }
  logText("[PICO] *** HARDFAULT - twardy blad procesora przed restartem ***\n");
  logf("[PICO] #P048 %lu|%08lX|%s|%08lX|%08lX\n", (unsigned long)h.hfCore,
       (unsigned long)h.hfPc, strazObszar(h.hfPc & ~1u) ? strazObszar(h.hfPc & ~1u) : "?", (unsigned long)h.hfLr, (unsigned long)h.hfXpsr);
  logf("[PICO] #P049 %08lX|%08lX|%s|%s|%s\n", (unsigned long)c, (unsigned long)h.hfHfsr,
       h.hfAdr ? (String(", adres bledu ") + hex8(h.hfAdr)).c_str() : "", p.length() ? " - " : "", p.c_str());
  if (h.hfXpsr & 0x1FFu) { char nz[96]; strazIrqNazwa((h.hfXpsr & 0x1FFu) >= 16 ? (h.hfXpsr & 0x1FFu) - 15 : 59, nz, sizeof(nz)); logf("[PICO] HardFault: %s\n", nz); }
  // od 0.97.g: HFSR DEBUGEVT bez CFSR = instrukcja BKPT, czyli panic()/assert w SDK albo bibliotece (np. host USB) - szukamy tekstu komunikatu
  if ((h.hfHfsr & 0x80000000u) && !c) logText("[PICO] #P050\n");
  uint32_t kand[32]; int nk = 0;
  for (int i = 0; i < 8; i++) kand[nk++] = h.hfR[i];
  for (int i = 0; i < 24 && nk < 32; i++) kand[nk++] = h.hfStos[i];
  int znal = 0; uint32_t byly[3] = {0, 0, 0};
  for (int i = 0; i < nk && znal < 3; i++) {
    uint32_t a = kand[i];
    if (a < 0x10000000u || a >= 0x10400000u) continue;   // komunikaty sa stalymi tekstami we flashu
    if (a == byly[0] || a == byly[1] || a == byly[2]) continue;
    const char* t = (const char*)a; int n = 0; bool ok = true;
    while (n < 100 && t[n]) { char z = t[n]; if ((z < 0x20 || z > 0x7E) && z != '\n') { ok = false; break; } n++; }
    if (!ok || n < 6 || n >= 100) continue;
    String m; for (int k = 0; k < n; k++) m += t[k] == '\n' ? ' ' : t[k];
    logf("[PICO] HardFault: tekst przy bledzie (%s): \"%s\"\n", i < 8 ? "rejestr" : "stos", m.c_str());
    byly[znal++] = a;
  }
  String sp;
  for (int i = 0; i < 24; i++) { uint32_t a = h.hfStos[i]; if ((a & 1) && a >= 0x10000000u && a < 0x10400000u) sp += " " + hex8(a); }
  if (sp.length()) logf("[PICO] #P051 %s\n", sp.c_str());
}
// ---- Od 0.93: straznik rdzenia 1 - ten sam mechanizm, osobny alarm (wlaczany z loop1, gdy rdzen 0 zabral stare probki) ----
// Od 0.97.n: kontekst lwIP Ethernetu (biblioteka LwipEthernet). Straznik rdzenia 1 (co 10 ms, w RAM) sprawdza, czy rdzen 1
// trzyma blokade lwIP - rdzen 1 (USB) nie powinien nigdy dotykac sieci. Jesli tak, zapisuje PC i LR (kto wolal).
void strazStart1() {
  if (strazAlarm1 == -1) {
    int a = hardware_alarm_claim_unused(false);
    if (a < 0) { strazAlarm1 = -2; return; }          // brak wolnego alarmu - rdzen 1 bez straznika
    irq_set_exclusive_handler(TIMER0_IRQ_0 + a, strazIrq);
    strazAlarm1 = a;
  }
  if (strazAlarm1 < 0) return;
  uint irq = TIMER0_IRQ_0 + strazAlarm1;              // po restarcie rdzenia 1 jego przerwania sa wylaczone - wlaczamy ponownie
  irq_set_priority(irq, 0);
  timer_hw->alarm[strazAlarm1] = timer_hw->timerawl + 10000;
  hw_set_bits(&timer_hw->inte, 1u << strazAlarm1);
  irq_set_enabled(irq, true);
}
// Od 0.87: nazwa przerwania z numeru zapisanego przez straznika (RP2350: 52 przerwania, numer wyjatku = 16 + IRQ)
void strazIrqNazwa(uint32_t k, char* o, size_t n) {
  static const char* const IRQ[52] = { "TIMER0_IRQ_0", "TIMER0_IRQ_1", "TIMER0_IRQ_2", "TIMER0_IRQ_3", "TIMER1_IRQ_0", "TIMER1_IRQ_1",
    "TIMER1_IRQ_2", "TIMER1_IRQ_3", "PWM_IRQ_WRAP_0", "PWM_IRQ_WRAP_1", "DMA_IRQ_0", "DMA_IRQ_1", "DMA_IRQ_2", "DMA_IRQ_3", "USBCTRL_IRQ",
    "PIO0_IRQ_0", "PIO0_IRQ_1", "PIO1_IRQ_0", "PIO1_IRQ_1", "PIO2_IRQ_0", "PIO2_IRQ_1", "IO_IRQ_BANK0 (piny GPIO)", "IO_IRQ_BANK0_NS",
    "IO_IRQ_QSPI", "IO_IRQ_QSPI_NS", "SIO_IRQ_FIFO (miedzy rdzeniami)", "SIO_IRQ_BELL", "SIO_IRQ_FIFO_NS", "SIO_IRQ_BELL_NS", "SIO_IRQ_MTIMECMP",
    "CLOCKS_IRQ", "SPI0_IRQ", "SPI1_IRQ", "UART0_IRQ", "UART1_IRQ", "ADC_IRQ_FIFO", "I2C0_IRQ", "I2C1_IRQ", "OTP_IRQ", "TRNG_IRQ",
    "PROC0_IRQ_CTI", "PROC1_IRQ_CTI", "PLL_SYS_IRQ", "PLL_USB_IRQ", "POWMAN_IRQ_POW", "POWMAN_IRQ_TIMER", "SPARE_IRQ_0", "SPARE_IRQ_1",
    "SPARE_IRQ_2", "SPARE_IRQ_3", "SPARE_IRQ_4", "SPARE_IRQ_5" };
  if (k == 0) snprintf(o, n, "zwykly kod (nie przerwanie)");
  else if (k <= 52) {
    snprintf(o, n, "w przerwaniu IRQ %lu %s%s", (unsigned long)(k - 1), IRQ[k - 1], k - 1 >= 46 ? " (programowe, np. siec lwIP)" : "");
    if (k == 22 && strazKopiaOk && (strazKopia.gpioLo | strazKopia.gpioHi)) {   // od 0.97: ktore piny zglaszaly przerwanie
      size_t l = strlen(o); l += snprintf(o + l, l < n ? n - l : 0, " - piny:");
      for (uint g = 0; g < 48 && l + 6 < n; g++) if ((g < 32 ? strazKopia.gpioLo >> g : strazKopia.gpioHi >> (g - 32)) & 1u) l += snprintf(o + l, n - l, " GP%u", g);
    }
  }
  else snprintf(o, n, "w przerwaniu %s", k == 63 ? "SysTick" : k == 62 ? "PendSV" : k == 61 ? "SVCall" : k == 60 ? "HardFault" : "systemowym (inny wyjatek)");
}
static const char* strazObszar(uint32_t a) {          // gdzie lezy adres: kod we flashu, funkcja w RAM, ROM
  if (a >= 0x10000000u && a < 0x11000000u) return "flash";
  if (a >= 0x20000000u && a < 0x20082000u) return "RAM";
  if (a < 0x00008000u) return "ROM";
  return nullptr;
}

// Rdzen 1 (USB) nie odpowiada. Najczesciej utknal w przerwaniu USB biblioteki TinyUSB, gdy wezel po restarcie
// zglasza sie na USB od nowa (rdzen 0 dziala dalej, slad "praca normalna"). Ratunek bez restartu Pico:
//  1) po 3 s ciszy: rdzen 0 wylacza zrodla przerwan i resetuje kontroler USB - rdzen 1 wychodzi z przerwania
//     i sam odbudowuje host USB (usbRatunek w loop1),
//  2) po 6 s ciszy: twardy restart rdzenia 1 (od setup1, impuls zasilania wezla GP22, host USB od zera);
//     gdy rdzen 1 stanal w starcie hosta USB (CR_USB_INIT), krok 1 jest pomijany - restart od razu po 3 s,
//  3) dalej cisza: watchdog nie jest karmiony (od 7 s) - restart Pico ok. 15 s od zawieszenia.
// Bicia rdzenia 1 nie podrabiamy - jesli ratunek nie pomoze, watchdog zawsze zadziala.
// Najwyzej 3 epizody na 30 min - przy powtarzalnej awarii lepszy pelny restart Pico.
// Od 0.97.t: restart samego rdzenia 1 nie zwalnia blokad, ktore akurat trzymal (system plikow, sterta, logi, kolejka LoRa,
// MQTT, lwIP) - rdzen 0 stanalby na nich przy najblizszej operacji. Wtedy zamiast restartu rdzenia 1: watchdog (pelny
// restart Pico ze sladem straznika, rdzen 0 przestaje go karmic, bo rdzen 1 milczy) i znacznik 0x1000 w sladzie rdzenia 0.
extern recursive_mutex_t c1StertaMtx asm("__lock___malloc_recursive_mutex");   // blokada sterty newlib (rdzen arduino-pico, lock.cpp) - wlasna nazwa, bez kolizji z <sys/lock.h>
static const char* c1Blokada() {
  if (xfMtx.owner == 1) return "system plikow";
  if (c1StertaMtx.owner == 1) return "sterta (malloc)";
  if (logMtx.owner == 1) return "bufor logow";
  if (loraQMtx.owner == 1) return "kolejka LoRa";
  if (mqMtx.owner == 1) return "MQTT";
  volatile async_context_threadsafe_background_t* c = lwipCtx;
  if (c && c->lock_mutex.owner == 1) return "lwIP";
  return nullptr;
}
static bool c1MoznaRestart() {                         // false: restart rdzenia 1 wstrzymany - zrobi to watchdog (cale Pico)
  const char* b = c1Blokada();
  if (!b) return true;
  c1Ratunek |= 0x1000u;
  if (strcmp(b, "bufor logow") && strcmp(b, "sterta (malloc)"))   // wpis tylko, gdy sam zapis nie stanie na tej blokadzie
    logf("[PICO] #P058 %s\n", b);
  return false;
}
// Od 1.02.h: pusta funkcja - miejsce na pulapke debuggera (pulapka.gdb: hb pulapkaC1) w chwili wykrycia zawieszenia rdzenia 1
extern "C" __attribute__((noinline, used)) void __not_in_flash_func(pulapkaC1)(void) { __asm volatile("nop" ::: "memory"); }
void core1Check() {
  static uint8_t etap = 0, epizodow = 0; static uint32_t okno = 0;
  uint32_t beat = core1Beat;                   // najpierw odczyt bicia rdzenia 1, potem zegar (inaczej "ujemna" roznica)
  int32_t ile = (int32_t)(millis() - beat);
  if (core1Parked) return;                     // rdzen 1 zaparkowany przed uspieniem (POWMAN) - to nie awaria
  if (ile < 3000 || fwState == 1) {
    if (etap && ile < 3000) {
      logf("[PICO] #P059 %s\n", etap == 1 ? "po resecie kontrolera USB" : "po restarcie rdzenia 1");
      etap = 0; c1Ratunek = 0;
    }
    return;
  }
  if (!okno || millis() - okno > 1800000UL) { okno = millis() | 1; epizodow = 0; }
  if (etap == 0) {
    if (epizodow >= 3) return;                 // za czesto - zostaje watchdog
    epizodow++; etap = 1; c1Ratunek = 0x4000;
    pulapkaC1();                               // debugger: rdzen 1 stoi od 3 s - zatrzymanie przed ratowaniem (backtrace rdzenia 1)
    uint32_t c = watchdog_hw->scratch[0] & 0xFF;
    logf("[PICO] #P060 %lu|%s|%s\n",
         (unsigned long)ile, c < sizeof(CRUMB_NAMES) / sizeof(CRUMB_NAMES[0]) ? CRUMB_NAMES[c] : "?", brActive ? "tak" : "nie");
    if (c == CR_USB_INIT) {                    // zawieszenie w starcie hosta USB: reset kontrolera nie pomaga -
      etap = 2; c1Ratunek = 0x6000;            // od razu restart rdzenia 1 z impulsem zasilania wezla (GP22)
      logText("[PICO] #P061\n");
      if (!c1MoznaRestart()) return;           // od 0.97.t
      strazPokaz(1, "w chwili zawieszenia", true);   // od 0.93: gdzie stal rdzen 1
      c1Restart = true; naprC1++;
      rp2040.restartCore1();
      return;
    }
    usbRatunek = true; naprC1++;
    usb_hw->inte = 0;                          // koniec przerwan USB - rdzen 1 wychodzi z obslugi przerwania
    reset_block(RESETS_RESET_USBCTRL_BITS);
    delayMicroseconds(50);
    unreset_block_wait(RESETS_RESET_USBCTRL_BITS);
    return;
  }
  if (etap == 1 && ile >= 6000) {
    etap = 2; c1Ratunek = 0x6000;
    if (!c1MoznaRestart()) return;             // od 0.97.t: rdzen 1 trzyma blokade - pelny restart z watchdoga
    logText("[PICO] #P062\n");
    strazPokaz(1, "w chwili zawieszenia", true);     // od 0.93: gdzie stal rdzen 1
    c1Restart = true; naprC1++;
    rp2040.restartCore1();                     // rdzen 1 od nowa: setup1 -> host USB od zera
  }
}

// Po starcie Pico (aktualizacja, pobudka z POWMAN, zasilanie) host USB bywa martwy: wezel pracuje, a linia
// wyglada na pusta - pomaga zwykly restart Pico. Robimy go sami RAZ na epizod: znacznik w LittleFS blokuje
// kolejne restarty, dopoki wezel sie nie pojawi (wezel naprawde bez zasilania = brak petli restartow).
void usbBootFixService() {
  static bool done = false, flag = false; static uint32_t tHost = 0;
  if (!fsReady) return;
  bool jest = heltecMounted;                             // wezel zamontowany (CDC); samo napiecie na linii (usbDevicePresent) to jeszcze nie dzialajacy wezel
  if (done) {                                            // znacznik zostal - usun, gdy wezel w koncu sie pojawi
    if (flag && jest) { LittleFS.remove(USBFIX_PATH); flag = false; }
    return;
  }
  if (jest) { if (LittleFS.exists(USBFIX_PATH)) LittleFS.remove(USBFIX_PATH); done = true; return; }
  if (millis() < (picoUpdBoot ? 10000UL : 25000UL) || fwState == 1) return;   // po aktualizacji Pico: wezel znany - krocej
  if (!(pmWoke || pmOn) && !LittleFS.exists(USBFIX_PATH)) {   // najpierw sam restart hosta USB (1 s, nieszkodliwy) - takze przy "pustej" linii: zaciety host jej nie widzi
    if (!tHost) {
      tHost = millis(); usbHostReq = 2;                // jeden wymuszony (zaciety host widzi linie jako pusta; jak przycisk)
      logText(picoUpdBoot ? "[PICO] Po aktualizacji Pico nie widac wezla na USB - restart hosta USB\n"
                          : "[PICO] Po starcie nie widac wezla na USB - restart hosta USB\n");
      return;
    }
    if (millis() - tHost < 15000) return;              // czekamy, czy wezel sie pojawi
  }
  done = true;
  if (pmWoke || pmOn) {                                  // tryb POWMAN: osobna procedura - bez restartu Pico,
    logText("[POWMAN] Po pobudce nie widac wezla na USB - bez restartu Pico, wezel sprawdzi koniec czuwania\n");
    return;                                              // wezel sprawdza pmNodeCheck przed snem (odzyskiwanie jak straznik)
  }
  if (!cfg.wezelOk && !usbDevicePresent()) {             // pusta linia USB i Pico nie zna sprawnego wezla - nie ma czego naprawiac
    flag = true;
    logText("[PICO] Nie widac wezla na USB - wezel jeszcze nie zarejestrowany (brak udanego wgrania ani 1 h poprawnej pracy), bez restartu Pico\n");
    return;
  }
  if (LittleFS.exists(USBFIX_PATH)) {
    flag = true;
    logText("[PICO] Nadal nie widac wezla na USB po restarcie Pico - bez kolejnych restartow (straznik zajmie sie wezlem)\n");
    return;
  }
  File f = LittleFS.open(USBFIX_PATH, "w"); if (f) { f.print("1"); f.close(); }
  logText(picoUpdBoot ? "[PICO] Po aktualizacji Pico nadal nie widac wezla na USB - jednorazowy restart Pico\n"
                      : "[PICO] Po starcie nadal nie widac wezla na USB - jednorazowy restart Pico\n");
  flushLogToFlash("restart Pico (brak wezla na USB)");
  delay(200);
  plannedReboot();
}

// Obciazenie: petle nie czekaja (ciagle odpytywanie), wiec "% CPU" nic nie mowi - liczymy obiegi/s i najdluzszy obieg (5 s)
struct PetlaStat { uint32_t tp, n, mx, okno, hz, maxUs, hzMax, hzMaxT; };   // od 1.01.c: hzMax - najwiecej obiegow/s z ~10 min (do obciazenia %)
static PetlaStat petla[2];
static uint32_t ramMinWolne = 0xFFFFFFFF;
static void petlaTik(int c, bool obieg) {             // obieg=false: tylko pomiar najdluzszego przerwania (np. czekanie w apiPump)
  PetlaStat& p = petla[c]; uint32_t t = micros();
  if (p.tp) { uint32_t d = t - p.tp; if (d > p.mx) p.mx = d; } else p.okno = t;
  p.tp = t; if (obieg) p.n++;
  if (t - p.okno >= 5000000) { p.hz = (uint32_t)((uint64_t)p.n * 1000000 / (t - p.okno)); p.maxUs = p.mx; p.n = 0; p.mx = 0; p.okno = t;
    // odniesienie: najszybsze tempo z ~10 min; rdzen 1 tylko z wezlem na USB i bez wgrywania (bez wezla petla kreci sie "na pusto" - od 1.01.d)
    if ((c == 0 || (heltecMounted && fwState != 1)) && (p.hz >= p.hzMax || t - p.hzMaxT > 600000000UL)) { p.hzMax = p.hz; p.hzMaxT = t; }
    if (c == 0) { uint32_t w = rp2040.getFreeHeap(); if (w < ramMinWolne) ramMinWolne = w; } }
}
// Kontrola zasobow (od 0.41): rekordy od startu (poza operacjami na firmware), proba RAM co godzine w spoczynku,
// ostrzezenia w zdarzeniach i przez LoRa (kazdy rodzaj najwyzej raz na 24 h). Progi stale - bez dodatkowych ustawien.
static const uint32_t ZAS_RAM_PROG = 30 * 1024;         // wolny RAM ponizej - ostrzezenie
static const uint32_t ZAS_WYCIEK = 16 * 1024;           // spadek wolnego RAM w spoczynku przez 6 h (co godzine coraz mniej)
static const uint32_t ZAS_PETLA0_MS = 5000, ZAS_PETLA1_MS = 5000;   // najdluzszy obieg petli: rdzen 0 (siec, strona), rdzen 1 (USB)
static const uint32_t ZAS_FLASH_PROG = 48 * 1024;       // wolne miejsce LittleFS ponizej - ostrzezenie
static uint32_t zasRek[2] = {0, 0};                     // najdluzszy obieg petli od startu [us]
static uint32_t zasRam10 = 0;                           // wolny RAM 10 min po starcie
static uint32_t zasProbki[7]; static uint8_t zasNp = 0; // wolny RAM w spoczynku, co godzine (ostatnie 7)
static uint32_t zasOstrz[5] = {0, 0, 0, 0, 0};          // czas ostatniego ostrzezenia: RAM, wyciek, petla, flash, blok
// Od 0.97.v: najwiekszy wolny blok sterty (fragmentacja). Suma wolnego RAM tego nie pokazuje - 100 KB wolne w kawalkach
// moze nie pomiescic bufora 30 KB (mail/TLS). Pomiar polowieniem malloc/free co 10 min w spoczynku, rdzen 0.
static const uint32_t ZAS_BLOK_PROG = 24 * 1024;        // najwiekszy wolny blok ponizej - ostrzezenie
static uint32_t zasBlok = 0, zasBlokMin = 0xFFFFFFFF;   // ostatni pomiar i najmniejszy od startu [B]
extern "C" void __malloc_lock(struct _reent*); extern "C" void __malloc_unlock(struct _reent*);
static uint32_t najwiekszyBlok() {
  uint32_t lo = 0, hi = ((uint32_t)rp2040.getFreeHeap() & ~7u) + 8;
  noInterrupts(); __malloc_lock(_REENT);                // nikt inny nie alokuje w trakcie (IRQ rdzenia 0 wstrzymane, rdzen 1 czeka na blokade)
  while (hi - lo > 256) {
    uint32_t m = ((lo + hi) / 2) & ~7u; void* p = malloc(m);
    if (p) { free(p); lo = m; } else hi = m;
  }
  __malloc_unlock(_REENT); interrupts();
  return lo;
}
static uint16_t zasIle = 0;                             // liczba ostrzezen od startu
static uint32_t zasFlashWolne() { FSInfo fi; lfsInfo(fi); return (uint32_t)(fi.totalBytes - fi.usedBytes); }
static String obciazenieTxt() {
  uint32_t tot = rp2040.getTotalHeap(), uz = rp2040.getUsedHeap();
  return " | RAM: " + String(uz / 1024) + "/" + String(tot / 1024) + " KB zajete (min. wolne " +
         String(ramMinWolne == 0xFFFFFFFF ? (tot - uz) / 1024 : ramMinWolne / 1024) + " KB) | petle: rdzen0 " + String(petla[0].hz) +
         "/s, max " + String(petla[0].maxUs / 1000) + " ms (rekord " + String(zasRek[0] / 1000) + "); rdzen1 " + String(petla[1].hz) +
         "/s, max " + String(petla[1].maxUs / 1000) + " ms (rekord " + String(zasRek[1] / 1000) + ") | ostrzezenia zasobow: " + String(zasIle);
}
String zasobyTxt() {                                    // komenda LoRa ZASOBY i wpis co 3 h (zapas: wolne / calosc)
  uint32_t wol = rp2040.getFreeHeap(), tot = rp2040.getTotalHeap();
  uint32_t mn = ramMinWolne == 0xFFFFFFFF ? wol : ramMinWolne;
  FSInfo fi; lfsInfo(fi);
  String t = "PICO zasoby: RAM wolne " + String(wol / 1024) + "/" + String(tot / 1024) + " KB, min " + String(mn / 1024) + " KB";   // od 0.97.v krocej (LoRa: 200 znakow)
  if (zasRam10) t += ", po 10 min " + String(zasRam10 / 1024);
  if (zasBlok) t += "; blok " + String(zasBlok / 1024) + " KB (min " + String(zasBlokMin / 1024) + ")";   // najwiekszy wolny blok
  t += "; rdzen0 " + String(petla[0].hz) + "/s max " + String(zasRek[0] / 1000) + " ms; rdzen1 " + String(petla[1].hz) + "/s max " +
       String(zasRek[1] / 1000) + " ms; stos0 min " + String(stos0Wolne()) + " B; flash " + String((uint32_t)((fi.totalBytes - fi.usedBytes) / 1024)) + "/" +
       String((uint32_t)(fi.totalBytes / 1024)) + " KB; " + String(millis() / 3600000UL) + " h; ostrz. " + String(zasIle) + (zasIle ? "" : " OK");
  return t;
}
// ---- Autonaprawa, etap 2 (od 1.02.a): rejestr napraw + wykrywacze tylko z wpisem "zrobilbym" (nic nie robia).
// Etap 3 doda poziomy ochrony, etap 4 zamieni "zrobilbym" na dzialanie.
struct NaprWpis { uint32_t ms; uint8_t wynik; char opis[75]; };   // 80 B na wpis (od 1.02.p: 74 znaki - RAM; pelny tekst w zdarzeniach)
static NaprWpis napr[16]; static uint8_t naprN = 0, naprI = 0;   // od 1.02.b: 16 wpisow (ponizej progu ostrzezenia IDE o RAM)
static uint16_t naprZrob = 0, naprObs = 0;               // od startu Pico: wykonane naprawy / wpisy "zrobilbym"
static uint32_t naprOstZrobMs = 0; static String naprOstZrob;   // ostatnie "zrobilbym" (kafelek Ochrona przez 24 h)
static uint32_t naprOstOkMs = 0; static String naprOstOk;       // od 1.07.c: ostatnia udana naprawa (POMOGLO) - zastepuje "zrobilbym" w kafelku
static uint32_t naprLoraMs[12] = {0};   // od 1.02.q: 12 rodzajow (8 rozbiegane nadawanie, 9 nieznana zmiana, 10 cisza logow)
auto_init_mutex(naprMtx);
static const char* const NAPR_WYN[] = { "POMOGLO", "NIE POMOGLO", "ZROBILBYM", "ZROBILBYM (teraz niemozliwe)", "INFO", "WYKONUJE", "ZAPOWIEDZ", "ALARM - potrzebna interwencja" };   // od 1.06.d: 6 zapowiedz dzialania, 7 Pico nie moze naprawic
void naprawaZapis(uint8_t wynik, const String& opis) {
  if (mutex_enter_timeout_ms(&naprMtx, 20)) {
    NaprWpis& w = napr[naprI]; w.ms = millis(); w.wynik = wynik;
    strncpy(w.opis, opis.c_str(), sizeof(w.opis) - 1); w.opis[sizeof(w.opis) - 1] = 0;
    naprI = (naprI + 1) % 16; if (naprN < 16) naprN++;
    if (wynik <= 1) naprZrob++; else if (wynik <= 3 || wynik == 7) naprObs++;
    if (wynik == 0) { int d = opis.indexOf(':'); naprOstOk = d > 0 ? opis.substring(0, d) : opis.substring(0, 40); naprOstOkMs = millis() | 1; }
    mutex_exit(&naprMtx);
  }
  logf("[NAPRAWA] %s: %s\n", NAPR_WYN[wynik < 8 ? wynik : 4], opis.c_str());
}
static uint8_t ileOd(const volatile uint32_t* t, int n, uint32_t okno) { uint8_t k = 0; for (int i = 0; i < n; i++) if (t[i] && millis() - t[i] < okno) k++; return k; }
// ---- Etap 4 (od 1.02.k): wykonanie napraw. Stan trwaly (maly FS /napr.bin): uzbrojenie i blokada wgran.
struct NaprStan { uint32_t mag; uint8_t uzbr, blok, r1, r2; uint32_t ostWgr; uint32_t ileWgr; };   // ostWgr: czas unix ostatniego wgrania autonaprawy
static NaprStan nSt = {0x4E415052u, 0, 0, 0, 0, 0, 0}; static bool nStWcz = false;
static uint32_t nOstWgrMs = 0;                         // ostatnie wgranie autonaprawy od startu Pico (gdy brak czasu z NTP)
static uint32_t nRstMs[3] = {0, 0, 0}; static uint8_t nRstI = 0;   // restarty RTS autonaprawy (najwyzej 3 na dobe)
// Od 1.02.k: wykonywanie napraw WYLACZONE do czasu dopracowania heurystyki (uczenie wzorca startu, migawka konfiguracji,
// zmiany uzytkownika). Cala logika (drabina, bezpieczniki) liczy sie normalnie - wpis "zrobilbym" mowi, co by sie stalo.
static const bool NAPR_WYKONUJ = false;
static const uint32_t NAPR_PO_STARCIE = 1800000UL;     // 30 min po starcie Pico autonaprawa tylko zapisuje
static const uint32_t NAPR_OBSERWACJA = 600000UL;      // 10 min obserwacji po naprawie
struct NaprTrwa { char op; uint8_t etap, st; bool pusty; uint32_t ms, obsMs, fabrW; uint8_t restW, crashW, radioW; String krotko, co; };
static NaprTrwa nTr = {0, 0, 0, false, 0, 0, 0, 0, 0, 0, "", ""}; static uint32_t nTrKoniecMs = 0;  // etap: 0 brak, 1 trwa wgrywanie/restart, 2 obserwacja
static void nStZapisz() { File f = fsP("/napr.bin").open("/napr.bin", "w"); if (f) { f.write((const uint8_t*)&nSt, sizeof(nSt)); f.close(); } }
static void nStWczytaj() {
  if (nStWcz || !fsReady) return; nStWcz = true;
  NaprStan t; File f = fsP("/napr.bin").open("/napr.bin", "r");
  if (f) { if (f.read((uint8_t*)&t, sizeof(t)) == sizeof(t) && t.mag == nSt.mag) nSt = t; f.close(); }
}
// Czy limit wgran autonaprawy pozwala (pusty = tak); limit 0: jedno wgranie, potem blokada do potwierdzenia; 1: raz na dobe
static String naprLimit() {
  if (cfg.autoLim == 0) return nSt.blok ? "limit wgran: czeka na potwierdzenie (przycisk Odblokuj w Ustawieniach > Autonaprawa)" : "";
  uint32_t now = timeFromNtp() ? (uint32_t)time(nullptr) : 0;
  if (now && nSt.ostWgr && nSt.ostWgr <= now && now - nSt.ostWgr < 86400UL) return "limit wgran: nastepne za " + czasTxt(86400UL - (now - nSt.ostWgr));
  if (nOstWgrMs && millis() - nOstWgrMs < 86400000UL) return "limit wgran: nastepne za " + czasTxt((86400000UL - (millis() - nOstWgrMs)) / 1000);
  return "";
}
static String awTxt();
static String naprStanTxt() {                          // krotko do wiersza Naprawy i /info
  if (awEtap) return awTxt();                          // od 1.03.a
  if (cfg.ochr == 3) return "wylaczona";
  String r = nSt.uzbr ? "uzbrojona" : "nieuzbrojona (czeka na 1 h dobrej pracy wezla albo udane wgranie)";
  if (millis() < NAPR_PO_STARCIE) r += ", ochrona po starcie Pico jeszcze " + czasTxt((NAPR_PO_STARCIE - millis()) / 1000);
  String l = naprLimit(); if (l.length()) r += ", " + l;
  if (nTr.etap) r += ", trwa: " + nTr.krotko;
  return r;
}
// Drabina naprawy (od 1.02.k): 1 aktualizacja programu (bez kasowania - ustawienia, klucze i nodenum zostaja),
// 2 konfiguracja z pakietu, 3 pelna instalacja (factory + OTA) + konfiguracja. Nie pomoglo -> nastepny mozliwy krok.
// Krok 2 od poziomu SREDNI, kroki 1 i 3 od MAX (pusty wezel: krok 3 od SREDNI). Cala drabina = jedna naprawa (limit wgran).
static const char* const KROK_TXT[4] = { "", "aktualizacja programu (bez kasowania)", "konfiguracja (z kopii, gdy pasuje, inaczej z pakietu)", "pelna instalacja + konfiguracja z pakietu" };
static PkgMoz pkgMoz() {
  PkgMoz m = {false, false, false, false, false};
  if (!upActive && fwState != 1 && pkgSlotZ("pewny") == 2) slotyZamien();   // pakiet pewny (slot 2 zew. flasha) ma pierwszenstwo: ocena i wgranie z niego
  pkgSlot1Uzupelnij();                                 // od 1.06.d: zamiana PRZED sprawdzeniem (wczesniej pusty slot 1 = "brak pakietu", choc slot 2 pelny)
  if (!fsP(PKG_OK_PATH).exists(PKG_OK_PATH)) return m;
  String info = readFileStr(PKG_INFO_PATH);
  m.jest = true; m.pelny = infoLine(info, "tryb:").indexOf("pelna") >= 0; m.konf = infoLine(info, "konfiguracja:").length() > 0;   // od 1.05.d: pelny z opisu, nie z pkgMode (pusty po starcie z pakietem na zew. flashu -> "prog" odrzucany)
  m.fw = infoLine(info, "firmware:").length() > 10; m.podzial = infoLine(info, "podzial:").length() > 0;
  return m;
}
static const char* krokCo(int st, const PkgMoz& m, String& pow) {   // operacja pakietu dla kroku albo nullptr (+ powod)
  if (!m.jest && !(st == 2 && kopiaUzyt(nullptr, 1))) { pow = "brak kompletnego pakietu na Pico"; return nullptr; }
  if (st == 2) { if (kopiaUzyt(nullptr, 0)) return "kopia"; if (m.konf) return "cfg"; if (kopiaUzyt(nullptr, 1)) return "kopia";   // od 1.04.e: kopia, pakiet, kopia z nowszej wersji
                 pow = "brak pasujacej kopii ustawien i pakiet bez konfiguracji"; return nullptr; }   // od 1.04.e: najpierw kopia
  if (!m.fw) { pow = "pakiet bez firmware (tylko konfiguracja)"; return nullptr; }
  if (st == 1) { if (!m.pelny) return m.konf ? "prog" : "wgraj";           // pakiet aktualizacji: sam program
                 if (!m.podzial) { pow = "pakiet bez osobnego obrazu programu"; return nullptr; } return "update"; }
  if (!m.pelny) { pow = "pakiet tylko do aktualizacji, bez pelnej instalacji"; return nullptr; }
  return "wgraj";
}
static bool krokPoziom(int st, bool pusty) { return cfg.ochr != 3 && cfg.ochr >= ((st == 2 || pusty) ? 1 : 2); }
static int krokNast(int od, const PkgMoz& m, bool pusty, String& pow) {   // pierwszy mozliwy krok >= od (0 = brak)
  String p1;
  for (int st = od; st <= 3; st++) {
    if (!krokPoziom(st, pusty)) { if (!p1.length()) p1 = String("krok ") + st + " od poziomu " + ochrTxt((st == 2 || pusty) ? 1 : 2); continue; }
    String p; if (krokCo(st, m, p)) return st;
    if (!p1.length()) p1 = p;
  }
  pow = p1; return 0;
}
static String krokiTxt(int od, const PkgMoz& m, bool pusty) {   // opis drabiny do wpisow, np. "1 aktualizacja -> 2 konfiguracja"
  String r;
  for (int st = od; st <= 3; st++) { String p; if (krokCo(st, m, p) && (krokPoziom(st, pusty) || cfg.ochr != 3)) r += String(r.length() ? " -> " : "") + st + " " + KROK_TXT[st]; }
  return r.length() ? r : String("brak mozliwych krokow");
}
static bool naprKrok(int st, String& odp) {           // zlecenie kroku drabiny (pakietAkcjaK ustawia fwState = 1)
  PkgMoz m = pkgMoz(); String p; const char* co = krokCo(st, m, p);
  if (!co) { odp = p; return false; }
  if (!heltecMounted) { odp = "wezla nie ma na USB"; return false; }
  if (!strcmp(co, "kopia")) { odp = kopiaPrzywrocStart("autonaprawa Pico", 1); return !odp.length(); }   // od 1.04.e
  opKtoUstaw("autonaprawa Pico");
  String kt = pkgSlotZ("pewny") ? "pewny" : "ostatni";
  return pakietAkcjaK(kt, co, false, odp) == 0;
}
static void nTrStart(char op, int st, const String& co, const char* krotko) {
  nTr.op = op; nTr.st = st; nTr.etap = 1; nTr.ms = millis(); nTr.obsMs = 0; nTr.krotko = krotko; nTr.co = co;
  nTr.restW = naprRestI; nTr.crashW = naprCrashI; nTr.radioW = naprRadioI; nTr.fabrW = naprFabrMs;
}
// Wykrywacz zglasza problem: wykonanie (poziom i wszystkie bezpieczniki) albo wpis "zrobilbym" z powodem.
// op: 0 tylko zapis, 'R' restart RTS, 'W' drabina od kroku 1, 'C' drabina od kroku 2 (utrata plikow), 'P' krok 3 (pusty wezel)
// Czy od chwili ms (zapisanej jako millis()|1) minelo mniej niz okno. Odporne na |1 w tej samej milisekundzie (roznica "-1").
static bool dostOkno(uint32_t ms, uint32_t okno) { uint32_t d = millis() - ms; return ms && (d < okno || d > 0xF0000000u); }
// ---- Od 1.02.q: punkty zagrozen (24 przegrodki godzinowe na grupe, okno przesuwa sie z zegarem) ----
static const char* const PKT_NAZ[6] = {"Restarty/awarie", "Radio", "Konfiguracja", "Obcy dostep", "Nadawanie", "Zasilanie"};
static uint8_t pktB[6][24]; static uint32_t pktGodz = 0;
static void pktTik() {
  uint32_t h = millis() / 3600000UL;
  if (h - pktGodz > 24) { memset(pktB, 0, sizeof(pktB)); pktGodz = h; return; }
  while (pktGodz < h) { pktGodz++; for (int g = 0; g < 6; g++) pktB[g][pktGodz % 24] = 0; }
}
static uint16_t pktSuma(int g) {                         // g < 0: wszystkie grupy
  pktTik(); uint16_t s = 0;
  for (int k = 0; k < 6; k++) if (g < 0 || g == k) for (int i = 0; i < 24; i++) s += pktB[k][i];
  return s;
}
static void pktProgi();
static void pkt(uint8_t g, uint8_t w) {
  if (g >= 6 || cfg.ochr == 3) return;
  pktTik(); uint8_t& b = pktB[g][pktGodz % 24]; b = b + w > 255 ? 255 : b + w;
  pktProgi();
}
static void pktProgi() {                                 // wpis przy przekroczeniu 6 i 10 pkt (raz, do spadku ponizej 3)
  static uint8_t zgl = 0; static uint32_t loraMs = 0;
  uint16_t t = pktSuma(-1);
  if (t < 3) { zgl = 0; return; }
  uint8_t prog = t >= 10 ? 2 : t >= 6 ? 1 : 0;
  if (prog <= zgl) return;
  zgl = prog; String sk;
  for (int g = 0; g < 6; g++) { uint16_t v = pktSuma(g); if (v) sk += String(sk.length() ? ", " : "") + PKT_NAZ[g] + " " + String(v); }
  naprawaZapis(4, "punkty zagrozen " + String(t) + "/10 w 24 h (" + sk + ")" + (prog == 2 ? " - prog reakcji (obserwacja)" : ""));
  if (!dostOkno(loraMs, 86400000UL)) { loraMs = millis() | 1; queueLora("PICO: zagrozenia " + String(t) + "/10 w 24 h: " + sk, 60000); }
}
// ---- Od 1.02.q: dostep do wezla i zmiany ustawien (linie logu -> kolejka rdzen 1 -> rdzen 0) ----
// Na podstawie testow 18.12.2026: Wi-Fi "[ApiServer] Incoming wifi connection" + watek [ServerAPI]; Bluetooth "BLE incoming
// connection", "BLE authentication complete", watek [NimbleBluetooth]; USB watek [SerialConsole] (Pico: nonce 12345);
// LoRa "Received Admin from=0x.." + "PKC admin payload with authorized sender key" albo "...doesn't match admin authorized key";
// zmiana: "Save /prefs/config|module|channels|device.proto" (+ "Reboot in" = z restartem). Linie bywaja gubione - stad okna czasu.
struct DostEv { uint32_t ms, x; uint8_t typ, tr, len; };
static DostEv dostQ[32]; static volatile uint8_t dostW = 0, dostR = 0;
static void dostPush(uint8_t typ, uint8_t tr, uint32_t x, uint8_t len = 0) {   // tylko rdzen 1
  uint8_t w = dostW; if ((uint8_t)(w - dostR) >= 32) return;
  dostQ[w & 31] = {millis() | 1, x, typ, tr, len}; __sync_synchronize(); dostW = w + 1;
}
static uint8_t trWatek(const char* l) {
  if (strstr(l, "[ServerAPI]")) return 1;
  if (strstr(l, "[NimbleBluetooth]")) return 2;
  if (strstr(l, "[SerialConsole]")) return 3;
  if (strstr(l, "[Router]")) return 4;
  return 0;
}
// Kody parowania Bluetooth (i podobne) nie trafiaja do logu, maila ani sysloga: cyfry zamienione na gwiazdki
static void maskSekret(char* l) {
  if (!(strstr(l, "asskey") || strstr(l, "PAIRING") || strstr(l, " PIN") || strstr(l, "pin="))) return;
  for (char* p = l; *p; ) {
    if (isdigit((unsigned char)*p)) { char* q = p; while (isdigit((unsigned char)*q)) q++;
      if (q - p >= 4) for (char* r = p; r < q; r++) *r = '*';
      p = q; } else p++;
  }
}
static void dostLinia(const char* l) {                  // rdzen 1, kazda linia logu wezla
  if (!strchr(l, '[') && !strstr(l, "BLE") && !strstr(l, "asskey") && !strstr(l, "OTA")) return;
  const char* a;
  if (strstr(l, "Rebooting to WiFi OTA")) dostPush(15, 1, 0);          // od 1.02.s: aktualizacja z aplikacji (OTA)
  else if (strstr(l, "Rebooting to BLE OTA")) dostPush(15, 2, 0);
  else if (strstr(l, "OTA_PROC: OTA Success")) dostPush(15, 8, 0);
  else if (strstr(l, "Initiate") && strstr(l, "actory reset")) dostPush(17, trWatek(l), strstr(l, "full") ? 1 : 0);   // od 1.02.t
  else if (strstr(l, "Incoming wifi connection")) dostPush(1, 1, 0);
  else if (strstr(l, "BLE incoming connection")) dostPush(2, 2, 0);
  else if (strstr(l, "asskey") && strstr(l, "Enter")) dostPush(3, 2, 0);
  else if (strstr(l, "BLE authentication complete")) dostPush(4, 2, 0);
  else if (strstr(l, "BLE disconnected")) dostPush(5, 2, 0);
  else if ((a = strstr(l, "Client wants config, nonce=")) != nullptr) {
    uint32_t v = strtoul(a + 27, nullptr, 10); uint8_t t = trWatek(l);
    if (!(t == 3 && v == 12345)) dostPush(6, t, v); }             // klient inny niz Pico
  else if ((a = strstr(l, "Received Admin from=0x")) != nullptr) { const char* pl = strstr(a, "payloadlen=");
    int n = pl ? atoi(pl + 11) : 0; dostPush(7, trWatek(l), strtoul(a + 22, nullptr, 16), n > 255 ? 255 : n); }
  else if (strstr(l, "admin payload with authorized sender key")) dostPush(8, 4, 0);
  else if ((a = strstr(l, "Handle admin payload ")) != nullptr) {
    int n = atoi(a + 21);
    if (n == 97 || n == 98 || n == 100) dostPush(18, trWatek(l), n);   // od 1.02.t: restart / wylaczenie / kasowanie bazy wezlow na polecenie
    else dostPush(16, trWatek(l), 0); }
  else if ((a = strstr(l, "Set config: ")) != nullptr || (a = strstr(l, "Set module config: ")) != nullptr) {   // od 1.02.t: ktora sekcja
    const char* nz = strchr(a, ':') + 2; uint32_t t = millis();
    if (!dSekcjeMs || t - dSekcjeMs > 30000UL) dSekcje[0] = 0;
    size_t d = strlen(dSekcje); if (d && d < sizeof(dSekcje) - 3) { dSekcje[d++] = ','; dSekcje[d++] = ' '; dSekcje[d] = 0; }
    for (size_t i = 0; nz[i] && nz[i] != '\r' && nz[i] != '\n' && d < sizeof(dSekcje) - 1; i++) dSekcje[d++] = nz[i];
    dSekcje[d] = 0; dSekcjeMs = t | 1; }
  else if (strstr(l, "doesn't match admin authorized key")) dostPush(9, 4, 0);
  else if ((a = strstr(l, "Alloc an err=")) != nullptr) { const char* t = strstr(a, "to=0x"); if (t) dostPush(13, 4, strtoul(t + 5, nullptr, 16)); }
  else if ((a = strstr(l, "Started Tx (")) != nullptr && strstr(a, " Ch=0 encrypted")) { const char* t = strstr(a, "to=0x"); if (t) dostPush(14, 4, strtoul(t + 5, nullptr, 16)); }   // odpowiedz z danymi (PKI) = admin przyjety
  else if ((a = strstr(l, "Save /prefs/")) != nullptr) {
    uint8_t k = !strncmp(a + 12, "config.", 7) ? 1 : !strncmp(a + 12, "module.", 7) ? 2 : !strncmp(a + 12, "channels.", 9) ? 4 : !strncmp(a + 12, "device.", 7) ? 8 : 0;
    if (k) dostPush(10, trWatek(l), k); }
  // od 1.02.t: tylko nadawanie do sieci ("to mesh" / "Send pos") - przy podlaczonym kliencie API (stala sesja Pico) wezel co minute
  // wysyla telemetrie i pozycje "to phone", to nie jest nadawanie radiowe (falszywe "rozbiegane nadawanie" 20.12 07:42 na xiao)
  else if (strstr(l, "[DeviceTelemetry] Send packet to mesh")) dostPush(11, 0, 0);
  else if (strstr(l, "[EnvironmentTelemetry] Send packet to mesh")) dostPush(11, 1, 0);
  else if (strstr(l, "[Position] Send pos")) dostPush(11, 2, 0);
  else if (strstr(l, "Send our nodeinfo")) dostPush(11, 3, 0);
  else if (strstr(l, "alloc fail") || strstr(l, "ut of memory") || strstr(l, "CORRUPT HEAP") || strstr(l, "eap corrupt")) dostPush(12, 0, 0);
  else if ((strstr(l, "LittleFS") || strstr(l, "FSCom")) && (strstr(l, "orrupt") || strstr(l, "ount fail") || strstr(l, "ailed to mount"))) dostPush(12, 1, 0);
}
// Od 1.02.p: ocena wpisow "zrobilbym" - po 30 min (albo wczesniej przy powtorce) zapis, czy problem minal sam, czy trwal.
// Dane do decyzji, ktore detektory wlaczyc do wykonywania (pomysl z przegladu kodu). Utrata ustawien (rodzaj 2) sama nie mija - bez oceny.
static const uint32_t NAPR_OCENA = 1800000UL;
struct NaprOcena { uint32_t ms, pusty, tik; const char* k; uint8_t rest, crash, radio; uint16_t straz; };   // tik: od 1.03.e znikniecia z USB   // k: staly tekst (literal)
static NaprOcena nOc[12]; static uint16_t naprSam = 0, naprTrwal = 0, naprPrzerw = 0;
// od 1.02.q: trwajaca ocena zapisana w /napr.bin (pole r1 = rodzaj + 1) - po restarcie Pico wpis "przerwana" zamiast cichej straty
static const char* const OC_TXT[12] = {"naprawa (petla restartow)", "naprawa (awarie firmware)", "naprawa (utrata plikow)", "naprawa (wezel milczy)",
  "restart (radio)", "naprawa (radio)", "?", "instalacja (pusty wezel)", "rozbiegane nadawanie", "przywrocenie (nieznana zmiana)", "restart (cisza logow)", "?"};
static void nOcZapisz(uint8_t r1) { nStWczytaj(); if (nSt.r1 == r1) return; nSt.r1 = r1; nStZapisz(); }
static void naprOcenaStart(uint8_t rodz, const char* krotko) {
  if (rodz >= 12 || rodz == 2) return;
  NaprOcena& o = nOc[rodz];
  nOcZapisz(rodz + 1);
  o.ms = millis() | 1; o.pusty = naprPustyMs; o.rest = naprRestI; o.crash = naprCrashI; o.radio = naprRadioI; o.straz = naprStrazNic; o.tik = awTikIle;
  o.k = krotko;
}
static void naprOcenaService() {
  for (int r = 0; r < 12; r++) {
    NaprOcena& o = nOc[r]; if (!o.ms || !o.k) continue;
    if (nTr.etap) { o.ms = 0; continue; }               // naprawa wykonana - ocenia ja obserwacja po naprawie
    uint32_t t = millis() - o.ms; const char* pow = nullptr;
    if (naprRestI != o.rest) pow = "znow nieplanowany restart";
    else if (naprCrashI != o.crash) pow = "znow awaria firmware";
    else if (naprRadioI != o.radio) pow = "znow blad radia";
    else if (naprPustyMs != o.pusty) pow = "znow wezel bez firmware";
    else if (naprStrazNic != o.straz) pow = "straznik znow bez skutku";
    else if (awTikIle != o.tik) pow = "znow znika z USB (restarty)";   // od 1.03.e: port programowy / restarty w oknie OTA
    if (pow) { if (nSt.r1 == r + 1) nOcZapisz(0); naprTrwal++; naprawaZapis(4, String("ocena: ") + o.k + " - problem trwal (" + pow + " po " + czasTxt(t / 1000) + ")"); o.ms = 0; continue; }
    if (t < NAPR_OCENA) continue;
    if (nSt.r1 == r + 1) nOcZapisz(0);
    if (heltecMounted && wezZywyMs && millis() - wezZywyMs < 120000UL) { naprSam++; naprawaZapis(4, String("ocena: ") + o.k + " - minelo samo (30 min bez powtorki, wezel pracuje)"); }   // od 1.03.e: oznaki pracy, nie same logi (petla tez je daje)
    else { naprTrwal++; naprawaZapis(4, String("ocena: ") + o.k + " - problem trwal (po 30 min wezel milczy albo brak go na USB)"); }
    o.ms = 0;
  }
}
static void naprZrobilbym(uint8_t rodz, const String& co, const char* akcja, const char* krotko, uint8_t poz, uint8_t pot = 1, char op = 0) {
  if (cfg.ochr == 3) return;
  if (nTrKoniecMs && millis() - nTrKoniecMs < 10000) return;   // zdarzenie, ktore wlasnie zakonczylo naprawe - juz opisane
  if (obronaWstrzymana()) {                            // od 1.02.t: OTA z aplikacji albo ustawienia fabryczne - Pico nie "naprawia" pracy wlasciciela
    static uint32_t zgl = 0; if (!zgl || millis() - zgl > 600000UL) { zgl = millis() | 1;
      logf("[ANALIZA] #N004 %s|%s\n", otaUsbTrwa() ? "aktualizacja OTA z aplikacji" : "operacja wlasciciela (ustawienia fabryczne)", co.c_str()); }
    return;
  }
  String nie, opis = akcja; int st = 0; bool pusty = op == 'P';
  if (fwState == 1) nie = "trwa wgrywanie";
  else if (op && op != 'R') {
    PkgMoz m = pkgMoz(); int od = op == 'W' ? 1 : op == 'C' ? 2 : 3;
    if (op == 'P') { String p; if (!krokCo(3, m, p)) nie = p; else st = 3; opis = KROK_TXT[3]; }
    else { opis = "naprawa stopniowa: " + krokiTxt(od, m, false);
           String p; st = cfg.ochr >= poz ? krokNast(od, m, false, p) : 0;
           if (cfg.ochr >= poz && !st) nie = p.length() ? p : "brak mozliwego kroku"; }
  } else if (op != 'R' && pot && !pkgMoz().jest) nie = "brak kompletnego pakietu na Pico";   // od 1.06.d: z uzupelnieniem slotu 1
  bool poziomOk = cfg.ochr >= poz && op;
  if (!nie.length() && poziomOk) {                      // bezpieczniki etapu 4 (tylko gdy poziom pozwala dzialac)
    if (nTr.etap) nie = "trwa poprzednia naprawa (" + nTr.krotko + ")";
    else if (millis() < NAPR_PO_STARCIE) nie = "ochrona po starcie Pico - jeszcze " + czasTxt((NAPR_PO_STARCIE - millis()) / 1000);
    else if (!nSt.uzbr && !pusty) nie = "autonaprawa nieuzbrojona - wezel nie pracowal jeszcze poprawnie (1 h albo udane wgranie)";
    else if (op == 'R') { if (ileOd(nRstMs, 3, 86400000UL) >= 3) nie = "limit restartow: 3 na dobe"; }
    else { String l = naprLimit(); if (l.length()) nie = l; }
  }
  if (!nie.length() && poziomOk && !NAPR_WYKONUJ) {     // etap heurystyki: wszystko policzone, bez dzialania na wezle
    String k = op == 'R' ? String(akcja) : "krok " + String(st) + ": " + KROK_TXT[st];
    naprawaZapis(2, co + " - zrobilbym teraz: " + k + " [" + ochrTxt(cfg.ochr) + "; wykonywanie wylaczone - etap heurystyki]");
    naprOstZrobMs = millis() | 1; naprOstZrob = krotko; naprOcenaStart(rodz, krotko);
    if (rodz < 12 && !dostOkno(naprLoraMs[rodz], 86400000UL)) { naprLoraMs[rodz] = millis() | 1; queueLora("PICO: autonaprawa (obserwacja): " + co + " - zrobilbym " + k, 60000); }
    return;
  }
  if (!nie.length() && poziomOk) {                      // wykonanie
    String odp; bool ok;
    if (op == 'R') { ok = !reqCmd; if (ok) { reqCmd = 1; nRstMs[nRstI++ % 3] = millis() | 1; } else odp = "Pico zajete inna operacja"; }
    else {
      ok = naprKrok(st, odp);
      if (ok) {
        nOstWgrMs = millis() | 1; nSt.ostWgr = timeFromNtp() ? (uint32_t)time(nullptr) : 0; nSt.ileWgr++;
        if (cfg.autoLim == 0) nSt.blok = 1;
        nStZapisz();
      }
    }
    if (ok) {
      nTrStart(op, st, co, krotko); nTr.pusty = pusty;
      String k = op == 'R' ? String(akcja) : "krok " + String(st) + ": " + KROK_TXT[st];
      naprawaZapis(5, co + " - " + k + " [poziom " + ochrTxt(cfg.ochr) + "]");
      queueLora("PICO: autonaprawa: " + co + " - wykonuje " + k, 0);
      return;
    }
    nie = odp;
  }
  naprawaZapis(nie.length() ? 3 : 2, co + " - zrobilbym: " + opis + " [od " + ochrTxt(poz) + ", jest " + ochrTxt(cfg.ochr) + "]" +
               (nie.length() ? " (teraz niemozliwe: " + nie + ")" : String("")));
  naprOstZrobMs = millis() | 1; naprOstZrob = krotko; naprOcenaStart(rodz, krotko);
  if (rodz < 12 && !dostOkno(naprLoraMs[rodz], 86400000UL)) {   // LoRa najwyzej raz na dobe na rodzaj
    naprLoraMs[rodz] = millis() | 1;
    queueLora("PICO: autonaprawa (obserwacja): " + co + " - zrobilbym: " + opis, 60000);
  }
}
// ---- Od 1.02.q: obsluga zdarzen dostepu (rdzen 0) - kto, jaka droga, czy uprawniony; zmiany ustawien ze zrodlem ----
static uint32_t dWifiMs = 0, dBleMs = 0, dBleAuthMs = 0, dAdmLokMs = 0, dAdmZdMs = 0, dAdmZdNode = 0, dAdmOkMs = 0, dAdmOkNode = 0, dAdmOdrMs = 0, dAdmOdrNode = 0;
static uint8_t dAdmLokTr = 0;
static uint32_t dZmMs = 0, dCmdMs = 0; static uint8_t dZmK = 0, dZmTr = 0;                  // zmiana czekajaca na ocene restartu (10 s)
static uint32_t dOstZmMs = 0; static uint8_t dOstZmZr = 0; static String dOstZmKto;   // ostatnia zmiana: 1 uprawniona, 2 nieznane zrodlo
static const char* const TR_TXT[5] = {"?", "Wi-Fi (aplikacja/CLI, TCP)", "Bluetooth", "USB", "LoRa"};
static String hexId(uint32_t n) { char b[12]; snprintf(b, sizeof(b), "!%08lx", (unsigned long)n); return String(b); }
static uint8_t dAdmZdLen = 0; static uint32_t dPkiMs = 0, dPkiNode = 0;
static void dostOdrzuc(uint32_t node, bool pewne = true) {
  static uint32_t logMs = 0, logNode = 0;
  if (!(node == dAdmOdrNode && dostOkno(dAdmOdrMs, 60000UL))) pkt(3, 3);   // jedna proba = kilka linii, a aplikacja ponawia (od 1.02.s: ten sam nadawca w ciagu minuty = jedna proba)
  dAdmOdrMs = millis() | 1; dAdmOdrNode = node; dAdmZdMs = 0;
  if (node == logNode && dostOkno(logMs, 600000UL)) return;
  logMs = millis() | 1; logNode = node;
  naprawaZapis(4, String(pewne ? "ODRZUCONA" : "prawdopodobnie odrzucona") + " proba administracji przez LoRa od " + hexId(node) + (pewne ? " (klucz spoza listy admina)" : " (bez odpowiedzi z danymi i bez zmian)"));
  if (!dostOkno(naprLoraMs[11], 86400000UL)) { naprLoraMs[11] = millis() | 1; queueLora("PICO: odrzucona proba administracji wezla przez LoRa od " + hexId(node), 60000); }
}
static String zmKinds(uint8_t k) {
  String r; const char* n[4] = {"konfiguracja", "moduly", "kanaly", "wlasciciel/urzadzenie"};
  for (int i = 0; i < 4; i++) if (k & (1 << i)) r += String(r.length() ? ", " : "") + n[i];
  return r;
}
static void dostPrzyjmij() {                              // zdalny admin przyjety (linia "authorized", odpowiedz z danymi albo zapis ustawien)
  static uint32_t okLog = 0, okNode = 0;
  dAdmOkMs = millis() | 1; dAdmOkNode = dAdmZdNode; dAdmZdMs = 0;
  if (dAdmOkNode == okNode && dostOkno(okLog, 600000UL)) return;
  okLog = millis() | 1; okNode = dAdmOkNode;
  logf("[DOSTEP] zdalny admin przez LoRa od %s - uprawniony\n", dAdmOkNode ? hexId(dAdmOkNode).c_str() : "? (linia zgubiona)");
}
static void dostZmianaKoniec() {                          // 10 s po zapisie: z restartem albo bez, zrodlo, reakcja
  uint8_t k = dZmK, tr = dZmTr; uint32_t ms = dZmMs; dZmMs = 0;
  bool rst = wezZapMs && wezZapMs - ms < 20000UL;      // "Reboot in" w ciagu kilku s po zapisie
  uint8_t zr = 1; String kto;
  if (brActive || dostOkno(brKoniecMs, 120000UL)) kto = "port 4403 Pico (aplikacja przez Pico, po zalogowaniu)";
  else if (pmFwOp() || fwState == 1) kto = "Pico (wgrywanie)";
  else if (tr == 1 || (tr != 4 && dostOkno(dWifiMs, 600000UL) && !dostOkno(dBleAuthMs, 600000UL))) kto = TR_TXT[1];
  else if (tr == 2 || dostOkno(dBleAuthMs, 600000UL)) kto = TR_TXT[2];
  else if (tr == 3) kto = "USB (sesja API Pico)";
  else if (tr == 4 && (dostOkno(dAdmOkMs, 60000UL) || (dostOkno(dAdmZdMs, 60000UL) && !dostOkno(dAdmOdrMs, 60000UL))))
    kto = "LoRa, zdalny admin " + hexId(dAdmOkMs ? dAdmOkNode : dAdmZdNode) + " (uprawniony)";
  else { zr = 2; kto = "NIEZNANE zrodlo"; if (dostOkno(dAdmOdrMs, 600000UL)) kto += " - po odrzuconej probie admina od " + hexId(dAdmOdrNode); }
  dOstZmMs = millis() | 1; dOstZmZr = zr; dOstZmKto = kto;
  String sek = (dSekcjeMs && dSekcjeMs - ms + 30000UL < 60000UL) ? String(", sekcje: ") + dSekcje : String("");   // od 1.02.t: np. "sekcje: LoRa, Security"
  logf("[DOSTEP] zmiana ustawien wezla (%s%s) przez %s - %s\n", zmKinds(k).c_str(), sek.c_str(), kto.c_str(), rst ? "z restartem" : "bez restartu");
  { String sl = sek; sl.toLowerCase();                  // od 1.02.t: sekcja Security = klucze administratora / dostep - zawsze osobne powiadomienie
    if (zr == 1 && sl.indexOf("security") >= 0) {
      logf("[DOSTEP] UWAGA: zmieniona sekcja Security (klucze administratora, dostep zdalny) przez %s - sprawdz, czy zamierzone\n", kto.c_str());
      queueLoraReport(String("PICO: zmiana Security wezla (klucze admina) przez ") + kto, LORA_REPORT_CFG_MS);
    } }
  if (zr == 2) {
    pkt(2, (k & 4) ? 8 : 5);
    naprZrobilbym(9, "zmiana ustawien wezla (" + zmKinds(k) + ") bez uprawnionego zrodla" + (dostOkno(dAdmOdrMs, 600000UL) ? " po odrzuconej probie admina - mozliwe wlamanie" : String("")),
                  "przywrocenie konfiguracji z pakietu", "przywrocenie (nieznana zmiana)", 2, 3, 'C');
  }
}
// Rozbiegane nadawanie wlasnego wezla: nauka zwyklego odstepu (srednia), 5 odstepow ponizej 1/10 sredniej = zgloszenie.
// Zmiana ustawien w ostatnich 2 h: uprawniona = nowy rytm (INFO, nauka od nowa); nieznana = mozliwe wlamanie; brak zmian = awaria wezla.
struct Rytm { uint32_t ost, sr, zgl; uint8_t n, szyb; };
static Rytm rytm[4]; static uint32_t rytmRstMs = 0;
static const char* const RYTM_TXT[4] = {"telemetria urzadzenia", "telemetria srodowiska", "pozycja", "NodeInfo"};
static void rytmNadanie(uint8_t k, uint32_t t) {
  Rytm& r = rytm[k & 3];
  if (!r.ost || (wezStartMs && t - wezStartMs < 600000UL)) { r.ost = t; return; }   // pierwsze nadanie albo 10 min po starcie wezla
  uint32_t dt = t - r.ost; r.ost = t;
  if (r.n >= 4 && r.sr >= 120000UL && dt < r.sr / 10) {
    if (++r.szyb < 5 || dostOkno(r.zgl, 21600000UL)) return;
    r.zgl = millis() | 1; r.szyb = 0;
    String co = String("rozbiegane nadawanie: ") + RYTM_TXT[k & 3] + " co " + czasTxt(dt / 1000) + " (zwykle co " + czasTxt(r.sr / 1000) + ")";
    if (dostOkno(dOstZmMs, 7200000UL) && dOstZmZr == 1) { naprawaZapis(4, co + " - po zmianie ustawien przez " + dOstZmKto + ", nowy rytm"); r.n = 0; r.sr = 0; return; }
    pkt(4, 3);
    if (dostOkno(dOstZmMs, 7200000UL)) { naprawaZapis(4, co + " - po zmianie ustawien z nieznanego zrodla (mozliwe wlamanie)"); return; }
    if (dostOkno(rytmRstMs, 86400000UL)) naprZrobilbym(8, co + " - powtorka po restarcie, bez zmiany ustawien", "naprawa z pakietu", "naprawa (rozbiegane nadawanie)", 2, 1, 'W');
    else { rytmRstMs = millis() | 1; naprZrobilbym(8, co + " - bez zmiany ustawien (awaria wezla?)", "restart wezla (RTS)", "restart (rozbiegane nadawanie)", 1, 0, 'R'); }
    return;
  }
  r.szyb = 0;
  r.sr = r.n ? (r.sr * 3 + dt) / 4 : dt; if (r.n < 250) r.n++;
}
// Od 1.05.b: zamiast listy kontrolnej fraz - tylko ostatnia wersja firmware wezla z API (/frazy.bin, ten sam format pliku) dla straznika wersji.
struct FrazyStan { uint32_t mag; char ver[32]; uint32_t wid, alarm, obsMin; };
static FrazyStan frSt = {0x46525A31u, "", 0, 0, 0}; static bool frWcz = false;
static void werService() {
  static uint32_t tik = 0; if (!dostOkno(tik, 10000UL)) tik = millis() | 1; else return;
  if (!fsReady) return;
  if (!frWcz) { frWcz = true; FrazyStan t; File f = fsP("/frazy.bin").open("/frazy.bin", "r");
    if (f) { if (f.read((uint8_t*)&t, sizeof(t)) == sizeof(t) && t.mag == frSt.mag) frSt = t; f.close(); } }
  char v[40]; memcpy(v, nodeFw, sizeof(v)); v[sizeof(v) - 1] = 0;
  if (!v[0] || fwState == 1 || !strncmp(v, frSt.ver, sizeof(frSt.ver) - 1)) return;
  if (frSt.ver[0]) { naprawaZapis(4, String("nowa wersja wezla ") + v + " (bylo " + frSt.ver + ")");
    strncpy(swStara, frSt.ver, sizeof(swStara) - 1); strncpy(swNowa, v, sizeof(swNowa) - 1); swZmMs = millis() | 1; }   // straznik wersji
  strncpy(frSt.ver, v, sizeof(frSt.ver) - 1); frSt.ver[sizeof(frSt.ver) - 1] = 0;
  File f = fsP("/frazy.bin").open("/frazy.bin", "w"); if (f) { f.write((const uint8_t*)&frSt, sizeof(frSt)); f.close(); }
}
static void ciszaService() {                             // od 1.02.q: cisza logow przy wylaczonym strazniku (obserwacja)
  static uint32_t zgl = 0; static bool plyn = false, sprawdz = false;
  if (!sprawdz && nStWcz) { sprawdz = true; if (nSt.r1) {   // przy okazji: ocena przerwana restartem Pico (raz po starcie)
    naprPrzerw++; naprawaZapis(4, String("ocena: ") + OC_TXT[(nSt.r1 - 1) % 12] + " - przerwana (restart Pico w trakcie 30 min obserwacji)"); nOcZapisz(0); } }
  if (lastRxMs && millis() - lastRxMs < 60000UL) plyn = true;
  if (!plyn || cfg.brakOdp || !heltecMounted || cdcIdx == 0xFF || fwState == 1 || brActive || !lastRxMs) return;
  if (millis() - lastRxMs < 900000UL || dostOkno(zgl, 21600000UL)) return;
  zgl = millis() | 1; plyn = false; pkt(0, 2);
  naprZrobilbym(10, "wezel podlaczony do USB, ale od 15 min nic nie przysyla (straznik wylaczony)", "restart wezla (RTS)", "restart (cisza logow)", 1, 0, 'R');
}
static void dostService() {
  static uint32_t wifiLog = 0, bleLog = 0, bladLog[2] = {0, 0};
  while (dostR != dostW) {
    __sync_synchronize(); DostEv e = dostQ[dostR & 31]; dostR = dostR + 1;
    if (cfg.ochr == 3) continue;
    switch (e.typ) {
      case 1: dWifiMs = e.ms; if (!dostOkno(wifiLog, 300000UL)) { wifiLog = millis() | 1; logText("[DOSTEP] Wi-Fi: polaczenie klienta API z wezlem (aplikacja albo CLI)\n"); } break;
      case 2: dBleMs = e.ms; break;
      case 3: logText("[DOSTEP] Bluetooth: nowe parowanie (kod pokazany na wezle - w logu zamaskowany)\n"); break;
      case 4: dBleAuthMs = e.ms; if (!dostOkno(bleLog, 300000UL)) { bleLog = millis() | 1; logText("[DOSTEP] Bluetooth: klient polaczony i uwierzytelniony\n"); } break;
      case 5: if (dostOkno(dBleAuthMs, 86400000UL)) logf("[DOSTEP] Bluetooth: rozlaczony (sesja %s)\n", czasTxt((e.ms - dBleAuthMs) / 1000).c_str()); dBleAuthMs = 0; break;
      case 6: if (!brActive && e.tr == 3) { pkt(3, 2); naprawaZapis(4, "obcy klient API na porcie szeregowym wezla (nie Pico, nonce " + String(e.x) + ")"); } break;
      case 7: if (!e.x || e.x == (logNodeNum ? logNodeNum : apiNodeNum)) {   // od 1.03.e: admin od wlasnego numeru = aplikacja lokalnie (Wi-Fi/BT), nie LoRa
                dAdmLokMs = e.ms; dAdmLokTr = !e.x ? e.tr : dostOkno(dBleAuthMs, 600000UL) ? 2 : dostOkno(dWifiMs, 600000UL) ? 1 : e.tr; }
              else if (!(dAdmZdMs && dAdmZdNode == e.x)) { if (dAdmZdMs) dostOdrzuc(dAdmZdNode, false); dAdmZdMs = e.ms; dAdmZdNode = e.x; dAdmZdLen = e.len; }
              else if (e.len > dAdmZdLen) dAdmZdLen = e.len; break;
      case 8: if (!dAdmZdMs) { if (dostOkno(dAdmOkMs, 120000UL)) { dAdmOkMs = e.ms; break; }   // ta sama sesja admina (juz przyjety)
                               dAdmZdNode = dostOkno(dPkiMs, 30000UL) ? dPkiNode : 0; }        // linia "Received Admin" zgubiona - nadawca z odpowiedzi PKI
              dostPrzyjmij(); break;
      case 9: dostOdrzuc(dAdmZdMs ? dAdmZdNode : dAdmOdrNode); break;
      case 13: if (dAdmZdMs && e.x == dAdmZdNode) dostOdrzuc(e.x); break;      // blad odeslany nadawcy polecenia admina
      case 14: dPkiMs = e.ms; dPkiNode = e.x; if (dAdmZdMs && e.x == dAdmZdNode) dostPrzyjmij(); break;   // odpowiedz z danymi = przyjety
      case 16: dCmdMs = e.ms; break;
      case 18: {                                         // od 1.02.t: restart / wylaczenie / kasowanie bazy na polecenie
        dCmdMs = e.ms; wezZapMs = millis() | 1;            // restart zapowiedziany - nie liczy sie jako awaria
        const char* co = e.x == 97 ? "restart wezla" : e.x == 98 ? "WYLACZENIE wezla" : "kasowanie bazy wezlow (NodeDB)";
        String kto = e.tr == 1 ? String(TR_TXT[1]) : e.tr == 2 ? String(TR_TXT[2]) : e.tr == 3 ? String("USB (sesja API Pico)") :
                     e.tr == 4 ? (dostOkno(dAdmOkMs, 60000UL) ? "LoRa, zdalny admin " + hexId(dAdmOkNode) + " (uprawniony)" : String("LoRa (zdalny admin)")) : String("?");
        logf("[DOSTEP] %s na polecenie przez %s\n", co, kto.c_str());
        break; }
      case 17: {                                         // od 1.02.t: przywrocenie ustawien fabrycznych z zewnatrz
        const char* kto = e.tr == 1 ? "Wi-Fi (aplikacja/CLI)" : e.tr == 2 ? "Bluetooth" : e.tr == 3 ? "USB" : e.tr == 4 ? "LoRa (zdalny admin)" : "?";
        logf("[DOSTEP] USTAWIENIA FABRYCZNE wezla (%s) zlecone przez %s - wezel traci konfiguracje i klucze; naprawy Pico wstrzymane do przywrocenia konfiguracji (najdluzej 24 h), "
             "konfiguracje mozna przywrocic z pakietu (strona albo komenda LoRa)\n", e.x ? "pelne, z kasowaniem kluczy" : "konfiguracja", kto);
        queueLoraReport(String("PICO: ustawienia fabryczne wezla zlecone przez ") + kto + " - konfiguracja z pakietu: strona albo komenda LoRa", LORA_REPORT_CFG_MS);
        pkt(2, 5);
        break; }
      case 10: if (wlascOpMs && e.ms - wlascOpMs < 120000UL) break;   // od 1.02.t: zapisy domyslnych ustawien po ustawieniach fabrycznych - juz opisane
               if (((wezStartMs && e.ms - wezStartMs < 90000UL) || bootStan == 1) && !(dCmdMs && e.ms - dCmdMs < 5000UL)) break;   // zapisy przy starcie wezla (od 1.02.s: chyba ze tuz po poleceniu - zmiana zaraz po restarcie)
               if (e.tr == 4 && dAdmZdMs) dostPrzyjmij();                      // zapis po poleceniu admina = przyjety
               { uint8_t tr = (e.tr == 4 && !dAdmZdMs && dostOkno(dAdmLokMs, 60000UL)) ? dAdmLokTr : e.tr;   // od 1.03.e
                 if (dZmMs && e.ms - dZmMs < 5000UL) dZmK |= (uint8_t)e.x; else { if (dZmMs) dostZmianaKoniec(); dZmMs = e.ms; dZmK = (uint8_t)e.x; dZmTr = tr; } } break;
      case 11: rytmNadanie((uint8_t)e.tr, e.ms); break;
      case 15: if (e.tr == 8) logText("[DOSTEP] OTA: nowy firmware przeslany i zapisany przez wezel (OTA Success) - restart do nowej wersji\n");
               else logf("[DOSTEP] aktualizacja firmware wezla zlecona przez %s (OTA z aplikacji) - Pico nie restartuje hosta USB z powodu ciszy do konca aktualizacji (max 5 min)\n", e.tr == 1 ? "Wi-Fi" : "Bluetooth");
               break;
      case 12: { uint8_t k = e.tr & 1; pkt(0, 2);
                 if (!dostOkno(bladLog[k], 3600000UL)) { bladLog[k] = millis() | 1;
                   naprawaZapis(4, k ? "w logu wezla blad systemu plikow (LittleFS) - aktualizacja sama nie pomoze, w razie powtorek pelna instalacja"
                                     : "w logu wezla blad pamieci (brak RAM / uszkodzona sterta)"); } } break;
    }
  }
  // bez rozstrzygniecia (linie bywaja gubione): odczyt (krotkie polecenie) bez odpowiedzi z danymi w 5 s, zmiana bez zapisu w 15 s
  if (dAdmZdMs && millis() - dAdmZdMs > (dAdmZdLen <= 3 ? 5000UL : 15000UL)) dostOdrzuc(dAdmZdNode, false);
  if (dZmMs && millis() - dZmMs > 10000UL) dostZmianaKoniec();
}
// Przebieg naprawy: koniec wgrywania/restartu -> 10 min obserwacji -> POMOGLO / nastepny krok drabiny / NIE POMOGLO (+ mail)
static void naprTrwaService() {
  if (!nTr.etap) return;
  String powod;
  if (nTr.etap == 1) {
    if (nTr.op != 'R' && (fwState == 1 || millis() - nTr.ms < 3000)) return;   // wgrywanie trwa (fwState ustawione przy zleceniu)
    if (nTr.op != 'R' && fwState == 3) powod = "wgrywanie nieudane (" + String(fwMsg) + ")";
    else {
      nTr.etap = 2; nTr.obsMs = millis();
      nTr.restW = naprRestI; nTr.crashW = naprCrashI; nTr.radioW = naprRadioI; nTr.fabrW = naprFabrMs;   // od konca wgrania liczymy tylko nowe zdarzenia
      logf("[NAPRAWA] %s: %s wykonane - obserwacja %u min\n", nTr.krotko.c_str(), nTr.op == 'R' ? "restart" : ("krok " + String(nTr.st)).c_str(), (unsigned)(NAPR_OBSERWACJA / 60000));
      return;
    }
  } else {
    if (naprRestI != nTr.restW) powod = "znow nieplanowany restart";
    else if (naprCrashI != nTr.crashW) powod = "znow awaria firmware";
    else if (nTr.op == 'R' && naprRadioI != nTr.radioW) powod = "znow blad radia";
    else if (naprFabrMs != nTr.fabrW && naprFabrRodz != 2) powod = "start bez ustawien (region UNSET)";
    else if (millis() - nTr.obsMs < NAPR_OBSERWACJA) return;
    else if (!heltecMounted || !lastRxMs || millis() - lastRxMs > 120000UL) powod = "wezel milczy albo nie ma go na USB";
  }
  String k = nTr.op == 'R' ? String("restart RTS") : "krok " + String(nTr.st) + " (" + KROK_TXT[nTr.st] + ")";
  String t = nTr.co + " - " + k;
  if (!powod.length()) {
    naprawaZapis(0, t + " - 10 min obserwacji bez problemow");
    queueLora("PICO: autonaprawa POMOGLA - " + t, 0);
    nTr.etap = 0; nTrKoniecMs = millis(); return;
  }
  if (nTr.op != 'R' && nTr.st < 3) {                   // nastepny krok drabiny w tym samym epizodzie (bez ponownego limitu)
    PkgMoz m = pkgMoz(); String p; int nast = krokNast(nTr.st + 1, m, nTr.pusty, p);
    String odp;
    if (nast && naprKrok(nast, odp)) {
      naprawaZapis(1, t + " (" + powod + ") - przechodze do kroku " + String(nast));
      naprawaZapis(5, nTr.co + " - krok " + String(nast) + ": " + KROK_TXT[nast] + " [poziom " + ochrTxt(cfg.ochr) + "]");
      queueLora("PICO: autonaprawa: krok " + String(nTr.st) + " nie pomogl (" + powod + ") - krok " + String(nast) + ": " + KROK_TXT[nast], 0);
      String co = nTr.co, kr = nTr.krotko; bool pu = nTr.pusty; char op = nTr.op;
      nTrStart(op, nast, co, kr.c_str()); nTr.pusty = pu; return;
    }
    if (!nast) powod += "; dalej: " + p; else powod += "; krok " + String(nast) + " nie ruszyl: " + odp;
  }
  naprawaZapis(1, t + " (" + powod + ")");
  queueLora("PICO: autonaprawa NIE POMOGLA - " + t + " (" + powod + ")", 0);
  snprintf(naprMail, sizeof(naprMail), "autonaprawa nie pomogla (%s)", nTr.krotko.c_str());
  nTr.etap = 0; nTrKoniecMs = millis();
}
// ---- Od 1.02.l: wzorzec startu wezla dla wersji firmware (uczenie z 3 dobrych naturalnych startow, bez wymuszania).
// Zmiana wersji (z Pico, OTA, USB) -> wykrywacze z logu startu zawieszone do nauczenia. Petla restartow i awarie dzialaja zawsze.
struct Wzorzec { uint32_t mag; char ver[32]; uint16_t maska, hw; uint8_t n, stan, r1, r2; char fem[16]; };   // stan: 0 uczenie, 1 nauczony, 2 niespojny
static Wzorzec wz = {0x575A4F52u, "", 0xFFFF, 0, 0, 0, 0, 0, ""}; static bool wzWcz = false;
static uint32_t wzOpMs = 0;                              // ostatnia udana operacja na wezle z Pico (zrodlo zmiany wersji)
static const uint8_t WZ_STARTY = 3;
static void wzZapisz() { File f = fsP("/wzorzec.bin").open("/wzorzec.bin", "w"); if (f) { f.write((const uint8_t*)&wz, sizeof(wz)); f.close(); } }
static void wzWczytaj() {
  if (wzWcz || !fsReady) return; wzWcz = true;
  Wzorzec t; File f = fsP("/wzorzec.bin").open("/wzorzec.bin", "r");
  if (f) { if (f.read((uint8_t*)&t, sizeof(t)) == sizeof(t) && t.mag == wz.mag) wz = t; f.close(); }
}
static String wzBity(uint16_t m) { String r; for (int i = 0; i < 10; i++) if (m & (1u << i)) r += String(r.length() ? ", " : "") + WZ_NAZWY[i]; return r; }
static String wzTxt() {
  if (!wz.ver[0]) return "brak (czeka na pierwszy pelny start)";
  if (wz.stan == 1) return String(wz.ver) + " nauczony";
  if (wz.stan == 2) return String(wz.ver) + " NIESPOJNY - Ucz od nowa";
  if (wz.stan == 3) return String(wz.ver) + " tymczasowy z poprzedniej wersji, potwierdzanie " + String(wz.n) + "/" + String(WZ_STARTY);
  return String(wz.ver) + " uczenie " + String(wz.n) + "/" + String(WZ_STARTY);
}
bool wzUczy() { return wz.stan == 0 || wz.stan == 2; }   // stan 3 (tymczasowy) - wykrywacze dzialaja                   // wykrywacze z logu startu bez reakcji
void wzOdNowa(const char* kto) { wzWczytaj(); wz.n = 0; wz.stan = 0; wz.maska = 0xFFFF; wz.fem[0] = 0; wzZapisz(); naprawaZapis(4, String("wzorzec startu - uczenie od nowa (") + kto + ")"); }
static void wzService() {
  wzWczytaj();
  if (!wzNowy) return;
  WzStart w = wzS; wzNowy = false;
  if (!(w.bity & 0x3FF) && !w.ver[0]) {                  // od 1.02.t: zaden znacznik nie doszedl - zapis startu niepelny (np. zaciecie USB), to nie "start bez S:B"
    if (otaMs && millis() - otaMs < 300000UL) logText("[ANALIZA] #N006\n");
    else logText("[ANALIZA] #N007\n");
    return;
  }
  // od 1.02.l: kazdy przeanalizowany start do zdarzen - do testow i pozniejszej analizy wzorca
  logf("[ANALIZA] #N008 %s|%s|%s|%u|%s|%s|%s\n", wzBity(w.bity).c_str(), (w.bity & 0x3FF) == 0x3FF ? "-" : wzBity(0x3FF & ~w.bity).c_str(),
       w.ver[0] ? w.ver : "?", (unsigned)w.hw, w.nvs == 0xFFFF ? "brak linii" : String(w.nvs).c_str(),
       w.fem[0] ? (String(", FEM ") + w.fem).c_str() : "", naprBootWgr ? " (pierwszy start po wgraniu)" : "");
  if (!(w.bity & (1u << 6)) || !w.ver[0]) { static bool raz = false; if (!raz) { raz = true; naprawaZapis(4, "start wezla bez linii S:B (wersja) - wzorzec startu niemozliwy, zostaje kontrola przez API"); } return; }
  if (strcmp(w.ver, wz.ver)) {                           // zmiana wersji firmware wezla
    String zr = wzOpMs && millis() - wzOpMs < 900000UL ? "z Pico" : otaMs && millis() - otaMs < 1800000UL ? "poza Pico - OTA (Wi-Fi/BLE)" : "poza Pico (USB, aplikacja albo nieznane)";
    if (wz.ver[0]) {
      naprawaZapis(4, String("firmware wezla zmieniony ") + zr + ": " + wz.ver + " -> " + w.ver);
      if (verCmp(String(w.ver), String(wz.ver)) < 0) wzSpadekMs = millis() | 1;   // od 1.04.d: tryb awaryjny zacznie od NVS
      queueLora(String("PICO: firmware wezla zmieniony ") + zr + ": " + wz.ver + " -> " + w.ver + " - nowy wzorzec startu w nauce", 60000);
      if (w.hw != wz.hw && wz.hw) naprawaZapis(4, "UWAGA: inny model plytki w firmware (hwVendor " + String(wz.hw) + " -> " + String(w.hw) + ")");
    } else naprawaZapis(4, String("wzorzec startu: pierwsza wersja ") + w.ver + " - uczenie (0/" + String(WZ_STARTY) + ")");
    // od 1.02.m: nauczony wzorzec poprzedniej wersji zostaje jako tymczasowy - znaczniki obecne w nowej wersji dzialaja od razu,
    // znacznik, ktorego nowa wersja nie pisze, znika bez alarmu; 3 dobre starty potwierdzaja wzorzec
    bool bylNauczony = wz.stan == 1 || wz.stan == 3; uint16_t stara = wz.maska;
    strncpy(wz.ver, w.ver, sizeof(wz.ver) - 1); wz.ver[sizeof(wz.ver) - 1] = 0; wz.n = 0; wz.fem[0] = 0; wz.hw = w.hw;
    if (bylNauczony && w.region && !naprBootWgr && (stara & w.bity & 0x1F)) {
      wz.stan = 3; wz.maska = stara & w.bity;
      naprawaZapis(4, String("wzorzec tymczasowy dla ") + w.ver + " z poprzedniej wersji: " + wzBity(wz.maska) + ((stara & ~w.bity & 0x3FF) ? " (nowa wersja nie pisze: " + wzBity(stara & ~w.bity & 0x3FF) + ")" : String("")));
    } else { wz.stan = 0; wz.maska = 0xFFFF; }
  }
  if (w.brak && wz.stan == 1) naprawaZapis(4, "NVS wezla puste (UsedEntries 0) - reset urzadzenia? certyfikat HTTPS wezla utracony");
  if (wz.stan == 1 || wz.stan == 3) {                     // porownanie z wzorcem (nauczonym albo tymczasowym) - tylko regresje w tej samej wersji
    uint16_t brak = wz.maska & ~w.bity;                  // linia FEM tylko jako zwykly znacznik (gdy jest we wszystkich startach), bez porownania ukladu
    String r = brak ? "brak: " + wzBity(brak) : String("");
    if (w.hw != wz.hw) r += String(r.length() ? "; " : "") + "hwVendor " + String(wz.hw) + " -> " + String(w.hw);
    if (r.length()) {
      naprawaZapis(4, String("start wezla niezgodny ze wzorcem ") + (wz.stan == 3 ? "tymczasowym " : "") + wz.ver + ": " + r);
      static uint32_t lMs = 0; if (!lMs || millis() - lMs > 86400000UL) { lMs = millis() | 1; queueLora("PICO: start wezla niezgodny ze wzorcem - " + r, 60000); }
    }
    if (wz.stan == 1 || r.length()) return;              // tymczasowy: start z regresja nie potwierdza i nie zmienia wzorca
    if (!w.region || naprBootWgr) return;                 // tymczasowy: potwierdzanie tylko dobrymi startami
    wz.n++; wz.maska &= w.bity;                           // jak przy nauce: zostaja znaczniki wspolne dla potwierdzajacych startow
    if (wz.n >= WZ_STARTY) { wz.stan = 1; naprawaZapis(4, String("wzorzec startu ") + wz.ver + " potwierdzony (" + String(WZ_STARTY) + " starty): " + wzBity(wz.maska)); }
    else logf("[NAPRAWA] wzorzec tymczasowy %s: potwierdzanie %u/%u\n", wz.ver, (unsigned)wz.n, (unsigned)WZ_STARTY);
    wzZapisz(); return;
  }
  if (wz.stan == 2) return;
  if (!w.region || naprBootWgr) {                        // do nauki tylko dobre, naturalne starty (bez UNSET, nie pierwszy po wgraniu)
    logf("[ANALIZA] #N009 %s|%s\n", wz.ver, naprBootWgr ? "pierwszy po wgraniu" : "region UNSET");
    return;
  }
  wz.maska &= w.bity; wz.n++;
  if (wz.n >= WZ_STARTY) {
    wz.stan = 1;
    if (!(wz.maska & 0x1F)) naprawaZapis(4, String("wzorzec ") + wz.ver + ": brak znanych znacznikow plikow prefs - zostaje kontrola przez API");
    naprawaZapis(4, String("wzorzec startu ") + wz.ver + " nauczony (" + String(WZ_STARTY) + " starty): " + wzBity(wz.maska));
    queueLora(String("PICO: wzorzec startu ") + wz.ver + " nauczony - autonaprawa z logu startu znow aktywna", 60000);
  } else logf("[NAPRAWA] wzorzec startu %s: uczenie %u/%u\n", wz.ver, (unsigned)wz.n, (unsigned)WZ_STARTY);
  wzZapisz();
}
// Od 1.02.m: zdrowie radia w pracy - "Lora RX" na godzine; srednia z ostatnich 24 h; brak odbioru 3 h przy sredniej >= 5/h = wpis (obserwacja)
static uint16_t rxGodz[24] = {0}; static uint8_t rxGI = 0, rxGN = 0; static uint32_t rxGMs = 0, rxPoprz = 0; static uint8_t rxCisza = 0; static bool rxZgl = false;
static void rxService() {
  if (!rxGMs) { rxGMs = millis(); rxPoprz = rxLoraIle; return; }
  if (millis() - rxGMs < 3600000UL) return;
  rxGMs = millis(); uint32_t teraz = rxLoraIle, ile = teraz - rxPoprz; rxPoprz = teraz;
  bool ok = heltecMounted && fwState != 1 && lastRxMs && millis() - lastRxMs < 600000UL;   // godzina z dzialajacym logiem wezla
  if (!ok) { rxCisza = 0; return; }                    // od 1.02.p: godzina bez obserwacji przerywa cisze (bez sklejania okresow)
  uint32_t sum = 0; for (int i = 0; i < rxGN; i++) sum += rxGodz[i]; uint32_t sr = rxGN ? sum / rxGN : 0;
  if (ile == 0) { if (++rxCisza >= 3 && rxGN >= 6 && sr >= 5 && !rxZgl) { rxZgl = true;
      pkt(1, 2);
      naprawaZapis(4, "brak odbioru LoRa od " + String(rxCisza) + " h (zwykle ok. " + String(sr) + " pakietow/h) - radio/antena? (obserwacja)");
      queueLora("PICO: wezel nie odbiera nic z LoRa od " + String(rxCisza) + " h (zwykle ~" + String(sr) + "/h)", 60000); } }
  else { if (rxZgl) naprawaZapis(4, "odbior LoRa wrocil (" + String(ile) + " pakietow w ostatniej godzinie)"); rxCisza = 0; rxZgl = false; }
  rxGodz[rxGI] = ile > 65535 ? 65535 : ile; rxGI = (rxGI + 1) % 24; if (rxGN < 24) rxGN++;
}
// Uzbrojenie: wezel pracowal poprawnie 1 h (na USB, dane plyna, bez nieplanowanych restartow) albo udane wgranie z Pico
static void naprUzbrService() {
  static uint32_t zleMs = 0; static bool zleUst = false; static uint8_t restW = 0, fwPrev = 0;
  if (fwPrev == 1 && fwState == 2) wzOpMs = millis() | 1;
  if (fwPrev == 1 && fwState == 2 && !nTr.etap && (!nSt.uzbr || nSt.blok)) {   // udane wgranie/konfiguracja recznie (strona, skrypt, LoRa)
    wzOpMs = millis() | 1;                              // od 1.02.l: zmiana wersji po tym = "z Pico"
    bool byl = nSt.blok; nSt.uzbr = 1; nSt.blok = 0; nStZapisz();
    naprawaZapis(4, String("udana operacja na wezle z Pico - autonaprawa uzbrojona") + (byl ? ", blokada wgran zdjeta" : ""));
  }
  fwPrev = fwState;
  bool dobrze = heltecMounted && lastRxMs && millis() - lastRxMs < 120000UL && fwState != 1 && naprRestI == restW;
  restW = naprRestI;
  if (!dobrze || !zleUst) { zleMs = millis(); zleUst = true; }
  if (!nSt.uzbr && millis() - zleMs >= 3600000UL) { nSt.uzbr = 1; nStZapisz(); naprawaZapis(4, "wezel pracuje poprawnie od 1 h - autonaprawa uzbrojona"); }
}
void naprOdblokuj(const char* kto) {
  nStWczytaj(); nSt.blok = 0; nSt.ostWgr = 0; nOstWgrMs = 0; nStZapisz();
  naprawaZapis(4, String("limit wgran autonaprawy zdjety (") + kto + ")");
}
// Od 1.02.f: starty Pico od wlaczenia zasilania z ostatniej doby (plik /por.bin na malym FS, 8 czasow unix) - zapis po NTP
static void porService() {
  if (!timeFromNtp()) return;
  uint32_t t[8] = {0}, now = (uint32_t)time(nullptr);
  { File f = fsP("/por.bin").open("/por.bin", "r"); if (f) { f.read((uint8_t*)t, sizeof(t)); f.close(); } }
  if (porNowy) {
    porNowy = false; uint32_t st = now - millis() / 1000; int k = 0; pkt(5, 1);   // od 1.02.q: punkt "Zasilanie"
    for (int i = 0; i < 8; i++) if (!t[i] || t[i] < t[k]) k = i;   // najstarszy albo pusty
    t[k] = st;
    File f = fsP("/por.bin").open("/por.bin", "w"); if (f) { f.write((const uint8_t*)t, sizeof(t)); f.close(); }
  }
  porGotowe = true; porDoba = 0;
  for (int i = 0; i < 8; i++) if (t[i] && t[i] <= now && now - t[i] < 86400UL) porDoba++;
}
// ---- Od 1.03.a: kopia ustawien wezla (nauka konfiguracji) - na razie tylko zrzut i zapis, bez przywracania ----
// Rdzen 1: po 12 h pracy wezla bez restartu i bez zmian ustawien, potem raz na dobe (albo przycisk Przyjmij): want_config przez API,
// ramki config/moduleConfig/channel/wlasny node_info do chunkBuf. Rdzen 0: SHA-256, porownanie z poprzednia kopia, szyfrowanie
// kluczem Pico (jak konfiguracja w pakiecie) i zapis /kopia.bin (duzy FS / zewnetrzny flash). Nie nadpisuje, gdy nowe ustawienia
// wygladaja na reset fabryczny (region UNSET, inny klucz prywatny) - wtedy tylko wlasciciel (Przyjmij). Tresc nigdy w logu.
// Od 1.05.a: ostatni legalny dostep do ustawien wezla (aplikacja Wi-Fi/BT po uwierzytelnieniu, admin lokalny albo uprawniony zdalny,
// port 4403 Pico, operacje Pico, przywrocenie z kopii, zmiana z uprawnionego zrodla). Napisy z logu tylko WSTRZYMUJA reakcje.
static uint32_t legalnyMs() {
  uint32_t m = 0;
  for (uint32_t z : { dWifiMs, dBleAuthMs, dAdmLokMs, dAdmOkMs, (uint32_t)wlascOpMs, wzOpMs, brKoniecMs, kpRestMs, dOstZmZr == 1 ? dOstZmMs : 0u })
    if (z && (!m || (int32_t)(z - m) > 0)) m = z;
  if (brActive) m = millis() | 1;
  return m;
}
static bool kopiaJestA() { return kopiaFs().exists("/kopia.bin"); }
static uint32_t kopiaBladMs = 0;                       // od 1.06.b: ostatnia nieudana proba odczytu ustawien
static void kopiaService1() {
  static uint32_t ostMs = 0, startMs = 0;
  if (!cfg.kopiaUst || kopiaStan || fwState == 1 || brActive || seq || awTrwa() || obronaWstrzymana() || !heltecMounted || pmWoke || pmOn) return;
  // od 1.06.b: nie zabiera USB milczacemu wezlowi (pierwszenstwo ma straznik / naprawa) i po bledzie czeka 1 h
  if (!kopiaWymus && kopiaBladMs && millis() - kopiaBladMs < 3600000UL) return;
  if (!kopiaWymus && (!lastRxMs || millis() - lastRxMs > 900000UL) && millis() - lastApiUse > 1200000UL) return;
  uint32_t t = millis();
  if (!startMs) startMs = t | 1;
  // Od 1.03.a (uwaga wlasciciela): zrzut dopiero po 12 h pracy wezla bez restartu i 12 h po ostatniej zmianie ustawien -
  // kopia to ustawienia sprawdzone w pracy, a nie stan zaraz po resecie fabrycznym albo pomylce. "Przyjmij" ze strony - od razu.
  bool maA = kopiaJestA();                              // od 1.05.a: z kopia A - porownanie co godzine (10 min po starcie wezla) i 2 min po legalnej sesji
  const uint32_t SPOK = maA ? 600000UL : 43200000UL;
  uint32_t lg = legalnyMs(); bool poSesji = maA && lg && ostMs && (int32_t)(lg - ostMs) > 0 && (int32_t)(t - lg) > 120000L;
  // od 1.03.b: roznice czasu ZE ZNAKIEM - znacznik zapisany przez drugi rdzen tuz po odczycie t (albo startMs = t|1) jest "w przyszlosci";
  // bez znaku t - ost zawijalo sie do ~49 dni i zrzut szedl od razu (rano po 19 s, potem 1 h po starcie Pico)
  uint32_t ost = startMs;                               // ostatni start wezla: ESP-ROM, baner albo znikniecie z USB
  for (uint32_t z : { (uint32_t)wezStartMs, (uint32_t)awBanerMs, (uint32_t)awTikMs, (uint32_t)dSekcjeMs }) if (z && (int32_t)(z - ost) > 0) ost = z;
  bool wym = kopiaWymus;
  if (!wym) {
    if ((int32_t)(t - ost) < (int32_t)(poSesji ? 120000UL : SPOK)) return;   // za krotko od startu wezla / zmiany ustawien
    if (!poSesji && ostMs && (int32_t)(t - ostMs) < (maA ? 3600000L : 86400000L) && !(dSekcjeMs && (int32_t)(dSekcjeMs - ostMs) > 0)) return;
  } else if (wezStartMs && (int32_t)(t - wezStartMs) < 120000L) return;
  if (!wspWez(WSP_KOPIA)) return;
  ostMs = t | 1; kopiaN = 0; for (int i = 0; i < 4; i++) kopiaIle[i] = 0;
  kopiaZb = true;
  bool ok; uint32_t apiPrzed = lastApiUse;             // od 1.06.b: nieudana proba bez odpowiedzi nie liczy sie jako uzycie API (straznik)
  if (apiStala) {                                      // stala sesja: tylko ponowne want_config
    apiConfigDone = false; ok = usbWriteAll(API_WANTCFG, sizeof(API_WANTCFG));
    uint32_t t0 = millis(); while (ok && millis() - t0 < 20000 && !apiConfigDone) apiPump(50);
    ok = ok && apiConfigDone; apiPump(300);
  } else {
    ok = apiConnect() && apiConfigDone;
    usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); apiMode = false;
  }
  kopiaZb = false;
  kopiaWymus = false;
  if (!ok || !kopiaIle[0] || !kopiaIle[2]) {
    memset(chunkBuf, 0, kopiaN); kopiaN = 0; wspOddaj(WSP_KOPIA);
    ostMs = maA ? (t | 1) : (t - 86400000UL + 3600000UL);   // ponowienie za godzine (od 1.06.b: z kopia A interwal 1 h - wczesniej proba co ~25 s)
    kopiaBladMs = t | 1;                                 // od 1.06.b: po nieudanej probie co najmniej 1 h przerwy
    if (!apiNodeNum) lastApiUse = apiPrzed;              // wezel nie odpowiedzial wcale - nie jest w trybie API, straznik ciszy nie czeka
    logText("[PICO] Kopia ustawien wezla: niepelna odpowiedz API - ponowie za godzine\n");
    return;
  }
  kopiaStan = wym ? 3 : 2;                             // rdzen 0: szyfrowanie i zapis (3 = przyjete przez wlasciciela, bez kontroli)
}
// Od 1.03.a: kopia na duzym FS (zewnetrzny flash, gdy aktywny) - maly FS zostaje dla ustawien i zdarzen. Duzy LittleFS jest
// formatowany po aktualizacji Pico - wtedy kopia przechodzi przez RAM (setup, przed formatem) i wraca na nowy FS.
static FS& kopiaFs() { return xfStan == 1 ? XfFS : LittleFS; }
void lfsFormatZKopia() {                               // rdzen 0; bufor: wlasny albo trzymany przez odbior pakietu (ten sam watek)
  bool wl = wspWez(WSP_KOPIA), moge = wl || wspKto == WSP_UPLOAD; size_t n = 0;
  size_t nb = 0;                                       // od 1.05.a: takze kopia pewna B
  if (moge) { File k = LittleFS.open("/kopia.bin", "r"); if (k) { if (k.size() <= CHUNK_MAX / 2) n = k.read(chunkBuf, k.size()); k.close(); }
              File b = LittleFS.open("/kopiaB.bin", "r"); if (b) { if (b.size() <= CHUNK_MAX / 2) nb = b.read(chunkBuf + CHUNK_MAX / 2, b.size()); b.close(); } }
  LittleFS.format(); LittleFS.begin(); nlInit();
  if (n) { File k = LittleFS.open("/kopia.bin", "w"); bool ok = k && k.write(chunkBuf, n) == n; if (k) k.close(); if (!ok) LittleFS.remove("/kopia.bin"); memset(chunkBuf, 0, n); }
  if (nb) { File k = LittleFS.open("/kopiaB.bin", "w"); bool ok = k && k.write(chunkBuf + CHUNK_MAX / 2, nb) == nb; if (k) k.close(); if (!ok) LittleFS.remove("/kopiaB.bin"); memset(chunkBuf + CHUNK_MAX / 2, 0, nb); }
  if (wl) wspOddaj(WSP_KOPIA);
}
// Region LoRa i klucz prywatny z ramek kopii (do kontroli przed nadpisaniem)
static void kopiaAnaliza(const uint8_t* b, size_t n, uint8_t& region, uint8_t klucz[8]) {
  region = 0; memset(klucz, 0, 8);
  for (size_t o = 0; o + 2 <= n;) {
    uint16_t l = (b[o] << 8) | b[o + 1]; const uint8_t *p = b + o + 2, *e = p + l; o += 2 + l; if (o > n) break;
    while (p < e) {
      uint64_t tag; if (!pbVarint(p, e, tag)) break;
      if ((tag & 7) == 0) { uint64_t v; if (!pbVarint(p, e, v)) break; continue; }
      if ((tag & 7) != 2) break;
      uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) break;
      if ((tag >> 3) == 9) {                            // od 1.05.a: ModuleConfig.telemetry (6): interwaly 1 (urzadzenie), 2 (srodowisko)
        const uint8_t *q = p, *qe = p + L; uint64_t t2, L2;
        if (pbVarint(q, qe, t2) && (t2 >> 3) == 6 && (t2 & 7) == 2 && pbVarint(q, qe, L2) && L2 <= (uint64_t)(qe - q)) {
          int64_t a = pbU(q, q + L2, 1), b = pbU(q, q + L2, 2); if (a <= 0) a = 1800; if (b <= 0) b = 1800;
          telIntMin = (uint16_t)min((int64_t)65535, min(a, b)); } }
      if ((tag >> 3) != 5) { p += L; continue; }        // tylko FromRadio.config
      const uint8_t *q = p, *qe = p + L; p += L;
      while (q < qe) {
        uint64_t t2; if (!pbVarint(q, qe, t2)) break;
        if ((t2 & 7) != 2) { if (!pbSkip(q, qe, t2 & 7)) break; continue; }
        uint64_t L2; if (!pbVarint(q, qe, L2) || L2 > (uint64_t)(qe - q)) break;
        if ((t2 >> 3) == 6) { int64_t r = pbU(q, q + L2, 7); if (r > 0 && r < 256) region = (uint8_t)r; }   // LoRaConfig.region
        if ((t2 >> 3) == 8) {                                                                                 // SecurityConfig.private_key
          const uint8_t *s2 = q, *se = q + L2;
          while (s2 < se) { uint64_t t3; if (!pbVarint(s2, se, t3)) break;
            if ((t3 >> 3) == 2 && (t3 & 7) == 2) { uint64_t L3; if (!pbVarint(s2, se, L3) || L3 > (uint64_t)(se - s2)) break;
              if (L3) { uint8_t d[32]; Sha256 hs; shaInit(hs); shaUpd(hs, s2, L3); shaFin(hs, d); memcpy(klucz, d, 8); memset(d, 0, 32); } s2 += L3; continue; }
            if (!pbSkip(s2, se, t3 & 7)) break; }
        }
        q += L2;
      }
    }
  }
}
// Od 1.05.a: rozne sekcje dwoch zrzutow (klucz sekcji + skrot FNV); tylko nazwy - nigdy wartosci
static int kopiaSekcje(const uint8_t* b, size_t n, uint16_t* kk, uint32_t* hh, int mx) {
  int c = 0;
  for (size_t o = 0; o + 2 <= n && c < mx;) {
    uint16_t l = (b[o] << 8) | b[o + 1]; const uint8_t *p = b + o + 2, *e = p + l; o += 2 + l; if (o > n) break;
    while (p < e) { uint64_t t; if (!pbVarint(p, e, t)) break; if ((t & 7) == 0) { uint64_t v; if (!pbVarint(p, e, v)) break; continue; }
      if ((t & 7) != 2) break; uint64_t L; if (!pbVarint(p, e, L) || L > (uint64_t)(e - p)) break;
      const uint8_t *q = p, *qe = p + L; uint32_t f = t >> 3; uint16_t key = 0;
      { const uint8_t* r = q; uint64_t t2; if (!pbVarint(r, qe, t2)) break;
        if (f == 5) { uint32_t sub = t2 >> 3; if (sub == 9 || sub == 10) break; key = 0x100 | sub; }
        else if (f == 9) key = 0x200 | (t2 >> 3);
        else if (f == 10) { int64_t ix = pbU(q, qe, 1); key = 0x300 | (ix > 0 ? (uint16_t)ix : 0); }
        else if (f == 4) { key = 0x400; const uint8_t* u = q; while (u < qe) { uint64_t t3; if (!pbVarint(u, qe, t3)) break;
            if ((t3 >> 3) == 2 && (t3 & 7) == 2) { uint64_t L3; if (!pbVarint(u, qe, L3) || L3 > (uint64_t)(qe - u)) break; q = u; qe = u + L3; break; }
            if (!pbSkip(u, qe, t3 & 7)) break; } }
        else break; }
      uint32_t h = 2166136261u; for (const uint8_t* r = q; r < qe; r++) { h ^= *r; h *= 16777619u; }
      kk[c] = key; hh[c] = h; c++; break; }
  }
  return c;
}
static String kopiaRoznice(const uint8_t* a, size_t na, const uint8_t* b, size_t nb) {
  static const char* const CN[] = {"?", "device", "position", "power", "network", "display", "lora", "bluetooth", "security"};
  static const char* const MN[] = {"?", "mqtt", "serial", "ext_notification", "store_forward", "range_test", "telemetry", "canned", "audio", "remote_hw", "neighbor_info", "ambient", "detection", "paxcounter"};
  uint16_t ka[48], kb[48]; uint32_t ha[48], hb[48]; int ca = kopiaSekcje(a, na, ka, ha, 48), cb = kopiaSekcje(b, nb, kb, hb, 48);
  String r;
  auto nazwa = [&](uint16_t k) -> String { uint16_t g = k >> 8, s = k & 0xFF;
    if (g == 1) return String("config.") + (s < 9 ? CN[s] : "?"); if (g == 2) return String("modul.") + (s < 14 ? MN[s] : "?");
    if (g == 3) return "kanal " + String(s); return String("wlasciciel"); };
  for (int i = 0; i < ca; i++) { int j = 0; while (j < cb && kb[j] != ka[i]) j++; if (j == cb || hb[j] != ha[i]) r += (r.length() ? ", " : "") + nazwa(ka[i]); }
  for (int j = 0; j < cb; j++) { int i = 0; while (i < ca && ka[i] != kb[j]) i++; if (i == ca) r += (r.length() ? ", " : "") + nazwa(kb[j]); }
  return r;
}
static bool kopiaDoB(const char* dlaczego) {             // kopia A -> pewna B (kopiowanie pliku)
  File a = kopiaFs().open("/kopia.bin", "r"); if (!a) return false;
  File b = kopiaFs().open("/kopiaB.tmp", "w"); bool ok = !!b; uint8_t buf[256];
  while (ok && a.available()) { int k = a.read(buf, sizeof(buf)); ok = k > 0 && b.write(buf, k) == (size_t)k; }
  a.close(); if (b) b.close(); memset(buf, 0, sizeof(buf));
  if (ok) { kopiaFs().remove("/kopiaB.bin"); ok = kopiaFs().rename("/kopiaB.tmp", "/kopiaB.bin"); } else kopiaFs().remove("/kopiaB.tmp");
  logf("[PICO] Kopia pewna B: %s (%s)\n", ok ? "zapisana z kopii biezacej A" : "BLAD zapisu", dlaczego);
  return ok;
}
static void kopiaZapisz0() {
  if (kopiaStan != 2 && kopiaStan != 3) return;
  if (xfStan != 1 && lfsZajety()) return;              // wgrywanie czyta pakiet z LittleFS - zapis pozniej (bufor trzymany)
  uint16_t n = kopiaN; uint8_t sha[32]; Sha256 hs; shaInit(hs); shaUpd(hs, chunkBuf, n); shaFin(hs, sha);
  KopiaHdr h; memset(&h, 0, sizeof(h)); bool rowna = false, stara = false; KopiaHdr o; memset(&o, 0, sizeof(o));
  { File f = kopiaFs().open("/kopia.bin", "r");
    if (f) { if (f.read((uint8_t*)&o, sizeof(o)) == sizeof(o) && !memcmp(o.mag, "KOPC", 4)) { stara = true; rowna = !memcmp(o.sha, sha, 32); } f.close(); } }
  uint8_t reg = 0, kl[8]; kopiaAnaliza(chunkBuf, n, reg, kl);
  static const uint8_t ZERO[8] = {0};
  const char* podejrz = nullptr;                       // ustawienia, ktore wygladaja na reset fabryczny / pomylke - kopia NIE nadpisana
  if (kopiaStan != 3 && !rowna) {
    if (!reg) podejrz = "region LoRa nieustawiony (UNSET)";
    else if (stara && memcmp(o.klucz, ZERO, 8) && memcmp(o.klucz, kl, 8)) podejrz = "inny klucz prywatny wezla (reset fabryczny?)";
  }
  char op[96]; snprintf(op, sizeof(op), "config %u, moduly %u, kanaly %u, wlasciciel %s, %u B", kopiaIle[0], kopiaIle[1], kopiaIle[2], kopiaIle[3] ? "tak" : "nie", (unsigned)n);
  // od 1.05.a: porownanie sekcji z kopia A (bez danych zmiennych: sessionkey, device_ui, stan wlasnego wezla - tylko User)
  static uint32_t ostSpr = 0; bool pierwsze = !ostSpr; uint32_t lg = legalnyMs();
  bool poPrzywr = kopiaStan != 3 && kpRestMs && lg == kpRestMs && (pierwsze || (int32_t)(kpRestMs - ostSpr) > 0);   // ostatni "legalny" ruch = przywrocenie przez Pico
  bool legal = kopiaStan == 3 || (lg && !poPrzywr && (pierwsze || (int32_t)(lg - ostSpr) > 0));
  if (kpPodejrz && kopiaStan != 3) legal = dOstZmZr == 1 && dOstZmMs && (int32_t)(dOstZmMs - ostSpr) > 0;
  ostSpr = millis() | 1;
  String zm;
  if (stara && !rowna && kopiaStan != 3 && o.len && n + o.len <= CHUNK_MAX) {
    File f = kopiaFs().open("/kopia.bin", "r"); bool okA = false;
    if (f) { okA = f.seek(sizeof(o)) && f.read(chunkBuf + n, o.len) == o.len; f.close(); }
    if (okA) { uint8_t k[32]; pkgKlucz(k); cfgpStrumien(k, o.nonce, o.len, 0, chunkBuf + n, o.len); memset(k, 0, sizeof(k));
      uint8_t s2[32]; Sha256 h2; shaInit(h2); shaUpd(h2, chunkBuf + n, o.len); shaFin(h2, s2);
      if (!memcmp(s2, o.sha, 32)) zm = kopiaRoznice(chunkBuf, n, chunkBuf + n, o.len); else zm = "?";
      memset(chunkBuf + n, 0, o.len); }
    if (!zm.length()) { rowna = true; kpPodejrz = false; }   // roznia sie tylko dane zmienne
  }
  if (zm.length() && zm != "?" && poPrzywr) {          // po przywroceniu z kopii nadal roznica - kopia nie pomogla, nastepny krok
    naprawaZapis(1, "ochrona ustawien: po przywroceniu nadal inne (" + zm + ")"); kpCo = "po przywroceniu nadal inne: " + zm; kpZad = 1;
    memset(chunkBuf, 0, n); kopiaN = 0; memset(kl, 0, sizeof(kl)); kopiaStan = 0; wspOddaj(WSP_KOPIA); return;
  }
  if (zm.length() && zm != "?" && !legal) {            // NIEAUTORYZOWANA zmiana - kopia zostaje, reakcja w kpReakcja (po zwolnieniu bufora)
    // od 1.06.e: roznica sprzed startu Pico (pochodzenie nieznane) - tylko alarm, takze przy kolejnych porownaniach, az wlasciciel
    // zdecyduje (Przyjmij obecne / Przywroc z kopii); przywracanie tylko przy zmianie zauwazonej w trakcie pracy Pico
    bool znow = kpPodejrz && !pierwsze && kpCo == "nieautoryzowana zmiana: " + zm;
    bool alarm = pierwsze || znow;
    if (!znow) {
      naprawaZapis(alarm ? 7 : 5, (alarm ? "zmiana ustawien wezla sprzed startu Pico (" : "NIEAUTORYZOWANA zmiana ustawien wezla (") + zm +
        (alarm ? ") - nie wiem, czy legalna: tylko alarm (Przyjmij obecne albo Przywroc z kopii)" : ") - bez legalnego dostepu"));
      pkt(3, 5);
      queueLora("PICO: " + String(alarm ? "zmiana ustawien wezla sprzed startu Pico (" : "NIEAUTORYZOWANA zmiana ustawien wezla (") + zm + ")" +
        (alarm ? " - tylko alarm, decyzja wlasciciela" : " - przywracam z kopii"), 0);
    }
    kpCo = "nieautoryzowana zmiana: " + zm; kpZad = alarm ? 9 : 1; kpPodejrz = alarm;
    memset(chunkBuf, 0, n); kopiaN = 0; memset(kl, 0, sizeof(kl)); kopiaStan = 0; wspOddaj(WSP_KOPIA); return;
  }
  if (zm.length() && legal && kopiaStan != 3 && !kopiaFs().exists("/kopiaB.bin")) kopiaDoB("pierwsza zmiana - poprzednia kopia biezaca jako pewna");
  if (zm.length()) { kpPodejrz = false; logf("[PICO] Kopia ustawien wezla: legalna zmiana (%s) - nowa kopia biezaca A\n", zm.c_str()); }
  if (rowna) logf("[PICO] Kopia ustawien wezla: bez zmian (%s)\n", op);
  else if (podejrz) {
    logf("[PICO] Kopia ustawien wezla: NIE nadpisana - %s; zostaje poprzednia. Jesli zmiana celowa: przycisk Przyjmij obecne ustawienia\n", podejrz);
    static uint32_t zgl = 0; if (!zgl || millis() - zgl > 86400000UL) { zgl = millis() | 1; queueLora(String("PICO: ustawienia wezla podejrzane (") + podejrz + ") - kopia nie nadpisana", 60000); }
  }
  else {
    uint8_t k[32]; pkgKlucz(k);
    memcpy(h.mag, "KOPC", 4); h.wer = 2;                // od 1.03.b: v2 = naglowek ze skrotem klucza (v1 o 8 B krotszy)
    for (int i = 0; i < 4; i++) h.ile[i] = kopiaIle[i];   // od 1.04.d: petla byla przez pomylke w komentarzu
    { int32_t hw = nodeHw; uint16_t m = hw > 0 && hw < 0xFFFF ? (uint16_t)hw : 0; h.r[0] = m & 0xFF; h.r[1] = m >> 8; }   // od 1.04.d: model plytki (0 = brak)
    h.region = reg; memcpy(h.klucz, kl, 8);
    h.nonce = rp2040.hwrand32(); h.len = n; h.czas = timeFromNtp() ? (uint32_t)time(nullptr) : 0; memcpy(h.sha, sha, 32);
    strncpy(h.fw, nodeFw[0] ? nodeFw : cfg.fwOst.c_str(), sizeof(h.fw) - 1);
    cfgpStrumien(k, h.nonce, n, 0, chunkBuf, n);       // szyfrowanie w miejscu
    memset(k, 0, sizeof(k));
    bool ok = false;
    { File f = kopiaFs().open("/kopia.tmp", "w");
      if (f) { ok = f.write((const uint8_t*)&h, sizeof(h)) == sizeof(h) && f.write(chunkBuf, n) == n; f.close(); } }
    if (ok) { kopiaFs().remove("/kopia.bin"); ok = kopiaFs().rename("/kopia.tmp", "/kopia.bin"); }
    else kopiaFs().remove("/kopia.tmp");
    logf(ok ? "[PICO] Kopia ustawien wezla: zapisana%s (%s, firmware %s) - zaszyfrowana kluczem Pico\n" : "[PICO] Kopia ustawien wezla: BLAD zapisu%s (%s, %s)\n",
         kopiaStan == 3 ? " - przyjeta przez wlasciciela" : "", op, h.fw);
  }
  memset(chunkBuf, 0, n); kopiaN = 0; memset(kl, 0, sizeof(kl));   // klucze i PSK nie zostaja w RAM
  kopiaStan = 0; wspOddaj(WSP_KOPIA);
}
String kopiaTxt() {                                    // do /info - bez tresci
  if (!cfg.kopiaUst) return "kopia ustawien wezla: wylaczona";
  if (xfStan != 1 && lfsZajety()) return "kopia ustawien wezla: (trwa wgrywanie)";
  File f = kopiaFs().open("/kopia.bin", "r"); KopiaHdr h; bool ok = false;
  if (f) { ok = f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && !memcmp(h.mag, "KOPC", 4); f.close(); }
  if (!ok) return "kopia ustawien wezla: jeszcze brak (pierwsza po 12 h pracy wezla bez restartu albo przycisk Przyjmij)";
  char b[160], d[24] = "?";
  if (h.czas) { time_t c = h.czas; struct tm tm; localtime_r(&c, &tm); strftime(d, sizeof(d), "%Y-%m-%d %H:%M", &tm); }
  h.fw[sizeof(h.fw) - 1] = 0;
  uint16_t md = h.r[0] | (h.r[1] << 8); char ms[16] = ""; if (md) snprintf(ms, sizeof(ms), ", model %u", (unsigned)md);
  snprintf(b, sizeof(b), "kopia ustawien wezla: %s, firmware %s%s (config %u, moduly %u, kanaly %u, wlasciciel %s, %lu B)", d, h.fw[0] ? h.fw : "?", ms,
           h.ile[0], h.ile[1], h.ile[2], h.ile[3] ? "tak" : "nie", (unsigned long)h.len);
  String r = b;                                        // od 1.05.a: kopia pewna B
  KopiaHdr g; File fb = kopiaFs().open("/kopiaB.bin", "r"); bool jb = false;
  if (fb) { jb = fb.read((uint8_t*)&g, sizeof(g)) == sizeof(g) && !memcmp(g.mag, "KOPC", 4); fb.close(); }
  if (jb) { char d2[24] = "?"; if (g.czas) { time_t c = g.czas; struct tm tm; localtime_r(&c, &tm); strftime(d2, sizeof(d2), "%Y-%m-%d %H:%M", &tm); }
            g.fw[sizeof(g.fw) - 1] = 0; r += "; pewna B: " + String(d2) + ", firmware " + String(g.fw[0] ? g.fw : "?") + (memcmp(g.sha, h.sha, 32) ? "" : " (= A)"); }
  else r += "; pewna B: jeszcze brak (A po 24 h spokojnej pracy)";
  return r;
}
// Od 1.04.e: czy kopia nadaje sie do przywrocenia (kompletna, ten sam model plytki). Stare kopie 1.03.b-1.04.c maja zerowe liczniki - wtedy
// decyduje dlugosc, a pelna kontrola (liczba sekcji) jest przy odszyfrowaniu.
static String ver3(const String& v) { int k = 0; for (unsigned i = 0; i < v.length(); i++) if (v[i] == '.' && ++k == 3) return v.substring(0, i); return v; }
static bool kopiaUzyt(String* pow, uint8_t poz) {
  String x; KopiaHdr h; bool ok = false;
  if (!cfg.kopiaUst) x = "kopia ustawien wylaczona";
  else if (xfStan != 1 && lfsZajety()) x = "trwa wgrywanie";
  else { const char* pl = kpPewna ? "/kopiaB.bin" : "/kopia.bin";
    File f = kopiaFs().open(pl, "r"); if (f) { ok = f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && !memcmp(h.mag, "KOPC", 4); f.close(); }
    if (!ok) x = kpPewna ? "brak kopii pewnej (B)" : "brak kopii ustawien";
    else { bool zero = !(h.ile[0] | h.ile[1] | h.ile[2] | h.ile[3]); uint16_t md = h.r[0] | (h.r[1] << 8); int32_t hw = nodeHw;
      if (!(h.ile[0] && h.ile[2]) && !(zero && h.len > 300)) x = "kopia niepelna";
      else if (md && hw > 0 && md != (uint32_t)hw && poz < 2) x = "kopia z innego modelu plytki (" + String(md) + ", wezel " + String(hw) + ")";
      else if (poz < 2) {                              // od 1.04.e: wersja kopii wobec wersji wezla (API, inaczej z pakietu)
        h.fw[sizeof(h.fw) - 1] = 0; String kv = ver3(h.fw), wv = ver3(nodeFw[0] ? String(nodeFw) : fwVersionFromPkg());
        if (kv.length() && wv.length() && wv != "?") {
          if (kv.toInt() != wv.toInt()) x = "kopia z innej wersji glownej (kopia " + kv + ", wezel " + wv + ")";
          else if (poz < 1 && verCmp(kv, wv) > 0) x = "kopia z nowszej wersji (kopia " + kv + ", wezel " + wv + ")"; } } } }
  if (pow) *pow = x;
  return !x.length();
}
static String kopiaPrzywrocStart(const char* kto, uint8_t poz) {   // "" = zlecone
  if (kpN || reqCmd || fwState == 1 || upActive || brActive || !heltecMounted) return "wezla nie ma na USB albo trwa inna operacja";
  String pow; if (!kopiaUzyt(&pow, poz)) return pow;
  if (!wspWez(WSP_KOPIA)) return "bufor zajety - sprobuj za chwile";
  KopiaHdr h; bool ok = false; File f = kopiaFs().open(kpPewna ? "/kopiaB.bin" : "/kopia.bin", "r");
  if (f) { ok = f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.len && h.len <= CHUNK_MAX && f.read(chunkBuf, h.len) == h.len; f.close(); }
  if (!ok) { wspOddaj(WSP_KOPIA); return "blad odczytu kopii"; }
  uint8_t k[32]; pkgKlucz(k); cfgpStrumien(k, h.nonce, h.len, 0, chunkBuf, h.len); memset(k, 0, sizeof(k));
  uint8_t sha[32]; Sha256 hs; shaInit(hs); shaUpd(hs, chunkBuf, h.len); shaFin(hs, sha);
  uint8_t ile[3] = {0, 0, 0};                          // config, moduly, kanaly
  for (size_t o = 0; o + 2 <= h.len;) { uint16_t l = (chunkBuf[o] << 8) | chunkBuf[o + 1]; const uint8_t *p = chunkBuf + o + 2, *e = p + l; o += 2 + l; if (o > h.len) break;
    while (p < e) { uint64_t t; if (!pbVarint(p, e, t)) break; if ((t & 7) == 0) { uint64_t v; if (!pbVarint(p, e, v)) break; continue; }
      uint32_t fl = t >> 3; if (fl == 5) ile[0]++; else if (fl == 9) ile[1]++; else if (fl == 10) ile[2]++; break; } }
  const char* bl = memcmp(sha, h.sha, 32) ? "kopia uszkodzona albo zaszyfrowana innym kluczem Pico" : ile[0] < 5 || !ile[2] ? "kopia niepelna" : nullptr;
  if (bl) { memset(chunkBuf, 0, h.len); wspOddaj(WSP_KOPIA); return bl; }
  logf("[PICO] Przywracanie ustawien wezla z kopii %s (%s): firmware kopii %s, config %u, moduly %u, kanaly %u - wezel zrestartuje sie\n", kpPewna ? "pewnej B" : "biezacej A", kto, h.fw[0] ? h.fw : "?", ile[0], ile[1], ile[2]);
  kpWynik = 0; kpN = h.len; kpRestMs = millis() | 1; reqCmd = 12;
  return "";
}
// Od 1.05.a: reakcja na nieautoryzowana zmiane / katarynke (drabina: kopia A, kopia B, sam program, pelna + B) i kopia pewna B po 24 h
static void kpReakcja() {
  static uint32_t tik = 0, telMs = 0, wl0 = 0, pt0 = 0, up0 = 0; static bool lstLog = false; uint32_t t = millis();
  if (t - tik < 5000) return; tik = t;
  if (kpEtap && kpAlarmMs && t - kpAlarmMs > 86400000UL) { kpEtap = 0; naprawaZapis(4, "ochrona ustawien: 24 h spokoju - drabina od poczatku"); }
  // katarynka (od 1.06): wlasne nadania radiem z LocalStats wezla w godzinie ze stala sesja API, bez legalnej sesji; restart wezla = od nowa
  if (lst.ms && !lstLog) { lstLog = true;
    logf("[PICO] LocalStats wezla: nadane %lu (w tym przekazane %lu), odebrane %lu, duplikaty %lu - katarynka liczy wlasne nadania radiem\n",
         (unsigned long)lst.tx, (unsigned long)lst.relay, (unsigned long)lst.rx, (unsigned long)lst.dupe); }
  uint32_t wl = lst.tx - lst.relay, lup = lst.up;
  if (!telMs || !apiStala || !lst.ms || t - lst.ms > 900000UL || lup < up0) { telMs = t | 1; wl0 = wl; pt0 = picoTxIle; up0 = lup; }
  else if (t - telMs >= 3600000UL) { uint32_t ile = wl - wl0, pc = picoTxIle - pt0; ile = ile > pc ? ile - pc : 0; uint32_t lg = legalnyMs();
    uint32_t mx = 3u * (7200u / (telIntMin ? telIntMin : 1800)) + 20u; telMs = t | 1; wl0 = wl; pt0 = picoTxIle; up0 = lup;
    if (ile > mx && !(lg && t - lg < 3600000UL) && !awTrwa()) { pkt(4, 3);
      kpCo = "katarynka: wlasne nadania " + String(ile) + "/h (prog " + String(mx) + ", interwal telemetrii " + String(telIntMin ? telIntMin : 1800) + " s)";
      naprawaZapis(5, "wezel nadaje za czesto - " + kpCo); queueLora("PICO: wezel nadaje za czesto (" + String(ile) + " wlasnych pakietow/h)", 0); kpZad = 1; } }
  // kopia pewna B: A starsza niz 24 h (czas NTP), bez alarmu i restartow w petli przez dobe
  static uint32_t bTik = 0;
  if ((!bTik || t - bTik > 3600000UL) && timeFromNtp() && !(xfStan != 1 && lfsZajety())) { bTik = t | 1;
    KopiaHdr a, b; bool ja = false, jb = false;
    { File f = kopiaFs().open("/kopia.bin", "r"); if (f) { ja = f.read((uint8_t*)&a, sizeof(a)) == sizeof(a) && !memcmp(a.mag, "KOPC", 4); f.close(); } }
    { File f = kopiaFs().open("/kopiaB.bin", "r"); if (f) { jb = f.read((uint8_t*)&b, sizeof(b)) == sizeof(b) && !memcmp(b.mag, "KOPC", 4); f.close(); } }
    if (ja && a.czas && (uint32_t)time(nullptr) - a.czas >= 86400UL && (!jb || memcmp(a.sha, b.sha, 32)) &&
        !(kpAlarmMs && t - kpAlarmMs < 86400000UL) && !(awTikMs && t - awTikMs < 86400000UL)) kopiaDoB("kopia biezaca przetrwala 24 h bez problemow"); }
  if (!kpZad) return;
  if (kpZad == 9) { kpZad = 0; return; }               // tylko alarm (pierwsze porownanie po starcie Pico)
  if (cfg.ochr == 0 || cfg.ochr == 3) { naprawaZapis(2, "ochrona ustawien: przywrocilbym z kopii (" + kpCo + ")"); kpZad = 0; return; }
  if (kpN || reqCmd || fwState == 1 || awTrwa() || !heltecMounted) return;   // poczekaj
  kpZad = 0; kpAlarmMs = t | 1;
  bool kat = kpCo.startsWith("katarynka"), mlodaA = false;
  { KopiaHdr a; File f = kopiaFs().open("/kopia.bin", "r"); if (f) { if (f.read((uint8_t*)&a, sizeof(a)) == sizeof(a) && a.czas && timeFromNtp()) mlodaA = (uint32_t)time(nullptr) - a.czas < 86400UL; f.close(); } }
  for (;;) {
    kpEtap++;
    if (kpEtap == 1 && kat && mlodaA) continue;          // katarynka po swiezej zmianie - od kopii B
    if (kpEtap <= 2) { kpPewna = kpEtap == 2; String e = kopiaPrzywrocStart(kpPewna ? "ochrona ustawien (kopia B)" : "ochrona ustawien (kopia A)", 0); kpPewna = false;
      if (!e.length()) { naprawaZapis(5, String("ochrona ustawien: przywracam kopie ") + (kpEtap == 2 ? "pewna B" : "biezaca A") + " (" + kpCo + ")"); return; }
      logf("[NAPRAWA] ochrona ustawien: kopia %s niemozliwa: %s\n", kpEtap == 2 ? "B" : "A", e.c_str()); continue; }
    if (kpEtap == 3) { naprawaZapis(2, "ochrona ustawien: kopie nie pomogly - sam program z pakietu (" + kpCo + ")"); return; }   // kroki 3-4 z wlaczeniem autonaprawy stopniowanej
    naprawaZapis(2, "ochrona ustawien: pelna instalacja + kopia B (" + kpCo + ")"); queueLora("PICO: ochrona ustawien - kopie nie pomogly, potrzebna decyzja (" + kpCo + ")", 0); kpEtap = 4; return;
  }
}
void kopiaUsun(const char* kto) {
  kopiaFs().remove("/kopia.bin"); kopiaFs().remove("/kopia.tmp"); kopiaFs().remove("/kopiaB.bin");
  logf("[PICO] Kopia ustawien wezla usunieta (%s)\n", kto);
}
static void wspService() {                             // rdzen 0: oddawanie wspolnego bufora
  static bool czeka = false; static uint32_t obr = 0;
  if (kpKoniec) { kpKoniec = false; wspOddaj(WSP_KOPIA);   // od 1.04.e: koniec przywracania z kopii
    logf("[PICO] Przywracanie ustawien z kopii: %s (%u sekcji)\n", kpWynik > 0 ? "wyslane - wezel zapisuje i restartuje sie" : "NIEUDANE (wezel nie odpowiada przez API)", (unsigned)kpIle);
    queueLora(kpWynik > 0 ? "PICO: ustawienia wezla przywrocone z kopii" : "PICO: przywracanie ustawien z kopii NIEUDANE", 30000); }
  uint8_t k = wspKto;
  if (k == WSP_UPLOAD && !upActive) wspOddaj(WSP_UPLOAD);
  if (k == WSP_4403) {
    if (brActive || brWezRst) czeka = false;
    else if (!czeka) { czeka = true; obr = c1Obr; }
    else if (c1Obr - obr >= 2) { czeka = false; brUp.b = brDown.b = nullptr; wspOddaj(WSP_4403); }
  }
  kopiaZapisz0();
}
// ---- Od 1.03.a: TRYB AWARYJNY wezla ----
// Wejscie (restrykcyjne): seria >= 20 nieplanowanych startow/znikniec bez 3 min spokoju, albo >= 10 z co najmniej 5 awariami
// firmware, albo wezel wraca do "waiting for download" mimo skasowania flagi, albo 3 razy "No bootable app". Nie w trakcie
// wgrywania, OTA (15 min), sesji 4403 ani 10 min po operacji wlasciciela; zasilanie (brownout) nie liczy sie wcale (rstPolicz).
// Od wejscia stoja: straznik, restarty hosta USB, reset po aktualizacji Pico, autonaprawa, sesja API, raporty.
// Kroki: 1 start, 2 sam program z pakietu (pewny albo ostatni, bez kontroli wersji), 3 czekam na wgranie, 4 sprawdzenie,
// 5 pelna instalacja (z konfiguracja z pakietu; bez niej - staly PIN BT z hasla strony), 6 czekam na wgranie, 7 sprawdzenie,
// 8 czekam na pakiet z pelna instalacja, 9 stop - potrzebna interwencja na miejscu. Zdrowie: baner i 10 min bez restartu.
// Od 1.04.d kroki 10-11: kasowanie NVS (parowania BT, certyfikat, licznik restartow; program i konfiguracja zostaja). Kolejnosc:
// po obnizeniu wersji albo OTA z zewnatrz (2 h): NVS -> program -> pelna; inaczej: program -> NVS -> pelna.
static const char* const AW_ETAP[12] = { "", "start", "wgrywanie samego programu", "wgrywanie samego programu", "sprawdzanie startu po programie",
  "pelna instalacja", "pelna instalacja", "sprawdzanie startu po pelnej instalacji", "czekam na pakiet z pelna instalacja", "stop - potrzebna interwencja na miejscu",
  "kasowanie NVS", "sprawdzanie startu po kasowaniu NVS" };
static bool awNvsZrob = false, awProgZrob = false, awNvsPierw = false, awKopiaZrob = false;
static uint32_t awEtapMs = 0, awSnap = 0, awPinMs = 0; static uint8_t awProby = 0; static bool awBezCfg = false, awPinZrob = false; static String awPowod;
static void awZapisz() {
  File f = fsP("/aw.bin").open("/aw.bin", "w");
  if (f) { uint8_t b[5] = { 0xA6, awEtap, (uint8_t)(awBezCfg | (awNvsZrob << 1) | (awProgZrob << 2) | (awNvsPierw << 3)), awProby, 0 };   // od 1.05.c: wersja + suma
           b[4] = (uint8_t)(0x5A ^ b[0] ^ b[1] ^ b[2] ^ b[3]); f.write(b, 5); f.close(); }
}
static void awEtapNa(uint8_t e) {
  awEtap = e; awEtapMs = millis() | 1; awSnap = awTikIle; awProby = 0;
  if (e) { awZapisz(); logf("[AWARIA] Krok %u: %s\n", (unsigned)e, AW_ETAP[e]); }
  else fsP("/aw.bin").remove("/aw.bin");
}
static String awTxt() { return awEtap ? "TRYB AWARYJNY: " + String(AW_ETAP[awEtap < 12 ? awEtap : 9]) + (awPowod.length() ? " (" + awPowod + ")" : String("")) : String(""); }
static bool pinOczywisty(uint32_t v) {
  char d[8]; snprintf(d, sizeof(d), "%06lu", (unsigned long)v);
  bool same = true, gora = true, dol = true;
  for (int i = 1; i < 6; i++) { same &= d[i] == d[0]; gora &= d[i] == d[i - 1] + 1; dol &= d[i] == d[i - 1] - 1; }
  return same || gora || dol;
}
// PIN awaryjny BT: HMAC-SHA256(skrot hasla strony, "BT-PIN") -> 6 cyfr. Nigdzie nie zapisany ani pokazany; ten sam liczy
// wyslij_firmware.py --pokaz-pin z hasla i soli. 0 = brak (haslo domyslne albo brak skrotu).
static uint32_t awPinLicz() {
  uint8_t k[32], h[32]; uint32_t r = 0;
  if (domyslneHasla() || cfg.tokHash.length() != 64 || !hexBytes(cfg.tokHash, k, 32)) return 0;
  hmacSha256((const char*)k, 32, "BT-PIN", 6, h);
  for (int i = 0; i + 4 <= 32 && !r; i += 4) {
    uint32_t v = (((uint32_t)h[i] << 24) | ((uint32_t)h[i + 1] << 16) | ((uint32_t)h[i + 2] << 8) | h[i + 3]) % 1000000UL;
    if (!pinOczywisty(v)) r = v;
  }
  memset(k, 0, sizeof(k)); memset(h, 0, sizeof(h));
  return r;
}
static void awKoniec(bool ok, const String& co) {
  naprawaZapis(ok ? 0 : 4, "tryb awaryjny: " + co);
  queueLora("PICO: tryb awaryjny - " + co, 30000);
  awLan = 0; awLanCrash = 0; awPustyIle = 0; awZglos = 0; awPowod = ""; awNvsZrob = awProgZrob = false; awEtapNa(0);
}
void awStop(const char* kto) {
  if (!awEtap) return;
  logf("[AWARIA] Tryb awaryjny przerwany (%s) - standardowe procedury wracaja\n", kto);
  awKoniec(false, String("przerwany (") + kto + ")");
}
// Zlecenie wgrania: krok 1 drabiny (sam program) albo 3 (pelna instalacja). Wezel musi byc na USB - w petli bywa co kilka s.
static int awZlec(int st) {                              // 1 zlecone, 0 jeszcze nie (czekam), -1 niemozliwe
  PkgMoz m = pkgMoz(); String p; const char* co = krokCo(st, m, p);
  if (!co) { logf("[AWARIA] %s niemozliwe: %s\n", st == 1 ? "Sam program" : "Pelna instalacja", p.c_str()); return -1; }
  if (!heltecMounted) return 0;
  if (fwState == 1 || reqCmd) return 0;
  String kt = pkgSlotZ("pewny") ? "pewny" : "ostatni", odp;
  if (st == 3) awBezCfg = !m.konf;
  opKtoUstaw("tryb awaryjny Pico");
  if (pakietAkcjaK(kt, co, true, odp)) { logf("[AWARIA] Zlecenie odrzucone: %s\n", odp.c_str()); return ++awProby >= 5 ? -1 : 0; }
  logf("[AWARIA] Pakiet %s: %s%s\n", kt.c_str(), odp.c_str(), st == 3 && awBezCfg ? " (pakiet bez konfiguracji - potem staly PIN BT)" : "");
  return 1;
}
static int awSprawdz() {                                 // 1 zdrowy, -1 dalej zle, 0 czekam
  uint32_t t = millis(), od = awTikMs > awEtapMs ? awTikMs : awEtapMs;
  if (awTikIle - awSnap >= 3) return -1;                // znow seria restartow
  if (wezDlMs && wezDlMs > awEtapMs && t - wezDlMs > 60000UL) return -1;   // stoi w trybie programowania
  if (wezZywyMs > od && t - od >= 600000UL) return 1;   // pracuje (API/baner/dane) i 10 min bez restartu - od 1.03.d bez wymogu baneru
  if ((!wezZywyMs || wezZywyMs < awEtapMs) && t - awEtapMs > 300000UL) return -1;   // 5 min bez oznak pracy
  return 0;
}
static void awService() {
  static bool wczyt = false;
  if (!wczyt) {                                          // po restarcie Pico: wznowienie (wgrywanie wznawia dziennik etapow)
    wczyt = true; File f = fsP("/aw.bin").open("/aw.bin", "r");
    if (f) { uint8_t b[5] = {0}; int nb = f.read(b, 5); f.close();
      bool ok = nb == 5 && b[0] == 0xA6 && b[4] == (uint8_t)(0x5A ^ b[0] ^ b[1] ^ b[2] ^ b[3]) && b[1] >= 1 && b[1] <= 11 && !(b[2] & 0xF0);
      if (!ok) { fsP("/aw.bin").remove("/aw.bin"); logText("[AWARIA] Stan trybu awaryjnego nieczytelny - start od zera (wykrywanie dziala dalej)\n"); }
      else { uint8_t e = b[1] == 3 ? 4 : b[1] == 6 ? 7 : b[1]; awBezCfg = b[2] & 1; awNvsZrob = b[2] & 2; awProgZrob = b[2] & 4; awNvsPierw = b[2] & 8; awPowod = "wznowiony po restarcie Pico";
        logText("[AWARIA] Wznowienie trybu awaryjnego po restarcie Pico\n"); awEtapNa(e); } }
  }
  uint32_t t = millis();
  if (!awEtap) {
    const char* pow = nullptr;
    if (awLan >= 20 && t - awTikMs < 180000UL) pow = "petla restartow wezla";
    else if (awLan >= 10 && awLanCrash >= 5 && t - awTikMs < 180000UL) pow = "petla awarii firmware wezla";
    else if (awZglos == 2) pow = "wezel wraca do trybu programowania mimo skasowania flagi";
    else if (awPustyIle >= 3) pow = "wezel bez programu (No bootable app)";
    if (!pow) return;
    uint32_t w = wlascOpMs;
    if (fwState == 1 || upActive || brActive || t < 120000UL || (otaMs && t - otaMs < 900000UL) || (w && t - w < 600000UL)) return;   // poczekaj - licznik zostaje
    static uint32_t wylZgl = 0;
    if (cfg.ochr == 3) { if (!wylZgl || t - wylZgl > 21600000UL) { wylZgl = t | 1; naprawaZapis(3, String(pow) + " - tryb awaryjny pominiety (autonaprawa wylaczona)"); queueLora(String("PICO: ") + pow + " - autonaprawa wylaczona, nic nie robie", 60000); } return; }
    awPowod = pow;
    logf("\n[AWARIA] ===== TRYB AWARYJNY: %s (seria %u, awarie %u) - inne procedury wstrzymane =====\n", pow, (unsigned)awLan, (unsigned)awLanCrash);
    naprawaZapis(5, String("tryb awaryjny: ") + pow);
    awNvsPierw = (wzSpadekMs && t - wzSpadekMs < 7200000UL) || (otaMs && t - otaMs < 7200000UL);   // od 1.04.h: wiadomosc zgodna z pierwszym krokiem
    queueLora(String("PICO: TRYB AWARYJNY - ") + pow + (awNvsPierw ? ", najpierw kasuje NVS (program zostaje)" : ", przywracam program z pakietu"), 0);
    awNvsZrob = awProgZrob = false;
    awNvsPierw = (wzSpadekMs && t - wzSpadekMs < 7200000UL) || (otaMs && t - otaMs < 7200000UL);
    if (awNvsPierw) logText("[AWARIA] Niedawno obnizona wersja albo OTA z zewnatrz - najpierw kasowanie NVS (program zostaje)\n");
    awZglos = 0; awEtapNa(1); return;
  }
  switch (awEtap) {
    case 1: if (t - awEtapMs > 5000) awEtapNa(awNvsPierw ? 10 : 2); break;
    case 10: {                                           // od 1.04.d: kasowanie NVS (rdzen 1, reqCmd 11) - wezel w petli bywa na USB co kilka s
      static bool zlec = false; static uint32_t zlecMs = 0;
      if (zlec) {
        if (reqCmd == 11) break;
        if (nvsWynik > 0) { zlec = false; awNvsZrob = true; awEtapNa(11); break; }
        if (nvsWynik < 0 || t - zlecMs > 120000UL) { zlec = false; if (++awProby >= 3) { logText("[AWARIA] Kasowanie NVS nieudane - nastepny krok\n"); awNvsZrob = true; awEtapNa(awProgZrob ? 5 : 2); } }
        break;
      }
      if (t - awEtapMs > 600000UL) { logText("[AWARIA] Kasowanie NVS niemozliwe od 10 min - nastepny krok\n"); awNvsZrob = true; awEtapNa(awProgZrob ? 5 : 2); break; }
      if (heltecMounted && fwState != 1 && !reqCmd) { nvsWynik = 0; zlec = true; zlecMs = t; reqCmd = 11; }
      break; }
    case 11: { int r = awSprawdz();
      if (r > 0) { logText("[AWARIA] Wezel zdrowy od 10 min po kasowaniu NVS - koniec trybu awaryjnego\n"); awKoniec(true, "naprawiony: skasowany NVS (parowania BT do odnowienia)"); }
      else if (r < 0) { logText("[AWARIA] Kasowanie NVS nie pomoglo\n"); awEtapNa(awProgZrob ? 5 : 2); }
      break; }
    case 2: case 5: {
      int r = awZlec(awEtap == 2 ? 1 : 3);
      if (r > 0) awEtapNa(awEtap + 1);
      else if (r < 0) { if (awEtap == 2) awEtapNa(5); else { naprawaZapis(7, "tryb awaryjny: brak pakietu z pelna instalacja"); queueLora("PICO: TRYB AWARYJNY - wyslij pakiet z pelna instalacja (najlepiej z konfiguracja), aby naprawic wezel", 0); awEtapNa(8); } }
      else if (t - awEtapMs > 600000UL) { logText("[AWARIA] Wezla nie ma na USB od 10 min - wymagana interwencja (BOOT + zasilanie)\n"); awEtapNa(9); queueLora("PICO: TRYB AWARYJNY - wezla nie ma na USB, potrzebna interwencja na miejscu", 0); }
      break; }
    case 3: case 6:
      if (fwState == 1 || reqCmd) break;
      if (fwState == 2) { awPinZrob = awEtap == 6 && (awBezCfg || kopiaUzyt(nullptr, 0)); awKopiaZrob = false; awPinMs = 0; if (awEtap == 3) awProgZrob = true; awEtapNa(awEtap + 1); }
      else if (awEtap == 3) { logText("[AWARIA] Wgrywanie samego programu nieudane - pelna instalacja\n"); awEtapNa(5); }
      else { awEtapNa(9); queueLora("PICO: TRYB AWARYJNY - pelna instalacja nieudana, potrzebna interwencja na miejscu", 0); }
      break;
    case 4: case 7: {
      if (awPinZrob && wezZywyMs > awEtapMs && t - awEtapMs > 90000UL && !reqCmd) {   // pierwszy start po instalacji bez konfiguracji
        awPinZrob = false; uint8_t kp = kopiaUzyt(nullptr, 0) ? 0 : awBezCfg ? 1 : 9;   // pakiet z konfiguracja - kopia tylko scisle pasujaca
        { KopiaHdr a; File f = kopiaFs().open("/kopia.bin", "r");   // od 1.05.a: A mlodsza niz 24 h (petla mogla zaczac sie po zmianie) - najpierw pewna B
          if (f) { if (f.read((uint8_t*)&a, sizeof(a)) == sizeof(a) && a.czas && timeFromNtp() && (uint32_t)time(nullptr) - a.czas < 86400UL) { kpPewna = true; if (!kopiaUzyt(nullptr, 1)) kpPewna = false; } f.close(); } }
        if (kpPewna) kp = 1;
        String ke = kp < 9 && kopiaUzyt(nullptr, kp) ? kopiaPrzywrocStart(kpPewna ? "tryb awaryjny (kopia B)" : "tryb awaryjny", kp) : String("brak pasujacej kopii"); kpPewna = false;
        if (!ke.length()) { awKopiaZrob = true; awEtapMs = t | 1; awSnap = awTikIle; logText("[AWARIA] Ustawienia wezla z kopii Pico\n"); }   // od 1.04.e
        else if (awBezCfg) { uint32_t pin = awPinLicz();
          if (pin) { awPin = pin; reqCmd = 9; awEtapMs = t | 1; awSnap = awTikIle; }      // restart po zmianie BT - sprawdzanie od nowa
          else logText("[AWARIA] PIN BT nie ustawiony: haslo strony Pico domyslne albo brak - Bluetooth wezla zostaje fabryczny\n");
          pin = 0; }
      }
      int r = awSprawdz();
      if (r > 0) { logText("[AWARIA] Wezel zdrowy od 10 min - koniec trybu awaryjnego\n");
        awKoniec(true, awEtap == 4 ? "naprawiony: przywrocony program z pakietu" :
                       awKopiaZrob ? "naprawiony: pelna instalacja + ustawienia z kopii" :
                       awBezCfg ? "naprawiony: pelna instalacja BEZ konfiguracji - BT ze stalym PIN-em, podjedz i skonfiguruj" : "naprawiony: pelna instalacja z konfiguracja"); }
      else if (r < 0) { if (awEtap == 4) { logText(awNvsZrob ? "[AWARIA] Sam program nie pomogl - pelna instalacja\n" : "[AWARIA] Sam program nie pomogl - kasowanie NVS\n"); awEtapNa(awNvsZrob ? 5 : 10); }
                        else { awEtapNa(9); queueLora("PICO: TRYB AWARYJNY - pelna instalacja nie pomogla, potrzebna interwencja na miejscu", 0); } }
      break; }
    case 8: { static uint32_t gen = 0; if (gen != pklGen) { gen = pklGen; String p; PkgMoz m = pkgMoz(); if (krokCo(3, m, p)) awEtapNa(5); } break; }
    case 9: { int r = awSprawdz(); if (r > 0) awKoniec(true, "wezel wstal sam"); break; }   // stop: czekamy na czlowieka albo samo wyzdrowienie
  }
}
// Od 1.04.d: STRAZNIK WERSJI. Zmiana wersji widziana przez API (nie z logu). Obnizenie spoza Pico bez zgody (DOWNGRADE 24 h) -> po 10 min
// stabilnej pracy przywrocenie samego programu z pakietu (pewny, inaczej ostatni), o ile pakiet ma wersje wyzsza niz wezel.
// Podwyzszenie spoza Pico - tylko wpis. OTA z zewnatrz, po ktorym wezel 15 min nie daje oznak pracy - tylko alarm (bez dostepu nie wiadomo, co wgrano).
static String slotWer(int s) {
  String l = infoLine(s == 2 ? slotPlik(2, 2) : readFileStr(PKG_INFO_PATH), "firmware:");
  if (l.length() < 11) return ""; l = l.substring(10); int sp = l.indexOf(' '); return sp > 0 ? l.substring(0, sp) : l;
}
static uint32_t swRatMs = 0;                            // od 1.06.d: straznik wersji - OTA zawieszone, przywrocenie programu o swRatMs + 30 min
static void swService() {
  static uint32_t zm = 0, czeka = 0, otaWid = 0, otaRat = 0, ratMs = 0; static uint8_t proby = 0, ratProby = 0; static String cel, nowa;
  struct SwKopia { uint32_t& r; ~SwKopia() { swRatMs = r; } } swk{otaRat};   // od 1.06.d: odliczanie na stronie widzi zaplanowane przywrocenie
  uint32_t t = millis();
  swStan = czeka ? "przywroce program " + cel + " (obnizona wersja bez zgody)" : otaRat ? String("przywroce program - wezel milczy po OTA") : String("");   // od 1.04.h
  if (swZmMs != zm) { zm = swZmMs;
    String st = swStara, nw = swNowa; int c = verCmp(nw, st);
    bool zPico = wzOpMs && (int32_t)(zm - wzOpMs) >= 0 && zm - wzOpMs < 900000UL;
    if (!zPico && c < 0) {
      if (downgradeOk()) naprawaZapis(4, "straznik wersji: obnizenie " + st + " -> " + nw + " spoza Pico - jest zgoda DOWNGRADE, zostawiam");
      else { cel = st; nowa = nw; czeka = t | 1; proby = 0;
        naprawaZapis(5, "straznik wersji: obnizenie " + st + " -> " + nw + " spoza Pico bez zgody - przywroce program po 10 min pracy");
        queueLora("PICO: wersja wezla obnizona " + st + " -> " + nw + " bez zgody - przywroce program (zgoda: DOWNGRADE)", 30000); }
    } else if (!zPico && c > 0) naprawaZapis(4, "straznik wersji: podwyzszenie " + st + " -> " + nw + " spoza Pico - zostawiam");
  }
  // Od 1.04.g: OTA zawieszone w loaderze (esp32-unified-ota #17: zly plik kasuje program, loader przyjmuje juz tylko ten plik - cegla bez USB).
  // Napis o OTA tylko wskazuje sytuacje; decyduje zachowanie: 15 min bez oznak pracy - alarm, 30 min - sam program z pakietu (z czyszczeniem otadata).
  uint32_t o = otaMs; bool cisza = o && (!apiOstMs || (int32_t)(apiOstMs - o) < 0 || t - apiOstMs > 600000UL) && !(mtLogMs && (int32_t)(mtLogMs - o) > 0 && t - mtLogMs < 600000UL);
  // od 1.06.d: "cisza" takze gdy ostatnia ramka API byla juz PO zleceniu OTA, ale ponad 10 min temu (test 22.12 xiao: OTA przez BT przy stalej
  // sesji API - wezel odpowiadal jeszcze chwile po zleceniu, potem loader; wczesniej straznik wersji uznawal wezel za zywy i milczal)   // od 1.05.c: zywy = API (loader nie mowi tym protokolem)
  // od 1.06.f: epizod OTA liczony od PIERWSZEJ zapowiedzi - restart loadera (RTS/impuls straznika ciszy) odswieza otaMs, ale nie przesuwa
  // przywrocenia (test 22.12 heltec: zapowiedz 23:31, reset loadera 23:34 -> nowa zapowiedz 23:49, przywrocenie nigdy nie nadeszlo)
  if (o && o != otaWid && !otaRat && t - o > 900000UL) { otaWid = o; ratProby = 0;
    if (cisza && !reqCmd && heltecMounted && !apiStala) reqCmd = 10;   // od 1.05.c: Pico samo pyta API (wynik przed decyzja po 30 min)
    if (cisza) { otaRat = o; naprawaZapis(6, "straznik wersji: po OTA spoza Pico wezel 15 min bez oznak pracy (USB/API) - jesli tak zostanie, za 15 min przywroce program z pakietu");
      queueLora("PICO: po OTA wezel od 15 min nie daje oznak pracy - jesli tak zostanie, za 15 min przywroce program z pakietu", 0); } }
  if (otaRat && t - otaRat > 1800000UL) {
    if (!cisza) { naprawaZapis(4, "straznik wersji: wezel ozyl po OTA - przywracanie odwolane"); otaRat = 0; }
    else if (!cfg.strazWer || cfg.ochr == 3 || cfg.ochr == 0) { naprawaZapis(2, "straznik wersji: OTA zawieszone - przywrocilbym program z pakietu"); otaRat = 0; }
    else if (heltecMounted && fwState != 1 && !reqCmd && !upActive && !awTrwa() && (!ratMs || t - ratMs > 60000UL)) { ratMs = t | 1;
      String kt = pkgSlotZ("pewny") ? "pewny" : "ostatni", p, odp; PkgMoz m = pkgMoz(); const char* co = krokCo(1, m, p);
      if (!co) { naprawaZapis(7, "straznik wersji: OTA zawieszone, ale " + p); otaRat = 0; }
      else { opKtoUstaw("straznik wersji Pico (OTA zawieszone)");
        if (pakietAkcjaK(kt, co, true, odp)) { logf("[NAPRAWA] straznik wersji: zlecenie odrzucone: %s\n", odp.c_str()); if (++ratProby >= 3) otaRat = 0; }
        else { naprawaZapis(5, "straznik wersji: OTA zawieszone 30 min - przywracam program z pakietu " + kt); queueLora("PICO: OTA zawieszone - przywracam program z pakietu " + kt, 0); otaRat = 0; } }
    }
  }
  // od 1.05.c: regula ogolna (napis o OTA mogl zginac): wezel na USB, 3 pytania API co 10 min bez odpowiedzi, bez petli restartow
  // i bez linii logu Meshtastic -> nie pracuje jako Meshtastic -> sam program z pakietu. Raz na 24 h; drugi raz tylko alarm.
  { static uint32_t probaMs = 0, apiPrzed = 0, ogolMs = 0; static uint8_t bezApi = 0;
    bool stare = !apiOstMs || t - apiOstMs > 1800000UL, logMt = mtLogMs && t - mtLogMs < 1800000UL;
    if (!heltecMounted || awTrwa() || fwState == 1 || brActive || otaRat || t < 900000UL || !stare || logMt || (awTikMs && t - awTikMs < 600000UL)) { if (!stare || logMt) bezApi = 0; }
    else if (!reqCmd && (!probaMs || t - probaMs > 600000UL)) {
      if (probaMs && apiOstMs == apiPrzed) bezApi++; else if (probaMs) bezApi = 0;
      probaMs = t | 1; apiPrzed = apiOstMs;
      if (bezApi >= 3) { bezApi = 0;
        if (ogolMs && t - ogolMs < 86400000UL) naprawaZapis(7, "wezel nadal nie odpowiada jako Meshtastic (API) po przywroceniu programu - tylko alarm");
        else if (!cfg.strazWer || cfg.ochr == 3 || cfg.ochr == 0) naprawaZapis(2, "wezel nie odpowiada jako Meshtastic (API, 30 min) - przywrocilbym program z pakietu");
        else { ogolMs = t | 1; String kt = pkgSlotZ("pewny") ? "pewny" : "ostatni", p, odp; PkgMoz m = pkgMoz(); const char* co = krokCo(1, m, p);
          if (!co) naprawaZapis(7, "wezel nie odpowiada jako Meshtastic, ale " + p);
          else { opKtoUstaw("straznik wersji Pico (brak API)");
            if (pakietAkcjaK(kt, co, true, odp)) logf("[NAPRAWA] straznik: zlecenie odrzucone: %s\n", odp.c_str());
            else { naprawaZapis(5, "wezel nie odpowiada jako Meshtastic (API, 30 min, bez logu Meshtastic) - przywracam program z pakietu " + kt);
                   queueLora("PICO: wezel nie odpowiada jako Meshtastic - przywracam program z pakietu", 0); } } } }
      else reqCmd = 10; } }
  if (!czeka) return;
  if (downgradeOk() || (nodeFw[0] && nowa != nodeFw)) { naprawaZapis(4, "straznik wersji: wersja zmieniona albo zgoda - przywracanie odwolane"); czeka = 0; return; }
  if (!cfg.strazWer || cfg.ochr == 3 || cfg.ochr == 0) { naprawaZapis(2, "straznik wersji: przywrocilbym program " + cel + (cfg.strazWer ? " (poziom MIN/WYLACZONA)" : " (straznik wersji wylaczony)")); czeka = 0; return; }
  if (t - czeka < 600000UL || !wezZywyMs || (int32_t)(wezZywyMs - czeka) < 0 || (awTikMs && t - awTikMs < 600000UL)) return;
  if (!heltecMounted || fwState == 1 || reqCmd || upActive || otaUsbTrwa() || obronaWstrzymana()) return;
  String kt = pkgSlotZ("pewny") ? "pewny" : "ostatni", w = slotWer(pkgSlotZ(kt)), p, odp;
  if (!w.length() || verCmp(w, nodeFw) <= 0) { naprawaZapis(7, "straznik wersji: brak pakietu z wersja wyzsza niz " + String(nodeFw) + " - tylko alarm"); czeka = 0; return; }
  PkgMoz m = pkgMoz(); const char* co = krokCo(1, m, p);
  if (!co) { naprawaZapis(7, "straznik wersji: " + p + " - tylko alarm"); czeka = 0; return; }
  opKtoUstaw("straznik wersji Pico");
  if (pakietAkcjaK(kt, co, false, odp)) { logf("[NAPRAWA] straznik wersji: zlecenie odrzucone: %s\n", odp.c_str()); if (++proby >= 3) czeka = 0; else czeka = t | 1; return; }
  naprawaZapis(5, "straznik wersji: przywracam program " + w + " (pakiet " + kt + ")");
  queueLora("PICO: straznik wersji - przywracam program " + w, 30000);
  czeka = 0;
}
void naprawaService() {
  static uint32_t tik = 0; if (millis() - tik < 1000) return; tik = millis();
  awService(); if (awTrwa()) return;                   // od 1.03.a: tryb awaryjny - autonaprawa i wykrywacze stoja
  swService(); kpReakcja();
  static uint8_t restWid = 0, crashWid = 0, znikWid = 0, radioWid = 0; static uint32_t znikZgl = 0; static uint32_t fabrWid = 0, petlaZgl = 0, pustyWid = 0; static uint16_t strazWid = 0, c1Wid = 0;
  nStWczytaj(); naprUzbrService(); naprTrwaService(); wzService(); rxService(); naprOcenaService(); dostService(); ciszaService(); werService();   // od 1.02.q: dostep, cisza logow; od 1.02.r: lista fraz   // od 1.02.k: etap 4; od 1.02.l wzorzec startu; od 1.02.m zdrowie radia
  if (cfg.ochr == 3) {                                  // od 1.02.k: autonaprawa wylaczona - zdarzenia zjadamy bez wpisow (po wlaczeniu nie wyskocza stare)
    restWid = naprRestI; crashWid = naprCrashI; znikWid = naprZnikI; radioWid = naprRadioI; fabrWid = naprFabrMs; pustyWid = naprPustyMs; strazWid = naprStrazNic;
  }
  if (naprRestI != restWid) {                          // a) petla restartow: 3 nieplanowane starty w 30 min
    pkt(0, (uint8_t)(naprRestI - restWid));            // od 1.02.q: punkty zagrozen
    restWid = naprRestI;
    if (ileOd(naprRestT, 3, 1800000UL) >= 3 && (!petlaZgl || millis() - petlaZgl > 1800000UL)) {
      petlaZgl = millis() | 1;
      naprZrobilbym(0, "petla restartow wezla (3 nieplanowane starty w 30 min)", "naprawa z pakietu", "naprawa (petla restartow)", 2, 1, 'W');
    }
  }
  if (naprCrashI != crashWid) {                        // b) awaria firmware w logu: druga w 30 min = wgranie
    crashWid = naprCrashI; pkt(0, 2);
    if (ileOd(naprCrashT, 2, 1800000UL) >= 2) naprZrobilbym(1, "powtorna awaria firmware wezla w logu (Guru Meditation / abort)", "naprawa z pakietu", "naprawa (awarie firmware)", 2, 1, 'W');
    else naprawaZapis(4, "awaria firmware wezla w logu (Guru Meditation / abort) - czekam, czy sie powtorzy");
  }
  { static uint32_t stWid = 0xFFFFFFFF;                // od 1.03.d: o regionie UNSET decyduje API, napis w logu to podejrzenie
    uint32_t k = fabrKandMs, a = apiRegMs, st = wezStartMs;
    if (k && a && (int32_t)(a - k) > 0) { fabrKandMs = 0; stWid = st;
      if (apiReg == 0) naprFabrMs = k; else naprawaZapis(4, "napis UNSET w logu, ale API: region ustawiony - bez reakcji"); }
    else if (k && (int32_t)(millis() - k) > 600000L) { fabrKandMs = 0; naprawaZapis(4, "napis UNSET w logu bez potwierdzenia z API (10 min) - bez reakcji"); }
    else if (!k && a && apiReg == 0 && st != stWid && (!st || (int32_t)(a - st) > 0)) {   // UNSET z API bez napisu (inna wersja firmware) - tylko zapis
      stWid = st; naprFabrRodz = naprBootWgr ? 2 : 0; naprFabrMs = a; } }
  if (naprFabrMs != fabrWid) {                         // c) region UNSET - od 1.02.g rozroznione (testy resetow fabrycznych na Heltec V4)
    fabrWid = naprFabrMs; if (naprFabrRodz == 1) pkt(2, 3);
    if (naprFabrRodz == 1 && wzUczy()) naprawaZapis(4, "wezel stracil pliki ustawien (No /prefs, UNSET) - wzorzec startu " + wzTxt() + ", bez reakcji");
    else if (naprFabrRodz == 1) naprZrobilbym(2, "wezel stracil pliki ustawien (No /prefs, Installing default, region UNSET)", "konfiguracja z pakietu", "naprawa (utrata plikow)", 1, 3, 'C');
    else if (naprFabrRodz == 2) { static uint32_t pwMs = 0;   // od 1.02.k: wezel po instalacji startuje 2 razy - jeden wpis
      if (!pwMs || millis() - pwMs > 120000UL) naprawaZapis(4, "pierwszy start po wgraniu bez regionu (UNSET) - oczekiwane, bez naprawy"); pwMs = millis() | 1; }
    else naprawaZapis(4, "wezel na ustawieniach domyslnych (pliki wczytane, region UNSET) - celowy reset fabryczny, tylko zapis");
  }
  if (naprPustyMs != pustyWid) {                       // g) od 1.02.g: wezel bez firmware (np. zanik zasilania w trakcie wgrywania)
    pustyWid = naprPustyMs;
    naprZrobilbym(7, "wezel bez firmware (No bootable app partitions)", "pelna instalacja z pakietu", "instalacja (pusty wezel)", 1, 2, 'P');
  }
  if (naprStrazNic != strazWid) {                      // d) straznik przeszedl wszystkie kroki bez skutku
    strazWid = naprStrazNic;
    naprZrobilbym(3, "straznik wezla wyczerpal kroki (USB, RTS, impuls)", "naprawa z pakietu", "naprawa (wezel milczy)", 2, 1, 'W');
  }
  if (naprZnikI != znikWid) {                          // e) od 1.02.f: wezel znika z USB 3 razy w 10 min (bez restartow z Pico)
    znikWid = naprZnikI;
    bool prg = usbProg(usbLastVid, usbLastPid);       // od 1.04.h: port programowy znika przy kazdym restarcie - to restart, nie zasilanie
    if (ileOd(naprZnikT, 3, 600000UL) >= 3 && (!znikZgl || millis() - znikZgl > 600000UL)) pkt(prg ? 0 : 5, 2);
    if (ileOd(naprZnikT, 3, 600000UL) >= 3 && (!znikZgl || millis() - znikZgl > 600000UL)) {
      znikZgl = millis() | 1;
      naprawaZapis(4, prg ? "wezel znika z USB (3 razy w 10 min) - port programowy: wezel sie restartuje" : "wezel znika z USB (3 razy w 10 min) - kabel, zasilanie albo wezel sie restartuje");
      if (!naprLoraMs[6] || millis() - naprLoraMs[6] > 86400000UL) { naprLoraMs[6] = millis() | 1; queueLora("PICO: wezel znika z USB (3 razy w 10 min) - sprawdz kabel i zasilanie", 60000); }
    }
  }
  if (naprRadioI != radioWid) {                        // f) od 1.02.f: blad startu radia LoRa - raz restart, drugi raz w 30 min wgranie
    radioWid = naprRadioI; pkt(1, 2);
    naprawaZapis(4, "blad startu radia LoRa wezla (napis w logu) - " + (wzUczy() ? "wzorzec startu " + wzTxt() + ", " : String("")) + "bez automatycznej reakcji");   // od 1.03.d: napis Meshtastic nie uruchamia naprawy
  }
  { static uint32_t porMs = 0; if (porNowy || !porGotowe || millis() - porMs > 3600000UL) { porService(); if (porGotowe) porMs = millis(); } }   // co godzine od nowa (stare starty wypadaja)
  if (naprC1 != c1Wid) {                               // ratowanie rdzenia 1 przez core1Check (zapis tu - rdzen 1 mogl trzymac log)
    uint16_t d = naprC1 - c1Wid; c1Wid = naprC1;
    naprawaZapis(0, "rdzen 1 (USB) zawieszony - reset kontrolera USB / restart rdzenia 1" + (d > 1 ? " (x" + String(d) + ")" : String("")));
  }
}
// Tekst rejestru dla /info (od najnowszego)
String naprawyTxt() {                                  // od 1.02.t: bez powtorzen wiersza Naprawy (poziom, autonaprawa, wzorzec, frazy) - tylko szczegoly
  String r = kopiaTxt() + "\n";                       // od 1.04.b: ocena, zagrozenia i licznik fraz sa w wierszu Naprawy i kafelku - tu tylko reszta
  if (nSt.ileWgr) r += "NAPRAWY: wgran autonaprawy razem " + String(nSt.ileWgr) + "\n";
  r += "Ostatnie wpisy: ";
  if (!mutex_enter_timeout_ms(&naprMtx, 20)) return r + "(zajete)\n";
  if (!naprN) r += "brak\n"; else r += "\n";
  for (int k = 0; k < naprN; k++) {
    const NaprWpis& w = napr[(naprI + 16 - 1 - k) % 16];
    r += czasTxt((millis() - w.ms) / 1000) + " temu [" + NAPR_WYN[w.wynik < 8 ? w.wynik : 4] + "] " + w.opis + "\n";
  }
  mutex_exit(&naprMtx);
  return r;
}

// ---- Tablica stanu (od 1.01): jedno miejsce oceny i progow dla strony (kafelki + 4 wiersze naglowka).
// Dopisywane do /status jako wiersze "@" (strona je wycina; skrypt szuka swoich pol w pierwszych 3 wierszach).
// Poziom: 0 dobrze, 1 uwaga, 2 awaria, 3 brak/nie dotyczy. Wartosc z problemem w wierszu: \x01 poziom powod \x03 tekst \x02.
static String stOzn(int lv, const String& why, const String& txt) {
  if (lv <= 0) return txt;
  return String('\x01') + char('0' + lv) + why + '\x03' + txt + '\x02';
}
static String obcNieTxt(int c) {                       // od 1.06.b: zamiast "?" - rdzen 1 caly okno pomiaru w dlugiej operacji (petla glowna 0 obiegow)
  if (c == 1 && !petla[1].hz) { uint8_t k = wspKto; return k == WSP_KOPIA ? "zajety (kopia ustawien)" : k == WSP_UPLOAD ? "zajety (odbior pakietu)" :
                                                      k == WSP_4403 ? "zajety (sesja 4403)" : k == WSP_LOG ? "zajety (log)" : "zajety (USB/API)"; }
  return "?";
}
static int petlaObc(int c) {                             // od 1.01.c: o ile % petla zwolnila wobec najszybszego tempa z ~10 min (przyblizenie)
  const PetlaStat& p = petla[c];
  if (!p.hzMax) return -1;
  return p.hz >= p.hzMax ? 0 : (int)(100 - (uint64_t)p.hz * 100 / p.hzMax);
}
static String czasTxt(uint32_t s) {
  if (s < 60) return String(s) + " s";
  if (s < 3600) return String(s / 60) + " min";
  if (s < 172800UL) return String(s / 3600) + " h " + String(s / 60 % 60) + " min";
  return String(s / 86400) + " d " + String(s / 3600 % 24) + " h";
}
String stanTxt(bool pkg, bool pkgOk, uint32_t fsWolne, uint32_t fsCaly) {
  struct K { int lv; String t, why; void wez(int l, const String& tt, const String& w) { if (l > lv || (l == lv && !why.length())) { lv = l; t = tt; why = w; } } };
  K kw{0, "dobry", ""}, kz{0, "", ""}, ks{0, "", ""}, kp{0, "", ""}, ko{0, "", ""};
  uint32_t up = millis() / 1000;
  // --- Wezel
  String fwS;
  // od 1.01.c: Dobry / Start / Restart / Zly (+ Wgrywanie); restart nieplanowany trzyma zolty 10 min
  if (awTrwa()) kw.wez(2, "tryb awaryjny", awTxt());   // od 1.04.h: tryb awaryjny w kafelku i wierszu Wezel
  else if (!heltecMounted) kw.wez(2, "zly - brak na USB", "Pico nie widzi wezla na USB");
  else if (fwState == 1) kw.wez(1, "wgrywanie " + String(fwPct) + "%", "trwa wgrywanie firmware");
  else if (bootStan == 1) kw.wez(1, "start", "wezel wlasnie startuje");
  else if (lastRxMs && millis() - lastRxMs > 120000UL) kw.wez(2, "zly - cisza " + czasTxt((millis() - lastRxMs) / 1000), "wezel od ponad 2 min nic nie przysyla");
  else if (!lastRxMs && up > 180) kw.wez(2, "zly - brak danych", "wezel podlaczony, ale nic nie przyslal od startu Pico");
  else if (wezRestMs && !wezRestPlan && millis() - wezRestMs < 600000UL)
    kw.wez(1, "restart " + czasTxt((millis() - wezRestMs) / 1000) + " temu", "nieplanowany restart wezla (od startu Pico: " + String(wezRestIle) + ")");
  if (fwState == 3) kw.wez(2, "zly - blad wgrywania", String("ostatnie wgrywanie nieudane: ") + fwMsg);
  bool kwPierw = kw.lv && fwState != 1 && fwState != 3 && !kw.t.startsWith("restart");   // restart i wgrywanie maja wlasne pola dalej
  String rw = (heltecMounted ? stOzn(kwPierw ? kw.lv : 0, kw.why, kwPierw ? kw.t : String("ESP32-S3 podlaczony"))
                             : stOzn(2, kw.why, "ESP32-S3: brak"));
  if (!awTrwa() && swStan.length()) rw += " | " + stOzn(1, "straznik wersji czeka (zgoda: DOWNGRADE)", "straznik wersji: " + swStan);
  if (nodeLong[0]) rw += " | " + String(nodeLong) + (nodeShort[0] ? " (" + String(nodeShort) + ")" : String(""));
  if (nodeEnv[0] || plEnv.length()) rw += " | plytka " + (nodeEnv[0] ? String(nodeEnv) : plEnv + " (zapamietana)");
  if (nodeFw[0]) rw += " | firmware " + String(nodeFw);
  rw += " | pakiet: " + (pkg ? (pkgOk ? String("kompletny") + (pkgMode.length() ? " (" + pkgMode + ")" : String("")) : String("niekompletny")) : String("brak"));
  if (wezRestMs) rw += " | ostatni start " + czasTxt((millis() - wezRestMs) / 1000) + " temu" + (wezRestPlan ? String(" (planowany)") : String("")) +
                      (wezRestIle ? " | " + stOzn(millis() - wezRestMs < 600000UL && !wezRestPlan ? 1 : 0, "nieplanowane restarty od startu Pico", "restarty: " + String(wezRestIle)) : String(""));
  if (fwState) rw += " | FLASH: " + stOzn(fwState == 3 ? 2 : 0, kw.why, String(fwStateName()) + (fwState == 1 ? " " + String(fwPct) + "%" : String("")) + (fwMsg[0] ? String(" ") + fwMsg : String("")));
  if (brUntil) rw += " | port 4403: " + brTxt();
  // --- Zasilanie
  float pr = cfg.vProg > 0 ? cfg.vProg : 4.3f;
  char vb[40];
  if (vsysLast <= 0) kz.wez(3, "brak pomiaru", "");
  else {
    snprintf(vb, sizeof(vb), "%.2f V", vsysLast); kz.t = vb;
    if (vsysLast < pr) kz.wez(2, String("za niskie ") + vb, "ponizej progu " + String(pr, 2) + " V");
    else if (vsysLast < pr + 0.2f) kz.wez(1, String("niskie ") + vb, "blisko progu " + String(pr, 2) + " V");
    if (vsysMin > 0 && vsysMin < pr) kz.wez(1, kz.t, "od startu Pico spadlo do " + String(vsysMin, 2) + " V");
  }
  if (!strncmp(bootReason, "BROWNOUT", 8) || !strncmp(bootReason, "GLITCH", 6)) kz.wez(1, kz.t.length() ? kz.t : String("?"), String("ostatni start Pico: ") + bootReason);
  // --- Siec
  String rs;
  bool eu = ethUp();
  static String lacze; static uint32_t laczeMs = 0;      // rejestr PHY najwyzej co 30 s (SPI z wylaczonymi przerwaniami)
  if (netEth() && ethInit && ethP && fwState != 1 && !upActive && (!laczeMs || millis() - laczeMs > 30000UL)) { lacze = ethLaczeTxt1(); laczeMs = millis() | 1; }
  if (netEth()) {
    if (eu) { rs = "Ethernet " + stOzn(lacze.indexOf("half duplex (AUTO)") >= 0 ? 1 : 0, "AUTO, a wyszlo half duplex - sprawdz port switcha", lacze) + ", " + ethTxt(); }
    else rs = stOzn(staActive ? 1 : 2, "Ethernet nie dziala", "Ethernet: " + ethTxt());
  }
  if (staActive) {
    int r = WiFi.RSSI();
    String w = "Wi-Fi STA " + cfg.staSsid + ", " + stOzn(r < -80 ? 1 : 0, "slaby sygnal", String(r) + " dBm") + ", IP " + WiFi.localIP().toString();
    rs += (rs.length() ? " | " : "") + (wifiZapas ? stOzn(1, "Ethernet nie dziala - Pico pracuje przez Wi-Fi zapasowe", "zapasowe: ") + w : w);
  } else if (wifiState == 0 && netWifi()) {
    rs += (rs.length() ? " | " : "") + stOzn(cfg.sta ? 1 : 0, "brak polaczenia z siecia Wi-Fi - dziala AP Pico", "Wi-Fi AP " + cfg.apSsid + ", klienci " + String(WiFi.softAPgetStationNum()));
  }
  // od 1.01.f: kafelek Siec - Ethernet i Wi-Fi w jednym kafelku (" | " = druga linia); w trybie "oba" zolty, gdy dziala tylko jedno lacze
  {
    bool ap = !staActive && wifiState == 0 && netWifi(), eOk = netEth() && eu && !ethAwaria;
    int rssi = staActive ? WiFi.RSSI() : 0; bool slaby = staActive && rssi < -80;
    String wl = staActive ? "Wi-Fi " + String(rssi) + " dBm" : ap ? String("AP Pico") : String("Wi-Fi: brak");
    String eBl = ethAwaria ? String("brama nie odpowiada") : "Ethernet: " + ethTxt();
    auto ust = [&](int l, const String& t, const String& w) { ks.lv = l; ks.t = t; ks.why = w; };
    if (wifiZapas) ust(1, "Wi-Fi zapasowe | Ethernet: brak", "Ethernet nie dziala (" + eBl + ") - Pico pracuje przez Wi-Fi zapasowe");
    else if (netEth() && netWifi()) {
      if (eOk && staActive) ust(slaby ? 1 : 0, "Ethernet | " + wl, slaby ? "slaby sygnal Wi-Fi" : "");
      else if (eOk) ust(1, "Ethernet | " + wl, "Wi-Fi nie polaczone z siecia" + String(ap ? " - dziala tylko AP Pico" : ""));
      else if (staActive) ust(1, wl + " | Ethernet: brak", eBl);
      else ust(2, String("brak sieci") + (ap ? " | AP Pico" : ""), eBl + "; Wi-Fi nie polaczone");
    } else if (netEth()) {
      if (eOk) ust(0, "Ethernet", "");
      else ust(2, ethAwaria ? "Ethernet - awaria" : "brak Ethernetu", eBl);
    } else if (netWifi()) {
      if (staActive) ust(slaby ? 1 : 0, wl, slaby ? "slaby sygnal Wi-Fi" : "");
      else ust(cfg.sta ? 1 : 0, cfg.sta ? "tylko AP Pico" : "tryb AP", cfg.sta ? "brak polaczenia z siecia Wi-Fi" : "");
    } else ust(3, "brak sieci", "siec wylaczona w ustawieniach");
    auto dop = [&](int l, const String& t, const String& w) { ks.t += " | " + stOzn(l, w, t); if (l > ks.lv) ks.lv = l; ks.why += String(ks.why.length() ? "; " : "") + w; };
    if (eOk && lacze.indexOf("half duplex (AUTO)") >= 0) dop(1, "half duplex", "AUTO, a wyszlo half duplex - sprawdz port switcha");
    if (netBrak) dop(1, "brak internetu", "internet nie odpowiada od " + czasTxt((millis() - netBrakOd) / 1000));
    else if (cfg.mqttProxy && !mqPol && up > 120) dop(1, "MQTT rozlaczony", "MQTT: " + (mqBlad.length() ? mqBlad : String("laczenie")));
  }
  if (netBrak) rs += " | " + stOzn(1, "MQTT, mail i pobieranie wstrzymane", "internet: BRAK od " + czasTxt((millis() - netBrakOd) / 1000));
  if (cfg.mqttProxy) {
    if (mqPol) rs += " | MQTT polaczony";
    else rs += " | " + stOzn(netBrak ? 0 : 1, "MQTT nie jest polaczony", "MQTT: " + (mqBlad.length() ? mqBlad : String("laczenie")));
  }
  rs += apTxt();
  // --- Pico
  float tc = analogReadTemp();
  uint32_t wol = rp2040.getFreeHeap(), mn = ramMinWolne == 0xFFFFFFFF ? wol : ramMinWolne;
  if (mn > wol) mn = wol;                                // od 1.01.b: pomiar w trakcie odpowiedzi bywa nizszy niz minimum z petli
  int o0 = petlaObc(0), o1 = petlaObc(1);
  int tLv = tc > 75 ? 2 : tc > 65 ? 1 : 0;               // od 1.01.b: temperatura osobno - kafelek Pico = napiecie + temperatura + inne
  // od 1.01.g: kafelek Pamiec - RAM / flash / zew. flash w %, kolor z progow wolnego miejsca (nie z samego %)
  K km{0, "", ""};
  {
    uint32_t tot = rp2040.getTotalHeap(); int ramP = tot ? (int)((uint64_t)(tot - wol) * 100 / tot) : 0;
    int rLv = mn < ZAS_RAM_PROG ? 2 : mn < 2 * ZAS_RAM_PROG ? 1 : 0, bLv = (zasBlokMin != 0xFFFFFFFF && zasBlokMin < ZAS_BLOK_PROG) ? 1 : 0;
    String rW = rLv ? "najmniej wolnego RAM od startu: " + String(mn / 1024) + " KB" : bLv ? "RAM poszatkowany - najwiekszy wolny blok: " + String(zasBlokMin / 1024) + " KB" : String("");
    int fLv = fsWolne < ZAS_FLASH_PROG ? 1 : 0, fsP = fsCaly ? (int)((uint64_t)(fsCaly - fsWolne) * 100 / fsCaly) : 0;
    km.t = stOzn(max(rLv, bLv), rW, "RAM " + String(ramP) + "%") + " | " + stOzn(fLv, "wolne LittleFS: " + String(fsWolne / 1024) + " KB", "flash " + String(fsP) + "%");
    if (xfStan == 1 && xfRozm && xfUzMs) km.t += " | zew. " + String((int)((uint64_t)xfUz * 100 / xfRozm)) + "%";
    km.lv = max(max(rLv, bLv), fLv);
    if (rW.length()) km.why = rW;
    if (fLv) km.why += String(km.why.length() ? "; " : "") + "wolne LittleFS tylko " + String(fsWolne / 1024) + " KB";
  }
  if (zasIle) kp.wez(1, "ostrzezenia: " + String(zasIle), "ostrzezenia zasobow od startu (zdarzenia [ZASOBY])");
  if (!strncmp(bootReason, "WATCHDOG", 8)) kp.wez(1, "po watchdogu", "ostatni restart Pico: WATCHDOG");
  if (porDoba >= 2) kp.wez(1, "zanik zasilania: " + String(porDoba) + "/24 h", "Pico startowalo od wlaczenia zasilania " + String(porDoba) + " razy w ostatniej dobie");   // od 1.02.f
  uint32_t mxMs = max(petla[0].maxUs, petla[1].maxUs) / 1000;
  // od 1.02.c: bez ostrzezenia w pierwszych 2 min po starcie i przy dlugich operacjach (te same wyjatki co kontrola zasobow)
  if (up < 120 || pmFwOp() || seq || dlKrokiTrwa || dlReq >= 0 || (zasPauza && millis() - zasPauza < 15000)) mxMs = 0;
  if (mxMs > 5000) kp.wez(2, "petla " + String(mxMs / 1000) + " s", "najdluzszy obieg petli ponad 5 s - blisko watchdoga");
  else if (mxMs > 1000) kp.wez(1, "petla " + String(mxMs) + " ms", "najdluzszy obieg petli ponad 1 s");
  // od 1.01.e: obciazenie tylko informacyjnie (rdzen 1 zwalnia po prostu od ruchu z wezla) - ostrzega najdluzszy obieg petli
  String rp = cfg.nazwa + " | temp " + stOzn(tc > 75 ? 2 : tc > 65 ? 1 : 0, "temperatura Pico", String(tc, 1) + " C") +
              " | zasilanie " + stOzn(kz.lv == 1 || kz.lv == 2 ? kz.lv : 0, kz.why, vsysLast > 0 ? String(vsysLast, 2) + " V" : String("?")) +
              (vsysMin > 0 && vsysMin < vsysLast - 0.05f ? " (min " + String(vsysMin, 2) + ")" : String("")) +
              " | start: " + stOzn(!strncmp(bootReason, "WATCHDOG", 8) || !strncmp(bootReason, "BROWNOUT", 8) ? 1 : 0, "nieplanowany restart", String(bootReason)) +
              ", " + czasTxt(up) + " temu" + (porGotowe ? " | starty od zasilania (24 h): " + stOzn(porDoba >= 2 ? 1 : 0, "zaniki zasilania Pico", String(porDoba)) : String("")) +
              " | RAM wolne " + String(wol / 1024) + " KB (min " + stOzn(mn < ZAS_RAM_PROG ? 2 : mn < 2 * ZAS_RAM_PROG ? 1 : 0, "malo wolnego RAM", String(mn / 1024) + " KB") + ")" +
              " | obciazenie " + (o0 >= 0 ? String(o0) + "%" : obcNieTxt(0)) + " / " + (o1 >= 0 ? String(o1) + "%" : obcNieTxt(1)) +
              " (" + String(petla[0].hz) + "/" + String(petla[1].hz) + " obiegow/s, max " + String(petla[0].maxUs / 1000) + "/" + String(petla[1].maxUs / 1000) + " ms)" +
              (zasIle ? " | " + stOzn(1, "ostrzezenia zasobow od startu", "ostrzezenia: " + String(zasIle)) : String("")) +
              (FUNKCJA_TERMOSTAT && cfg.termZr ? " | " + termTxt() : String("")) + (FUNKCJA_MODBUS && cfg.mbOn ? " | " + mbTxt() : String(""));
  // --- Ochrona (etap 1: hasla, pakiet do naprawy, downgrade; pelny stan ochrony z autonaprawa)
  if (domyslneHasla()) ko.wez(2, "domyslne hasla", "zmien haslo strony i haslo AP w Ustawieniach");
  if (downgradeOk()) ko.wez(1, "downgrade wlaczony", "zezwolenie na starsza wersje - " + downgradeTxt());
  if (!pkg || !pkgOk) ko.wez(1, "brak pakietu", "na Pico nie ma kompletnego pakietu firmware - nie ma z czego naprawic wezla");
  if (!ko.t.length()) ko.t = "pakiet kompletny";
  bool naprOkPo = naprOstOkMs && millis() - naprOstOkMs < 86400000UL && (!naprOstZrobMs || (int32_t)(naprOstOkMs - naprOstZrobMs) > 0);
  if (naprOkPo)                                         // od 1.07.c: po "zrobilbym" przyszla udana naprawa - pokaz ja zamiast ostrzezenia
    ko.t += " | " + stOzn(0, "ostatnia udana naprawa wezla (szczegoly: Informacja o wersjach)", "naprawione " + czasTxt((millis() - naprOstOkMs) / 1000) + " temu: " + naprOstOk);
  else if (naprOstZrobMs && millis() - naprOstZrobMs < 86400000UL) {   // od 1.02.a: autonaprawa (obserwacja) - ostatnie "zrobilbym" przez 24 h
    ko.t += " | " + stOzn(1, "autonaprawa w obserwacji - Pico nic nie zrobilo, tylko zapisalo (szczegoly: Informacja o wersjach)", "zrobilbym: " + naprOstZrob);
    if (!ko.lv) { ko.lv = 1; ko.why = "autonaprawa: " + czasTxt((millis() - naprOstZrobMs) / 1000) + " temu zrobilbym " + naprOstZrob; }
  } else ko.t += " | ochrona: " + String(ochrTxt(cfg.ochr));
  if (cfg.ochr == 0) ko.wez(1, ko.t, "poziom ochrony MIN - Pico tylko zapisuje, wezla samo nie naprawia");   // od 1.02.d
  if (cfg.ochr == 3) ko.wez(1, ko.t, "autonaprawa wylaczona - Pico nie wykrywa i nie naprawia wezla");      // od 1.02.k
  { String od = naprOdliczTxt(true); if (od.length()) { ko.t += " | " + stOzn(1, "wezel milczy - przyblizony czas do ostatniego kroku straznika (szczegoly w wierszu Naprawy)", od);
      if (!ko.lv) { ko.lv = 1; ko.why = naprOdliczTxt(false); } } }   // od 1.06.b
  if (nTr.etap) { ko.t += " | " + stOzn(1, "autonaprawa w toku", "naprawa: " + nTr.krotko); if (!ko.lv) { ko.lv = 1; ko.why = "autonaprawa w toku: " + nTr.co; } }
  else if (cfg.ochr != 3 && cfg.autoLim == 0 && nSt.blok) ko.wez(1, ko.t, "autonaprawa wgrala pakiet - kolejne wgranie po potwierdzeniu (Ustawienia > Autonaprawa > Odblokuj)");
  // --- Logi
  String rl = String(cfg.logOn ? "zbierane" : stOzn(1, "logi wezla nie sa zbierane", "WYLACZONE")) + logiFlashTxt() +
              (mailWl() ? String(" | mail: ") + (cfg.mailOkres == -1 ? "tylko na zadanie" : cfg.mailOkres == -2 ? "przyrostowo" : cfg.mailOkres == 1 ? "restart + codziennie" : cfg.mailOkres == 7 ? "restart + co tydzien" : "po restarcie") : String(" | mail: wylaczony")) +
              " | " + xfTxt();
  // od 1.01.b: jeden kafelek Pico (zasilanie + temperatura + zasoby); zla wartosc oznaczona jak w wierszach
  int zLv = kz.lv == 3 ? 0 : kz.lv;
  K kpp{max(max(zLv, tLv), kp.lv), (vsysLast > 0 ? stOzn(zLv, kz.why, String(vsysLast, 2) + " V") : String("? V")) + ", " +
        stOzn(tLv, "temperatura Pico", String(tc, 0) + " C") +
        " | obc. " + (o0 >= 0 ? String(o0) + "%" : obcNieTxt(0)) + " / " + (o1 >= 0 ? String(o1) + "%" : obcNieTxt(1)) +   // druga linia kafelka
        (kp.lv ? " | " + stOzn(kp.lv, kp.why, kp.t) : String("")), ""};
  if (zLv) kpp.why = "zasilanie: " + kz.why;
  if (tLv) kpp.why += String(kpp.why.length() ? "; " : "") + "temperatura powyzej " + (tLv == 2 ? "75" : "65") + " C";
  if (kp.lv) kpp.why += String(kpp.why.length() ? "; " : "") + kp.why;
  // od 1.02.q: kafelek Zagrozenia - punkty z ostatnich 24 h w grupach (przyczyny w zdarzeniach Pico)
  K kzg{0, "", "punkty zagrozen z ostatnich 24 h - przyczyny w zdarzeniach Pico"};
  { uint16_t t = pktSuma(-1); kzg.lv = cfg.ochr == 3 ? 0 : t >= 10 ? 2 : t >= 3 ? 1 : 0;
    if (cfg.ochr == 3) kzg.t = "wylaczone";
    else { kzg.t = String(t) + "/10 (24 h)";            // od 1.04.b: zawsze wszystkie grupy po kolei, kazda z kolorem
      for (int g = 0; g < 6; g++) { uint16_t v = pktSuma(g); kzg.t += " | " + stOzn(v >= 5 ? 2 : v ? 1 : 0, String(PKT_NAZ[g]) + ": " + String(v) + " pkt w 24 h", String(PKT_NAZ[g]) + " " + String(v)); } } }
  auto T = [](char k, const K& x) { return String("\n@T\t") + k + "\t" + String(x.lv) + "\t" + x.t + "\t" + x.why; };
  return T('W', kw) + T('S', ks) + T('P', kpp) + T('M', km) + T('O', ko) + T('Z', kzg) +
         "\n@R\tWezel\t" + rw + "\n@R\tSiec\t" + rs + "\n@R\tPico\t" + rp + "\n@R\tLogi\t" + rl +
         "\n@R\tNaprawy\tpoziom ochrony: " + stOzn(cfg.ochr == 0 || cfg.ochr == 3 ? 1 : 0, cfg.ochr == 3 ? "autonaprawa wylaczona" : "MIN - Pico tylko zapisuje", ochrTxt(cfg.ochr)) +
         " | autonaprawa: " + stOzn(cfg.ochr != 3 && (nTr.etap || (cfg.autoLim == 0 && nSt.blok)) ? 1 : 0, "autonaprawa w toku albo czeka na potwierdzenie", naprStanTxt()) +
         " | wzorzec startu: " + stOzn(wz.stan == 2 ? 1 : 0, "wzorzec niespojny - Ustawienia > Autonaprawa > Ucz od nowa", wzTxt()) +
         " | straznik wezla: " + (cfg.brakOdp ? String(cfg.brakOdp) + " min" : String("wylaczony")) +
         [](){ String od = naprOdliczTxt(false); return od.length() ? " | " + stOzn(1, "wezel milczy", od) : String(""); }() + " | od startu: wykonane " + String(naprZrob) + ", " +
         stOzn(naprObs && !naprOkPo && naprOstZrobMs && millis() - naprOstZrobMs < 86400000UL ? 1 : 0, "wpisy obserwacji - lista w Informacji o wersjach", "zrobilbym " + String(naprObs)) +
         (naprSam || naprTrwal || naprPrzerw ? " (minelo samo " + String(naprSam) + ", trwalo " + String(naprTrwal) + (naprPrzerw ? ", przerwane " + String(naprPrzerw) : String("")) + ")" : String("")) +
         (naprOstZrobMs ? " | ostatnie zrobilbym " + czasTxt((millis() - naprOstZrobMs) / 1000) + " temu: " + naprOstZrob : String("")) +
         (naprOstOkMs ? " | " + stOzn(0, "ostatnia udana naprawa", "ostatnio naprawione " + czasTxt((millis() - naprOstOkMs) / 1000) + " temu: " + naprOstOk) : String(""));
}
static void zasOstrzez(int rodzaj, const String& txt) {
  zasIle++;
  logf("[ZASOBY] UWAGA: %s\n", txt.c_str());
  if (zasOstrz[rodzaj] && millis() - zasOstrz[rodzaj] < 86400000UL) return;   // LoRa najwyzej raz na dobe dla rodzaju
  if (!cfg.zasLora) return;                             // opcja: ostrzezenia tylko w zdarzeniach
  zasOstrz[rodzaj] = millis() | 1;
  queueLora("PICO: UWAGA " + txt, 0);
}
static void lw1Raport(const char* kiedy) {             // od 0.97.n
  static uint32_t pN = 0;
  uint32_t n = strazRam.lw1N; if (n == pN) return; pN = n;
  String t = String("[PICO] DIAG: rdzen 1 trzymal blokade lwIP (") + kiedy + "): " + String(n) + " probek; PC/LR:";
  for (int j = 0; j < 4; j++) if (strazRam.lw1Pc[j]) t += " " + hex8(strazRam.lw1Pc[j] & ~0x0FC00000u) + "/" + hex8(strazRam.lw1Lr[j]);
  logText((t + " - przyslij z ELF\n").c_str());
}
void zasobyService() {                                  // rdzen 0, co 5 s
  { static uint32_t tLw = 0; if (millis() - tLw >= 60000) { tLw = millis(); lw1Raport("praca"); } }
  static uint32_t t5 = 0, tFw = 0, tGodz = 0, t3h = 0;
  static uint32_t logRam = 0, logPetla = 0, logFlash = 0;   // wpis w zdarzeniach najwyzej co godzine
  uint32_t now = millis();
  if (now - t5 < 5000) return;
  t5 = now;
  if (pmFwOp() || seq || dlKrokiTrwa || dlReq >= 0 || (zasPauza && now - zasPauza < 15000)) { tFw = now; return; }   // takze pobieranie logow ze strony           // flashowanie, odbior, pobieranie, RTS: dlugie obiegi sa normalne
  if (now < 60000 || now - tFw < 15000) return;          // start Pico i 15 s po operacji
  for (int c = 0; c < 2; c++) {
    uint32_t m = petla[c].maxUs; if (m > zasRek[c]) zasRek[c] = m;
    uint32_t prog = (c == 0 ? ZAS_PETLA0_MS : ZAS_PETLA1_MS) * 1000;
    if (m > prog && (!logPetla || now - logPetla > 3600000UL)) {
      logPetla = now;
      zasOstrzez(2, "rdzen " + String(c) + (c ? " (USB)" : " (siec)") + " zajety " + String(m / 1000) + " ms (prog " + String(prog / 1000000) + " s) - " +
                  "Pico przeciazone, sprawdz zdarzenia");
    }
  }
  uint32_t wol = rp2040.getFreeHeap();
  if (!zasRam10 && now > 600000UL) zasRam10 = wol;
  if (wol < ZAS_RAM_PROG && (!logRam || now - logRam > 3600000UL)) {
    logRam = now;
    zasOstrzez(0, "malo RAM - wolne " + String(wol / 1024) + " KB (prog " + String(ZAS_RAM_PROG / 1024) + " KB)");
  }
  { static uint32_t tBlok = 0, logBlok = 0;           // od 0.97.v: najwiekszy wolny blok co 10 min w spoczynku
    if ((!tBlok || now - tBlok >= 600000UL) && !brActive && !upActive) {
      tBlok = now; zasBlok = najwiekszyBlok(); if (zasBlok < zasBlokMin) zasBlokMin = zasBlok;
      if (zasBlok < ZAS_BLOK_PROG && (!logBlok || now - logBlok > 3600000UL)) {
        logBlok = now;
        zasOstrzez(4, "pamiec poszatkowana - najwiekszy wolny blok " + String(zasBlok / 1024) + " KB (prog " + String(ZAS_BLOK_PROG / 1024) +
                    " KB, wolne razem " + String(wol / 1024) + " KB)");
      }
    }
  }
  uint32_t fl = zasFlashWolne();
  if (fl < ZAS_FLASH_PROG && (!logFlash || now - logFlash > 3600000UL)) {
    logFlash = now;
    zasOstrzez(3, "malo miejsca we flashu - wolne " + String(fl / 1024) + " KB");
  }
  if (now - tGodz >= 3600000UL && !brActive && !upActive) {   // proba RAM w spoczynku co godzine
    tGodz = now;
    if (zasNp == 7) { memmove(zasProbki, zasProbki + 1, 6 * sizeof(uint32_t)); zasNp = 6; }
    zasProbki[zasNp++] = wol;
    if (zasNp == 7) {
      bool spada = true;
      for (int i = 1; i < 7; i++) if (zasProbki[i] + 1024 > zasProbki[i - 1]) spada = false;   // co godzine min. 1 KB mniej
      if (spada && zasProbki[0] - zasProbki[6] >= ZAS_WYCIEK)
        zasOstrzez(1, "mozliwy wyciek pamieci - wolny RAM spada od 6 h: " + String(zasProbki[0] / 1024) + " -> " + String(zasProbki[6] / 1024) + " KB");
    }
  }
  if (now - t3h >= 3 * 3600000UL) { t3h = now; logf("[ZASOBY] %s%s\n", zasobyTxt().c_str() + 5, ethFlagiTxt().c_str()); }   // slad w zdarzeniach co 3 h (od 1.00.c + flagi Ethernetu)
}
// ---- Wezly w AP Pico (od 0.55): wezly Meshtastic po Wi-Fi w AP Pico, internet Pico przez Ethernet. Bez NAT (lwIP bez routingu):
// przekazywane sa tylko wybrane uslugi. Wykrywanie (MAC z ukladu Wi-Fi, IP z tablicy ARP, wezel = odpowiada na 4403),
// stale przypisanie MAC -> port 4404+ (ustawienia), przekierowanie portu na czas, przekaznik MQTT (1883, tylko przypisane wezly),
// serwer czasu NTP i przekazywanie UDP multicast Meshtastic (224.0.0.69:4403) miedzy AP a Ethernetem. Wszystko na rdzeniu 0.
static ApWez apL[8]; static int apLn = 0;
static ApFwd apF[4]; static int apFn = 0;
static ApMq apM[3]; static WiFiServer apMqSrv(1883); static bool apMqOn = false;
static WiFiUDP apNtpU, apMcU; static bool apNtpOn = false, apMcOn = false; static uint32_t apMcLic = 0, apMqLic = 0;
static bool apAktywne() { return netWifi() && wifiState != 1 && !staActive; }   // Pico ma swoj AP (Wi-Fi w trybie AP)
static String macApText(const uint8_t* m) { char b[18]; snprintf(b, sizeof(b), "%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]); return b; }
static bool macZ(const String& t, uint8_t* m) {
  unsigned v[6]; if (sscanf(t.c_str(), "%x:%x:%x:%x:%x:%x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) return false;
  for (int i = 0; i < 6; i++) m[i] = v[i]; return true;
}
static void apWczytajPrzyp() {                        // cfg.apWez: "mac=port,mac=port"
  for (int i = 0; i < apFn; i++) { if (apF[i].srv) { apF[i].srv->stop(); delete apF[i].srv; } apF[i].a.stop(); apF[i].b.stop(); }
  apFn = 0; String t = cfg.apWez;
  while (t.length() && apFn < 4) {
    int k = t.indexOf(','); String e = k < 0 ? t : t.substring(0, k); t = k < 0 ? "" : t.substring(k + 1);
    int r = e.indexOf('='); if (r < 0) continue;
    ApFwd& f = apF[apFn]; if (!macZ(e.substring(0, r), f.mac)) continue;
    f.port = e.substring(r + 1).toInt(); if (f.port < 4404 || f.port > 4410) continue;
    f.doMs = 0; f.srv = nullptr; f.akt = false; apFn++;
  }
}
static void apZapiszPrzyp() {
  String t; for (int i = 0; i < apFn; i++) t += (i ? "," : "") + macApText(apF[i].mac) + "=" + String(apF[i].port);
  cfg.apWez = t; saveSettings();
}
static ApWez* apZnajdz(const uint8_t* m) { for (int i = 0; i < apLn; i++) if (!memcmp(apL[i].mac, m, 6)) return &apL[i]; return nullptr; }
static ApFwd* apPrzyp(const uint8_t* m) { for (int i = 0; i < apFn; i++) if (!memcmp(apF[i].mac, m, 6)) return &apF[i]; return nullptr; }
static void apSkan() {                                // lista urzadzen w AP: MAC z ukladu Wi-Fi, IP z tablicy ARP
  static uint32_t ost = 0, arpMs = 0;
  if (ost && millis() - ost < 10000) return; ost = millis() | 1;   // tylko lista z ukladu Wi-Fi (bez ruchu w sieci)
  int n = 8; uint8_t macs[8 * 6];
  cyw43_thread_enter(); cyw43_wifi_ap_get_stas(&cyw43_state, &n, macs); cyw43_thread_exit();
  if (n > 8) n = 8;
  IPAddress apIp = WiFi.softAPIP(); bool brakIp = false;
  for (int i = 0; i < n; i++) {
    uint8_t* m = macs + i * 6; ApWez* w = apZnajdz(m);
    if (!w) { if (apLn == 8) { int st = 0; for (int j = 1; j < 8; j++) if (apL[j].widz < apL[st].widz) st = j; apL[st] = apL[--apLn]; }
              w = &apL[apLn++]; memcpy(w->mac, m, 6); w->ip = IPAddress(); w->wezel = apPrzyp(m) ? 1 : -1; w->pierw = millis(); w->arp = 0; }
    w->widz = millis();
    uint32_t irq = save_and_disable_interrupts();     // tablica ARP lwIP - spojny odczyt (lwIP dziala na tym rdzeniu)
    for (size_t k = 0; k < ARP_TABLE_SIZE; k++) {
      ip4_addr_t* ia; struct netif* nf; struct eth_addr* ea;
      if (etharp_get_entry(k, &ia, &nf, &ea) && !memcmp(ea->addr, m, 6)) { w->ip = IPAddress(ip4_addr_get_u32(ia)); break; }
    }
    restore_interrupts(irq);
    if (!w->ip.isSet() && w->arp < 3) brakIp = true;
  }
  if (brakIp && millis() - arpMs > 60000) {           // urzadzenie bez wpisu ARP: krotki pakiet UDP do puli DHCP AP wywola zapytanie ARP
    arpMs = millis(); WiFiUDP u; u.begin(0); for (int i = 0; i < apLn; i++) if (!apL[i].ip.isSet()) apL[i].arp++;   // max 3 razy na urzadzenie
    for (int h = 2; h < 40; h++) { IPAddress d(apIp[0], apIp[1], apIp[2], h); if (d == apIp) continue; u.beginPacket(d, 9); u.write((uint8_t)0); u.endPacket(); }
    u.stop();
  }
  for (int i = 0; i < apLn; i++) if (millis() - apL[i].widz > 120000) apL[i--] = apL[--apLn];   // odlaczony - przy powrocie sprawdzony od nowa
  for (int i = 0; i < apLn; i++) {                   // nowe urzadzenie: jedno sprawdzenie, czy to wezel (port API 4403), 20 s po podlaczeniu
    ApWez& w = apL[i];
    if (w.wezel != -1 || !w.ip.isSet() || millis() - w.pierw < 20000) continue;
    WiFiClient c; c.setTimeout(1500);
    w.wezel = c.connect(w.ip, 4403) ? 1 : 0; c.stop();
    logf("[AP] %s %s: %s\n", macApText(w.mac).c_str(), w.ip.toString().c_str(), w.wezel ? "wezel Meshtastic (port 4403) - mozna przypisac port na stronie" : "nie odpowiada na 4403 (nie wezel; sprawdzi ponownie po ponownym podlaczeniu)");
    break;                                           // jedna proba na przebieg
  }
}
static IPAddress apIpWezla(const uint8_t* m) { ApWez* w = apZnajdz(m); return w && millis() - w->widz < 60000 ? w->ip : IPAddress(); }
static void apFwdService() {                          // przekierowanie portow 4404+ do wezlow (na czas, jak 4403)
  for (int i = 0; i < apFn; i++) {
    ApFwd& f = apF[i];
    bool wl = f.doMs && (int32_t)(f.doMs - millis()) > 0 && apAktywne();
    if (!wl) { if (f.doMs && (int32_t)(f.doMs - millis()) <= 0) { f.doMs = 0; logf("[AP] Port %u wylaczony (uplynal czas)\n", f.port); }
               if (f.akt) { f.a.stop(); f.b.stop(); f.akt = false; logf("[AP] Port %u: sesja zamknieta\n", f.port); }
               if (f.srv) { f.srv->stop(); delete f.srv; f.srv = nullptr; } continue; }
    if (!f.srv) { f.srv = new WiFiServer(f.port); f.srv->begin(); }
    WiFiClient nw = f.srv->accept();
    if (nw) {
      String ip = nw.remoteIP().toString(); const char* odm = nullptr; IPAddress cel = apIpWezla(f.mac);
      if (!ipPrywatne(ip)) odm = "adres spoza sieci lokalnej";
      else if (!ipDozwolone(ip)) odm = "adres spoza listy IP_DOZWOLONE";
      else if (f.akt) odm = "port zajety";
      else if (!cel.isSet()) odm = "wezel niewidoczny w AP";
      if (!odm) { f.b.setTimeout(3000); if (!f.b.connect(cel, 4403)) odm = "wezel nie przyjal polaczenia"; }
      if (odm) { LOG_RZADKO("[AP] Port %u: odmowa dla %s - %s\n", f.port, ip.c_str(), odm); nw.stop(); }
      else { f.a = nw; f.a.setNoDelay(true); f.b.setNoDelay(true); f.akt = true; f.odMs = millis();
             logf("[AP] Port %u: %s -> wezel %s\n", f.port, ip.c_str(), cel.toString().c_str()); }
    }
    if (!f.akt) continue;
    uint8_t b[512];
    for (int k = 0; k < 4; k++) { int n = f.a.available(); if (n <= 0) break; n = f.a.read(b, min(n, (int)sizeof(b))); if (n > 0) f.b.write(b, n); }
    for (int k = 0; k < 4; k++) { int n = f.b.available(); if (n <= 0) break; n = f.b.read(b, min(n, (int)sizeof(b))); if (n > 0) f.a.write(b, n); }
    if (!f.a.connected() || !f.b.connected()) { f.a.stop(); f.b.stop(); f.akt = false;
      logf("[AP] Port %u: rozlaczono po %lu min\n", f.port, (unsigned long)((millis() - f.odMs) / 60000)); }
  }
}
static void apMqService() {                           // przekaznik MQTT: wezel w AP -> broker (bajt w bajt)
  bool chce = cfg.apMqtt && apAktywne() && ethUp();
  if (chce != apMqOn) {
    if (chce) { apMqSrv.begin(); logf("[AP] Przekaznik MQTT wlaczony: port 1883 -> %s%s\n", cfg.apBroker.c_str(), cfg.apTls ? " (TLS)" : ""); }
    else { for (auto& m : apM) if (m.akt) { m.a.stop(); m.b->stop(); m.akt = false; } apMqSrv.stop(); logText("[AP] Przekaznik MQTT wylaczony\n"); }
    apMqOn = chce;
  }
  if (!apMqOn) return;
  WiFiClient nw = apMqSrv.accept();
  if (nw) {
    IPAddress rip = nw.remoteIP(); bool przyp = false; String kto = rip.toString();
    for (int i = 0; i < apFn; i++) { IPAddress w = apIpWezla(apF[i].mac); if (w.isSet() && w == rip) { przyp = true; kto = "wezel " + String(apF[i].port); } }
    ApMq* s = nullptr; for (auto& m : apM) if (!m.akt) { s = &m; break; }
    if (!przyp || !s) { LOG_RZADKO("[AP] MQTT: odmowa dla %s - %s\n", rip.toString().c_str(), !przyp ? "nieprzypisany wezel" : "za duzo polaczen"); nw.stop(); }
    else {
      String h = cfg.apBroker; uint16_t port = cfg.apTls ? 8883 : 1883; int c = h.lastIndexOf(':');
      if (c > 0) { port = h.substring(c + 1).toInt(); h = h.substring(0, c); }
      if (cfg.apTls) { s->bt.setInsecure(); s->bt.setTimeout(5000); s->b = &s->bt; } else { s->bp.setTimeout(4000); s->b = &s->bp; }
      if (!mqLaczBezpiecznie(s->b, h, port)) { LOG_RZADKO("[AP] MQTT: %s - brak polaczenia z %s:%u\n", kto.c_str(), h.c_str(), port); nw.stop(); }
      else { s->a = nw; s->a.setNoDelay(true); s->akt = true; s->kto = kto; apMqLic++; LOG_RZADKO("[AP] MQTT: %s polaczony z %s:%u\n", kto.c_str(), h.c_str(), port); }
    }
  }
  for (auto& m : apM) {
    if (!m.akt) continue;
    uint8_t b[512];
    for (int k = 0; k < 4; k++) { int n = m.a.available(); if (n <= 0) break; n = m.a.read(b, min(n, (int)sizeof(b))); if (n > 0) m.b->write(b, n); }
    for (int k = 0; k < 4; k++) { int n = m.b->available(); if (n <= 0) break; n = m.b->read(b, min(n, (int)sizeof(b))); if (n > 0) m.a.write(b, n); }
    if (!m.a.connected() || !m.b->connected()) { m.a.stop(); m.b->stop(); m.akt = false; LOG_RZADKO("[AP] MQTT: %s rozlaczony\n", m.kto.c_str()); }
  }
}
static void apNtpService() {                          // serwer czasu dla wezlow w AP (odpowiedz SNTP z zegara Pico)
  bool chce = cfg.apNtp && apAktywne();
  if (chce != apNtpOn) { if (chce) apNtpU.begin(123); else apNtpU.stop(); apNtpOn = chce; }
  if (!apNtpOn) return;
  int n = apNtpU.parsePacket(); if (n < 48) { if (n > 0) apNtpU.flush(); return; }
  uint8_t q[48], r[48]; apNtpU.read(q, 48); apNtpU.flush();
  if (!timeFromNtp()) return;                         // Pico samo nie zna czasu - nie podaje zlego
  struct timeval tv; gettimeofday(&tv, nullptr);
  uint32_t sek = (uint32_t)tv.tv_sec + 2208988800UL, fr = (uint32_t)(((uint64_t)tv.tv_usec << 32) / 1000000ULL);
  memset(r, 0, 48); r[0] = (q[0] & 0x38) | 0x04; r[1] = 2; r[2] = q[2]; r[3] = 0xEC; memcpy(r + 12, "LOCL", 4);
  for (int o : { 16, 32, 40 }) { r[o] = sek >> 24; r[o + 1] = sek >> 16; r[o + 2] = sek >> 8; r[o + 3] = sek; r[o + 4] = fr >> 24; r[o + 5] = fr >> 16; r[o + 6] = fr >> 8; r[o + 7] = fr; }
  memcpy(r + 24, q + 40, 8);                          // originate = transmit klienta
  apNtpU.beginPacket(apNtpU.remoteIP(), apNtpU.remotePort()); apNtpU.write(r, 48); apNtpU.endPacket();
}
static void apMcService() {                           // UDP multicast Meshtastic miedzy AP a Ethernetem, w obie strony, bez petli
  static const IPAddress MG(224, 0, 0, 69);
  bool chce = cfg.apMcast && apAktywne() && ethUp();
  if (chce != apMcOn) { if (chce) apMcU.beginMulticast(IPAddress(0, 0, 0, 0), MG, 4403); else apMcU.stop(); apMcOn = chce;
                        logText(chce ? "[AP] UDP multicast: przekazywanie AP <-> Ethernet wlaczone\n" : "[AP] UDP multicast: przekazywanie wylaczone\n"); }
  if (!apMcOn) return;
  static uint32_t hs[24]; static uint32_t ht[24]; static uint8_t hi = 0;
  for (int k = 0; k < 4; k++) {
    int n = apMcU.parsePacket(); if (n <= 0) return;
    static uint8_t b[600]; if (n > (int)sizeof(b)) { apMcU.flush(); continue; }
    n = apMcU.read(b, n); IPAddress z = apMcU.remoteIP(); apMcU.flush();
    IPAddress apIp = WiFi.softAPIP(), eIp = eth.localIP();
    if (z == apIp || z == eIp) continue;              // wlasny pakiet (petla multicast)
    uint32_t h = 2166136261UL; for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619UL;
    bool byl = false; for (int i = 0; i < 24; i++) if (hs[i] == h && millis() - ht[i] < 10000) byl = true;
    if (byl) continue;
    hs[hi] = h; ht[hi] = millis(); hi = (hi + 1) % 24;
    bool zAp = z[0] == apIp[0] && z[1] == apIp[1] && z[2] == apIp[2];   // nadawca w podsieci AP
    apMcU.beginPacketMulticast(MG, 4403, zAp ? eIp : apIp, 1); apMcU.write(b, n); apMcU.endPacket(); apMcLic++;
  }
}
void wezelOkService() {                               // wezel zarejestrowany: 1 h ciaglej poprawnej pracy (logi plyna) - warunek akcji naprawczych
  static uint32_t od = 0, ostLin = 0, ostZm = 0, ost = 0;
  if (cfg.wezelOk || millis() - ost < 10000) return; ost = millis();
  if (nodeLines != ostLin) { ostLin = nodeLines; ostZm = millis(); }
  bool dziala = heltecMounted && fwState != 1 && millis() - ostZm < 120000;   // dane od wezla w ostatnich 2 min
  if (!dziala) { od = 0; return; }
  if (!od) od = millis() | 1;
  if ((int32_t)(millis() - od) >= 3600000L) { cfg.wezelOk = true; saveSettings(); logText("[PICO] Wezel zarejestrowany: 1 h poprawnej pracy - akcje naprawcze (restart Pico po aktualizacji, automatyczna naprawa) dozwolone\n"); }
}
void usbPowrotService() {                             // rdzen 0: wezel zniknal z USB albo ucichl (np. restart helteca po zmianie ustawien) - restart hosta USB
  static bool byl = false; static uint32_t zniknal = 0, proba = 0, ostProbaMs = 0, ostLin = 0, ostDaneMs = 0;
  static bool plynely = false;
  uint32_t t = millis();
  if (!setupKoniec || fwState == 1 || upActive || pmWoke || pmOn || awTrwa() || (c1StartMs && t - c1StartMs < 30000)) { zniknal = 0; return; }   // od 1.03.a: tryb awaryjny   // takze w sesji 4403; nie tuz po ratunku rdzenia 1
  if (nodeLines != ostLin) { ostLin = nodeLines; ostDaneMs = t; if (heltecMounted) plynely = true; }
  bool zle = false; const char* co = "";
  if (heltecMounted) {
    byl = true; zniknal = 0;
    uint32_t cisza = (wezStartMs && t - wezStartMs < 180000UL) ? 30000UL : 120000UL;   // tuz po restarcie wezla: 30 s zamiast 2 min (wczesny restart hosta USB sie udaje, pozny wieszal rdzen 1)
    if (obronaWstrzymana() && !otaUsbTrwa()) ostDaneMs = t;   // od 1.02.t: po ustawieniach fabrycznych / poleceniu wlasciciela cisza na USB nie jest awaria (petla co 30 s 19.12);
                                                        // restart hosta tylko gdy wezel fizycznie zniknie z USB (galaz nizej)
    if (otaCiszaOk()) ostDaneMs = t;                    // od 1.02.s: OTA przez Wi-Fi/BLE - wezel milczy na USB do 5 min, nie ruszamy hosta
    if (wezZywyMs && (int32_t)(t - wezZywyMs) < 60000L) ostDaneMs = t;   // od 1.03.d: ramki API to tez oznaka pracy
    if (usbProg(usbLastVid, usbLastPid)) ostDaneMs = t;  // od 1.03.b: port programowy - cisza to nie awaria (firmware bez konsoli na USB), restart hosta go gubi
    if (plynely && !(brActive && brKbDown) && t - ostDaneMs > cisza && !(rstWezlaMs && t - rstWezlaMs < 60000)) { zle = true; co = cisza < 120000UL ? "wezel po restarcie nic nie przysyla od 30 s" : "wezel podlaczony, ale od 2 min nic nie przysyla"; }
    else if (t - ostDaneMs < 5000 && (!ostProbaMs || t - ostProbaMs > 180000UL)) proba = 0;   // dane plyna od 3 min - licznik prob od nowa (od 1.02.t: wczesniej krotki zryw danych zerowal licznik - petla "proba 1/5" co 30 s)
  } else if (byl && usbProg(usbLastVid, usbLastPid)) {   // od 1.03.b: port programowy wraca sam po restarcie wezla; restart hosta USB go gubi
    if (!zniknal) { zniknal = t | 1; logText("[PICO] #P063\n"); }
  } else if (byl) {
    if (!zniknal) zniknal = t | 1;
    if ((int32_t)(t - zniknal) > 15000) { zle = true; co = "wezel zniknal z USB i nie wrocil w 15 s"; }
  }
  static uint32_t sondaMs = 0, sondaLin = 0;           // od 1.03.d: przed restartem hosta - sondaCisza() na rdzeniu 1 (otwarcie portu, pytanie API)
  if (nodeLines != sondaLin) { sondaLin = nodeLines; sondaMs = 0; }   // logi plyna - sonda od nowa
  if (!zle) return;
  if (heltecMounted) {
    bool zyl = sondaMs && (int32_t)(wezZywyMs - sondaMs) > 0;          // ostatnia sonda: wezel odpowiedzial
    if (!sondaMs || (zyl && t - sondaMs > 600000UL)) { if (!reqCmd) { sondaMs = t | 1; ostDaneMs = t; reqCmd = 10; } return; }
    if (zyl || t - sondaMs < 15000UL) { ostDaneMs = t; return; }        // pracuje (sprawdzenie co 10 min) / sonda jeszcze trwa
  }
  if (proba >= 5) return;
  uint32_t odstep = 30000UL << (proba < 4 ? proba : 4);           // 30 s, 1, 2, 4, 8 min
  if (ostProbaMs && t - ostProbaMs < odstep) return;
  ostProbaMs = t; proba++; ostDaneMs = t; usbHostReq = proba == 1 ? 2 : 1;   // wymuszony tylko pierwszy (seria przy pustej linii wieszala TinyUSB)
  logf("[PICO] %s - restart hosta USB (proba %lu/5)\n", co, (unsigned long)proba);
  if (proba == 1 && wezStartMs && t - wezStartMs < 120000UL)   // od 1.02.s: czemu nie zadzialalo szybkie odzyskanie (4,5 s po ESP-ROM)?
    logf("[PICO] #P064 %u|%s|%lu|%s|%lu|%d\n",
         (unsigned)usbStEtap, usbRomMs ? "trwa" : (String("zakonczone (") + (char)usbStPow + ", " + String(usbStPowMs ? (t - usbStPowMs) / 1000 : 0) + " s temu)").c_str(),
         (unsigned long)((t - wezStartMs) / 1000), cdcIdx == 0xFF ? "brak" : "jest", (unsigned long)(lastRxMs ? (t - lastRxMs) / 1000 : 0), (int)usbBaner);
  if (proba == 5) logText("[PICO] Wezel dalej niewidoczny po 5 restartach hosta USB - dalej straznik wezla / restart Pico z przycisku\n");
}
void apWezService() {                                 // rdzen 0
  static bool init = false; if (!init) { apWczytajPrzyp(); init = true; }
  if (apAktywne()) apSkan();
  apFwdService(); apMqService(); apNtpService(); apMcService();
}
String apTxt() {
  if (!apAktywne() || (!apFn && !apLn)) return "";
  int wid = 0; for (int i = 0; i < apLn; i++) if (millis() - apL[i].widz < 60000) wid++;
  String t = " | AP: urzadzen " + String(wid) + ", przypisanych wezlow " + String(apFn);
  for (int i = 0; i < apFn; i++) if (apF[i].doMs) t += ", port " + String(apF[i].port) + (apF[i].akt ? " polaczony" : " otwarty");
  if (apMqOn) { int a = 0; for (auto& m : apM) if (m.akt) a++; t += ", MQTT polaczen " + String(a); }
  if (apMcOn) t += ", multicast " + String(apMcLic);
  return t;
}
void handleApWez() {
  if (server.method() == HTTP_GET) {
    String j = "["; bool p = false;
    for (int i = 0; i < apFn; i++) { ApWez* w = apZnajdz(apF[i].mac); bool wid = w && millis() - w->widz < 60000;
      j += String(p ? "," : "") + "{\"mac\":\"" + macApText(apF[i].mac) + "\",\"port\":" + apF[i].port + ",\"ip\":\"" + (wid && w->ip.isSet() ? w->ip.toString() : "") +
           "\",\"w\":" + (wid ? 1 : 0) + ",\"on\":\"" + (apF[i].doMs ? brTxtCzas((apF[i].doMs - millis()) / 1000) : String("")) + "\",\"m\":1}"; p = true; }
    for (int i = 0; i < apLn; i++) { if (apPrzyp(apL[i].mac) || apL[i].wezel != 1 || millis() - apL[i].widz > 60000) continue;
      j += String(p ? "," : "") + "{\"mac\":\"" + macApText(apL[i].mac) + "\",\"port\":0,\"ip\":\"" + apL[i].ip.toString() + "\",\"w\":1,\"on\":\"\",\"m\":1}"; p = true; }
    server.send(200, "application/json", j + "]"); return;
  }
  uint8_t m[6]; if (!macZ(server.arg("mac"), m)) { server.send(400, "text/plain", "Zly adres MAC"); return; }
  String ak = server.arg("akcja"); ApFwd* f = apPrzyp(m);
  if (ak == "przypisz") {
    if (f) { server.send(200, "text/plain", "Wezel juz ma port " + String(f->port)); return; }
    if (apFn >= 4) { server.send(400, "text/plain", "Za duzo przypisanych wezlow (max 4)"); return; }
    uint16_t port = 4404; for (bool zaj = true; zaj; ) { zaj = false; for (int i = 0; i < apFn; i++) if (apF[i].port == port) { zaj = true; port++; } }
    ApFwd& n = apF[apFn++]; memcpy(n.mac, m, 6); n.port = port; n.doMs = 0; n.srv = nullptr; n.akt = false;
    apZapiszPrzyp(); logf("[AUDYT] %s %s PRZYPISANO WEZEL %s -> port %u\n", klientIp().c_str(), audKto.c_str(), macApText(m).c_str(), port);
    server.send(200, "text/plain", "Wezel " + macApText(m) + " przypisany do portu " + String(port)); return;
  }
  if (!f) { server.send(400, "text/plain", "Wezel nie jest przypisany"); return; }
  if (ak == "usun") {
    uint16_t port = f->port; if (f->srv) { f->srv->stop(); delete f->srv; } f->a.stop(); f->b.stop();
    for (auto& q : apM) if (q.akt && q.kto == "wezel " + String(port)) { q.a.stop(); q.b->stop(); q.akt = false; }   // MQTT tego wezla tez
    *f = apF[--apFn]; apZapiszPrzyp();
    logf("[AUDYT] %s %s USUNIETO PRZYPISANIE %s (port %u)\n", klientIp().c_str(), audKto.c_str(), macApText(m).c_str(), port);
    server.send(200, "text/plain", "Przypisanie usuniete, port " + String(port) + " wolny"); return;
  }
  if (ak == "czas") {
    uint32_t sek; if (!brCzas(server.arg("czas"), sek)) { server.send(400, "text/plain", "Czas: np. 30m, 2h, 1d (max 7d) albo 0"); return; }
    f->doMs = sek ? (millis() + sek * 1000UL) | 1 : 0;
    logf("[AUDYT] %s %s PORT %u %s\n", klientIp().c_str(), audKto.c_str(), f->port, sek ? ("WLACZONY na " + brTxtCzas(sek)).c_str() : "WYLACZONY");
    server.send(200, "text/plain", sek ? "Port " + String(f->port) + " otwarty na " + brTxtCzas(sek) + " (tylko siec lokalna)" : "Port " + String(f->port) + " zamkniety"); return;
  }
  server.send(400, "text/plain", "Nieznana akcja");
}
void loop() {
  cfgZRdzenia1Usluga();                                // od 0.97.q: zmiany ustawien zlecone przez rdzen 1
  setupKoniec = true;
  petlaTik(0);
  zasobyService();
  usbBootFixService();
  vsysService();
  naprawaService();                                    // od 1.02.a: autonaprawa (obserwacja)
  wspService();                                        // od 1.03.a: wspolny bufor, zapis kopii ustawien
  { uint32_t beat = core1Beat; c1Cisza = (int32_t)(millis() - beat) >= 7000; if (!c1Cisza) rp2040.wdt_reset(); }   // jedyne karmienie w petli: rdzen 1 zyje (7 s na ratunek + 8 s watchdoga = restart Pico ok. 15 s od zawieszenia)
  core1Check();                                       // na poczatku obiegu - ratunek rdzenia 1 przed uslugami
  if (wifiState != 1) {
    if (!staActive) dnsServer.processNextRequest();
  }
  crumb0(C0_STRONA); if (wifiState != 1 || ethUp()) server.handleClient();   // strona przez Wi-Fi i/lub Ethernet
  crumb0(C0_BRIDGE); bridgeService();
  crumb0(C0_APWEZ); apWezService(); crumb0(C0_USBPOWROT);
  wezelOkService();
  usbPowrotService();
  crumb0(C0_LORA); loraCmdService(); crumb0(C0_INNE);
  if (upActive && millis() - upLastMs > 180000) {          // przerwany odbior: zwolnij Pico po 3 min ciszy (skrypt ponawia kawalek po <= 40 s, np. przez wolny VPN)
    upActive = false; if (upFile) upFile.close(); fsP(upPath).remove(upPath);
    strcpy(fwMsg, "odbior przerwany");
    logf("[AUDYT] %s ODBIOR PRZERWANY - 3 min bez fragmentu, niepelny plik usuniety\n", upIp.c_str());
  }
  { static uint8_t prevFw = 0; uint8_t f = fwState;          // wynik operacji na firmware do dziennika
    if (prevFw == 1 && f != 1) pklZmiana();                    // od 0.97.b: po wgrywaniu lista pakietow od nowa (wgrany / pewny / wznowienie po restarcie)
    if (prevFw == 1 && f != 1) logf("[AUDYT] %s %s %s - %s\n", opKto[0] ? opKto : "?", f == 2 ? "OK" : "BLAD", "operacja na wezle", fwMsg);
    if (prevFw == 1 && f == 2 && strstr(fwMsg, "POMYSLNIE") &&             // od 1.07.c: udane wgranie przez mechanizm Pico = naprawione
        (!strncmp(opKto, "straznik wersji", 15) || !strncmp(opKto, "autonaprawa", 11) || !strncmp(opKto, "tryb awaryjny", 13)))
      naprawaZapis(0, String(!strncmp(opKto, "straznik wersji", 15) ? "straznik wersji" : !strncmp(opKto, "autonaprawa", 11) ? "autonaprawa" : "tryb awaryjny") +
                   ": wgranie z pakietu zakonczone, wezel znow pracuje - naprawione");
    prevFw = f; }
  crumb0(C0_SIEC); netService();
  wifiService();
  ethService();
  ethStraz();                                         // od 0.97.s
  ethZapasService();
  crumb0(C0_POWMAN); checkBootselReset();
  if (FUNKCJA_POWMAN) pmService();
  crumb0(C0_PRACA);
  ledService();
  crumb0(C0_LOGFLASH); logFlashService();
  if (FUNKCJA_MODBUS) { crumb0(C0_MODBUS); modbusService(); }
  if (FUNKCJA_TERMOSTAT) { crumb0(C0_PLYTKA); termService(); }
  plytkaService();
  crumb0(C0_MAIL); mailService();
  crumb0(C0_MQTT); mqttService(); ruchService(); mdnsService(); crumb0(C0_INNE);
  crumb0(C0_SIEC); internetService(); crumb0(C0_INNE);
  if ((watchdog_hw->scratch[5] & 0xFFFFu) && millis() > 180000UL) watchdog_hw->scratch[5] = 0xB0070000u;   // 3 min stabilnie: licznik restartow od zera
  if (picoRebootAt && (int32_t)(millis() - picoRebootAt) > 0) {   // od 0.86: znacznik "restart w toku" PRZED zapisem logow
    watchdog_hw->scratch[2] = PLANNED_WIP; rp2040.wdt_reset();
    crumb0(C0_LOGFLASH); flushLogToFlash("restart Pico", true); rp2040.wdt_reset(); sesjeZapiszRestart(); plannedReboot(); }
  syslogService();                                     // od 1.02.l
  { static uint32_t tZd = 0;                          // zdarzenia na flash najpozniej po 10 s (nie tylko co godzine) - nie gina przy naglym restarcie
    if (fsReady && plogTotal != plogSaved && millis() - tZd > 10000 && fwState != 1 && !upActive && !flashCzeka()) { tZd = millis(); crumb0(C0_ZDARZ); zdFlushPub(); } }
  crumb0(C0_PRACA);
}

// =========================================================================
// RDZEŃ 1: host USB, logi, sekwencje, test bootloadera, flashowanie
// =========================================================================
void setup1() {
  strazC1On = false;                                  // od 0.93: po restarcie rdzenia 1 jego przerwania od nowa - straznik wlaczany w loop1
  if (c1Restart) {                                    // twardy restart rdzenia 1 przez rdzen 0 (core1Check)
    c1Restart = false; usbRatunek = false; core1Beat = millis();
    if (logMtx.owner == lock_get_caller_owner_id()) mutex_exit(&logMtx);   // stary rdzen 1 mogl zostac z zablokowanym logiem
    irq_set_enabled(USBCTRL_IRQ, false);
    tuh_deinit(0);
    usbSpinZwolnij();
    cdcIdx = 0xFF; heltecMounted = false; seq = nullptr; xferBusy = false;
    reset_block(RESETS_RESET_USBCTRL_BITS); delayMicroseconds(50); unreset_block_wait(RESETS_RESET_USBCTRL_BITS);
    c1StartMs = millis() | 1;
    if (cfg.rstPin >= 0) {                             // wezel zostal w stanie, w ktorym start hosta USB wiesza rdzen 1 - twardy reset wezla
      logf("[PICO] #P065 %d|%d\n", cfg.rstPin, cfg.rstSek);
      rstWezlaMs = millis() | 1;
      digitalWrite(cfg.rstPin, cfg.rstHigh ? HIGH : LOW);
      for (uint32_t t0 = millis(); millis() - t0 < (uint32_t)cfg.rstSek * 1000UL; ) { core1Beat = millis(); delay(10); }
      digitalWrite(cfg.rstPin, cfg.rstHigh ? LOW : HIGH);
    } else logText("[PICO] #P066\n");
    for (uint32_t t0 = millis(); millis() - t0 < 8000; ) { core1Beat = millis(); delay(10); }   // start hosta w trakcie startu wezla wieszal rdzen 1
    crumb(CR_USB_INIT);
  }
  usbSpinStart();
  USBHost.begin(0);
  usbSpinKoniec();
  crumb(CR_IDLE);
  SerialHost.begin(115200);
}

// Pelny reset wezla: RTS, 5 s na start, restart hosta USB i czekanie na logi (sprawdzone recznie: sam RTS
// nie zawsze wystarcza - wezel po restarcie trzeba "podlaczyc" od nowa po stronie USB)
void resetNodeFull() {
  if (cdcIdx == 0xFF) { logText("\n[PICO] Brak ESP32-S3 - reset pominiety\n"); return; }
  if (usbProg(usbLastVid, usbLastPid)) {               // od 1.03.b: port programowy nie ma resetu RTS, a restart hosta USB go gubi
    logText("\n[PICO] #P067\n");
    return;
  }
  logText("\n[PICO] Reset wezla (RTS) + restart hosta USB po 5 s\n");
  rstWezlaMs = millis() | 1;
  runSeqBlocking(SEQ_RESET, 2);
  apiPump(2000);                                     // + 3 s w waitNodeBoot = ok. 5 s na start wezla
  waitNodeBoot();
  zasPauza = millis();                               // start wezla zalewa USB logami - dlugie obiegi rdzenia 1 to nie przeciazenie
}

// ---- Straznik wezla: BRAK_ODPOWIEDZI ----
// Cisza na USB przez cfg.brakOdp minut -> pytanie przez API (wezel po uzyciu API do 15 min nie wysyla logow).
// Brak odpowiedzi -> restart hosta USB -> reset RTS -> impuls na pinie resetu (max 3 na dobe).
static uint32_t rstPulseAt[3] = { 0, 0, 0 };
void rstPinIdle() {
  if (cfg.rstPin < 0) return;
  digitalWrite(cfg.rstPin, cfg.rstHigh ? LOW : HIGH);
  pinMode(cfg.rstPin, OUTPUT);
  digitalWrite(cfg.rstPin, cfg.rstHigh ? LOW : HIGH);
}
void rstPulse() {
  if (cfg.rstPin < 0) { logText("[PICO] Pin resetu wylaczony (-1) - impuls pominiety\n"); return; }
  logf("\n[PICO] Impuls resetu wezla: GP%d w stanie %s przez %d s\n", cfg.rstPin, cfg.rstHigh ? "wysokim" : "niskim", cfg.rstSek);
  logNodeNum = 0; nodeBootSeen = false; rstWezlaMs = millis() | 1;
  digitalWrite(cfg.rstPin, cfg.rstHigh ? HIGH : LOW);
  uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)cfg.rstSek * 1000UL) apiPump(100);
  digitalWrite(cfg.rstPin, cfg.rstHigh ? LOW : HIGH);
  logf("[PICO] Impuls resetu zakonczony (GP%d nieaktywny)\n", cfg.rstPin);
}
// Krotkie zapytanie API: czy wezel zyje (odpowiada my_info), potem rozlaczenie
bool apiProbe() {
  if (cdcIdx == 0xFF) return false;
  uint32_t apiPrzedP = lastApiUse;                     // od 1.06.d: jak w apiConnect
  lastApiUse = millis();
  apiNodeNum = 0; apiConfigDone = false; apiFrames = 0;
  apiMode = true;
  bool ok = false;
  for (int i = 0; i < 2 && !ok; i++) {
    if (!usbWriteAll(API_WANTCFG, sizeof(API_WANTCFG))) break;
    uint32_t t0 = millis();
    while (millis() - t0 < 6000 && !apiNodeNum) apiPump(50);
    ok = apiNodeNum != 0;
  }
  if (ok) { uint32_t t0 = millis(); while (millis() - t0 < 15000 && !apiConfigDone) apiPump(50); }
  usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300);
  apiMode = false;
  if (!ok) lastApiUse = apiPrzedP;
  return ok;
}
// Czy wezel zyje po kroku odzyskiwania: nowe dane z USB albo odpowiedz na API
bool nodeAliveAfter(uint32_t since, uint32_t waitMs) {
  uint32_t t0 = millis();
  while (millis() - t0 < waitMs) {
    uint32_t r = lastRxMs;
    if (cdcIdx != 0xFF && r && (int32_t)(r - since) > 0) return true;
    apiPump(200);
  }
  return apiProbe();
}
static uint32_t nwLastCheck = 0;                        // od 1.06.b: wspolne z odliczaniem (naprOdliczTxt)
void nodeWatchService() {
  uint32_t& lastCheck = nwLastCheck;
  if (!cfg.brakOdp || fwState == 1 || seq || millis() < 180000) return;
  if (otaMs && millis() - otaMs < 960000UL) return;   // od 1.02.l: wezel w OTA Loaderze - straznik czeka; od 1.07.c 16 min: straznik wersji (15 min)
                                                       // musi zdazyc pierwszy (test 23.12 xiao: oba ruszyly w tej samej sekundzie)
  if (swRatMs) return;                                 // od 1.06.f: zawieszone OTA prowadzi straznik wersji - restart USB/RTS/impuls tylko restartuje loader
                                                       // (test 22.12: na xiao restart hosta USB przy loaderze BLE skonczyl sie HardFault w IRQ USB i watchdogiem)
  uint32_t now = millis(), lim = (uint32_t)cfg.brakOdp * 60000UL, rx = lastRxMs, api = lastApiUse;
  // po uzyciu API wezel do 15 min nie wysyla logow - inaczej sprawdzanie co kilka minut samo podtrzymywaloby cisze
  uint32_t apiQuiet = lim > 1200000UL ? lim : 1200000UL;
  if (now - rx < lim || now - lastCheck < lim || (api && now - api < apiQuiet)) return;
  lastCheck = now;
  uint32_t cisza = rx ? (now - rx) / 60000UL : now / 60000UL;
  if (heltecMounted && apiProbe()) {
    logf("[PICO] Straznik: %lu min bez logow, wezel odpowiada na API - wszystko w porzadku\n", (unsigned long)cisza);
    lastCheck = millis(); return;
  }
  if (swRatMs) return;                                 // od 1.07.c: w trakcie pytania API straznik wersji mogl przejac naprawe
  if (!nodeRecover(cisza, "").length()) logf("[PICO] Straznik: wezel nadal nie odpowiada - kolejna proba za %d min\n", cfg.brakOdp);
  lastCheck = millis();
}
// Odzyskiwanie wezla: restart USB -> RTS -> impuls na pinie (bez USB przy pustej linii). Zwraca co pomoglo ("" = nic).
String nodeRecover(uint32_t cisza, const char* pref) {
  if (cfg.ochr == 3 || awTrwa()) return "";             // od 1.02.k: autonaprawa wylaczona - bez wpisow i dzialan; od 1.03.a: tryb awaryjny
  if (cfg.ochr == 0) {                                  // od 1.02.d: poziom ochrony MIN - tylko zapis, wezla nie ruszamy
    naprawaZapis(2, "straznik wezla: cisza " + String(cisza) + " min - zrobilbym: restart USB, RTS, impuls [poziom MIN - tylko zapis]");
    return "";
  }
  logf("\n[PICO] Straznik: wezel nie odpowiada od %lu min%s - odzyskiwanie\n", (unsigned long)cisza,
       cdcIdx == 0xFF ? " (nie widac go na USB)" : "");
  String pomoglo;
  uint32_t t = millis();
  // od 1.07.c: gdy w trakcie serii naprawe przejmie straznik wersji (zawieszone OTA) - przerwij bez "nie pomoglo" i bez "zrobilbym"
  auto ustap = [&]() -> bool { if (!swRatMs) return false;
    logText("[PICO] Straznik ciszy wstrzymany - naprawe prowadzi straznik wersji (zawieszone OTA)\n"); return true; };
  if (ustap()) return "-";
  if (usbDevicePresent()) {
    logText("[PICO] Straznik krok 1/3: restart hosta USB\n");
    if (restartUsbHost() && nodeAliveAfter(t, 60000)) pomoglo = "restart USB";
  } else logText("[PICO] Straznik: brak urzadzenia na linii USB (wezel bez zasilania?) - kroki 1-2 pominiete\n");
  if (!pomoglo.length() && ustap()) return "-";
  if (!pomoglo.length() && cdcIdx != 0xFF) {
    logText("[PICO] Straznik krok 2/3: reset wezla RTS\n");
    t = millis(); resetNodeFull();
    if (nodeAliveAfter(t, 90000)) pomoglo = "reset RTS";
  }
  if (!pomoglo.length() && ustap()) return "-";
  if (!pomoglo.length()) {
    int wolny = -1, uzyte = 0;
    for (int i = 0; i < 3; i++) { if (rstPulseAt[i] && millis() - rstPulseAt[i] < 86400000UL) uzyte++; else if (wolny < 0) wolny = i; }
    if (cfg.rstPin < 0) logText("[PICO] Straznik krok 3/3: pin resetu wylaczony - pomijam\n");
    else if (wolny < 0) logf("[PICO] Straznik krok 3/3: wykorzystany limit %d impulsow resetu na dobe - pomijam\n", uzyte);
    else {
      logText("[PICO] Straznik krok 3/3: impuls na pinie resetu\n");
      rstPulseAt[wolny] = millis();
      t = millis(); rstPulse(); waitNodeBoot();
      if (nodeAliveAfter(t, 120000)) pomoglo = String("impuls GP") + cfg.rstPin;
    }
  }
  if (pomoglo.length()) naprawaZapis(0, "straznik wezla: cisza " + String(cisza) + " min - pomogl " + pomoglo);
  else { naprawaZapis(1, "straznik wezla: cisza " + String(cisza) + " min - restart USB, RTS i impuls nie pomogly"); naprStrazNic++; }
  if (pomoglo.length()) {
    logf("[PICO] Straznik: wezel znow odpowiada - pomogl %s\n", pomoglo.c_str());
    queueLora(String("PICO: ") + pref + "wezel nie odpowiadal " + cisza + " min - pomogl " + pomoglo, 60000);
  }
  return pomoglo;
}


// Od 1.06.b: przyblizone odliczanie do krokow straznika ciszy (wiersz Naprawy, kafelek Ochrona). Te same stale co nodeWatchService
// i nodeRecover; "najpozniej" zaklada, ze zaden wczesniejszy krok nie pomoze. Oznaki zycia wezla - pusto (odliczanie od nowa).
String naprOdliczTxt(bool krotko) {
  if (cfg.ochr == 3 || fwState == 1 || seq || !heltecMounted || awTrwa() || nTr.etap) return "";
  uint32_t now = millis(), rx = lastRxMs;
  if (rx && now - rx < 180000UL) return "";
  if (swRatMs && cfg.strazWer && (cfg.ochr == 1 || cfg.ochr == 2)) {   // od 1.06.d: przywrocenie programu po zawieszonym OTA - krok rozstrzygajacy
    uint32_t d = now - swRatMs, z = d < 1800000UL ? 1800000UL - d : 0; String m = String((z + 59999UL) / 60000UL);
    return krotko ? "program z pakietu za ~" + m + " min" : "straznik wersji: przywroci program z pakietu za ~" + m + " min (wezel milczy po OTA)";
  }
  if (!cfg.brakOdp) return krotko ? String("naprawa ciszy: wylaczona (0 min)") : String("straznik ciszy wylaczony (0 min) - milczacego wezla Pico samo nie zrestartuje");
  if (cfg.ochr == 0) return krotko ? String("") : String("poziom MIN - przy ciszy tylko zapis");
  uint32_t lim = (uint32_t)cfg.brakOdp * 60000UL, apiQ = lim > 1200000UL ? lim : 1200000UL;
  auto zost = [&](uint32_t od, uint32_t ile) -> uint32_t { uint32_t d = now - od; return d < ile ? ile - d : 0; };
  uint32_t r = zost(rx, lim);
  auto wiecej = [&](uint32_t x) { if (x > r) r = x; };
  if (nwLastCheck) wiecej(zost(nwLastCheck, lim));
  if (lastApiUse) wiecej(zost(lastApiUse, apiQ));
  if (now < 180000UL) wiecej((uint32_t)(180000UL - now));
  if (otaMs) wiecej(zost(otaMs, 960000UL));
  int wolny = 0; for (int i = 0; i < 3; i++) if (!rstPulseAt[i] || now - rstPulseAt[i] >= 86400000UL) wolny++;
  bool imp = cfg.rstPin >= 0 && wolny;
  uint32_t koniec = r + 30000UL + 60000UL + 95000UL + (imp ? (uint32_t)cfg.rstSek * 1000UL + 150000UL : 0);
  auto min_ = [](uint32_t ms) { return String((ms + 59999UL) / 60000UL); };
  String ost = imp ? "impuls zasilania" : "reset RTS";
  if (krotko) return "naprawa najpozniej za ~" + min_(koniec) + " min";
  return String("zrobi: ") + (r < 30000UL ? String("sprawdzenie API i restart USB za chwile") : "sprawdzenie API i restart USB za ~" + min_(r) + " min") +
         ", najpozniej " + ost + " za ~" + min_(koniec) + " min (jesli nic wczesniej nie pomoze; potem tryb awaryjny, gdy zobaczy start bez programu)";
}

void pmNodeCheck() {
  uint32_t rx = lastRxMs;
  if (cdcIdx != 0xFF && rx && millis() - rx < 300000UL) { logText("[POWMAN] Wezel aktywny (dane z USB)\n"); return; }
  uint32_t ago = apiAgoSec();
  if (heltecMounted && ago < 1200) {                 // kazde sprawdzenie API przedluza wezlowi tryb API (cisza w logach)
    logf("[POWMAN] Wezel na USB, kontakt API %lu min temu - bez sprawdzania (nie przedluzam trybu API)\n", (unsigned long)(ago / 60));
    return;
  }
  if (heltecMounted && apiProbe()) { logText("[POWMAN] Wezel odpowiada na API\n"); return; }
  if (!nodeRecover(rx ? (millis() - rx) / 60000UL : millis() / 60000UL, "(POWMAN) ").length())
    logText("[POWMAN] Wezel nadal nie odpowiada - zasypiam, sprobuje przy nastepnej pobudce\n");
}

void loop1() {
  if (!strazC1On && strazGotowe) { strazC1On = true; strazStart1(); }   // od 0.93: straznik rdzenia 1
  petlaTik(1);
  core1Beat = millis(); c1Obr++;
  if (pmPark) pmCore1Park();
  if (pmCheckReq) { pmCheckReq = false; pmNodeCheck(); pmCheckDone = true; }
  if (usbRatunek) {                                   // rdzen 0 zresetowal kontroler USB (rdzen 1 stal) - host USB od nowa
    usbRatunek = false;
    irq_set_enabled(USBCTRL_IRQ, false);
    seq = nullptr; xferBusy = false;
    logText("[PICO] #P068\n");
    c1StartMs = 0;                                     // ta odbudowa jest konieczna (kontroler wyzerowany)
    restartUsbHost(true);
    return;
  }
  crumb(CR_USB_TASK);
  USBHost.task();
  crumb(CR_IDLE);
  uint8_t uev = usbEvFlag;
  if (uev) {
    usbEvFlag = 0;
    if (uev & 8) logText("\n[PICO] USB: urzadzenie odlaczone\n");
    if (uev & 2) {
      logText("\n[PICO] ESP32-S3 odlaczony\n");
      if (millis() > 90000UL && fwState != 1 && !(rstWezlaMs && millis() - rstWezlaMs < 30000UL) && !(usbRestMs && millis() - usbRestMs < 30000UL)) {   // od 1.02.f
        naprZnikT[naprZnikI % 3] = millis() | 1; naprZnikI++;
        if (usbProg(usbLastVid, usbLastPid)) awTik(); }   // od 1.03.a: port programowy - znikniecie = obrot petli (ESP-ROM nie widac)
    }
    if (uev & 4) logf("\n[PICO] USB: urzadzenie VID=%04X PID=%04X\n", usbLastVid, usbLastPid);
    if ((uev & 4) && usbProg(usbLastVid, usbLastPid)) { static uint32_t pu = 0;   // od 1.02.y
      if (!pu || millis() - pu > 600000UL) { pu = millis() | 1;
        logText("[PICO] Wezel z programowym portem USB (firmware z TinyUSB, nie sprzetowy port ESP32-S3 303A) - port otwierany jak w terminalu (DTR=1) - logi i API; wgrywanie z Pico przelacza go 1200 bd / sekwencja Arduino; bez restartow hosta i resetu RTS; gdy firmware nie dziala: BOOT + zasilanie\n"); } }
    if (uev & 1) logText("\n[PICO] ESP32-S3 podlaczony (CDC)\n");
    if (uev & 32) logText("[PICO] #P069\n");
  }

  crumb(CR_IDLE);

  // Po starcie Pico (zwlaszcza po aktualizacji programu) wezel z zasilaniem bywa uspiony na USB i sie nie zglasza -
  // restart hosta USB po 6, 15 i 30 s, dopoki wezel sie nie pojawi
  static uint8_t bootUsbTries = 0;
  if (usbHostReq) { bool f = usbHostReq == 2; usbHostReq = 0; restartUsbHost(f); }   // prosba rdzenia 0 (wezel niewidoczny); wymuszony tylko pojedynczo
  static const uint32_t BOOT_USB_AT[3] = { 6000, 15000, 30000 };
  static uint32_t presentSince = 0;
  if (usbDevicePresent()) { if (!presentSince) presentSince = millis(); } else presentSince = 0;
  if (bootUsbTries < 3 && !heltecMounted && fwState != 1 && millis() > BOOT_USB_AT[bootUsbTries] &&
      presentSince && millis() - presentSince > 3000) {
    bootUsbTries++;
    logf("[PICO] Wezel nie widoczny na USB po starcie - restart hosta USB (%u/3)\n", bootUsbTries);
    restartUsbHost();
  } else if (bootUsbTries < 3 && heltecMounted) bootUsbTries = 3;   // wezel jest - koniec sprawdzania
  static bool pustaZgloszona = false;
  if (!pustaZgloszona && !heltecMounted && !presentSince && millis() > 6000) {
    pustaZgloszona = true;
    logText("[PICO] Brak urzadzenia na linii USB - czekam na wezel (bez restartow hosta)\n");
  }

  // Po aktualizacji programu Pico: reset wezla (jak przycisk "Reset ESP32-S3"), potem host USB restartuje sie sam
  if (resetNodeAfterUpdate && awTrwa()) resetNodeAfterUpdate = false;   // od 1.03.a
  if (resetNodeAfterUpdate && heltecMounted && usbProg(usbLastVid, usbLastPid)) {   // od 1.03.b: port programowy - bez resetu RTS
    resetNodeAfterUpdate = false; nodeRstUsun = true;
    logText("[PICO] #P070\n");
  }
  if (resetNodeAfterUpdate && heltecMounted && !seq && fwState != 1 && millis() > 8000) {
    resetNodeAfterUpdate = false;
    logText("[PICO] Po aktualizacji Pico: reset wezla (RTS), zeby wystartowal od nowa z logami\n");
    rstPlanMs = millis() | 1;                          // od 1.00.d: powod maila "zlecony przez Pico"
    resetNodeFull();
    nodeRstUsun = true;                                // plik usuwany po starcie wezla (zapis na flash wstrzymuje odbior USB)
  }
  if (nodeRstUsun && !flashCzeka()) { nodeRstUsun = false; if (LittleFS.exists(NODE_RST_PATH)) LittleFS.remove(NODE_RST_PATH); }

  if (!wezelStartuje()) { logApiService(); apiStalaService(); }   // wlasna sesja API dopiero po starcie wezla

  // Po restarcie samego Pico wezel bywa w trybie API sprzed restartu i nie wysyla logow tekstowych (do 15 min).
  // Raz po starcie: 20 s ciszy -> polaczenie API i "disconnect" (wezel wraca do logow); dalej cisza -> reset RTS.
  static uint8_t logFix = 0; static uint32_t logFixT = 0, logFixB = 0;
  if (logFix < 3 && heltecMounted && fwState != 1 && !seq && !brActive && !awTrwa() && usbProg(usbLastVid, usbLastPid)) {   // od 1.03.b
    if (!logFixT) { logFixT = millis(); logFixB = nodeLines; }
    else if (logFix == 0 && millis() - logFixT > 20000) {   // od 1.03.c: cisza - ponowne otwarcie portu (DTR=1)
      if (nodeLines == logFixB) { logText("[PICO] #P071\n"); setLinesBlocking(0x01); logFix = 1; } else logFix = 3;
    }
    else if (millis() - logFixT > 60000) {
      if (nodeLines == logFixB)
        logf("[PICO] Wezel na firmware bez konsoli na USB (port programowy %04X:%04X, mimo otwarcia portu): logi i komendy przez USB niedostepne, wgrywanie z Pico dziala "
             "(1200 bd). Firmware z logami na USB: Update z pakietu. Pico nie restartuje hosta USB ani wezla z powodu ciszy\n", usbLastVid, usbLastPid);
      logFix = 3;
    }
  }
  if (logFix < 3 && heltecMounted && fwState != 1 && !seq && !resetNodeAfterUpdate && !brActive && !awTrwa() && !usbProg(usbLastVid, usbLastPid)) {   // po aktualizacji: reset wyzej
    if (!logFixT) { logFixT = millis(); logFixB = nodeLines; }
    else if (millis() - logFixT > 30000) {
      bool cisza = nodeLines == logFixB;                // ani jednej linii logu przez 30 s
      if (logFix == 0) {
        if (cisza && (pmWoke || pmOn)) {
          // POWMAN: bez polaczenia API i bez resetu. Kazdy kontakt API (tez "disconnect") odnawia na wezle
          // 15-minutowy tryb API, wiec logi nigdy by nie wrocily. Bez kontaktu wroca same.
          logText("[POWMAN] Wezel bez logow tekstowych (po komendzie/odpowiedzi LoRa przelaczyl port w tryb API do restartu) - "
                  "bez resetu wezla. Aby logi plynely: w aplikacji Meshtastic Konfiguracja > Security > Debug log (security.debug_log_api_enabled = true), "
                  "teraz: przycisk Reset wezla\n");
          logFix = 3;
        } else if (cisza) {
          logText("[PICO] #P072\n");
          if (apiConnect()) { usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); }
          apiMode = false;
          logFix = 1; logFixT = millis(); logFixB = nodeLines;
        } else logFix = 3;
      } else if (logFix == 1) {
        if (cisza && !sondaDtr()) { logText("[PICO] Wezel dalej bez logow - reset wezla (RTS)\n"); resetNodeFull(); }
        else logText("[PICO] Logi wezla wrocily\n");
        logFix = 3;
      }
    }
  }

  // Pico zrestartowalo sie w trakcie wysylania konfiguracji po flashowaniu - jedna proba wznowienia
  static bool pendingChecked = false;
  if (!pendingChecked && fsReady && setupKoniec && millis() > 3000) {
    pendingChecked = true;
    if (etapStart) {
      int etap = etapStart, proba = etapStartProba + 1;
      strncpy(opTime, etapStartCzas, sizeof(opTime) - 1);
      int maks = 3;                                     // "do 3 razy sztuka" - zapis obrazow i konfiguracja
      if (!etapPkgOk || proba > maks || (etap != 1 && etap != 2)) {
        LittleFS.remove(ETAP_PATH);
        logf("[PICO] Przerwane flashowanie (etap %d) - nie ponawiam (%s)\n", etap, etapPkgOk ? "limit prob" : "brak pakietu");
        queueLoraReport(etap == 1 ? String("PICO: BLAD - wgrywanie wezla przerwane restartem Pico, ponowienia nieudane. Wezel moze byc bez programu!")
                                  : String("PICO: BLAD - konfiguracja przerwana restartem Pico, ponowienia nieudane. Wyslij konfiguracje ponownie"), LORA_REPORT_CFG_MS);
      } else {
        etapProba = proba;
        flTylkoOta = false; flTylkoApp = strchr(etapStartTryb, 'a') != nullptr; flBezCfg = strchr(etapStartTryb, 'b') != nullptr;   // ten sam tryb co przed restartem
        opKtoUstaw("wznowienie po restarcie Pico");
        logf("[PICO] Wznawiam przerwane flashowanie po restarcie Pico: %s, proba %d/%d\n", etap == 1 ? "zapis obrazow" : "konfiguracja", proba, maks);
        etapZapisz(etap, proba);                        // licznik prob zapisany PRZED ponowieniem (kolejny restart = kolejna proba)
        fwState = 1; fwSet(0, "Wznowienie: czekam na wezel");
        uint32_t t0 = millis();
        lastRxMs = 0;
        if (etap == 1) {                                 // wezel po kasowaniu moze byc tylko w bootloaderze - wystarczy, ze jest na USB
          while (millis() - t0 < 60000 && cdcIdx == 0xFF) apiPump(100);
          if (!flashPackage()) queueLoraReport(String("PICO: BLAD ponowionego wgrywania wezla - ") + fwMsg, LORA_REPORT_CFG_MS);
        } else {
          while (millis() - t0 < 60000 && !(cdcIdx != 0xFF && millis() - lastRxMs < 3000)) apiPump(100);
          fwSet(1, "Wznowienie: czekam %lu s na pelny start wezla", (unsigned long)(CFG_BOOT_WAIT_MS / 1000));
          apiPump(CFG_BOOT_WAIT_MS);
          bool ok = configFromPackage();
          LittleFS.remove(ETAP_PATH);
          queueLoraReport(ok ? String("PICO: konfiguracja wznowiona po restarcie Pico - OK") : String("PICO: BLAD konfiguracji po wznowieniu - ") + fwMsg, LORA_REPORT_CFG_MS);
        }
        etapProba = 0;
      }
    }
  }

  uint8_t cmd = reqCmd;
  // od 0.97.g: przed flashowaniem najpierw odpowiedz LoRa ("... uruchomione") - inaczej czekala w kolejce do konca wgrywania
  { static uint32_t czekLora = 0;
    bool doWyslania = false;
    if ((cmd == 6 || cmd == 7) && cdcIdx != 0xFF && fwPct == 0) {
      mutex_enter_blocking(&loraQMtx);
      for (int i = 0; i < loraQn; i++) if ((int32_t)(millis() - loraQ[i].at) >= 0) doWyslania = true;
      mutex_exit(&loraQMtx);
    }
    if (doWyslania) {
      if (!czekLora) czekLora = millis() | 1;
      if (millis() - czekLora < 15000) { loraQPrzedFlash = true; loraQService(); loraQPrzedFlash = false; cmd = 0; }
    }
    if (cmd) czekLora = 0;
  }
  // od 1.02.z: wezel stoi w "waiting for download" (flaga po 1200 bd albo przycisk BOOT) - raz na 10 min: SYNC, skasowanie flagi, RTS
  { static uint32_t dlProbaMs = 0;
    if (!cmd && wezDlMs && fwState != 1 && !awTrwa() && dlProbaMs && millis() - dlProbaMs < 600000UL && millis() - wezDlMs > 60000UL) { awZglos = 2; wezDlMs = 0; }   // od 1.03.a: wraca mimo skasowania flagi
    if (!cmd && wezDlMs && fwState != 1 && !awTrwa() && cdcIdx != 0xFF && millis() - wezDlMs > 5000 && (!dlProbaMs || millis() - dlProbaMs > 600000UL)) {
      dlProbaMs = millis() | 1; wezDlMs = 0; seq = nullptr;
      logText("\n[PICO] Wezel stoi w trybie programowania (waiting for download) - kasuje flage startu do bootloadera i restartuje (gdy trzymany BOOT - wroci tu)\n");
      if (espEnterAndSync()) espZwolnijStartProg();
      rstWezlaMs = millis() | 1;
      runSeqBlocking(SEQ_RESET, 2);
    } }
  if (cmd) {
    reqCmd = 0;
    if      (cmd == 1) resetNodeFull();
    else if (cmd == 2) { if (cdcIdx != 0xFF && usbProg(usbLastVid, usbLastPid)) { seq = nullptr; progUsbDoRom(8); } else if (usbMostek(usbLastVid)) startSeq(SEQ_KLAS, 3, "bootloader DTR/RTS (mostek)"); else startSeq(SEQ_BOOT, 5, "bootloader DTR/RTS"); }   // od 1.02.y: programowy USB
    else if (cmd == 4) restartUsbHost(true);           // przycisk na stronie: restart nawet przy pustej linii
    else if (cmd == 5) { seq = nullptr; bootloaderTest(); }
    else if (cmd == 6) { seq = nullptr; flashPackage(); }
    else if (cmd == 7) { seq = nullptr; configFromPackage(); }
    else if (cmd == 8) rstPulse();
    else if (cmd == 9) awPinWyslij();                  // od 1.03.a: tryb awaryjny - staly PIN BT
    else if (cmd == 10) sondaCisza();
    else if (cmd == 11) { seq = nullptr; nvsKasujTeraz(); }
    else if (cmd == 12) kopiaPrzywrocC1();              // od 1.04.e   // od 1.03.e                  // od 1.03.d: prosba rdzenia 0 przed restartem hosta
  }

  runSeq();
  crumb(CR_USB_READ);
  readHeltec();
  crumb(CR_USB_STALL);
  usbStallService();
  crumb(CR_IDLE);
  if (brActive) {                                     // port wezla: dane od klienta do wezla
    if (cdcIdx == 0xFF || !usbDevicePresent() || brRebootMs) {
      brUp.t = brUp.h; brSt = 0;                      // wezel juz sie restartuje - odrzuc zalegle ramki z szybkiego klikania (rdzen 1 zmienia tylko swoj koniec bufora)
    } else {
      uint8_t b[256]; uint32_t n;
      crumb(CR_BR_USB); while ((n = brUp.get(b, sizeof(b))) > 0) brDoWezla(b, n); crumb(CR_IDLE);
    }
    return;                                           // w czasie sesji: bez wlasnego API, raportow i straznika wezla
  }

  if (brKoniecApi) { brKoniecApi = false; if (heltecMounted) { usbWriteAll(API_DISC, sizeof(API_DISC)); apiPump(300); apiStalaProba = 0; } }   // wlasna sesja zaraz po disconnect, nie po minucie
  if (wezelStartuje()) return;                         // wezel jeszcze startuje - nie pytamy go (raporty, LoRa, Modbus, MQTT, straznik)
  bootReportService();
  loraQService();
  if (FUNKCJA_MODBUS) mbTxService();
  mqDolService();
  kopiaService1();                                     // od 1.03.a: kopia ustawien wezla (rdzen 1, API)

  nodeWatchService();     // BRAK_ODPOWIEDZI > 0: wykrywanie zawieszenia wezla i odzyskiwanie

  // Prosty straznik (BRAK_ODPOWIEDZI = 0): ESP32-S3 podlaczony, a od 5 min zadnych danych (Meshtastic loguje co minute)
  static uint32_t lastFix = 0;
  if (!cfg.brakOdp && heltecMounted && fwState != 1 && millis() - lastRxMs > 300000 && millis() - lastFix > 300000 &&
      millis() - lastApiUse > 1200000) {               // po uzyciu API wezel do 15 min nie wysyla tekstu - to nie awaria USB
    logText("[PICO] 5 min bez danych z ESP32-S3 - restart hosta USB\n");
    lastFix = millis();
    restartUsbHost();
    lastRxMs = millis();
  }
  if (fwState != 1) delayMicroseconds(200);           // rdzen 1 bez pracy nie kreci sie na pelnych obrotach (kilkanascie tys. obiegow/s
                                                       // zabieralo czas rdzeniowi 0 - wolniejszy odbior z sieci); w sesji 4403 i przy flashowaniu bez pauzy
}

// ---- Komendy z LoRa (kanal prywatny) ----
// Z logu debug wezla: "handleReceived(REMOTE) (id=0x.. fr=0x.. ... Ch=N Portnum=1" i potem
// "Received text msg from=0x.., id=0x.., msg=TEKST". Wykonywane tylko gdy kanal i nadawca sie zgadzaja.
static uint32_t hexAfter(const char* s, const char* key) { const char* p = strstr(s, key); return p ? strtoul(p + strlen(key), nullptr, 16) : 0; }
bool senderAllowed(uint32_t from) {
  if (!cfg.senders.length()) return true;
  char h[12]; snprintf(h, sizeof(h), "%08lx", (unsigned long)from);
  String list = "," + cfg.senders + ",";
  return list.indexOf(String(",") + h + ",") >= 0 || list.indexOf(String(",!") + h + ",") >= 0;
}
// Rdzen 1: odsiewa duplikaty (ta sama wiadomosc z logu i z pakietu) i przekazuje tekst do rdzenia 0
void loraCmd(const char* msg, uint32_t from, uint32_t id) {
  if (fwState == 1 || !msg[0]) return;
  static uint32_t lastId = 0, lastFrom = 0, lastMs = 0; static char lastMsg[201] = "";
  if (from == lastFrom && millis() - lastMs < 10000 && ((id && id == lastId) || !strcmp(msg, lastMsg))) return;
  lastId = id; lastFrom = from; lastMs = millis(); strncpy(lastMsg, msg, sizeof(lastMsg) - 1);
  if (cmdPending) return;                                   // poprzednia jeszcze nieobsluzona
  strncpy(cmdBuf, msg, sizeof(cmdBuf) - 1); cmdBuf[sizeof(cmdBuf) - 1] = 0; cmdFrom = from;
  __dmb();                                                  // od 0.97.t: tekst komendy w pamieci, zanim rdzen 0 zobaczy cmdPending
  cmdPending = true;
}
static bool isHexStr(const String& v) { for (size_t i = 0; i < v.length(); i++) if (!isxdigit(v[i])) return false; return v.length() > 0; }
static String statusLine() {
  String s = String("PICO Wi-Fi: wybrany tryb ") + (cfg.sta ? "STA" : "AP");
  if (wifiState == 1) s += " (Wi-Fi uspione)";
  else if (wifiState == 2) s += " (teraz staly AP)";
  else if (cfg.sta && !staActive) s += " (brak sieci, AP zastepczy)";
  s += ", AP '" + cfg.apSsid + "', STA " + (cfg.staSsid.length() ? "'" + cfg.staSsid + "'" : String("brak"));
  s += ", IP " + (wifiState == 1 && !ethUp() ? String("-") : myIp());
  if (staActive && wifiState == 0) s += ", RSSI " + String(WiFi.RSSI()) + " dBm";
  s += "; tryb sieci " + cfg.netMode + (netEth() ? ", Ethernet " + ethTxt() : String(""));
  if (brUntil) s += "; port wezla 4403 " + brTxt();
  return s;
}
// Rdzen 0: wykonanie komendy (ustawienia, Wi-Fi) i odpowiedz do kolejki
void loraCmdService() {
  if (!cmdPending) return;
  __dmb();                                             // od 0.97.t: odczyt cmdBuf po zobaczeniu cmdPending (para z bariera w loraCmd)
  String msg = cmdBuf; uint32_t from = cmdFrom;
  __dmb(); cmdPending = false;                         // dopiero po skopiowaniu - rdzen 1 moze nadpisac cmdBuf
  struct LcKoniec { ~LcKoniec() { lcIdx = -1; } } lcKoniec; lcIdx = -1;
  msg.trim();
  bool adresowana = false;                                   // od 0.73: "@adres KOMENDA" - tylko to Pico, "@* KOMENDA" - wszystkie
  if (msg.startsWith("@")) {
    int sp = msg.indexOf(' '); String a = sp > 0 ? msg.substring(1, sp) : msg.substring(1); a.toLowerCase();
    char pe[10]; snprintf(pe, sizeof(pe), "%08lx", (unsigned long)logNodeNum); if (a.startsWith("!")) a = a.substring(1);
    // od 0.97: adres bez wzgledu na wielkosc liter: ustawiony adres, nazwa Pico, krotki ID wezla (4 znaki) albo pelny ID (8 znakow, z ! lub bez)
    String la = loraAdres(), nz = cfg.nazwa; la.toLowerCase(); nz.toLowerCase();
    bool mojAdr = a == "*" || a == la || a == nz || (logNodeNum && (a == pe || a == String(pe + 4)));
    if (!mojAdr) {
      static uint32_t zglMs = 0;                             // od 0.97: slad w logu (bez odpowiedzi LoRa), najwyzej co 10 min
      if (!zglMs || millis() - zglMs > 600000UL) { zglMs = millis() | 1;
        logf("[PICO] Komenda LoRa do @%s pominieta - adres tego Pico: @%s%s\n", a.c_str(), loraAdres().c_str(),
             logNodeNum ? "" : " (numer wezla jeszcze nieznany)"); }
      return;
    }
    adresowana = true; msg = sp > 0 ? msg.substring(sp + 1) : String(""); msg.trim();
    if (!msg.length()) return;
  }
  // Komenda ustawiajaca: KLUCZ:wartosc albo KLUCZ=wartosc (wartosc bez separatora i spacji z brzegow)
  int c1 = msg.indexOf(':'), c2 = msg.indexOf('=');
  int sep = c1 < 0 ? c2 : (c2 < 0 ? c1 : min(c1, c2));
  String key, val; bool hasVal = false;
  if (sep > 0) { key = msg.substring(0, sep); key.trim(); if (key.indexOf(' ') < 0) { val = msg.substring(sep + 1); val.trim(); hasVal = true; } }
  if (!hasVal) { int sp = msg.indexOf(' '); key = sp > 0 ? msg.substring(0, sp) : msg; }
  key.toUpperCase();
  for (int i = 0; i < 8; i++) {                              // zmieniona nazwa komendy krytycznej -> wewnetrzna; domyslna wtedy nie dziala
    if (!cfg.krt[i].length()) continue;
    if (key == cfg.krt[i]) { key = KRT_DEF[i]; lcIdx = i; break; }
    if (key == KRT_DEF[i]) { key = ""; break; }
  }
  // Wartosc w cudzyslowie: "..." albo z klawiatury telefonu „...” / “...” - wtedy spacje w srodku i na brzegach zostaja
  if (hasVal) {
    static const char* const QO[] = { "\"", "\xE2\x80\x9E", "\xE2\x80\x9C", "\xE2\x80\x9D" };
    for (const char* a : QO) {
      if (!val.startsWith(a)) continue;
      String rest = val.substring(strlen(a));
      for (const char* b : QO) if (rest.endsWith(b) && rest.length() >= strlen(b)) { val = rest.substring(0, rest.length() - strlen(b)); break; }
      break;
    }
  }
  static const char* const SET_KEYS[] = { "AP_SSID", "AP_PWD", "STA_SSID", "STA_PWD", "MODE_WIFI", "FILTR_NODE", "ADRES_URL", "BRAK_ODPOWIEDZI",
                                          "POWMAN_TIME", "POWMAN_CZUWANIE", "IP_DOZWOLONE", "IPW", "IPE", "TRYB_SIECI", "HOP", "ETH_SPI", "OCHRONA" };
  int setIdx = -1, cmdIdx = -1;
  if (hasVal) for (int i = 0; i < 17; i++) if (key == SET_KEYS[i]) setIdx = i;
  if (!hasVal) for (int i = 0; i < 5; i++) if (cfg.cmd[i] == key) cmdIdx = i;
  bool help = !hasVal && key == "HELP", wersje = !hasVal && key == "WERSJE";
  bool dl = hasVal && key == "POBIERZ_INTERNET", upd = !hasVal && key == "AKTUALIZUJ_INTERNET";
  bool spij = FUNKCJA_POWMAN && key == "USPIJ_POWMAN", dgr = key == "DOWNGRADE", rst = key == "RESTART_PICO", pw = key == "PORT_WEZLA";
  bool sol = !hasVal && key == "SOL", str = key == "STRONA", zas = !hasVal && key == "ZASOBY", ipl = key == "INNA_PLYTKA",
       wyl = !hasVal && key == "WYSLIJ_LOGI", trm = FUNKCJA_TERMOSTAT && !hasVal && key == "TERMOSTAT", upk = key == "USUN_PAKIET", mbk = FUNKCJA_MODBUS && !hasVal && key == "MODBUS",
       pkl = !hasVal && key == "PAKIETY", wpw = key == "WGRAJ_PEWNY", nvk = key == "KASUJ_NVS", pkk = key == "PRZYWROC_KOPIE", awk = key == "AWARIA";
  if (setIdx < 0 && cmdIdx < 0 && !help && !wersje && !dl && !upd && !spij && !dgr && !rst && !pw && !sol && !str && !zas && !ipl && !wyl && !trm && !upk && !mbk && !pkl && !wpw && !nvk && !pkk && !awk) return;   // zwykla wiadomosc na kanale
  if (!senderAllowed(from)) { logf("[PICO] Komenda od niedozwolonego nadawcy !%08lx - pominieta\n", (unsigned long)from); return; }
  bool zawszeAdr = (dgr || nvk || pkk || awk) && hasVal;                            // od 0.97: DOWNGRADE:TAK/NIE zawsze z adresem (takze bez opcji "wymagaj adresu")
  if ((cfg.adrWymag || zawszeAdr) && !adresowana && !(help || wersje || zas || trm || mbk || pkl || sol || cmdIdx == 4)) {   // kilka Pico na kanale: zmiany tylko z adresem
    logf("[PICO] Komenda LoRa %s od !%08lx bez adresu - pominieta (wymagane @%s)\n", key.c_str(), (unsigned long)from, loraAdres().c_str());
    queueLora("PICO: komenda wymaga adresu - @" + loraAdres() + " KOMENDA", 0); return;
  }
  logf("[AUDYT] LoRa !%08lx KOMENDA %s\n", (unsigned long)from, key.c_str());
  { char k[20]; snprintf(k, sizeof(k), "LoRa !%08lx", (unsigned long)from); if (dl || upd) opKtoUstaw(k); }
  if (FUNKCJA_POWMAN) pmExtend();                            // komenda w czasie czuwania POWMAN przedluza czuwanie
  if (zas) { queueLora(zasobyTxt(), 0); return; }
  if (trm) { queueLora("PICO " + termTxt(), 0); return; }
  if (mbk) { queueLora("PICO " + mbTxt(), 0); return; }
  if (pkl) { String l = pakietLista(true); queueLora("PICO pakiety: " + (l.length() ? l : String("brak")), 0); return; }
  if (wpw) {                                                 // pelne wgranie pakietu pewnego - z potwierdzeniem
    String co = val == "FULL" ? "wgraj" : val == "UPDATE" ? "update" : val == "KONFIG" ? "cfg" : val == "OTA" ? "ota" : "";
    if (!co.length()) { queueLora("PICO: WGRAJ_PEWNY:FULL (cala instalacja, 3-5 min) / :UPDATE (sam program) / :KONFIG (ustawienia) / :OTA - z pakietu pewnego", 0); return; }
    pewnyCo = co; return;
  }
  if (upk) {                                                 // celowo z potwierdzeniem: pakiet to awaryjne firmware
    if (val != "TAK") { queueLora("PICO: USUN_PAKIET:TAK usuwa pakiet firmware z Pico (awaryjne firmware) - wiecej miejsca na logi", 0); return; }
    pkgOstatniNa1(); String odp; bool ok = pakietUsun(odp);
    queueLora(String("PICO: ") + (ok ? "" : "BLAD USUN_PAKIET - ") + odp, 0); return;
  }
  if (wyl) {                                                 // logi mailem na zadanie (tez przy wylaczonej wysylce automatycznej)
    if (!mailWl()) { queueLora(cfg.mailOn ? "PICO: BLAD WYSLIJ_LOGI - brak ustawien maila (serwer, login, odbiorca)" : "PICO: BLAD WYSLIJ_LOGI - modul maila wylaczony", 0); return; }
    mailTeraz = true; mailZLory = true;
    queueLora("PICO: wysylam logi mailem (" + mailSzacunek() + ") - wynik po wysylce", 0); return;
  }
  if (ipl) {                                                 // kontrola plytki: stan albo jednorazowa zgoda na inne firmware
    if (!hasVal) { queueLora("PICO plytka: " + plytkaTxt() + ". Zgoda: INNA_PLYTKA:nazwa", 0); return; }
    String odp; bool ok = plytkaZgoda(val, odp);
    queueLora(String("PICO: ") + (ok ? "" : "BLAD INNA_PLYTKA - ") + odp, 0); return;
  }
  if (sol) { queueLora("PICO " + cfg.picoId + ": sol hasla strony " + cfg.tokSol + " (dla skryptu: --sol " + cfg.tokSol + ")", 0); return; }
  if (str) {                                                 // strona WWW Pico (port 80: przegladarka i skrypt)
    String v = val; v.toUpperCase();
    if (!hasVal) { queueLora(String("PICO: strona WWW ") + (cfg.strona ? "wlaczona" : "wylaczona") + ". STRONA:WL wlacza, STRONA:WYL wylacza (skrypt dziala zawsze)", 0); return; }
    if (v != "WL" && v != "WYL") { queueLora("PICO: BLAD STRONA - podaj STRONA:WL albo STRONA:WYL", 0); return; }
    bool on = (v == "WL");
    if (on == cfg.strona) { queueLora(String("PICO: strona WWW juz ") + (on ? "wlaczona" : "wylaczona"), 0); return; }
    if (!on && pmFwOp()) { queueLora("PICO: BLAD STRONA - trwa operacja na firmware, sprobuj pozniej", 0); return; }
    cfg.strona = on; saveSettings();
    logf("[AUDYT] LoRa !%08lx STRONA WWW %s\n", (unsigned long)from, on ? "WLACZONA" : "WYLACZONA");
    queueLora(String("PICO: strona WWW ") + (on ? "wlaczona - " + myIp() : String("wylaczona (skrypt dziala); STRONA:WL wlacza")), 0);
    return;
  }
  if (pw) {                                                  // port wezla TCP 4403
    if (!hasVal) { queueLora("PICO: port wezla 4403 " + brTxt() + ". PORT_WEZLA:2h wlacza (m/h/d), PORT_WEZLA:0 wylacza", 0); return; }
    uint32_t sek;
    if (!brCzas(val, sek)) { queueLora("PICO: BLAD PORT_WEZLA - podaj 0 albo czas np. 30m, 2h, 1d (max 7d)", 0); return; }
    char kto[24]; snprintf(kto, sizeof(kto), "LoRa !%08lx", (unsigned long)from);
    brWlacz(sek, kto);
    queueLora(sek ? "PICO: port wezla 4403 " + brTxt() + ", tylko siec lokalna" : String("PICO: port wezla 4403 wylaczony"), 0);
    return;
  }
  if (rst) {                                                 // restart samego Pico (wezel bez zmian)
    String v = val; v.toUpperCase();
    if (!hasVal) { queueLora("PICO: potwierdz RESTART_PICO:TAK - restart Pico (wezel bez zmian)", 0); return; }
    if (v != "TAK") { queueLora("PICO: BLAD RESTART_PICO - potwierdz wpisujac RESTART_PICO:TAK", 0); return; }
    if (pmFwOp()) { queueLora("PICO: BLAD RESTART_PICO - trwa operacja na firmware, sprobuj pozniej", 0); return; }
    logf("[PICO] Restart Pico komenda LoRa od !%08lx - za 30 s\n", (unsigned long)from);
    queueLora("PICO: restart Pico za 30 s", 0);
    picoRebootAt = millis() + 30000;                       // czas na wyslanie odpowiedzi LoRa
    return;
  }
  if (hasVal && (dgr || wpw)) { String u = val; u.toUpperCase();   // od 1.03.e: DOWNGRADE:TAK:NVS, WGRAJ_PEWNY:UPDATE:NVS - przy wgraniu skasuj NVS
    if (u.endsWith(":NVS")) { val = val.substring(0, val.length() - 4); nvsWgrMs = millis() | 1; logText("[PICO] Znacznik: kasowanie NVS przy najblizszym wgraniu (komenda LoRa, 24 h)\n"); } }
  if (nvk) {                                                 // od 1.03.e: KASUJ_NVS:TAK (teraz) / :WGRANIE (przy wgraniu) / :NIE
    String v = val; v.toUpperCase(); uint32_t o, l, z; String er;
    if (v == "NIE") { nvsWgrMs = 0; queueLora("PICO: znacznik kasowania NVS zdjety", 0); return; }
    if (v != "TAK" && v != "WGRANIE") { queueLora(String("PICO: KASUJ_NVS:TAK kasuje NVS wezla teraz (parowania BT, certyfikat; konfiguracja zostaje), :WGRANIE przy najblizszym wgraniu, :NIE zdejmuje") + (nvsWgr() ? " - znacznik ustawiony" : ""), 0); return; }
    if (v == "WGRANIE") { nvsWgrMs = millis() | 1; queueLora("PICO: NVS zostanie skasowane przy najblizszym wgraniu (24 h)", 0); return; }
    if (!nvsGdzie(o, l, z, er)) { queueLora("PICO: BLAD KASUJ_NVS - " + er, 0); return; }
    if (fwState == 1 || upActive || awTrwa() || reqCmd || cdcIdx == 0xFF) { queueLora("PICO: BLAD KASUJ_NVS - wezel niedostepny albo trwa inna operacja", 0); return; }
    reqCmd = 11; queueLora("PICO: kasuje NVS wezla - wynik za okolo 30 s", 0); return;
  }
  if (pkk) {                                                 // od 1.04.f: PRZYWROC_KOPIE:TAK (wymus: :WYMUS - inny model / wersja)
    String v = val; v.toUpperCase();
    if (v != "TAK" && v != "WYMUS" && v != "PEWNA") { String p; bool ok = kopiaUzyt(&p, 0); queueLora("PICO: PRZYWROC_KOPIE:TAK - z kopii biezacej A, :PEWNA - z kopii pewnej B (restart wezla). Kopia A: " + (ok ? String("pasuje") : p), 0); return; }
    if (awTrwa()) { queueLora("PICO: BLAD PRZYWROC_KOPIE - trwa tryb awaryjny (najpierw AWARIA:STOP)", 0); return; }
    kpPewna = v == "PEWNA"; String e = kopiaPrzywrocStart(("LoRa !" + String(from, HEX)).c_str(), v == "WYMUS" ? 2 : 0); kpPewna = false;
    if (e.length()) { queueLora("PICO: BLAD PRZYWROC_KOPIE - " + e + (e.indexOf("modelu") >= 0 || e.indexOf("wersji") >= 0 ? " (wymus: PRZYWROC_KOPIE:WYMUS)" : ""), 0); return; }
    wlascOpMs = millis() | 1; queueLora("PICO: przywracam ustawienia z kopii - wynik za okolo minute", 0); return;
  }
  if (awk) {                                                 // od 1.04.f: AWARIA - stan, AWARIA:STOP - przerwanie trybu awaryjnego
    String v = val; v.toUpperCase();
    if (v == "STOP") { if (!awTrwa()) { queueLora("PICO: tryb awaryjny nie trwa", 0); return; } awStop(("LoRa !" + String(from, HEX)).c_str()); return; }   // awKoniec wysyla potwierdzenie LoRa
    queueLora(awTrwa() ? "PICO: " + awTxt() + ". AWARIA:STOP przerywa" : String("PICO: tryb awaryjny nie trwa"), 0); return;
  }
  if (dgr) {
    String v = val; v.toUpperCase();
    if (!hasVal) { queueLora(String("PICO: downgrade ") + downgradeTxt() + ". DOWNGRADE:TAK pozwala raz wgrac starsza wersje (wezla albo Pico) przez 24 h, DOWNGRADE:NIE wylacza", 0); return; }
    if (v == "TAK") {
      if (time(nullptr) < 1700000000) { queueLora("PICO: BLAD DOWNGRADE - Pico nie ma czasu z NTP", 0); return; }
      downgradeUstaw(true); logText("[PICO] Downgrade wlaczony komenda LoRa (24 h, jednorazowo)\n");
      queueLora("PICO: downgrade " + downgradeTxt() + " - jedno wgranie starszej wersji", 0); return;
    }
    if (v == "NIE") { downgradeUstaw(false); logText("[PICO] Downgrade wylaczony komenda LoRa\n"); queueLora("PICO: downgrade wylaczony", 0); return; }
    queueLora("PICO: BLAD DOWNGRADE - podaj DOWNGRADE:TAK albo DOWNGRADE:NIE", 0); return;
  }
  if (spij) {
    String v = val; v.toUpperCase();
    String opis; pmNextSleep(opis);
    if (!hasVal) { queueLora(String("PICO: potwierdz USPIJ_POWMAN:TAK - sen POWMAN, wybudzenie pinem GP14") +
                             (cfg.pmTime != "0" ? String(" + timer (") + cfg.pmTime + "), czuwanie " + cfg.pmCzuw + " min" : String(", bez timera")), 0); return; }
    if (v != "TAK") { queueLora("PICO: BLAD USPIJ_POWMAN - potwierdz wpisujac USPIJ_POWMAN:TAK", 0); return; }
    pinMode(PM_WAKE_PIN, INPUT_PULLDOWN); delay(2);
    if (digitalRead(PM_WAKE_PIN)) { queueLora("PICO: BLAD USPIJ_POWMAN - GP14 w stanie wysokim, ustaw pin wezla na 0", 0); return; }
    pmSetFlag(true); pmDeadline = 0; pmSleepAt = millis() + 60000;
    logText("[POWMAN] Tryb POWMAN wlaczony komenda LoRa - sen za 60 s\n");
    queueLora(String("PICO: zasypiam za 1 min (POWMAN), pobudka ") + opis + ", wybudzenie pinem GP14", 0);
    return;
  }
  char r[120] = "";
  if (help) {
    auto K = [](int i) { return cfg.krt[i].length() ? String("?") : String(KRT_DEF[i]); };   // zmienione nazwy nie ida w eter
    String l = String("PICO komendy") + (cfg.adrWymag ? " (adres @" + loraAdres() + ")" : "") + ": HELP";
    for (int i = 0; i < 5; i++) l += ", " + (cfg.cmd[i] == CMD_DEF[i] ? cfg.cmd[i] : String("?"));
    l += String(", WERSJE, ZASOBY, ") + (FUNKCJA_POWMAN ? "USPIJ_POWMAN, " : "") + K(7) + ", " + K(2) + ", " + K(5) + ", WYSLIJ_LOGI, " +
         (FUNKCJA_TERMOSTAT ? "TERMOSTAT, " : "") + (FUNKCJA_MODBUS ? "MODBUS, " : "") + "PAKIETY, " + K(3) +
         (cfg.krt[3].length() ? "" : ":FULL|UPDATE|KONFIG|OTA") + ", " + K(4) + (cfg.krt[4].length() ? "" : ":TAK") + ", " + K(0) + ", SOL, STRONA:WL/WYL, KASUJ_NVS:TAK, PRZYWROC_KOPIE:TAK|PEWNA, AWARIA:STOP";
    if (l.length() > 195) { int c = l.lastIndexOf(", ", 190); queueLora(l.substring(0, c), 0); l = "PICO komendy c.d.: " + l.substring(c + 2); }
    queueLora(l, 0);                                         // 1/5: komendy (przy dlugich nazwach w dwoch wiadomosciach)
    queueLora("PICO ustawienia: AP_SSID:, AP_PWD:, STA_SSID:, STA_PWD:, MODE_WIFI:, TRYB_SIECI:, IPW:, IPE:, ETH_SPI:, FILTR_NODE:, ADRES_URL:, BRAK_ODPOWIEDZI:, "
              "IP_DOZWOLONE:, HOP:, " + (cfg.krt[1].length() ? String("?") : String("POBIERZ_INTERNET:typ:PIASEK")), 0);   // 2/5
    queueLora(statusLine(), 0);                              // 3/5: Wi-Fi
    queueLora(String("PICO: filtr wezlow: ") + (cfg.senders.length() ? cfg.senders : String("wszyscy")) + "; BRAK_ODPOWIEDZI: " +
              (cfg.brakOdp ? String(cfg.brakOdp) + " min, pin resetu " + (cfg.rstPin >= 0 ? "GP" + String(cfg.rstPin) : String("brak"))
                           : String("wylaczone")) + "; OCHRONA: " + ochrTxt(cfg.ochr) + "; " + pmStatus() + " - ust. POWMAN_TIME:, POWMAN_CZUWANIE:; PORT_WEZLA:", 0);   // 4/5
    String di = readFileStr(DL_INFO_PATH); di.trim();
    int p1 = di.indexOf('|'), p2 = di.indexOf('|', p1 + 1);
    String co = (p1 > 0 && p2 > p1) ? di.substring(0, p1) + " " + di.substring(p1 + 1, p2) : String("nic");
    queueLora(String("PICO internet: pobrane ") + co + ", ADRES_URL " + (cfg.url.length() ? cfg.url : String("brak")), 0);   // 5/5
    return;
  }
  if (wersje) {
    String h = readFileStr(NODE_INFO_PATH);
    auto pole = [](const String& l, const char* k) -> String {   // wartosc po "k" do spacji / ' ;'
      int p = l.indexOf(k); if (p < 0) return "";
      p += strlen(k); while (p < (int)l.length() && l[p] == ' ') p++;
      int e = p; while (e < (int)l.length() && l[e] != ' ' && l[e] != ',' && l[e] != ';') e++;
      return l.substring(p, e);
    };
    auto czas = [](const String& l) -> String {                   // "FW|2026-11-17 18:05: ..." -> data i godzina
      int p = l.indexOf('|'), e = l.indexOf(": ", p); return (p >= 0 && e > p) ? l.substring(p + 1, e) : String("?");
    };
    String fw = infoLine(h, "FW|"), ota = infoLine(h, "OTA|"), cf = infoLine(h, "CFG|");
    String tryb; { int p = fw.indexOf("tryb: "); if (p >= 0) { int e = fw.indexOf(" ;", p); tryb = fw.substring(p + 6, e > 0 ? e : fw.length()); } }
    String m1 = "PICO wersje: FW %FW% (z wezla)";
    if (fw.length()) m1 += ", wgrane przez Pico " + czas(fw) + (tryb.length() ? " (" + tryb + ")" : String(""));
    if (ota.length()) m1 += "; OTA " + (ota.indexOf("brak") >= 0 ? String("brak") : pole(ota, "ota:")) + " (" + czas(ota) + ")";
    m1 += String("; Pico ") + PICO_WYSW;
    queueLora(m1, 0, true);
    String m2 = "PICO konfiguracja: ";
    if (!cf.length()) m2 += "brak wpisu (Pico nie wgrywalo konfiguracji)";
    else if (cf.indexOf("plik ") >= 0) { String pl = cf.substring(cf.indexOf("plik ") + 5); pl.trim(); m2 += pl + ", wgrana " + czas(cf); }
    else m2 += cf.substring(cf.indexOf(": ") + 2) + " (" + czas(cf) + ")";
    m2 += " - zmiany z aplikacji nie sa tu widoczne";
    queueLora(m2, 0);
    return;
  }
  if (dl) {
    int c = val.indexOf(':');
    String typTxt = c < 0 ? val : val.substring(0, c), pias = c < 0 ? String("") : val.substring(c + 1);
    typTxt.toLowerCase(); pias.trim(); pias.toUpperCase();
    int t = typTxt == "pelna" ? 0 : typTxt == "aktualizacja" ? 1 : typTxt == "pico" ? 2 : -1;
    if (t < 0) { queueLora("PICO: BLAD POBIERZ_INTERNET - podaj pelna, aktualizacja albo pico", 0); return; }
    if (pias.length() < 4 || pias.length() > 8) { queueLora("PICO: BLAD - podaj piasek ze skryptu: POBIERZ_INTERNET:" + typTxt + ":PIASEK", 0); return; }
    dlPiasek = pias;
    if (dlReq >= 0 || pendingFlashAt) { queueLora("PICO: BLAD - poprzednie pobieranie/wgrywanie jeszcze trwa", 0); return; }
    dlReq = t;
    return;
  }
  if (upd) { updReq = true; return; }
  if (FUNKCJA_POWMAN && cmdIdx == 0 && pmOn) { pmSetFlag(false); pmSleepAt = pmDeadline = 0; logText("[POWMAN] Tryb POWMAN wylaczony komenda LoRa\n"); }
  if (cmdIdx == 0)      { wifiReq = 0; snprintf(r, sizeof(r), "PICO: Wi-Fi wlaczone (%s)%s", cfg.sta ? "STA" : "AP", pmOn ? "" : ", POWMAN wylaczony"); }
  else if (cmdIdx == 1) { wifiReq = 1; snprintf(r, sizeof(r), "PICO: usypiam (Wi-Fi wylaczone)"); }
  else if (cmdIdx == 2) { wifiReq = 2; snprintf(r, sizeof(r), "PICO: staly AP '%s' dla wezli", cfg.apSsid.c_str()); }
  else if (cmdIdx == 3) { wifiReq = 0; snprintf(r, sizeof(r), "PICO: koniec trybu AP, Wi-Fi wg ustawien"); }
  else if (cmdIdx == 4) { snprintf(r, sizeof(r), "PICO: temp %.1f C, zasilanie %s, uptime %lu min", analogReadTemp(), vsysTxt().c_str(), (unsigned long)(millis() / 60000)); }
  if (r[0]) { queueLora(r, 0); return; }

  // ---- zmiana ustawien ----
  String err, shown = val; bool restart = false;
  if (val.startsWith("=")) err = "wartosc nie moze zaczynac sie od '='";
  else if (setIdx == 0) {                                     // AP_SSID
    if (!val.length() || val.length() > 32) err = "nazwa 1-32 znaki";
    else { cfg.apSsid = val; restart = wifiState == 2 || (wifiState == 0 && !staActive); }
  } else if (setIdx == 1) {                                   // AP_PWD
    if (val.length() < 12 || val.length() > 63 || val == DEF_AP_PASS) err = "haslo 12-63 znaki, inne niz domyslne";
    else { cfg.apPass = val; restart = wifiState == 2 || (wifiState == 0 && !staActive); }
  } else if (setIdx == 2) {                                   // STA_SSID
    if (!val.length() || val.length() > 32) err = "nazwa 1-32 znaki";
    else { cfg.staSsid = val; staFails = 0; restart = wifiState == 0 && cfg.sta; }
  } else if (setIdx == 3) {                                   // STA_PWD (puste = siec otwarta)
    if (val.length() && (val.length() < 8 || val.length() > 63)) err = "haslo puste albo 8-63 znaki";
    else { cfg.staPass = val; staFails = 0; restart = wifiState == 0 && cfg.sta; if (!val.length()) shown = "(puste - siec otwarta)"; }
  } else if (setIdx == 4) {                                   // MODE_WIFI
    val.toUpperCase(); shown = val;
    if (val == "AP") cfg.sta = false;
    else if (val == "STA") { if (!cfg.staSsid.length()) err = "najpierw ustaw STA_SSID"; else { cfg.sta = true; staFails = 0; } }
    else err = "podaj AP albo STA";
    if (!err.length()) restart = wifiState == 0;
  } else if (setIdx == 6) {                                   // ADRES_URL
    if (!urlOk(val)) err = "podaj http://... albo https://... (max 190 znakow, bez spacji)";
    else cfg.url = val;
  } else if (setIdx == 7) {                                   // BRAK_ODPOWIEDZI (minuty, 0 = wylaczone)
    bool num = val.length() > 0; for (size_t i = 0; i < val.length(); i++) if (!isdigit(val[i])) num = false;
    int m = num ? val.toInt() : -1;
    if (m != 0 && (m < 5 || m > 1440)) err = "podaj 0 (wylaczone) albo 5-1440 minut";
    else { cfg.brakOdp = m; shown = m ? String(m) + " min" : String("0 (wylaczone)"); }
  } else if (setIdx == 8) {                                   // POWMAN_TIME
    String v = val; v.replace(" ", ""); v.toLowerCase();
    if (!pmTimeOk(v)) err = "podaj 0, co ile godzin (1-168), godziny np. 6,18 albo test np. 5m";
    else { cfg.pmTime = v; shown = v == "0" ? String("0 (bez timera)") : v; }
  } else if (setIdx == 9) {                                   // POWMAN_CZUWANIE
    bool num = val.length() > 0; for (size_t i = 0; i < val.length(); i++) if (!isdigit(val[i])) num = false;
    int m = num ? val.toInt() : -1;
    if (m < 1 || m > 240) err = "podaj 1-240 minut";
    else { cfg.pmCzuw = m; shown = String(m) + " min"; }
  } else if (setIdx == 10) {                                  // IP_DOZWOLONE (* albo - = wszystkie)
    String v = val; v.replace(" ", "");
    if (v == "*" || v == "-") v = "";
    for (char c : v) if (!isdigit(c) && c != '.' && c != ',' && c != '*') err = "cyfry, kropki, przecinki i * (np. 192.168.1.98,192.168.1.*)";
    if (v.length() > 120) err = "max 120 znakow";
    if (!err.length()) { cfg.ipAllow = v; shown = v.length() ? v : String("wszystkie"); }
  } else if (setIdx == 11 || setIdx == 12) {                 // IPW / IPE: ip/maska,brama[,dns] albo - (DHCP)
    String ip, mk, gw, dn;
    if (!ipLoraParse(val, ip, mk, gw, dn)) err = "podaj ip/maska,brama[,dns] np. 192.168.1.40/24,192.168.1.1 albo - (DHCP)";
    else {
      if (setIdx == 11) { cfg.staIp = ip; cfg.staMask = mk; cfg.staGw = gw; cfg.staDns = dn; staFails = 0; restart = wifiState == 0 && cfg.sta; }
      else { cfg.ethIp = ip; cfg.ethMask = mk; cfg.ethGw = gw; cfg.ethDns = dn; }
      shown = ip.length() ? ip + " maska " + mk + " brama " + gw + " DNS " + (dn.length() ? dn : gw) : String("DHCP");
      if (setIdx == 12 && netEth() && !pmFwOp()) { shown += ", restart Pico za 30 s"; picoRebootAt = millis() + 30000; }
      else if (setIdx == 12) shown += " (dla Ethernetu)";
    }
  } else if (setIdx == 13) {                                  // TRYB_SIECI: wifi / brak
    String v = val; v.toLowerCase(); v.trim();
    if (v != "wifi" && v != "brak" && v != "eth" && v != "oba") err = "podaj wifi, eth, oba albo brak";
    else if (v != cfg.netMode && (v == "eth" || v == "oba" || netEth())) {   // zmiana z/na Ethernet: restart Pico
      if (pmFwOp()) err = "trwa operacja na firmware, sprobuj pozniej";
      else { cfg.netMode = v; shown = v + ", restart Pico za 30 s"; picoRebootAt = millis() + 30000;
             logf("[PICO] Tryb sieci %s z LoRa - restart Pico za 30 s\n", v.c_str()); }
    } else {
      cfg.netMode = v; shown = v;
      if (v == "brak" && wifiState != 1) { wifiReq = 1; shown += ", Wi-Fi wylaczam (awaryjnie WLACZ_PICO)"; }
      if (v == "wifi" && wifiState == 1) { wifiReq = 0; shown += ", Wi-Fi wlaczam"; }
    }
  } else if (setIdx == 16) {                                  // OCHRONA: MIN / SREDNI / MAX (od 1.02.d)
    String v = val; v.trim(); v.toUpperCase();
    int x = v == "MIN" || v == "0" ? 0 : v == "SREDNI" || v == "1" ? 1 : v == "MAX" || v == "2" ? 2 : v == "WYLACZ" || v == "WYLACZONA" || v == "3" ? 3 : -1;
    if (x < 0) err = "podaj WYLACZ, MIN, SREDNI albo MAX";
    else { cfg.ochr = x; shown = String(OCHR_TXT[x]) + (x == 0 ? " (tylko zapis)" : x == 1 ? " (USB, RTS, impuls, konfiguracja)" : x == 2 ? " (+ wgranie pakietu)" : " (Pico nie wykrywa i nie naprawia wezla)"); }
  } else if (setIdx == 15) {                                  // ETH_SPI: 4 / 10 / 20 / 30 MHz
    int x = val.toInt();
    if (x != 4 && x != 10 && x != 20 && x != 30) err = String("podaj 4, 10, 20 albo 30 (MHz), teraz ") + cfg.ethSpi;
    else if (x == cfg.ethSpi) shown = String(x) + " MHz (bez zmian)";
    else {
      cfg.ethSpi = x; shown = String(x) + " MHz";
      if (netEth() && !pmFwOp()) { shown += ", restart Pico za 30 s"; picoRebootAt = millis() + 30000; }
      else if (netEth()) shown += " (po restarcie Pico - trwa operacja na firmware)";
      else shown += " (Ethernet wylaczony - zadziala po wlaczeniu)";
    }
  } else if (setIdx == 14) {                                  // HOP: hop limit odpowiedzi LoRa Pico
    String v = val; v.trim();
    if (v.length() != 1 || v[0] < '0' || v[0] > '7') err = "podaj 0-7";
    else { cfg.hop = v.toInt(); shown = v + " (od tej odpowiedzi)"; }
  } else if (setIdx == 5) {                                   // FILTR_NODE
    String v = val; v.toLowerCase(); v.replace(" ", ","); v.replace(";", ",");
    String out; int cnt = 0;
    if (!(v == "" || v == "*" || v == "wszyscy" || v == "all")) {
      int i = 0;
      while (i <= (int)v.length() && !err.length()) {
        int j = v.indexOf(',', i); if (j < 0) j = v.length();
        String id = v.substring(i, j); id.trim();
        if (id.startsWith("!")) id.remove(0, 1);
        if (id.startsWith("0x")) id.remove(0, 2);
        if (id.length()) {
          if (id.length() > 8 || !isHexStr(id)) err = "zly identyfikator '" + id + "' (hex, np. !ed819a48)";
          else { while (id.length() < 8) id = "0" + id; if (out.indexOf(id) < 0) { if (out.length()) out += ","; out += id; cnt++; } }
        }
        i = j + 1;
      }
      if (!err.length() && cnt > 10) err = "max 10 wezlow";
      if (!err.length() && cnt < 2) err = "podaj min. 2 wezly (zapas, gdyby id sie zmienilo) albo * = wszyscy";
    }
    if (!err.length()) {
      char me[9]; snprintf(me, sizeof(me), "%08lx", (unsigned long)from);
      String note;
      if (out.length() && out.indexOf(me) < 0) { out += String(",") + me; note = String(" (dodano nadawce !") + me + ")"; }
      cfg.senders = out; shown = (out.length() ? out : String("wszyscy")) + note;
    }
  }
  if (err.length()) { queueLora(String("PICO: BLAD ") + key + " - " + err + ", bez zmian", 0); return; }
  if (!saveSettings()) { queueLora("PICO: BLAD zapisu ustawien, bez zmian", 0);
                         mutex_enter_blocking(&loraQMtx); loadSettings(); mutex_exit(&loraQMtx); return; }   // od 0.97.t: pod blokada (jak wyzej)
  if ((setIdx <= 3 || setIdx == 6) && val.length()) shown = "\"" + val + "\"";       // w cudzyslowie - widac spacje na brzegach
  queueLora(String("PICO: ustawiono ") + key + " = " + shown + (restart ? ", restart Wi-Fi" : ""), 0);
  if (restart) wifiReq = 3;
}
// Ochrona przed wstrzyknieciem: tekst wiadomosci LoRa (z dowolnego kanalu) moze zawierac znaki nowej linii
// i podrobione linie logu. Prawdziwy kolejny pakiet przychodzi najwczesniej po czasie nadawania LoRa (>= 30 ms),
// a podrobione linie - w tej samej chwili co wiadomosc, w ktorej siedza. Takie linie sa ignorowane.
static uint32_t txtMsgMs = 0;
void parseCmdLine(const char* l) {
  // naglowek pakietu: "handleReceived(REMOTE)" albo "decoded message (" (wezel nie zawsze wypisuje obie linie)
  if ((strstr(l, "handleReceived(REMOTE)") || strstr(l, "] decoded message (")) && strstr(l, "Portnum=1 ")) {
    if (txtMsgMs && millis() - txtMsgMs < 30) { txtId = 0; txtCh = -1; return; }   // linia zaraz po tresci wiadomosci
    const char* c = strstr(l, " Ch=");
    txtId = hexAfter(l, "id=0x"); txtFrom = hexAfter(l, "fr=0x"); txtCh = c ? atoi(c + 4) : -1;
    return;
  }
  const char* m = strstr(l, "Received text msg from=0x");
  if (!m) return;
  bool zaSzybko = txtMsgMs && millis() - txtMsgMs < 30;
  txtMsgMs = millis(); if (!txtMsgMs) txtMsgMs = 1;
  uint32_t id = hexAfter(m, "id=0x"), from = hexAfter(m, "from=0x");
  const char* t = strstr(m, "msg=");
  if (!t || zaSzybko || !id || id != txtId || from != txtFrom || txtCh != cfg.ch) return;   // inny kanal, nie ta wiadomosc albo podrobka
  txtId = 0;                                                    // jedna linia na pakiet
  if (!chSecure(true)) return;                                  // kanal komend musi byc prywatny, klucz 256-bit
  char m2[201]; size_t n = 0; t += 4;
  while (*t && *t != '\r' && *t != '\n' && n < sizeof(m2) - 1) m2[n++] = *t++;
  m2[n] = 0;
  loraCmd(m2, from, id);
}

// Tekst z ESP32-S3 do logu (bez kodow kolorow ANSI i znakow \r) + wykrywanie "Use nodenum 0x"
// Od 1.01.h: poczatek startu ESP32-S3 z ROM. Po resecie pierwsze bajty bywaja zgubione albo sklejone z urwanym
// wierszem sprzed resetu (np. "...Packet RX: 86ms" + "P-ROM:esp32s3-..."), wiec szukamy "ROM:esp32" w calym wierszu
// albo wiersza "rst:0x..." (przyczyna resetu z ROM, dwa wiersze dalej).
static bool romLinia(const char* line) { return strstr(line, "ROM:esp32") || !strncmp(line, "rst:0x", 6); }
void heltecText(const uint8_t* in, int n) {
  static uint8_t escState = 0;
  static char line[1024]; static uint16_t lineLen = 0;
  static uint8_t out[2700]; int o = 0; const bool bezMq = cfg.logBezMqtt || cfg.logBezNoCh;   // out static: nie na malym stosie rdzenia 1 (wywoluje tylko rdzen 1)   // bezMq: do logu cale linie (z bufora line), bez linii z MQTT
  for (int i = 0; i < n; i++) {
    uint8_t c = in[i];
    if (escState == 1) { escState = (c == '[') ? 2 : 0; continue; }
    if (escState == 2) { if (c >= 0x40 && c <= 0x7E) escState = 0; continue; }
    if (c == 0x1B) { escState = 1; continue; }
    if (c == '\r') continue;
    if (c < 0x20 && c != '\n' && c != '\t') continue;   // binarne smieci (np. ramki API) - bez NUL w logu
    if (c == '\n') {                                    // od 1.02.q: zawsze calymi liniami (maskowanie sekretow przed zapisem)
      nodeLines++;
      line[lineLen] = 0;
      maskSekret(line); maskPryw(line);          // od 1.02.t: tryb prywatnosci
      const char* p = strstr(line, "nodenum 0x");
      if (p) { uint32_t v = strtoul(p + 10, nullptr, 16); if (v) logNodeNum = v; }
      { const char* q = strstr(line, "Old node num 0x");     // od 0.94: po wgraniu klucza wezel chwile pozniej przechodzi na numer z klucza
        const char* nw = q ? strstr(q, " now 0x") : nullptr;
        if (nw) { uint32_t v = strtoul(nw + 7, nullptr, 16); if (v) logNodeNum = v; } }
      parseCmdLine(line);
      dostLinia(line);                                  // od 1.02.q: dostep, zmiany ustawien, nadawanie, bledy
      { const char* tp = strstr(line, "temperature=");         // telemetria srodowiskowa wlasnego wezla (wysylana, nie odebrana)
        if (tp && strstr(line, "Send") && !strstr(line, "Receiv")) { float v = atof(tp + 12); if (v > -60 && v < 125) { nodeTemp = v; nodeTempMs = millis() | 1; } } }
      if (romLinia(line)) { wezStartMs = millis() | 1; wezSetupMs = 0; }
      if (wezStartMs && !wezSetupMs && strstr(line, "PowerFSM init")) wezSetupMs = millis() | 1;
      if (romLinia(line)) { apiStala = false; usbRomMs = millis() | 1; usbEntryMs = 0; usbBaner = false; }   // restart wezla - nowa sesja API po starcie
      if (!strncmp(line, "entry 0x", 8)) usbEntryMs = millis() | 1;
      { const char* br = strchr(line, '|'); if (br && br - line <= 6 && strchr("DIWETC", line[0])) mtLogMs = millis() | 1; }   // od 1.05.c: format logu Meshtastic (loader OTA pisze inaczej)
      if (strstr(line, "E S H T")) { usbBaner = true; awBanerMs = wezZywyMs = millis() | 1; awPustyIle = 0; }
      else if (!romLinia(line) && (!wezStartMs || millis() - wezStartMs > 60000UL) && (!awTikMs || millis() - awTikMs > 60000UL)) wezZywyMs = millis() | 1;   // od 1.03.d
      if (romLinia(line) || strstr(line, "Booted, wake cause")) nodeBootSeen = true;
      if (brActive && !brRebootMs && (strstr(line, "eboot in ") || strstr(line, "Rebooting"))) brRebootMs = millis() | 1;   // zapowiedz restartu - rdzen 0 zamyka klienta po 1 s
      if (strstr(line, "eboot in ")) wezZapMs = millis() | 1;
      if (strstr(line, "Initiate") && strstr(line, "actory reset")) { wezZapMs = wlascOpMs = millis() | 1; fabrTrwa = true; }   // od 1.02.t: restart po ustawieniach fabrycznych jest zapowiedziany
      if (strstr(line, "OTA_PROC") || strstr(line, "OTA Loader") || strstr(line, "Mode: BLE OTA") || strstr(line, "Mode: WiFi OTA") || strstr(line, "OTA Success") ||
          strstr(line, "Rebooting to WiFi OTA") || strstr(line, "Rebooting to BLE OTA") || strstr(line, "OTA Requested")) otaMs = otaUsbMs = millis() | 1;   // od 1.02.s: + zapowiedz OTA (loader po starcie milczy kilka s przed pierwszym wpisem - to nie zaciecie USB)
      if (otaUsbMs && strstr(line, "E S H T")) otaUsbMs = 0;   // baner nowego firmware - koniec OTA, pilnowanie USB jak zwykle   // od 1.02.l   // od 1.02.k: tylko zapowiedz z odliczaniem (awaria pisze samo "Rebooting...")
      if (romLinia(line) || strstr(line, "E S H T") || (strstr(line, "Booted, wake cause") && !(bootStan == 1 && millis() - bootStartMs < 10000))) {
        // nowy zapis: gdy nic nie zbieramy, albo kolejny ESP-ROM (>3 s). Baner/Booted w trakcie zbierania nalezy do tego startu
        // (np. po restarcie hosta USB baner przychodzi kilkanascie sekund po ESP-ROM).
        if (brActive && romLinia(line)) { brActive = false; brWezRst = true; }
          if (bootStan != 1 || (romLinia(line) && (!bootRom || millis() - bootStartMs > 3000))) {   // od 1.01.f: urywek -> ESP-ROM zaczyna od nowa
          if (logLock()) {
            char t[24]; nowStr(t, sizeof(t));
            bootLen = snprintf(bootBuf, BOOT_SIZE, "===== start wezla %s | Pico uptime %lus =====\n", t, (unsigned long)(millis() / 1000));
            bootStan = 1; bootStartMs = millis(); bootMesh = false; bootRom = romLinia(line);
            naprBootBrak = false; naprBootWgr = fwState == 1;   // od 1.02.g
            wezRestPlan = millis() < 90000UL || fwState == 1 || (rstWezlaMs && millis() - rstWezlaMs < 30000UL) ||   // start Pico, wgrywanie, reset z Pico
                          (wezZapMs && millis() - wezZapMs < 60000UL) || brActive || (otaMs && millis() - otaMs < 900000UL);   // + OTA poza Pico (od 1.02.l)   // od 1.02.k: zapowiedziany restart (zmiana ustawien) albo sesja 4403
            if (!wezRestPlan) { wezRestIle++; rstCzekaMs = millis() | 1; }   // od 1.02.m: do petli dopiero po klasyfikacji linii rst:
            wezRestMs = millis() | 1;
            // od 1.01.i: bez kopii wiersza - trafia tu i tak zwyklym torem logu (bootAppend), wczesniej byl podwojny
            mutex_exit(&logMtx);
          }
        }
	  }
      if (bootStan == 1 && bootRom && strstr(line, "E S H T")) bootMesh = true;
      if (rstCzekaMs) {                                  // od 1.02.m: klasyfikacja nieplanowanego startu
        const char* r = strstr(line, "rst:0x");
        if (r) { rstPolicz((int)strtol(r + 4, nullptr, 16)); rstCzekaMs = 0; }
        else if (millis() - rstCzekaMs > 5000) { rstPolicz(-1); rstCzekaMs = 0; }   // bez linii rst (urwany poczatek) - jak dawniej
      }
      if (strstr(line, "waiting for download") && fwState != 1) wezDlMs = millis() | 1;   // od 1.02.z
      if (strstr(line, "Lora RX")) rxLoraIle++;
      if (strstr(line, "Guru Meditation") || strstr(line, "abort() was called") || !strncmp(line, "Backtrace:", 10)) {   // od 1.02.a: awaria firmware wezla
        uint32_t ost = naprCrashT[(naprCrashI + 1) & 1];
        if (!ost || millis() - ost > 5000) { naprCrashT[naprCrashI & 1] = millis() | 1; naprCrashI++; awLanCrash++; } }   // jedna awaria = kilka wierszy
      { const char* r = strstr(line, "init result ");     // od 1.02.f: blad startu radia ("SX126x init result -2", "Failed to find ... radio")
        if ((r && atoi(r + 12) != 0) || (strstr(line, "Failed to find") && strstr(line, "adio")) || strstr(line, "NO_RADIO")) {
          uint32_t ost = naprRadioT[(naprRadioI + 1) & 1];
          if (!ost || millis() - ost > 20000) { naprRadioT[naprRadioI & 1] = millis() | 1; naprRadioI++; } } }
      if (bootStan == 1 && ((strstr(line, "No /prefs/") && strstr(line, "found")) || strstr(line, "Installing default"))) naprBootBrak = true;   // od 1.02.g
      if (strstr(line, "No bootable app partition") && fwState != 1) awPustyIle++;   // od 1.03.a
      if (strstr(line, "No bootable app partition") && fwState != 1 && (!naprPustyMs || millis() - naprPustyMs > 60000)) naprPustyMs = millis() | 1;   // od 1.02.g: pusty wezel
      if (bootStan == 1 && strstr(line, "using UNSET")) { naprFabrRodz = naprBootWgr ? 2 : naprBootBrak ? 1 : 0; fabrKandMs = millis() | 1; }   // od 1.03.d: tylko podejrzenie - potwierdza API              // "Wanted region 0, using UNSET"   // ESP-ROM, potem baner = pewny start wezla   // tylko pelny start (z banerem) - urywki po starcie Pico pomijamy
      { const char* q = strstr(line, "| ");               // godzina z prefiksu logu wezla, gdy wezel zna czas
        if (q && q - line < 8 && isdigit(q[2]) && isdigit(q[3]) && q[4] == ':' && isdigit(q[5]) && q[7] == ':') {
          nodeTodSec = atoi(q + 2) * 3600UL + atoi(q + 5) * 60UL + atoi(q + 8); nodeTodMs = millis(); nodeTimeOk = true; } }
      if (o < (int)sizeof(out) - 1 && (bootStan == 1 || !bezMq || !((cfg.logBezMqtt && maMqtt(line, lineLen)) || (cfg.logBezNoCh && maNoCh(line, lineLen))))) {   // opcja: linia z MQTT nie trafia do logu (start wezla zawsze pelny)
        size_t k = lineLen < sizeof(out) - 1 - o ? lineLen : sizeof(out) - 1 - o; memcpy(out + o, line, k); o += k; out[o++] = '\n'; }
      lineLen = 0;
    } else if (lineLen < sizeof(line) - 1) line[lineLen++] = c;
  }
  if (o && (cfg.logOn || fwState == 1)) logAppend((const char*)out, o);   // takze w sesji 4403: podglad na stronie (na flash nie idzie - luka)
  else if (o && bootStan == 1) { if (logLock()) { bootAppend((const char*)out, o); mutex_exit(&logMtx); } }
}


// W trybie API: ramki 0x94 0xC3 len_hi len_lo + FromRadio; reszta to tekst
// Ramki 0x94 0xC3 len_hi len_lo + FromRadio; wszystko inne to tekst logu. Dziala zawsze:
// po pierwszym uzyciu API wezel do restartu wysyla logi tylko jako LogRecord (gdy wlaczone debug_log_api_enabled)
// i przekazuje odebrane wiadomosci jako pakiety - z nich tez czytamy komendy.
void apiFeed(const uint8_t* in, int n) {
  static uint8_t st = 0; static uint16_t need = 0, got = 0;
  static uint8_t fr[520];
  uint8_t txt[256]; int tn = 0;
  auto flush = [&]() { if (tn) { heltecText(txt, tn); tn = 0; } };
  for (int i = 0; i < n; i++) {
    uint8_t b = in[i];
    switch (st) {
      case 0: if (b == 0x94) st = 1; else { txt[tn++] = b; if (tn == sizeof(txt)) flush(); } break;
      case 1: if (b == 0xC3) { flush(); st = 2; }
              else { txt[tn++] = 0x94; if (tn == sizeof(txt)) flush(); txt[tn++] = b; if (tn == sizeof(txt)) flush(); st = 0; } break;
      case 2: need = (uint16_t)b << 8; st = 3; break;
      case 3: need |= b; got = 0; st = (need == 0 || need > sizeof(fr)) ? 0 : 4; break;
      case 4: fr[got++] = b; if (got >= need) { apiFrame(fr, need); st = 0; } break;
    }
  }
  flush();
}

// Zaciecie USB przy starcie wezla: po ESP-ROM (przelaczenie USB z bootloadera na program) dane czasem staja,
// choc urzadzenie jest podlaczone - odczyt hosta zgubiony. Okno do 10 s od ESP-ROM, do baneru Meshtastic:
// 1,5 s ciszy -> ponowne zlecenie odczytu (tuh_cdc_read_clear); dalej 1 s ciszy -> restart hosta USB.
void usbStallService() {
  static uint8_t etap = 0; static uint32_t akcjaMs = 0, ostatni = 0;
  uint32_t t = millis(); usbStEtap = etap;
  if (etap == 0) {
    if (!usbRomMs) return;
    if (awTrwa() || usbProg(usbLastVid, usbLastPid)) { usbRomMs = 0; return; }   // od 1.03.a tryb awaryjny, od 1.03.b port programowy - bez restartow hosta
    if (brActive) return;                               // sesja 4403: zaraz rozlaczenie (restart wezla) - pilnujemy dalej, nie kasujemy
    if (usbBaner || fwState == 1 || cdcIdx == 0xFF || t - usbRomMs > 30000 || otaCiszaOk() || wezDlMs) {   // od 1.02.z: tryb programowania to nie zaciecie
      usbStPow = usbBaner ? 'B' : fwState == 1 ? 'F' : cdcIdx == 0xFF ? 'C' : otaCiszaOk() ? 'O' : 'T'; usbStPowMs = t | 1;   // B baner, F wgrywanie, C brak CDC, O OTA, T 30 s
      usbRomMs = 0; return; }   // od 1.02.s: w OTA cisza na USB jest normalna   // okno 30 s (pojedyncze bajty po entry nie konczyly juz pilnowania po 10 s)
    if (!lastRxMs || t - lastRxMs < 4500) return;       // 3 s ciszy po ESP-ROM/entry -> odzyskanie USB jeszcze przed powrotem klienta 4403
    ostatni = lastRxMs; etap = 2; akcjaMs = t; lastRxMs = 0;
    restartUsbHost();
    return;
  }
  auto wpis = [&](const char* akcja, bool ok) {
    uint32_t od = usbEntryMs ? usbEntryMs : usbRomMs;
    logf("[PICO] #P073 %s|%ld|%lu|%s|%s|%lu\n",
         usbEntryMs ? "entry ->" : "ESP-ROM ->", (long)(ostatni - od), (unsigned long)(akcjaMs - ostatni), akcja,
         ok ? "pierwszy bajt po " : "BEZ SKUTKU po ", (unsigned long)((ok ? lastRxMs : t) - akcjaMs));
    etap = 0; usbRomMs = 0;
  };
  if (etap == 1) {
    if (lastRxMs > akcjaMs) { wpis("ponowienie odczytu", true); return; }
    if (t - akcjaMs < 1000) return;
    if (brActive) return;
    if (fwState == 1) { etap = 0; usbRomMs = 0; return; }
    etap = 2; akcjaMs = t; lastRxMs = 0;
    restartUsbHost();
    return;
  }
  if (lastRxMs) { wpis("restart hosta USB", true); return; }   // etap 2
  if (t - akcjaMs > 8000) wpis("restart hosta USB", false);
}

void readHeltec() {
  uint8_t in[256];
  int n;
  // od 1.02.j: bez wezla na USB nie pytamy biblioteki - SerialHost.available() z indeksem 0xFF to TU_ASSERT w cdc_host.c
  // (bez debuggera tylko zwraca 0, z podlaczonym debuggerem wykonuje BKPT i zatrzymuje rdzen 1 = cale Pico stoi)
  if (cdcIdx == 0xFF) return;
  while ((n = SerialHost.available()) > 0) {
    if (n > (int)sizeof(in)) n = sizeof(in);
    if (brActive) {                                   // port wezla: nie czytaj wiecej niz zmiesci bufor (reszta czeka w USB)
      static bool bylPelny = false; uint32_t f = brDown.wolne();
      if (!f) { if (!bylPelny) brPelny++; bylPelny = true; break; } bylPelny = false; if ((uint32_t)n > f) n = f;   // liczymy zapelnienia, nie obiegi
    }
    n = SerialHost.read(in, n);
    if (n <= 0) break;
    totalBytes += n;
    lastRxMs = millis();
    if (brActive) { uint32_t w = brDown.put(in, n); if (w < (uint32_t)n) brLost += n - w; }
    apiFeed(in, n);
  }
}

// ---- SHA-256 i HMAC-SHA256 (podpis pliku mtnod.txt) ----
static const uint32_t SHA_K[64] = {
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
  0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
  0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
  0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
static inline uint32_t shaRor(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
static void shaBlock(Sha256& s, const uint8_t* p) {
  uint32_t w[64];
  for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
  for (int i = 16; i < 64; i++) {
    uint32_t s0 = shaRor(w[i - 15], 7) ^ shaRor(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = shaRor(w[i - 2], 17) ^ shaRor(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = s.h[0], b = s.h[1], c = s.h[2], d = s.h[3], e = s.h[4], f = s.h[5], g = s.h[6], h = s.h[7];
  for (int i = 0; i < 64; i++) {
    uint32_t t1 = h + (shaRor(e, 6) ^ shaRor(e, 11) ^ shaRor(e, 25)) + ((e & f) ^ (~e & g)) + SHA_K[i] + w[i];
    uint32_t t2 = (shaRor(a, 2) ^ shaRor(a, 13) ^ shaRor(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
    h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
  }
  s.h[0] += a; s.h[1] += b; s.h[2] += c; s.h[3] += d; s.h[4] += e; s.h[5] += f; s.h[6] += g; s.h[7] += h;
}
static void shaInit(Sha256& s) {
  static const uint32_t H0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
  memcpy(s.h, H0, sizeof(H0)); s.len = 0; s.n = 0;
}
static void shaUpd(Sha256& s, const uint8_t* d, size_t n) {
  while (n--) { s.buf[s.n++] = *d++; s.len++; if (s.n == 64) { shaBlock(s, s.buf); s.n = 0; } }
}
static void shaFin(Sha256& s, uint8_t out[32]) {
  uint64_t bits = s.len * 8; uint8_t b = 0x80; shaUpd(s, &b, 1);
  b = 0; while (s.n != 56) shaUpd(s, &b, 1);
  uint8_t L[8]; for (int i = 0; i < 8; i++) L[i] = (uint8_t)(bits >> (56 - 8 * i));
  shaUpd(s, L, 8);
  for (int i = 0; i < 8; i++) { out[4 * i] = s.h[i] >> 24; out[4 * i + 1] = s.h[i] >> 16; out[4 * i + 2] = s.h[i] >> 8; out[4 * i + 3] = s.h[i]; }
}
static void hmacSha256(const char* key, size_t kl, const char* msg, size_t ml, uint8_t out[32]) {
  uint8_t k[64] = { 0 }, ip[64], op[64], ih[32]; Sha256 s;
  if (kl > 64) { shaInit(s); shaUpd(s, (const uint8_t*)key, kl); shaFin(s, k); } else memcpy(k, key, kl);
  for (int i = 0; i < 64; i++) { ip[i] = k[i] ^ 0x36; op[i] = k[i] ^ 0x5c; }
  shaInit(s); shaUpd(s, ip, 64); shaUpd(s, (const uint8_t*)msg, ml); shaFin(s, ih);
  shaInit(s); shaUpd(s, op, 64); shaUpd(s, ih, 32); shaFin(s, out);
}

String hexStr(const uint8_t* b, size_t n) {
  static const char* H = "0123456789abcdef"; String s; s.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { s += H[b[i] >> 4]; s += H[b[i] & 15]; }
  return s;
}
bool hexBytes(const String& h, uint8_t* out, size_t n) {
  if (h.length() != n * 2) return false;
  for (size_t i = 0; i < n; i++) {
    char a = h[2 * i], c = h[2 * i + 1];
    if (!isxdigit(a) || !isxdigit(c)) return false;
    auto v = [](char x) { return (uint8_t)(isdigit(x) ? x - '0' : (tolower(x) - 'a' + 10)); };
    out[i] = (v(a) << 4) | v(c);
  }
  return true;
}
// PBKDF2-HMAC-SHA256, 10000 powtorzen, 32 bajty - skrot hasla strony (Pico nie przechowuje hasla)
void pbkdf2(const char* pw, size_t pl, const uint8_t* salt, size_t sl, uint8_t out[32]) {
  uint8_t msg[36], u[32], t[32];
  if (sl > 32) sl = 32;
  memcpy(msg, salt, sl); msg[sl] = 0; msg[sl + 1] = 0; msg[sl + 2] = 0; msg[sl + 3] = 1;
  hmacSha256(pw, pl, (const char*)msg, sl + 4, u); memcpy(t, u, 32);
  for (uint32_t i = 1; i < 10000; i++) {
    hmacSha256(pw, pl, (const char*)u, 32, u);
    for (int j = 0; j < 32; j++) t[j] ^= u[j];
    if ((i & 511) == 0) rp2040.wdt_reset();
  }
  memcpy(out, t, 32);
}
void picoIdNowy() {                                  // identyfikator Pico: skrot sprzetowego numeru seryjnego (staly, takze po resecie)
  pico_unique_board_id_t u; pico_get_unique_board_id(&u);
  uint8_t d[32]; Sha256 s; shaInit(s); shaUpd(s, (const uint8_t*)"PicoID:", 7); shaUpd(s, u.id, sizeof(u.id)); shaFin(s, d);
  cfg.picoId = hexStr(d, 6);
}
void tokUstaw(const String& haslo) {                 // nowa sol + skrot (przy pierwszym starcie / migracji)
  uint8_t sb[16], hb[32];
  for (int i = 0; i < 16; i += 4) { uint32_t x = rp2040.hwrand32(); memcpy(sb + i, &x, 4); }
  pbkdf2(haslo.c_str(), haslo.length(), sb, 16, hb);
  cfg.tokSol = hexStr(sb, 16); cfg.tokHash = hexStr(hb, 32);
  cfg.tokSlabe = haslo.length() < 12 || haslo == DEF_TOKEN;
}

// ---- Aktualizacja przez internet: plik mtnod.txt (podpisany tokenem) i pliki obok niego ----
// Linia: typ|wersja|plik|rozmiar|crc32 ; podpis=HMAC-SHA256(token, "typ|wersja|rozmiar|crc\n" ... ) w kolejnosci z pliku
static const char* const DL_TYPES[3] = { "pelna", "aktualizacja", "pico" };
static uint8_t dlBuf[2048];
static String urlHost(const String& u) {
  int b = u.indexOf("://"); b = b < 0 ? 0 : b + 3;
  int e = b; while (e < (int)u.length() && u[e] != '/' && u[e] != ':') e++;
  return u.substring(b, e);
}
static bool httpOpen(HTTPClient& http, const String& url, String& err) {
  WdtDlugi wdtDlugi;
  String host = urlHost(url), plik = url.substring(url.lastIndexOf('/') + 1);
  IPAddress ip;
  if (!netDostep()) { err = "brak internetu (" + netTestOpis + ") - ponow po jego powrocie"; return false; }
  if (!host.length() || !WiFi.hostByName(host.c_str(), ip)) {
    err = netProblem("pobieranie z internetu") ? "DNS: nie znaleziono serwera " + host + " (zly adres?)" : "brak internetu (" + netTestOpis + ")";
    return false;
  }
  http.setTimeout(12000);                                   // od 0.97.e: krocej niz watchdog 16 s (WdtDlugi)
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (url.startsWith("https://")) http.setInsecure();      // szyfrowanie bez sprawdzania certyfikatu - chroni podpis
  if (!http.begin(url)) { err = "zly adres"; return false; }
  int code = http.GET();
  if (code < 0 && !netProblem("pobieranie z internetu")) { http.end(); err = "brak internetu (" + netTestOpis + ")"; return false; }
  if (code == HTTPC_ERROR_CONNECTION_FAILED)
    err = url.startsWith("https://") ? "brak polaczenia z " + host + " (port 443) albo serwer nie obsluguje TLS 1.2 - sprobuj http://"
                                     : "serwer " + host + " nie odpowiada (port 80)";
  else if (code == HTTPC_ERROR_READ_TIMEOUT) err = "serwer " + host + " nie odpowiedzial w 12 s";
  else if (code < 0) err = String("polaczenie z ") + host + " przerwane (blad " + code + ")";
  else if (code == 404) err = "brak pliku " + plik + " na serwerze (HTTP 404)";
  else if (code == 401 || code == 403) err = "brak dostepu do " + plik + " (HTTP " + code + ")";
  else if (code != 200) err = String("HTTP ") + code + " " + plik;
  if (code != 200) { http.end(); return false; }
  return true;
}
static bool netFail(const String& err) {
  logf("[PICO] Internet: BLAD - %s\n", err.c_str());
  queueLora(String("PICO: BLAD pobierania - ") + err, 0);
  return false;
}
bool netDownload(int typ);
static bool dlSprawdz = false;                        // od 0.97: netDownload tylko pobiera i sprawdza mtnod.txt (nic nie usuwa)
// Od 0.97 (pomysl rpc): pobieranie z internetu krokami, kazdy w osobnym obrocie petli, z 5 s przerwy miedzy nimi:
// 1) logi wezla mailem (gdy pakiet idzie na flash wewnetrzny), 2) wstrzymanie zapisu logow i ich usuniecie,
// 3) pobranie (mtnod.txt, podpis, stary pakiet usuwany dopiero po poprawnym podpisie, pakiet, sprawdzenie) i raport.
// Kazdy krok w zdarzeniach - przy zawieszeniu widac, na ktorym stanelo.
void dlKroki() {
  static int etap = 0; static uint32_t ms = 0;
  int typ = dlReq;
  bool wew = typ != 2 ? xfStan != 1 : true;            // plik trafi na flash wewnetrzny Pico
  bool logiWew = wew && nlFs == &LittleFS && nlFirst < nlNext;
  switch (etap) {
    case 0: {
      dlKrokiTrwa = true;
      logText("[PICO] Pobieranie z internetu - krok 0: sprawdzam mtnod.txt (podpis, wersja, czas)\n");
      dlSprawdz = true; bool ok = netDownload(typ); dlSprawdz = false;
      if (!ok) { dlReq = -1; etap = 0; dlKrokiTrwa = false; return; }   // blad juz w zdarzeniach i LoRa - nic nie usuniete
      queueLora(String("PICO: przystepuje do pobierania ") + DL_TYPES[typ] + " z internetu, prosze czekac (1-3 min) - potem raport", 0);   // od 0.97.j: dopiero po udanym kroku 0
      if (!logiWew) { etap = 3; return; }
    }
      logText("[PICO] Pobieranie z internetu - krok 1/3: logi wezla mailem\n");
      { WdtDlugi wdtDlugi; mailPrzedAktualizacja(typ == 2); }
      etap = 1; ms = millis(); return;
    case 1:
      if (millis() - ms < 5000) return;
      logText("[PICO] Pobieranie z internetu - krok 2/3: zapis logow wstrzymany, usuwam logi wezla\n");
      { WdtDlugi wdtDlugi; nlUsunWszystkie(typ == 2 ? "aktualizacji Pico z internetu" : "pakietu z internetu"); }
      etap = 2; ms = millis(); return;
    case 2:
      if (millis() - ms < 5000) return;
      etap = 3; return;
    default:
      if (logiWew || etap == 3) logText("[PICO] Pobieranie z internetu - krok 3/3: pobieram\n");
      netDownload(typ);
      zasPauza = millis() | 1;                         // od 0.97.b: dlugie pobieranie (minuty, strona obslugiwana w srodku) to nie przeciazenie
      dlReq = -1; etap = 0; dlKrokiTrwa = false;
  }
}
bool netDownload(int typ) {
  if (!cfg.url.length()) return netFail("brak ADRES_URL");
  if (domyslneHasla()) return netFail("domyslne lub za krotkie haslo strony (token) - podpis mtnod.txt bylby do podrobienia; zmien je na stronie");
  if ((wifiState != 0 || !staActive) && !ethUp()) return netFail("Pico nie jest w sieci STA ani Ethernet (wymagany internet)");
  if (fwState == 1 || upActive) return netFail("trwa inna operacja");
  logf("[PICO] Internet: pobieram %s\n", cfg.url.c_str());
  String man, err;
  { HTTPClient http; if (!httpOpen(http, cfg.url, err)) return netFail(err);
    int sz = http.getSize();
    if (sz > 4096) { http.end(); return netFail("mtnod.txt za duzy (" + String(sz) + " B) - to nie plik ze skryptu"); }
    WiFiClient* st = http.getStreamPtr(); uint32_t t0 = millis();
    while ((sz < 0 || (int)man.length() < sz) && man.length() < 4096 && millis() - t0 < 15000) {
      if (st->available()) man += (char)st->read(); else if (!http.connected()) break; else delay(2);
    }
    http.end();
    if (man.length() >= 4096) return netFail("mtnod.txt za duzy - to nie plik ze skryptu"); }
  rp2040.wdt_reset();
  // parsowanie i podpis
  String signedTxt, sig, plik, wer, skr, czasTxt, shaTxt; uint32_t size = 0, crc = 0; String crcTxt; bool found = false;
  int pos = 0;
  while (pos < (int)man.length()) {
    int e = man.indexOf('\n', pos); if (e < 0) e = man.length();
    String l = man.substring(pos, e); l.trim(); pos = e + 1;
    if (!l.length() || l[0] == '#') continue;
    if (l.startsWith("podpis=")) { sig = l.substring(7); sig.trim(); sig.toLowerCase(); continue; }
    if (l.startsWith("czas="))   { czasTxt = l.substring(5); czasTxt.trim(); continue; }
    String f[7]; int k = 0, st = 0;                         // typ|wersja|plik|rozmiar|crc[|wersja skryptu[|sha256]]
    for (; k < 7; k++) { int b = l.indexOf('|', st); if (k == 6) b = -1; f[k] = b < 0 ? l.substring(st) : l.substring(st, b); f[k].trim(); if (b < 0) { k++; break; } st = b + 1; }
    if (k < 5 || k > 7) continue;
    signedTxt += f[0] + "|" + f[1] + "|" + f[3] + "|" + f[4] + (k >= 6 ? "|" + f[5] : String("")) + (k == 7 ? "|" + f[6] : String("")) + "\n";
    if (f[0] == DL_TYPES[typ]) { found = true; wer = f[1]; plik = f[2]; size = strtoul(f[3].c_str(), nullptr, 10); crcTxt = f[4]; crc = strtoul(f[4].c_str(), nullptr, 16); skr = k >= 6 ? f[5] : String(""); shaTxt = k == 7 ? f[6] : String(""); shaTxt.toLowerCase(); }
  }
  // od 0.29: podpis kluczem token + ":" + piasek, obejmuje tez znacznik czasu przygotowania plikow
  if (!czasTxt.length()) return netFail("mtnod.txt bez znacznika czasu - przygotuj pliki skryptem " + String(PICO_VERSION));
  uint32_t czas = strtoul(czasTxt.c_str(), nullptr, 10);
  signedTxt += "czas=" + czasTxt + "\n";
  String klucz = cfg.tokHash + ":" + dlPiasek;          // od 0.40: skrot hasla (PBKDF2) zamiast hasla
  uint8_t mac[32]; char hex[65];
  hmacSha256(klucz.c_str(), klucz.length(), signedTxt.c_str(), signedTxt.length(), mac);
  for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", mac[i]);
  if (!ctEq(sig, String(hex))) return netFail("zly podpis mtnod.txt - zly piasek albo inny token niz w Pico");
  if (!found) return netFail(String("brak wpisu '") + DL_TYPES[typ] + "' w mtnod.txt");
  if (cfg.mtCzasP == 0xFFFFFFFFu) cfg.mtCzasP = cfg.mtCzas;   // przejscie z wersji ze wspolnym znacznikiem
  uint32_t& mtC = typ == 2 ? cfg.mtCzasP : cfg.mtCzas;   // od 0.97.d: osobno pakiet wezla i program Pico (zestaw Pico nie uniewaznia zestawow wezla)
  if (czas < mtC) {                                       // od 0.97: ten sam zestaw mozna pobrac ponownie; starszy tylko z DOWNGRADE
    auto czT = [](uint32_t c) { time_t t = c; struct tm tmv; localtime_r(&t, &tmv); char b[20]; strftime(b, sizeof(b), "%d.%m %H:%M:%S", &tmv); return String(b); };
    String opis = String(DL_TYPES[typ]) + " " + wer + " z " + czT(czas) + ", ostatnio przyjety z " + czT(mtC);
    // od 0.97.j: starszy zestaw "aktualizacja" (sam firmware, bez konfiguracji) z firmware NOWSZYM niz w wezle - bez DOWNGRADE.
    // Pakiet "pelna" (niesie konfiguracje i klucze) i program Pico ze starszego zestawu nadal tylko z DOWNGRADE (ochrona przed podmiana).
    String wWez = nodeFw[0] ? String(nodeFw) : cfg.fwOst;
    if (typ == 1 && wersjaPoprawna(wWez) && wersjaPoprawna(wer) && verCmp(wer, wWez) > 0)
      logf("[PICO] Internet: zestaw starszy (%s), ale aktualizacja bez konfiguracji z nowszym firmware niz w wezle (%s) - przyjety\n", opis.c_str(), wWez.c_str());
    else {
      if (!downgradeOk()) return netFail("zestaw starszy niz ostatnio przyjety (" + opis + ") - ochrona przed podmiana na stary zestaw" +
                                         (typ == 1 && wWez.length() ? ", firmware nie nowszy niz w wezle (" + wWez + ")" : String("")) +
                                         "; przygotuj pliki skryptem od nowa albo DOWNGRADE:TAK (" +
                                         (time(nullptr) > 1700000000 ? downgradeTxt() : String("niedostepny - brak NTP")) + ")");
      logf("[PICO] Internet: zestaw starszy (%s) - przyjety, bo wlaczony DOWNGRADE\n", opis.c_str());
    }
  }
  if (typ != 2 && skr != PICO_VERSION)                      // pakiet wezla musi pochodzic ze skryptu w tej samej wersji
    return netFail(String("pakiet ze skryptu ") + (skr.length() ? skr : String("<0.24")) + ", Pico ma " + PICO_VERSION +
                   " - przygotuj pliki skryptem " + PICO_VERSION);
  if (shaTxt.length() != 64) return netFail("mtnod.txt bez sumy SHA-256 - przygotuj pliki skryptem " + String(PICO_VERSION));
  if (size < 1024 || size > (typ != 2 && xfStan == 1 ? xfRozm : 3000000UL)) return netFail("nietypowy rozmiar pliku");
  if (dlSprawdz) { logf("[PICO] Internet: mtnod.txt OK (%s %s, %lu KB) - podpis i wersja zgodne\n", DL_TYPES[typ], wer.c_str(), (unsigned long)(size / 1024)); return true; }
  String url = plik.startsWith("http://") || plik.startsWith("https://") ? plik : cfg.url.substring(0, cfg.url.lastIndexOf('/') + 1) + plik;
  // miejsce: usun to, co zostanie zastapione; jesli dalej za malo - takze drugi rodzaj pliku
  const char* dest = typ == 2 ? PICO_DL_PATH : PKG_PATH;
  LittleFS.remove(DL_INFO_PATH);
  if (typ == 2) LittleFS.remove(PICO_DL_PATH);
  else { pkgPrzedNowym(); pkgUsunWszedzie(); LittleFS.remove(ETAP_PATH); loadPkgMode(); }
  FS& cel = typ != 2 && xfStan == 1 ? XfFS : LittleFS;      // pakiet wezla na zewnetrzny flash, gdy aktywny
  if (&cel == &LittleFS && nlFs == &LittleFS) {              // od 0.97: plik na flash wewnetrzny (XIAO) - mail i usuniecie logow wczesniej (dlKroki)
    WdtDlugi wdtDlugi;
    nlUsunWszystkie(typ == 2 ? "aktualizacji Pico z internetu" : "pakietu z internetu");   // to, co doszlo od kroku 2
  }
  logZwolnij(size + 65536, &cel);                            // miejsce kosztem najstarszych logow wezla
  FSInfo fi; cel.info(fi);
  if (size + 65536 > fi.totalBytes - fi.usedBytes) {
    if (typ == 2) { pkgUsunWewn(); loadPkgMode(); }
    else LittleFS.remove(PICO_DL_PATH);
    cel.info(fi);
    if (size + 65536 > fi.totalBytes - fi.usedBytes)
      return netFail(String("brak miejsca: ") + size / 1024 + " KB, wolne " + (uint32_t)((fi.totalBytes - fi.usedBytes) / 1024) + " KB");
  }
  // pobieranie z liczeniem CRC
  if (typ != 2) cfgpStart(crc, size); else cfgpStop();
  logf("[PICO] Internet: %s %s, %lu KB\n", DL_TYPES[typ], wer.c_str(), (unsigned long)(size / 1024));
  uint32_t got = 0, c = 0xFFFFFFFF, t = millis(), t0 = millis();
  Sha256 dsha; shaInit(dsha);                              // SHA-256 pobieranego pliku (CRC32 da sie podrobic)
  LittleFS.remove(CFGX_KEY_PATH);
  dlGot = 0; dlSize = size;
  {
    struct DlKoniec { ~DlKoniec() { dlHttpWl = false; } } dlKoniec;   // strona wraca do normalnej pracy przy kazdym wyjsciu
    dlHttpWl = true;
    auto dlHttp = [&]() {                                  // co 200 ms obsluga zapytan - authOk odpowiada 503 z postepem
      if (millis() - dlHttpMs < 200) return;
      dlHttpMs = millis(); rp2040.wdt_reset();
      if (wifiState != 1 || ethUp()) server.handleClient();
      rp2040.wdt_reset();
    };
    HTTPClient http; if (!httpOpen(http, url, err)) return netFail(err);
    WiFiClient* st = http.getStreamPtr();
    File f = fsP(dest).open(dest, "w");
    if (!f) { http.end(); return netFail("nie mozna utworzyc pliku"); }
    int lastPct = -1;
    while (got < size && millis() - t < 20000) {
      rp2040.wdt_reset();
      dlHttp();
      size_t av = st->available();
      if (!av) { if (!http.connected()) break; delay(2); continue; }
      size_t n = st->readBytes(dlBuf, av < sizeof(dlBuf) ? av : sizeof(dlBuf));
      if (!n) continue;
      if (got + n > size) { got = size + 1; break; }
      if (got == 0 && typ != 2) {                          // naglowek pakietu w calosci w pierwszym kawalku (szyfrowanie konfiguracji)
        uint32_t chce = size < 512 ? size : 512;
        while (n < chce && millis() - t < 5000) { rp2040.wdt_reset(); size_t a2 = st->available(); if (a2) n += st->readBytes(dlBuf + n, a2 < chce - n ? a2 : chce - n); else delay(2); }
      }
      c = crc32Calc(c, dlBuf, n); shaUpd(dsha, dlBuf, n);
      if (typ != 2) cfgpKawalek(dlBuf, n, got);
      if (f.write(dlBuf, n) != n) { f.close(); http.end(); cfgpStop(); fsP(dest).remove(dest); return netFail("blad zapisu do pamieci Pico"); }
      got += n; t = millis(); dlGot = got;
      int pct = (int)((uint64_t)got * 10 / size);
      if (pct != lastPct) { lastPct = pct; logf("[PICO] Internet: %lu/%lu KB\n", (unsigned long)(got / 1024), (unsigned long)(size / 1024)); }
    }
    f.close(); http.end();
  }
  bool dlZasz = typ != 2 && cfgpStop();
  if (got < size) {                                     // od 0.97: konkretny powod zamiast "plik niezgodny"
    fsP(dest).remove(dest);
    return netFail(String("pobieranie przerwane po ") + got / 1024 + " z " + size / 1024 + " KB - " +
                   (millis() - t >= 20000 ? "brak danych 20 s" : "serwer zamknal polaczenie") + "; plik usuniety, sprobuj ponownie");
  }
  if (got != size || (~c) != crc) { fsP(dest).remove(dest); return netFail(String("plik niezgodny (") + got + "/" + size + " B, CRC) - usuniety"); }
  { uint8_t d[32]; shaFin(dsha, d);
    if (!ctEq(hexStr(d, 32), shaTxt)) { fsP(dest).remove(dest); return netFail("suma SHA-256 pliku niezgodna z podpisanym mtnod.txt - plik usuniety"); } }
  // ponowny odczyt z pamieci Pico
  c = 0xFFFFFFFF; got = 0;
  if (typ != 2) { if (pkgCrcPlik(dest, crc, &got)) c = ~crc; }
  else { File f = fsP(dest).open(dest, "r"); size_t n; while (f && (n = f.read(dlBuf, sizeof(dlBuf))) > 0) { c = crc32Calc(c, dlBuf, n); got += n; rp2040.wdt_reset(); } if (f) f.close(); }
  if (got != size || (~c) != crc) { fsP(dest).remove(dest); return netFail("kontrola po zapisie niezgodna - plik usuniety"); }
  if (typ != 2) {                                       // klucz do zaszyfrowanej konfiguracji (jesli jest) + kontrola
    uint8_t hb[32], ks[32], km[32];
    if (hexBytes(cfg.tokHash, hb, 32)) {
      String a = "szyfr:" + dlPiasek, b2 = "mac:" + dlPiasek;
      hmacSha256((const char*)hb, 32, a.c_str(), a.length(), ks); hmacSha256((const char*)hb, 32, b2.c_str(), b2.length(), km);
      File kf = LittleFS.open(CFGX_KEY_PATH, "w"); if (kf) { kf.print(hexStr(ks, 32) + hexStr(km, 32)); kf.close(); }
    }
    File pf = fsP(dest).open(dest, "r"); PkgHdr ph; bool zasz = false; uint32_t zp = 0, zl = 0;
    if (pf && pf.read((uint8_t*)&ph, sizeof(ph)) == sizeof(ph) && ph.count <= 8)
      for (int i = 0; i < ph.count; i++) { PkgEnt pe; if (pf.read((uint8_t*)&pe, sizeof(pe)) == sizeof(pe) && pe.offset == CFGX_OFFSET) { zasz = true; zp = pe.dataPos; zl = pe.csize; } }
    if (zasz) {
      String e2;
      bool ok = cfgxOdszyfruj(pf, zp, zl, e2);
      LittleFS.remove(CFGX_DEC_PATH);
      if (!ok) { pf.close(); fsP(dest).remove(dest); LittleFS.remove(CFGX_KEY_PATH); return netFail("konfiguracja w pakiecie: " + e2 + " - plik usuniety"); }
      logText("[PICO] Internet: konfiguracja w pakiecie zaszyfrowana - klucz z hasla i piasku OK\n");
    } else LittleFS.remove(CFGX_KEY_PATH);
    if (pf) pf.close();
    if (dlZasz) logText("[PICO] Konfiguracja w pakiecie zaszyfrowana kluczem Pico\n");
    metaZapisz(1, pkgNastNr(), false, false);
    File m = fsP(PKG_OK_PATH).open(PKG_OK_PATH, "w"); if (m) { m.print(crc, HEX); m.close(); }
    savePkgInfo(); loadPkgMode();
  }
  { File m = LittleFS.open(DL_INFO_PATH, "w"); if (m) { m.printf("%s|%s|%lu|%s", DL_TYPES[typ], wer.c_str(), (unsigned long)size, crcTxt.c_str()); m.close(); } }
  if (czas > mtC) { mtC = czas; saveSettings(); }   // starsze zestawy beda odrzucane
  logf("[PICO] Internet: pobrano %s %s (%lu B, %lu s), suma OK\n", DL_TYPES[typ], wer.c_str(), (unsigned long)size, (unsigned long)((millis() - t0) / 1000));
  queueLora(String("PICO: pobrano ") + DL_TYPES[typ] + " " + wer + " (" + size / 1024 + " KB), suma OK. Wgranie: AKTUALIZUJ_INTERNET", 0);
  return true;
}
void netUpdate() {
  pkgOstatniNa1();
  String di = readFileStr(DL_INFO_PATH); di.trim();
  int p1 = di.indexOf('|'), p2 = di.indexOf('|', p1 + 1), p3 = di.indexOf('|', p2 + 1);
  if (p1 < 0 || p2 < 0 || p3 < 0) { queueLora("PICO: BLAD - nic nie pobrano (najpierw POBIERZ_INTERNET:...)", 0); return; }
  String typ = di.substring(0, p1), wer = di.substring(p1 + 1, p2);
  uint32_t size = strtoul(di.substring(p2 + 1, p3).c_str(), nullptr, 10), crc = strtoul(di.substring(p3 + 1).c_str(), nullptr, 16);
  if (fwState == 1 || pendingFlashAt) { queueLora("PICO: BLAD - trwa inna operacja", 0); return; }
  if (typ == "pico") {
    uint32_t c = 0xFFFFFFFF, got = 0;
    { File f = LittleFS.open(PICO_DL_PATH, "r"); size_t n; while (f && (n = f.read(dlBuf, sizeof(dlBuf))) > 0) { c = crc32Calc(c, dlBuf, n); got += n; rp2040.wdt_reset(); } if (f) f.close(); }
    if (got != size || (~c) != crc) { LittleFS.remove(PICO_DL_PATH); LittleFS.remove(DL_INFO_PATH); queueLora("PICO: BLAD - program Pico uszkodzony w pamieci, usuniety", 0); return; }
    if (!picoBinOk(PICO_DL_PATH)) { LittleFS.remove(PICO_DL_PATH); LittleFS.remove(DL_INFO_PATH);
      logText("[PICO] Odrzucono pobrany program Pico - brak znacznika PICOVER (to nie Pico2W flasher)\n");
      queueLora("PICO: BLAD - pobrany plik to nie program Pico2W flasher, odrzucony", 0); return; }
    { String err;
      if (!wersjaDozwolona(picoBinVer(PICO_DL_PATH), PICO_VERSION, "Program Pico", err)) {
        LittleFS.remove(PICO_DL_PATH); LittleFS.remove(DL_INFO_PATH); queueLora("PICO: BLAD - " + err, 0); return; } }
    LittleFS.remove(PICO_BIN); LittleFS.remove(CFG_PENDING_PATH);
    if (!LittleFS.rename(PICO_DL_PATH, PICO_BIN)) { queueLora("PICO: BLAD - nie mozna przygotowac aktualizacji Pico", 0); return; }
    LittleFS.remove(DL_INFO_PATH);
    { File m = LittleFS.open(PICO_LORA_FLAG, "w"); if (m) { m.print(PICO_WYSW); m.close(); } }
    updOczekZapisz(PICO_BIN);
    picoOTA.begin(); picoOTA.addFile(PICO_BIN); picoOTA.commit();
    logf("[PICO] Aktualizacja Pico %s z internetu - restart za 25 s\n", wer.c_str());
    queueLora(String("PICO: wgrywam Pico ") + wer + " i restartuje sie, potwierdzenie ok. 1-2 min po starcie", 0);
    picoRebootFw = true; picoRebootAt = millis() + 25000;  // czas na wyslanie odpowiedzi LoRa
    return;
  }
  if (!fsP(PKG_OK_PATH).exists(PKG_OK_PATH)) { queueLora("PICO: BLAD - brak pobranego pakietu", 0); return; }
  { String ok = readFileStr(PKG_OK_PATH); ok.trim();
    if (strtoul(ok.c_str(), nullptr, 16) != crc) { queueLora("PICO: BLAD - pakiet na Pico jest inny niz pobrany, pobierz ponownie", 0); return; } }
  if (!heltecMounted) { queueLora("PICO: BLAD - wezel nie jest podlaczony do USB", 0); return; }
  queueLora(String("PICO: wgrywam ") + typ + " " + wer + " do wezla, raport po zakonczeniu" +
            (typ == "pelna" ? " (ok. 3-5 min, wezel w tym czasie milczy)" : " (ok. 1 min)"), 0);
  pendingFlashAt = millis() + 8000;
}
// Rdzen 0: obsluga komend internetowych i opoznionego startu wgrywania
void netService() {
  if (fsReady && fwState != 1 && !upActive && (!nlKalOk || nlKalGen != pklGen || millis() - nlKalMs > 3600000UL)) nlKalibruj();   // od 0.84
  xfUzService();
  { static uint32_t genZ = 0;                         // od 0.79: lista pakietow przygotowana w tle (po starcie i po zmianie) - strona dostaje ja od razu
    if (genZ != pklGen && millis() > 15000UL && fwState != 1 && !upActive) { genZ = pklGen; pakietLista(false); } }
  if (dlReq >= 0) dlKroki();                          // od 0.97: krokami z przerwami (petla i watchdog miedzy krokami)
  if (updReq) { updReq = false; netUpdate(); zasPauza = millis() | 1; }
  if (pkgWgranyFlag) { pkgWgranyFlag = false; metaZapisz(1, metaInt(1, "nr="), true, metaInt(1, "pewny="));
    { String p = infoLine(readFileStr(PKG_INFO_PATH), "partycje:"); File o = (xfStan == 1 ? XfFS : LittleFS).open(WEZEL_PART, "w"); if (o) { o.print(p); o.close(); } }
    if (xfStan == 1) logText("[PICO] Pakiet wgrany w calosci - mozna go oznaczyc jako pewny\n"); }   // od 0.97.j: bez zewn. flasha nie ma pakietow pewnych
  if (pewnyCo.length()) { String co = pewnyCo; pewnyCo = ""; String o; opKtoUstaw("LoRa WGRAJ_PEWNY"); bool ok = pakietAkcja("pewny", co, false, o); queueLora(String("PICO: ") + (ok ? "" : "BLAD WGRAJ_PEWNY - ") + o, 0); }
  if (pendingFlashAt && (int32_t)(millis() - pendingFlashAt) >= 0 && (loraQn == 0 || millis() - pendingFlashAt > 30000)) {
    pendingFlashAt = 0;
    if (fwState == 1 || !heltecMounted) { queueLora("PICO: BLAD - wgrywanie nie ruszylo (wezel odlaczony albo inna operacja)", 0); return; }
    char now[24]; nowStr(now, sizeof(now));
    strncpy(opTime, now, sizeof(opTime) - 1);
    flTylkoOta = false; flTylkoApp = false; flBezCfg = false;
    fwState = 1; fwPct = 0; strcpy(fwMsg, "zlecone (z internetu)");
    reqCmd = 6;
    logText("[PICO] Internet: start wgrywania pobranego pakietu\n");
  }
}
