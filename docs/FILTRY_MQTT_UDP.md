# Filtr logów wysyłanych przez MQTT / UDP

🇬🇧 [English version](MQTT_UDP_FILTERS.md)

Pico może wysyłać linie logu węzła na Twój serwer: do brokera MQTT albo przez podpisany UDP (opis transportu: [LOGI_MQTT_UDP.md](LOGI_MQTT_UDP.md)). Węzeł pisze w logu bardzo dużo, a do analizy sieci potrzebna jest tylko część tych linii. **Filtr decyduje, które linie wychodzą.** Działa tak samo dla MQTT i dla UDP.

Filtr dotyczy tylko tematu `rx` (linie logu). Wiadomość `stat` co 5 minut idzie zawsze.

## W skrócie

- Są **dwie listy**: *dopuszczone linie* (zawsze przechodzą) i *pomijane linie* (nigdy nie przechodzą).
- Jest **tryb filtra**:
  - **ścisły** (domyślny): wychodzą tylko linie dopuszczone, a z reszty co 200. linia jako próbka;
  - **luźny**: wychodzi wszystko poza pomijanymi.
- Pusta lista oznacza **listę domyślną** (niżej). Sam znak `-` oznacza **listę pustą**.
- Klucze, PSK, hasła i treść wiadomości tekstowych **są blokowane zawsze**. Tego nie da się wyłączyć filtrem.

## Ustawienia domyślne

| Ustawienie | Domyślnie |
| --- | --- |
| Ruch do serwera | wyłączony (dopóki nie wpiszesz adresu brokera lub odbiornika) |
| Tryb filtra | **ścisły** |
| Dopuszczone linie | lista domyślna (niżej) |
| Pomijane linie | lista domyślna (niżej) |
| Korzeń tematu (MQTT) | `meshlog` (przy UDP zawsze `meshlog_net`) |
| Podpis HMAC | wyłączony (przy UDP wymagany) |

**Domyślne dopuszczone linie**, czyli pomiary radiowe potrzebne do analizy sieci:

```
Lora RX;Started Tx;decoded message;REPEATSCALE;updatePosition LOCAL;RX preamble stale;RX header err;busyRx
```

| Fragment | Co to za linia |
| --- | --- |
| `Lora RX` | odebrana ramka (SNR, RSSI) |
| `Started Tx` | węzeł zaczął nadawać |
| `decoded message` | rozkodowany pakiet (od kogo, typ, hop) |
| `REPEATSCALE` | decyzja o przekazaniu dalej |
| `updatePosition LOCAL` | pozycja własna węzła |
| `RX preamble stale` | ramka za słaba albo zderzona |
| `RX header err` | błąd nagłówka ramki |
| `busyRx` | kanał zajęty przy próbie nadania |

**Domyślne pomijane linie**, czyli szum bez wartości dla analizy:

```
enqueue for send;Completed sending;Forwarding to phone;Routing sniffing;Delivering;handleReceived;Use AES;Expand short PSK;Use channel;Packet RX:;Sort took;Battery;Heap;MemAudit;Map report;WiFi;Wi-Fi;Screen;Opening /prefs;Save /prefs;WarmStore;Rehydrated;Node status update
```

## Jak Pico decyduje o każdej linii

1. **Czy to linia logu węzła?** Wpisy samego Pico nie wychodzą nigdy.
2. **Twarda blokada.** Linia zawiera `aes key`, `psk`, `public key`, `private key`, `privkey`, `admin key`, `passkey`, `password` albo `haslo`, wielkość liter bez znaczenia. Wtedy nie wychodzi i jest liczona jako *zablokowana*.
3. **Pasuje do dopuszczonych?** Wychodzi, nawet jeśli pasuje też do pomijanych. Dopuszczone mają pierwszeństwo.
4. **Pasuje do pomijanych?** Nie wychodzi.
5. **Reszta:**
   - w trybie **ścisłym** wychodzi co 200. linia (próbka), a pozostałe są pomijane;
   - w trybie **luźnym** wychodzi.
6. **Treść wiadomości tekstowej jest wycinana.** Z linii z `msg=` wychodzi tylko część przed treścią.

**Dlaczego próbka co 200. linię?** Po aktualizacji firmware Meshtastic mogą pojawić się nowe komunikaty. Próbka pozwala je zauważyć na serwerze i w razie potrzeby dopisać do list, nie zalewając go wszystkim.

## Jak wpisać własne listy

