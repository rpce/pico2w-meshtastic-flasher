# Drzewo wywołań – Pico2W flasher 1.10

Wygenerowane 2027-01-01 skryptem `zrob_drzewo.py` 1.2 z `%USERPROFILE%\Documents\Arduino\pico2w_flasher_meshtastic\pico2w_flasher_meshtastic.ino` (747 funkcji, 669 zmiennych globalnych). Widok do klikania: `drzewo.html`. Przybliżone: funkcje z lambd (np. obsługa strony w `server.on`) są liczone do funkcji, w której lambda leży; `(wyżej)` = rozwinięte wcześniej, `↺` = rekurencja, `…` = głębiej niż limit. W nawiasach `C0_…`/`CR_…` – ślad watchdoga ustawiany w tej funkcji.

### setup (linia 8207)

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
    - ustWczytaj
      - fsP (wyżej)
      - ustDobre
      - logf (wyżej)
      - ustKopiaCzytaj
        - ustStrumien
          - hmacSha256
            - shaInit …
            - shaUpd …
            - shaFin …
        - ustSha
          - shaInit
          - shaUpd
            - shaBlock …
          - shaFin
            - shaUpd …
    - logText (wyżej)
    - tokUstaw
      - pbkdf2
        - hmacSha256 (wyżej)
      - hexStr
    - picoIdNowy
      - shaInit
      - shaUpd (wyżej)
      - shaFin (wyżej)
      - hexStr
    - logf (wyżej)
    - pmTimeOk
    - nazwaOk
    - fsP (wyżej)
    - saveSettings
      - apS
      - zapiszBezp
      - fsP (wyżej)
      - ustKopiaZapisz
        - ustSha (wyżej)
        - ustStrumien (wyżej)
      - logText (wyżej)
    - ustKopiaZapisz (wyżej)
  - saveSettings (wyżej)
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
    - apDnsZmien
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
      - gniazdaPodglad
      - gniazdaUwaga
        - gniazdaStale
          - tcpChronione
        - pasekTxt
          - gniazdaStale (wyżej)
          - ofiaryGodz
          - gniazdaTekst
          - gniazdaBrak
        - gniazdaTekst
        - gniazdaBrak
      - apTxt
        - apAktywne
          - netWifi
      - apListaTxt
        - apAktywne (wyżej)
        - apZnajdz
        - czasTxt
        - apPrzyp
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
      - pasekTxt (wyżej)
      - naprStanTxt
        - awTxt
        - czasTxt
        - naprLimit
          - timeFromNtp
          - czasTxt
      - wzTxt
      - naprProwadzi
        - naprWygaslo
      - naprProwadziTxt
        - naprProwadzi (wyżej)
        - czasTxt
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
    - apSesjaZamknij
      - logf (wyżej)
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
    - apMgrOk
      - apMgrCzytaj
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
    - blokLog
      - logf (wyżej)
      - queueLora (wyżej)
    - blokOpis
      - kopiaJestA
        - kopiaFs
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
    - pkgSamFactory
      - infoLine
      - readFileStr (wyżej)
  - wzOdNowa
    - wzWczytaj
      - fsP (wyżej)
    - wzZapisz
      - fsP (wyżej)
    - naprawaZapis
      - logf (wyżej)
  - blokKluczTxt
    - hexBytes
    - hexStr
    - saveSettings (wyżej)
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
        - naprChce
          - naprProwadzi (wyżej)
          - logf (wyżej)
        - naprOddaj
          - logf (wyżej)
          - czasTxt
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

