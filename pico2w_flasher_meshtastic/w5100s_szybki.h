// WERSJA PLIKU: 1.08.za  (rdzen arduino-pico 6.3.2) - sterownik W5100S dla lwIP z trybem ciaglym SPI
//
// Kopia sterownika z rdzenia arduino-pico (libraries/lwIP_w5100/src/utility/w5100.h + w5100.cpp, licencja BSD,
// Copyright (c) 2013 WIZnet Co., Ltd., (c) 2016 Nicholas Humfrey, zrodlo: https://github.com/njh/W5100MacRaw).
// Rdzen zapisuje i czyta bufor ukladu BAJT PO BAJCIE (na kazdy bajt: CS, polecenie, 2 bajty adresu, dane) - ok. 18 us/bajt
// (pomiar 23.12: strona 28 kB w 0,5 s, kawalek pakietu 1,2 s). W5100S (w odroznieniu od W5100) przyjmuje ciag N bajtow
// w jednej ramce SPI z automatycznym zwiekszaniem adresu (karta katalogowa W5100S v1.2.5, rozdz. 5.1.1).
// Zmiany wzgledem oryginalu: wizchip_read_buf / wizchip_write_buf w trybie ciaglym, wlaczanym tylko gdy:
//   - ustawienie W5100S_SZYBKO wlaczone (Wiz5100s::szybkoCfg, ustawiane przez szkic przed begin) i
//   - rejestr wersji VERR (0x0080) = 0x51 (W5100S). Stary W5100 i wylaczone ustawienie = zachowanie oryginalu.
// Od 1.08.za end() czeka na zamkniecie gniazda najwyzej 100 ms (oryginal: bez limitu).
// Reszta (MACRAW, rejestry, przerwania, wysylanie/odbior ramek) bez zmian. Oba warianty sendFrame/readFrame (pbuf i bufor),
// zeby pasowalo do wersji LwipIntfDev w rdzeniu.

#pragma once
#include <stdint.h>
#include <string.h>
#include <Arduino.h>
#include <SPI.h>
#include "lwip/pbuf.h"
#include "lwip/netif.h"
#include <LwipEthernet.h>

class Wiz5100s {
public:
  static inline bool szybkoCfg = true;               // ustawienie (W5100S_SZYBKO) - czytane w begin()

  Wiz5100s(int8_t cs = SS, SPIClass& spi = SPI, int8_t intr = -1) : _spi(spi), _cs(cs), _intr(intr) {}

  bool begin(const uint8_t* mac_address, netif* net) {
    memcpy(_mac_address, mac_address, 6);
    _netif = net;
    pinMode(_cs, OUTPUT);
    wizchip_cs_deselect();
    _burst = false;                                  // reset i odczyt wersji zawsze bajt po bajcie
    wizchip_sw_reset();
    _wersja = wizchip_read(VERR);
    _burst = szybkoCfg && _wersja == 0x51;
    wizchip_write(RMSR, RxBufferSize);
    wizchip_write(TMSR, TxBufferSize);
    setSHAR(_mac_address);
    setSn_MR(Sn_MR_MACRAW);
    setSn_CR(Sn_CR_OPEN);
    if (getSn_SR() != SOCK_MACRAW) return false;
    if (_intr >= 0) { setSn_IR(0xff); setIMR(IM_IR0); }
    return true;
  }
  void end() {
    setSn_CR(Sn_CR_CLOSE);
    setSn_IR(0xFF);
    for (uint32_t t0 = millis(); getSn_SR() != SOCK_CLOSED && millis() - t0 < 100;) ;   // od 1.08.za: limit 100 ms - zawieszony uklad (SPI 0xFF) wieszal rdzen do watchdoga
  }
  uint16_t sendFrame(struct pbuf* p) { return sendRaw((const uint8_t*)p->payload, p->len); }
  uint16_t sendFrame(const uint8_t* buf, uint16_t len) { return sendRaw(buf, len); }
  uint16_t readFrame(uint8_t* buffer, uint16_t bufsize) {
    uint16_t data_len = readFrameSize();
    if (data_len == 0) return 0;
    if (data_len > bufsize) { discardFrame(data_len); return 0; }
    return readFrameData(buffer, data_len);
  }
  bool isLinked() { return true; }
  constexpr bool isLinkDetectable() const { return false; }
  constexpr bool needsSPI() const { return true; }
  bool szybko() const { return _burst; }             // dla szkicu: czy tryb ciagly dziala
  uint8_t wersja() const { return _wersja; }
  netif* _netif;

protected:
  static constexpr bool interruptIsPossible() { return true; }
  static constexpr PinStatus interruptMode() { return LOW; }
  uint16_t readFrameSize() {
    setSn_IR(Sn_IR_RECV);
    uint16_t len = getSn_RX_RSR();
    if (len == 0) return 0;
    uint8_t head[2];
    wizchip_recv_data(head, 2);
    setSn_CR(Sn_CR_RECV);
    uint16_t data_len = head[0];
    data_len = (data_len << 8) + head[1];
    data_len -= 2;
    return data_len;
  }
  void discardFrame(uint16_t framesize) { wizchip_recv_ignore(framesize); setSn_CR(Sn_CR_RECV); }
  uint16_t readFrameData(uint8_t* buffer, uint16_t framesize) {
    wizchip_recv_data(buffer, framesize);
    setSn_CR(Sn_CR_RECV);
    return framesize;
  }

private:
  static const uint16_t TxBufferAddress = 0x4000;
  static const uint16_t RxBufferAddress = 0x6000;
  static const uint8_t  TxBufferSize = 0x3;          // 8 kB
  static const uint8_t  RxBufferSize = 0x3;          // 8 kB
  static const uint16_t TxBufferLength = (1 << TxBufferSize) << 10;
  static const uint16_t RxBufferLength = (1 << RxBufferSize) << 10;
  static const uint16_t TxBufferMask = TxBufferLength - 1;
  static const uint16_t RxBufferMask = RxBufferLength - 1;

