# Logi węzła do NAS – MQTT i własny UDP

[English](LOGS_MQTT_UDP.md) · wersja 1.10

Pico może na bieżąco wysyłać wybrane linie logu węzła i liczniki LocalStats na Twój serwer (np. NAS), gdzie trafiają do bazy i analizy sieci. Opcja jest **wyłączona domyślnie** i całkowicie nieobowiązkowa – Pico działa bez niej tak samo.

Są dwa sposoby wysyłki:

| | **MQTT (standard)** | **Własny UDP (niestandardowy)** |
|---|---|---|
| Dokąd | zwykły broker MQTT (np. Mosquitto) | odbiornik UDP z paczki `proxy-mqtt-tcp-udp` |
| Gdzie | w sieci lokalnej albo przez VPN | może być z internetu – port milczy dla obcych |
| Podpis HMAC | opcja | **wymagany** |
| Temat | `<korzeń>/!<ID węzła>/rx` i `…/stat` (korzeń domyślnie `meshlog`) | zawsze `meshlog_net/!<ID węzła>/rx` i `…/stat` |
| Potwierdzenia | sesja TCP, zaległe linie po przerwie | brak – zgubiony datagram przepada (jak QoS 0) |

## Co jest wysyłane

- **`rx`** – linie logu węzła po filtrze (ruch radiowy: odebrane i nadane pakiety, błędy odbioru, zajęty kanał itp.).
- **`stat`** – co 5 min liczniki LocalStats węzła i liczniki wysyłki Pico (wysłane, utracone, zaległe, podpis).

Filtr (*Ruch MQTT: tryb filtra*, *dopuszczone linie*, *pomijane linie*):
- **ścisły** – tylko linie pasujące do listy dopuszczonych, plus co 200. linia z reszty (żeby zauważyć nowe komunikaty po aktualizacji firmware),
- **luźny** – wszystko poza pomijanymi.

Linie z kluczami, PSK, hasłami i treścią wiadomości **są blokowane zawsze**, niezależnie od filtra.

## Ustawienia na Pico

*Ustawienia → Ruch i LocalStats węzła do MQTT*:
1. tryb: **wyłączony** / **MQTT (standard)** / **własny UDP**,
2. **broker / odbiornik** – adres z portem, np. `192.168.50.10:1883` (MQTT) albo `moj.host.example:1883` (UDP),
3. **korzeń** tematu (tylko MQTT),
4. *Ruch MQTT: logowanie* – użytkownik i hasło brokera (najlepiej osobne konto, które może tylko publikować `<korzeń>/#`),
5. *Ruch MQTT: podpis HMAC* – włączony/wyłączony, numer klucza (0–9) i klucz: 64 znaki hex.

Klucz HMAC wygeneruj na komputerze:

```
python -c "import os;print(os.urandom(32).hex())"
```

Ten sam klucz wpisujesz w Pico i w kolektorze/odbiorniku na NAS. W Pico pole pokazuje potem tylko „(ustawiony)” – **klucz nigdy nie jest pokazywany, eksportowany ani logowany**. Numer klucza to tylko etykieta do wymiany kluczy (przy jednym kluczu zostaw 1). Hasło brokera jest zapisane w ustawieniach Pico tak jak hasło maila – nigdy nie jest pokazywane ani logowane.

## Podpis HMAC

Przy włączonym podpisie Pico dopisuje na końcu każdej wiadomości linię:

```
~H1 u=<ID Pico> k=<numer klucza> n=<licznik> t=<24 znaki hex>
```

- `t` = pierwsze 24 znaki hex z HMAC-SHA256 z bajtów: `temat` `\n` `ID Pico` `\n` `n` `\n` `treść` (treść bez linii `~H1`).
- `n = (czas unix w sekundach << 20) | numer w tej sekundzie` – rośnie zawsze, także po restarcie Pico. Kolektor odrzuca `n` mniejsze lub równe ostatniemu (ochrona przed powtórką).
- **Bez wiarygodnego czasu z NTP Pico nic nie wysyła** (licznik „podpis wstrzymany” w `stat`).
- Podpis chroni przed fałszerstwem, **nie szyfruje** treści – logi idą jawnym tekstem.

Sprawdza go wyłącznie kolektor na NAS (tryby: wyłączony / monitor / wymagany). Broker sprawdza tylko login i uprawnienia.

## Własny UDP – format datagramu

Jedna wiadomość = jeden datagram UDP:

```
<temat>\n<treść>\n~H1 u=<ID Pico> k=<nr> n=<licznik> t=<podpis>
```

- maks. **1200 B** na datagram (bez fragmentacji IP); dłuższa wiadomość nie wychodzi i jest liczona jako „za długa”. Typowo `rx` ok. 770 B, `stat` ok. 830 B.
- brak odpowiedzi, potwierdzeń i ponawiania; gniazdo UDP otwierane tylko na czas wysłania,
- adres odbiornika Pico rozwiązuje przy starcie i co 10 min,
- licznik `n` jest wspólny dla MQTT i UDP – przełączenie trybu go nie cofa.

Odbiornik na NAS sprawdza format, znane ID Pico, podpis i okno czasu ±15 min, a wszystko inne **po cichu odrzuca**. Poprawny datagram publikuje do brokera z tym samym tematem i treścią. Dla skanera z internetu port wygląda jak zamknięty.