### loop (linia 11690)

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
      - naprChce (wyżej)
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
      - swPonowienia
        - naprOddaj (wyżej)
        - naprawaZapis (wyżej)
        - queueLora (wyżej)
        - naprChce (wyżej)
        - naprMa
          - naprWygaslo
        - naprProwadzi (wyżej)
        - swZlec
          - opKtoUstaw
          - pakietAkcjaK (wyżej)
          - logf (wyżej)
      - verCmp
      - downgradeOk
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - naprChce (wyżej)
      - naprOddaj (wyżej)
      - awTrwa
      - pkgSlotZ (wyżej)
      - pkgMoz (wyżej)
      - krokCo (wyżej)
      - swZlec (wyżej)
      - otaUsbTrwa
      - obronaWstrzymana
        - awTrwa
        - otaUsbTrwa
      - slotWer
        - infoLine
        - slotPlik (wyżej)
        - readFileStr (wyżej)
      - opKtoUstaw
      - pakietAkcjaK (wyżej)
      - logf (wyżej)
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
      - naprChce (wyżej)
      - kopiaPrzywrocStart (wyżej)
      - pkgMoz (wyżej)
      - pkgSlotZ (wyżej)
      - opKtoUstaw
      - pakietAkcjaK (wyżej)
      - naprOddaj (wyżej)
    - nStWczytaj (wyżej)
    - naprUzbrService
      - nStZapisz (wyżej)
      - naprawaZapis (wyżej)
    - naprTrwaService
      - logf (wyżej)
      - naprawaZapis (wyżej)
      - queueLora (wyżej)
      - naprOddaj (wyżej)
      - pkgMoz (wyżej)
      - krokNast
        - krokPoziom
        - ochrTxt
        - krokCo (wyżej)
      - naprChce (wyżej)
      - naprProwadzi (wyżej)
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
          - naprProwadzi (wyżej)
          - naprChce (wyżej)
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
          - naprOddaj (wyżej)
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
    - naprProwadzi (wyżej)
    - logf (wyżej)
    - usbProg
      - usbMostek
    - queueLora (wyżej)
    - porService
      - timeFromNtp
      - fsP (wyżej)
      - pkt (wyżej)
  - kopiaPoInstService
    - logText (wyżej)
    - kopiaPrzywrocStart (wyżej)
    - logf (wyżej)
    - queueLora (wyżej)
  - fbFacService
    - awTrwa
    - logText (wyżej)
    - kopiaPrzywrocStart (wyżej)
    - logf (wyżej)
    - queueLora (wyżej)
    - opKtoUstaw
    - pakietAkcjaK (wyżej)
  - numService
    - awTrwa
    - logText (wyżej)
    - logf (wyżej)
    - queueLora (wyżej)
  - wspService
    - wspOddaj
    - logf (wyżej)
    - queueLora (wyżej)
    - naprOddaj (wyżej)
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
      - logf (wyżej)
      - naprOddaj (wyżej)
      - kopiaDoB (wyżej)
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
  - fwPortService `C0_STRONA`
    - crumb0
    - fwPortKlient
      - ipDozwolone (wyżej)
      - blokadaSek (wyżej)
      - fwPortOdp
      - fwNagl
      - fwPortPodpis
        - ctEq
        - hexBytes
        - hmacSha256 (wyżej)
        - hexStr
        - licOk
      - logf (wyżej)
      - fwKawalekZapisz
        - crc32Calc
        - chunkShaOk
          - shaInit
          - shaUpd (wyżej)
          - shaFin (wyżej)
          - ctEq
          - hexStr
        - cfgpKawalek
          - cfgpStrumien (wyżej)
      - fwKawalekOdp
        - logf (wyżej)
        - fsP (wyżej)
        - lfsFormatZKopia
          - wspWez
          - nlInit
          - wspOddaj
        - logText (wyżej)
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
    - tcpPrioDla
    - crumb0
  - apWezService
    - apWczytajPrzyp
      - apSesjaZamknij (wyżej)
      - macZ
    - apAktywne (wyżej)
    - apSkan
      - apZnajdz
      - apPrzyp
      - udpMoznaChwilowo
        - udpWolne
      - logf (wyżej)
      - macApText
    - apGniazdoMozna
      - udpWolne
      - logf (wyżej)
      - gniazdaTxt
        - tcpChronione
    - apDnsZmien
    - apFwdService
      - apAktywne (wyżej)
      - logf (wyżej)
      - apSesjaZamknij (wyżej)
      - tcpSluchPrio
      - apIpWezla
        - apZnajdz
        - apArp
      - ipPrywatne
      - ipDozwolone (wyżej)
      - tcpMoznaPrzekaznik
        - tcpWolne
        - tcpOfiary
      - tcpPrioDla
      - gniazdaTxt (wyżej)
    - apMqService
      - apAktywne (wyżej)
      - ethUp
      - tcpSluchPrio
      - logf (wyżej)
      - logText (wyżej)
      - apOdmMozna
      - apKto
        - apIpWezla (wyżej)
        - apArp
        - apPrzyp
        - apZnajdz
      - tcpMoznaPrzekaznik (wyżej)
      - gniazdaTxt (wyżej)
      - tcpPrioDla
      - tcpZnap
      - mqLaczBezpiecznie `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
        - crumb0
      - tcpPrioNowe
    - apNtpService
      - logText (wyżej)
      - apAktywne (wyżej)
      - apGniazdoMozna (wyżej)
      - timeFromNtp
    - apMcService
      - apMgrCzytaj
      - netWifi
      - logf (wyżej)
      - logText (wyżej)
      - apMcZamknij
      - apAktywne (wyżej)
      - ethUp
      - apGniazdoMozna (wyżej)
      - apMcFiltrAp
      - apArp
      - apZnajdz
    - logf (wyżej)
    - gniazdaTxt (wyżej)
  - pasekService
    - ofiaraPodsumuj
      - logf (wyżej)
    - pasekTxt (wyżej)
    - logf (wyżej)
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
    - wartPl
    - senderAllowed
    - queueLora (wyżej)
    - opKtoUstaw
    - pmExtend
    - zasobyTxt (wyżej)
    - blokLora
      - czasTxt
      - hexBytes
      - timeFromNtp
      - totpKod
        - sha1
          - sha1Blk
      - pkt (wyżej)
      - logf (wyżej)
      - saveSettings (wyżej)
      - kopiaJestA (wyżej)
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
        - cfgpKawalek (wyżej)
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
          - tcpZnap
          - tcpPrioNowe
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
    - infoLine
    - readFileStr (wyżej)
    - logf (wyżej)
    - metaZapisz (wyżej)
    - metaInt (wyżej)
    - logText (wyżej)
    - opKtoUstaw
    - pakietAkcja
      - pakietAkcjaK (wyżej)
    - queueLora (wyżej)
    - nowStr (wyżej)
  - wifiService
    - logText (wyżej)
    - wifiOff
      - apDnsZmien
      - logText (wyżej)
      - ethUp
    - startApOnly
      - apDnsZmien
      - logf (wyżej)
    - startWifi (wyżej)
    - logf (wyżej)
  - ethService
    - ethIntStraz
      - logf (wyżej)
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
    - usbRestTxt
    - ethLaczeTxt (wyżej)
    - ethDzierzawaTxt (wyżej)
    - ethHalfOstrz (wyżej)
    - timeFromNtp
  - usbPonowLog
    - logf (wyżej)
  - ethStraz `C0_ETHSTRAZ, C0_SIEC`
    - logText (wyżej)
    - crumb0
    - ethArp
    - ethPing
    - logf (wyżej)
    - czasTxt
    - naprawaZapis (wyżej)
    - queueLora (wyżej)
    - ethStanDiag
      - ethRd
    - usbRestTxt
    - ethNaprawa
      - ethKonfig (wyżej)
      - ethBeginT (wyżej)
      - logText (wyżej)
  - ethZapasService
    - ethUp
    - logf (wyżej)
    - logText (wyżej)
    - queueLora (wyżej)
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
    - logText (wyżej)
    - mailWyslij (wyżej)
    - logf (wyżej)
    - netProblem (wyżej)
  - mqttService
    - mqRozlacz
      - ofiaraOddala
        - ofiaraZerwana
        - ofiaraPodsumuj (wyżej)
      - logf (wyżej)
    - ethUp
    - tcpWolne
    - logText (wyżej)
    - mqAckKrok `C0_MQTT_CONNACK, C0_PRACA`
      - crumb0
      - mqPreset
      - mqStr
      - mqWyslij
        - mqDl
      - logf (wyżej)
    - netProblem (wyżej)
    - logf (wyżej)
    - netDostep
    - tcpOfiaraMozeWrocic
      - tcpWolne
      - logf (wyżej)
    - mqPolacz
      - logf (wyżej)
      - tcpZnap
      - mqLaczBezpiecznie (wyżej) `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
      - tcpPrioNowe
      - mqStr
      - mqWyslij (wyżej)
    - mqOdebrany
      - mqWyslij (wyżej)
      - mqDodaj
    - mqStr
    - mqWyslij (wyżej)
  - ruchService
    - ruchRozlacz
      - ofiaraOddala (wyżej)
      - logf (wyżej)
    - ethUp
    - logf (wyżej)
    - ruchSesjaStart
      - fsP (wyżej)
      - logf (wyżej)
    - tcpWolne
    - tcpOfiaraMozeWrocic (wyżej)
    - mqLaczBezpiecznie (wyżej) `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
    - mqStr
    - mqDl
    - ruchPisz
    - ruchCzytaj
    - ruchLinia
      - ruchBlokada
        - ruchZawiera
      - ruchDopusc
        - ruchPasuje
          - ruchZawiera
      - ruchOdrzuc
        - ruchPasuje (wyżej)
      - ruchNumer
        - timeFromNtp
      - lczSzukaj
      - ruchPub
        - ruchPodpis
          - timeFromNtp
          - bldUnix
          - ruchHZglos
            - logf …
          - hexBytes
          - shaInit
          - shaUpd (wyżej)
          - shaFin (wyżej)
          - hexStr
        - mqDl
        - ruchPisz
    - ruchNumer (wyżej)
    - timeFromNtp
    - ruchPub (wyżej)
  - mdnsService
    - logText (wyżej)
    - ethUp
    - mdnsKrok
  - internetService
    - netTestTeraz `C0_SIEC`
      - ethUp
      - crumb0
      - gniazdaTxt (wyżej)
    - logf (wyżej)
    - mqWznow
    - mailWznow
    - timeFromNtp
  - ntpService
    - udpWolne
    - timeFromNtp
  - flushLogToFlash (wyżej)
  - sesjeZapiszRestart
    - fsP (wyżej)
  - plannedReboot
  - syslogService
    - udpMoznaChwilowo (wyżej)
  - flashCzeka (wyżej)
  - zdFlushPub (wyżej)

### setup1 (linia 11758)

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

### loop1 (linia 11968)

- **loop1** `CR_BR_USB, CR_IDLE, CR_USB_READ, CR_USB_STALL, CR_USB_TASK`
  - strazStart1
  - pulapkaC0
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
      - naprChce (wyżej)
      - naprMa (wyżej)
      - naprProwadzi (wyżej)
      - usbDevicePresent
      - logText (wyżej)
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
          - logText (wyżej)
          - logf (wyżej)
          - restartUsbHost (wyżej) `CR_USB_DEINIT, CR_USB_INIT`
      - rstPulse
        - logText (wyżej)
        - logf (wyżej)
        - apiPump (wyżej)
      - waitNodeBoot (wyżej) `CR_BOOTWAIT`
      - naprOddaj (wyżej)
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
  - naprProwadzi (wyżej)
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
    - pkgSamFactory (wyżej)
    - logf (wyżej)
    - flushLogToFlash (wyżej)
  - fwSet (wyżej)
  - flashPackage `CR_ETAP_FS, CR_FLASH`
    - logf (wyżej)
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
      - espUkladS3
        - espReadReg (wyżej)
        - logText (wyżej)
        - logf (wyżej)
    - espZwolnijStartProg
      - espReadReg (wyżej)
      - logText (wyżej)
      - put32
      - espCmd (wyżej)
    - espCmd (wyżej)
    - put32
    - infoLine
    - readFileStr (wyżej)
    - timeoutPerMb
    - partGdzie (wyżej)
    - nvsWgr
    - nvsGdzie (wyżej)
    - nvsKasujRom
      - espCmd (wyżej)
      - put32
      - logf (wyżej)
    - runSeqBlocking (wyżej)
    - waitNodeBoot (wyżej) `CR_BOOTWAIT`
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
    - kopiaJestA (wyżej)
    - legalnyMs
    - wspWez
    - usbWriteAll (wyżej)
    - apiPump (wyżej)
    - apiConnect (wyżej) `CR_API`
    - wspOddaj
    - logText (wyżej)
  - nodeWatchService
    - naprProwadzi (wyżej)
    - apiProbe (wyżej)
    - logf (wyżej)
    - nodeRecover (wyżej)

## Ślady watchdoga – gdzie ustawiane

| Ślad | Funkcja (linia) |
| --- | --- |
| `C0_APWEZ` | loop (11690) |
| `C0_BRIDGE` | bridgeService (7493), loop (11690) |
| `C0_BR_WRITE` | bridgeService (7493) |
| `C0_ETHSTRAZ` | ethStraz (8062) |
| `C0_INNE` | loop (11690) |
| `C0_LOGFLASH` | loop (11690) |
| `C0_LORA` | loop (11690) |
| `C0_MAIL` | loop (11690) |
| `C0_MAIL_HTTP` | mailHttp (6838) |
| `C0_MODBUS` | loop (11690) |
| `C0_MQTT` | loop (11690) |
| `C0_MQTT_CONNACK` | mqAckKrok (6131) |
| `C0_MQTT_DNS` | mqLaczBezpiecznie (6082) |
| `C0_MQTT_TCP` | mqLaczBezpiecznie (6082) |
| `C0_PLYTKA` | loop (11690) |
| `C0_POWMAN` | loop (11690) |
| `C0_PRACA` | loop (11690), mqAckKrok (6131), mqLaczBezpiecznie (6082) |
| `C0_SIEC` | ethStraz (8062), loop (11690), netTestTeraz (6010) |
| `C0_STRONA` | fwPortService (4009), loop (11690) |
| `C0_USBPOWROT` | loop (11690) |
| `C0_ZDARZ` | loop (11690) |
| `CR_API` | apiConnect (2197) |
| `CR_BOOTWAIT` | waitNodeBoot (2333) |
| `CR_BR_USB` | loop1 (11968) |
| `CR_CFG` | sendConfig (2498) |
| `CR_ETAP_FS` | flashPackage (3000) |
| `CR_FLASH` | flashPackage (3000) |
| `CR_IDLE` | loop1 (11968), setup (8207), setup1 (11758) |
| `CR_REBOOTWAIT` | apiWaitReboot (2298) |
| `CR_USB_DEINIT` | restartUsbHost (1159) |
| `CR_USB_INIT` | restartUsbHost (1159), setup1 (11758) |
| `CR_USB_READ` | loop1 (11968) |
| `CR_USB_STALL` | loop1 (11968) |
| `CR_USB_TASK` | loop1 (11968) |

## Zmienne globalne wg rdzeni

Rdzeń 0 = sieć (setup/loop), rdzeń 1 = USB (setup1/loop1, callbacki TinyUSB), przerwanie = strażnik. Stałe (`const`/`constexpr`) pominięte. Zmienna lokalna o tej samej nazwie da fałszywe trafienie.

wspolna: 250 · przerwanie: 4 · rdzen 0: 351 · rdzen 1: 62 · poza funkcjami: 1 · biblioteka: 1

**Do sprawdzenia** (to nie wykryte błędy, tylko miejsca do przejrzenia: wspólna zmienna bez `volatile` i bez muteksu bywa poprawna, np. zapisywana tylko przed startem drugiego rdzenia): `bootBuf`, `brKoniecMs`, `brSt`, `c1FwOst`, `cfg`, `chunkBuf`, `cmdBuf`, `dAdmLokMs`, `dAdmOkMs`, `dBleAuthMs`, `dostQ`, `dOstZmMs`, `dOstZmZr`, `dSekcje`, `dWifiMs`, `etapStartCzas`, `etapStartTryb`, `flogSaved`, `fwMsg`, `kpRestMs`, `mailNr`, `MalyFS`, `malyOk`, `mbTx`, `naprObs`, `naprOstOk`, `naprOstOkMs`, `naprZrob`, `nlBytes`, `nlDelta`, `nlFirst`, `nlFs`, `nlGzSesja`, `nlKalGen`, `nlKalMs`, `nlKalOk`, `nlKalWolne`, `nlNext`, `nlRawSesja`, `nodeDev`, `nodeEnv`, `nodeFw`, `nodeLong`, `nodeShort`, `nwLastCheck`, `opKto`, `opTime`, `petla`, `pklGen`, `pktB`, `pktGodz`, `plEnv`, `plHwZ`, `plogSaved`, `plogTotal`, `plZgoda`, `pmApiAgoBoot`, `pmOn`, `pmWoke`, `proby`, `ramMinWolne`, `rstPlanMs`, `rstPulseAt`, `wz`, `wzOpMs`, `XfFS`, `xfStan`, `zdBlad`, `zdOdMaila`

| Zmienna | Linia | volatile | Klasa | Uwagi | Funkcje |
| --- | --- | --- | --- | --- | --- |
| `apiNodeNum` | 550 | tak | wspolna |  | kopiaDodaj, apiFrame, logApiService, apiConnect, awPinWyslij, kopiaPrzywrocC1, apiWaitReboot, sendConfig … (+8) |
| `apiOstMs` | 756 | tak | wspolna |  | apiFrame, swService |
| `apiReg` | 783 | tak | wspolna |  | apiFrame, naprawaService |
| `apiRegMs` | 783 | tak | wspolna |  | apiFrame, naprawaService |
| `apiStala` | 547 | tak | wspolna |  | usbWriteAll, apiSendText, apiStalaService, logApiService, sondaCisza, mqDolService, kopiaService1, kpReakcja … (+2) |
| `awEtap` | 748 | tak | wspolna |  | awTrwa, naprStanTxt, awZapisz, awEtapNa, awTxt, awStop, awService |
| `awLan` | 750 | tak | wspolna |  | awTik, awKoniec, awService |
| `awLanCrash` | 750 | tak | wspolna |  | awTik, awKoniec, awService, heltecText |
| `awPin` | 751 | tak | wspolna |  | awPinWyslij, awService |
| `awPustyIle` | 750 | tak | wspolna |  | awKoniec, awService, heltecText |
| `awTikIle` | 749 | tak | wspolna |  | awTik, naprOcenaStart, naprOcenaService, awEtapNa, awSprawdz, awService |
| `awTikMs` | 749 | tak | wspolna |  | awTik, kopiaService1, kpReakcja, awSprawdz, awService, swService, heltecText |
| `awZglos` | 750 | tak | wspolna |  | awKoniec, awService, loop1 |
| `bootBooted` | 731 | tak | wspolna |  | logFlashService, heltecText |
| `bootBuf` | 727 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | bootAppend, logFlashService, heltecText |
| `bootLen` | 727 | tak | wspolna |  | bootAppend, logFlashService, heltecText |
| `bootMesh` | 732 | tak | wspolna |  | logFlashService, heltecText |
| `bootReportWanted` | 406 | tak | wspolna |  | bootReportService, setup |
| `bootRom` | 730 | tak | wspolna |  | logFlashService, heltecText |
| `bootStan` | 728 | tak | wspolna |  | flashCzeka, bootAppend, handleStatus, logFlashService, handleDownloadBoot, dostService, stanTxt, heltecText |
| `bootStartMs` | 729 | tak | wspolna |  | flashCzeka, apiStalaService, logApiService, flashPackage, logFlashService, wspService, heltecText |
| `brActive` | 356 | tak | wspolna |  | tuh_cdc_umount_cb, apiStalaService, logApiService, apiConnect, configFromPackage, flashPackage, flushLogToFlashImpl, logFlashService … (+27) |
| `brDown` | 335 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, wspService, readHeltec |
| `brKoniecApi` | 358 | tak | wspolna |  | apiStalaService, brRozlacz, loop1 |
| `brKoniecMs` | 357 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logFlashService, brRozlacz, dostZmianaKoniec, legalnyMs |
| `brLost` | 361 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brMqPom` | 364 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brPelny` | 364 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brRamekUp` | 364 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brRebootMs` | 366 | tak | wspolna |  | bridgeService, loop1, heltecText |
| `brSt` | 363 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | brDoWezla, bridgeService, loop1 |
| `brUp` | 335 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, wspService, loop1 |
| `brWezRst` | 365 | tak | wspolna |  | tuh_cdc_umount_cb, logFlashService, checkBootselReset, bridgeService, wspService, apFwdService, heltecText |
| `c1FwOst` | 4444 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1FwReq` | 4444 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1Obr` | 341 | tak | wspolna |  | wspService, loop1 |
| `c1OkReq` | 4444 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1Restart` | 513 | tak | wspolna |  | core1Check, setup1 |
| `c1StartMs` | 514 | tak | wspolna |  | restartUsbHost, usbPowrotService, setup1, loop1 |
| `cdcIdx` | 1026 | tak | wspolna |  | startSeq, runSeq, tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, setLinesBlocking, sondaDtr, drainUsb … (+28) |
| `cfg` | 180 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | ethMacUstaw, maskPryw, logText, apiFrame, noteNodeInfo, chSecure, apiSendText, apiStalaService … (+156) |
| `chDown` | 566 | tak | wspolna |  | apiFrame, mqAckKrok |
| `chNazwa` | 566 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqAckKrok |
| `chunkBuf` | 354 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | kopiaDodaj, kopiaPrzywrocC1, handleFwChunkData, chunkShaOk, fwKawalekZapisz, fwPortKlient, handleFwEnd, flushLogToFlashImpl … (+8) |
| `cmdBuf` | 403 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | loraCmd, loraCmdService |
| `cmdFrom` | 403 | tak | wspolna |  | loraCmd, loraCmdService |
| `cmdPending` | 403 | tak | wspolna |  | loraCmd, loraCmdService |
| `core1Beat` | 510 | tak | wspolna |  | c1Cichy, usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, pkgCrcPlik, setup … (+4) |
| `core1Parked` | 612 | tak | wspolna |  | pmGoSleep, pmCore1Park, core1Check |
| `dAdmLokMs` | 9723 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostService, legalnyMs |
| `dAdmOkMs` | 9723 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostPrzyjmij, dostZmianaKoniec, dostService, legalnyMs |
| `dBleAuthMs` | 9723 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, dostService, legalnyMs |
| `dlKrokiTrwa` | 835 | tak | wspolna |  | flashCzeka, tcpMoznaPrzekaznik, stanTxt, zasobyService, dlKroki |
| `dostQ` | 9556 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostPush, dostService |
| `dostR` | 9556 | tak | wspolna |  | dostPush, dostService |
| `dostW` | 9556 | tak | wspolna |  | dostPush, dostService |
| `dOstZmMs` | 9726 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, rytmNadanie, legalnyMs, kopiaZapisz0 |
| `dOstZmZr` | 9726 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, rytmNadanie, legalnyMs, kopiaZapisz0 |
| `dSekcje` | 742 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostLinia, dostZmianaKoniec |
| `dSekcjeMs` | 742 | tak | wspolna |  | dostLinia, dostZmianaKoniec, kopiaService1 |
| `dWifiMs` | 9723 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | dostZmianaKoniec, dostService, legalnyMs |
| `etapPkgOk` | 647 | tak | wspolna |  | setup, loop1 |
| `etapStart` | 647 | tak | wspolna |  | setup, loop1 |
| `etapStartCzas` | 647 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `etapStartProba` | 647 | tak | wspolna |  | setup, loop1 |
| `etapStartTryb` | 647 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `fabrKandMs` | 783 | tak | wspolna |  | naprawaService, heltecText |
| `fabrTrwa` | 743 | tak | wspolna |  | obronaWstrzymana, configFromPackage, heltecText |
| `fbFacMs` | 817 | tak | wspolna |  | flashPackage, fbFacService |
| `fbPrzywroc` | 818 | tak | wspolna |  | flashPackage, fbFacService |
| `flBezCfg` | 508 | tak | wspolna |  | etapZapisz, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flNvsNadp` | 819 | tak | wspolna |  | nvsKasujRom, flashPackage, wzService |
| `flogLastMs` | 4975 |  | wspolna | wspolna bez volatile - pod muteksem | flushLogToFlashImpl, logFlashService |
| `flogSaved` | 4975 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logFlashService, brRozlacz |
| `flTylkoApp` | 504 | tak | wspolna |  | etapZapisz, noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flTylkoOta` | 503 | tak | wspolna |  | noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flushMtx` | 5121 |  | wspolna |  | flushLogToFlash |
| `flWymusKas` | 816 | tak | wspolna |  | flashPackage, fbFacService |
| `fsReady` | 619 | tak | wspolna |  | plytkaService, handleDownloadPico, nlPrzelacz, flushLogToFlashImpl, zdFlushPub, syslogService, logFlashService, handleDownloadFlash … (+11) |
| `fwMsg` | 521 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fwSet, configFromPackage, pakietUsun, pakietAkcjaK, flashPackage, handleStatus, handleFwBegin, handleFwEnd … (+8) |
| `fwPct` | 520 | tak | wspolna |  | fwSet, flashFail, cfgFail, apiConnect, sendConfig, pakietUsun, pakietAkcjaK, flashPackage … (+9) |
| `fwState` | 519 | tak | wspolna |  | usbWriteAll, flashFail, lfsZajety, pkgSlot1Uzupelnij, apiSendText, apiStalaService, logApiService, cfgFail … (+68) |
| `heltecMounted` | 718 | tak | wspolna |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, apiStalaService, logApiService, bootReportService, pakietAkcjaK, flashPackage … (+32) |
| `kopiaIle` | 1626 | tak | wspolna |  | kopiaDodaj, kopiaService1, kopiaZapisz0 |
| `kopiaN` | 1626 | tak | wspolna |  | kopiaDodaj, kopiaService1, kopiaZapisz0 |
| `kopiaPoInst` | 507 | tak | wspolna |  | flashPackage, kopiaPoInstService |
| `kopiaStan` | 1626 | tak | wspolna |  | kopiaService1, kopiaZapisz0 |
| `kopiaWymus` | 1626 | tak | wspolna |  | setup, kopiaService1 |
| `kpIle` | 760 | tak | wspolna |  | kopiaPrzywrocC1, wspService |
| `kpKoniec` | 760 | tak | wspolna |  | kopiaPrzywrocC1, wspService |
| `kpN` | 760 | tak | wspolna |  | kopiaPrzywrocC1, fbFacService, numService, kopiaPoInstService, kopiaPrzywrocStart, kpReakcja |
| `kpRestMs` | 771 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | legalnyMs, kopiaZapisz0, kopiaPrzywrocStart |
| `kpWynik` | 760 | tak | wspolna |  | kopiaPrzywrocC1, kopiaPrzywrocStart, wspService |
| `lastApiUse` | 596 | tak | wspolna |  | apiAgoSec, apiConnect, brRozlacz, kopiaService1, apiProbe, nodeWatchService, naprOdliczTxt, loop1 |
| `lastRxMs` | 591 | tak | wspolna |  | otaCiszaOk, apiWaitReboot, waitNodeBoot, ciszaService, naprTrwaService, rxService, naprUzbrService, kopiaService1 … (+9) |
| `lcIdx` | 473 | tak | wspolna |  | queueLora, loraCmdService |
| `lczR` | 853 |  | wspolna | wspolna bez volatile - pod muteksem | lczSzukaj, logAppend |
| `lczW` | 853 |  | wspolna | wspolna bez volatile - pod muteksem | lczSzukaj, logAppend |
| `logBuf` | 715 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `logHead` | 716 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `logMtx` | 721 |  | wspolna |  | logLock, lczSzukaj, logAppend, logText, logSince, picoLogSnapshot, handleDownload, zdFlush … (+9) |
| `logNodeNum` | 589 | tak | wspolna |  | runSeqBlocking, apiFrame, apiWaitReboot, waitNodeBoot, sendConfig, flashPackage, handleInfo, krtTxt … (+7) |
| `logTotal` | 723 | tak | wspolna |  | logAppend, logSince, handleDownload, flushLogToFlashImpl, logFlashService, ruchCzytaj, ruchService, mailRam … (+1) |
| `logWrapped` | 717 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, ruchCzytaj, mailRam |
| `loraPreset` | 567 | tak | wspolna |  | apiFrame, mqAckKrok |
| `loraQ` | 399 |  | wspolna | wspolna bez volatile - pod muteksem | queueLora, loraQService, loop1 |
| `loraQMtx` | 401 |  | wspolna |  | queueLora, loraQService, handleSettingsPost, c1Blokada, blokKluczTxt, blokLora, loop1, loraCmdService |
| `loraQn` | 399 | tak | wspolna |  | queueLora, loraQService, pmService, loop1, netService |
| `loraUsePreset` | 567 | tak | wspolna |  | apiFrame, mqAckKrok |
| `lst` | 769 | tak | wspolna |  | lstParsuj, ruchService, kpReakcja |
| `mailNr` | 4968 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlUsunNajstarszy, nlPrzelacz, mailWczytaj, mailZapiszStan, nlUsunWszystkie, mailWyslij, wezelZapomnij, mailNiewyslane … (+2) |
| `MalyFS` | 100 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, ustawUsun, setup |
| `malyOk` | 101 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, handleFwBegin, fwKawalekOdp, handleInfo, ustKopiaZapisz, ustWczytaj, loadSettings … (+4) |
| `mbTx` | 6557 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | mbTelemetria, mbTxService |
| `mqDn` | 568 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqDnN` | 568 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqMtx` | 570 |  | wspolna |  | apiFrame, mqOdebrany, mqAckKrok, mqttService, mqDolService, c1Blokada |
| `mqUp` | 568 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUpN` | 568 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUtrac` | 569 | tak | wspolna |  | mqDodaj, mqttTxt, mqDolService |
| `mqWez` | 565 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqWezSeq` | 565 | tak | wspolna |  | apiFrame, mqttService |
| `mtLogMs` | 756 | tak | wspolna |  | swService, heltecText |
| `napr` | 9374 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprArbMtx` | 9400 |  | wspolna |  | naprChce, naprMa, naprOddaj |
| `naprBootWgr` | 820 | tak | wspolna |  | logFlashService, wzService, naprawaService, heltecText |
| `naprCrashI` | 811 | tak | wspolna |  | nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprawaService, heltecText |
| `naprCrashT` | 811 | tak | wspolna |  | naprawaService, heltecText |
| `naprDo` | 9399 | tak | wspolna |  | naprWygaslo, naprChce |
| `naprFabrMs` | 814 | tak | wspolna |  | flashPackage, nTrStart, naprTrwaService, fbFacService, wspService, naprawaService |
| `naprFabrRodz` | 815 | tak | wspolna |  | naprTrwaService, naprawaService, heltecText |
| `naprGen` | 9399 | tak | wspolna |  | naprChce, naprMa, naprOddaj, swPonowienia |
| `naprI` | 9374 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprKto` | 9399 | tak | wspolna |  | naprWygaslo, naprProwadzi, naprChce, naprMa, naprOddaj |
| `naprMtx` | 9379 |  | wspolna |  | naprawaZapis, naprawyTxt |
| `naprN` | 9374 |  | wspolna | wspolna bez volatile - pod muteksem | naprawaZapis, naprawyTxt |
| `naprObs` | 9375 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `naprOd` | 9399 | tak | wspolna |  | naprChce, naprOddaj, naprProwadziTxt |
| `naprOstOk` | 9377 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, naprOcenaService, stanTxt |
| `naprOstOkMs` | 9377 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, naprOcenaService, stanTxt |
| `naprPustyMs` | 821 | tak | wspolna |  | naprOcenaStart, naprOcenaService, naprawaService, heltecText |
| `naprRadioI` | 824 | tak | wspolna |  | nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprawaService, heltecText |
| `naprRestI` | 807 | tak | wspolna |  | rstPolicz, nTrStart, naprOcenaStart, naprOcenaService, naprTrwaService, naprUzbrService, naprawaService |
| `naprRestT` | 807 | tak | wspolna |  | rstPolicz, naprawaService |
| `naprStrazNic` | 822 | tak | wspolna |  | naprOcenaStart, naprOcenaService, naprawaService, nodeRecover |
| `naprZnikI` | 823 | tak | wspolna |  | naprawaService, loop1 |
| `naprZnikT` | 823 | tak | wspolna |  | naprawaService, loop1 |
| `naprZrob` | 9375 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | naprawaZapis, stanTxt |
| `nlBytes` | 4964 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRozmiar, nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, logiFlashTxt, miejsceNaPakiet … (+4) |
| `nlDelta` | 4994 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlUsunNajstarszy, flushLogToFlashImpl |
| `nlFirst` | 4964 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, pobrZakres, handleDownloadFlash, mailWczytaj … (+7) |
| `nlFs` | 4957 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRezerwa, nlInit, nlWolne, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, handleDownloadFlash … (+10) |
| `nlGzSesja` | 4974 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nlKalGen` | 4994 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalMs` | 4994 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalOk` | 4994 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlPrzelacz, xfUzService, netService |
| `nlKalWolne` | 4994 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac |
| `nlNext` | 4964 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlPrzelacz, logZwolnij, flushLogToFlashImpl, pobrZakres, handleDownloadFlash, mailWczytaj, nlUsunWszystkie … (+6) |
| `nlRawSesja` | 4974 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nodeDev` | 559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaService, wezelZapomnij |
| `nodeEnv` | 559 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaTxt, plytkaService, plytkaOk, flashPackage, handleStatus, wezelZapomnij, stanTxt |
| `nodeFw` | 404 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, loraQService, pakietAkcjaK, flashPackage, handleInfo, mailWyslij, wezelZapomnij, werService … (+5) |
| `nodeHw` | 558 | tak | wspolna |  | apiFrame, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij, kopiaZapisz0, kopiaUzyt |
| `nodeLines` | 720 | tak | wspolna |  | tuh_mount_cb, sondaDtr, wezelOkService, usbPowrotService, loop1, heltecText |
| `nodeLong` | 404 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo, mailWyslij, stanTxt |
| `nodeShort` | 404 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo, stanTxt |
| `nodeTemp` | 551 | tak | wspolna |  | termService, heltecText |
| `nodeTempMs` | 551 | tak | wspolna |  | termService, heltecText |
| `nodeTimeOk` | 925 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodMs` | 926 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodSec` | 926 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `numOczek` | 506 | tak | wspolna |  | flashPackage, numService, wspService |
| `numOczekMs` | 506 | tak | wspolna |  | flashPackage, wspService |
| `numProba` | 506 | tak | wspolna |  | flashPackage, numService, wspService |
| `numSprMs` | 506 | tak | wspolna |  | flashPackage, numService, wspService |
| `nvsWgrMs` | 786 | tak | wspolna |  | nvsWgr, flashPackage, setup, loraCmdService |
| `nvsWynik` | 755 | tak | wspolna |  | nvsKasujTeraz, awService |
| `nwLastCheck` | 11852 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nodeWatchService, naprOdliczTxt |
| `opKto` | 3520 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | opKtoUstaw, loop |
| `opTime` | 539 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | etapZapisz, opTimeStr, pakietAkcjaK, handleFwFlash, handleCfgSend, loop1, netService |
| `otaMs` | 738 | tak | wspolna |  | wzService, awService, swService, nodeWatchService, naprOdliczTxt, heltecText |
| `otaUsbMs` | 739 | tak | wspolna |  | otaUsbTrwa, heltecText |
| `partZapiszFlag` | 505 | tak | wspolna |  | flashPackage, netService |
| `petla` | 9312 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt, obcNieTxt, petlaObc, stanTxt, zasobyService |
| `picoTxIle` | 770 | tak | wspolna |  | apiSendText, ruchService, apiSendData, kpReakcja |
| `pkgNaXf` | 1917 | tak | wspolna |  | pkgFs, pkgUstalGdzie, lfsZajety, pkgSlot1Uzupelnij, slotyZamien, pkgPrzedNowym, pakietLista, pakietAkcjaK … (+2) |
| `pkgWgranyFlag` | 509 | tak | wspolna |  | flashPackage, netService |
| `pklGen` | 1919 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pklZmiana, pakietLista, nlKalibruj, awService, netService |
| `pktB` | 9522 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pktTik, pktSuma, pkt |
| `pktGodz` | 9522 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pktTik, pkt |
| `plEnv` | 2791 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij, stanTxt |
| `plHwZ` | 2791 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaService, plytkaOk, handleStatus, wezelZapomnij |
| `plogBuf` | 879 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plogHead` | 880 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plogSaved` | 882 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, loop |
| `plogTotal` | 882 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logText, zdFlush, syslogService, loop |
| `plogWrapped` | 881 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush, syslogService |
| `plZgoda` | 2792 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaZgoda, plytkaOk, handleStatus, setup |
| `plZgodaMs` | 2792 | tak | wspolna |  | plytkaZgoda, plytkaOk, handleStatus, setup |
| `pmApiAgoBoot` | 597 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiAgoSec, pmLoadState |
| `pmCheckDone` | 614 | tak | wspolna |  | pmService, loop1 |
| `pmCheckReq` | 614 | tak | wspolna |  | pmService, loop1 |
| `pmOn` | 606 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmActive, pmSetFlag, pmBootselOff, pmLoadState, pmService, pmExtend, pmStatus … (+5) |
| `pmPark` | 612 | tak | wspolna |  | pmGoSleep, loop1 |
| `pmWoke` | 615 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmEarlyBoot, pmLoadState, pmService, usbBootFixService, kopiaService1, usbPowrotService, loop1 |
| `proby` | 3525 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | progUsbDoRom, progUsbDoRomI, probaDla, blokadaSek, zlaProba, dobraProba, swService, apSkan |
| `ramMinWolne` | 9313 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt, stanTxt |
| `reqCmd` | 502 | tak | wspolna |  | pakietAkcjaK, handleFwFlash, handleCfgSend, checkBootselReset, setup, naprZrobilbym, fbFacService, numService … (+11) |
| `resetNodeAfterUpdate` | 408 | tak | wspolna |  | setup, loop1 |
| `rstPlanMs` | 4971 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logFlashService, numService, loop1 |
| `rstPulseAt` | 11805 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nodeRecover, naprOdliczTxt |
| `rstWezlaMs` | 733 | tak | wspolna |  | flashCzeka, progUsbDoRom, nvsKasujTeraz, bootloaderTest, awPinWyslij, kopiaPrzywrocC1, usbPowrotService, setup1 … (+4) |
| `rxLoraIle` | 810 | tak | wspolna |  | rxService, heltecText |
| `setupKoniec` | 620 | tak | wspolna |  | usbPowrotService, loop, loop1 |
| `strazGotowe` | 913 | tak | wspolna |  | strazSnapshot, loop1 |
| `totalBytes` | 719 | tak | wspolna |  | handleStatus, handleFwBegin, nlWolne, fsWolne, miejsceNaPakiet, zasFlashWolne, zasobyTxt, readHeltec … (+1) |
| `upActive` | 525 | tak | wspolna |  | pkgSlot1Uzupelnij, plytkaService, pakietUsun, pakietLista, pakietAkcjaK, pkgOstatniNa1, handleRoot, handleStatus … (+37) |
| `upPrzyg` | 342 | tak | wspolna |  | handleFwBegin, kopiaService1 |
| `usbBaner` | 594 | tak | wspolna |  | usbPowrotService, heltecText, usbStallService |
| `usbHostReq` | 613 | tak | wspolna |  | usbBootFixService, usbPowrotService, loop1 |
| `usbLastPid` | 1062 | tak | wspolna |  | tuh_mount_cb, sondaDtr, progUsbDoRomI, espEnterAndSync, naprawaService, usbPowrotService, resetNodeFull, loop1 … (+1) |
| `usbLastVid` | 1062 | tak | wspolna |  | tuh_mount_cb, sondaDtr, progUsbDoRomI, espEnterAndSync, naprawaService, usbPowrotService, resetNodeFull, loop1 … (+1) |
| `usbOtg1001` | 793 | tak | wspolna |  | usbProg, tuh_mount_cb, sondaDtr, espEnterAndSync, flashPackage |
| `usbRatunek` | 513 | tak | wspolna |  | core1Check, setup1, loop1 |
| `usbRestMs` | 825 | tak | wspolna |  | restartUsbHost, usbRestTxt, loop1 |
| `usbRomMs` | 593 | tak | wspolna |  | usbPowrotService, heltecText, usbStallService |
| `usbStEtap` | 595 | tak | wspolna |  | usbPowrotService, usbStallService |
| `usbStPow` | 595 | tak | wspolna |  | usbPowrotService, usbStallService |
| `usbStPowMs` | 595 | tak | wspolna |  | usbPowrotService, usbStallService |
| `wezDlMs` | 592 | tak | wspolna |  | nvsKasujTeraz, bootloaderTest, flashPackage, awSprawdz, loop1, heltecText, usbStallService |
| `wezRestIle` | 734 | tak | wspolna |  | stanTxt, heltecText |
| `wezRestMs` | 734 | tak | wspolna |  | stanTxt, heltecText |
| `wezRestPlan` | 734 | tak | wspolna |  | stanTxt, heltecText |
| `wezSetupMs` | 370 | tak | wspolna |  | wezelStartuje, bridgeService, heltecText |
| `wezStartMs` | 370 | tak | wspolna |  | wezelStartuje, bridgeService, rytmNadanie, dostService, kopiaService1, naprawaService, usbPowrotService, heltecText |
| `wezStartWidziany` | 407 | tak | wspolna |  | bootReportService, logFlashService |
| `wezZapMs` | 805 | tak | wspolna |  | dostZmianaKoniec, dostService, heltecText |
| `wezZywyMs` | 783 | tak | wspolna |  | apiFrame, naprOcenaService, fbFacService, numService, kopiaPoInstService, awSprawdz, awService, swService … (+3) |
| `wgrNiepMs` | 4970 |  | wspolna | wspolna bez volatile - pod muteksem | logFlashService, loop1 |
| `wlascOpMs` | 741 | tak | wspolna |  | obronaWstrzymana, nvsKasujTeraz, configFromPackage, setup, dostService, legalnyMs, kopiaZapisz0, awService … (+2) |
| `wspKto` | 341 | tak | wspolna |  | wspWez, wspOddaj, wspOdmowa409, handleFwBegin, lfsFormatZKopia, wspService, obcNieTxt |
| `wspMtx` | 340 |  | wspolna |  | wspWez, wspOddaj |
| `wz` | 9933 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | partGdzie, wzZapisz, wzWczytaj, wzTxt, wzUczy, wzOdNowa, wzService, stanTxt |
| `wzOpMs` | 9934 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | wzService, naprUzbrService, legalnyMs, kopiaZapisz0, swService |
| `XfFS` | 5849 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, fsP, pkgUsunWszedzie, slot2Jest, metaTxt, metaZapisz, metaUstawTresc … (+19) |
| `xfKarmDo` | 4996 | tak | wspolna |  | nlKalibruj, xfLRead |
| `xfStan` | 5590 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, pkgUsunWszedzie, slot2Jest, metaTxt, slot2Usun, pkgSlot1Uzupelnij, slotyZamien … (+22) |
| `zasPauza` | 884 | tak | wspolna |  | apiConnect, handleDownload, handleDownloadFlash, handleDownloadFlashZip, handleDownloadFlashGz, mailWyslij, startWifi, wifiOff … (+5) |
| `zdBlad` | 883 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | handleStatus, zdFlush |
| `zdOdMaila` | 5090 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, mailService |
| `lwipCtx` | 110 | tak | przerwanie |  | ethStart, strazZapis, c1Blokada |
| `strazAlarm` | 8974 | tak | przerwanie |  | strazZapis, strazStart |
| `strazAlarm1` | 912 | tak | przerwanie |  | strazZapis, strazStart1 |
| `strazRam` | 904 | tak | przerwanie |  | setup, strazZapis, strazSnapshot, strazPokaz, hfZapis, lw1Raport |
| `alarmIle` | 3577 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `alarmOdMs` | 3577 |  | rdzen 0 |  | alarmDodaj, mailService |
| `alarmy` | 3577 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `apDnsOn` | 703 |  | rdzen 0 |  | apDnsZmien, apWezService, loop |
| `apF` | 11227 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apKto, apListaTxt, apTxt, handleApWez |
| `apFn` | 11227 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apKto, apListaTxt, apTxt, handleApWez |
| `apKlienci` | 11424 |  | rdzen 0 |  | apNtpService, apMcService, apWezService |
| `apL` | 11226 |  | rdzen 0 |  | apZnajdz, apSkan, apMcService, apListaTxt, apTxt, handleApWez |
| `apLn` | 11226 |  | rdzen 0 |  | apZnajdz, apSkan, apMcService, apListaTxt, apTxt, handleApWez |
| `apM` | 11235 |  | rdzen 0 |  | apMqService, apTxt, handleApWez |
| `apMcG` | 11450 |  | rdzen 0 |  | apMcZamknij, apMcService |
| `apMcGn` | 11450 |  | rdzen 0 |  | apMcZamknij, apMcService |
| `apMcLan` | 11448 |  | rdzen 0 |  | apMcService, apListaTxt |
| `apMcLic` | 11236 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcOn` | 11236 |  | rdzen 0 |  | apMcZamknij, apMcService, apListaTxt, apTxt |
| `apMcPom` | 11449 |  | rdzen 0 |  | apMcService |
| `apMcU` | 11236 |  | rdzen 0 |  | apMcZamknij, apMcService |
| `apMcZAp` | 11449 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcZLan` | 11449 |  | rdzen 0 |  | apMcService, apTxt |
| `apMqBezOchr` | 11370 |  | rdzen 0 |  | apMqService |
| `apMqLic` | 11236 |  | rdzen 0 |  | apMqService |
| `apMqNowyMs` | 203 |  | rdzen 0 |  | mqttService, ruchService, apMqService |
| `apMqOn` | 11235 |  | rdzen 0 |  | apMqService, apTxt |
| `apMqSrv` | 11235 |  | rdzen 0 |  | apMqService |
| `apMqTlsSrv` | 11369 |  | rdzen 0 |  | apMqService |
| `apNtpOn` | 11236 |  | rdzen 0 |  | apNtpService |
| `apNtpU` | 11236 |  | rdzen 0 |  | apNtpService |
| `apProbaMs` | 200 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | dostService, apSkan |
| `apSa` | 11228 |  | rdzen 0 |  | apSesjaZamknij, apFwdService |
| `apSb` | 11228 |  | rdzen 0 |  | apSesjaZamknij, apFwdService |
| `apSOd` | 11228 |  | rdzen 0 |  | apSesjaZamknij, apFwdService |
| `apSPort` | 360 |  | rdzen 0 |  | bridgeService, apSesjaZamknij, apFwdService, apTxt, handleApWez |
| `apUsbEvMs` | 200 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | dostService, apSkan |
| `asRam` | 910 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | setup, __assert_func |
| `audK` | 3519 |  | rdzen 0 |  | tokenOk, handleSettingsPost |
| `audKto` | 3519 |  | rdzen 0 |  | tokenOk, audytOp, handleSettingsPost, handleApWez |
| `awBezCfg` | 10602 |  | rdzen 0 |  | awZapisz, awZlec, awService |
| `awEtapMs` | 10602 |  | rdzen 0 |  | awEtapNa, awSprawdz, awService |
| `awKopiaZrob` | 10601 |  | rdzen 0 |  | awService |
| `awNvsPierw` | 10601 |  | rdzen 0 |  | awZapisz, awService |
| `awNvsZrob` | 10601 |  | rdzen 0 |  | awZapisz, awKoniec, awService |
| `awPinMs` | 10602 |  | rdzen 0 |  | awService |
| `awPinZrob` | 10602 |  | rdzen 0 |  | awService |
| `awPowod` | 10602 |  | rdzen 0 |  | awTxt, awKoniec, awService |
| `awProby` | 10602 |  | rdzen 0 |  | awZapisz, awEtapNa, awZlec, awService |
| `awProgZrob` | 10601 |  | rdzen 0 |  | awZapisz, awKoniec, awService |
| `awSnap` | 10602 |  | rdzen 0 |  | awEtapNa, awSprawdz, awService |
| `blokOstKrok` | 10426 |  | rdzen 0 |  | blokKluczTxt, blokLora |
| `blokPauzaMs` | 10426 |  | rdzen 0 |  | blokLora |
| `blokZle` | 10426 |  | rdzen 0 |  | blokLora |
| `blokZleMs` | 10426 |  | rdzen 0 |  | blokLora |
| `brCl` | 7462 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brKbDown` | 364 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | brRozlacz, bridgeService, usbPowrotService |
| `brOd` | 7463 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brSrv` | 398 |  | rdzen 0 |  | bridgeService |
| `brUntil` | 359 |  | rdzen 0 |  | handleStatus, checkBootselReset, brTxt, brWlacz, bridgeService, pmBusy, stanTxt, statusLine |
| `brWstrz` | 6162 |  | rdzen 0 |  | mqttService |
| `brWstrzR` | 6162 |  | rdzen 0 |  | ruchService |
| `c1Cisza` | 684 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, loop |
| `c1Ratunek` | 685 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, c1MoznaRestart, core1Check |
| `cfgpS` | 2443 |  | rdzen 0 |  | cfgpStart, cfgpStop, cfgpKawalek |
| `chunkExpCrc` | 3500 |  | rdzen 0 |  | handleFwChunkData, fwKawalekZapisz, fwPortKlient |
| `chunkLen` | 3498 |  | rdzen 0 |  | handleFwChunkData, chunkShaOk, fwKawalekZapisz, fwKawalekOdp, fwPortKlient |
| `chunkOffset` | 3500 |  | rdzen 0 |  | handleFwChunkData, fwKawalekZapisz, fwKawalekOdp, fwPortKlient |
| `chunkOverflow` | 3499 |  | rdzen 0 |  | handleFwChunkData, fwKawalekZapisz, fwPortKlient |
| `chunkResult` | 3501 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone, fwPortKlient |
| `chunkT0` | 3503 |  | rdzen 0 |  | handleFwChunkData, fwKawalekZapisz, fwPortKlient |
| `dAdmLokTr` | 9724 |  | rdzen 0 |  | dostService |
| `dAdmOdrMs` | 9723 |  | rdzen 0 |  | dostOdrzuc, dostZmianaKoniec |
| `dAdmOdrNode` | 9723 |  | rdzen 0 |  | dostOdrzuc, dostZmianaKoniec, dostService |
| `dAdmOkNode` | 9723 |  | rdzen 0 |  | dostPrzyjmij, dostZmianaKoniec, dostService |
| `dAdmZdLen` | 9729 |  | rdzen 0 |  | dostService |
| `dAdmZdMs` | 9723 |  | rdzen 0 |  | dostOdrzuc, dostPrzyjmij, dostZmianaKoniec, dostService |
| `dAdmZdNode` | 9723 |  | rdzen 0 |  | dostPrzyjmij, dostZmianaKoniec, dostService |
| `dBleMs` | 9723 |  | rdzen 0 |  | dostService |
| `dCmdMs` | 9725 |  | rdzen 0 |  | dostService |
| `dlBuf` | 12955 |  | rdzen 0 |  | netDownload, netUpdate |
| `dlGot` | 680 |  | rdzen 0 |  | authOk, netDownload |
| `dlHttpMs` | 680 |  | rdzen 0 |  | netDownload |
| `dlHttpWl` | 680 |  | rdzen 0 |  | authOk, netDownload |
| `dlPiasek` | 409 |  | rdzen 0 |  | loraCmdService, netDownload |
| `dlReq` | 410 |  | rdzen 0 |  | pmFwOp, stanTxt, zasobyService, loraCmdService, dlKroki, netService |
| `dlSize` | 680 |  | rdzen 0 |  | authOk, netDownload |
| `dlSprawdz` | 12993 |  | rdzen 0 |  | dlKroki, netDownload |
| `dnsServer` | 702 |  | rdzen 0 |  | apDnsZmien, wifiService, loop |
| `dOstZmKto` | 9726 |  | rdzen 0 |  | dostZmianaKoniec, rytmNadanie |
| `dPkiMs` | 9729 |  | rdzen 0 |  | dostService |
| `dPkiNode` | 9729 |  | rdzen 0 |  | dostService |
| `dZmK` | 9725 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `dZmMs` | 9725 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `dZmTr` | 9725 |  | rdzen 0 |  | dostZmianaKoniec, dostService |
| `e51` | 264 |  | rdzen 0 |  | ethUp, ethTxt, ethPredkosc, ethLaczeTxt, ethLaczeTxt1, ethPhyLink, ethFlagi, ethPhyDiag … (+6) |
| `e55` | 263 |  | rdzen 0 |  | ethUp, ethTxt, ethPredkosc, ethLaczeTxt, ethLaczeTxt1, ethPhyLink, ethFlagi, ethPhyDiag … (+6) |
| `eth` | 312 |  | rdzen 0 |  | ethDhcp, myIp, ethUp, ethTxt, ethKonfig, ethBeginT, ethService, ethZapasService … (+6) |
| `ethAwaria` | 317 |  | rdzen 0 |  | ethZapasService, ethStraz, stanTxt |
| `ethFlInne` | 7749 |  | rdzen 0 |  | ethFlagi, ethFlagiTxt |
| `ethFlNieos` | 7749 |  | rdzen 0 |  | ethFlagi, ethFlagiTxt |
| `ethFlWpisy` | 7749 |  | rdzen 0 |  | ethFlagi |
| `ethInit` | 314 |  | rdzen 0 |  | ethUp, ethTxt, ethLaczeTxt, ethLaczeTxt1, ethFlagi, ethIntStraz, ethService, ethZapasService … (+4) |
| `ethLaczeSur` | 7647 |  | rdzen 0 |  | ethLaczeTxt, ethLaczeTxt1 |
| `ethMacB` | 269 |  | rdzen 0 |  | ethMacUstaw, handleSettingsGet, ethStart |
| `ethMacOk` | 269 |  | rdzen 0 |  | ethMacUstaw, handleSettingsGet |
| `ethPingOdp` | 8013 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethPingSeq` | 8014 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethWyl` | 315 |  | rdzen 0 |  | ethUp, ethIntStraz, ethService, ethStraz |
| `frSt` | 9803 |  | rdzen 0 |  | werService |
| `frWcz` | 9803 |  | rdzen 0 |  | werService |
| `fwOrigin` | 3960 |  | rdzen 0 |  | fwPortOdp, fwPortKlient |
| `fwSrv` | 3938 |  | rdzen 0 |  | fwPortService |
| `fwSrvOn` | 3938 |  | rdzen 0 |  | fwPortService |
| `hello` | 3518 |  | rdzen 0 |  | setup |
| `hostN` | 4553 |  | rdzen 0 |  | hostUstaw, startWifi, ethStart |
| `kpAlarmMs` | 778 |  | rdzen 0 |  | kpReakcja |
| `kpCo` | 778 |  | rdzen 0 |  | kopiaZapisz0, kpReakcja |
| `kpEtap` | 778 |  | rdzen 0 |  | kpReakcja |
| `kpPewna` | 765 |  | rdzen 0 |  | setup, kopiaUzyt, kopiaPrzywrocStart, kpReakcja, awService, loraCmdService |
| `kpPodejrz` | 779 |  | rdzen 0 |  | kopiaZapisz0 |
| `kpZad` | 778 |  | rdzen 0 |  | kopiaZapisz0, kpReakcja |
| `lastStaTry` | 213 |  | rdzen 0 |  | startWifi, wifiService |
| `ledSt` | 4828 |  | rdzen 0 |  | ledService, wifiOff |
| `mailBlad` | 678 |  | rdzen 0 |  | mailStraz, b64Flush, mailWyslij |
| `mailHttpMs` | 683 |  | rdzen 0 |  | mailHttp |
| `mailHttpStart` | 683 |  | rdzen 0 |  | authOk, mailService |
| `mailHttpWl` | 681 |  | rdzen 0 |  | authOk, mailHttp, mailService |
| `mailLoraMs` | 6769 |  | rdzen 0 |  | mailService |
| `mailOdlozMs` | 7143 |  | rdzen 0 |  | mailService |
| `mailOdrz` | 682 |  | rdzen 0 |  | authOk, mailService |
| `mailOnJest` | 1127 |  | rdzen 0 |  | loadSettings |
| `mailPelnyMs` | 6780 |  | rdzen 0 |  | mailOkresMinal, mailWyslij, mailService |
| `mailPelnyT` | 6780 |  | rdzen 0 |  | mailWczytaj, mailZapiszStan, mailOkresMinal, mailWyslij |
| `mailPostepMs` | 679 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailProbaMs` | 6769 |  | rdzen 0 |  | mailWznow, mailService |
| `mailStanOk` | 6782 |  | rdzen 0 |  | mailZapiszStan, setup |
| `mailStartMs` | 4969 |  | rdzen 0 |  | logFlashService, mailService |
| `mailStartPlan` | 4972 |  | rdzen 0 |  | logFlashService, mailService |
| `mailSzybB` | 6771 |  | rdzen 0 |  | mailSzacunek, mailWyslij |
| `mailTeraz` | 6767 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mailService, setup, loraCmdService |
| `mailWysylkaMs` | 679 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailZLory` | 6768 |  | rdzen 0 |  | mailService, setup, loraCmdService |
| `mbBledy` | 6556 |  | rdzen 0 |  | modbusService |
| `mbDef` | 6555 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService |
| `mbMs` | 6556 |  | rdzen 0 |  | mbSwiezy, modbusService, termService |
| `mbVal` | 6556 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService, termService |
| `mbZgl` | 6556 |  | rdzen 0 |  | modbusService |
| `mdnsDodMs` | 6478 |  | rdzen 0 |  | mdnsKrok |
| `mdnsNet` | 6477 |  | rdzen 0 |  | mdnsKrok, mdnsService |
| `mqAck` | 6076 |  | rdzen 0 |  | mqAckKrok |
| `mqAckN` | 6076 |  | rdzen 0 |  | mqPolacz, mqAckKrok |
| `mqAckOd` | 6076 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqAckKrok, mqttService |
| `mqBlad` | 6075 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqAckKrok, mqttService, mqttTxt, stanTxt |
| `mqCl` | 6072 |  | rdzen 0 |  | mqWyslij, mqRozlacz, mqPolacz, mqAckKrok, mqttService |
| `mqHost` | 6075 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqAckKrok, mqttService, mqttTxt |
| `mqOdbMs` | 6073 |  | rdzen 0 |  | mqAckKrok, mqttService |
| `mqOdstep` | 6073 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqPingMs` | 6073 |  | rdzen 0 |  | mqAckKrok, mqttService |
| `mqPlain` | 6072 |  | rdzen 0 |  | mqPolacz |
| `mqPol` | 6073 |  | rdzen 0 |  | mqRozlacz, mqAckKrok, mqttService, mqttTxt, tcpOfiary, stanTxt, gniazdaStale |
| `mqPomin` | 6074 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqPort` | 6075 |  | rdzen 0 |  | mqPolacz, mqAckKrok, mqttService |
| `mqProbaMs` | 6073 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqRoot` | 6075 |  | rdzen 0 |  | mqPolacz, mqAckKrok |
| `mqRx` | 6074 |  | rdzen 0 |  | mqttService |
| `mqRxN` | 6074 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqTematy` | 6075 |  | rdzen 0 |  | mqAckKrok |
| `mqTls` | 6072 |  | rdzen 0 |  | mqPolacz |
| `mqUzSeq` | 6073 |  | rdzen 0 |  | mqttService |
| `mqWDol` | 569 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqOdebrany, mqttTxt |
| `mqWGore` | 569 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqttService, mqttTxt |
| `naprC1` | 822 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | core1Check, naprawaService |
| `naprLoraMs` | 9378 |  | rdzen 0 |  | naprZrobilbym, dostOdrzuc, naprawaService |
| `naprMail` | 830 |  | rdzen 0 |  | mailService, naprTrwaService |
| `naprOstZrob` | 9376 |  | rdzen 0 |  | naprZrobilbym, stanTxt |
| `naprOstZrobMs` | 9376 |  | rdzen 0 |  | naprZrobilbym, stanTxt |
| `naprPrzerw` | 9624 |  | rdzen 0 |  | ciszaService, stanTxt |
| `naprSam` | 9624 |  | rdzen 0 |  | naprOcenaService, stanTxt |
| `naprTrwal` | 9624 |  | rdzen 0 |  | naprOcenaService, stanTxt |
| `netBrak` | 6004 |  | rdzen 0 |  | netDostep, netProblem, internetService, netTxt, stanTxt |
| `netBrakOd` | 6004 |  | rdzen 0 |  | netProblem, internetService, netTxt, stanTxt |
| `netKrok` | 6004 |  | rdzen 0 |  | netProblem, internetService |
| `netNastMs` | 6004 |  | rdzen 0 |  | netProblem, internetService |
| `netOstTestMs` | 6004 |  | rdzen 0 |  | netTestTeraz, netProblem |
| `netTestOpis` | 6005 |  | rdzen 0 |  | netTestTeraz, netProblem, internetService, httpOpen |
| `nOc` | 9624 |  | rdzen 0 |  | naprOcenaStart, naprOcenaService |
| `nOstWgrMs` | 9430 |  | rdzen 0 |  | naprLimit, naprZrobilbym, naprOdblokuj |
| `nRstI` | 9431 |  | rdzen 0 |  | naprZrobilbym |
| `nRstMs` | 9431 |  | rdzen 0 |  | naprZrobilbym |
| `nSt` | 9429 |  | rdzen 0 |  | nStZapisz, nStWczytaj, naprLimit, naprStanTxt, nOcZapisz, naprOcenaService, naprZrobilbym, ciszaService … (+4) |
| `nStWcz` | 9429 |  | rdzen 0 |  | nStWczytaj, ciszaService |
| `nTr` | 9439 |  | rdzen 0 |  | naprStanTxt, nTrStart, naprOcenaService, naprZrobilbym, naprTrwaService, naprUzbrService, stanTxt, naprOdliczTxt |
| `nTrKoniecMs` | 9439 |  | rdzen 0 |  | naprZrobilbym, naprTrwaService |
| `ofCichy` | 5279 |  | rdzen 0 |  | ofiaraPodsumuj, ofiaraOddala, ruchService |
| `ofCisza` | 5279 |  | rdzen 0 |  | ofiaraPodsumuj, ofiaraOddala |
| `ofCzekaDo` | 5279 |  | rdzen 0 |  | ofiaraOddala, tcpOfiaraMozeWrocic |
| `ofOkno` | 5279 |  | rdzen 0 |  | ofiaraPodsumuj, ofiaraOddala |
| `ofSeria` | 5279 |  | rdzen 0 |  | ofiaraPodsumuj, ofiaraOddala |
| `ofZerw` | 5274 |  | rdzen 0 |  | ofiaraZerwana, ofiaryGodz |
| `ofZerwI` | 5274 |  | rdzen 0 |  | ofiaraZerwana |
| `pendingFlashAt` | 412 |  | rdzen 0 |  | pmFwOp, loraCmdService, netUpdate, netService |
| `pewnyCo` | 411 |  | rdzen 0 |  | loraCmdService, netService |
| `PICO_VER` | 654 |  | rdzen 0 |  | handleRoot, setup |
| `picoRebootAt` | 661 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, handleSettingsPost, setup, pmFwOp, pmBusy, loop, loraCmdService, netUpdate |
| `picoRebootFw` | 662 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, pmFwOp, netUpdate |
| `picoUpdBoot` | 1128 |  | rdzen 0 |  | setup, usbBootFixService |
| `pkgMode` | 540 |  | rdzen 0 |  | handleStatus, loadPkgMode, stanTxt |
| `pklSwiezy` | 2921 |  | rdzen 0 |  | pakietLista, setup |
| `plDev` | 2791 |  | rdzen 0 |  | plytkaWczytaj, plytkaZapisz, plytkaService, wezelZapomnij |
| `pmBtnUsed` | 609 |  | rdzen 0 |  | checkBootselReset, pmBootselOff |
| `pmByPin` | 615 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmByTimer` | 615 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmCycle` | 616 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmGoSleep, pmService |
| `pmDeadline` | 607 |  | rdzen 0 |  | setup, pmBootselOff, pmService, pmExtend, pmStatus, loraCmdService |
| `pmDiagRst` | 617 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagScr` | 617 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagWhy` | 617 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmPlanSec` | 616 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `pmSleepAt` | 608 |  | rdzen 0 |  | setup, pmBootselOff, pmService, loraCmdService |
| `pmSleptMs` | 616 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `pobrNr` | 4966 |  | rdzen 0 |  | pobrZakres, handleDownloadFlashZip, handleDownloadFlashGz, mailWczytaj, mailZapiszStan, wezelZapomnij |
| `pobrPrzerw` | 4967 |  | rdzen 0 |  | pobrWyslij, handleDownloadFlashZip, handleDownloadFlashGz |
| `podpisPowod` | 3648 |  | rdzen 0 |  | podpisOk, tokenOk, authOk |
| `porDoba` | 826 |  | rdzen 0 |  | porService, stanTxt |
| `porGotowe` | 826 |  | rdzen 0 |  | porService, naprawaService, stanTxt |
| `porNowy` | 826 |  | rdzen 0 |  | setup, porService, naprawaService |
| `ruchAck` | 6238 |  | rdzen 0 |  | ruchService |
| `ruchAckN` | 6238 |  | rdzen 0 |  | ruchService |
| `ruchAckOd` | 6238 |  | rdzen 0 |  | ruchRozlacz, ruchService |
| `ruchBlad` | 6236 |  | rdzen 0 |  | ruchRozlacz, ruchService, ruchTxt |
| `ruchCl` | 6236 |  | rdzen 0 |  | ruchPisz, ruchRozlacz, ruchService |
| `ruchFPom` | 6333 |  | rdzen 0 |  | ruchLinia, ruchService |
| `ruchFProb` | 6333 |  | rdzen 0 |  | ruchLinia, ruchService |
| `ruchHN` | 6269 |  | rdzen 0 |  | ruchPodpis |
| `ruchHWstrz` | 6269 |  | rdzen 0 |  | ruchPodpis, ruchService |
| `ruchHZgl` | 6269 |  | rdzen 0 |  | ruchHZglos, ruchPodpis |
| `ruchLinie` | 6242 |  | rdzen 0 |  | ruchLinia, ruchService, ruchTxt |
| `ruchNr` | 6248 |  | rdzen 0 |  | ruchNumer, ruchService |
| `ruchOdstep` | 6242 |  | rdzen 0 |  | ruchService |
| `ruchPingMs` | 6242 |  | rdzen 0 |  | ruchService |
| `ruchPol` | 6236 |  | rdzen 0 |  | tcpOfiary, ruchRozlacz, ruchService, ruchTxt, gniazdaStale |
| `ruchPos` | 6242 |  | rdzen 0 |  | ruchCzytaj, ruchService |
| `ruchProbaMs` | 6242 |  | rdzen 0 |  | ruchService |
| `ruchQutr` | 776 |  | rdzen 0 |  | ruchService |
| `ruchResz` | 6333 |  | rdzen 0 |  | ruchLinia |
| `ruchRozl` | 6248 |  | rdzen 0 |  | ruchRozlacz, ruchService |
| `ruchSes` | 6248 |  | rdzen 0 |  | ruchSesjaStart, ruchNumer, ruchService |
| `ruchSkok` | 6241 |  | rdzen 0 |  | ruchCzytaj, ruchService |
| `ruchStatMs` | 6242 |  | rdzen 0 |  | ruchService |
| `ruchTemat` | 6236 |  | rdzen 0 |  | ruchLinia, ruchService |
| `ruchU` | 6237 |  | rdzen 0 |  | ruchPub, ruchRozlacz |
| `ruchUDl` | 6237 |  | rdzen 0 |  | ruchPub, ruchTxt |
| `ruchUDnsMs` | 6237 |  | rdzen 0 |  | ruchService |
| `ruchUIp` | 6237 |  | rdzen 0 |  | ruchPub, ruchService |
| `ruchUPort` | 6237 |  | rdzen 0 |  | ruchPub, ruchRozlacz, ruchService |
| `ruchUtrac` | 6242 |  | rdzen 0 |  | ruchCzytaj, ruchService, ruchTxt |
| `ruchUWys` | 6237 |  | rdzen 0 |  | ruchPub, ruchTxt |
| `ruchWyl` | 6240 |  | rdzen 0 |  | ruchService |
| `ruchZabl` | 6242 |  | rdzen 0 |  | ruchLinia, ruchService |
| `ruchZal` | 6240 |  | rdzen 0 |  | ruchService |
| `ruchZalDo` | 6240 |  | rdzen 0 |  | ruchService |
| `ruchZmiana` | 812 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleSettingsPost, ruchService |
| `rxCisza` | 10019 |  | rdzen 0 |  | rxService |
| `rxGI` | 10019 |  | rdzen 0 |  | rxService |
| `rxGMs` | 10019 |  | rdzen 0 |  | rxService |
| `rxGN` | 10019 |  | rdzen 0 |  | rxService |
| `rxGodz` | 10019 |  | rdzen 0 |  | rxService |
| `rxPoprz` | 10019 |  | rdzen 0 |  | rxService |
| `rxZgl` | 10019 |  | rdzen 0 |  | rxService |
| `rytm` | 9781 |  | rdzen 0 |  | rytmNadanie |
| `rytmRstMs` | 9781 |  | rdzen 0 |  | rytmNadanie |
| `server` | 701 |  | rdzen 0 |  | c0Strona, sendGz, handleRoot, handleStatus, handleLog, handlePicoLog, handleDownloadPico, handleDownload … (+34) |
| `sesje` | 3516 |  | rdzen 0 |  | sesjeKasuj, sesjeZapiszRestart, sesjePrzywroc, licOk, podpisOk, sesjaZCiastka, tokenOk, fwPortPodpis … (+1) |
| `slBootPoz` | 5225 |  | rdzen 0 |  | syslogService, logFlashService |
| `slCfg` | 5325 |  | rdzen 0 |  | syslogService |
| `slDnsMs` | 5325 |  | rdzen 0 |  | syslogService |
| `slIp` | 5325 |  | rdzen 0 |  | syslogService |
| `slPort` | 5325 |  | rdzen 0 |  | syslogService |
| `slPoz` | 5325 |  | rdzen 0 |  | syslogService |
| `slU` | 5325 |  | rdzen 0 |  | syslogService |
| `staActive` | 418 |  | rdzen 0 |  | handleStatus, ipDozwolone, netTestTeraz, mqttService, ruchService, mdnsService, mailStraz, mailWyslij … (+11) |
| `staFails` | 214 |  | rdzen 0 |  | startWifi, wifiService, loraCmdService |
| `strazKopia` | 905 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, hfPokaz, strazIrqNazwa |
| `strazKopiaOk` | 905 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, strazIrqNazwa |
| `sumChunks` | 3503 |  | rdzen 0 |  | fwKawalekZapisz, fwKawalekOdp |
| `sumRxMs` | 3503 |  | rdzen 0 |  | fwKawalekZapisz, fwKawalekOdp |
| `sumWrMs` | 3503 |  | rdzen 0 |  | fwKawalekZapisz, fwKawalekOdp |
| `swNowa` | 757 |  | rdzen 0 |  | werService, swService |
| `swPonCo` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia |
| `swPonCzeka` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia, swService |
| `swPonGen` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia |
| `swPonIle` | 10765 |  | rdzen 0 |  | swPonowienia, swService |
| `swPonKt` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia |
| `swPonMs` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia |
| `swPonOp` | 10765 |  | rdzen 0 |  | swZlec, swPonowienia |
| `swRatMs` | 10761 |  | rdzen 0 |  | swService, naprOdliczTxt |
| `swStan` | 757 |  | rdzen 0 |  | swService, stanTxt |
| `swStara` | 757 |  | rdzen 0 |  | werService, swService |
| `swWynik` | 10762 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | swZlec, swPonowienia, loop |
| `swZmMs` | 757 |  | rdzen 0 |  | werService, swService |
| `telIntMin` | 771 |  | rdzen 0 |  | kopiaAnaliza, kpReakcja |
| `termOdczytOk` | 6716 |  | rdzen 0 |  | termTxt, termService |
| `termStan` | 6716 |  | rdzen 0 |  | termTxt, termService |
| `termT` | 6716 |  | rdzen 0 |  | termTxt, termService |
| `termZmMs` | 6716 |  | rdzen 0 |  | termService |
| `updReq` | 411 |  | rdzen 0 |  | loraCmdService, netService |
| `upFile` | 3502 |  | rdzen 0 |  | handleFwBegin, fwKawalekZapisz, fwKawalekOdp, handleFwEnd, loop |
| `upIp` | 522 |  | rdzen 0 |  | handleFwBegin, handleFwChunkDone, fwPortKlient, handleFwEnd, loop |
| `upLastMs` | 526 |  | rdzen 0 |  | needAuth, handleFwBegin, fwKawalekZapisz, ethStraz, loop |
| `upNext` | 527 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, fwKawalekZapisz, fwKawalekOdp, handleFwEnd |
| `upTotal` | 527 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, fwKawalekOdp, handleFwEnd |
| `upTotalCrc` | 527 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `upTresc` | 524 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `ustPrzeniesione` | 4220 |  | rdzen 0 |  | setup |
| `vsysLast` | 3321 |  | rdzen 0 |  | vsysTxt, vsysService, stanTxt |
| `vsysLastMs` | 3322 |  | rdzen 0 |  | vsysService, handleSettingsPost |
| `vsysMin` | 3321 |  | rdzen 0 |  | vsysService, stanTxt |
| `vsysStart` | 3321 |  | rdzen 0 |  | vsysService |
| `vsysWarnMs` | 3322 |  | rdzen 0 |  | vsysService |
| `wezelOkJest` | 1126 |  | rdzen 0 |  | loadSettings |
| `wifiReq` | 212 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | wifiService, ethZapasService, setup, loraCmdService |
| `wifiState` | 211 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleStatus, ipDozwolone, ledService, mdnsService, wifiService, ethZapasService, setup, stanTxt … (+5) |
| `wifiZapas` | 316 |  | rdzen 0 |  | ethZapasService, setup, stanTxt |
| `wzNowy` | 737 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | logFlashService, wzService |
| `wzS` | 737 |  | rdzen 0 |  | wzAnaliza, wzService |
| `wzSpadekMs` | 755 |  | rdzen 0 |  | wzService, awService |
| `wzWcz` | 9933 |  | rdzen 0 |  | wzWczytaj |
| `xfAwaryjnie` | 670 |  | rdzen 0 |  | xfTestReczny, xfTxt, setup |
| `xfFb` | 5593 |  | rdzen 0 |  | xfTestRW |
| `xfId` | 556 |  | rdzen 0 |  | xfCzytajId, xfIdOk, xfWykryj |
| `xfLa` | 5593 |  | rdzen 0 |  | xfMontuj |
| `xfLc` | 5592 |  | rdzen 0 |  | xfMontuj, xfFormatuj |
| `xfLfs` | 5592 |  | rdzen 0 |  | xfWykryj, xfMontuj, xfFormatuj, xfTestRW, xfUruchom, xfCzysc, xfUstaw, xfUzService |
| `xfLfsOn` | 5591 |  | rdzen 0 |  | xfWykryj, xfFormatuj, xfOtworzPlik, xfUruchom, xfCzysc, xfUstaw |
| `xfMtx` | 5534 |  | rdzen 0 |  | c1Blokada |
| `xfNazwa` | 556 |  | rdzen 0 |  | handleFwBegin, handleFwEnd, xfWykryj, xfUruchom, xfTxt |
| `xfOff` | 5528 |  | rdzen 0 |  | xfPioStop, xfPioStart, xfXfer |
| `xfOk` | 556 |  | rdzen 0 |  | handleSettingsPost, xfWykryj, xfUruchom, xfUstaw, xfTestReczny, xfTxt |
| `xfPb` | 5593 |  | rdzen 0 |  | xfMontuj |
| `xfPio` | 5528 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfRb` | 5593 |  | rdzen 0 |  | xfMontuj |
| `xfRozm` | 556 |  | rdzen 0 |  | handleFwBegin, xfWykryj, xfMontuj, xfUruchom, xfCzysc, xfUzService, xfTxt, stanTxt … (+1) |
| `xfSm` | 5528 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfUz` | 5972 |  | rdzen 0 |  | xfUzService, xfTxt, stanTxt |
| `xfUzMs` | 5972 |  | rdzen 0 |  | xfUzService, xfTxt, stanTxt |
| `zasBlok` | 9337 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasBlokMin` | 9337 |  | rdzen 0 |  | zasobyTxt, stanTxt, zasobyService |
| `zasIle` | 9349 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, stanTxt, zasOstrzez |
| `zasNp` | 9332 |  | rdzen 0 |  | zasobyService |
| `zasOstrz` | 9333 |  | rdzen 0 |  | zasOstrzez |
| `zasProbki` | 9332 |  | rdzen 0 |  | zasobyService |
| `zasRam10` | 9331 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasRek` | 9330 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, zasobyService |
| `zipOff` | 6959 |  | rdzen 0 |  | zipU16, zipU32, mailZip |
| `ackErr` | 542 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `ackId` | 541 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `apiConfigDone` | 587 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, kopiaService1, apiProbe |
| `apiFrames` | 588 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, sendConfig, apiProbe |
| `apiMode` | 549 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiSendText, apiStalaService, logApiService, cfgFail, sondaCisza, apiConnect, awPinWyslij, kopiaPrzywrocC1 … (+8) |
| `apiStalaProba` | 2087 |  | rdzen 1 |  | apiStalaService, loop1 |
| `awBanerMs` | 749 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | kopiaService1, heltecText |
| `awLanStart` | 749 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | awTik |
| `brDrop` | 363 |  | rdzen 1 |  | brDoWezla |
| `brHdr` | 363 |  | rdzen 1 |  | brDoWezla |
| `brRest` | 363 |  | rdzen 1 |  | brDoWezla |
| `chPskLen` | 562 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, chSecure |
| `espZlyUklad` | 1434 |  | rdzen 1 |  | espUkladS3, espEnterAndSync, bootloaderTest, flashPackage |
| `etapProba` | 645 |  | rdzen 1 |  | flashPackage, loop1 |
| `flBezSync` | 1545 |  | rdzen 1 |  | flashFail, flashPackage |
| `flRuszony` | 1546 |  | rdzen 1 |  | flashFail, flashPackage |
| `flWBoot` | 1544 |  | rdzen 1 |  | flashFail, flashPackage |
| `kopiaBladMs` | 10082 |  | rdzen 1 |  | kopiaService1 |
| `kopiaZb` | 1626 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, kopiaService1 |
| `loraQPrzedFlash` | 400 |  | rdzen 1 |  | apiSendText, loraQService, loop1 |
| `mountLines` | 794 |  | rdzen 1 |  | tuh_mount_cb, sondaDtr |
| `naprBootBrak` | 820 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `naprRadioT` | 824 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `nextAt` | 1032 |  | rdzen 1 |  | startSeq, runSeq |
| `nodeBootSeen` | 590 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | runSeqBlocking, apiWaitReboot, waitNodeBoot, rstPulse, heltecText |
| `nodeRstUsun` | 832 |  | rdzen 1 |  | loop1 |
| `progUsbIdx` | 1068 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb, tuh_cdc_umount_cb |
| `progUsbKrok` | 1068 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb |
| `progUsbMs` | 1069 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRom, progUsbDoRomI |
| `progUsbUzbr` | 1067 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRom |
| `progUsbWym` | 1067 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_cdc_mount_cb, progUsbDoRomI, espEnterAndSync |
| `progUsbWyn` | 1068 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | progUsbCb, tuh_cdc_mount_cb, progUsbDoRomI |
| `rstAwaria` | 809 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | rstPolicz |
| `rstCzekaMs` | 809 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText |
| `rstZasil` | 809 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | rstPolicz |
| `rxEsc` | 1290 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxFrame` | 1288 |  | rdzen 1 |  | espRecv |
| `rxIn` | 1290 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxLen` | 1289 |  | rdzen 1 |  | espParserReset, espRecv |
| `secKlucz` | 561 |  | rdzen 1 |  | apiFrame, logApiService |
| `secLen` | 561 |  | rdzen 1 |  | apiFrame, logApiService |
| `secManaged` | 561 |  | rdzen 1 |  | apiFrame, logApiService |
| `secRaw` | 561 |  | rdzen 1 |  | apiFrame, logApiService |
| `secStan` | 561 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiStalaService, logApiService |
| `sentAt` | 1032 |  | rdzen 1 |  | runSeq |
| `seqLen` | 1030 |  | rdzen 1 |  | startSeq, runSeq |
| `seqPos` | 1030 |  | rdzen 1 |  | startSeq, runSeq |
| `SerialHost` | 700 |  | rdzen 1 |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, sondaDtr, drainUsb, espRecv, setup1, readHeltec |
| `strazC1On` | 913 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | setup1, loop1 |
| `txtCh` | 217 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtFrom` | 217 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtId` | 217 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtMsgMs` | 12664 |  | rdzen 1 |  | parseCmdLine |
| `usbEntryMs` | 593 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText, usbStallService |
| `usbEvFlag` | 1061 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | dtrCb, tuh_mount_cb, tuh_umount_cb, tuh_cdc_mount_cb, tuh_cdc_umount_cb, loop1 |
| `USBHost` | 699 |  | rdzen 1 |  | usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, setup1, loop1 |
| `usbSpinMaska` | 1137 |  | rdzen 1 |  | usbSpinZwolnij, usbSpinKoniec |
| `usbSpinPrzed` | 1153 |  | rdzen 1 |  | usbSpinStart, usbSpinKoniec |
| `wlaczenieMs` | 813 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | rstPolicz, loop1 |
| `wnbOdRazu` | 590 |  | rdzen 1 |  | apiWaitReboot, waitNodeBoot |
| `wnbSzybko` | 2332 |  | rdzen 1 |  | waitNodeBoot, resetNodeFull |
| `xferBusy` | 1031 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | xferDone, startSeq, runSeq, tuh_cdc_umount_cb, setLinesBlocking, progUsbDoRomI, setup1, loop1 |
| `xfMtxOk` | 5534 | tak | poza funkcjami |  |  |
| `core1_separate_stack` | 8194 |  | biblioteka |  |  |

## Funkcje niewywoływane bezpośrednio

Wołane przez wskaźnik w sposób niewidoczny dla skryptu albo nieużywane (kandydaci do usunięcia - sprawdzić):

`__assert_func` (9068), `wyswEn` (12244)

Wołane z metod klas / static_assert / inicjalizatorów (poza drzewem): `logf`, `pkgKlucz`, `verEq`, `xfFormatuj`, `xfOtworzPlik`

Podmiany linkera (`--wrap` w platform.local.txt, wołane przez bibliotekę LittleFS): 24 funkcji `__wrap_lfs_*`
