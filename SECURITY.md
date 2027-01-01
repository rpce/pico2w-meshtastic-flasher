# Security – Pico2W flasher (version 1.10)

[Polski](SECURITY.pl.md)

## Reporting security issues

If you find a vulnerability, report it via **GitHub → Security → Report a vulnerability** (private report) or in a normal Issue **without details that would allow exploiting it**, asking for contact. In reports and logs never publish: node configuration files (YAML / `.cfg`), `meshtastic --info` output, `.mtpk` packages, passwords, salts, the sand (piasek), the Pico ID or MAC addresses – replace them with example values (e.g. ID `a1b2c3d4e5f6`, salt `00112233445566778899aabbccddeeff`, sand `K3M9QX`).

Only the latest version is supported (1.10, PL and EN builds). Security fixes go into the next releases.

## Signatures, encryption and headers
- **Signed requests.** The page and the script sign requests with a key derived from the password and the salt (HMAC-SHA256), together with the headers (`X-Offset`, `X-Chunk-CRC`, `X-Chunk-SHA`, `X-Total-Size`, `X-Total-CRC`, `X-Target`, `X-Time`) and an increasing counter. A repeated (sniffed) request is rejected. A rejection caused by the counter is retried once by the page, without asking for the password.
- **The password salt is public** (page header, LoRa `SOL`, `--show-settings`) and changes with every password change. The browser and the script remember the salt for a given Pico and warn when it changes (a swapped Pico or a password change).
- **The Pico ID** (12 hex characters) is derived from the chip's serial number, so it cannot be changed in the settings. The script binds the salt to the ID, not to the IP address.
- **The node configuration on the server is encrypted.** The key is derived from the page password and the sand, and an HMAC tag detects any change. The Pico decrypts the configuration only for the time of sending it to the node and deletes it afterwards. Without the password and the sand the file from the server cannot be read. `.mtpk` packages made locally are not encrypted – do not publish them.
- **SHA-256 of the packages in a signed `mtnod.txt`.** The Pico computes SHA-256 while downloading and rejects a package that does not match. An `mtnod.txt` larger than 4 KB is rejected.
- **Page headers:** `Content-Security-Policy`, `X-Frame-Options: DENY`, `X-Content-Type-Options: nosniff`, `Referrer-Policy: no-referrer`, `Cache-Control: no-store`.
- **`WEBPAGE:OFF`** switches the page off in the browser (403 response), while the script keeps working. Less to attack when the page is not needed.
- **LoRa replies with a configurable hop limit** (3 by default) – they go only to the private command channel.
- **Ethernet (W5500-mini, W5100S HAT):** the same protections as Wi-Fi STA (`IP_ALLOWED`).

## Access to the page and the script
- **Forced password change.** As long as the page password (token) or the AP network password is the default one or shorter than 12 characters, the Pico allows only changing passwords. Flashing, downloads and settings changes are blocked.
- **Browser sessions.** An `HttpOnly`, `SameSite=Strict` cookie with a random 128-bit ID from the Pico's hardware generator. On every request the Pico checks both the ID and the IP address used to log in, so a stolen cookie does not work from another address. The session expires after 30 min of inactivity; there is also a Log out button. A password change invalidates all sessions.
- **The script logs in like a browser.** You enter the password once and it is not stored anywhere. The script remembers only the session, separately for every Pico address, in a file readable only by its owner. The session expires after 30 min without use. The script downloaded from the page contains neither the password nor the Pico address.
- **Constant-time password comparison**, so the response time does not reveal how many characters match.
- **Password guessing lockout.** After 5 wrong attempts from one address, a 60 s lockout. Every next lockout lasts twice as long, at most 15 min. The lockout goes to the events and is reported over LoRa. Ongoing lockouts are not pushed out by new addresses. If the lockout table (32 addresses) fills up, every further unknown address is treated as locked out.
- **Allowed address list (`IP_ALLOWED`)** on the home network (Wi-Fi STA and Ethernet), e.g. `192.168.50.*`. An address outside the list is refused without showing the page, and the refusal goes to the events.
- **The Pico AP network** is WPA2-encrypted and serves as emergency access next to the device. The IP filter does not apply to it.

## Firmware and file integrity
- **CRC32 checksums** for every chunk and for the whole package while sending. Before flashing, the Pico checks the package stored in its memory once more. A damaged package is rejected and the node stays untouched.
- **Anti-rollback.** The node and the Pico accept only the same or a newer version. An older one can be flashed only after deliberately enabling the downgrade switch (page or `DOWNGRADE:YES` over LoRa).
  - The switch works once, for 24 h, and is used up before flashing starts.
  - It requires NTP time. Without NTP, e.g. after a restart or power loss, the switch is treated as off – the protection closes rather than opens.
  - When the node does not report its version (e.g. hung), the Pico compares with the last known version stored in the settings.
