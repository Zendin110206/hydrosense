**English** | [Bahasa Indonesia](architecture.id.md)

# Architecture

How the firmware is organized and what it does, second by second.

**Status (13 December 2026):** the behavior below is taken from the code in `firmware/HydroSense/` and was checked in the Wokwi simulation ([testing](testing.md)). It has not been tested on the real device yet.

![Block diagram: inputs, ESP32, outputs and cloud services](images/overview.webp)

*The block diagram shows one 2-channel relay module. The build uses two single-channel relay modules, on GPIO 23 and 25.*

## Data flow

Sensors → ESP32, which checks the readings, decides one status and controls the pumps → local indicators (LCD, LEDs, buzzer) and the network (MQTT to the website, Telegram, Google Sheets).

Pump safety is decided on the ESP32 alone. It does not depend on WiFi, the broker or the website.

## Firmware files

The firmware is one Arduino sketch split into tabs. Arduino IDE joins the tabs into one program when it compiles. Names and comments in the code are in Indonesian, the team's working language.

| File | Job |
|---|---|
| `HydroSense.ino` | Libraries, shared variables, `setup()` and `loop()` |
| `konfigurasi.h` | Every number that may change: pins, calibration, status limits, pump rules, intervals, MQTT broker |
| `rahasia_contoh.h` | Template for `rahasia.h` (WiFi, Telegram, Google Sheets). `rahasia.h` is never committed |
| `sensor.ino` | Reads the four sensors and checks that the readings make sense |
| `status.ino` | Decides NORMAL, WASPADA, BAHAYA or SENSOR ERROR |
| `pompa.ino` | Controls both pumps with their safety rules and runs commands from the website |
| `tampilan.ino` | LEDs, buzzer, LCD pages and the Serial summary line |
| `jaringan.ino` | WiFi, MQTT, incoming commands and replies (ack) |
| `layanan.ino` | Telegram and Google Sheets, sent by a background task |

## Start-up (`setup()`)

1. Both relay pins are set to OFF before they become outputs, so a pump cannot run for a moment while the ESP32 starts or resets. ESP32 Arduino core 3.x ignores `digitalWrite()` before `pinMode()`, so the firmware first writes the OFF level straight to the GPIO register with `gpio_set_level()`.
2. Serial (115200 baud), LCD, LEDs, buzzer and sensors are prepared.
3. WiFi and MQTT start connecting. `setup()` does not wait for them.
4. The background task for Telegram and Google Sheets starts.

## The loop

`loop()` never waits. Each job checks the clock (`millis()`) and runs only when its interval has passed. The intervals are in section 9 of `konfigurasi.h`.

| When | What |
|---|---|
| Every 2 s | Read sensors → decide status → control pumps → print one `[DATA]` line → queue a Telegram message if the status changed |
| Every 3 s | Show the next LCD page |
| Every pass | Update the LEDs and buzzer (they blink in 0.5 s steps); keep WiFi and MQTT alive; handle incoming commands |
| Every 5 s | Publish the data message (only while connected) |
| Every 60 s | Queue one row for Google Sheets (only when `SHEETS_URL` is set) |

The LCD shows three pages in turn: TDS, water temperature, level and status (or `SENSOR ERROR` and `Cek <sensor>`); air temperature, humidity and the WiFi/MQTT state; both pumps with their modes.

![Main program flowchart](images/main-loop.webp)

## Reading the sensors

- **Level (JSN-SR04T).** Three measurements 60 ms apart; the middle one (median) is used, so a single odd echo is ignored. Distance = echo time in µs ÷ 58. The reading is accepted only between the full and empty distances (plus a tolerance). Level % = (empty − distance) ÷ (empty − full) × 100.
- **Water temperature (DS18B20).** The firmware asks for a new measurement and collects it in the next cycle, two seconds later, so it never waits the 750 ms the sensor needs. −127 °C (not connected), 85 °C (power-on value) and anything outside 0–50 °C are rejected.
- **TDS (SEN0244).** 20 samples with `analogReadMilliVolts()`, which uses the ESP32's factory ADC calibration, averaged. Readings above 2400 mV are rejected; the sensor's output range is 0–2.3 V. The voltage is corrected to 25 °C, V25 = V ÷ (1 + 0.02 × (T − 25)), and converted with the DFRobot formula: TDS = (133.42 × V25³ − 255.86 × V25² + 857.39 × V25) × 0.5 × K, where K is the calibration factor. If the DS18B20 has failed, T = 25 °C and the value is marked as an estimate. A reading of 0 V is not treated as a fault: very clean water really is close to 0.
- **Air (DHT22).** Temperature and humidity, for information only.

