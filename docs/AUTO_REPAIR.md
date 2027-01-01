# Node auto-repair – how the Pico looks after the node

[Polski](AUTONAPRAWA.md) · version 1.10

The Pico sits next to the node all the time: it hears its log on USB, asks it questions over the API and sees when the node disappears or restarts. Auto-repair is a set of "guards" that draw conclusions from these observations and – when needed – repair the node by themselves. Everything they do goes to the **Pico events** and to the page (the *Repairs* row, the *Protection* and *Threats* tiles).

## The main rule

**The node's behaviour decides about a repair, not the texts in its log.** The node drops off USB, does not answer over the API, restarts over and over – these are facts. Meshtastic log texts change between versions, so they can at most **pause** a repair (e.g. "OTA in progress"), but never start one.

## Protection levels

Set in *Settings → Auto-repair* (or `--set PROTECTION=…`, LoRa `PROTECTION:…`).

| Level | What the Pico does |
|---|---|
| **OFF** | repairs nothing; emergency mode only raises an alarm |
| **MIN** | only records what it would have done ("would have done…") – good for a start, to see how the Pico judges your node |
| **MEDIUM** (default) | USB restart, node reset (RTS), pulse on the reset pin, settings restore from the backup, full install of an empty node |
| **MAX** | additionally flashes a package to the node: program only, configuration, full install |

Auto-repair flashes a package only at MAX – a deliberate choice. Install limit: one; the next only after clicking *Unblock* (or at most once a day – your choice).

## What the Pico detects

- **Restart loop** – 3 unplanned boots within 30 min. The Pico reads the boot reason from the first ESP-ROM line (`rst:`); announced restarts (after a settings change, after flashing) do not count.
- **Firmware crashes** – a second crash within 30 min.
- **Lost settings** – region UNSET confirmed over the API.
- **Empty node** – no program ("No bootable app partitions", "invalid header: 0xffffffff") → full install from the package straight away.
- **Silent node** – on USB, but 3 API questions 10 min apart get no answer.
- **Log silence** – 15 min without a single line.
- **Dropping off USB** – 3 times in 10 min: record and LoRa message (usually the cable or power).
- **LoRa radio error** and **runaway transmitting** – record and points in the *Threats* tile.

**Boot pattern:** for every firmware version the Pico learns what a correct node boot looks like (3 good, natural boots). After a Meshtastic update it learns again, so there are no false alarms. The *Learn again* button clears the pattern.

## The repair ladder

The Pico does not start with the heaviest step. It goes one by one and after each step watches for 10 minutes whether it helped:

1. **USB host restart**, then **RTS reset**, then **pulse on the reset pin** (node guard, at most 3 times a day).
2. **Program only** from the package – node settings stay.
3. **Configuration** – first from the settings backup, then from the package.
4. **Full install** from the package (and the settings backup after it).

Steps the package does not contain are skipped. Lost settings start at step 3, an empty node at step 4. The result of every repair: **HELPED** or **DID NOT HELP** (then a LoRa message and a mail with logs).

## Safety catches – when the Pico does not repair

- during the first 30 min after the Pico starts (records only),
- until the node has worked correctly at least once (1 h or a successful install from the Pico) – only then is auto-repair armed,
- while you are working: OTA from the app, a session on port 4403, 10 min after your operation, up to 24 h after a factory reset you ordered,
- while another repair is running – the **arbiter** keeps order: only one mechanism repairs at a time, first emergency mode, then settings protection, version guard, silence guard, and the ladder last.

The Pico judges every "would have done" after 30 min: the problem went away by itself or persisted. This lets you check auto-repair at level MIN before giving it a free hand.

## Version guard

- A firmware downgrade made outside the Pico (e.g. from a phone) without the **DOWNGRADE** approval (valid 24 h) → after 10 min of stable operation the Pico flashes the program only from the package back.
- **Stuck OTA** from a phone (node stuck in the loader): after 30 min the Pico restores the program from the package. Tested on Heltec V4 and XIAO.
- Want to go lower on purpose from your phone? First enable DOWNGRADE on the Pico (page or LoRa), otherwise the guard restores the higher version.

