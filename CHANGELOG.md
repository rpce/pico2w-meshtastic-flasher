# Changelog – Pico2W flasher

The Pico program and the PC script (`send_firmware.py` / `wyslij_firmware.py`) always share the same version number. A letter after the number (e.g. 1.10.a) marks a build with fixes – script and package compatibility is checked by the number alone.

Project idea: Rafał Cichosz (rpc) · Code: Claude Opus 5.5 · Polski: [CHANGELOG.pl.md](CHANGELOG.pl.md)

## [1.10.a] – 2027-01-01
The first release in two languages. Functionally the same code as 1.09, plus the translation and small fixes found in testing.

### Added
- **English version:** the Pico program, web page and script in English. One source produces two binaries – `_PL` and `_EN` (the language is chosen at compile time, not on the page).
- **Script in two languages:** `send_firmware.py` (English) and `wyslij_firmware.py` (Polish). In the English script options and `--set` keys have English names (e.g. `--config-only`, `--set PROTECTION=off`). The script recognises a Pico running the same program in the other language and does not try to "update" itself then.
- **English LoRa commands** in the EN build; the Polish names still work as aliases.
- Data stored earlier in Polish (package description, install history) is shown in English by the EN build.
- Pico replies "busy / upload in progress / buffer busy" are understood by the script and the page in both languages.

### Fixed (1.10.a)
- A version number without a letter was shown with a trailing dot ("1.10.").
- False "NVS empty" alarm when the start of a node log line was lost on USB – the NVS marker is now searched more robustly.
- A few words stayed in Polish on the EN page and in events (thermostat, mail, MQTT, "missing:").

### For people compiling
- `#define JEZYK_EN 0/1` in the `.ino`; both builds at once: `python narzedzia/kompiluj_pl_en.py`.
- The script has one source: `narzedzia/skrypt_zrodlo.py`. `zrob_zasoby.py` generates both script files; editing a generated file by hand stops the build with a message.
- `narzedzia/sprawdz_tlumaczenie.py` finds Polish texts in the code that have no translation.
- Size of 1.10.a: PL 1,040,272 B (112 B free), EN 1,038,096 B (2,288 B free) of 1,040,384 B.

### Known issues
- The PL build has almost no room left – new features only after a new Pico memory layout.
- On some setups (especially a XIAO behind a board with USB PD) part of the node boot log is lost on USB. The Pico recognises this and does not count such boots towards alarms.
- **Auto-repair** – tested (updates, full node erase, settings restore, version and silence guards). Some rare failures (e.g. a radio error, a restart loop caused by a firmware bug) have not happened in practice yet – if they do, the Pico events show what it did. Auto-repair flashes a package to the node only at protection level MAX (a deliberate choice).
- Port 4403 (Meshtastic app over the network) is experimental – writing settings from the app is unreliable. Nodes in the Pico AP (MQTT relay, NTP, multicast) were tested and work.

## [1.09] – 2026-12-26 … 2026-12-30 (builds 1.09.a – 1.09.t)
### Added
- **"Upload file" button on the page (`/wgraj`)** – upload from a phone, no computer needed. The file type is recognised by content: Pico program (`pico2w_flasher_*.bin`), a ready `.mtpk` package from the script, a raw `firmware-*.bin` (update) or `*.factory.bin` (full install) – for Meshtastic files the browser builds the package. A board in the file name different from the node's = refused before sending; warning about a downgrade. Options: "install to the node right after upload" and "do not restore settings from backup".
- **Full install without erasing** when the node's partition table is the same as in the package (MD5 comparison) – settings, keys and node number stay. Fallback plan: region UNSET → settings backup; node not up within 5 min → install with full erase.
- **Node number check** after restoring settings (in Meshtastic 2.8 the number comes from the key): matching → one entry; different → one node restart; still different → entry and a LoRa message.
- **HMAC signature of MQTT traffic** (option, off by default): every message gets a `~H1` signature line, checked by the collector on the NAS. 64 hex character key pasted on the Pico, never shown.
- **Own UDP transport** (option, non-standard): logs as signed UDP datagrams to a receiver on the NAS – the MQTT broker does not have to be reachable from the internet. With UDP on the topic is always `meshlog_net`. HMAC signature required. Protocol: `docs/LOGS_MQTT_UDP.md`.
- **`.bin` size check at compile time** (`narzedzia/rozmiar_bin.py`) – exceeding the limit stops the build; the free space is shown in the build log.
- The node partition layout is remembered after every full install (also for older 2.5.x firmware).
- Chips other than ESP32-S3 (C3/C6 share the same VID:PID) are recognised – the Pico refuses to flash them with a message.

### Changed
- **Node settings restored in the script's order:** owner, channels, config, modules → `security` → `device` → `lora` (region and preset) **always last**, one restart. After a full erase the old node number comes back straight away.
- Empty node flash ("invalid header") → full install from the package right away, without counting restarts or trying the backup.
- After a full install, missing settings files and region on the first boot are not an alarm.
- A node on default settings does not become the reference for the node number.
- Powering up / replugging the node (long absence on USB) is told apart from a watchdog restart.
- Clearer text for a package that contains only the factory image.

