# Drzewo wywołań – Pico2W flasher 1.00

Wygenerowane 2026-12-13 skryptem `zrob_drzewo.py` 1.1 z `%USERPROFILE%\Documents\Arduino\pico2w_flasher_meshtastic\pico2w_flasher_meshtastic.ino` (513 funkcji, 373 zmiennych globalnych). Widok do klikania: `drzewo.html`. Przybliżone: funkcje z lambd (np. obsługa strony w `server.on`) są liczone do funkcji, w której lambda leży; `(wyżej)` = rozwinięte wcześniej, `↺` = rekurencja, `…` = głębiej niż limit. W nawiasach `C0_…`/`CR_…` – ślad watchdoga ustawiany w tej funkcji.

### setup (linia 6978)

- **setup** `CR_IDLE`
  - stos0Maluj
  - strazSnapshot
  - xfMtxInit
  - pmEarlyBoot
    - pmScrGet
    - pmGetMs
    - pmScr
      - pmW
    - pmClr
  - logText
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
    - saveSettings
      - apS
      - zapiszBezp
      - fsP (wyżej)
      - logText (wyżej)
    - logf (wyżej)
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
          - nowStr (wyżej)
          - nlFiltr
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
      - nlInit
      - mailZapiszStan (wyżej)
      - nlNazwa
      - logf (wyżej)
      - logText (wyżej)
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
    - xfUruchom
      - xfMontuj
      - xfTestRW
      - xfZegarMHz (wyżej)
      - saveSettings (wyżej)
      - xfFormatuj
        - xfMontuj
      - nlPrzelacz (wyżej)
      - pkgUstalGdzie (wyżej)
      - logf (wyżej)
  - pkgUstalGdzie (wyżej)
  - pkgUsunWszedzie
    - pkgUstalGdzie (wyżej)
  - slot2Jest
  - slotyZamien
    - pklZmiana
    - pkgUstalGdzie (wyżej)
    - loadPkgMode (wyżej)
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
    - ethPredkosc
      - logf (wyżej)
      - ethPredTxt
      - logText (wyżej)
    - w51Przerwania
      - logf (wyżej)
    - queueLora (wyżej)
    - saveSettings (wyżej)
    - ethDzierzawaTxt
      - ethDhcp
        - ethUp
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
          - hmacSha256 (wyżej)
          - ctEq
          - hexStr
          - licOk
          - logf (wyżej)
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
    - lfsInfo
      - lfsZajety
    - lfsZajety
    - fsP (wyżej)
    - fwStateName
    - brTxt
      - upSek
      - timeFromNtp
    - downgradeOk
    - downgradeTxt
      - downgradeOk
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
    - netTxt
    - apTxt
      - apAktywne
        - netWifi
    - logiFlashTxt
      - nlWolneMail
        - nlWolneSzac (wyżej)
    - mailWl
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
    - nlNazwa
    - lzGunzip
      - lzGetBit
      - lzGetBits
        - lzGetBit
      - lzSym
        - lzGetBit
  - handleDownloadFlashGz
    - lfsZajety
    - flushLogToFlash (wyżej)
    - nlNazwa
  - handleDownloadFlashZip
    - lfsZajety
    - handleDownload (wyżej)
    - flushLogToFlash (wyżej)
    - nowStr (wyżej)
    - mailZip
      - zipCzas
        - timeFromNtp
      - nlNazwa
      - zipNazwa
      - zipU32
        - b64Dane
          - b64Flush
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
  - handleDownloadBoot
    - lfsZajety
  - handleDownloadScript
    - logText (wyżej)
  - handleSettingsGet
    - krtTxt
      - loraAdres
    - pmActive
    - xfTxt
    - mbUstTxt
    - ipTxt
    - brTxt (wyżej)
  - handleApWez
    - apZnajdz
    - macTxt
    - brTxtCzas
    - apPrzyp
    - macZ
    - apZapiszPrzyp
      - macTxt
      - saveSettings (wyżej)
    - logf (wyżej)
    - klientIp
    - brCzas
  - handleSettingsPost
    - hexBytes
    - hmacSha256 (wyżej)
    - pbkdf2 (wyżej)
    - hexStr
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
  - flushLogToFlash (wyżej)
  - myIp (wyżej)

### loop (linia 8346)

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
  - usbBootFixService
    - logText (wyżej)
    - usbDevicePresent
    - flushLogToFlash (wyżej)
    - plannedReboot
  - vsysService (wyżej)
  - core1Check
    - logf (wyżej)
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
    - logf (wyżej)
    - flushLogToFlash (wyżej)
    - crumb0
  - apWezService
    - apWczytajPrzyp
      - macZ
    - apAktywne (wyżej)
    - apSkan
      - apZnajdz
      - apPrzyp
      - logf (wyżej)
      - macTxt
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
    - logf (wyżej)
    - logText (wyżej)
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
    - downgradeTxt (wyżej)
    - downgradeUstaw (wyżej)
    - logText (wyżej)
    - pmNextSleep
    - pmSetFlag (wyżej)
    - statusLine
      - ethUp
      - myIp (wyżej)
      - netEth
      - ethTxt (wyżej)
      - brTxt (wyżej)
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
          - pkgKlucz
            - hexBytes …
            - hexStr …
            - saveSettings …
            - logText …
        - cfgpStop
        - shaInit
        - fsP (wyżej)
        - crc32Calc
        - shaUpd (wyżej)
        - cfgpKawalek
          - cfgpStrumien
            - hmacSha256 …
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
        - stos0Wolne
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
    - w51Przerwania (wyżej)
    - ethPhyLink
    - ethBeginT
      - ethPredkosc (wyżej)
      - w51Przerwania (wyżej)
      - logf (wyżej)
    - ethKonfig (wyżej)
    - logText (wyżej)
    - logf (wyżej)
    - ethDzierzawaTxt (wyżej)
    - timeFromNtp
  - ethStraz `C0_ETHSTRAZ, C0_SIEC`
    - logText (wyżej)
    - crumb0
    - ethArp
    - ethPing
    - logf (wyżej)
    - queueLora (wyżej)
    - ethDiag
      - logf (wyżej)
    - ethNaprawa
      - ethKonfig (wyżej)
      - ethBeginT (wyżej)
      - logText (wyżej)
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
    - logf (wyżej)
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
    - nlWolneMail (wyżej)
    - netDostep
    - queueLora (wyżej)
    - mailWyslij (wyżej)
    - logf (wyżej)
    - netProblem (wyżej)
  - mqttService
    - mqRozlacz
    - ethUp
    - netDostep
    - mqPolacz `C0_MQTT_CONNACK, C0_PRACA`
      - mqLaczBezpiecznie (wyżej) `C0_MQTT_DNS, C0_MQTT_TCP, C0_PRACA`
      - mqStr
      - mqWyslij
        - mqDl
      - crumb0
      - mqPreset
    - netProblem (wyżej)
    - mqOdebrany
      - mqWyslij (wyżej)
      - mqDodaj
    - mqStr
    - mqWyslij (wyżej)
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
  - flashCzeka (wyżej)
  - zdFlushPub (wyżej)