## Node settings backup and protection

- The Pico reads the node settings over the API and keeps them **encrypted with the Pico key**: **backup A** (current) and **backup B** (safe – an A that survived 24 h of calm operation). The page shows only section counts, version and size – never the contents.
- Every hour (and 2 min after your session) the Pico compares the settings with the backup. **Legitimate change** (your session) → new backup A. **Change without legitimate access** → entry, points, LoRa and the ladder: backup A → backup B → program only → full install with B.
- Manual restore: *Restore from backup A* / *Restore from trusted B* buttons, script `--restore-backup [--safe]`, LoRa `RESTORE_BACKUP:YES|SAFE|FORCE`.
- *Accept current settings* stores the current node state as the new backup.

### Restore order – always the same

Settings go back to the node in the script's order: owner, channels, config, modules → `security` (keys) → `device` (role) → **`lora` (region and preset) always last**, after the program has been flashed, one restart. A region set too early makes a node without its key generate a new one – and in Meshtastic 2.8 **the node number comes from the public key**. Thanks to this order the old node number comes back after a full erase.

After a restore the Pico checks the node number: matching → one entry; different → one node restart; still different → entry and a LoRa message.

## Configuration lock

An option for nodes whose settings nobody may change: **every** change made outside the Pico is reverted to backup A (checked every few minutes). Switching on and off: the page, script `--set LOCK=…`, LoRa `@Pico LOCK:ON 123456` / `LOCK:OFF 123456` – over LoRa only with a one-time code from a TOTP app (Google Authenticator, Aegis etc.). After a few wrong codes within a day – a 24 h pause.

## Node emergency mode

When the node does not start its program (restart loop, download mode, no program), the Pico enters emergency mode: **all other procedures stop** and the Pico leads the node step by step up to a full install. After a full install without configuration, Bluetooth gets a fixed PIN and the settings backup comes back 90 s after the boot. Status: LoRa `FALLBACK`, abort: `FALLBACK:STOP`.

## Full install without erasing

Before a full install the Pico compares the node's partition table with the package (MD5). Matching → install **without erasing**: settings, keys and node number stay. Different → full erase. Fallback plan: region UNSET after the install → settings backup; node not up within 5 min → install with full erase.

## Erasing the node NVS

NVS is a small area with Bluetooth pairings and OTA state (Meshtastic settings live elsewhere). Old BT data can hang the node boot after a version change. Erase: *Erase node NVS* button, script `--erase-nvs`, LoRa `ERASE_NVS:YES` (now) or `ERASE_NVS:INSTALL` (at the next install).

## The "Threats" tile

The tile adds up points from the last 24 h in six groups. Every suspicious event adds points to its group; after 24 h they expire hour by hour. "0/10" is the sum, 10 is the threshold.

| Group | Points for |
|---|---|
| Restarts/crashes | unplanned restart 1; firmware crash 2; RAM/LittleFS error 2; node connected but sends nothing for 15 min 2 |
| Radio | radio start error 2; 3 h without a received packet when usually ≥ 5/h 2 |
| Configuration | change from an unknown source 5 (8 for an important section, e.g. Security); factory reset ordered on the node 5; lost settings 3 |
| Foreign access | rejected admin command 3; foreign API client on the node's USB 2; change without legitimate access 5 |
| Transmitting | runaway transmitting 3; "barrel organ" (too many own transmissions per hour) 3 |
| Power | Pico start after a power loss 1 |

From 6 points – an event entry broken down by group; from 10 points – a "reaction threshold" entry and a LoRa message (at most once a day). **Points repair nothing** – they show how nervous the day was. The guards do the repairing, by their own rules.

## Test status

Tested: updates, stuck and reverted OTA, silence guard, full node erase and backup restore with the number check, install of an empty node, settings protection with the backup ladder, configuration lock with TOTP codes, several Picos running for many days without false alarms.

Some rare failures (e.g. a radio error, a restart loop caused by a firmware bug) have not happened in practice yet. If they do, the Pico events show step by step what the Pico did – send them (without private data) in a bug report.