  SPIClass& _spi;
  int8_t _cs, _intr;
  uint8_t _mac_address[6];
  bool _burst = false;
  uint8_t _wersja = 0;

  inline void wizchip_cs_select() { digitalWrite(_cs, LOW); }
  inline void wizchip_cs_deselect() { digitalWrite(_cs, HIGH); }

  uint8_t wizchip_read(uint16_t address) {
    wizchip_cs_select();
    _spi.transfer(0x0F); _spi.transfer((address & 0xFF00) >> 8); _spi.transfer(address & 0x00FF);
    uint8_t ret = _spi.transfer(0);
    wizchip_cs_deselect();
    return ret;
  }
  uint16_t wizchip_read_word(uint16_t address) { return ((uint16_t)wizchip_read(address) << 8) + wizchip_read(address + 1); }
  void wizchip_read_buf(uint16_t address, uint8_t* pBuf, uint16_t len) {
    if (!_burst) { for (uint16_t i = 0; i < len; i++) pBuf[i] = wizchip_read(address + i); return; }
    if (!len) return;
    wizchip_cs_select();                             // W5100S: jedna ramka - polecenie, adres startowy, N bajtow danych
    _spi.transfer(0x0F); _spi.transfer((address & 0xFF00) >> 8); _spi.transfer(address & 0x00FF);
    memset(pBuf, 0, len);                            // wysylane bajty w fazie danych odczytu sa pomijane przez uklad
    _spi.transfer(pBuf, len);
    wizchip_cs_deselect();
  }
  void wizchip_write(uint16_t address, uint8_t wb) {
    wizchip_cs_select();
    _spi.transfer(0xF0); _spi.transfer((address & 0xFF00) >> 8); _spi.transfer(address & 0x00FF);
    _spi.transfer(wb);
    wizchip_cs_deselect();
  }
  void wizchip_write_word(uint16_t address, uint16_t word) { wizchip_write(address, (uint8_t)(word >> 8)); wizchip_write(address + 1, (uint8_t)word); }
  void wizchip_write_buf(uint16_t address, const uint8_t* pBuf, uint16_t len) {
    if (!_burst) { for (uint16_t i = 0; i < len; i++) wizchip_write(address + i, pBuf[i]); return; }
    if (!len) return;
    wizchip_cs_select();
    _spi.transfer(0xF0); _spi.transfer((address & 0xFF00) >> 8); _spi.transfer(address & 0x00FF);
    _spi.transfer(pBuf, nullptr, len);               // od 1.08.q: sam nadawczy (rxbuf nullptr = spi_write_blocking), bez kopii do bufora
    wizchip_cs_deselect();
  }
  void wizchip_sw_reset() { setMR(MR_RST); getMR(); setSHAR(_mac_address); }
  void setSn_CR(uint8_t cr) { wizchip_write(Sn_CR, cr); while (wizchip_read(Sn_CR)) ; }
  uint16_t getSn_TX_FSR() {
    uint16_t val = 0, val1 = 0;
    do { val1 = wizchip_read_word(Sn_TX_FSR); if (val1 != 0) val = wizchip_read_word(Sn_TX_FSR); } while (val != val1);
    return val;
  }
  uint16_t getSn_RX_RSR() {
    uint16_t val = 0, val1 = 0;
    do { val1 = wizchip_read_word(Sn_RX_RSR); if (val1 != 0) val = wizchip_read_word(Sn_RX_RSR); } while (val != val1);
    return val;
  }
  void wizchip_send_data(const uint8_t* wizdata, uint16_t len) {
    uint16_t ptr = getSn_TX_WR();
    uint16_t dst_mask = ptr & TxBufferMask, dst_ptr = TxBufferAddress + dst_mask;
    if (dst_mask + len > TxBufferLength) {
      uint16_t size = TxBufferLength - dst_mask;
      wizchip_write_buf(dst_ptr, wizdata, size);
      wizdata += size; size = len - size;
      wizchip_write_buf(TxBufferAddress, wizdata, size);
    } else wizchip_write_buf(dst_ptr, wizdata, len);
    ptr += len;
    setSn_TX_WR(ptr);
  }
  void wizchip_recv_data(uint8_t* wizdata, uint16_t len) {
    uint16_t ptr = getSn_RX_RD();
    uint16_t src_mask = ptr & RxBufferMask, src_ptr = RxBufferAddress + src_mask;
    if ((src_mask + len) > RxBufferLength) {
      uint16_t size = RxBufferLength - src_mask;
      wizchip_read_buf(src_ptr, wizdata, size);
      wizdata += size; size = len - size;
      wizchip_read_buf(RxBufferAddress, wizdata, size);
    } else wizchip_read_buf(src_ptr, wizdata, len);
    ptr += len;
    setSn_RX_RD(ptr);
  }
  void wizchip_recv_ignore(uint16_t len) { uint16_t ptr = getSn_RX_RD(); ptr += len; setSn_RX_RD(ptr); }
  uint16_t sendRaw(const uint8_t* data, uint16_t len) {
    ethernet_arch_lwip_gpio_mask();                  // bez przerwania odbioru w trakcie wysylania (jak w oryginale)
    while (1) {
      uint16_t freesize = getSn_TX_FSR();
      if (getSn_SR() == SOCK_CLOSED) { ethernet_arch_lwip_gpio_unmask(); return -1; }
      if (len <= freesize) break;
    }
    wizchip_send_data(data, len);
    setSn_CR(Sn_CR_SEND);
    while (1) {
      uint8_t tmp = getSn_IR();
      if (tmp & Sn_IR_SENDOK) { setSn_IR(Sn_IR_SENDOK); break; }
      else if (tmp & Sn_IR_TIMEOUT) { setSn_IR(Sn_IR_TIMEOUT); ethernet_arch_lwip_gpio_unmask(); return -1; }
    }
    ethernet_arch_lwip_gpio_unmask();
    return len;
  }