### setup1 (linia 8402)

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

### loop1 (linia 8554)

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
      - apiPump
        - petlaTik
        - readHeltec
          - apiFeed
            - heltecText …
            - apiFrame …
        - usbStallService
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
      - logf (wyżej)
      - usbDevicePresent
      - logText (wyżej)
      - restartUsbHost (wyżej) `CR_USB_DEINIT, CR_USB_INIT`
      - nodeAliveAfter
        - apiPump (wyżej)
        - apiProbe (wyżej)
      - resetNodeFull
        - logText (wyżej)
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
  - logf (wyżej)
  - usbDevicePresent
  - resetNodeFull (wyżej)
  - flashCzeka (wyżej)
  - wezelStartuje
  - logApiService
    - apiConnect `CR_API`
      - crumb
      - fwSet
        - logf (wyżej)
      - usbWriteAll
      - apiPump (wyżej)
    - usbWriteAll
    - apiPump (wyżej)
    - logText (wyżej)
    - pbVarint
    - pbSkip
      - pbVarint
    - putVar
    - put32
    - logf (wyżej)
  - apiStalaService
    - apiConnect (wyżej) `CR_API`
    - usbWriteAll
    - apiPump (wyżej)
    - logText (wyżej)
  - apiConnect (wyżej) `CR_API`
  - usbWriteAll
  - apiPump (wyżej)
  - queueLoraReport
    - queueLora (wyżej)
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
        - usbWriteAll
        - apiPump (wyżej)
        - apiWaitReboot `CR_REBOOTWAIT`
          - crumb
          - apiPump (wyżej)
          - usbWriteAll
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
      - runSeqBlocking (wyżej)
      - logText (wyżej)
      - usbWait
      - drainUsb
      - logf (wyżej)
      - espCmd
        - espSend
          - put32
          - usbWriteAll
        - espRecv
          - logf (wyżej)
      - espWylaczWatchdogi
        - espWriteReg
          - put32
          - espCmd (wyżej)
        - espReadReg
          - put32
          - espCmd (wyżej)
        - logText (wyżej)
    - espCmd (wyżej)
    - put32
    - timeoutPerMb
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
      - usbWriteAll
      - apiPump (wyżej)
      - logf (wyżej)
  - startSeq
    - logText (wyżej)
    - logf (wyżej)
  - bootloaderTest
    - logText (wyżej)
    - espEnterAndSync (wyżej)
    - espReadReg (wyżej)
    - logf (wyżej)
    - runSeqBlocking (wyżej)
  - rstPulse (wyżej)
  - runSeq
    - logText (wyżej)
  - readHeltec (wyżej)
  - usbStallService (wyżej)
  - brDoWezla
    - usbWriteAll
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
      - usbWriteAll
      - apiPump (wyżej)
    - logf (wyżej)
  - mqDolService
    - apiConnect (wyżej) `CR_API`
    - putVar
    - usbWriteAll
    - apiPump (wyżej)
  - nodeWatchService
    - apiProbe (wyżej)
    - logf (wyżej)
    - nodeRecover (wyżej)

## Ślady watchdoga – gdzie ustawiane

| Ślad | Funkcja (linia) |
| --- | --- |
| `C0_APWEZ` | loop (8346) |
| `C0_BRIDGE` | bridgeService (6498), loop (8346) |
| `C0_BR_WRITE` | bridgeService (6498) |
| `C0_ETHSTRAZ` | ethStraz (6867) |
| `C0_INNE` | loop (8346) |
| `C0_LOGFLASH` | loop (8346) |
| `C0_LORA` | loop (8346) |
| `C0_MAIL` | loop (8346) |
| `C0_MAIL_HTTP` | mailHttp (5873) |
| `C0_MODBUS` | loop (8346) |
| `C0_MQTT` | loop (8346) |
| `C0_MQTT_CONNACK` | mqPolacz (5472) |
| `C0_MQTT_DNS` | mqLaczBezpiecznie (5445) |
| `C0_MQTT_TCP` | mqLaczBezpiecznie (5445) |
| `C0_PLYTKA` | loop (8346) |
| `C0_POWMAN` | loop (8346) |
| `C0_PRACA` | loop (8346), mqLaczBezpiecznie (5445), mqPolacz (5472) |
| `C0_SIEC` | ethStraz (6867), loop (8346), netTestTeraz (5394) |
| `C0_STRONA` | loop (8346) |
| `C0_USBPOWROT` | loop (8346) |
| `C0_ZDARZ` | loop (8346) |
| `CR_API` | apiConnect (1597) |
| `CR_BOOTWAIT` | waitNodeBoot (1652) |
| `CR_BR_USB` | loop1 (8554) |
| `CR_CFG` | sendConfig (1795) |
| `CR_ETAP_FS` | flashPackage (2290) |
| `CR_FLASH` | flashPackage (2290) |
| `CR_IDLE` | loop1 (8554), setup (6978), setup1 (8402) |
| `CR_REBOOTWAIT` | apiWaitReboot (1618) |
| `CR_USB_DEINIT` | restartUsbHost (811) |
| `CR_USB_INIT` | restartUsbHost (811), setup1 (8402) |
| `CR_USB_READ` | loop1 (8554) |
| `CR_USB_STALL` | loop1 (8554) |
| `CR_USB_TASK` | loop1 (8554) |

## Zmienne globalne wg rdzeni

Rdzeń 0 = sieć (setup/loop), rdzeń 1 = USB (setup1/loop1, callbacki TinyUSB), przerwanie = strażnik. Stałe (`const`/`constexpr`) pominięte. Zmienna lokalna o tej samej nazwie da fałszywe trafienie.

wspolna: 136 · przerwanie: 4 · rdzen 0: 181 · rdzen 1: 50 · nieuzywana: 2

