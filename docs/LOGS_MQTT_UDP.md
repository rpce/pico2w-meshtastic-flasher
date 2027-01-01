# Node logs to your NAS – MQTT and own UDP

[Polski](LOGI_MQTT_UDP.md) · version 1.10

The Pico can send selected node log lines and LocalStats counters live to your server (e.g. a NAS), where they go into a database for network analysis. The option is **off by default** and entirely optional – the Pico works the same without it.

There are two ways to send:

| | **MQTT (standard)** | **Own UDP (non-standard)** |
|---|---|---|
| Where to | a normal MQTT broker (e.g. Mosquitto) | the UDP receiver from the `proxy-mqtt-tcp-udp` package |
| Reachable from | the local network or a VPN | can be the internet – the port stays silent for strangers |
| HMAC signature | optional | **required** |
| Topic | `<root>/!<node ID>/rx` and `…/stat` (root `meshlog` by default) | always `meshlog_net/!<node ID>/rx` and `…/stat` |
| Delivery | TCP session, catch-up lines after a break | none – a lost datagram is gone (like QoS 0) |

## What is sent

- **`rx`** – node log lines after the filter (radio traffic: received and sent packets, receive errors, busy channel etc.).
- **`stat`** – every 5 min the node's LocalStats counters and the Pico's sending counters (sent, lost, catch-up, signature).

Filter (*MQTT traffic: filter mode*, *allowed lines*, *skipped lines*):
- **strict** – only lines matching the allowed list, plus every 200th line of the rest (to notice new messages after a firmware update),
- **loose** – everything except the skipped lines.

Lines with keys, PSK, passwords and message content **are always blocked**, regardless of the filter.

## Settings on the Pico

*Settings → Node traffic and LocalStats to MQTT*:
1. mode: **off** / **MQTT (standard)** / **own UDP**,
2. **broker / receiver** – address with port, e.g. `192.168.50.10:1883` (MQTT) or `my.host.example:1883` (UDP),
3. topic **root** (MQTT only),
4. *MQTT traffic: login* – broker user and password (best a separate account that may only publish `<root>/#`),
5. *MQTT traffic: HMAC signature* – on/off, key number (0–9) and the key: 64 hex characters.

Generate the HMAC key on your computer:

```
python -c "import os;print(os.urandom(32).hex())"
```

You enter the same key on the Pico and in the collector/receiver on the NAS. On the Pico the field then shows only "(set)" – **the key is never shown, exported or logged**. The key number is only a label for key rotation (with one key leave 1). The broker password is stored in the Pico settings like the mail password – never shown or logged.

## HMAC signature

With the signature on, the Pico appends a line at the end of every message:

```
~H1 u=<Pico ID> k=<key number> n=<counter> t=<24 hex characters>
```

- `t` = the first 24 hex characters of HMAC-SHA256 over the bytes: `topic` `\n` `Pico ID` `\n` `n` `\n` `content` (content without the `~H1` line).
- `n = (unix time in seconds << 20) | number within that second` – always grows, also after a Pico restart. The collector rejects an `n` lower than or equal to the last one (replay protection).
- **Without reliable NTP time the Pico sends nothing** (the "signature paused" counter in `stat`).
- The signature protects against forgery, it **does not encrypt** the content – logs travel as plain text.

Only the collector on the NAS checks it (modes: off / monitor / required). The broker checks only the login and permissions.

## Own UDP – datagram format

One message = one UDP datagram:

```
<topic>\n<content>\n~H1 u=<Pico ID> k=<no> n=<counter> t=<signature>
```

- at most **1200 B** per datagram (no IP fragmentation); a longer message is not sent and is counted as "too long". Typically `rx` is about 770 B, `stat` about 830 B.
- no reply, acknowledgement or retry; the UDP socket is opened only for the time of sending,
- the Pico resolves the receiver address at start and every 10 min,
- the counter `n` is shared by MQTT and UDP – switching the mode does not roll it back.

The receiver on the NAS checks the format, a known Pico ID, the signature and a ±15 min time window, and **silently drops** everything else. A valid datagram is published to the broker with the same topic and content. To an internet scanner the port looks closed.

### Test vector (fictional values)

Key: bytes `00 01 02 … 1f` (hex `000102…1f`), Pico ID `a1b2c3d4e5f6`.

