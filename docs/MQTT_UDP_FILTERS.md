# Filter for logs sent over MQTT / UDP

🇵🇱 [Wersja polska](FILTRY_MQTT_UDP.md)

The Pico can send node log lines to your server: to an MQTT broker or over signed UDP (transport described in [LOGS_MQTT_UDP.md](LOGS_MQTT_UDP.md)). A node writes a lot into its log, and network analysis needs only part of it. **The filter decides which lines go out.** It works the same way for MQTT and UDP.

The filter applies only to the `rx` topic (log lines). The `stat` message every 5 minutes is always sent.

## In short

- There are **two lists**: *allowed lines* (always go out) and *skipped lines* (never go out).
- There is a **filter mode**:
  - **strict** (default): only allowed lines go out, plus every 200th of the rest as a sample;
  - **loose**: everything goes out except skipped lines.
- An empty list means the **default list** (below). A single `-` means an **empty list**.
- Keys, PSK, passwords and text message content are **always blocked**. The filter cannot turn this off.

## Defaults

| Setting | Default |
| --- | --- |
| Traffic to server | off (until you enter a broker or receiver address) |
| Filter mode | **strict** |
| Allowed lines | default list (below) |
| Skipped lines | default list (below) |
| Topic root (MQTT) | `meshlog` (with UDP always `meshlog_net`) |
| HMAC signature | off (required with UDP) |

**Default allowed lines**, the radio measurements network analysis needs:

```
Lora RX;Started Tx;decoded message;REPEATSCALE;updatePosition LOCAL;RX preamble stale;RX header err;busyRx
```

| Fragment | What line it is |
| --- | --- |
| `Lora RX` | received frame (SNR, RSSI) |
| `Started Tx` | the node started transmitting |
| `decoded message` | decoded packet (from whom, type, hop) |
| `REPEATSCALE` | decision to relay |
| `updatePosition LOCAL` | the node's own position |
| `RX preamble stale` | frame too weak or collided |
| `RX header err` | frame header error |
| `busyRx` | channel busy when trying to transmit |

**Default skipped lines**, noise with no value for analysis:

```
enqueue for send;Completed sending;Forwarding to phone;Routing sniffing;Delivering;handleReceived;Use AES;Expand short PSK;Use channel;Packet RX:;Sort took;Battery;Heap;MemAudit;Map report;WiFi;Wi-Fi;Screen;Opening /prefs;Save /prefs;WarmStore;Rehydrated;Node status update
```

## How the Pico decides on each line

1. **Is it a node log line?** The Pico's own entries never go out.
2. **Hard block.** The line contains `aes key`, `psk`, `public key`, `private key`, `privkey`, `admin key`, `passkey`, `password` or `haslo`, case ignored. It doesn't go out and is counted as *blocked*.
3. **Matches the allowed list?** It goes out, even if it also matches the skipped list. Allowed takes priority.
4. **Matches the skipped list?** It doesn't go out.
5. **The rest:**
   - in **strict** mode every 200th line goes out (sample), the others are skipped;
   - in **loose** mode it goes out.
6. **Text message content is cut.** From a line with `msg=` only the part before the content goes out.

**Why a sample every 200th line?** After a Meshtastic firmware update new messages can appear. The sample lets you notice them on the server and add them to the lists if needed, without flooding it with everything.

## How to set your own lists

**Writing rules:**
- A list is **text fragments separated by a semicolon** `;`. A line matches if it contains any fragment.
- **Case matters:** `Lora RX` is not the same as `lora rx`.
- Spaces inside a fragment count, so don't put spaces around `;`.
- Single fragment: max. 63 characters (a longer one is ignored). Whole list: max. 500 characters.
- **Your list replaces the default one completely.** If you want the default plus something of your own, copy the default and add your fragments.
- An empty field restores the default list. A single `-` gives an empty list.

Copy fragments from real node log lines: on the Pico page (live node log) or from a downloaded log (`--logs`).

### On the Pico page

*Settings → Node traffic and LocalStats to MQTT*:
- **MQTT traffic: filter mode:** *strict* or *loose*;
- **MQTT traffic: allowed lines:** fragment list;
- **MQTT traffic: skipped lines:** fragment list.

Save the settings. The change works right away, no restart needed.

### With the script

| Setting | EN script (`send_firmware.py --set`) | PL script (`wyslij_firmware.py --ustaw`) |
| --- | --- | --- |
| filter mode | `TRAFFIC_MODE=STRICT` / `TRAFFIC_MODE=LOOSE` | `RUCH_TRYB=SCISLY` / `RUCH_TRYB=LUZNY` |
| allowed lines | `TRAFFIC_PASS="…"` | `RUCH_PRZEPUSC="…"` |
| skipped lines | `TRAFFIC_FILTER="…"` | `RUCH_FILTR="…"` |

`--show-settings` (PL: `--pokaz-ustawienia`) shows the current values. Always put text with spaces and semicolons in quotes.

## Examples

**1. Keep the defaults.** For network analysis (who hears whom, SNR, channel use) the defaults are chosen for you and usually need no change.

**2. Add telemetry lines to the allowed list.** Copy the default list and add a fragment:

```
py send_firmware.py --set "TRAFFIC_PASS=Lora RX;Started Tx;decoded message;REPEATSCALE;updatePosition LOCAL;RX preamble stale;RX header err;busyRx;Telemetry"
```

**3. Received frames only, nothing else** (least data):

```
py send_firmware.py --set TRAFFIC_MODE=STRICT --set "TRAFFIC_PASS=Lora RX"
```

The sample of every 200th line of the rest still goes out, which helps you catch changes after a firmware update.

**4. Almost the full log for diagnosis** (lots of data, only for a short time):

```
py send_firmware.py --set TRAFFIC_MODE=LOOSE --set TRAFFIC_FILTER=-
```

Everything goes out except the hard block. After diagnosis go back to the defaults:

```
py send_firmware.py --set TRAFFIC_MODE=STRICT --set "TRAFFIC_FILTER="
```

**5. Loose mode, but without battery and screen lines:**

```
py send_firmware.py --set TRAFFIC_MODE=LOOSE --set "TRAFFIC_FILTER=Battery;Screen"
```

With the PL script the same example reads: `py wyslij_firmware.py --ustaw RUCH_TRYB=LUZNY --ustaw "RUCH_FILTR=Battery;Screen"`.

## How to check that the filter works

The `stat` message (every 5 min) contains counters:

| Field | Meaning |
| --- | --- |
| `linie` | how many lines were sent |
| `filtr_pominiete` | how many lines the filter dropped |
| `filtr_probki` | how many samples of the rest were sent (strict mode) |
| `zablokowane` | how many lines the hard block stopped (keys, passwords) |
| `utracone_B` | how many log bytes were lost before they could go out (connection gap) |

**How to read them:**
- `filtr_probki` grows and the samples on the server show interesting new lines? Add their fragments to the allowed list.
- `linie` barely moves? The allowed list is probably too narrow or has a typo (case matters!).
- `utracone_B` grows? The link can't keep up. Narrow the filter.