A sensor is marked as failed only after **three failed readings in a row** (about 6 seconds). One bad reading is treated as noise, and the last good value is kept. The level sensor also counts as failed until its first good reading after start-up.

## Status

Each parameter gets NORMAL, WASPADA (warning) or BAHAYA (danger). The limits come from Table 4.1 of the proposal and live in section 6 of `konfigurasi.h`.

| Parameter | NORMAL | WASPADA | BAHAYA |
|---|---|---|---|
| TDS (ppm) | 400–700 | 350 to under 400, or over 700 up to 750 | under 350 or over 750 |
| Water temperature (°C) | 15–26 | over 26 up to 28 | under 15 or over 28 |
| Tank level (%) | 50 or more | 15 to under 50 | under 15, or the ISI GAGAL alarm is on |

The overall status is the worst of the three. **SENSOR ERROR** overrides all of them when the level sensor, the DS18B20 or the TDS sensor has failed. The DHT22 is information only: if it fails, the LCD shows `DHT ERR` and the data says so, but the status does not change.

| Status | LEDs | Buzzer | LCD first page |
|---|---|---|---|
| NORMAL | green | off | values and status |
| WASPADA | yellow | off | values and status |
| BAHAYA | red | beeps on and off every 0.5 s | values and status |
| SENSOR ERROR | red, blinking | off | `SENSOR ERROR` and `Cek <sensor>` |

## Pump control

Each pump has a mode: Auto, On or Off. The modes start in Auto and change only by command. The safety rules apply in every mode.

**Circulation pump** (feeds the NFT pipes):

- It is OFF and locked when the level drops under 15 %, and unlocked again only at 25 % or more. The gap stops the pump from switching on and off while water from the pipes flows back into the tank after a stop.
- When unlocked it runs in both Auto and On; Off always stops it. In practice, On and Auto behave the same for this pump.
- It is OFF whenever the level sensor is not trusted.

![Circulation pump flowchart](images/circulation.webp)

**Refill pump** (moves water from the reserve tank):

- A cycle starts when the level is under 30 % (or on the command `isi:on`) and ends at 80 %.
- During a cycle the water must rise at least 2 cm in every 90-second window, and the whole cycle may last at most 10 minutes. Otherwise the pump stops and the **ISI GAGAL** (refill failed) alarm stays on until a `reset` command. Likely causes: the reserve tank is empty, a hose came loose, or the pump failed.
- `isi:on` runs one cycle and then returns to Auto. Off always stops the pump. It never runs while the level sensor is not trusted or the alarm is on.

![Refill pump flowchart](images/refill.webp)

The 25 % recovery level, the 2 cm rise and the 10-minute limit are starting values. They must be set again from measurements on the real rack ([calibration](calibration.md)).

Commands cannot bypass these rules. For example, `sir:on` is rejected while the circulation pump is locked, and `isi:on` is rejected during ISI GAGAL. Every command gets a reply with the reason ([MQTT contract](mqtt-contract.md)).

## Background sender: Telegram and Google Sheets

An HTTPS request can take a few seconds. So that `loop()` never waits for one, Telegram messages and Sheets rows go into a queue (up to 6 items) and a small FreeRTOS task on core 0 sends them one by one. When WiFi is down, the task waits up to 60 seconds per item and then drops it. When the queue is full, new items are dropped. A token or address left empty in `rahasia.h` switches that service off.

Telegram gets a message whenever the overall status changes, including the return to NORMAL. The same status is announced at most once every 10 minutes.

## Without network

Sensors, status, LEDs, buzzer, LCD and both pumps keep working without WiFi or the broker. The firmware tries WiFi again every 15 seconds and MQTT every 5 seconds. While disconnected, data messages are skipped, and queued Telegram and Sheets items are dropped after 60 seconds. When the device disappears without saying goodbye, the broker publishes `offline` for it (Last Will).

## Known limitations

- An MQTT connection attempt blocks `loop()` while it runs: usually briefly, but on a poor network it can take several seconds. Sensor reading and pump control continue right after it. The relays keep their last state meanwhile.
- The ISI GAGAL alarm and the pump modes are kept in memory only. A restart clears the alarm and puts both pumps back in Auto.
