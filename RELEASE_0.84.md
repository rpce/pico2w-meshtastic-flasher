# Pico2W flasher 0.84

Zmiany od wersji 0.56 (wersje 0.57–0.84). Pełna lista: `CHANGELOG.md`, opis: `docs/pico2w_flasher_instrukcja_0.84.pdf`.

**Pliki:** `pico2w_flasher_0.84.uf2` (pierwsze wgranie kablem), `pico2w_flasher_0.84.bin` (aktualizacja przez sieć: `--pico-fw pico2w_flasher_0.84.bin`). Program Pico i skrypt `wyslij_firmware.py` w wersji 0.84 – używaj ich w parze.

## Najważniejsze

- **Zewnętrzny flash SPI** (np. Winbond W25Q64 na GP4–GP7): własny system plików z testem i samonaprawą, transmisja przez PIO (domyślnie 20 MHz). Trzyma pakiety firmware i logi węzła – kilka MB historii zamiast kilkuset KB.
- **Pakiety firmware na Pico:** dwa na zewnętrznym flashu (jeden na wewnętrznym). Ponowne wgranie bez wysyłania: pełna instalacja, **update (sam program, bez kasowania)**, konfiguracja, OTA. Pakiet sprawdzony na węźle można oznaczyć jako **pewny** (awaryjne firmware) i wgrać przez LoRa: `WGRAJ_PEWNY:FULL|UPDATE|KONFIG|OTA`. Nowe opcje skryptu: `--pakiety`, `--z-pakietu`, `--update`, `--oznacz-pewny`, `--odznacz-pewny`, `--downgrade`, `--downgrade-factory`, `--wgrane-wersje`.
- **Konfiguracja węzła w pakiecie zaszyfrowana kluczem Pico** (już w trakcie odbioru).
- **Kilka Pico na jednym kanale:** komendy `@adres KOMENDA` / `@* KOMENDA`, opcja wymagania adresu dla komend zmieniających.
- **Komendy krytyczne z własnymi nazwami** (8 komend) – zmieniona nazwa wyłącza domyślną, `HELP` pokazuje `?`.
- **Brak internetu:** po błędzie usługi test nazwy (`INTERNET_TEST`); bez internetu MQTT, maile i pobieranie czekają na jego powrót.
- **Logi mailem:** tryb „tylko nowe logi” (`MAIL_KOMPLET=-2`), mail ze zdarzeniami Pico przed ich rotacją, zdarzenia i starty węzła w każdym mailu.
- **Strona:** porządek (zwinięte grupy ustawień, ramka *Pakiety*, port 4403 przy węźle), szybsze ładowanie (lista pakietów i zajętość z pamięci), blokada strony przed rozpoczęciem wgrywania, „Węzeł teraz” w informacji o wersjach.
- **Stabilność:** ratunek rdzenia 1 przy zawieszeniu w starcie hosta USB (0.57), ochrona przed pętlą restartów z watchdoga, brak dostępu do LittleFS z dwóch rdzeni naraz przy wgrywaniu z flasha wewnętrznego, spis wolnego miejsca w RAM zamiast ciągłego przeglądu układu (koniec restartów przy rotacji logów), karmienie watchdoga przy przeglądzie dużych układów, usuwanie przerwanego odbioru pakietu.
- **Schemat podłączeń** narysowany od nowa (SVG, licencja MIT); TPS2553: rezystor EN do 3V3 = 10 kΩ, impuls resetu 0 V.

## Aktualizacja z 0.56

`--pico-fw pico2w_flasher_0.84.bin` skryptem 0.56 albo kablem (`.uf2`). Ustawienia i zdarzenia zostają; pakiet węzła i logi na flashu wewnętrznym są usuwane (duży LittleFS formatowany) – pobierz logi wcześniej. Po aktualizacji pobierz skrypt 0.84 ze strony Pico. Pakiety zbudowane skryptem starszym niż 0.66 nie mają osobnego obrazu programu – *Update* wymaga pakietu ze skryptu 0.84.

---

# Pico2W flasher 0.84 (English)

Changes since 0.56 (versions 0.57–0.84). Full list in `CHANGELOG.md` (Polish).

**Files:** `pico2w_flasher_0.84.uf2` (first install over USB), `pico2w_flasher_0.84.bin` (network update: `--pico-fw pico2w_flasher_0.84.bin`). Always use the Pico program and `wyslij_firmware.py` of the same version.

- **External SPI flash** (e.g. W25Q64 on GP4–GP7) with its own file system, self-test and self-repair; stores firmware packages and node logs (several MB of history).
- **Firmware packages on the Pico:** two on external flash. Re-flash without uploading: full install, app-only update (no erase), configuration, OTA. A known-good package can be marked as *sure* and flashed by LoRa (`WGRAJ_PEWNY`). New script options: `--pakiety`, `--z-pakietu`, `--update`, `--oznacz-pewny`, `--odznacz-pewny`, `--downgrade`, `--downgrade-factory`, `--wgrane-wersje`.
- Node configuration inside packages encrypted with a Pico key.
- Several Picos on one channel: `@address COMMAND` / `@* COMMAND`, optional mandatory address.
- Critical LoRa commands can be renamed; the default name then stops working.
- Internet check: MQTT, e-mail and downloads pause while the internet is down.
- E-mail logs: incremental mode, Pico events mail before rotation.
- Faster, tidier web page; page locks before flashing starts.
- Stability: USB core rescue, watchdog restart-loop protection, no dual-core LittleFS access while flashing, free-space ledger in RAM instead of repeated flash scans.
- New wiring schematic (own drawing, MIT).

**Upgrading from 0.56:** settings and events are kept; the node package and logs on internal flash are erased – download logs first. Then download the 0.84 script from the Pico web page.

Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · License: MIT