```
meshlog_net/!a1b2c3d4/stat
{"tx":12,"rx":345,"dupe":6,"uid":"a1b2c3d4e5f6"}
~H1 u=a1b2c3d4e5f6 k=1 n=1853070350745600 t=5af49a8731d59af5b20bf4f3
```

Signed bytes: `meshlog_net/!a1b2c3d4/stat\na1b2c3d4e5f6\n1853070350745600\n{"tx":12,"rx":345,"dupe":6,"uid":"a1b2c3d4e5f6"}`. `k` is not part of the signature.

## NAS server – `proxy-mqtt-tcp-udp` (optional)

The release includes `proxy-mqtt-tcp-udp_1.1.zip`: Mosquitto (TCP) and a UDP receiver in Docker containers, with a step-by-step guide (PDF inside, in Polish) and the protocol specification.

> **This is an example** – a Portainer stack running on the author's Asustor NAS (ADM, folders `/volume1/Docker/...`, container isolation with nftables). On another NAS or server you need to adapt paths, the user and the isolation method.

Default package ports: **UDP 1883** (datagrams from the Pico), **TCP 51883** (broker for Picos on the internet in MQTT mode), **TCP 51884** (LAN only – your main Mosquitto connects here). Copy the `*.przyklad` (example) files without ".przyklad" and enter your own passwords and keys – never paste them anywhere.

## Example: MikroTik – UDP port forwarding

Example for RouterOS 7: NAS `192.168.50.4`, datagrams from the internet on UDP 1883, interface list `WAN`. The limit protects the receiver from a flood of datagrams from one address.

```
/ip firewall nat
add chain=dstnat in-interface-list=WAN protocol=udp dst-port=1883 \
    action=dst-nat to-addresses=192.168.50.4 to-ports=1883 comment="Pico logs UDP"

/ip firewall filter
add chain=forward in-interface-list=WAN protocol=udp dst-address=192.168.50.4 dst-port=1883 \
    connection-nat-state=dstnat dst-limit=20/1s,40,src-address/1m \
    action=accept comment="Pico logs UDP - per-address limit"
add chain=forward in-interface-list=WAN protocol=udp dst-address=192.168.50.4 dst-port=1883 \
    connection-nat-state=dstnat action=drop comment="Pico logs UDP - over limit"
```

- Move the `filter` rules **before** the general rule dropping WAN traffic (and before "accept established" if you want the limit to apply to every datagram).
- Pico with a fixed public address? Add `src-address=` or an address list – then nobody else even reaches the receiver.
- The external port can differ from 1883 (e.g. `dst-port=51900 … to-ports=1883`) – then enter `address:51900` on the Pico.
- **Do not forward** the Pico page port (80), the node port (4403), syslog or the LAN broker – these stay on the local network or behind a VPN.

### First line of defence – raw rules

Rules in `/ip firewall raw` work before connection tracking, so a flood of datagrams does not load the router. Example with a separate `udp1883` chain:

```
/ip firewall raw
add action=jump chain=prerouting in-interface-list=WAN protocol=udp dst-port=1883 \
    jump-target=udp1883 comment="Pico logs UDP"
add action=drop chain=udp1883 packet-size=1229-65535 comment="too big (the gateway takes max 1200 B anyway)"
add action=return chain=udp1883 dst-limit=30,60,src-address/1m comment="within the limit, continue normally"
add action=drop chain=udp1883 comment="over the limit"
```

- `packet-size` counts the whole IP packet, including the IP (20 B) and UDP (8 B) headers. A Pico datagram has at most 1200 B of content, i.e. a packet of up to 1228 B – so we drop from **1229**. A threshold of 1201 would lose valid messages with 1173–1200 B of content.
- `dst-limit=30,60,src-address/1m` – up to 30 packets per second from one address, briefly up to 60; above the limit the packet is dropped.
- The forwarding (`dst-nat`) and the `filter` rules stay as above – raw does not forward anything.

## Security in short

- MQTT without TLS → LAN or VPN only. From the internet – own UDP with a signature.
- Treat the HMAC key like a password: generate it on your computer, paste it into the Pico and the collector, nowhere else.
- The logs contain node IDs and transmission times – keep the NAS database private.
- Before publishing screenshots or logs remove the Pico ID, salt, keys and addresses.
