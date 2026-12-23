**English** | [Bahasa Indonesia](mqtt-contract.id.md)

# MQTT contract

The messages between the HydroSense device and the website. The website must follow this page exactly. It is written from `firmware/HydroSense/jaringan.ino` and `pompa.ino`; if the code changes, this page changes in the same pull request.

**Status (15 December 2026):** in the Wokwi simulation of 12 December 2026, the device connected to the public broker and commands published to its `cmd` topic were received and executed (Serial log). On 15 December 2026 the [web dashboard](web-dashboard.md) was tested against this contract with the firmware in Wokwi and with test messages (see [testing](testing.md#web-dashboard)). On 23 December 2026 the real board used the same topics with the website.

## Broker

| | Device (ESP32) | Website |
|---|---|---|
| Broker | `broker.hivemq.com` (public) | the same |
| Connection | MQTT over TCP, port 1883, no TLS | MQTT over secure WebSocket: `wss://mqtt-dashboard.com:8884/mqtt` |
| Login | none | none |
| Client ID | `<DEVICE_ID>-<hex number from the chip's factory MAC>` | any other unique ID |

`mqtt-dashboard.com` is another name for the same HiveMQ servers, but it only has IPv4 addresses. On mobile data (tested 23 December 2026), the IPv6 addresses of `broker.hivemq.com` were cut off during the TLS handshake, so the website could not connect.

Two clients with the same client ID disconnect each other, so the website must never reuse the device's ID.

The public broker is for supervised tests only: anyone can read these topics and publish commands. See [SECURITY.md](../SECURITY.md).

## Topics

`<DEVICE_ID>` is set in `konfigurasi.h`: `hydrosense-tt48-kel9` on the real device and `hydrosense-tt48-kel9-wokwi` in the simulation.

| Topic | Direction | QoS | Retained | Content |
|---|---|---|---|---|
| `hydrosense/<DEVICE_ID>/data` | device → website | 0 | no | JSON with all readings, every 5 s |
| `hydrosense/<DEVICE_ID>/status` | device → website | 0 for `online`, 1 for `offline` | yes | `online` after connecting; `offline` from the broker (Last Will) |
| `hydrosense/<DEVICE_ID>/cmd` | website → device | 0 | **no** | one command as plain text |
| `hydrosense/<DEVICE_ID>/ack` | device → website | 0 | no | JSON reply to each command |

Never publish a command with the retain flag: the broker would deliver it again every time the device reconnects, and the device would run it again.

The device's MQTT buffer is 512 bytes, for the whole message including the topic. A data message with its topic is about 320 bytes.

## Data message

Topic `hydrosense/<DEVICE_ID>/data`, every 5 seconds while the device is connected. Example, with values like those in the simulation:

```json
{"t_udara":28.4,"rh":71,"t_air":24.0,"tds":682,"tds_mv":1658,"tds_estimasi":0,"level":71,"jarak_cm":12.2,"st":{"tds":0,"suhu":0,"level":0,"total":0},"err":{"sonar":0,"ds18b20":0,"tds":0,"dht":0},"pompa_sir":1,"pompa_isi":0,"mode_sir":0,"mode_isi":0,"isi_gagal":0,"uptime":125}
```

| Field | Type | Unit | Meaning |
|---|---|---|---|
| `t_udara` | number or `null` | °C, 1 decimal | Air temperature (DHT22). `null` when there is no good reading yet or the DHT22 has failed |
| `rh` | number or `null` | %, whole number | Air humidity (DHT22). Same `null` rule |
| `t_air` | number | °C, 1 decimal | Water temperature (DS18B20): the last good reading, 25.0 until the first one |
| `tds` | number | ppm, whole number | Nutrient concentration, corrected for water temperature |
| `tds_mv` | number | mV, whole number | Averaged TDS sensor voltage, useful for calibration |
| `tds_estimasi` | 0 or 1 | | 1 when the DS18B20 has failed and TDS was calculated at 25 °C |
| `level` | number | %, whole number | Tank level: 0 empty, 100 full |
| `jarak_cm` | number | cm, 1 decimal | Last good distance from the sensor to the water |
| `st.tds`, `st.suhu`, `st.level` | 0–2 | | Status of TDS, water temperature and level |
| `st.total` | 0–3 | | Overall status |
| `err.sonar`, `err.ds18b20`, `err.tds`, `err.dht` | 0 or 1 | | 1 = that sensor is marked as failed |
| `pompa_sir`, `pompa_isi` | 0 or 1 | | Circulation / refill pump actually running (1) or stopped (0) |
| `mode_sir`, `mode_isi` | 0–2 | | Pump mode |
| `isi_gagal` | 0 or 1 | | 1 while the ISI GAGAL (refill failed) alarm is on |
| `uptime` | number | s | Seconds since the ESP32 started |

| Code | Status | | Code | Mode |
|---|---|---|---|---|
| 0 | NORMAL | | 0 | Auto |
| 1 | WASPADA | | 1 | On |
| 2 | BAHAYA | | 2 | Off |
| 3 | SENSOR ERROR | | | |

How the website should read it:

- Show `st.total` as the main status. When it is 3, name the failed sensor from `err`.
- When `err.sonar` is 1, `level` and `jarak_cm` are old values (or 0 before the first good reading). Show them as unreliable.
- When `err.ds18b20` is 1, `t_air` is the last good value and `tds_estimasi` is 1.

## Commands

Topic `hydrosense/<DEVICE_ID>/cmd`. The payload is plain text: a command, optionally followed by `#` and a command number chosen by the website, for example `sir:off#12`. The device removes spaces and line breaks around it. Commands are lowercase and must match exactly. Use only letters, digits, `:` and `#`.

| Command | Effect | Rejected when (`alasan` in the reply) |
|---|---|---|
| `sir:auto` | Circulation pump to Auto | never |
| `sir:on` | Circulation pump to On (runs whenever the safety rules allow) | the level sensor has failed (`sensor level error`); the circulation pump is locked by a low level (`level rendah`) |
| `sir:off` | Circulation pump to Off: it stops | never |
| `isi:auto` | Refill pump to Auto | never |
| `isi:on` | Start one refill cycle now, then back to Auto | the level sensor has failed (`sensor level error`); ISI GAGAL is on (`isi gagal, reset dulu`); the level is already 80 % or more (`tandon sudah penuh`) |
| `isi:off` | Refill pump to Off: it stops | never |
| `reset` | Clear the ISI GAGAL alarm | the level sensor has failed (`sensor level error`) |
| anything else | nothing | always (`perintah tidak dikenal`) |

An accepted command takes effect at once; the device does not wait for its next 2-second cycle. Modes live in memory only: after a restart both pumps are in Auto again.

## Reply (ack)

Topic `hydrosense/<DEVICE_ID>/ack`, published right after every command.

```json
{"id":"12","cmd":"sir:off","hasil":"diterima","alasan":"","pompa_sir":0,"pompa_isi":0,"mode_sir":2,"mode_isi":0}
```

A rejected command, sent while the tank was nearly empty and the refill pump was running:

```json
{"id":"13","cmd":"sir:on","hasil":"ditolak","alasan":"level rendah","pompa_sir":0,"pompa_isi":1,"mode_sir":0,"mode_isi":0}
```

| Field | Meaning |
|---|---|
| `id` | The text after `#`, as a string; `""` when none was sent |
| `cmd` | The command as received, without `#` and the number |
| `hasil` | `diterima` (accepted) or `ditolak` (rejected) |
| `alasan` | `""` when accepted, otherwise one of the reasons in the table above |
| `pompa_sir`, `pompa_isi` | Pump states after the command: 1 running, 0 stopped |
| `mode_sir`, `mode_isi` | Pump modes after the command: 0 Auto, 1 On, 2 Off |

Show the user what the reply says, not what the button asked for. The [web dashboard](web-dashboard.md) (flowchart below, Figure 6.4 of the proposal) waits up to 5 seconds for the ack and otherwise shows that the command was not confirmed.

![Website flowchart](images/dashboard.webp)

## Online and offline

When the device connects, it registers a Last Will with the broker: the message `offline`, QoS 1, retained, on `.../status`. It then publishes `online` (retained) on the same topic and subscribes to `.../cmd`. If the device disappears without disconnecting (power cut, WiFi loss), the broker publishes `offline` for it once the connection times out. Because both messages are retained, a website that connects later sees the latest state at once.

That timeout takes a little while, so also watch the data: when no data message has arrived for about 15 seconds (three intervals), treat the readings as stale.
