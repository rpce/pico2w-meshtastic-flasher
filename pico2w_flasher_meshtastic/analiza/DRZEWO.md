# Drzewo wywołań – Pico2W flasher 1.07

Wygenerowane 2026-12-23 skryptem `zrob_drzewo.py` 1.2 z `%USERPROFILE%\Documents\Arduino\pico2w_flasher_meshtastic\pico2w_flasher_meshtastic.ino` (659 funkcji, 579 zmiennych globalnych). Widok do klikania: `drzewo.html`. Przybliżone: funkcje z lambd (np. obsługa strony w `server.on`) są liczone do funkcji, w której lambda leży; `(wyżej)` = rozwinięte wcześniej, `↺` = rekurencja, `…` = głębiej niż limit. W nawiasach `C0_…`/`CR_…` – ślad watchdoga ustawiany w tej funkcji.

### setup (linia 7374)

- **setup** `CR_IDLE`
  - stos0Maluj
  - strazSnapshot
  - pmEarlyBoot
    - pmScrGet
    - pmGetMs
    - pmScr
      - pmW
    - pmClr
  - logText
    - maskPryw
      - prDomenaKon
    - logAppend
      - logLock
      - bootAppend
    - nowStr
      - timeFromNtp
    - logLock
  - logf
    - logText (wyżej)
  - sesjePrzywroc
    - fsP
      - naPakiet
      - pkgFs
      - naMalym
    - logf (wyżej)
  - strazObszar
  - strazIrqNazwa
  - strazPokaz
    - logf (wyżej)
    - hex8
    - logText (wyżej)
    - strazIrqNazwa
  - hex8
  - hfPokaz
    - logText (wyżej)
    - logf (wyżej)
    - strazObszar
    - hex8
    - strazIrqNazwa
  - crumb
  - fsP (wyżej)
  - readFileStr
    - fsP (wyżej)
  - queueLora
    - logText (wyżej)
    - logf (wyżej)
  - loadSettings
    - fsP (wyżej)
    - logText (wyżej)
    - tokUstaw
      - pbkdf2
        - hmacSha256
          - shaInit
          - shaUpd
            - shaBlock …
          - shaFin
            - shaUpd …
      - hexStr
    - picoIdNowy
      - shaInit
      - shaUpd (wyżej)
      - shaFin (wyżej)
      - hexStr
    - pmTimeOk
    - nazwaOk
    - logf (wyżej)
  - saveSettings
    - apS
    - zapiszBezp
    - fsP (wyżej)
    - logText (wyżej)
  - nlInit
  - mailWczytaj
    - mailFs
      - fsP (wyżej)
    - readFileStr (wyżej)
    - infoLine
    - mailZapiszStan
      - mailFs (wyżej)
  - plytkaWczytaj
    - readFileStr (wyżej)
    - infoLine
  - pmLoadState
    - logf (wyżej)
    - pmSetFlag
      - pmScr (wyżej)
    - logText (wyżej)
    - pmBootselOff
      - pmSetFlag (wyżej)
      - logText (wyżej)
    - readFileStr (wyżej)
    - pmGetMs
  - loadPkgMode
    - fsP (wyżej)
    - infoLine
    - readFileStr (wyżej)
  - rstPinIdle
  - ethPinyWczesnie
    - netEth
    - ethPinZajety
  - xfWykryj
    - nlPrzelacz
      - flushLogToFlash
        - flushLogToFlashImpl
          - c1Cichy
          - zdFlush
            - c1Cichy …
            - fsP …
            - nowStr …
          - lfsZajety
          - wspWez
          - nowStr (wyżej)
          - nlFiltr
          - nlRezerwa
          - nlWolneSzac
            - nlKalibruj …
          - nlUsunNajstarszy
            - nlNazwa …
            - blokiB …
            - mailWl …
            - logText …
          - nlKalibruj
            - nlWolne …
            - logf …
          - logText (wyżej)
          - nlNazwa
          - lzGzip
            - lzByte …
            - lzBits …
            - lzMatch …
            - lzLit …
          - crc32Calc
          - blokiB
          - wspOddaj
      - nlInit
      - mailZapiszStan (wyżej)
      - fsWolne
        - lfsInfo
          - lfsZajety
      - nlNazwa
      - logf (wyżej)
    - xfPinyWolne
    - logf (wyżej)
    - xfPioStart
      - xfDzielnik
        - xfDzielnikMHz
    - logText (wyżej)
    - xfPinyZwolnij
      - xfPioStop
    - xfCmd
      - xfCsL
      - xfXfer
      - xfCsH
    - xfCzytajId
      - xfCsL
      - xfXfer
      - xfCsH
    - xfIdOk
    - xfZegarMHz
      - xfDzielnikMHz
    - saveSettings (wyżej)
  - xfUstaw
    - logf (wyżej)
    - nlPrzelacz (wyżej)
    - pkgUstalGdzie
      - pklZmiana
    - xfCzysc
      - xfMontuj
      - wspWez
      - wspOddaj
      - xfFormatuj
        - xfMontuj
      - logText (wyżej)
      - logf (wyżej)
    - xfUruchom
      - xfMontuj
      - xfTestRW
      - xfZegarMHz (wyżej)
      - saveSettings (wyżej)
      - xfFormatuj (wyżej)
      - nlPrzelacz (wyżej)
      - pkgUstalGdzie (wyżej)
      - logf (wyżej)
  - pkgUstalGdzie (wyżej)
  - pkgSlot1Uzupelnij
    - fsP (wyżej)
    - pkgUstalGdzie (wyżej)
    - slotyZamien
      - pklZmiana
      - pkgUstalGdzie (wyżej)
      - loadPkgMode (wyżej)
    - logText (wyżej)
  - pkgUsunWszedzie
    - pkgUstalGdzie (wyżej)
  - slot2Jest
  - slotyZamien (wyżej)
  - strazStart
    - logText (wyżej)
  - vsysService
    - readVsys
    - logf (wyżej)
    - queueLora (wyżej)
  - netEth
  - ethStart
    - ethPinZajety
    - logf (wyżej)
    - hostUstaw
    - ethPredTxt
    - ethKonfig
      - logf (wyżej)
    - ethMacUstaw
      - macZTekstu
    - macEthText
    - ethInnyModul
      - ethPinZajety
      - logf (wyżej)
      - queueLora (wyżej)
    - ethPredkosc
      - logf (wyżej)
      - ethPredTxt
      - logText (wyżej)
    - ethFlagi
      - logf (wyżej)
    - ethPhyLink
    - queueLora (wyżej)
    - saveSettings (wyżej)
    - ethLaczeTxt
      - ethLaczeTxt1
        - ethRd
    - ethDzierzawaTxt
      - ethDhcp
        - ethUp
    - ethHalfOstrz
      - logText (wyżej)
    - nowStr (wyżej)
    - timeFromNtp
  - netWifi
  - startWifi
    - pmBootselOff (wyżej)
    - logf (wyżej)
    - hostUstaw
    - nowStr (wyżej)
    - timeFromNtp
  - ethPowerDown
    - netEth
    - ethPinZajety
    - logf (wyżej)
  - c0Strona
  - klientIp
  - ipDozwolone
    - ethUp
  - ipOdmowa
    - alarmDodaj
      - nowStr (wyżej)
    - logf (wyżej)
  - handleRoot
    - sendGz
  - sesjaZCiastka
    - klientIp
    - sidZCiastka
    - blokadaSek
      - probaDla
    - ctEq
  - sendGz
  - needAuth
    - c0Strona
    - authOk
      - c0Strona
      - klientIp
      - ipDozwolone (wyżej)
      - ipOdmowa (wyżej)
      - blokadaSek (wyżej)
      - tokenOk
        - klientIp
        - ipDozwolone (wyżej)
        - blokadaSek (wyżej)
        - sidZCiastka
        - ctEq
        - podpisOk
          - hexBytes
          - logf (wyżej)
          - hmacSha256 (wyżej)
          - ctEq
          - hexStr
          - licOk
        - logf (wyżej)
        - zlaProba
          - probaDla
          - logf (wyżej)
          - klientTyp
          - alarmDodaj (wyżej)
          - queueLora (wyżej)
      - domyslneHasla
      - uriBezZmianyHasel
      - audytOp
        - opKtoUstaw
        - logf (wyżej)
  - handleStatus
    - lfsInfo (wyżej)
    - lfsZajety
    - slot2Jest
    - fsP (wyżej)
    - fwStateName
    - brTxt
      - upSek
      - timeFromNtp
    - downgradeOk
    - downgradeTxt
      - downgradeOk
    - czasTxt
    - myIp
      - ethUp
    - netEth
    - ethTxt
      - netEth
    - vsysTxt
    - termTxt
    - mbTxt
      - mbSwiezy
    - domyslneHasla
    - obciazenieTxt
    - xfTxt
    - mqttTxt
    - ruchTxt
    - netTxt
    - apTxt
      - apAktywne
        - netWifi
    - logiFlashTxt
      - nlWolneMail
        - nlWolneSzac (wyżej)
      - nlRezerwa
    - mailWl
    - stanTxt
      - awTrwa
      - awTxt
      - czasTxt
      - stOzn
      - fwStateName
      - brTxt (wyżej)
      - ethUp
      - netEth
      - ethLaczeTxt1 (wyżej)
      - ethTxt (wyżej)
      - netWifi
      - apTxt (wyżej)
      - petlaObc
      - pmFwOp
      - obcNieTxt
      - termTxt
      - mbTxt (wyżej)
      - domyslneHasla
      - downgradeOk
      - downgradeTxt (wyżej)
      - ochrTxt
      - naprOdliczTxt
        - awTrwa
      - logiFlashTxt (wyżej)
      - mailWl
      - xfTxt
      - pktSuma
        - pktTik
      - naprStanTxt
        - awTxt
        - czasTxt
        - naprLimit
          - timeFromNtp
          - czasTxt
      - wzTxt
  - handleLog
    - logSince
  - handlePicoLog
    - picoLogSnapshot
  - handleDownload
    - picoLogSnapshot
  - handleDownloadPico
    - picoLogSnapshot
    - zdFlushPub
      - zdFlush (wyżej)
    - fsP (wyżej)
  - handleDownloadFlash
    - lfsZajety
    - handleDownload (wyżej)
    - flushLogToFlash (wyżej)
    - wspWez
    - nlNazwa
    - lzGunzip
      - lzGetBit
      - lzGetBits
        - lzGetBit
      - lzSym
        - lzGetBit
    - wspOddaj
  - handleDownloadFlashGz
    - lfsZajety
    - flushLogToFlash (wyżej)
    - pobrZakres
    - nlNazwa
    - pobrWyslij
      - logText (wyżej)
    - mailZapiszStan (wyżej)
  - handleDownloadFlashZip
    - lfsZajety
    - handleDownload (wyżej)
    - flushLogToFlash (wyżej)
    - pobrZakres
    - nowStr (wyżej)
    - mailZip
      - zipCzas
        - timeFromNtp
      - nlNazwa
      - zipNazwa
      - zipU32
        - b64Dane
          - b64Flush
            - pobrWyslij …
            - mailStraz …
            - mailHttp …
          - b64Grp
            - b64Put …
      - zipU16
        - b64Dane (wyżej)
      - b64Dane (wyżej)
    - b64Koniec
      - b64Flush (wyżej)
      - b64Grp (wyżej)
      - b64Put
        - b64Flush (wyżej)
    - mailZapiszStan (wyżej)
  - handleDownloadBoot
    - lfsZajety
  - handleDownloadScript
    - logText (wyżej)
  - handleSettingsGet
    - krtTxt
      - loraAdres
    - pmActive
    - macEthText
    - xfTxt
    - mbUstTxt
    - ipTxt
    - brTxt (wyżej)
  - handleApWez
    - apZnajdz
    - macApText
    - brTxtCzas
    - apPrzyp
    - macZ
    - apZapiszPrzyp
      - macApText
      - saveSettings (wyżej)
    - logf (wyżej)
    - klientIp
    - brCzas
  - handleSettingsPost
    - hexBytes
    - hmacSha256 (wyżej)
    - pbkdf2 (wyżej)
    - hexStr
    - macZTekstu
    - macEthText
    - brCzas
    - ipLoraParse
      - staIpOk
    - staIpOk
    - urlOk
    - gpioOk
    - ethPinZajety
    - pmTimeOk
    - mbSprawdz
      - mbParsujJeden
    - komZastrzezona
    - nazwaOk
    - netEth
    - sesjeKasuj
    - logf (wyżej)
    - klientIp
    - saveSettings (wyżej)
    - xfZegar
      - xfZegarMHz (wyżej)
    - xfTestReczny
      - xfWykryj (wyżej)
      - xfUruchom (wyżej)
      - saveSettings (wyżej)
    - xfUstaw (wyżej)
    - brWlacz
      - brRozlacz
        - logf (wyżej)
      - logf (wyżej)
      - upSek
      - brTxt (wyżej)
    - rstPinIdle
    - logText (wyżej)
  - authOk (wyżej)
  - pmFwOp
  - pmSetFlag (wyżej)
  - pkgOstatniNa1
    - pkgSlotZ
      - pkgKolejnosc
        - fsP (wyżej)
        - slot2Jest
        - metaInt
          - infoLine
          - metaTxt
            - readFileStr …
      - metaInt (wyżej)
    - slotyZamien (wyżej)
  - ustawUsun
  - blokadaSek (wyżej)
  - hexStr
  - hexBytes
  - hmacSha256 (wyżej)
  - ctEq
  - zlaProba (wyżej)
  - dobraProba
    - probaDla
  - pmExtend
  - domyslneHasla
  - downgradeOk
  - downgradeUstaw
    - saveSettings (wyżej)
  - downgradeTxt (wyżej)
  - mailWl
  - mailSzacunek
    - nlRozmiar
  - plytkaTxt
    - fsP (wyżej)
    - celZPakietu
      - celZLinii
      - infoLine
      - readFileStr (wyżej)
  - plytkaZgoda
    - fsP (wyżej)
    - celZPakietu (wyżej)
    - logf (wyżej)
  - xfTestReczny (wyżej)
  - pkgKolejnosc (wyżej)
  - infoLine
  - metaTxt (wyżej)
  - pakietLista
    - pkgKolejnosc (wyżej)
    - slotPlik
      - readFileStr (wyżej)
      - fsP (wyżej)
    - infoLine
    - fsP (wyżej)
    - metaInt (wyżej)
    - slotPelny
      - infoLine
  - pakietAkcjaK
    - pkgSlotZ (wyżej)
    - metaInt (wyżej)
    - infoLine
    - slotPlik (wyżej)
    - slot2Usun
      - pklZmiana
    - logf (wyżej)
    - pakietUsun
      - pklZmiana
      - metaInt (wyżej)
      - fsP (wyżej)
      - infoLine
      - readFileStr (wyżej)
      - pkgUsunWszedzie (wyżej)
      - slot2Jest
      - slotyZamien (wyżej)
      - loadPkgMode (wyżej)
      - logf (wyżej)
    - slotyZamien (wyżej)
    - readFileStr (wyżej)
    - slotPelny (wyżej)
    - fwVersionFromPkg
      - infoLine
      - readFileStr (wyżej)
    - celZPakietu (wyżej)
    - plytkaOk
      - logf (wyżej)
      - infoLine
      - readFileStr (wyżej)
      - queueLora (wyżej)
    - slot2Jest
    - metaZapisz
      - pklZmiana
      - infoLine
      - metaTxt (wyżej)
      - fsP (wyżej)
    - fsP (wyżej)
    - logText (wyżej)
    - nowStr (wyżej)
  - wzOdNowa
    - wzWczytaj
      - fsP (wyżej)
    - wzZapisz
      - fsP (wyżej)
    - naprawaZapis
      - logf (wyżej)
  - kopiaPrzywrocStart
    - kopiaUzyt
      - lfsZajety
      - kopiaFs
      - ver3
      - fwVersionFromPkg (wyżej)
      - verCmp
    - wspWez
    - kopiaFs
    - wspOddaj
    - pkgKlucz
      - hexBytes
      - hexStr
      - saveSettings (wyżej)
      - logText (wyżej)
    - cfgpStrumien
      - hmacSha256 (wyżej)
    - shaInit
    - shaUpd (wyżej)
    - shaFin (wyżej)
    - pbVarint
    - logf (wyżej)
  - kopiaUsun
    - kopiaFs
    - logf (wyżej)
  - nvsWgr
  - nvsGdzie
    - partGdzie
      - infoLine
      - readFileStr (wyżej)
      - fsP (wyżej)
  - awTrwa
  - awStop
    - logf (wyżej)
    - awKoniec
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - awEtapNa
        - awZapisz
          - fsP (wyżej)
        - logf (wyżej)
        - fsP (wyżej)
  - naprOdblokuj
    - nStWczytaj
      - fsP (wyżej)
    - nStZapisz
      - fsP (wyżej)
    - naprawaZapis (wyżej)
  - pakietUsun (wyżej)
  - wezelZapomnij
    - flushLogToFlash (wyżej)
    - fsP (wyżej)
    - nlUsunNajstarszy (wyżej)
    - nlInit
    - saveSettings (wyżej)
    - logText (wyżej)
  - sidZCiastka
  - handleFwStatus
    - fwStateName
  - handleInfo
    - lfsZajety
    - fsP (wyżej)
    - readFileStr (wyżej)
    - naprawyTxt
      - kopiaTxt
        - lfsZajety
        - kopiaFs
      - czasTxt
  - flushLogToFlash (wyżej)
  - myIp (wyżej)