- **Package upload is bound to the address** that started it. Every chunk has its own CRC and is checked against the password or session. No other address can send in the meantime. An interrupted upload (e.g. Ctrl+C in the script) is released by the Pico after 3 min without a new chunk, and the incomplete file is deleted.
- **Downloads from the internet** (`mtnod.txt`):
  - the file is signed with HMAC-SHA256 using a key made of the page password and a one-time "sand";
  - the sand is 6 characters given in the LoRa command, it is not stored on the server;
  - the `czas=` timestamp prevents slipping in an older, previously valid file;
  - a file without a signature or with a wrong one is rejected;
  - a set with the same or an older timestamp than the last accepted one is rejected.
- **Node firmware is flashed only over USB** from a package checked on the Pico. LoRa never carries firmware; it can only order the download of a signed package.
- **Pico update:** before flashing, the version stored in the `.bin`, the project marker and the checksum are checked.
- **The node configuration in packages on the Pico is encrypted** with the Pico key, already while receiving (every chunk before it is written). External flash is easy to read after desoldering, so node private keys and channel keys are not stored on it in plain text. The key stays in the Pico settings (internal flash).
- **The key for server packages disappears with every Pico update** – on purpose. Old packages stop being valid and new ones must be prepared; a leak of an old file set gives nothing.
- **Interrupted package upload** (e.g. power loss): the incomplete package is deleted at start, the previous one stays unchanged.
- **The built-in script has a SHA-256 checksum** – the start of it is shown in the Pico status line, and the script compares itself with the built-in version when connecting; a modified or damaged script is detected and the original can be downloaded from the Pico page. The Pico recognises the same script in the other language (PL/EN).
- **The Pico program and the node package have separate markers for internet sets** – downloading a Pico program does not invalidate node sets and vice versa.
- **Board check:** the Pico will not flash firmware for a board other than the connected node (build name and hardware model); refused at the start of sending, nothing is deleted. Override only deliberately, for 1 h.

## Uploads from a phone (`/wgraj`)
- The *Upload file* button works only after login, requests are signed like the rest of the page, and the data goes through port 49137 in chunks with checksums.
- The browser builds a package from a Meshtastic file; the Pico checks it the same way as a package from the script (CRC, MD5 of the areas, board check, anti-rollback).
- Port 49137 – LAN or VPN only, never forwarded on the router.

## Node configuration lock
- With the lock on, every change to node settings made outside the Pico (app over BT/Wi-Fi, port 4403, LoRa admin) is reverted to backup A – legitimate changes included.
- Switching on and off over LoRa only with a **one-time TOTP code** (RFC 6238, 30 s, 6 digits – Google Authenticator, Aegis) and the `@Pico` address. Every code works once; after a few wrong codes within a day – a 24 h pause.
- The TOTP key is random and stored in the Pico settings like the mail password – it does not go to the logs or the settings view.

## Logs to your NAS (MQTT / own UDP)
- **HMAC-SHA256 signature** of every message (optional; required with own UDP): a `~H1` line with the Pico ID, key number, an increasing counter and the signature. The collector rejects a bad signature and a counter not greater than the last one (replay).
- **The HMAC key** is pasted on the Pico (64 hex characters), **never shown, exported, logged or sent**; the page shows only "(set)". Generate it on your computer, not with online generators.
- Without reliable NTP time the Pico sends nothing (the signature needs the time).
- The signature does not encrypt the content – logs travel in plain text. **MQTT without TLS only on the LAN or over a VPN**; from the internet use own UDP: the receiver on the NAS stays silent for unsigned datagrams.
- Lines with keys, PSK, passwords and message content are always cut from the traffic, regardless of the filter.
- Details: [docs/LOGS_MQTT_UDP.pdf](docs/LOGS_MQTT_UDP.pdf).

## LoRa commands
- Commands are accepted **only on a private channel with a 256-bit key** (the Pico checks this in the node configuration). On other channels commands are ignored and LoRa reports are off.
- **`NODE_FILTER`** limits command senders to a list of nodes: at least 2, and the sender is added automatically.
- **Protection against forged log lines.** The text of a LoRa message can contain newlines, and in them lines pretending to be the node log. A command is accepted only when all conditions are met:
  - the packet ID and sender match;
  - the packet came on the command channel;
  - the lines did not arrive at the same moment as the content of another message;
  - the command channel is private.