  enum { MR = 0x0000, SHAR = 0x0009, IMR = 0x0016, RMSR = 0x001A, TMSR = 0x001B, VERR = 0x0080 };
  enum { Sn_MR = 0x0400, Sn_CR = 0x0401, Sn_IR = 0x0402, Sn_SR = 0x0403, Sn_TX_FSR = 0x0420, Sn_TX_WR = 0x0424,
         Sn_RX_RSR = 0x0426, Sn_RX_RD = 0x0428 };
  enum { MR_RST = 0x80 };
  enum { IM_IR0 = 0x01 };
  enum { Sn_MR_MACRAW = 0x04 };
  enum { Sn_CR_OPEN = 0x01, Sn_CR_CLOSE = 0x10, Sn_CR_SEND = 0x20, Sn_CR_RECV = 0x40 };
  enum { Sn_IR_RECV = 0x04, Sn_IR_TIMEOUT = 0x08, Sn_IR_SENDOK = 0x10 };
  enum { SOCK_CLOSED = 0x00, SOCK_MACRAW = 0x42 };

  inline void setMR(uint8_t mode) { wizchip_write(MR, mode); }
  inline uint8_t getMR() { return wizchip_read(MR); }
  inline void setIMR(uint8_t mode) { wizchip_write(IMR, mode); }
  inline void setSHAR(const uint8_t* macaddr) { wizchip_write_buf(SHAR, macaddr, 6); }
  inline uint16_t getSn_TX_WR() { return wizchip_read_word(Sn_TX_WR); }
  inline void setSn_TX_WR(uint16_t txwr) { wizchip_write_word(Sn_TX_WR, txwr); }
  inline uint16_t getSn_RX_RD() { return wizchip_read_word(Sn_RX_RD); }
  inline void setSn_RX_RD(uint16_t rxrd) { wizchip_write_word(Sn_RX_RD, rxrd); }
  inline void setSn_MR(uint8_t mr) { wizchip_write(Sn_MR, mr); }
  inline uint8_t getSn_SR() { return wizchip_read(Sn_SR); }
  inline uint8_t getSn_IR() { return wizchip_read(Sn_IR); }
  inline void setSn_IR(uint8_t ir) { wizchip_write(Sn_IR, ir); }
};

using Wiz5100sLwIP = LwipIntfDev<Wiz5100s>;