**Do sprawdzenia** (to nie wykryte błędy, tylko miejsca do przejrzenia: wspólna zmienna bez `volatile` i bez muteksu bywa poprawna, np. zapisywana tylko przed startem drugiego rdzenia): `bootBuf`, `brSt`, `c1FwOst`, `cfg`, `cmdBuf`, `etapStartCzas`, `etapStartTryb`, `flogSaved`, `fwMsg`, `mailNr`, `MalyFS`, `malyOk`, `mbTx`, `nlBytes`, `nlDelta`, `nlFirst`, `nlFs`, `nlGzSesja`, `nlKalGen`, `nlKalMs`, `nlKalOk`, `nlKalWolne`, `nlNext`, `nlRawSesja`, `nodeDev`, `nodeEnv`, `nodeFw`, `nodeLong`, `nodeShort`, `opKto`, `opTime`, `petla`, `pklGen`, `plEnv`, `plHwZ`, `plogSaved`, `plogTotal`, `plZgoda`, `pmApiAgoBoot`, `pmOn`, `pmWoke`, `ramMinWolne`, `XfFS`, `xfStan`, `zdBlad`, `zdOdMaila`

| Zmienna | Linia | volatile | Klasa | Uwagi | Funkcje |
| --- | --- | --- | --- | --- | --- |
| `apiNodeNum` | 405 | tak | wspolna |  | apiFrame, logApiService, apiConnect, apiWaitReboot, sendConfig, bootReportService, mqPolacz, apiProbe |
| `bootBuf` | 584 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | bootAppend, logFlashService, heltecText |
| `bootLen` | 584 | tak | wspolna |  | bootAppend, logFlashService, heltecText |
| `bootMesh` | 588 | tak | wspolna |  | logFlashService, heltecText |
| `bootReportWanted` | 268 | tak | wspolna |  | bootReportService, setup |
| `bootRom` | 587 | tak | wspolna |  | logFlashService, heltecText |
| `bootStan` | 585 | tak | wspolna |  | flashCzeka, bootAppend, handleStatus, logFlashService, handleDownloadBoot, heltecText |
| `bootStartMs` | 586 | tak | wspolna |  | flashCzeka, apiStalaService, logApiService, logFlashService, heltecText |
| `brActive` | 220 | tak | wspolna |  | tuh_cdc_umount_cb, apiStalaService, logApiService, apiConnect, configFromPackage, flashPackage, flushLogToFlashImpl, mqttService … (+14) |
| `brDown` | 219 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, readHeltec |
| `brKoniecApi` | 221 | tak | wspolna |  | apiStalaService, brRozlacz, loop1 |
| `brLost` | 223 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brMqPom` | 226 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brPelny` | 226 | tak | wspolna |  | brRozlacz, bridgeService, readHeltec |
| `brRamekUp` | 226 | tak | wspolna |  | brDoWezla, brRozlacz, bridgeService |
| `brRebootMs` | 228 | tak | wspolna |  | bridgeService, loop1, heltecText |
| `brSt` | 225 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | brDoWezla, bridgeService, loop1 |
| `brUp` | 219 |  | wspolna | kolejka miedzy rdzeniami (Ring) | bridgeService, loop1 |
| `brWezRst` | 227 | tak | wspolna |  | tuh_cdc_umount_cb, checkBootselReset, bridgeService, heltecText |
| `c1FwOst` | 4196 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1FwReq` | 4196 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1OkReq` | 4196 | tak | wspolna |  | cfgZRdzenia1, cfgZRdzenia1Usluga |
| `c1Restart` | 369 | tak | wspolna |  | core1Check, setup1 |
| `c1StartMs` | 370 | tak | wspolna |  | restartUsbHost, usbPowrotService, setup1, loop1 |
| `cfg` | 110 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, noteNodeInfo, chSecure, apiSendText, apiStalaService, logApiService, pkgKlucz, cfgpOdszyfruj … (+107) |
| `chDown` | 421 | tak | wspolna |  | apiFrame, mqPolacz |
| `chNazwa` | 421 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqPolacz |
| `cmdBuf` | 265 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | loraCmd, loraCmdService |
| `cmdFrom` | 265 | tak | wspolna |  | loraCmd, loraCmdService |
| `cmdPending` | 265 | tak | wspolna |  | loraCmd, loraCmdService |
| `core1Beat` | 366 | tak | wspolna |  | c1Cichy, usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, pkgCrcPlik, setup … (+4) |
| `core1Parked` | 465 | tak | wspolna |  | pmGoSleep, pmCore1Park, core1Check |
| `dlKrokiTrwa` | 593 | tak | wspolna |  | flashCzeka, zasobyService, dlKroki |
| `etapPkgOk` | 500 | tak | wspolna |  | setup, loop1 |
| `etapStart` | 500 | tak | wspolna |  | setup, loop1 |
| `etapStartCzas` | 500 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `etapStartProba` | 500 | tak | wspolna |  | setup, loop1 |
| `etapStartTryb` | 500 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, loop1 |
| `flBezCfg` | 364 | tak | wspolna |  | etapZapisz, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flogLastMs` | 4637 |  | wspolna | wspolna bez volatile - pod muteksem | flushLogToFlashImpl, logFlashService |
| `flogSaved` | 4637 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logFlashService, brRozlacz |
| `flTylkoApp` | 363 | tak | wspolna |  | etapZapisz, noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flTylkoOta` | 362 | tak | wspolna |  | noteNodeInfo, pakietAkcjaK, flashPackage, handleFwFlash, loop1, netService |
| `flushMtx` | 4776 |  | wspolna |  | flushLogToFlash |
| `fsReady` | 472 | tak | wspolna |  | plytkaService, handleDownloadPico, nlPrzelacz, flushLogToFlashImpl, zdFlushPub, logFlashService, handleDownloadFlash, handleDownloadFlashZip … (+7) |
| `fwMsg` | 377 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fwSet, configFromPackage, pakietUsun, pakietAkcjaK, flashPackage, handleStatus, handleFwBegin, handleFwEnd … (+6) |
| `fwPct` | 376 | tak | wspolna |  | fwSet, flashFail, cfgFail, apiConnect, sendConfig, pakietUsun, pakietAkcjaK, flashPackage … (+8) |
| `fwState` | 375 | tak | wspolna |  | flashFail, lfsZajety, apiSendText, apiStalaService, logApiService, cfgFail, apiConnect, loraQService … (+42) |
| `heltecMounted` | 575 | tak | wspolna |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, apiStalaService, logApiService, bootReportService, pakietAkcjaK, flashPackage … (+14) |
| `lastApiUse` | 449 | tak | wspolna |  | apiAgoSec, apiConnect, brRozlacz, apiProbe, nodeWatchService, loop1 |
| `lcIdx` | 332 | tak | wspolna |  | queueLora, loraCmdService |
| `logBuf` | 572 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, mailRam |
| `logHead` | 573 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, mailRam |
| `logMtx` | 578 |  | wspolna |  | logLock, logAppend, logText, logSince, picoLogSnapshot, handleDownload, zdFlush, flushLogToFlashImpl … (+5) |
| `logNodeNum` | 444 | tak | wspolna |  | runSeqBlocking, apiFrame, apiWaitReboot, waitNodeBoot, sendConfig, handleInfo, krtTxt, loraAdres … (+3) |
| `logTotal` | 580 | tak | wspolna |  | logAppend, logSince, handleDownload, flushLogToFlashImpl, logFlashService, mailRam, brRozlacz |
| `logWrapped` | 574 |  | wspolna | wspolna bez volatile - pod muteksem | logAppend, logSince, handleDownload, flushLogToFlashImpl, mailRam |
| `loraPreset` | 422 | tak | wspolna |  | apiFrame, mqPolacz |
| `loraQ` | 261 |  | wspolna | wspolna bez volatile - pod muteksem | queueLora, loraQService, loop1 |
| `loraQMtx` | 263 |  | wspolna |  | queueLora, loraQService, handleSettingsPost, c1Blokada, loop1, loraCmdService |
| `loraQn` | 261 | tak | wspolna |  | queueLora, loraQService, pmService, loop1, netService |
| `loraUsePreset` | 422 | tak | wspolna |  | apiFrame, mqPolacz |
| `mailNr` | 4633 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlUsunNajstarszy, nlPrzelacz, mailWczytaj, mailZapiszStan, nlUsunWszystkie, mailWyslij, wezelZapomnij, mailNiewyslane … (+2) |
| `MalyFS` | 55 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, ustawUsun, setup |
| `malyOk` | 56 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | fsP, handleStatus, handleFwBegin, handleFwChunkDone, handleInfo, loadSettings, saveSettings, zdFlush … (+2) |
| `mbTx` | 5593 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | mbTelemetria, mbTxService |
| `mqDn` | 423 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqDnN` | 423 |  | wspolna | wspolna bez volatile - pod muteksem | mqOdebrany, mqDolService |
| `mqMtx` | 425 |  | wspolna |  | apiFrame, mqOdebrany, mqPolacz, mqttService, mqDolService, c1Blokada |
| `mqUp` | 423 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUpN` | 423 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqUtrac` | 424 | tak | wspolna |  | mqDodaj, mqttTxt, mqDolService |
| `mqWez` | 420 |  | wspolna | wspolna bez volatile - pod muteksem | apiFrame, mqttService |
| `mqWezSeq` | 420 | tak | wspolna |  | apiFrame, mqttService |
| `nlBytes` | 4631 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRozmiar, nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, logiFlashTxt, miejsceNaPakiet … (+4) |
| `nlDelta` | 4656 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlUsunNajstarszy, flushLogToFlashImpl |
| `nlFirst` | 4631 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, handleDownloadFlash, handleDownloadFlashZip, handleDownloadFlashGz … (+8) |
| `nlFs` | 4624 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlRezerwa, nlInit, nlWolne, nlUsunNajstarszy, nlPrzelacz, logZwolnij, flushLogToFlashImpl, handleDownloadFlash … (+10) |
| `nlGzSesja` | 4636 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nlKalGen` | 4656 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalMs` | 4656 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, netService |
| `nlKalOk` | 4656 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac, nlPrzelacz, xfUzService, netService |
| `nlKalWolne` | 4656 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlKalibruj, nlWolneSzac |
| `nlNext` | 4631 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | nlInit, nlPrzelacz, logZwolnij, flushLogToFlashImpl, handleDownloadFlash, handleDownloadFlashZip, handleDownloadFlashGz, mailWczytaj … (+7) |
| `nlRawSesja` | 4636 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | flushLogToFlashImpl, logiFlashTxt |
| `nodeDev` | 414 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaService, wezelZapomnij |
| `nodeEnv` | 414 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, plytkaTxt, plytkaService, plytkaOk, flashPackage, handleStatus, wezelZapomnij |
| `nodeFw` | 266 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, loraQService, pakietAkcjaK, flashPackage, handleInfo, mailWyslij, wezelZapomnij, netDownload |
| `nodeHw` | 413 | tak | wspolna |  | apiFrame, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij |
| `nodeLines` | 577 | tak | wspolna |  | wezelOkService, usbPowrotService, loop1, heltecText |
| `nodeLong` | 266 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo, mailWyslij |
| `nodeShort` | 266 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiFrame, bootReportService, handleInfo |
| `nodeTemp` | 406 | tak | wspolna |  | termService, heltecText |
| `nodeTempMs` | 406 | tak | wspolna |  | termService, heltecText |
| `nodeTimeOk` | 660 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodMs` | 661 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `nodeTodSec` | 661 | tak | wspolna |  | nowStr, bootTimeStr, heltecText |
| `opKto` | 3476 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | opKtoUstaw, loop |
| `opTime` | 394 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | etapZapisz, opTimeStr, pakietAkcjaK, handleFwFlash, handleCfgSend, loop1, netService |
| `petla` | 7982 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt, zasobyService |
| `pkgNaXf` | 1335 | tak | wspolna |  | pkgFs, pkgUstalGdzie, lfsZajety, slotyZamien, pkgPrzedNowym, pakietLista, pakietAkcjaK, handleFwEnd … (+1) |
| `pkgWgranyFlag` | 365 | tak | wspolna |  | flashPackage, netService |
| `pklGen` | 1337 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pklZmiana, pakietLista, nlKalibruj, netService |
| `plEnv` | 2081 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaTxt, plytkaService, plytkaOk, handleStatus, wezelZapomnij |
| `plHwZ` | 2081 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaWczytaj, plytkaZapisz, plytkaService, plytkaOk, handleStatus, wezelZapomnij |
| `plogBuf` | 619 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush |
| `plogHead` | 620 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush |
| `plogSaved` | 622 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, loop |
| `plogTotal` | 622 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | logText, zdFlush, loop |
| `plogWrapped` | 621 |  | wspolna | wspolna bez volatile - pod muteksem | logText, picoLogSnapshot, zdFlush |
| `plZgoda` | 2082 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | plytkaZgoda, plytkaOk |
| `plZgodaMs` | 2082 | tak | wspolna |  | plytkaZgoda, plytkaOk |
| `pmApiAgoBoot` | 450 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | apiAgoSec, pmLoadState |
| `pmCheckDone` | 467 | tak | wspolna |  | pmService, loop1 |
| `pmCheckReq` | 467 | tak | wspolna |  | pmService, loop1 |
| `pmOn` | 459 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmActive, pmSetFlag, pmBootselOff, pmLoadState, pmService, pmExtend, pmStatus … (+4) |
| `pmPark` | 465 | tak | wspolna |  | pmGoSleep, loop1 |
| `pmWoke` | 468 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | setup, pmEarlyBoot, pmLoadState, pmService, usbBootFixService, usbPowrotService, loop1 |
| `ramMinWolne` | 7983 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | petlaTik, obciazenieTxt, zasobyTxt |
| `reqCmd` | 361 | tak | wspolna |  | pakietAkcjaK, handleFwFlash, handleCfgSend, checkBootselReset, setup, loop1, netService |
| `resetNodeAfterUpdate` | 269 | tak | wspolna |  | setup, loop1 |
| `rstWezlaMs` | 589 | tak | wspolna |  | flashCzeka, usbPowrotService, setup1, resetNodeFull, rstPulse |
| `setupKoniec` | 473 | tak | wspolna |  | usbPowrotService, loop, loop1 |
| `strazGotowe` | 648 | tak | wspolna |  | strazSnapshot, loop1 |
| `totalBytes` | 576 | tak | wspolna |  | handleStatus, handleFwBegin, nlWolne, fsWolne, miejsceNaPakiet, zasFlashWolne, zasobyTxt, readHeltec … (+1) |
| `upActive` | 380 | tak | wspolna |  | plytkaService, pakietUsun, pakietLista, pakietAkcjaK, pkgOstatniNa1, handleRoot, handleStatus, handleLog … (+21) |
| `usbHostReq` | 466 | tak | wspolna |  | usbBootFixService, usbPowrotService, loop1 |
| `usbRatunek` | 369 | tak | wspolna |  | core1Check, setup1, loop1 |
| `wezSetupMs` | 232 | tak | wspolna |  | wezelStartuje, bridgeService, heltecText |
| `wezStartMs` | 232 | tak | wspolna |  | wezelStartuje, bridgeService, usbPowrotService, heltecText |
| `XfFS` | 5290 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, fsP, pkgUsunWszedzie, slot2Jest, metaTxt, metaZapisz, metaUstawTresc … (+15) |
| `xfKarmDo` | 4658 | tak | wspolna |  | nlKalibruj, xfLRead |
| `xfStan` | 5031 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | pkgFs, pkgUstalGdzie, pkgUsunWszedzie, slot2Jest, metaTxt, slot2Usun, slotyZamien, pkgPrzedNowym … (+13) |
| `zasPauza` | 624 | tak | wspolna |  | apiConnect, handleDownload, handleDownloadFlash, handleDownloadFlashZip, handleDownloadFlashGz, mailWyslij, startWifi, wifiOff … (+4) |
| `zdBlad` | 623 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | handleStatus, zdFlush |
| `zdOdMaila` | 4745 |  | wspolna | SPRAWDZ: wspolna bez volatile i bez muteksu | zdFlush, mailService |
| `lwipCtx` | 64 | tak | przerwanie |  | ethDiag, ethStart, strazZapis, c1Blokada |
| `strazAlarm` | 7663 | tak | przerwanie |  | strazZapis, strazStart |
| `strazAlarm1` | 647 | tak | przerwanie |  | strazZapis, strazStart1 |
| `strazRam` | 644 | tak | przerwanie |  | setup, strazZapis, strazSnapshot, strazPokaz, hfZapis, lw1Raport |
| `alarmIle` | 3531 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `alarmOdMs` | 3531 |  | rdzen 0 |  | alarmDodaj, mailService |
| `alarmy` | 3531 |  | rdzen 0 |  | alarmDodaj, mailWyslij, mailService |
| `apF` | 8109 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apMqService, apTxt, handleApWez |
| `apFn` | 8109 |  | rdzen 0 |  | apWczytajPrzyp, apZapiszPrzyp, apPrzyp, apFwdService, apMqService, apTxt, handleApWez |
| `apL` | 8108 |  | rdzen 0 |  | apZnajdz, apSkan, apTxt, handleApWez |
| `apLn` | 8108 |  | rdzen 0 |  | apZnajdz, apSkan, apTxt, handleApWez |
| `apM` | 8110 |  | rdzen 0 |  | apMqService, apTxt, handleApWez |
| `apMcLic` | 8111 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcOn` | 8111 |  | rdzen 0 |  | apMcService, apTxt |
| `apMcU` | 8111 |  | rdzen 0 |  | apMcService |
| `apMqLic` | 8111 |  | rdzen 0 |  | apMqService |
| `apMqOn` | 8110 |  | rdzen 0 |  | apMqService, apTxt |
| `apMqSrv` | 8110 |  | rdzen 0 |  | apMqService |
| `apNtpOn` | 8111 |  | rdzen 0 |  | apNtpService |
| `apNtpU` | 8111 |  | rdzen 0 |  | apNtpService |
| `audK` | 3475 |  | rdzen 0 |  | tokenOk, handleSettingsPost |
| `audKto` | 3475 |  | rdzen 0 |  | tokenOk, audytOp, handleSettingsPost, handleApWez |
| `brCl` | 6468 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brKbDown` | 226 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | brRozlacz, bridgeService, usbPowrotService |
| `brOd` | 6469 |  | rdzen 0 |  | brRozlacz, bridgeService |
| `brSrv` | 260 |  | rdzen 0 |  | bridgeService |
| `brUntil` | 222 |  | rdzen 0 |  | handleStatus, checkBootselReset, brTxt, brWlacz, bridgeService, pmBusy, statusLine |
| `c1Cisza` | 543 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, loop |
| `c1Ratunek` | 544 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | crumb0, c1MoznaRestart, core1Check |
| `cfgpS` | 1740 |  | rdzen 0 |  | cfgpStart, cfgpStop, cfgpKawalek |
| `chunkBuf` | 3453 |  | rdzen 0 |  | handleFwChunkData, chunkShaOk, handleFwChunkDone, handleFwEnd |
| `chunkExpCrc` | 3456 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkLen` | 3454 |  | rdzen 0 |  | handleFwChunkData, chunkShaOk, handleFwChunkDone |
| `chunkOffset` | 3456 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkOverflow` | 3455 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkResult` | 3457 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `chunkT0` | 3459 |  | rdzen 0 |  | handleFwChunkData, handleFwChunkDone |
| `dlBuf` | 9360 |  | rdzen 0 |  | netDownload, netUpdate |
| `dlGot` | 539 |  | rdzen 0 |  | authOk, netDownload |
| `dlHttpMs` | 539 |  | rdzen 0 |  | netDownload |
| `dlHttpWl` | 539 |  | rdzen 0 |  | authOk, netDownload |
| `dlPiasek` | 270 |  | rdzen 0 |  | loraCmdService, netDownload |
| `dlReq` | 271 |  | rdzen 0 |  | pmFwOp, zasobyService, loraCmdService, dlKroki, netService |
| `dlSize` | 539 |  | rdzen 0 |  | authOk, netDownload |
| `dlSprawdz` | 9398 |  | rdzen 0 |  | dlKroki, netDownload |
| `dnsServer` | 561 |  | rdzen 0 |  | startWifi, wifiOff, startApOnly, wifiService, loop |
| `e51` | 184 |  | rdzen 0 |  | ethPhyLink, w51Przerwania, ethStart |
| `e55` | 183 |  | rdzen 0 |  | ethPhyLink, ethStart |
| `eth` | 196 |  | rdzen 0 |  | ethDhcp, myIp, ethUp, ethTxt, ethKonfig, ethBeginT, ethService, ethZapasService … (+7) |
| `ethAwaria` | 201 |  | rdzen 0 |  | ethZapasService, ethStraz |
| `ethInit` | 198 |  | rdzen 0 |  | ethUp, ethTxt, ethService, ethZapasService, ethStraz, ethStart, ethPowerDown |
| `ethPingOdp` | 6783 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethPingSeq` | 6784 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | ethPingCb, ethPing |
| `ethWyl` | 199 |  | rdzen 0 |  | ethUp, ethService, ethStraz |
| `hello` | 3474 |  | rdzen 0 |  | setup |
| `hostN` | 4284 |  | rdzen 0 |  | hostUstaw, startWifi, ethStart |
| `lastStaTry` | 135 |  | rdzen 0 |  | startWifi, wifiService |
| `ledSt` | 4495 |  | rdzen 0 |  | ledService, wifiOff |
| `mailBlad` | 537 |  | rdzen 0 |  | mailStraz, b64Flush, mailWyslij |
| `mailHttpMs` | 542 |  | rdzen 0 |  | mailHttp |
| `mailHttpStart` | 542 |  | rdzen 0 |  | authOk, mailService |
| `mailHttpWl` | 540 |  | rdzen 0 |  | authOk, mailHttp, mailService |
| `mailLoraMs` | 5805 |  | rdzen 0 |  | mailService |
| `mailOdlozMs` | 6172 |  | rdzen 0 |  | mailService |
| `mailOdrz` | 541 |  | rdzen 0 |  | authOk, mailService |
| `mailOnJest` | 779 |  | rdzen 0 |  | loadSettings |
| `mailPelnyMs` | 5816 |  | rdzen 0 |  | mailOkresMinal, mailWyslij, mailService |
| `mailPelnyT` | 5816 |  | rdzen 0 |  | mailWczytaj, mailZapiszStan, mailOkresMinal, mailWyslij |
| `mailPostepMs` | 538 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailProbaMs` | 5805 |  | rdzen 0 |  | mailWznow, mailService |
| `mailStanOk` | 5818 |  | rdzen 0 |  | mailZapiszStan, setup |
| `mailStartMs` | 4634 |  | rdzen 0 |  | logFlashService, mailService |
| `mailSzybB` | 5807 |  | rdzen 0 |  | mailSzacunek, mailWyslij |
| `mailTeraz` | 5803 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mailService, setup, loraCmdService |
| `mailWysylkaMs` | 538 |  | rdzen 0 |  | mailStraz, mailWyslij |
| `mailZLory` | 5804 |  | rdzen 0 |  | mailService, setup, loraCmdService |
| `mbBledy` | 5592 |  | rdzen 0 |  | modbusService |
| `mbDef` | 5591 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService |
| `mbMs` | 5592 |  | rdzen 0 |  | mbSwiezy, modbusService, termService |
| `mbVal` | 5592 |  | rdzen 0 |  | mbTxt, mbTelemetria, modbusService, termService |
| `mbZgl` | 5592 |  | rdzen 0 |  | modbusService |
| `mqBlad` | 5439 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt |
| `mqCl` | 5436 |  | rdzen 0 |  | mqWyslij, mqRozlacz, mqPolacz, mqttService |
| `mqHost` | 5439 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt |
| `mqOdbMs` | 5437 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqOdstep` | 5437 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqPingMs` | 5437 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqPlain` | 5436 |  | rdzen 0 |  | mqPolacz |
| `mqPol` | 5437 |  | rdzen 0 |  | mqRozlacz, mqPolacz, mqttService, mqttTxt |
| `mqPomin` | 5438 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqPort` | 5439 |  | rdzen 0 |  | mqPolacz, mqttService |
| `mqProbaMs` | 5437 |  | rdzen 0 |  | mqWznow, mqttService, mqttTxt |
| `mqRx` | 5438 |  | rdzen 0 |  | mqttService |
| `mqRxN` | 5438 |  | rdzen 0 |  | mqRozlacz, mqttService |
| `mqTematy` | 5439 |  | rdzen 0 |  | mqPolacz |
| `mqTls` | 5436 |  | rdzen 0 |  | mqPolacz |
| `mqUzSeq` | 5437 |  | rdzen 0 |  | mqttService |
| `mqWDol` | 424 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqOdebrany, mqttTxt |
| `mqWGore` | 424 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | mqttService, mqttTxt |
| `netBrak` | 5391 |  | rdzen 0 |  | netDostep, netProblem, internetService, netTxt |
| `netBrakOd` | 5391 |  | rdzen 0 |  | netProblem, internetService, netTxt |
| `netKrok` | 5391 |  | rdzen 0 |  | netProblem, internetService |
| `netNastMs` | 5391 |  | rdzen 0 |  | netProblem, internetService |
| `netOstTestMs` | 5391 |  | rdzen 0 |  | netTestTeraz, netProblem |
| `netTestOpis` | 5392 |  | rdzen 0 |  | netTestTeraz, netProblem, internetService, httpOpen |
| `pendingFlashAt` | 273 |  | rdzen 0 |  | pmFwOp, loraCmdService, netUpdate, netService |
| `pewnyCo` | 272 |  | rdzen 0 |  | loraCmdService, netService |
| `PICO_VER` | 507 |  | rdzen 0 |  | handleRoot, setup |
| `picoRebootAt` | 514 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, handleSettingsPost, setup, pmFwOp, pmBusy, loop, loraCmdService, netUpdate |
| `picoRebootFw` | 515 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleFwEnd, pmFwOp, netUpdate |
| `picoUpdBoot` | 780 |  | rdzen 0 |  | setup, usbBootFixService |
| `pkgMode` | 395 |  | rdzen 0 |  | handleStatus, loadPkgMode |
| `pklSwiezy` | 2211 |  | rdzen 0 |  | pakietLista, setup |
| `plDev` | 2081 |  | rdzen 0 |  | plytkaWczytaj, plytkaZapisz, plytkaService, wezelZapomnij |
| `pmBtnUsed` | 462 |  | rdzen 0 |  | checkBootselReset, pmBootselOff |
| `pmByPin` | 468 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmByTimer` | 468 |  | rdzen 0 |  | setup, pmEarlyBoot, pmService |
| `pmCycle` | 469 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmGoSleep, pmService |
| `pmDeadline` | 460 |  | rdzen 0 |  | setup, pmBootselOff, pmService, pmExtend, pmStatus, loraCmdService |
| `pmDiagRst` | 470 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagScr` | 470 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmDiagWhy` | 470 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState |
| `pmPlanSec` | 469 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `pmSleepAt` | 461 |  | rdzen 0 |  | setup, pmBootselOff, pmService, loraCmdService |
| `pmSleptMs` | 469 |  | rdzen 0 |  | pmEarlyBoot, pmLoadState, pmService |
| `podpisPowod` | 3602 |  | rdzen 0 |  | podpisOk, tokenOk, authOk |
| `proby` | 3479 |  | rdzen 0 |  | probaDla, blokadaSek, zlaProba, dobraProba |
| `server` | 560 |  | rdzen 0 |  | c0Strona, sendGz, handleRoot, handleStatus, handleLog, handlePicoLog, handleDownloadPico, handleDownload … (+33) |
| `sesje` | 3472 |  | rdzen 0 |  | sesjeKasuj, sesjeZapiszRestart, sesjePrzywroc, licOk, podpisOk, sesjaZCiastka, tokenOk, setup |
| `staActive` | 279 |  | rdzen 0 |  | handleStatus, ipDozwolone, netTestTeraz, mqttService, mailStraz, mailWyslij, startWifi, wifiOff … (+8) |
| `staFails` | 136 |  | rdzen 0 |  | startWifi, wifiService, loraCmdService |
| `strazKopia` | 645 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, hfPokaz, strazIrqNazwa |
| `strazKopiaOk` | 645 |  | rdzen 0 |  | setup, strazSnapshot, strazPokaz, strazIrqNazwa |
| `sumChunks` | 3459 |  | rdzen 0 |  | handleFwChunkDone |
| `sumRxMs` | 3459 |  | rdzen 0 |  | handleFwChunkDone |
| `sumWrMs` | 3459 |  | rdzen 0 |  | handleFwChunkDone |
| `termOdczytOk` | 5752 |  | rdzen 0 |  | termTxt, termService |
| `termStan` | 5752 |  | rdzen 0 |  | termTxt, termService |
| `termT` | 5752 |  | rdzen 0 |  | termTxt, termService |
| `termZmMs` | 5752 |  | rdzen 0 |  | termService |
| `updReq` | 272 |  | rdzen 0 |  | loraCmdService, netService |
| `upFile` | 3458 |  | rdzen 0 |  | handleFwBegin, handleFwChunkDone, handleFwEnd, loop |
| `upIp` | 378 |  | rdzen 0 |  | handleFwBegin, handleFwChunkDone, handleFwEnd, loop |
| `upLastMs` | 381 |  | rdzen 0 |  | needAuth, handleFwBegin, handleFwChunkDone, ethStraz, loop |
| `upNext` | 382 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, handleFwChunkDone, handleFwEnd |
| `upTotal` | 382 |  | rdzen 0 |  | handleStatus, needAuth, handleFwBegin, handleFwChunkDone, handleFwEnd |
| `upTotalCrc` | 382 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `upTresc` | 379 |  | rdzen 0 |  | handleFwBegin, handleFwEnd |
| `ustPrzeniesione` | 4056 |  | rdzen 0 |  | loadSettings, setup |
| `vsysLast` | 3282 |  | rdzen 0 |  | vsysTxt, vsysService |
| `vsysLastMs` | 3283 |  | rdzen 0 |  | vsysService |
| `vsysStart` | 3282 |  | rdzen 0 |  | vsysService |
| `vsysWarnMs` | 3283 |  | rdzen 0 |  | vsysService |
| `w51Skas` | 6664 |  | rdzen 0 |  | w51Przerwania |
| `wezelOkJest` | 778 |  | rdzen 0 |  | loadSettings |
| `wifiReq` | 134 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | wifiService, ethZapasService, setup, loraCmdService |
| `wifiState` | 133 | tak | rdzen 0 | volatile, a tylko jeden rdzen (nieszkodliwe) | handleStatus, ipDozwolone, ledService, wifiService, ethZapasService, setup, apAktywne, loop … (+3) |
| `wifiZapas` | 200 |  | rdzen 0 |  | ethZapasService, setup |
| `xfAwaryjnie` | 523 |  | rdzen 0 |  | xfTestReczny, xfTxt, setup |
| `xfFb` | 5034 |  | rdzen 0 |  | xfTestRW |
| `xfId` | 411 |  | rdzen 0 |  | xfCzytajId, xfIdOk, xfWykryj |
| `xfLa` | 5034 |  | rdzen 0 |  | xfMontuj |
| `xfLc` | 5033 |  | rdzen 0 |  | xfMontuj, xfFormatuj |
| `xfLfs` | 5033 |  | rdzen 0 |  | xfWykryj, xfMontuj, xfFormatuj, xfTestRW, xfUruchom, xfUstaw, xfUzService |
| `xfLfsOn` | 5032 |  | rdzen 0 |  | xfWykryj, xfFormatuj, xfOtworzPlik, xfUruchom, xfUstaw |
| `xfMtx` | 4974 |  | rdzen 0 |  | c1Blokada |
| `xfNazwa` | 411 |  | rdzen 0 |  | handleFwBegin, handleFwEnd, xfWykryj, xfUruchom, xfTxt |
| `xfOff` | 4968 |  | rdzen 0 |  | xfPioStop, xfPioStart, xfXfer |
| `xfOk` | 411 |  | rdzen 0 |  | handleSettingsPost, xfWykryj, xfUruchom, xfUstaw, xfTestReczny, xfTxt |
| `xfPb` | 5034 |  | rdzen 0 |  | xfMontuj |
| `xfPio` | 4968 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfRb` | 5034 |  | rdzen 0 |  | xfMontuj |
| `xfRozm` | 411 |  | rdzen 0 |  | handleFwBegin, xfWykryj, xfMontuj, xfUruchom, xfUzService, xfTxt, netDownload |
| `xfSm` | 4968 |  | rdzen 0 |  | xfZegarMHz, xfPioStop, xfPioStart, xfXfer |
| `xfUz` | 5369 |  | rdzen 0 |  | xfUzService, xfTxt |
| `xfUzMs` | 5369 |  | rdzen 0 |  | xfUzService, xfTxt |
| `zasBlok` | 8004 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasBlokMin` | 8004 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasIle` | 8016 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, zasOstrzez |
| `zasNp` | 7999 |  | rdzen 0 |  | zasobyService |
| `zasOstrz` | 8000 |  | rdzen 0 |  | zasOstrzez |
| `zasProbki` | 7999 |  | rdzen 0 |  | zasobyService |
| `zasRam10` | 7998 |  | rdzen 0 |  | zasobyTxt, zasobyService |
| `zasRek` | 7997 |  | rdzen 0 |  | obciazenieTxt, zasobyTxt, zasobyService |
| `zipOff` | 5994 |  | rdzen 0 |  | zipU16, zipU32, mailZip |
| `ackErr` | 397 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `ackId` | 396 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, sendConfig |
| `apiConfigDone` | 442 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, apiProbe |
| `apiFrames` | 443 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiConnect, sendConfig, apiProbe |
| `apiMode` | 404 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiSendText, apiStalaService, logApiService, cfgFail, apiConnect, apiWaitReboot, loraQService, bootReportService … (+4) |
| `apiStala` | 402 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | usbWriteAll, apiSendText, apiStalaService, logApiService, mqDolService, heltecText |
| `apiStalaProba` | 1495 |  | rdzen 1 |  | apiStalaService, loop1 |
| `brDrop` | 225 |  | rdzen 1 |  | brDoWezla |
| `brHdr` | 225 |  | rdzen 1 |  | brDoWezla |
| `brRest` | 225 |  | rdzen 1 |  | brDoWezla |
| `cdcIdx` | 707 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | startSeq, runSeq, tuh_cdc_mount_cb, tuh_cdc_umount_cb, restartUsbHost, setLinesBlocking, usbWriteAll, espRecv … (+17) |
| `chPskLen` | 417 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, chSecure |
| `etapProba` | 498 |  | rdzen 1 |  | flashPackage, loop1 |
| `flRuszony` | 1037 |  | rdzen 1 |  | flashFail, flashPackage |
| `flWBoot` | 1036 |  | rdzen 1 |  | flashFail, flashPackage |
| `lastRxMs` | 446 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiWaitReboot, waitNodeBoot, nodeAliveAfter, nodeWatchService, pmNodeCheck, loop1, usbStallService, readHeltec |
| `loraQPrzedFlash` | 262 |  | rdzen 1 |  | apiSendText, loraQService, loop1 |
| `nextAt` | 713 |  | rdzen 1 |  | startSeq, runSeq |
| `nodeBootSeen` | 445 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | runSeqBlocking, apiWaitReboot, waitNodeBoot, rstPulse, heltecText |
| `nodeRstUsun` | 590 |  | rdzen 1 |  | loop1 |
| `rstPulseAt` | 8445 |  | rdzen 1 |  | nodeRecover |
| `rxEsc` | 919 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxFrame` | 917 |  | rdzen 1 |  | espRecv |
| `rxIn` | 919 |  | rdzen 1 |  | espParserReset, espRecv |
| `rxLen` | 918 |  | rdzen 1 |  | espParserReset, espRecv |
| `secKlucz` | 416 |  | rdzen 1 |  | apiFrame, logApiService |
| `secLen` | 416 |  | rdzen 1 |  | apiFrame, logApiService |
| `secManaged` | 416 |  | rdzen 1 |  | apiFrame, logApiService |
| `secRaw` | 416 |  | rdzen 1 |  | apiFrame, logApiService |
| `secStan` | 416 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | apiFrame, apiStalaService, logApiService |
| `sentAt` | 713 |  | rdzen 1 |  | runSeq |
| `seqLen` | 711 |  | rdzen 1 |  | startSeq, runSeq |
| `seqPos` | 711 |  | rdzen 1 |  | startSeq, runSeq |
| `SerialHost` | 559 |  | rdzen 1 |  | tuh_cdc_mount_cb, tuh_cdc_umount_cb, drainUsb, espRecv, setup1, readHeltec |
| `strazC1On` | 648 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | setup1, loop1 |
| `txtCh` | 139 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtFrom` | 139 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtId` | 139 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | parseCmdLine |
| `txtMsgMs` | 9110 |  | rdzen 1 |  | parseCmdLine |
| `usbBaner` | 448 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText, usbStallService |
| `usbEntryMs` | 447 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText, usbStallService |
| `usbEvFlag` | 742 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_mount_cb, tuh_umount_cb, tuh_cdc_mount_cb, tuh_cdc_umount_cb, loop1 |
| `USBHost` | 558 |  | rdzen 1 |  | usbWait, setLinesBlocking, usbWriteAll, espRecv, apiPump, setup1, loop1 |
| `usbLastPid` | 743 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_mount_cb, loop1 |
| `usbLastVid` | 743 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | tuh_mount_cb, loop1 |
| `usbRomMs` | 447 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | heltecText, usbStallService |
| `usbSpinMaska` | 789 |  | rdzen 1 |  | usbSpinZwolnij, usbSpinKoniec |
| `usbSpinPrzed` | 805 |  | rdzen 1 |  | usbSpinStart, usbSpinKoniec |
| `wnbOdRazu` | 445 |  | rdzen 1 |  | apiWaitReboot, waitNodeBoot |
| `xferBusy` | 712 | tak | rdzen 1 | volatile, a tylko jeden rdzen (nieszkodliwe) | xferDone, startSeq, runSeq, tuh_cdc_umount_cb, setLinesBlocking, setup1, loop1 |
| `core1_separate_stack` | 6965 |  | nieuzywana |  |  |
| `xfMtxOk` | 4974 | tak | nieuzywana |  |  |