- **Risky commands require the `:YES` confirmation:** `SLEEP_POWMAN`, `RESTART_PICO`, `DOWNGRADE`, `DELETE_PACKAGE`. `INSTALL_SAFE` requires saying what to install (`:FULL`, `:UPDATE`, `:CONFIG`, `:OTA`).
- **Critical commands with their own name.** Eight commands (`UPDATE_INTERNET`, `DOWNLOAD_INTERNET`, `DOWNGRADE`, `INSTALL_SAFE`, `DELETE_PACKAGE`, `OTHER_BOARD`, `NODE_PORT`, `RESTART_PICO`) can be renamed in the settings. A new name disables the default one, and `HELP` and hints show `?` – someone who only knows the manual cannot call such a command.
- **Several Picos on one channel.** An option to require an address (`@address COMMAND`) for commands that change something – a command without an address will not accidentally run on every Pico. Informational commands work without an address.
- Passwords set over LoRa are not written to the logs. **The page password cannot be changed over LoRa.**
- In the EN build the Polish command names still work as aliases.

## Node TCP port 4403 (Meshtastic app / CLI / VCOM)
- Off by default. Switched on for a set time, **at most 7 days**, after which it closes by itself and drops the connection. After a Pico restart it is always off.
- Connections accepted **only from private addresses** (192.168.x.x, 10.x.x.x, 172.16–31.x.x) and from the `IP_ALLOWED` list, one at a time. Every connection, disconnection and refusal goes to the events.
- Firmware flashing is blocked during a session.
- A port that is off is closed – the Pico does not listen on it at all.
- The same applies to ports 4404+ for Wi-Fi nodes in the Pico AP: only for assigned nodes (by MAC), switched on for a set time. Port assignment is always manual (page) – a foreign device in the Pico AP will not get a port from the home network by itself.
- Node port 4403 has no authentication – **enable it only for the time you work**.

## Event trail (forensics)
- Every operation goes to the event log with an NTP date, in the format `[AUDYT] IP_address who OPERATION` (the `[AUDYT]` tag stays the same in both builds, so log tools work with either), where "who" is `page`, `script` or `LoRa !node_id`. For example:
  ```
  [AUDYT] 192.168.50.50 page LOGIN OK
  [AUDYT] 192.168.50.50 script FLASH START
  [AUDYT] 192.168.50.70 page LOGIN ERROR - wrong password (1/5)
  [AUDYT] LoRa !3a4b5c6d COMMAND NODE_PORT
  ```
- Recorded are:
  - logins (successful and failed) and logouts;
  - settings changes, with the names of changed fields (without password values);
  - package uploads, flashing and configuration sending, with the result;
  - resets and restarts, log and script downloads, downgrade;
  - LoRa commands with the sender ID;
  - access refusals and lockouts.
- The log can be downloaded from the page or with the script.
- After a watchdog restart or a CPU hard fault (HardFault) the events contain the code addresses where the Pico stopped. Decode them with `narzedzia/adres.py` and the `.elf` file **of the same build** (the `_elf.zip` files are in Releases). The addresses contain no private data.

## Limitations – things to keep in mind
- **The page runs over HTTP, without encryption.** On the local network the traffic, including the password at login, can be sniffed. **Do not forward ports 80, 4403 or 49137 on your router.** From outside connect only through a VPN.
- **HTTPS downloads do not verify the server certificate**, because the Pico has no certificate store. File integrity comes from the HMAC signature. An eavesdropper can still block the download or see what is being downloaded.
- **Port 4403 has no password**, because the Meshtastic app does not support one. Protection is the time limit, private addresses and the IP list.
- **`.mtpk` packages made locally** (`--save`) are not encrypted – do not publish them. Packages for the server (`--prepare-server`) and packages stored on the Pico are encrypted.
- **MQTT broker passwords:** the password a node uses to log in to a broker through the Pico's MQTT proxy/relay passes only through the Pico's RAM – it is never stored, shown or logged. The broker password for sending logs (MQTT traffic) is stored in the Pico settings like the mail password – never shown or logged.
- **Physical access.** Whoever holds the Pico (BOOTSEL button) can flash any program. RP2350 secure boot is not enabled.
- The strength of the download signature depends on the page password, so use a long, unique password and never paste it anywhere.
- **Do not publish node configuration files** (YAML / `.cfg`) or `meshtastic --info` output – they contain private keys and channel keys. Firmware, `.mtpk` packages, logs, node NVS dumps and the Python environment are not committed either (`.gitignore` excludes them).
- **Logs and mails from the Pico** contain IP addresses, node IDs and the recipient's e-mail address – anonymise them before sharing.

## Rejected
- Hardware keys (YubiKey) and other MFA methods for logging in to the page (TOTP, OTP, OAuth): they need a domain or internet access and a clock, and the Pico often works without internet. TOTP is used only for the LoRa codes of the configuration lock.
- Telegram and tunnels started by the Pico for remote access – remote access only through a VPN.
- Mail server certificate verification: mail goes over TLS (port 465) without certificate verification – use a separate mailbox just for the Pico.
