**English** | [Bahasa Indonesia](getting-started.id.md)

# Getting started

From an empty laptop to HydroSense running on the board.

**Status (13 December 2026):** the sketches compile with the versions below, locally and in CI. They have not been uploaded to the real board yet.

## 1. Install Arduino IDE 2

Download Arduino IDE 2 from https://www.arduino.cc/en/software and install it.

## 2. Add the ESP32 board package

1. Open **File → Preferences**. In **Additional boards manager URLs**, add:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Open **Tools → Board → Boards Manager**, search for `esp32`, choose **esp32 by Espressif Systems**, select version **3.3.0**, and click **Install**.

The code is compiled with version 3.3.0 in CI. Keep that version unless the team decides to move on.

## 3. Install the libraries

Open **Tools → Manage Libraries**, search for each name, select the version below, and install it:

| Library | Version | Note |
|---|---|---|
| PubSubClient | 2.8 | MQTT client |
| LiquidCrystal I2C | 1.1.2 | the one by Frank de Brabander |
| DHT sensor library | 1.4.7 | by Adafruit |
| Adafruit Unified Sensor | 1.1.15 | needed by the DHT library |
| OneWire | 2.3.8 | 1-Wire bus for the DS18B20 |
| DallasTemperature | 4.0.3 | DS18B20 readings |

The other libraries (`WiFi`, `HTTPClient`, `WiFiClientSecure`, `Wire`) come with the ESP32 board package.

## 4. Create `rahasia.h`

`rahasia.h` holds the WiFi password and the service tokens. Git ignores it; never commit it.

1. In `firmware/HydroSense/`, copy `rahasia_contoh.h` and name the copy `rahasia.h`.
2. Fill in `WIFI_SSID` and `WIFI_PASSWORD` for the network at the rack. The ESP32 only works with 2.4 GHz WiFi. `WIFI_SSID_2` and `WIFI_PASSWORD_2` are for a backup network, for example a phone hotspot; the device tries the two in turn every 15 seconds until one connects.
3. You can leave the Telegram and Google Sheets values empty. While a value is empty, that feature switches itself off; sensors and pumps are not affected.

**Telegram (optional).** In Telegram, open @BotFather, send `/newbot` and follow the steps; it gives you the bot token. Send `/start` to your new bot (or add the bot to the team group and send `/start` there). Then open `https://api.telegram.org/bot<token>/getUpdates` in a browser: the number after `"chat":{"id":` is the chat id (group ids start with `-`). Put the token in `TELEGRAM_BOT_TOKEN` and the chat id in `TELEGRAM_CHAT_ID`.

**Google Sheets (optional).** See [apps-script/README.md](../apps-script/README.md).

## 5. Open the sketch and choose the board

1. Open `firmware/HydroSense/HydroSense.ino`. The other files in the folder open as tabs.
2. **Tools → Board → esp32 → ESP32 Dev Module** (or **DOIT ESP32 DEVKIT V1**).
3. Connect the ESP32 with a USB cable that carries data, and choose its port under **Tools → Port**.
4. Click **Verify** (✓). It should finish without errors.

If `rahasia.h` does not exist yet, the compiler shows this warning:

```text
#warning "rahasia.h belum dibuat: memakai rahasia_contoh.h, WiFi tidak akan tersambung"
```

That is expected. The sketch still compiles with the template values; only WiFi will not connect. The other warnings you may see come from the libraries and the ESP32 core, not from HydroSense.

## 6. Test the board first with `uji_perangkat`

Do this before the main firmware, and **before the pumps are connected**.

1. Open `firmware/uji_perangkat/uji_perangkat.ino` and upload it.
2. Open **Tools → Serial Monitor**, set **115200 baud** and the line ending **New Line**.
3. Type a number and press Enter:

| Menu | Test |
|---|---|
| 1 | Find the LCD I2C address |
| 2 | Write text on the LCD |
| 3 | Green, yellow and red LED, one second each |
| 4 | Buzzer for one second |
| 5 | Relay 1 (circulation, H4): on for 3 s, then off |
| 6 | Relay 2 (refill, H7): on for 3 s, then off |
| 7 | Read all sensors 10 times: distance, water temperature, TDS voltage, air |

Note the LCD address and the distances; you need them for [calibration](calibration.md). The wiring checks to do before this step are in [hardware](hardware.md#before-connecting-the-pumps).

## 7. Upload the main firmware

1. Write the calibration values into `konfigurasi.h` ([calibration](calibration.md)).
2. Open `firmware/HydroSense/HydroSense.ino` and click **Upload**.
3. Open the Serial Monitor at 115200 baud. You should see `===== HydroSense mulai =====`, then a `[DATA]` line every 2 seconds, and `[WIFI] Tersambung` once the WiFi connects. A `[DATA]` line from the simulation looks like this:

```text
[DATA] Level 71% (jarak 12.2 cm) | Air 24.0C | TDS 682 ppm (1658 mV) | Udara 28.4C 71% | NORMAL | Sirkulasi ON (Auto) | Isi OFF (Auto)
```

## Common problems

| Symptom | Likely cause | What to try |
|---|---|---|
| Upload fails with "Failed to connect" | The ESP32 is not in upload mode | Hold the BOOT button while "Connecting..." is shown; check that the USB cable carries data |
| No port appears | USB driver missing | Install the CP210x or CH340 driver, whichever chip the board has |
| LCD lights up but shows no text | Contrast or address | Turn the blue potentiometer on the LCD module; check the address with menu 1 |
| `SENSOR ERROR`, LCD shows `Cek ULTRASONIK` | H6 wiring, water inside the blind zone, or wrong calibration | Read the raw distance with menu 7; below about 25 cm the sensor cannot see the water |
| Water temperature −127 °C | DS18B20 not read | Check H5 and R3; at start-up the Serial Monitor prints how many DS18B20 it found |
| TDS always 0 | Probe in air or H10 wiring | Put the probe in water and watch the mV value |
| A relay works the wrong way round | Relay polarity | Change `RELAY_AKTIF_LOW` ([calibration](calibration.md)) |
| The ESP32 restarts when a pump starts | 5 V dip or motor spike | Check the 1N4007 diodes and C1; keep pump wires away from signal wires |
| `[WIFI] Terputus` keeps repeating | Wrong name or password, or a 5 GHz network | Check `rahasia.h`; the ESP32 needs 2.4 GHz |
| `[MQTT] ... gagal (kode -2)` | The broker cannot be reached | Some networks block port 1883; try a phone hotspot |
