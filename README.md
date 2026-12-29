# HydroSense

ESP32 monitoring and control for an NFT hydroponic system.

[![CI](https://github.com/Zendin110206/hydrosense/actions/workflows/ci.yml/badge.svg)](https://github.com/Zendin110206/hydrosense/actions/workflows/ci.yml) [![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**English** | [Bahasa Indonesia](README.id.md)

## What it does

HydroSense watches the nutrient tank of a two-tier NFT (nutrient film technique) rack for lettuce. An ESP32 reads four sensors every 2 seconds and decides one status. It switches two 12 V pumps with safety rules that also apply to manual commands, shows the result on an LCD, LEDs and a buzzer, and sends data over MQTT to a web dashboard, alerts to Telegram, and a history row to Google Sheets. Pump safety runs on the ESP32 itself and keeps working without internet.

HydroSense does not measure pH; the team checks pH and adds nutrients by hand.

![Block diagram: sensors, ESP32, outputs and cloud services](docs/images/overview.webp)

## Features

- **Measurements:** nutrient concentration (TDS in ppm, corrected for water temperature), water temperature, tank level, air temperature and humidity.
- **Status:** NORMAL, WASPADA (warning), BAHAYA (danger) or SENSOR ERROR, taken from the worst parameter.
- **Pump control with safety in every mode:** the circulation pump locks below 15 % and unlocks from 25 %; the refill pump runs from 30 % to 80 %, must raise the water 2 cm in every 90 s and stops after 10 minutes at most. Each pump has the modes Auto, On and Off, and On cannot bypass the safety rules.
- **Local indicators:** 16 × 2 LCD with three pages, green / yellow / red LEDs, buzzer.
- **MQTT:** data every 5 s, pump commands from the website, and a reply (ack) to every command.
- **Web dashboard (PWA):** live readings and statuses, pump control that shows the device's reply, live and history charts, and CSV download; installable on a phone. See [docs/web-dashboard.md](docs/web-dashboard.md).
- **Telegram alerts** when the status changes, and **Google Sheets** logging every 60 s.
- **Sensor fault detection:** three failed readings in a row mark a sensor as failed. That means SENSOR ERROR for the level, water temperature and TDS sensors, and only a warning for the DHT22. A failed level sensor stops both pumps.
- **Wokwi simulation** of the same firmware.

## Project status (29 December 2026)

- **Compiled:** all three sketches, for ESP32 Dev Module and DOIT ESP32 DEVKIT V1 with pinned versions, locally and in CI.
- **Simulated:** Wokwi scenarios A–H on 12 December 2026 ([results](docs/testing.md)).
- **First run on the real board:** on 23 December 2026, on USB power, the sensors, LCD, alarms, relays, WiFi and website worked together ([results](docs/testing.md#first-run-on-the-real-board-23-december-2026)). The pumps, the 12 V supply and the tests U1–U15 are still open.
- **Website:** built in [`web/`](web/) and tested in a browser on 15 December 2026 with the firmware in the Wokwi simulation and with test messages, and on 23 December 2026 with the real device. The history section is connected to the deployed Google Sheet and Apps Script web app (verified in a browser on 29 December 2026); continuous logging from the ESP32 waits for test U13. Address once published: https://zendin110206.github.io/hydrosense/. Guide: [docs/web-dashboard.md](docs/web-dashboard.md).

## Hardware at a glance

| Part | ESP32 pin |
|---|---|
| JSN-SR04T ultrasonic sensor (tank level) | TRIG 26, ECHO 27 (through a 1 kΩ / 1.8 kΩ divider) |
| DS18B20 (water temperature) | 13 (4.7 kΩ pull-up) |
| DFRobot SEN0244 TDS sensor | 34 (ADC1) |
| DHT22 (air temperature and humidity) | 4 |
| 16 × 2 I2C LCD | SDA 21, SCL 22 |
| Green / yellow / red LED | 16 / 17 / 32 |
| Buzzer, through a 2N2222 transistor | 33 |
| Relay 1, circulation pump / relay 2, refill pump | 23 / 25 |

A 12 V 5 A adapter powers the pumps and the board. An LM2596 module makes 5 V for the ESP32, relays, LCD, ultrasonic sensor and buzzer; the ESP32 supplies 3.3 V to the DHT22, DS18B20 and TDS sensor. Parts, power and board headers: [docs/hardware.md](docs/hardware.md).

## Repository layout

```text
firmware/HydroSense/     main ESP32 firmware: one Arduino sketch, one tab per job
firmware/uji_perangkat/  on-site test menu for the board
apps-script/             Google Apps Script that writes rows to Google Sheets
simulation/wokwi/        Wokwi circuit and the generated simulation sketch
tools/                   script that builds the Wokwi sketch from the firmware
web/                     web dashboard (PWA): plain HTML, CSS and JavaScript, no build step
docs/                    guides in English and Indonesian, with images
.github/                 CI workflow, templates, Dependabot
```

## Quick start

1. Install Arduino IDE 2 and the board package **esp32 by Espressif Systems**, version **3.3.0**.
2. Install the six libraries listed in [getting started](docs/getting-started.md).
3. Copy `firmware/HydroSense/rahasia_contoh.h` to `rahasia.h` in the same folder and fill in the WiFi name and password.
4. Upload `firmware/uji_perangkat` first and check the LCD, LEDs, buzzer, relays and sensors with the pumps disconnected.
5. Set the calibration values, choose **ESP32 Dev Module** (or **DOIT ESP32 DEVKIT V1**) and the port, and upload `firmware/HydroSense`. Open the Serial Monitor at 115200 baud.

Step by step: [docs/getting-started.md](docs/getting-started.md). To watch the device and control the pumps, open the [web dashboard](docs/web-dashboard.md).

## Configuration and calibration

Every tunable number is in `firmware/HydroSense/konfigurasi.h`: pins, tank distances, TDS factor, LCD address, relay polarity, status limits, pump rules and intervals. The WiFi password and service tokens are in `rahasia.h`, which Git ignores. What to measure on site: [docs/calibration.md](docs/calibration.md).

## MQTT interface

Broker `broker.hivemq.com`: the device uses port 1883, the website a secure WebSocket on port 8884.

| Topic | Direction | Content |
|---|---|---|
| `hydrosense/<DEVICE_ID>/data` | device → website | JSON readings every 5 s |
| `hydrosense/<DEVICE_ID>/status` | device → website | `online` / `offline` (retained, Last Will) |
| `hydrosense/<DEVICE_ID>/cmd` | website → device | `sir:auto`, `sir:on`, `sir:off`, `isi:auto`, `isi:on`, `isi:off`, `reset` |
| `hydrosense/<DEVICE_ID>/ack` | device → website | accepted or rejected, with the reason and the pump states |

All message formats: [docs/mqtt-contract.md](docs/mqtt-contract.md). How the website uses them: [docs/web-dashboard.md](docs/web-dashboard.md). How the firmware works inside: [docs/architecture.md](docs/architecture.md).

## Simulation

The firmware runs in the [Wokwi](https://wokwi.com) browser simulator with stand-in parts: an HC-SR04 for the JSN-SR04T and a potentiometer for the TDS probe. See [simulation/wokwi/README.md](simulation/wokwi/README.md).

## Security

Secrets stay in `rahasia.h` and are never committed. The device uses a public MQTT broker without a password, so anyone who knows the topics can read the data and send commands. The safety rules on the ESP32 still apply to every command, but the setup is meant for supervised tests only. See [SECURITY.md](SECURITY.md).

## Language

Code identifiers and comments are in Indonesian, the team's working language. Documentation is in English and Indonesian.

## Team

Course project for Microprocessors and IoT, Telkom University, 2026. Roles from the project proposal, updated in December 2026:

| Member | Role |
|---|---|
| Richo Alifian Nokie | Firmware and IoT |
| Gading Rizky Maulana | System design and validation |
| Ariq Marwan Permana | Data logging (Google Sheets) |
| Muhammad Zaenal Abidin Abdurrahman | Hardware, mechanics, 3D design, Telegram bot and web dashboard |

The board wiring in [docs/hardware.md](docs/hardware.md) is based on the board assembly guide by Richo Alifian Nokie.

## Contributing and license

How the team works: [CONTRIBUTING.md](CONTRIBUTING.md). Changes: [CHANGELOG.md](CHANGELOG.md). HydroSense is released under the [MIT License](LICENSE).