**Zasady pisania:**
- Lista to **fragmenty tekstu rozdzielone średnikiem** `;`. Linia pasuje, jeśli zawiera którykolwiek fragment.
- **Wielkość liter ma znaczenie:** `Lora RX` to nie to samo co `lora rx`.
- Spacje wewnątrz fragmentu się liczą, więc nie dodawaj spacji wokół `;`.
- Pojedynczy fragment: maks. 63 znaki (dłuższy jest pomijany). Cała lista: maks. 500 znaków.
- **Wpisana lista zastępuje domyślną w całości.** Jeśli chcesz domyślną plus coś swojego, przepisz domyślną i dopisz swoje fragmenty.
- Puste pole przywraca listę domyślną. Sam znak `-` daje listę pustą.

Fragmenty najlepiej kopiować z prawdziwych linii logu węzła: na stronie Pico (log węzła na żywo) albo z pobranego logu (`--logi`).

### Na stronie Pico

*Ustawienia → Ruch i LocalStats węzła do MQTT*:
- **Ruch MQTT: tryb filtra:** *ścisły* albo *luźny*;
- **Ruch MQTT: dopuszczone linie:** lista fragmentów;
- **Ruch MQTT: pomijane linie:** lista fragmentów.

Zapisz ustawienia. Zmiana działa od razu, bez restartu.

### Skryptem

| Ustawienie | Skrypt PL (`wyslij_firmware.py --ustaw`) | Skrypt EN (`send_firmware.py --set`) |
| --- | --- | --- |
| tryb filtra | `RUCH_TRYB=SCISLY` / `RUCH_TRYB=LUZNY` | `TRAFFIC_MODE=STRICT` / `TRAFFIC_MODE=LOOSE` |
| dopuszczone linie | `RUCH_PRZEPUSC="…"` | `TRAFFIC_PASS="…"` |
| pomijane linie | `RUCH_FILTR="…"` | `TRAFFIC_FILTER="…"` |

Bieżące wartości pokaże `--pokaz-ustawienia` (EN: `--show-settings`). Tekst z spacjami i średnikami zawsze w cudzysłowie.

## Przykłady

**1. Zostaw domyślne.** Dla analizy sieci (kto kogo słyszy, SNR, zajętość kanału) domyślne ustawienia są dobrane i zwykle nic nie trzeba zmieniać.

**2. Dodaj do dopuszczonych linie o telemetrii.** Przepisz domyślną listę i dopisz fragment:

```
py wyslij_firmware.py --ustaw "RUCH_PRZEPUSC=Lora RX;Started Tx;decoded message;REPEATSCALE;updatePosition LOCAL;RX preamble stale;RX header err;busyRx;Telemetry"
```

**3. Tylko odebrane ramki i nic więcej** (najmniej danych):

```
py wyslij_firmware.py --ustaw RUCH_TRYB=SCISLY --ustaw "RUCH_PRZEPUSC=Lora RX"
```

Próbka co 200. linię z reszty dalej wychodzi, co przydaje się do wyłapania zmian po aktualizacji firmware.

**4. Prawie pełny log do diagnozy** (dużo danych, tylko na chwilę):

```
py wyslij_firmware.py --ustaw RUCH_TRYB=LUZNY --ustaw RUCH_FILTR=-
```

Wychodzi wszystko poza twardą blokadą. Po diagnozie wróć do ustawień domyślnych:

```
py wyslij_firmware.py --ustaw RUCH_TRYB=SCISLY --ustaw "RUCH_FILTR="
```

**5. Tryb luźny, ale bez linii o baterii i ekranie:**

```
py wyslij_firmware.py --ustaw RUCH_TRYB=LUZNY --ustaw "RUCH_FILTR=Battery;Screen"
```

W skrypcie EN te same przykłady wyglądają tak: `py send_firmware.py --set TRAFFIC_MODE=LOOSE --set "TRAFFIC_FILTER=Battery;Screen"`.

## Jak sprawdzić, czy filtr działa

Wiadomość `stat` (co 5 min) podaje liczniki:

| Pole | Znaczenie |
| --- | --- |
| `linie` | ile linii wysłano |
| `filtr_pominiete` | ile linii odrzucił filtr |
| `filtr_probki` | ile próbek z reszty wysłano (tryb ścisły) |
| `zablokowane` | ile linii zatrzymała twarda blokada (klucze, hasła) |
| `utracone_B` | ile bajtów logu przepadło, zanim zdążyło wyjść (przerwa w łączności) |

**Jak to czytać:**
- `filtr_probki` rośnie, a na serwerze widzisz w próbkach ciekawe nowe linie? Dopisz ich fragmenty do dopuszczonych.
- `linie` prawie stoi w miejscu? Lista dopuszczonych jest pewnie za wąska albo ma literówkę (wielkość liter!).
- `utracone_B` rośnie? Łącze nie nadąża. Zawęź filtr.
