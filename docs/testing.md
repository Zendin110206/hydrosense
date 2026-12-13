**English** | [Bahasa Indonesia](testing.id.md)

# Testing

What has been checked, how, and what is still open. Compiled and simulated is not the same as tested on hardware; this page keeps the three apart.

| Check | Result | Date |
|---|---|---|
| Compile: three sketches for two boards with pinned versions | passing, locally and in CI on every pull request | 13 December 2026 |
| Wokwi simulation of the firmware, scenarios A–H | as expected (below) | 12 December 2026 |
| Proposal simulation scenarios S1–S9 | as expected, with the earlier simulation sketch | 21 November 2026 |
| Hardware tests U1–U15 | **not yet tested** | planned on site |
| Google Sheets end to end | **not tested**: the simulator cannot reach Google | with the device (U13) |
| Website | not built yet | next package |

## Compile

CI compiles `firmware/HydroSense`, `firmware/uji_perangkat` and `simulation/wokwi/sketch` for **ESP32 Dev Module** and **DOIT ESP32 DEVKIT V1**, with ESP32 Arduino core 3.3.0, arduino-cli 1.5.1 and the library versions listed in [getting started](getting-started.md). The same sketches were compiled locally with the same versions on 13 December 2026; the main firmware uses about 84 % of the flash.

The only warning from the project's own code is the expected `#warning` about a missing `rahasia.h`. The other warnings come from the libraries (LiquidCrystal I2C, OneWire) and the ESP32 core.

## Wokwi scenarios A–H (12 December 2026)

Run in the browser with the generated simulation sketch ([simulation](../simulation/wokwi/README.md)): HC-SR04 instead of the JSN-SR04T, a potentiometer instead of the TDS probe, relays active HIGH, full and empty distances 5 and 30 cm. Commands went through the public broker.

| | Setup | Result |
|---|---|---|
| A | Normal values, then the commands `sir:off`, `sir:auto`, `isi:on`, `isi:off`, `halo` | NORMAL. The first four were accepted; `halo` was rejected (`perintah tidak dikenal`) |
| B | TDS at 732 ppm | WASPADA |
| C | Water at 29 °C | BAHAYA, red LED, buzzer |
| D | Level 19 %, then 88 % | Refill pump on (WASPADA), then off at 88 % (NORMAL) |
| E | Level 7 %, `sir:on`, wait, `isi:on`, raise the level to 23 % and then 31 %, `reset` | `sir:on` rejected (`level rendah`); ISI GAGAL after 90 s without a rise; `isi:on` rejected (`isi gagal, reset dulu`); circulation still locked at 23 % and running again at 31 %; `reset` accepted |
| F | DS18B20 data wire removed | SENSOR ERROR after three failed readings; TDS marked as an estimate; pumps still follow the level |
| G | Ultrasonic ECHO wire removed | SENSOR ERROR; both pumps off |
| H | Fake Telegram token and Google Sheets address | Telegram reached the server and got HTTP 401, as expected for a fake token, while the loop kept running. Google Sheets could not be reached from the simulator (`connection refused`) |

![Wokwi, scenario A: normal values; the circulation pump was switched off by command](images/wokwi-normal.webp)

![Wokwi, scenario E: circulation locked at 23 %, running again at 31 %, then reset accepted](images/wokwi-refill-lock.webp)

![Wokwi, scenario G: ECHO wire removed, SENSOR ERROR and both pumps off](images/wokwi-echo-off.webp)

The simulation does not show sensor accuracy, the JSN-SR04T blind zone, relay polarity, wiring and voltages, Telegram with a real token, Google Sheets, or behavior with real water.

## Proposal scenarios S1–S9

Table 7.2 of the proposal. They were run on 21 November 2026 with the earlier single-file sketch used in the proposal. Scenarios A–G repeat the same checks with the current firmware.

| Proposal | What it checks | Current firmware |
|---|---|---|
| S1 | Normal values: NORMAL, circulation on | A |
| S2 | TDS 730 ppm: WASPADA | B |
| S3 | Water 29 °C: BAHAYA | C |
| S4 | Level 20 %, then 88 %: refill on, then off | D |
| S5 | Level under 10 % that does not rise: ISI GAGAL | E |
| S6 | `sir:on` at a low level: rejected | E |
| S7 | `sir:off`, then `sir:auto`: both accepted | A |
| S8 | DS18B20 removed: SENSOR ERROR, pumps follow the level | F |
| S9 | ECHO removed: both pumps off | G |

## Hardware tests U1–U15

From Table 7.5 of the proposal. Status on 13 December 2026: **none has been run yet.** Results will be added here, with dates, after the tests on site.

| Code | Test | Method | Pass when |
|---|---|---|---|
| U1 | TDS accuracy | Compare with a reference TDS meter in at least 3 solutions and at 2 temperatures | difference ≤ 10 % |
| U2 | Water temperature | Compare the DS18B20 with a thermometer | difference ≤ 1 °C |
| U3 | Tank level | Fill to 25, 50, 75, 80 and 100 %, measure with a ruler, record the noise over 50 samples | difference ≤ 5 percentage points |
| U4 | Air temperature and humidity | Compare the DHT22 with a reference instrument if one is available | stable reading, difference recorded |
| U5 | Status and indicators | Run S1–S5 with a real solution | LEDs, buzzer, LCD and website match Table 4.1 |
| U6 | Circulation pump | Lower the level under 15 %, then raise it; try Auto, On and Off | off under 15 %, on again from 25 %; On does not bypass the safety rules |
| U7 | Refill pump | Lower the level under 30 %, then empty the reserve tank; time the 30–80 % fill | stops at 80 %; ISI GAGAL when the water does not rise within 90 s; maximum time set |
| U8 | Website latency | Time from a sensor change until it shows on the website | ≤ 10 s |
| U9 | Remote control | From the website over a mobile network, send commands that must be accepted and commands that must be rejected | ack accepted or rejected, and the relay changes, within 5 s |
| U10 | Connection loss | Switch the WiFi off for 1 minute, then on again | local control keeps working; the website shows offline; the device reconnects by itself |
| U11 | 24-hour run | Leave the device running, then download the CSV | no restart; at least 95 % of the data present |
| U12 | Telegram alerts | Change the conditions to WASPADA, BAHAYA, then NORMAL | message within 30 s; no repeat within 10 minutes |
| U13 | Google Sheets | Log for at least 60 minutes | about 1 row per minute; gaps recorded |
| U14 | Sensor failure detection | Unplug the DS18B20 and the ultrasonic cable, one at a time | SENSOR ERROR within 10 s; a failed level sensor turns both pumps off |
| U15 | PWA and usability | Install the website on a phone; at least 5 people do 4 tasks and fill in the SUS questionnaire | the PWA installs; average SUS score ≥ 68 |

U5, U8, U9, U11 and U15 also need the website, which is not built yet.