### Wektor testowy (wartości fikcyjne)

Klucz: bajty `00 01 02 … 1f` (hex `000102…1f`), ID Pico `a1b2c3d4e5f6`.

```
meshlog_net/!a1b2c3d4/stat
{"tx":12,"rx":345,"dupe":6,"uid":"a1b2c3d4e5f6"}
~H1 u=a1b2c3d4e5f6 k=1 n=1853070350745600 t=5af49a8731d59af5b20bf4f3
```

Podpisywane bajty: `meshlog_net/!a1b2c3d4/stat\na1b2c3d4e5f6\n1853070350745600\n{"tx":12,"rx":345,"dupe":6,"uid":"a1b2c3d4e5f6"}`. `k` nie wchodzi do podpisu.

## Serwer na NAS – `proxy-mqtt-tcp-udp` (opcjonalnie)

W wydaniu jest paczka `proxy-mqtt-tcp-udp_1.1.zip`: Mosquitto (TCP) i odbiornik UDP w kontenerach Dockera, z instrukcją krok po kroku (PDF w środku) i specyfikacją protokołu.

> **To przykład** – stack Portainera uruchomiony u autora na NAS-ie Asustor (ADM, foldery `/volume1/Docker/...`, izolacja kontenerów przez nftables). Na innym NAS-ie albo serwerze trzeba dopasować ścieżki, użytkownika i sposób izolacji.

Domyślne porty paczki: **UDP 1883** (datagramy z Pico), **TCP 51883** (broker dla Pico z internetu w trybie MQTT), **TCP 51884** (tylko LAN – tu łączy się Twój główny Mosquitto). Pliki `*.przyklad` skopiuj bez „.przyklad” i wpisz własne hasła i klucze – nigdzie ich nie wklejaj.

## Przykład: MikroTik – przekierowanie portu UDP

Przykład dla RouterOS 7: NAS `192.168.50.4`, datagramy z internetu na UDP 1883, lista interfejsów `WAN`. Limit chroni odbiornik przed zalewem datagramów z jednego adresu.

```
/ip firewall nat
add chain=dstnat in-interface-list=WAN protocol=udp dst-port=1883 \
    action=dst-nat to-addresses=192.168.50.4 to-ports=1883 comment="Pico logi UDP"

/ip firewall filter
add chain=forward in-interface-list=WAN protocol=udp dst-address=192.168.50.4 dst-port=1883 \
    connection-nat-state=dstnat dst-limit=20/1s,40,src-address/1m \
    action=accept comment="Pico logi UDP - limit na adres"
add chain=forward in-interface-list=WAN protocol=udp dst-address=192.168.50.4 dst-port=1883 \
    connection-nat-state=dstnat action=drop comment="Pico logi UDP - ponad limit"
```

- Reguły `filter` przesuń **przed** ogólną regułę odrzucającą ruch z WAN (i przed „accept established”, jeśli chcesz, żeby limit działał na każdy datagram).
- Pico o stałym publicznym adresie? Dodaj `src-address=` albo listę adresów – wtedy nikt inny nie dotrze nawet do odbiornika.
- Port zewnętrzny może być inny niż 1883 (np. `dst-port=51900 … to-ports=1883`) – w Pico wpisz wtedy `adres:51900`.
- **Nie przekierowuj** portów strony Pico (80), węzła (4403), syslogu ani brokera LAN – te zostają w sieci lokalnej albo za VPN.

### Pierwsza linia obrony – reguły raw

Reguły w `/ip firewall raw` działają jeszcze przed śledzeniem połączeń, więc zalew datagramów nie obciąża routera. Przykład z osobnym łańcuchem `udp1883`:

```
/ip firewall raw
add action=jump chain=prerouting in-interface-list=WAN protocol=udp dst-port=1883 \
    jump-target=udp1883 comment="Pico logi UDP"
add action=drop chain=udp1883 packet-size=1229-65535 comment="za duze (brama i tak max 1200 B)"
add action=return chain=udp1883 dst-limit=30,60,src-address/1m comment="w limicie, dalej normalnie"
add action=drop chain=udp1883 comment="ponad limit"
```

- `packet-size` liczy cały pakiet IP, razem z nagłówkami IP (20 B) i UDP (8 B). Datagram Pico ma najwyżej 1200 B treści, czyli pakiet do 1228 B – dlatego odrzucamy od **1229**. Próg 1201 gubiłby poprawne wiadomości o treści 1173–1200 B.
- `dst-limit=30,60,src-address/1m` – do 30 pakietów na sekundę z jednego adresu, chwilowo do 60; ponad limit pakiet jest odrzucany.
- Przekierowanie (`dst-nat`) i reguły `filter` zostają jak wyżej – raw niczego nie przekierowuje.

## Bezpieczeństwo – w skrócie

- MQTT bez TLS → tylko LAN albo VPN. Z internetu – własny UDP z podpisem.
- Klucz HMAC traktuj jak hasło: generuj na komputerze, wklej w Pico i w kolektorze, nigdzie więcej.
- Logi zawierają ID węzłów i czasy nadawania – baza na NAS jest prywatna.
- Przed publikacją zrzutów i logów usuń ID Pico, sól, klucze i adresy.