### loop (linia 10397)

- **loop** `C0_APWEZ, C0_BRIDGE, C0_INNE, C0_LOGFLASH, C0_LORA, C0_MAIL, C0_MODBUS, C0_MQTT, C0_PLYTKA, C0_POWMAN, C0_PRACA, C0_SIEC, C0_STRONA, C0_USBPOWROT, C0_ZDARZ`
  - cfgZRdzenia1Usluga
    - saveSettings (wyżej)
  - petlaTik
  - zasobyService
    - lw1Raport
      - hex8
      - logText (wyżej)
    - pmFwOp
    - zasOstrzez
      - logf (wyżej)
      - queueLora (wyżej)
    - najwiekszyBlok
    - zasFlashWolne
      - lfsInfo (wyżej)
    - logf (wyżej)
    - zasobyTxt
      - lfsInfo (wyżej)
      - stos0Wolne
    - ethFlagiTxt
  - usbBootFixService
    - logText (wyżej)
    - usbDevicePresent
    - flushLogToFlash (wyżej)
    - plannedReboot
  - vsysService (wyżej)
  - naprawaService
    - awService
      - fsP (wyżej)
      - logText (wyżej)
      - awEtapNa (wyżej)
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - logf (wyżej)
      - awSprawdz
      - awKoniec (wyżej)
      - awZlec
        - pkgMoz
          - pkgSlotZ (wyżej)
          - slotyZamien (wyżej)
          - pkgSlot1Uzupelnij (wyżej)
          - fsP (wyżej)
          - readFileStr (wyżej)
          - infoLine
        - krokCo
          - kopiaUzyt (wyżej)
        - logf (wyżej)
        - pkgSlotZ (wyżej)
        - opKtoUstaw
        - pakietAkcjaK (wyżej)
      - kopiaUzyt (wyżej)
      - kopiaFs
      - timeFromNtp
      - kopiaPrzywrocStart (wyżej)
      - awPinLicz
        - domyslneHasla
        - hexBytes
        - hmacSha256 (wyżej)
        - pinOczywisty
      - pkgMoz (wyżej)
      - krokCo (wyżej)
    - awTrwa
    - swService
      - verCmp
      - downgradeOk
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - awTrwa
      - pkgSlotZ (wyżej)
      - pkgMoz (wyżej)
      - krokCo (wyżej)
      - opKtoUstaw
      - pakietAkcjaK (wyżej)
      - logf (wyżej)
      - otaUsbTrwa
      - obronaWstrzymana
        - awTrwa
        - otaUsbTrwa
      - slotWer
        - infoLine
        - slotPlik (wyżej)
        - readFileStr (wyżej)
    - kpReakcja
      - naprawaZapis (wyżej)
      - logf (wyżej)
      - legalnyMs
      - awTrwa
      - pkt
        - pktTik
        - pktProgi
          - pktSuma (wyżej)
          - naprawaZapis (wyżej)
          - dostOkno
          - queueLora (wyżej)
      - queueLora (wyżej)
      - timeFromNtp
      - lfsZajety
      - kopiaFs
      - kopiaDoB
        - kopiaFs
        - logf (wyżej)
      - kopiaPrzywrocStart (wyżej)
    - nStWczytaj (wyżej)
    - naprUzbrService
      - nStZapisz (wyżej)
      - naprawaZapis (wyżej)
    - naprTrwaService
      - logf (wyżej)
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - pkgMoz (wyżej)
      - krokNast
        - krokPoziom
        - ochrTxt
        - krokCo (wyżej)
      - naprKrok
        - pkgMoz (wyżej)
        - krokCo (wyżej)
        - kopiaPrzywrocStart (wyżej)
        - opKtoUstaw
        - pkgSlotZ (wyżej)
        - pakietAkcjaK (wyżej)
      - ochrTxt
      - nTrStart
    - wzService
      - wzWczytaj (wyżej)
      - logText (wyżej)
      - logf (wyżej)
      - wzBity
      - naprawaZapis (wyżej)
      - verCmp
      - queueLora (wyżej)
      - wzZapisz (wyżej)
    - rxService
      - pkt (wyżej)
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
    - naprOcenaService
      - nOcZapisz
        - nStWczytaj (wyżej)
        - nStZapisz (wyżej)
      - naprawaZapis (wyżej)
      - czasTxt
    - dostService
      - dostOkno
      - logText (wyżej)
      - logf (wyżej)
      - czasTxt
      - pkt (wyżej)
      - naprawaZapis (wyżej)
      - dostOdrzuc
        - dostOkno
        - pkt (wyżej)
        - naprawaZapis (wyżej)
        - hexId
        - queueLora (wyżej)
      - dostPrzyjmij
        - dostOkno
        - logf (wyżej)
        - hexId
      - hexId
      - queueLoraReport
        - queueLora (wyżej)
      - dostZmianaKoniec
        - dostOkno
        - pmFwOp
        - hexId
        - logf (wyżej)
        - zmKinds
        - queueLoraReport (wyżej)
        - pkt (wyżej)
        - naprZrobilbym
          - obronaWstrzymana (wyżej)
          - logf (wyżej)
          - otaUsbTrwa
          - pkgMoz (wyżej)
          - krokCo (wyżej)
          - krokiTxt
            - krokCo …
            - krokPoziom …
          - krokNast (wyżej)
          - czasTxt
          - ileOd
          - naprLimit (wyżej)
          - naprawaZapis (wyżej)
          - ochrTxt
          - naprOcenaStart
            - nOcZapisz …
          - dostOkno
          - queueLora (wyżej)
          - naprKrok (wyżej)
          - timeFromNtp
          - nStZapisz (wyżej)
          - nTrStart
      - rytmNadanie
        - dostOkno
        - czasTxt
        - naprawaZapis (wyżej)
        - pkt (wyżej)
        - naprZrobilbym (wyżej)
    - ciszaService
      - naprawaZapis (wyżej)
      - nOcZapisz (wyżej)
      - dostOkno
      - pkt (wyżej)
      - naprZrobilbym (wyżej)
    - werService
      - dostOkno
      - fsP (wyżej)
      - naprawaZapis (wyżej)
    - pkt (wyżej)
    - ileOd
    - naprZrobilbym (wyżej)
    - naprawaZapis (wyżej)
    - wzUczy
    - wzTxt
    - usbProg
      - usbMostek
    - queueLora (wyżej)
    - porService
      - timeFromNtp
      - fsP (wyżej)
      - pkt (wyżej)
  - wspService
    - wspOddaj
    - logf (wyżej)
    - queueLora (wyżej)
    - kopiaZapisz0
      - lfsZajety
      - shaInit
      - shaUpd (wyżej)
      - shaFin (wyżej)
      - kopiaFs
      - kopiaAnaliza
        - pbVarint
        - pbU
          - pbVarint
          - pbSkip
            - pbVarint …
        - pbSkip (wyżej)
        - shaInit
        - shaUpd (wyżej)
        - shaFin (wyżej)
      - legalnyMs
      - pkgKlucz (wyżej)
      - cfgpStrumien (wyżej)
      - kopiaRoznice
        - kopiaSekcje
          - pbVarint
          - pbU (wyżej)
          - pbSkip (wyżej)
      - naprawaZapis (wyżej)
      - wspOddaj
      - pkt (wyżej)
      - queueLora (wyżej)
      - kopiaDoB (wyżej)
      - logf (wyżej)
      - timeFromNtp
  - core1Check
    - logf (wyżej)
    - pulapkaC1
    - logText (wyżej)
    - c1MoznaRestart
      - c1Blokada
      - logf (wyżej)
    - strazPokaz (wyżej)
  - crumb0
  - ethUp
  - bridgeService `C0_BRIDGE, C0_BR_WRITE`
    - upSek
    - brRozlacz (wyżej)
    - logText (wyżej)
    - queueLora (wyżej)
    - ipPrywatne
    - ipDozwolone (wyżej)
    - wezelStartuje
    - flushLogToFlash (wyżej)
    - wspWez
    - logf (wyżej)
    - crumb0
  - apWezService
    - apWczytajPrzyp
      - macZ
    - apAktywne (wyżej)
    - apSkan
      - apZnajdz
      - apPrzyp
      - logf (wyżej)
      - macApText
    - apFwdService
      - apAktywne (wyżej)
      - logf (wyżej)
      - apIpWezla
        - apZnajdz
      - ipPrywatne
      - ipDozwolone (wyżej)
    - apMqService
      - apAktywne (wyżej)
      - ethUp
      - logf (wyżej)
      - logText (wyżej)
      - apIpWezla (wyżej)
      - mqLaczBezpiecznie `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
        - crumb0
    - apNtpService
      - apAktywne (wyżej)
      - timeFromNtp
    - apMcService
      - apAktywne (wyżej)
      - ethUp
      - logText (wyżej)
  - wezelOkService
    - saveSettings (wyżej)
    - logText (wyżej)
  - usbPowrotService
    - awTrwa
    - obronaWstrzymana (wyżej)
    - otaUsbTrwa
    - otaCiszaOk
      - otaUsbTrwa
    - usbProg (wyżej)
    - logText (wyżej)
    - logf (wyżej)
  - loraCmdService
    - loraAdres
    - logf (wyżej)
    - senderAllowed
    - queueLora (wyżej)
    - opKtoUstaw
    - pmExtend
    - zasobyTxt (wyżej)
    - termTxt
    - mbTxt (wyżej)
    - pakietLista (wyżej)
    - pkgOstatniNa1 (wyżej)
    - pakietUsun (wyżej)
    - mailWl
    - mailSzacunek (wyżej)
    - plytkaTxt (wyżej)
    - plytkaZgoda (wyżej)
    - pmFwOp
    - saveSettings (wyżej)
    - myIp (wyżej)
    - brTxt (wyżej)
    - brCzas
    - brWlacz (wyżej)
    - logText (wyżej)
    - nvsWgr
    - nvsGdzie (wyżej)
    - awTrwa
    - kopiaUzyt (wyżej)
    - kopiaPrzywrocStart (wyżej)
    - awStop (wyżej)
    - awTxt
    - downgradeTxt (wyżej)
    - downgradeUstaw (wyżej)
    - pmNextSleep
    - pmSetFlag (wyżej)
    - statusLine
      - ethUp
      - myIp (wyżej)
      - netEth
      - ethTxt (wyżej)
      - brTxt (wyżej)
    - ochrTxt
    - pmStatus
    - readFileStr (wyżej)
    - infoLine
    - vsysTxt
    - urlOk
    - pmTimeOk
    - ipLoraParse (wyżej)
    - netEth
    - isHexStr
    - loadSettings (wyżej)
  - fsP (wyżej)
  - logf (wyżej)
  - pklZmiana
  - naprawaZapis (wyżej)
  - netService
    - nlKalibruj (wyżej)
    - xfUzService
      - nlWolneSzac (wyżej)
    - pakietLista (wyżej)
    - dlKroki
      - logText (wyżej)
      - netDownload
        - netFail
          - logf (wyżej)
          - queueLora (wyżej)
        - domyslneHasla
        - ethUp
        - logf (wyżej)
        - httpOpen
          - urlHost
          - netDostep
          - netProblem
            - netTestTeraz …
            - logf …
        - hmacSha256 (wyżej)
        - ctEq
        - wersjaPoprawna
        - verCmp
        - downgradeOk
        - downgradeTxt (wyżej)
        - pkgPrzedNowym
          - pklZmiana
          - slot2Jest
          - metaInt (wyżej)
          - slot2Usun (wyżej)
          - slotyZamien (wyżej)
          - logText (wyżej)
        - pkgUsunWszedzie (wyżej)
        - loadPkgMode (wyżej)
        - nlUsunWszystkie
          - flushLogToFlash (wyżej)
          - nlUsunNajstarszy (wyżej)
          - logf (wyżej)
          - mailZapiszStan (wyżej)
        - logZwolnij
          - nlKalibruj (wyżej)
          - nlWolneSzac (wyżej)
          - nlUsunNajstarszy (wyżej)
          - logf (wyżej)
        - pkgUsunWewn
          - pkgUstalGdzie (wyżej)
        - cfgpStart
          - pkgKlucz (wyżej)
        - cfgpStop
        - shaInit
        - fsP (wyżej)
        - crc32Calc
        - shaUpd (wyżej)
        - cfgpKawalek
          - cfgpStrumien (wyżej)
        - shaFin (wyżej)
        - hexStr
        - pkgCrcPlik
          - fsP (wyżej)
          - hexBytes
          - crc32Calc
          - cfgpStrumien (wyżej)
        - hexBytes
        - cfgxOdszyfruj
          - readFileStr (wyżej)
          - hexBytes
          - hmacSha256 (wyżej)
          - ctEq
          - hexStr
        - logText (wyżej)
        - metaZapisz (wyżej)
        - pkgNastNr
          - metaInt (wyżej)
          - slot2Jest
        - savePkgInfo
          - fsP (wyżej)
        - saveSettings (wyżej)
        - queueLora (wyżej)
      - queueLora (wyżej)
      - mailPrzedAktualizacja
        - mailWl
        - netDostep
        - logf (wyżej)
        - mailWyslij
          - mailWl
          - ethUp
          - flushLogToFlash (wyżej)
          - nlNazwa
          - ethDzierzawaS
            - ethDhcp …
          - smtpCmd
            - smtpOdp …
          - b64Txt
          - nowStr (wyżej)
          - timeFromNtp
          - myIp (wyżej)
          - zasobyTxt (wyżej)
          - xfTxt
          - mailZal
          - mailZip (wyżej)
          - b64Dane (wyżej)
          - mailRam
            - b64Dane …
          - b64Koniec (wyżej)
          - mailPlik
            - fsP …
            - b64Dane …
          - logf (wyżej)
          - mailZapiszStan (wyżej)
      - nlUsunWszystkie (wyżej)
    - netUpdate
      - pkgOstatniNa1 (wyżej)
      - readFileStr (wyżej)
      - queueLora (wyżej)
      - crc32Calc
      - picoBinOk
        - logText (wyżej)
      - logText (wyżej)
      - wersjaDozwolona
        - logf (wyżej)
        - verCmp
        - downgradeOk
        - downgradeUstaw (wyżej)
      - picoBinVer
        - picoBinTag
      - updOczekZapisz
        - picoBinTag
        - fsP (wyżej)
      - logf (wyżej)
      - fsP (wyżej)
    - metaZapisz (wyżej)
    - metaInt (wyżej)
    - infoLine
    - readFileStr (wyżej)
    - logText (wyżej)
    - opKtoUstaw
    - pakietAkcja
      - pakietAkcjaK (wyżej)
    - queueLora (wyżej)
    - nowStr (wyżej)
  - wifiService
    - logText (wyżej)
    - wifiOff
      - logText (wyżej)
      - ethUp
    - startApOnly
      - logf (wyżej)
    - startWifi (wyżej)
    - logf (wyżej)
  - ethService
    - ethFlagi (wyżej)
    - ethPhyLink
    - ethBeginT
      - ethPredkosc (wyżej)
      - ethFlagi (wyżej)
      - logf (wyżej)
    - ethKonfig (wyżej)
    - logText (wyżej)
    - logf (wyżej)
    - ethPhyDiag
    - ethLaczeTxt (wyżej)
    - ethDzierzawaTxt (wyżej)
    - ethHalfOstrz (wyżej)
    - timeFromNtp
  - ethStraz `C0_ETHSTRAZ, C0_SIEC`
    - logText (wyżej)
    - crumb0
    - ethArp
    - ethPing
    - logf (wyżej)
    - queueLora (wyżej)
    - ethNaprawa
      - ethKonfig (wyżej)
      - ethBeginT (wyżej)
      - logText (wyżej)
    - naprawaZapis (wyżej)
  - ethZapasService
    - ethUp
    - logText (wyżej)
    - queueLora (wyżej)
    - logf (wyżej)
  - checkBootselReset
    - wezelStartuje
    - c1Cichy
    - pmBootselOff (wyżej)
    - logText (wyżej)
    - ustawUsun
    - fsP (wyżej)
    - flushLogToFlash (wyżej)
    - plannedReboot
  - pmService
    - logText (wyżej)
    - pmSetFlag (wyżej)
    - queueLora (wyżej)
    - logf (wyżej)
    - pmBusy
      - pmFwOp
    - pmFwOp
    - pmGoSleep
      - pmBusy (wyżej)
      - logText (wyżej)
      - pmNextSleep
      - pmMeasureLposc
        - pmLposcHz
          - pmClr
          - pmW
          - pmSet
        - pmGetMs
      - logf (wyżej)
      - pmGetMs
      - apiAgoSec
      - ethPowerDown (wyżej)
      - flushLogToFlash (wyżej)
      - wifiOff (wyżej)
      - pmScr (wyżej)
      - pmSet
      - pmClr
      - pmW
      - plannedReboot
  - ledService
  - logFlashService
    - logText (wyżej)
    - wzAnaliza
      - bufSzukaj
    - logf (wyżej)
    - awTrwa
    - flashCzeka
      - c1Cichy
    - flushLogToFlash (wyżej)
  - modbusService
    - logText (wyżej)
    - logf (wyżej)
    - mbTelemetria
      - mbSwiezy
      - putVar
      - logText (wyżej)
      - timeFromNtp
      - logf (wyżej)
    - mbParsujJeden
    - mbCrc
  - termService
    - logText (wyżej)
    - termWyjscie
    - logf (wyżej)
    - termTxt
  - plytkaService
    - logf (wyżej)
    - plytkaZapisz
      - fsP (wyżej)
  - mailService
    - pmFwOp
    - mailWl
    - flashCzeka (wyżej)
    - mailOkresMinal
      - timeFromNtp
    - mailNiewyslane
    - mailProg
      - nlWolneMail (wyżej)
      - nlRezerwa
    - nlWolneMail (wyżej)
    - nlRezerwa
    - netDostep
    - queueLora (wyżej)
    - mailWyslij (wyżej)
    - logf (wyżej)
    - netProblem (wyżej)
  - mqttService
    - mqRozlacz
      - logf (wyżej)
    - ethUp
    - netDostep
    - mqPolacz `C0_MQTT_CONNACK, C0_PRACA`
      - logf (wyżej)
      - mqLaczBezpiecznie (wyżej) `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
      - mqStr
      - mqWyslij
        - mqDl
      - crumb0
      - mqPreset
    - netProblem (wyżej)
    - logf (wyżej)
    - mqOdebrany
      - mqWyslij (wyżej)
      - mqDodaj
    - mqStr
    - mqWyslij (wyżej)
  - ruchService
    - ruchRozlacz
      - logf (wyżej)
    - ethUp
    - mqLaczBezpiecznie (wyżej) `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
    - mqStr
    - mqDl
    - ruchPisz
    - logf (wyżej)
    - timeFromNtp
    - ruchPub
      - mqDl
      - ruchPisz
    - ruchCzytaj
    - ruchLinia
      - ruchBlokada
        - ruchZawiera
      - ruchOdrzuc
        - ruchZawiera
      - timeFromNtp
      - ruchPub (wyżej)
  - mdnsService
    - logf (wyżej)
  - internetService
    - netTestTeraz `C0_SIEC`
      - ethUp
      - crumb0
    - logf (wyżej)
    - mqWznow
    - mailWznow
    - timeFromNtp
  - flushLogToFlash (wyżej)
  - sesjeZapiszRestart
    - fsP (wyżej)
  - plannedReboot
  - syslogService
  - flashCzeka (wyżej)
  - zdFlushPub (wyżej)

### setup1 (linia 10459)

- **setup1** `CR_IDLE, CR_USB_INIT`
  - usbSpinZwolnij
    - spinZajete
  - logf (wyżej)
  - logText (wyżej)
  - crumb
  - usbSpinStart
    - spinZajete
  - usbSpinKoniec
    - spinZajete

### loop1 (linia 10666)

- **loop1** `CR_BR_USB, CR_IDLE, CR_USB_READ, CR_USB_STALL, CR_USB_TASK`
  - strazStart1
  - petlaTik
  - pmCore1Park
  - pmNodeCheck
    - logText (wyżej)
    - apiAgoSec
    - logf (wyżej)
    - apiProbe
      - usbWriteAll
        - otaUsbTrwa
      - apiPump
        - petlaTik
        - readHeltec
          - apiFeed
            - heltecText …
            - apiFrame …
        - usbStallService
          - awTrwa
          - usbProg (wyżej)
          - otaCiszaOk (wyżej)
          - restartUsbHost `CR_USB_DEINIT, CR_USB_INIT`
            - usbDevicePresent …
            - logText …
            - crumb …
            - usbSpinZwolnij …
            - usbSpinStart …
            - usbSpinKoniec …
            - logf …
            - spinWolne …
          - logf (wyżej)
    - nodeRecover
      - awTrwa
      - naprawaZapis (wyżej)
      - logf (wyżej)
      - logText (wyżej)
      - usbDevicePresent
      - restartUsbHost (wyżej) `CR_USB_DEINIT, CR_USB_INIT`
      - nodeAliveAfter
        - apiPump (wyżej)
        - apiProbe (wyżej)
      - resetNodeFull
        - logText (wyżej)
        - usbProg (wyżej)
        - runSeqBlocking
          - setLinesBlocking
          - usbWait
        - apiPump (wyżej)
        - waitNodeBoot `CR_BOOTWAIT`
          - crumb
          - apiPump (wyżej)
          - logf (wyżej)
          - logText (wyżej)
          - restartUsbHost (wyżej) `CR_USB_DEINIT, CR_USB_INIT`
      - rstPulse
        - logText (wyżej)
        - logf (wyżej)
        - apiPump (wyżej)
      - waitNodeBoot (wyżej) `CR_BOOTWAIT`
      - queueLora (wyżej)
  - logText (wyżej)
  - restartUsbHost (wyżej) `CR_USB_DEINIT, CR_USB_INIT`
  - crumb
  - usbProg (wyżej)
  - awTik
  - logf (wyżej)
  - usbDevicePresent
  - awTrwa
  - resetNodeFull (wyżej)
  - flashCzeka (wyżej)
  - wezelStartuje
  - logApiService
    - apiConnect `CR_API`
      - crumb
      - fwSet
        - logf (wyżej)
      - usbWriteAll (wyżej)
      - apiPump (wyżej)
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - logText (wyżej)
    - pbVarint
    - pbSkip (wyżej)
    - putVar
    - put32
    - logf (wyżej)
  - apiStalaService
    - obronaWstrzymana (wyżej)
    - apiConnect (wyżej) `CR_API`
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - logText (wyżej)
  - setLinesBlocking
  - apiConnect (wyżej) `CR_API`
  - usbWriteAll (wyżej)
  - apiPump (wyżej)
  - sondaDtr
    - logText (wyżej)
    - setLinesBlocking
    - usbWait
  - queueLoraReport (wyżej)
  - opKtoUstaw
  - etapZapisz
    - readFileStr (wyżej)
    - logf (wyżej)
    - flushLogToFlash (wyżej)
  - fwSet (wyżej)
  - flashPackage `CR_ETAP_FS, CR_FLASH`
    - fwSet (wyżej)
    - flashFail
      - logText (wyżej)
      - fwSet (wyżej)
    - pkgCrcOk
      - readFileStr (wyżej)
      - pkgCrcPlik (wyżej)
    - fsP (wyżej)
    - logText (wyżej)
    - queueLora (wyżej)
    - fwVersionFromPkg (wyżej)
    - apiProbe (wyżej)
    - wersjaPoprawna
    - logf (wyżej)
    - cfgZRdzenia1
      - saveSettings (wyżej)
    - awTrwa
    - wersjaDozwolona (wyżej)
    - celZPakietu (wyżej)
    - plytkaOk (wyżej)
    - sendConfigAny
      - sendConfig `CR_CFG`
        - cfgFail
          - fwSet (wyżej)
        - apiConnect (wyżej) `CR_API`
        - logf (wyżej)
        - put32
        - fwSet (wyżej)
        - crumb
        - usbWriteAll (wyżej)
        - apiPump (wyżej)
        - apiWaitReboot `CR_REBOOTWAIT`
          - crumb
          - apiPump (wyżej)
          - usbWriteAll (wyżej)
          - logText (wyżej)
          - waitNodeBoot (wyżej) `CR_BOOTWAIT`
          - apiConnect (wyżej) `CR_API`
          - logf (wyżej)
      - cfgpOdszyfruj
        - readFileStr (wyżej)
        - hexBytes
        - cfgpStrumien (wyżej)
      - cfgxOdszyfruj (wyżej)
      - cfgFail (wyżej)
    - queueLoraReport (wyżej)
    - noteNodeInfo
      - readFileStr (wyżej)
      - infoLine
      - opTimeStr
      - fsP (wyżej)
    - crumb
    - etapZapisz (wyżej)
    - espEnterAndSync
      - espParserReset
      - usbMostek
      - usbProg (wyżej)
      - logf (wyżej)
      - usbWait
      - progUsbDoRom
        - progUsbDoRomI
          - usbWait
          - logf (wyżej)
          - usbProg (wyżej)
          - runSeqBlocking (wyżej)
          - logText (wyżej)
      - logText (wyżej)
      - runSeqBlocking (wyżej)
      - espSync
        - usbWait
        - drainUsb
        - logf (wyżej)
        - espCmd
          - espSend
            - put32 …
            - usbWriteAll …
          - espRecv
            - logf …
        - espParserReset
        - logText (wyżej)
        - espWylaczWatchdogi
          - espWriteReg
            - put32 …
            - espCmd …
          - espReadReg
            - put32 …
            - espCmd …
          - logText (wyżej)
    - espCmd (wyżej)
    - put32
    - timeoutPerMb
    - partGdzie (wyżej)
    - nvsWgr
    - nvsGdzie (wyżej)
    - nvsKasujRom
      - espCmd (wyżej)
      - put32
      - logf (wyżej)
    - espZwolnijStartProg
      - espReadReg (wyżej)
      - logText (wyżej)
      - put32
      - espCmd (wyżej)
    - runSeqBlocking (wyżej)
    - waitNodeBoot (wyżej) `CR_BOOTWAIT`
    - readFileStr (wyżej)
    - infoLine
    - apiPump (wyżej)
  - configFromPackage
    - fwSet (wyżej)
    - cfgFail (wyżej)
    - pkgCrcOk (wyżej)
    - logText (wyżej)
    - fsP (wyżej)
    - sendConfigAny (wyżej)
    - queueLoraReport (wyżej)
    - noteNodeInfo (wyżej)
  - loraQService
    - logText (wyżej)
    - apiConnect (wyżej) `CR_API`
    - apiSendText
      - apiConnect (wyżej) `CR_API`
      - logText (wyżej)
      - chSecure
        - logf (wyżej)
        - logText (wyżej)
      - putVar
      - put32
      - usbWriteAll (wyżej)
      - apiPump (wyżej)
      - logf (wyżej)
  - espEnterAndSync (wyżej)
  - espZwolnijStartProg (wyżej)
  - runSeqBlocking (wyżej)
  - progUsbDoRom (wyżej)
  - usbMostek
  - startSeq
    - logText (wyżej)
    - logf (wyżej)
  - bootloaderTest
    - logText (wyżej)
    - espEnterAndSync (wyżej)
    - espReadReg (wyżej)
    - logf (wyżej)
    - espZwolnijStartProg (wyżej)
    - runSeqBlocking (wyżej)
  - rstPulse (wyżej)
  - awPinWyslij
    - apiConnect (wyżej) `CR_API`
    - putVar
    - put32
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - logText (wyżej)
  - sondaCisza
    - sondaDtr (wyżej)
    - apiConnect (wyżej) `CR_API`
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - logText (wyżej)
  - nvsKasujTeraz
    - nvsGdzie (wyżej)
    - logf (wyżej)
    - logText (wyżej)
    - espEnterAndSync (wyżej)
    - nvsKasujRom (wyżej)
    - espZwolnijStartProg (wyżej)
    - runSeqBlocking (wyżej)
    - queueLora (wyżej)
  - kopiaPrzywrocC1
    - apiConnect (wyżej) `CR_API`
    - putVar
    - put32
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - pbVarint
    - pbSkip (wyżej)
  - runSeq
    - logText (wyżej)
  - readHeltec (wyżej)
  - usbStallService (wyżej)
  - brDoWezla
    - usbWriteAll (wyżej)
  - bootReportService
    - logText (wyżej)
    - apiConnect (wyżej) `CR_API`
    - timeFromNtp
    - queueLora (wyżej)
    - bootTimeStr
      - timeFromNtp
  - mbTxService
    - apiSendData
      - apiConnect (wyżej) `CR_API`
      - putVar
      - put32
      - usbWriteAll (wyżej)
      - apiPump (wyżej)
    - logf (wyżej)
  - mqDolService
    - apiConnect (wyżej) `CR_API`
    - putVar
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
  - kopiaService1
    - awTrwa
    - obronaWstrzymana (wyżej)
    - kopiaJestA
      - kopiaFs
    - legalnyMs
    - wspWez
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - apiConnect (wyżej) `CR_API`
    - wspOddaj
    - logText (wyżej)
  - nodeWatchService
    - apiProbe (wyżej)
    - logf (wyżej)
    - nodeRecover (wyżej)

## Ślady watchdoga – gdzie ustawiane

| Ślad | Funkcja (linia) |
| --- | --- |
| `C0_APWEZ` | loop (10397) |
| `C0_BRIDGE` | bridgeService (6751), loop (10397) |
| `C0_BR_WRITE` | bridgeService (6751) |
| `C0_ETHSTRAZ` | ethStraz (7238) |
| `C0_INNE` | loop (10397) |
| `C0_LOGFLASH` | loop (10397) |
| `C0_LORA` | loop (10397) |
| `C0_MAIL` | loop (10397) |
| `C0_MAIL_HTTP` | mailHttp (6106) |
| `C0_MODBUS` | loop (10397) |
| `C0_MQTT` | loop (10397) |
| `C0_MQTT_CONNACK` | mqPolacz (5537) |
| `C0_MQTT_DNS` | mqLaczBezpiecznie (5510) |
| `C0_MQTT_TCP` | mqLaczBezpiecznie (5510) |
| `C0_PLYTKA` | loop (10397) |
| `C0_POWMAN` | loop (10397) |
| `C0_PRACA` | loop (10397), mqLaczBezpiecznie (5510), mqPolacz (5537) |
| `C0_SIEC` | ethStraz (7238), loop (10397), netTestTeraz (5459) |
| `C0_STRONA` | loop (10397) |
| `C0_USBPOWROT` | loop (10397) |
| `C0_ZDARZ` | loop (10397) |
| `CR_API` | apiConnect (2086) |
| `CR_BOOTWAIT` | waitNodeBoot (2213) |
| `CR_BR_USB` | loop1 (10666) |
| `CR_CFG` | sendConfig (2356) |
| `CR_ETAP_FS` | flashPackage (2855) |
| `CR_FLASH` | flashPackage (2855) |
| `CR_IDLE` | loop1 (10666), setup (7374), setup1 (10459) |
| `CR_REBOOTWAIT` | apiWaitReboot (2179) |
| `CR_USB_DEINIT` | restartUsbHost (1068) |
| `CR_USB_INIT` | restartUsbHost (1068), setup1 (10459) |
| `CR_USB_READ` | loop1 (10666) |
| `CR_USB_STALL` | loop1 (10666) |
| `CR_USB_TASK` | loop1 (10666) |

## Zmienne globalne wg rdzeni

Rdzeń 0 = sieć (setup/loop), rdzeń 1 = USB (setup1/loop1, callbacki TinyUSB), przerwanie = strażnik. Stałe (`const`/`constexpr`) pominięte. Zmienna lokalna o tej samej nazwie da fałszywe trafienie.

wspolna: 235 · przerwanie: 4 · rdzen 0: 281 · rdzen 1: 57 · poza funkcjami: 1 · biblioteka: 1

**Do sprawdzenia** (to nie wykryte błędy, tylko miejsca do przejrzenia: wspólna zmienna bez `volatile` i bez muteksu bywa poprawna, np. zapisywana tylko przed startem drugiego rdzenia): `bootBuf`, `brKoniecMs`, `brSt`, `c1FwOst`, `cfg`, `chunkBuf`, `cmdBuf`, `dAdmLokMs`, `dAdmOkMs`, `dBleAuthMs`, `dostQ`, `dOstZmMs`, `dOstZmZr`, `dSekcje`, `dWifiMs`, `etapStartCzas`, `etapStartTryb`, `flogSaved`, `fwMsg`, `kpRestMs`, `mailNr`, `MalyFS`, `malyOk`, `mbTx`, `naprObs`, `naprOstOk`, `naprOstOkMs`, `naprZrob`, `nlBytes`, `nlDelta`, `nlFirst`, `nlFs`, `nlGzSesja`, `nlKalGen`, `nlKalMs`, `nlKalOk`, `nlKalWolne`, `nlNext`, `nlRawSesja`, `nodeDev`, `nodeEnv`, `nodeFw`, `nodeLong`, `nodeShort`, `nwLastCheck`, `opKto`, `opTime`, `petla`, `pklGen`, `pktB`, `pktGodz`, `plEnv`, `plHwZ`, `plogSaved`, `plogTotal`, `plZgoda`, `pmApiAgoBoot`, `pmOn`, `pmWoke`, `proby`, `ramMinWolne`, `rstPulseAt`, `swRatMs`, `wz`, `wzOpMs`, `XfFS`, `xfStan`, `zdBlad`, `zdOdMaila`

| Zmienna | Linia | volatile | Klasa | Uwagi | Funkcje |
| --- | --- | --- | --- | --- | --- |
| `apiNodeNum` | 482 | tak | wspolna |  | kopiaDodaj, apiFrame, logApiService, apiConnect, awPinWyslij, kopiaPrzywrocC1, apiWaitReboot, sendConfig … (+6) |
| `apiOstMs` | 685 | tak | wspolna |  | apiFrame, swService |
| `apiReg` | 718 | tak | wspolna |  | apiFrame, naprawaService |
| `apiRegMs` | 718 | tak | wspolna |  | apiFrame, naprawaService |
| `apiStala` | 479 | tak | wspolna |  | usbWriteAll, apiSendText, apiStalaService, logApiService, sondaCisza, mqDolService, kopiaService1, kpReakcja … (+2) |
| `awEtap` | 677 | tak | wspolna |  | awTrwa, naprStanTxt, awZapisz, awEtapNa, awTxt, awStop, awService |
| `awLan` | 679 | tak | wspolna |  | awTik, awKoniec, awService |
| `awLanCrash` | 679 | tak | wspolna |  | awTik, awKoniec, awService, heltecText |
| `awPin` | 680 | tak | wspolna |  | awPinWyslij, awService |
| `awPustyIle` | 679 | tak | wspolna |  | awKoniec, awService, heltecText |
| `awTikIle` | 678 | tak | wspolna |  | awTik, naprOcenaStart, naprOcenaService, awEtapNa, awSprawdz, awService |
| `awTikMs` | 678 | tak | wspolna |  | awTik, kopiaService1, kpReakcja, awSprawdz, awService, swService, heltecText |
| `awZglos` | 679 | tak | wspolna |  | awKoniec, awService, loop1 |
| `bootBuf` | 657 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | bootAppend, logFlashService, heltecText |
| `bootLen` | 657 | tak | wspolna |  | bootAppend, logFlashService, heltecText |
| `bootMesh` | 661 | tak | wspolna |  | logFlashService, heltecText |
| `bootReportWanted` | 343 | tak | wspolna |  | bootReportService, setup |
| `bootRom` | 660 | tak | wspolna |  | logFlashService, heltecText |
| `bootStan` | 658 | tak | wspolna |  | flashCzeka, bootAppend, handleStatus, logFlashService, handleDownloadBoot, dostService, stanTxt, heltecText |
| `bootStartMs` | 659 | tak | wspolna |  | flashCzeka, apiStalaService, logApiService, logFlashService, heltecText |
| `brActive` | 294 | tak | wspolna |  | tuh_cdc_umount_cb, apiStalaService, logApiService, apiConnect, configFromPackage, flashPackage, flushLogToFlashImpl, logFlashService … (+25) |
| `brDown` | 278 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, wspService, readHeltec |
| `brKoniecApi` | 296 | tak | wspolna |  | apiStalaService, brRozlacz, loop1 |
| `brKoniecMs` | 295 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logFlashService, brRozlacz, dostZmianaKoniec, legalnyMs |
| `brLost` | 298 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brMqPom` | 301 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brPelny` | 301 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brRamekUp` | 301 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brRebootMs` | 303 | tak | wspolna |  | bridgeService, loop1, heltecText |
| `brSt` | 300 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | brDoWezla, bridgeService, loop1 |
| `brUp` | 278 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, wspService, loop1 |
| `brWezRst` | 302 | tak | wspolna |  | tuh_cdc_umount_cb, logFlashService, checkBootselReset, bridgeService, wspService, heltecText |
| `c1FwOst` | 4068 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1FwReq` | 4068 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1Obr` | 284 | tak | wspolna |  | wspService, loop1 |
| `c1OkReq` | 4068 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1Restart` | 446 | tak | wspolna |  | core1Check, setup1 |
| `c1StartMs` | 447 | tak | wspolna |  | restartUsbHost, usbPowrotService, setup1, loop1 |
| `cdcIdx` | 936 | tak | wspolna |  | startSeq, runSeq, tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, setLinesBlocking, sondaDtr, drainUsb … (+28) |
| `cfg` | 129 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | ethMacUstaw, ruchDodaj, maskPryw, logText, apiFrame, noteNodeInfo, chSecure, apiSendText … (+141) |
| `chDown` | 498 | tak | wspolna |  | apiFrame, mqPolacz |
| `chNazwa` | 498 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqPolacz |
| `chunkBuf` | 292 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | kopiaDodaj, kopiaPrzywrocC1, handleFwChunkData, chunkShaOk, handleFwChunkDone, handleFwEnd, flushLogToFlashImpl, handleDownloadFlash … (+7) |
| `cmdBuf` | 340 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | loraCmd, loraCmdService |
| `cmdFrom` | 340 | tak | wspolna |  | loraCmd, loraCmdService |
| `cmdPending` | 340 | tak | wspolna |  | loraCmd, loraCmdService |
| `core1Beat` | 443 | tak | wspolna |  | c1Cichy, usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, pkgCrcPlik, setup … (+4) |
| `core1Parked` | 544 | tak | wspolna |  | pmGoSleep, pmCore1Park, core1Check |
| `dAdmLokMs` | 8869 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostService, legalnyMs |
| `dAdmOkMs` | 8869 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostPrzyjmij, dostZmianaKoniec, dostService, legalnyMs |
| `dBleAuthMs` | 8869 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, dostService, legalnyMs |
| `dlKrokiTrwa` | 763 | tak | wspolna |  | flashCzeka, stanTxt, zasobyService, dlKroki |
| `dostQ` | 8709 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostPush, dostService |
| `dostR` | 8709 | tak | wspolna |  | dostPush, dostService |
| `dostW` | 8709 | tak | wspolna |  | dostPush, dostService |
| `dOstZmMs` | 8872 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, rytmNadanie, legalnyMs, kopiaZapisz0 |
| `dOstZmZr` | 8872 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, rytmNadanie, legalnyMs, kopiaZapisz0 |
| `dSekcje` | 671 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostLinia, dostZmianaKoniec |
| `dSekcjeMs` | 671 | tak | wspolna |  | dostLinia, dostZmianaKoniec, kopiaService1 |
| `dWifiMs` | 8869 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, dostService, legalnyMs |
| `etapPkgOk` | 579 | tak | wspolna |  | setup, loop1 |
| `etapStart` | 579 | tak | wspolna |  | setup, loop1 |
| `etapStartCzas` | 579 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `etapStartProba` | 579 | tak | wspolna |  | setup, loop1 |
| `etapStartTryb` | 579 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `fabrKandMs` | 718 | tak | wspolna |  | naprawaService, heltecText |
| `fabrTrwa` | 672 | tak | wspolna |  | obronaWstrzymana, configFromPackage, heltecText |
| `flBezCfg` | 441 | tak | wspolna |  | etapZapisz, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flogLastMs` | 4540 |  | wspolna | wspolna bez volatile - pod muteksem | flushLogToFlashImpl, logFlashService |
| `flogSaved` | 4540 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logFlashService, brRozlacz |
| `flTylkoApp` | 440 | tak | wspolna |  | etapZapisz, noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flTylkoOta` | 439 | tak | wspolna |  | noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flushMtx` | 4686 |  | wspolna |  | flushLogToFlash |
| `fsReady` | 551 | tak | wspolna |  | plytkaService, handleDownloadPico, nlPrzelacz, flushLogToFlashImpl, zdFlushPub, syslogService, logFlashService, handleDownloadFlash … (+11) |
| `fwMsg` | 454 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fwSet, configFromPackage, pakietUsun, pakietAkcjaK, flashPackage, handleStatus, handleFwBegin, handleFwEnd … (+8) |
| `fwPct` | 453 | tak | wspolna |  | fwSet, flashFail, cfgFail, apiConnect, sendConfig, pakietUsun, pakietAkcjaK, flashPackage … (+9) |
| `fwState` | 452 | tak | wspolna |  | usbWriteAll, flashFail, lfsZajety, pkgSlot1Uzupelnij, apiSendText, apiStalaService, logApiService, cfgFail … (+63) |
| `heltecMounted` | 648 | tak | wspolna |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, apiStalaService, logApiService, bootReportService, pakietAkcjaK, flashPackage … (+30) |
| `kopiaIle` | 1520 | tak | wspolna |  | kopiaDodaj, kopiaService1, kopiaZapisz0 |
| `kopiaN` | 1520 | tak | wspolna |  | kopiaDodaj, kopiaService1, kopiaZapisz0 |
| `kopiaStan` | 1520 | tak | wspolna |  | kopiaService1, kopiaZapisz0 |
| `kopiaWymus` | 1520 | tak | wspolna |  | setup, kopiaService1 |
| `kpIle` | 689 | tak | wspolna |  | kopiaPrzywrocC1, wspService |
| `kpKoniec` | 689 | tak | wspolna |  | kopiaPrzywrocC1, wspService |
| `kpN` | 689 | tak | wspolna |  | kopiaPrzywrocC1, kopiaPrzywrocStart, kpReakcja |
| `kpRestMs` | 700 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | legalnyMs, kopiaZapisz0, kopiaPrzywrocStart |
| `kpWynik` | 689 | tak | wspolna |  | kopiaPrzywrocC1, kopiaPrzywrocStart, wspService |
| `lastApiUse` | 528 | tak | wspolna |  | apiAgoSec, apiConnect, brRozlacz, kopiaService1, apiProbe, nodeWatchService, naprOdliczTxt, loop1 |
| `lastRxMs` | 523 | tak | wspolna |  | otaCiszaOk, apiWaitReboot, waitNodeBoot, ciszaService, naprTrwaService, rxService, naprUzbrService, kopiaService1 … (+9) |
| `lcIdx` | 409 | tak | wspolna |  | queueLora, loraCmdService |
| `logBuf` | 645 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `logHead` | 646 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `logMtx` | 651 |  | wspolna |  | logLock, logAppend, logText, logSince, picoLogSnapshot, handleDownload, zdFlush, flushLogToFlashImpl … (+8) |
| `logNodeNum` | 521 | tak | wspolna |  | runSeqBlocking, apiFrame, apiWaitReboot, waitNodeBoot, sendConfig, handleInfo, krtTxt, loraAdres … (+4) |
| `logTotal` | 653 | tak | wspolna |  | logAppend, logSince, handleDownload, flushLogToFlashImpl, logFlashService, ruchCzytaj, ruchService, mailRam … (+1) |
| `logWrapped` | 647 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `loraPreset` | 499 | tak | wspolna |  | apiFrame, mqPolacz |
| `loraQ` | 336 |  | wspolna | wspolna bez volatile - pod muteksem | queueLora, loraQService, loop1 |
| `loraQMtx` | 338 |  | wspolna |  | queueLora, loraQService, handleSettingsPost, c1Blokada, loop1, loraCmdService |
| `loraQn` | 336 | tak | wspolna |  | queueLora, loraQService, pmService, loop1, netService |
| `loraUsePreset` | 499 | tak | wspolna |  | apiFrame, mqPolacz |
| `lst` | 698 | tak | wspolna |  | lstParsuj, ruchService, kpReakcja |
| `mailNr` | 4534 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlUsunNajstarszy, nlPrzelacz, mailWczytaj, mailZapiszStan, nlUsunWszystkie, mailWyslij, wezelZapomnij, mailNiewyslane … (+2) |
| `MalyFS` | 73 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, ustawUsun, setup |
| `malyOk` | 74 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, handleFwBegin, handleFwChunkDone, handleInfo, loadSettings, saveSettings, zdFlush … (+2) |
| `mbTx` | 5825 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | mbTelemetria, mbTxService |
| `mqDn` | 500 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqDnN` | 500 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqMtx` | 502 |  | wspolna |  | apiFrame, mqOdebrany, mqPolacz, mqttService, mqDolService, c1Blokada |
| `mqUp` | 500 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUpN` | 500 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUtrac` | 501 | tak | wspolna |  | mqDodaj, mqttTxt, mqDolService |
| `mqWez` | 497 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqWezSeq` | 497 | tak | wspolna |  | apiFrame, mqttService |
| `mtLogMs` | 685 | tak | wspolna |  | swService, heltecText |
| `napr` | 8562 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprBootWgr` | 748 | tak | wspolna |  | wzService, naprawaService, heltecText |
| `naprCrashI` | 745 | tak | wspolna |  | nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprawaService, heltecText |
| `naprCrashT` | 745 | tak | wspolna |  | naprawaService, heltecText |
| `naprFabrRodz` | 747 | tak | wspolna |  | naprTrwaService, naprawaService, heltecText |
| `naprI` | 8562 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprMtx` | 8567 |  | wspolna |  | naprawaZapis, naprawyTxt |
| `naprN` | 8562 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprObs` | 8563 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `naprOstOk` | 8565 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `naprOstOkMs` | 8565 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `naprPustyMs` | 749 | tak | wspolna |  | naprOcenaStart, naprOcenaService, naprawaService, heltecText |
| `naprRadioI` | 752 | tak | wspolna |  | nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprawaService, heltecText |
| `naprRestI` | 741 | tak | wspolna |  | rstPolicz, nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprUzbrService, naprawaService |
| `naprRestT` | 741 | tak | wspolna |  | rstPolicz, naprawaService |
| `naprStrazNic` | 750 | tak | wspolna |  | naprOcenaStart, naprOcenaService, naprawaService, nodeRecover |
| `naprZnikI` | 751 | tak | wspolna |  | naprawaService, loop1 |
| `naprZnikT` | 751 | tak | wspolna |  | naprawaService, loop1 |
| `naprZrob` | 8563 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `nlBytes` | 4530 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRozmiar, nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, logiFlashTxt, miejsceNaPakiet … (+4) |
| `nlDelta` | 4559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlUsunNajstarszy, flushLogToFlashImpl |
| `nlFirst` | 4530 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, pobrZakres, handleDownloadFlash, mailWczytaj … (+7) |
| `nlFs` | 4523 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRezerwa, nlInit, nlWolne, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, handleDownloadFlash … (+10) |
| `nlGzSesja` | 4539 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nlKalGen` | 4559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalMs` | 4559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalOk` | 4559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlPrzelacz, xfUzService, netService |
| `nlKalWolne` | 4559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac |
| `nlNext` | 4530 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlPrzelacz, logZwolnij, flushLogToFlashImpl, pobrZakres, handleDownloadFlash, mailWczytaj, nlUsunWszystkie … (+6) |
| `nlRawSesja` | 4539 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nodeDev` | 491 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaService, wezelZapomnij |
| `nodeEnv` | 491 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaTxt, plytkaService, plytkaOk, flashPackage, handleStatus, wezelZapomnij, stanTxt |
| `nodeFw` | 341 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, loraQService, pakietAkcjaK, flashPackage, handleInfo, mailWyslij, wezelZapomnij, werService … (+5) |
| `nodeHw` | 490 | tak | wspolna |  | apiFrame, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij, kopiaZapisz0, kopiaUzyt |
| `nodeLines` | 650 | tak | wspolna |  | wezelOkService, usbPowrotService, loop1, heltecText |
| `nodeLong` | 341 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo, mailWyslij, stanTxt |
| `nodeShort` | 341 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo, stanTxt |
| `nodeTemp` | 483 | tak | wspolna |  | termService, heltecText |
| `nodeTempMs` | 483 | tak | wspolna |  | termService, heltecText |
| `nodeTimeOk` | 835 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodMs` | 836 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodSec` | 836 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nvsWgrMs` | 721 | tak | wspolna |  | nvsWgr, flashPackage, setup, loraCmdService |
| `nvsWynik` | 684 | tak | wspolna |  | nvsKasujTeraz, awService |
| `nwLastCheck` | 10553 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nodeWatchService, naprOdliczTxt |
| `opKto` | 3336 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | opKtoUstaw, loop |
| `opTime` | 471 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | etapZapisz, opTimeStr, pakietAkcjaK, handleFwFlash, handleCfgSend, loop1, netService |
| `otaMs` | 667 | tak | wspolna |  | wzService, awService, swService, nodeWatchService, naprOdliczTxt, heltecText |
| `otaUsbMs` | 668 | tak | wspolna |  | otaUsbTrwa, heltecText |
| `petla` | 8502 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt, obcNieTxt, petlaObc, stanTxt, zasobyService |
| `picoTxIle` | 699 | tak | wspolna |  | apiSendText, ruchService, apiSendData, kpReakcja |
| `pkgNaXf` | 1806 | tak | wspolna |  | pkgFs, pkgUstalGdzie, lfsZajety, pkgSlot1Uzupelnij, slotyZamien, pkgPrzedNowym, pakietLista, pakietAkcjaK … (+2) |
| `pkgWgranyFlag` | 442 | tak | wspolna |  | flashPackage, netService |
| `pklGen` | 1808 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pklZmiana, pakietLista, nlKalibruj, awService, netService |
| `pktB` | 8675 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pktTik, pktSuma, pkt |
| `pktGodz` | 8675 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pktTik, pkt |
| `plEnv` | 2646 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij, stanTxt |
| `plHwZ` | 2646 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaService, plytkaOk, handleStatus, wezelZapomnij |
| `plogBuf` | 789 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plogHead` | 790 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plogSaved` | 792 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, loop |
| `plogTotal` | 792 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logText, zdFlush, syslogService, loop |
| `plogWrapped` | 791 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plZgoda` | 2647 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaZgoda, plytkaOk, handleStatus, setup |
| `plZgodaMs` | 2647 | tak | wspolna |  | plytkaZgoda, plytkaOk, handleStatus, setup |
| `pmApiAgoBoot` | 529 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiAgoSec, pmLoadState |
| `pmCheckDone` | 546 | tak | wspolna |  | pmService, loop1 |
| `pmCheckReq` | 546 | tak | wspolna |  | pmService, loop1 |
| `pmOn` | 538 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmActive, pmSetFlag, pmBootselOff, pmLoadState, pmService, pmExtend, pmStatus … (+5) |
| `pmPark` | 544 | tak | wspolna |  | pmGoSleep, loop1 |
| `pmWoke` | 547 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmEarlyBoot, pmLoadState, pmService, usbBootFixService, kopiaService1, usbPowrotService, loop1 |
| `proby` | 3339 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | progUsbDoRom, progUsbDoRomI, probaDla, blokadaSek, zlaProba, dobraProba, swService |
| `ramMinWolne` | 8503 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt, stanTxt |
| `reqCmd` | 438 | tak | wspolna |  | pakietAkcjaK, handleFwFlash, handleCfgSend, checkBootselReset, setup, naprZrobilbym, kopiaPrzywrocStart, kpReakcja … (+7) |
| `resetNodeAfterUpdate` | 345 | tak | wspolna |  | setup, loop1 |
| `rstPlanMs` | 4536 |  | wspolna | wspolna bez volatile - pod muteksem | logFlashService, loop1 |
| `rstPulseAt` | 10506 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nodeRecover, naprOdliczTxt |
| `rstWezlaMs` | 662 | tak | wspolna |  | flashCzeka, progUsbDoRom, nvsKasujTeraz, bootloaderTest, awPinWyslij, kopiaPrzywrocC1, usbPowrotService, setup1 … (+4) |
| `ruchQ` | 703 |  | wspolna | wspolna bez volatile - pod muteksem | ruchDodaj, ruchService |
| `ruchQMtx` | 703 |  | wspolna |  | ruchDodaj, ruchService |
| `ruchQr` | 703 |  | wspolna | wspolna bez volatile - pod muteksem | ruchDodaj, ruchService |
| `ruchQutr` | 703 |  | wspolna | wspolna bez volatile - pod muteksem | ruchDodaj, ruchService |
| `ruchQw` | 703 |  | wspolna | wspolna bez volatile - pod muteksem | ruchDodaj, ruchService |
| `rxLoraIle` | 744 | tak | wspolna |  | rxService, heltecText |
| `setupKoniec` | 552 | tak | wspolna |  | usbPowrotService, loop, loop1 |
| `strazGotowe` | 823 | tak | wspolna |  | strazSnapshot, loop1 |
| `swRatMs` | 9721 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | swService, nodeWatchService, nodeRecover, naprOdliczTxt |
| `totalBytes` | 649 | tak | wspolna |  | handleStatus, handleFwBegin, nlWolne, fsWolne, miejsceNaPakiet, zasFlashWolne, zasobyTxt, readHeltec … (+1) |
| `upActive` | 457 | tak | wspolna |  | pkgSlot1Uzupelnij, plytkaService, pakietUsun, pakietLista, pakietAkcjaK, pkgOstatniNa1, handleRoot, handleStatus … (+30) |
| `usbBaner` | 526 | tak | wspolna |  | usbPowrotService, heltecText, usbStallService |
| `usbHostReq` | 545 | tak | wspolna |  | usbBootFixService, usbPowrotService, loop1 |
| `usbLastPid` | 972 | tak | wspolna |  | tuh_mount_cb, sondaDtr, progUsbDoRomI, espEnterAndSync, naprawaService, usbPowrotService, resetNodeFull, loop1 … (+1) |
| `usbLastVid` | 972 | tak | wspolna |  | tuh_mount_cb, sondaDtr, progUsbDoRomI, espEnterAndSync, naprawaService, usbPowrotService, resetNodeFull, loop1 … (+1) |
| `usbOtg1001` | 728 | tak | wspolna |  | usbProg, tuh_mount_cb, sondaDtr, espEnterAndSync, flashPackage |
| `usbRatunek` | 446 | tak | wspolna |  | core1Check, setup1, loop1 |
| `usbRestMs` | 753 | tak | wspolna |  | restartUsbHost, ethService, loop1 |
| `usbRomMs` | 525 | tak | wspolna |  | usbPowrotService, heltecText, usbStallService |
| `usbStEtap` | 527 | tak | wspolna |  | usbPowrotService, usbStallService |
| `usbStPow` | 527 | tak | wspolna |  | usbPowrotService, usbStallService |
| `usbStPowMs` | 527 | tak | wspolna |  | usbPowrotService, usbStallService |
| `wezDlMs` | 524 | tak | wspolna |  | nvsKasujTeraz, bootloaderTest, flashPackage, awSprawdz, loop1, heltecText, usbStallService |
| `wezRestIle` | 663 | tak | wspolna |  | stanTxt, heltecText |
| `wezRestMs` | 663 | tak | wspolna |  | stanTxt, heltecText |
| `wezRestPlan` | 663 | tak | wspolna |  | stanTxt, heltecText |
| `wezSetupMs` | 307 | tak | wspolna |  | wezelStartuje, bridgeService, heltecText |
| `wezStartMs` | 307 | tak | wspolna |  | wezelStartuje, bridgeService, rytmNadanie, dostService, kopiaService1, naprawaService, usbPowrotService, heltecText |
| `wezStartWidziany` | 344 | tak | wspolna |  | bootReportService, logFlashService |
| `wezZapMs` | 739 | tak | wspolna |  | dostZmianaKoniec, dostService, heltecText |
| `wezZywyMs` | 718 | tak | wspolna |  | apiFrame, naprOcenaService, awSprawdz, awService, swService, usbPowrotService, heltecText |
| `wlascOpMs` | 670 | tak | wspolna |  | obronaWstrzymana, nvsKasujTeraz, configFromPackage, setup, dostService, legalnyMs, awService, loraCmdService … (+1) |
| `wspKto` | 284 | tak | wspolna |  | wspWez, wspOddaj, lfsFormatZKopia, wspService, obcNieTxt |
| `wspMtx` | 283 |  | wspolna |  | wspWez, wspOddaj |
| `wz` | 9075 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | partGdzie, wzZapisz, wzWczytaj, wzTxt, wzUczy, wzOdNowa, wzService, stanTxt |
| `wzOpMs` | 9076 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | wzService, naprUzbrService, legalnyMs, swService |
| `XfFS` | 5311 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, fsP, pkgUsunWszedzie, slot2Jest, metaTxt, metaZapisz, metaUstawTresc … (+18) |
| `xfKarmDo` | 4561 | tak | wspolna |  | nlKalibruj, xfLRead |
| `xfStan` | 5052 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, pkgUsunWszedzie, slot2Jest, metaTxt, slot2Usun, pkgSlot1Uzupelnij, slotyZamien … (+21) |
| `zasPauza` | 794 | tak | wspolna |  | apiConnect, handleDownload, handleDownloadFlash, handleDownloadFlashZip, handleDownloadFlashGz, mailWyslij, startWifi, wifiOff … (+5) |
| `zdBlad` | 793 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | handleStatus, zdFlush |
| `zdOdMaila` | 4655 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, mailService |
| `lwipCtx` | 83 | tak | przerwanie |  | ethStart, strazZapis, c1Blokada |
| `strazAlarm` | 8168 | tak | przerwanie |  | strazZapis, strazStart |
| `strazAlarm1` | 822 | tak | przerwanie |  | strazZapis, strazStart1 |
| `strazRam` | 814 | tak | przerwanie |  | setup, strazZapis, strazSnapshot, strazPokaz, hfZapis, lw1Raport |
| `alarmIle` | 3391 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `alarmOdMs` | 3391 |  | rdzen 0 |  | alarmDodaj, mailService |
| `alarmy` | 3391 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `apF` | 10141 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apMqService, apTxt, handleApWez |
| `apFn` | 10141 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apMqService, apTxt, handleApWez |
| `apL` | 10140 |  | rdzen 0 |  | apZnajdz, apSkan, apTxt, handleApWez |
| `apLn` | 10140 |  | rdzen 0 |  | apZnajdz, apSkan, apTxt, handleApWez |
| `apM` | 10142 |  | rdzen 0 |  | apMqService, apTxt, handleApWez |
| `apMcLic` | 10143 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcOn` | 10143 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcU` | 10143 |  | rdzen 0 |  | apMcService |
| `apMqLic` | 10143 |  | rdzen 0 |  | apMqService |
| `apMqOn` | 10142 |  | rdzen 0 |  | apMqService, apTxt |
| `apMqSrv` | 10142 |  | rdzen 0 |  | apMqService |
| `apNtpOn` | 10143 |  | rdzen 0 |  | apNtpService |
| `apNtpU` | 10143 |  | rdzen 0 |  | apNtpService |
| `asRam` | 820 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | setup, __assert_func |
| `audK` | 3335 |  | rdzen 0 |  | tokenOk, handleSettingsPost |
| `audKto` | 3335 |  | rdzen 0 |  | tokenOk, audytOp, handleSettingsPost, handleApWez |
| `awBezCfg` | 9566 |  | rdzen 0 |  | awZapisz, awZlec, awService |
| `awEtapMs` | 9566 |  | rdzen 0 |  | awEtapNa, awSprawdz, awService |
| `awKopiaZrob` | 9565 |  | rdzen 0 |  | awService |
| `awNvsPierw` | 9565 |  | rdzen 0 |  | awZapisz, awService |
| `awNvsZrob` | 9565 |  | rdzen 0 |  | awZapisz, awKoniec, awService |
| `awPinMs` | 9566 |  | rdzen 0 |  | awService |
| `awPinZrob` | 9566 |  | rdzen 0 |  | awService |
| `awPowod` | 9566 |  | rdzen 0 |  | awTxt, awKoniec, awService |
| `awProby` | 9566 |  | rdzen 0 |  | awZapisz, awEtapNa, awZlec, awService |
| `awProgZrob` | 9565 |  | rdzen 0 |  | awZapisz, awKoniec, awService |
| `awSnap` | 9566 |  | rdzen 0 |  | awEtapNa, awSprawdz, awService |
| `brCl` | 6720 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brKbDown` | 301 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | brRozlacz, bridgeService, usbPowrotService |
| `brOd` | 6721 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brSrv` | 335 |  | rdzen 0 |  | bridgeService |
| `brUntil` | 297 |  | rdzen 0 |  | handleStatus, checkBootselReset, brTxt, brWlacz, bridgeService, pmBusy, stanTxt, statusLine |
| `c1Cisza` | 616 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, loop |
| `c1Ratunek` | 617 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, c1MoznaRestart, core1Check |
| `cfgpS` | 2301 |  | rdzen 0 |  | cfgpStart, cfgpStop, cfgpKawalek |
| `chunkExpCrc` | 3316 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkLen` | 3314 |  | rdzen 0 |  | handleFwChunkData, chunkShaOk, handleFwChunkDone |
| `chunkOffset` | 3316 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkOverflow` | 3315 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkResult` | 3317 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkT0` | 3319 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `dAdmLokTr` | 8870 |  | rdzen 0 |  | dostService |
| `dAdmOdrMs` | 8869 |  | rdzen 0 |  | dostOdrzuc, dostZmianaKoniec |
| `dAdmOdrNode` | 8869 |  | rdzen 0 |  | dostOdrzuc, dostZmianaKoniec, dostService |
| `dAdmOkNode` | 8869 |  | rdzen 0 |  | dostPrzyjmij, dostZmianaKoniec, dostService |
| `dAdmZdLen` | 8875 |  | rdzen 0 |  | dostService |
| `dAdmZdMs` | 8869 |  | rdzen 0 |  | dostOdrzuc, dostPrzyjmij, dostZmianaKoniec, dostService |
| `dAdmZdNode` | 8869 |  | rdzen 0 |  | dostPrzyjmij, dostZmianaKoniec, dostService |
| `dBleMs` | 8869 |  | rdzen 0 |  | dostService |
| `dCmdMs` | 8871 |  | rdzen 0 |  | dostService |
| `dlBuf` | 11585 |  | rdzen 0 |  | netDownload, netUpdate |
| `dlGot` | 612 |  | rdzen 0 |  | authOk, netDownload |
| `dlHttpMs` | 612 |  | rdzen 0 |  | netDownload |
| `dlHttpWl` | 612 |  | rdzen 0 |  | authOk, netDownload |
| `dlPiasek` | 346 |  | rdzen 0 |  | loraCmdService, netDownload |
| `dlReq` | 347 |  | rdzen 0 |  | pmFwOp, stanTxt, zasobyService, loraCmdService, dlKroki, netService |
| `dlSize` | 612 |  | rdzen 0 |  | authOk, netDownload |
| `dlSprawdz` | 11623 |  | rdzen 0 |  | dlKroki, netDownload |
| `dnsServer` | 634 |  | rdzen 0 |  | startWifi, wifiOff, startApOnly, wifiService, loop |
| `dOstZmKto` | 8872 |  | rdzen 0 |  | dostZmianaKoniec, rytmNadanie |
| `dPkiMs` | 8875 |  | rdzen 0 |  | dostService |
| `dPkiNode` | 8875 |  | rdzen 0 |  | dostService |
| `dZmK` | 8871 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `dZmMs` | 8871 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `dZmTr` | 8871 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `e51` | 207 |  | rdzen 0 |  | ethUp, ethTxt, ethPredkosc, ethLaczeTxt, ethLaczeTxt1, ethPhyLink, ethFlagi, ethPhyDiag … (+5) |
| `e55` | 206 |  | rdzen 0 |  | ethUp, ethTxt, ethPredkosc, ethLaczeTxt, ethLaczeTxt1, ethPhyLink, ethFlagi, ethPhyDiag … (+5) |
| `eth` | 255 |  | rdzen 0 |  | ethDhcp, myIp, ethUp, ethTxt, ethKonfig, ethBeginT, ethService, ethZapasService … (+6) |
| `ethAwaria` | 260 |  | rdzen 0 |  | ethZapasService, ethStraz, stanTxt |
| `ethFlInne` | 7006 |  | rdzen 0 |  | ethFlagi, ethFlagiTxt |
| `ethFlNieos` | 7006 |  | rdzen 0 |  | ethFlagi, ethFlagiTxt |
| `ethFlWpisy` | 7006 |  | rdzen 0 |  | ethFlagi |
| `ethInit` | 257 |  | rdzen 0 |  | ethUp, ethTxt, ethLaczeTxt, ethLaczeTxt1, ethFlagi, ethService, ethZapasService, ethStraz … (+3) |
| `ethLaczeSur` | 6904 |  | rdzen 0 |  | ethLaczeTxt, ethLaczeTxt1 |
| `ethMacB` | 212 |  | rdzen 0 |  | ethMacUstaw, handleSettingsGet, ethStart |
| `ethMacOk` | 212 |  | rdzen 0 |  | ethMacUstaw, handleSettingsGet |
| `ethPingOdp` | 7189 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethPingSeq` | 7190 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethWyl` | 258 |  | rdzen 0 |  | ethUp, ethService, ethStraz |
| `frSt` | 8948 |  | rdzen 0 |  | werService |
| `frWcz` | 8948 |  | rdzen 0 |  | werService |
| `hello` | 3334 |  | rdzen 0 |  | setup |
| `hostN` | 4157 |  | rdzen 0 |  | hostUstaw, startWifi, ethStart |
| `kpAlarmMs` | 713 |  | rdzen 0 |  | kpReakcja |
| `kpCo` | 713 |  | rdzen 0 |  | kopiaZapisz0, kpReakcja |
| `kpEtap` | 713 |  | rdzen 0 |  | kpReakcja |
| `kpPewna` | 694 |  | rdzen 0 |  | setup, kopiaUzyt, kopiaPrzywrocStart, kpReakcja, awService, loraCmdService |
| `kpPodejrz` | 714 |  | rdzen 0 |  | kopiaZapisz0 |
| `kpZad` | 713 |  | rdzen 0 |  | kopiaZapisz0, kpReakcja |
| `lastStaTry` | 156 |  | rdzen 0 |  | startWifi, wifiService |
| `ledSt` | 4394 |  | rdzen 0 |  | ledService, wifiOff |
| `mailBlad` | 610 |  | rdzen 0 |  | mailStraz, b64Flush, mailWyslij |
| `mailHttpMs` | 615 |  | rdzen 0 |  | mailHttp |
| `mailHttpStart` | 615 |  | rdzen 0 |  | authOk, mailService |
| `mailHttpWl` | 613 |  | rdzen 0 |  | authOk, mailHttp, mailService |
| `mailLoraMs` | 6037 |  | rdzen 0 |  | mailService |
| `mailOdlozMs` | 6405 |  | rdzen 0 |  | mailService |
| `mailOdrz` | 614 |  | rdzen 0 |  | authOk, mailService |
| `mailOnJest` | 1036 |  | rdzen 0 |  | loadSettings |
| `mailPelnyMs` | 6048 |  | rdzen 0 |  | mailOkresMinal, mailWyslij, mailService |
| `mailPelnyT` | 6048 |  | rdzen 0 |  | mailWczytaj, mailZapiszStan, mailOkresMinal, mailWyslij |
| `mailPostepMs` | 611 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailProbaMs` | 6037 |  | rdzen 0 |  | mailWznow, mailService |
| `mailStanOk` | 6050 |  | rdzen 0 |  | mailZapiszStan, setup |
| `mailStartMs` | 4535 |  | rdzen 0 |  | logFlashService, mailService |
| `mailStartPlan` | 4537 |  | rdzen 0 |  | logFlashService, mailService |
| `mailSzybB` | 6039 |  | rdzen 0 |  | mailSzacunek, mailWyslij |
| `mailTeraz` | 6035 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mailService, setup, loraCmdService |
| `mailWysylkaMs` | 611 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailZLory` | 6036 |  | rdzen 0 |  | mailService, setup, loraCmdService |
| `mbBledy` | 5824 |  | rdzen 0 |  | modbusService |
| `mbDef` | 5823 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService |
| `mbMs` | 5824 |  | rdzen 0 |  | mbSwiezy, modbusService, termService |
| `mbVal` | 5824 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService, termService |
| `mbZgl` | 5824 |  | rdzen 0 |  | modbusService |
| `mdnsNet` | 5770 |  | rdzen 0 |  | mdnsService |
| `mqBlad` | 5504 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt, stanTxt |
| `mqCl` | 5501 |  | rdzen 0 |  | mqWyslij, mqRozlacz, mqPolacz, mqttService |
| `mqHost` | 5504 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt |
| `mqOdbMs` | 5502 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqOdstep` | 5502 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqPingMs` | 5502 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqPlain` | 5501 |  | rdzen 0 |  | mqPolacz |
| `mqPol` | 5502 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt, stanTxt |
| `mqPomin` | 5503 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqPort` | 5504 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqProbaMs` | 5502 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqRx` | 5503 |  | rdzen 0 |  | mqttService |
| `mqRxN` | 5503 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqTematy` | 5504 |  | rdzen 0 |  | mqPolacz |
| `mqTls` | 5501 |  | rdzen 0 |  | mqPolacz |
| `mqUzSeq` | 5502 |  | rdzen 0 |  | mqttService |
| `mqWDol` | 501 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqOdebrany, mqttTxt |
| `mqWGore` | 501 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqttService, mqttTxt |
| `naprC1` | 750 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | core1Check, naprawaService |
| `naprFabrMs` | 746 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | nTrStart, naprTrwaService, naprawaService |
| `naprLoraMs` | 8566 |  | rdzen 0 |  | naprZrobilbym, dostOdrzuc, naprawaService |
| `naprMail` | 758 |  | rdzen 0 |  | mailService, naprTrwaService |
| `naprOstZrob` | 8564 |  | rdzen 0 |  | naprZrobilbym, stanTxt |
| `naprOstZrobMs` | 8564 |  | rdzen 0 |  | naprZrobilbym, stanTxt |
| `naprPrzerw` | 8777 |  | rdzen 0 |  | ciszaService, stanTxt |
| `naprSam` | 8777 |  | rdzen 0 |  | naprOcenaService, stanTxt |
| `naprTrwal` | 8777 |  | rdzen 0 |  | naprOcenaService, stanTxt |
| `netBrak` | 5456 |  | rdzen 0 |  | netDostep, netProblem, internetService, netTxt, stanTxt |
| `netBrakOd` | 5456 |  | rdzen 0 |  | netProblem, internetService, netTxt, stanTxt |
| `netKrok` | 5456 |  | rdzen 0 |  | netProblem, internetService |
| `netNastMs` | 5456 |  | rdzen 0 |  | netProblem, internetService |
| `netOstTestMs` | 5456 |  | rdzen 0 |  | netTestTeraz, netProblem |
| `netTestOpis` | 5457 |  | rdzen 0 |  | netTestTeraz, netProblem, internetService, httpOpen |
| `nOc` | 8777 |  | rdzen 0 |  | naprOcenaStart, naprOcenaService |
| `nOstWgrMs` | 8584 |  | rdzen 0 |  | naprLimit, naprZrobilbym, naprOdblokuj |
| `nRstI` | 8585 |  | rdzen 0 |  | naprZrobilbym |
| `nRstMs` | 8585 |  | rdzen 0 |  | naprZrobilbym |
| `nSt` | 8583 |  | rdzen 0 |  | nStZapisz, nStWczytaj, naprLimit, naprStanTxt, nOcZapisz, naprOcenaService, naprZrobilbym, ciszaService … (+4) |
| `nStWcz` | 8583 |  | rdzen 0 |  | nStWczytaj, ciszaService |
| `nTr` | 8592 |  | rdzen 0 |  | naprStanTxt, nTrStart, naprOcenaService, naprZrobilbym, naprTrwaService, naprUzbrService, stanTxt, naprOdliczTxt |
| `nTrKoniecMs` | 8592 |  | rdzen 0 |  | naprZrobilbym, naprTrwaService |
| `pendingFlashAt` | 349 |  | rdzen 0 |  | pmFwOp, loraCmdService, netUpdate, netService |
| `pewnyCo` | 348 |  | rdzen 0 |  | loraCmdService, netService |
| `PICO_VER` | 586 |  | rdzen 0 |  | handleRoot, setup |
| `picoRebootAt` | 593 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, handleSettingsPost, setup, pmFwOp, pmBusy, loop, loraCmdService, netUpdate |
| `picoRebootFw` | 594 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, pmFwOp, netUpdate |
| `picoUpdBoot` | 1037 |  | rdzen 0 |  | setup, usbBootFixService |
| `pkgMode` | 472 |  | rdzen 0 |  | handleStatus, loadPkgMode, stanTxt |
| `pklSwiezy` | 2776 |  | rdzen 0 |  | pakietLista, setup |
| `plDev` | 2646 |  | rdzen 0 |  | plytkaWczytaj, plytkaZapisz, plytkaService, wezelZapomnij |
| `pmBtnUsed` | 541 |  | rdzen 0 |  | checkBootselReset, pmBootselOff |
| `pmByPin` | 547 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmByTimer` | 547 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmCycle` | 548 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmGoSleep, pmService |
| `pmDeadline` | 539 |  | rdzen 0 |  | setup, pmBootselOff, pmService, pmExtend, pmStatus, loraCmdService |
| `pmDiagRst` | 549 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagScr` | 549 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagWhy` | 549 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmPlanSec` | 548 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `pmSleepAt` | 540 |  | rdzen 0 |  | setup, pmBootselOff, pmService, loraCmdService |
| `pmSleptMs` | 548 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `pobrNr` | 4532 |  | rdzen 0 |  | pobrZakres, handleDownloadFlashZip, handleDownloadFlashGz, mailWczytaj, mailZapiszStan, wezelZapomnij |
| `pobrPrzerw` | 4533 |  | rdzen 0 |  | pobrWyslij, handleDownloadFlashZip, handleDownloadFlashGz |
| `podpisPowod` | 3462 |  | rdzen 0 |  | podpisOk, tokenOk, authOk |
| `porDoba` | 754 |  | rdzen 0 |  | porService, stanTxt |
| `porGotowe` | 754 |  | rdzen 0 |  | porService, naprawaService, stanTxt |
| `porNowy` | 754 |  | rdzen 0 |  | setup, porService, naprawaService |
| `ruchBlad` | 5635 |  | rdzen 0 |  | ruchRozlacz, ruchService, ruchTxt |
| `ruchCl` | 5635 |  | rdzen 0 |  | ruchPisz, ruchRozlacz, ruchService |
| `ruchLinie` | 5636 |  | rdzen 0 |  | ruchLinia, ruchService, ruchTxt |
| `ruchOdstep` | 5636 |  | rdzen 0 |  | ruchService |
| `ruchPingMs` | 5636 |  | rdzen 0 |  | ruchService |
| `ruchPol` | 5635 |  | rdzen 0 |  | ruchRozlacz, ruchService, ruchTxt |
| `ruchPos` | 5636 |  | rdzen 0 |  | ruchCzytaj, ruchService |
| `ruchProbaMs` | 5636 |  | rdzen 0 |  | ruchService |
| `ruchStatMs` | 5636 |  | rdzen 0 |  | ruchService |
| `ruchTemat` | 5635 |  | rdzen 0 |  | ruchLinia, ruchService |
| `ruchUtrac` | 5636 |  | rdzen 0 |  | ruchCzytaj, ruchService, ruchTxt |
| `ruchZabl` | 5636 |  | rdzen 0 |  | ruchLinia, ruchService |
| `rxCisza` | 9156 |  | rdzen 0 |  | rxService |
| `rxGI` | 9156 |  | rdzen 0 |  | rxService |
| `rxGMs` | 9156 |  | rdzen 0 |  | rxService |
| `rxGN` | 9156 |  | rdzen 0 |  | rxService |
| `rxGodz` | 9156 |  | rdzen 0 |  | rxService |
| `rxPoprz` | 9156 |  | rdzen 0 |  | rxService |
| `rxZgl` | 9156 |  | rdzen 0 |  | rxService |
| `rytm` | 8926 |  | rdzen 0 |  | rytmNadanie |
| `rytmRstMs` | 8926 |  | rdzen 0 |  | rytmNadanie |
| `server` | 633 |  | rdzen 0 |  | c0Strona, sendGz, handleRoot, handleStatus, handleLog, handlePicoLog, handleDownloadPico, handleDownload … (+34) |
| `sesje` | 3332 |  | rdzen 0 |  | sesjeKasuj, sesjeZapiszRestart, sesjePrzywroc, licOk, podpisOk, sesjaZCiastka, tokenOk, setup |
| `slBootPoz` | 4790 |  | rdzen 0 |  | syslogService, logFlashService |
| `slCfg` | 4791 |  | rdzen 0 |  | syslogService |
| `slDnsMs` | 4791 |  | rdzen 0 |  | syslogService |
| `slIp` | 4791 |  | rdzen 0 |  | syslogService |
| `slPort` | 4791 |  | rdzen 0 |  | syslogService |
| `slPoz` | 4791 |  | rdzen 0 |  | syslogService |
| `slU` | 4791 |  | rdzen 0 |  | syslogService |
| `staActive` | 355 |  | rdzen 0 |  | handleStatus, ipDozwolone, netTestTeraz, mqttService, ruchService, mailStraz, mailWyslij, startWifi … (+10) |
| `staFails` | 157 |  | rdzen 0 |  | startWifi, wifiService, loraCmdService |
| `strazKopia` | 815 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, hfPokaz, strazIrqNazwa |
| `strazKopiaOk` | 815 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, strazIrqNazwa |
| `sumChunks` | 3319 |  | rdzen 0 |  | handleFwChunkDone |
| `sumRxMs` | 3319 |  | rdzen 0 |  | handleFwChunkDone |
| `sumWrMs` | 3319 |  | rdzen 0 |  | handleFwChunkDone |
| `swNowa` | 686 |  | rdzen 0 |  | werService, swService |
| `swStan` | 686 |  | rdzen 0 |  | swService, stanTxt |
| `swStara` | 686 |  | rdzen 0 |  | werService, swService |
| `swZmMs` | 686 |  | rdzen 0 |  | werService, swService |
| `telIntMin` | 700 |  | rdzen 0 |  | kopiaAnaliza, kpReakcja |
| `termOdczytOk` | 5984 |  | rdzen 0 |  | termTxt, termService |
| `termStan` | 5984 |  | rdzen 0 |  | termTxt, termService |
| `termT` | 5984 |  | rdzen 0 |  | termTxt, termService |
| `termZmMs` | 5984 |  | rdzen 0 |  | termService |
| `updReq` | 348 |  | rdzen 0 |  | loraCmdService, netService |
| `upFile` | 3318 |  | rdzen 0 |  | handleFwBegin, handleFwChunkDone, handleFwEnd, loop |
| `upIp` | 455 |  | rdzen 0 |  | handleFwBegin, handleFwChunkDone, handleFwEnd, loop |
| `upLastMs` | 458 |  | rdzen 0 |  | needAuth, handleFwBegin, handleFwChunkDone, ethStraz, loop |
| `upNext` | 459 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, handleFwChunkDone, handleFwEnd |
| `upTotal` | 459 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, handleFwChunkDone, handleFwEnd |
| `upTotalCrc` | 459 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `upTresc` | 456 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `ustPrzeniesione` | 3924 |  | rdzen 0 |  | setup |
| `vsysLast` | 3138 |  | rdzen 0 |  | vsysTxt, vsysService, stanTxt |
| `vsysLastMs` | 3139 |  | rdzen 0 |  | vsysService, handleSettingsPost |
| `vsysMin` | 3138 |  | rdzen 0 |  | vsysService, stanTxt |
| `vsysStart` | 3138 |  | rdzen 0 |  | vsysService |
| `vsysWarnMs` | 3139 |  | rdzen 0 |  | vsysService |
| `wezelOkJest` | 1035 |  | rdzen 0 |  | loadSettings |
| `wifiReq` | 155 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | wifiService, ethZapasService, setup, loraCmdService |
| `wifiState` | 154 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleStatus, ipDozwolone, ledService, wifiService, ethZapasService, setup, stanTxt, apAktywne … (+4) |
| `wifiZapas` | 259 |  | rdzen 0 |  | ethZapasService, setup, stanTxt |
| `wzNowy` | 666 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | logFlashService, wzService |
| `wzS` | 666 |  | rdzen 0 |  | wzAnaliza, wzService |
| `wzSpadekMs` | 684 |  | rdzen 0 |  | wzService, awService |
| `wzWcz` | 9075 |  | rdzen 0 |  | wzWczytaj |
| `xfAwaryjnie` | 602 |  | rdzen 0 |  | xfTestReczny, xfTxt, setup |
| `xfFb` | 5055 |  | rdzen 0 |  | xfTestRW |
| `xfId` | 488 |  | rdzen 0 |  | xfCzytajId, xfIdOk, xfWykryj |
| `xfLa` | 5055 |  | rdzen 0 |  | xfMontuj |
| `xfLc` | 5054 |  | rdzen 0 |  | xfMontuj, xfFormatuj |
| `xfLfs` | 5054 |  | rdzen 0 |  | xfWykryj, xfMontuj, xfFormatuj, xfTestRW, xfUruchom, xfCzysc, xfUstaw, xfUzService |
| `xfLfsOn` | 5053 |  | rdzen 0 |  | xfWykryj, xfFormatuj, xfOtworzPlik, xfUruchom, xfCzysc, xfUstaw |
| `xfMtx` | 4996 |  | rdzen 0 |  | c1Blokada |
| `xfNazwa` | 488 |  | rdzen 0 |  | handleFwBegin, handleFwEnd, xfWykryj, xfUruchom, xfTxt |
| `xfOff` | 4990 |  | rdzen 0 |  | xfPioStop, xfPioStart, xfXfer |
| `xfOk` | 488 |  | rdzen 0 |  | handleSettingsPost, xfWykryj, xfUruchom, xfUstaw, xfTestReczny, xfTxt |
| `xfPb` | 5055 |  | rdzen 0 |  | xfMontuj |
| `xfPio` | 4990 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfRb` | 5055 |  | rdzen 0 |  | xfMontuj |
| `xfRozm` | 488 |  | rdzen 0 |  | handleFwBegin, xfWykryj, xfMontuj, xfUruchom, xfCzysc, xfUzService, xfTxt, stanTxt … (+1) |
| `xfSm` | 4990 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfUz` | 5434 |  | rdzen 0 |  | xfUzService, xfTxt, stanTxt |
| `xfUzMs` | 5434 |  | rdzen 0 |  | xfUzService, xfTxt, stanTxt |
| `zasBlok` | 8526 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasBlokMin` | 8526 |  | rdzen 0 |  | zasobyTxt, stanTxt, zasobyService |
| `zasIle` | 8538 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, stanTxt, zasOstrzez |
| `zasNp` | 8521 |  | rdzen 0 |  | zasobyService |
| `zasOstrz` | 8522 |  | rdzen 0 |  | zasOstrzez |
| `zasProbki` | 8521 |  | rdzen 0 |  | zasobyService |
| `zasRam10` | 8520 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasRek` | 8519 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, zasobyService |
| `zipOff` | 6227 |  | rdzen 0 |  | zipU16, zipU32, mailZip |
| `ackErr` | 474 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `ackId` | 473 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `apiConfigDone` | 519 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, kopiaService1, apiProbe |
| `apiFrames` | 520 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, sendConfig, apiProbe |
| `apiMode` | 481 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiSendText, apiStalaService, logApiService, cfgFail, sondaCisza, apiConnect, awPinWyslij, kopiaPrzywrocC1 … (+8) |
| `apiStalaProba` | 1976 |  | rdzen 1 |  | apiStalaService, loop1 |
| `awBanerMs` | 678 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | kopiaService1, heltecText |
| `awLanStart` | 678 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | awTik |
| `brDrop` | 300 |  | rdzen 1 |  | brDoWezla |
| `brHdr` | 300 |  | rdzen 1 |  | brDoWezla |
| `brRest` | 300 |  | rdzen 1 |  | brDoWezla |
| `chPskLen` | 494 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, chSecure |
| `etapProba` | 577 |  | rdzen 1 |  | flashPackage, loop1 |
| `flRuszony` | 1441 |  | rdzen 1 |  | flashFail, flashPackage |
| `flWBoot` | 1440 |  | rdzen 1 |  | flashFail, flashPackage |
| `kopiaBladMs` | 9219 |  | rdzen 1 |  | kopiaService1 |
| `kopiaZb` | 1520 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, kopiaService1 |
| `loraQPrzedFlash` | 337 |  | rdzen 1 |  | apiSendText, loraQService, loop1 |
| `naprBootBrak` | 748 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `naprRadioT` | 752 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `nextAt` | 942 |  | rdzen 1 |  | startSeq, runSeq |
| `nodeBootSeen` | 522 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | runSeqBlocking, apiWaitReboot, waitNodeBoot, rstPulse, heltecText |
| `nodeRstUsun` | 760 |  | rdzen 1 |  | loop1 |
| `progUsbIdx` | 978 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb, tuh_cdc_umount_cb |
| `progUsbKrok` | 978 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb |
| `progUsbMs` | 979 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRom, progUsbDoRomI |
| `progUsbUzbr` | 977 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRom |
| `progUsbWym` | 977 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRomI, espEnterAndSync |
| `progUsbWyn` | 978 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb, progUsbDoRomI |
| `rstAwaria` | 743 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | rstPolicz |
| `rstCzekaMs` | 743 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `rstZasil` | 743 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | rstPolicz |
| `rxEsc` | 1196 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxFrame` | 1194 |  | rdzen 1 |  | espRecv |
| `rxIn` | 1196 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxLen` | 1195 |  | rdzen 1 |  | espParserReset, espRecv |
| `secKlucz` | 493 |  | rdzen 1 |  | apiFrame, logApiService |
| `secLen` | 493 |  | rdzen 1 |  | apiFrame, logApiService |
| `secManaged` | 493 |  | rdzen 1 |  | apiFrame, logApiService |
| `secRaw` | 493 |  | rdzen 1 |  | apiFrame, logApiService |
| `secStan` | 493 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiStalaService, logApiService |
| `sentAt` | 942 |  | rdzen 1 |  | runSeq |
| `seqLen` | 940 |  | rdzen 1 |  | startSeq, runSeq |
| `seqPos` | 940 |  | rdzen 1 |  | startSeq, runSeq |
| `SerialHost` | 632 |  | rdzen 1 |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, sondaDtr, drainUsb, espRecv, setup1, readHeltec |
| `strazC1On` | 823 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | setup1, loop1 |
| `txtCh` | 160 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtFrom` | 160 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtId` | 160 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtMsgMs` | 11294 |  | rdzen 1 |  | parseCmdLine |
| `usbEntryMs` | 525 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText, usbStallService |
| `usbEvFlag` | 971 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | dtrCb, tuh_mount_cb, tuh_umount_cb, tuh_cdc_mount_cb, tuh_cdc_umount_cb, loop1 |
| `USBHost` | 631 |  | rdzen 1 |  | usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, setup1, loop1 |
| `usbSpinMaska` | 1046 |  | rdzen 1 |  | usbSpinZwolnij, usbSpinKoniec |
| `usbSpinPrzed` | 1062 |  | rdzen 1 |  | usbSpinStart, usbSpinKoniec |
| `wnbOdRazu` | 522 |  | rdzen 1 |  | apiWaitReboot, waitNodeBoot |
| `xferBusy` | 941 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | xferDone, startSeq, runSeq, tuh_cdc_umount_cb, setLinesBlocking, progUsbDoRomI, setup1, loop1 |
| `xfMtxOk` | 4996 | tak | poza funkcjami |  |  |
| `core1_separate_stack` | 7361 |  | biblioteka |  |  |

## Funkcje niewywoływane bezpośrednio

Wołane przez wskaźnik w sposób niewidoczny dla skryptu albo nieużywane (kandydaci do usunięcia - sprawdzić):

`__assert_func` (8262)

Wołane z metod klas / static_assert / inicjalizatorów (poza drzewem): `logf`, `pkgKlucz`, `verEq`, `xfFormatuj`, `xfOtworzPlik`

Podmiany linkera (`--wrap` w platform.local.txt, wołane przez bibliotekę LittleFS): 24 funkcji `__wrap_lfs_*`