### Fixed
- **The USB host resumes receiving from the node after a transfer error** instead of stopping (core patch `cdc_host.c`, 29.12) – fewer truncated boots in the log.
- **Ethernet INT interrupt guard (W5100S):** a masked interrupt (data waiting in the module but not read by the Pico) is detected and re-enabled.
- A hardware USB-Serial/JTAG port that was only briefly silent after DTR is no longer taken as the node disappearing.
- MQTT traffic after a skip in the buffer starts from a full line (no glued halves).
- Page: endless "loading Pico status…" when opened in a new tab; a new tab shows the login straight away.
- Script: clear message when the Pico does not answer or runs another version.

### Removed
- The "Add to home screen" button (did nothing without HTTPS).

## [1.08] – 2026-12-23 … 2026-12-26 (builds 1.08.a – 1.08.zc)
### Added
- **Node configuration lock** (page, script `--set LOCK`, LoRa with a TOTP code): every change to node settings made outside the Pico is reverted to backup A; over LoRa only with a one-time code from a TOTP app (Google Authenticator, Aegis).
- **Auto-repair ladder** enabled, with the lowest priority in the connection arbiter.
- **TCP/UDP socket arbiter:** the Pico has only 5 TCP sockets – permanent connections (MQTT traffic, MQTT proxy, relay, AP ports) give way to the page and mail by priority and come back on their own. Red bar on the page when sockets run short.
- **Catch-up log lines after a break:** after reconnecting, MQTT traffic resends about 10–15 minutes back from a 96 KB buffer.
- **MQTT relay for nodes in the Pico Wi-Fi AP** and MQTT proxy for the node on USB; nodes in the AP assigned to ports 4404–4420 by MAC (up to 8).
- **Multicast in the Pico AP:** groups 239.0.0.69 (Meshtastic 2.8) and 224.0.0.69 (older), shown on the page.
- "Devices in Pico AP" row: IP, node, port, shortened MAC; also assigned nodes that are absent right now.
- Third node reset pulse option: **off** (the Pico does not drive the pin, auto-repair skips that step).
- mDNS on/off option; "mDNS (NAME.local)" field.
- Phone page: "Show salt" button, full-width buttons; before saving settings a list of changed fields; confirmation when switching log collection off.
- Script: library update at most once a day (forced with the update option); retry on "Pico buffer busy".

### Changed
- **Log messages are plain text again** – the technical codes of 1.07.c (`KODY.md`) were removed.
- One owner session per Pico (port 4403 or 440x).
- A page tab in the background does not poll the Pico (no sockets used when nobody is looking).
- lwIP pool patch: the `-D__LWIP_MEMMULT=2` flag.

### Fixed
- Restart loop in "both" + AP mode (mDNS added interfaces too quickly); default route via Ethernet; captive portal redirects to the right address.
- Mail errors in "both" + AP mode (DNS after AP start).
- Watchdog in "nodes in AP" (arbiter mutex was not released).
- After an RTS reset with no byte from USB for about 4 s – USB host restarted at once (the XIAO was losing its boot log).
- `WiFiServer.cpp` no longer panics on a full connection pool (core patch).

## [1.01] – [1.07.c] – 2026-12-13 … 2026-12-23
**1.07.c is an intermediate release – mandatory when moving from 1.00–1.06 to anything newer.** Full description in the 1.07.c release notes.

### New flash layout (1.07)
- The program gets the full 1 MB (1,040,384 B), the big LittleFS 2.875 MB, and Pico settings a separate 128 KB partition at the end of flash. The first boot of 1.07.c moves the settings by itself; the big LittleFS is formatted (logs and packages on the internal flash are lost).

### Status panel
- Traffic-light tiles: Node, Network, Pico, Memory, Protection, Threats; Repairs row; Threats tile with 24 h points in six groups.

### Node auto-repair (beta in 1.07.c)
- Protection levels MIN / MEDIUM / MAX / OFF; detection of restart loops, firmware crashes, radio errors, lost settings, missing firmware, disappearing from USB, runaway transmitting, log silence.
- Ladder: program only → configuration (backup, package) → full install; install limit. Boot pattern learned from 3 good boots. Log texts are only hints – the node's behaviour (USB, API, restarts) decides.
- Node emergency mode, version guard (reverts an unapproved downgrade, restores a stuck OTA after 30 min), every "would have done" judged after 30 min, mail with logs when a repair does not help.

### Node settings backup and protection
- Encrypted backup A (current) and B (safe, after 24 h of calm); compared every hour; unauthorised change → backup A, B, program, full install. Restore from the page, the script and a LoRa command.
- Detection of node access and settings changes (app, local and remote admin, Security section).

### Nodes, logs, network
- Nodes with a software USB port (TinyUSB, e.g. XIAO 2886:0059), USB-UART bridges with auto-reset, node NVS erase, `AWARIA` commands.
- MQTT traffic to your own LAN broker, syslog, log privacy mode, native mDNS, `assert()` handling, page compressed with Zopfli (source in `strona/`).
- Stability fixes: HardFault in the USB interrupt (`hcd_rp2040.c` patch), watchdog when downloading a large log from external flash.

## [1.00] – 2026-12-13 and earlier
First stable release (code identical to 0.97.w). Tested on a Heltec V4 with W5500 (over 3 days without a restart, updates from the internet, downgrade, program-only and full installs), a XIAO ESP32-S3 with the W5100S HAT, two W5500 adapter boards at SPI 10/20/30 MHz, power loss at every stage of flashing, and Pico updates over the network.

The detailed history of versions 0.28 – 1.00 (November – December 2026) is kept in Polish in [CHANGELOG.pl.md](CHANGELOG.pl.md#100--2026-12-13).