## Funkcje niewywoływane bezpośrednio

Wołane przez wskaźnik w sposób niewidoczny dla skryptu albo nieużywane:

`__wrap_lfs_dir_close` (5025), `__wrap_lfs_dir_open` (5023), `__wrap_lfs_dir_read` (5027), `__wrap_lfs_dir_rewind` (5029), `__wrap_lfs_file_close` (5007), `__wrap_lfs_file_open` (5003), `__wrap_lfs_file_opencfg` (5005), `__wrap_lfs_file_read` (5011), `__wrap_lfs_file_seek` (5015), `__wrap_lfs_file_size` (5021), `__wrap_lfs_file_sync` (5009), `__wrap_lfs_file_tell` (5019), `__wrap_lfs_file_truncate` (5017), `__wrap_lfs_file_write` (5013), `__wrap_lfs_format` (4987), `__wrap_lfs_fs_size` (5001), `__wrap_lfs_getattr` (4995), `__wrap_lfs_mkdir` (4999), `__wrap_lfs_mount` (4983), `__wrap_lfs_remove` (4989), `__wrap_lfs_rename` (4991), `__wrap_lfs_setattr` (4997), `__wrap_lfs_stat` (4993), `__wrap_lfs_unmount` (4985), `nlRezerwa` (4626), `verEq` (506), `xfOtworzPlik` (5233)
