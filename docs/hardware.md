**English** | [Bahasa Indonesia](hardware.id.md)

# Hardware

The parts, the ESP32 pin map, the power wiring, and the headers on the soldered board. This page is based on the project proposal and on the board assembly guide written by Richo Alifian Nokie.

**Status (13 December 2026):** the board is soldered. The firmware has not been run on it yet, so nothing on this page is confirmed by a hardware test.

## The rack

![3D design of the two-tier NFT rack with the tanks, sensors and electronics panel](images/rack.webp)

![Front, side, top and isometric views of the 3D design](images/views.webp)

These are design renders, not photos.

- A two-tier hollow-steel rack, about 1.3 × 0.65 × 1.1 m, with four 3-inch PVC pipes and 32 planting holes. The pipes slope about 1.5° so the nutrient solution flows back to the tank.
- The 40 L main tank sits under the rack with the circulation pump inside. The TDS probe and the DS18B20 hang in the solution, and the JSN-SR04T sits in the lid and points down at the water.
- The reserve tank stands next to the rack with the refill pump. It has no sensor of its own.
- The electronics panel hangs on a rack post, with the LCD and the three LEDs on the front cover. The DHT22 sits outside the box, near the plants.

## Parts

| # | Part | Qty | Notes |
|---|---|---|---|
| 1 | ESP32 DevKit V1 | 1 | WiFi 2.4 GHz, 12-bit ADC |
| 2 | DHT22 | 1 | Air temperature and humidity |
| 3 | DS18B20 waterproof probe + 4.7 kΩ resistor | 1 | Water temperature, 1-Wire bus |
| 4 | DFRobot Gravity Analog TDS sensor (SEN0244) | 1 | 0–1000 ppm, ±10 % of full scale, output 0–2.3 V |
| 5 | JSN-SR04T waterproof ultrasonic sensor + 1 kΩ and 1.8 kΩ resistors | 1 | Tank level; the resistors scale down the 5 V ECHO pulse |
| 6 | 16 × 2 LCD with I2C module | 1 | Address 0x27 (sometimes 0x3F) |
| 7 | Green, yellow and red LEDs + 220 Ω resistors | 3 | Status lights |
| 8 | 5 V active buzzer + 2N2222 NPN transistor + 1 kΩ resistor | 1 set | Alarm for BAHAYA |
| 9 | 5 V single-channel relay module | 2 | Active LOW, 10 A contacts |
| 10 | 12 V DC pump | 2 | Circulation and refill |
| 11 | 1N4007 diode | 2 | Flyback protection, one at each pump |
| 12 | 12 V 5 A power supply | 1 | Powers the pumps and the board |
| 13 | LM2596 step-down module | 1 | 12 V → 5 V |
| 14 | 100 µF electrolytic capacitor (C1) | 1 | Keeps the 5 V rail steady |
| 15 | Panel box, perforated board, terminals, cables, 5 A fuse | 1 set | Electronics panel |
| 16 | 3-inch PVC pipes, hollow-steel frame, 40 L main tank, reserve tank | 1 set | NFT rack |

Each pump needs its own relay channel, so the design uses two single-channel modules. Make sure both modules are on hand, and test them before the pumps are connected ([Before connecting the pumps](#before-connecting-the-pumps)).

## Pin map

The pins come from `firmware/HydroSense/konfigurasi.h`. They match Figure 5.2 of the proposal and the soldered board.

![ESP32 pin map](images/pins.webp)

| Part | Signal | ESP32 GPIO | Board header |
|---|---|---|---|
| DHT22 | DATA | 4 | H1 |
| DS18B20 | DQ, with R3 4.7 kΩ pull-up to 3.3 V | 13 | H5 |
| TDS sensor | analog output (A) | 34 | H10 |
| JSN-SR04T | TRIG | 26 | H6 |
| JSN-SR04T | ECHO, through the R4 1 kΩ / R5 1.8 kΩ divider | 27 | H6 |
| LCD | SDA / SCL | 21 / 22 | H3 |
| Green LED | through R1 220 Ω | 16 | H2 (G) |
| Yellow LED | through R2 220 Ω | 17 | H2 (Y) |
| Red LED | through R6 220 Ω | 32 | H9 (R) |
| Buzzer | base of Q1 through R7 1 kΩ | 33 | on the board |
| Relay 1, circulation pump | IN | 23 | H4 |
| Relay 2, refill pump | IN | 25 | H7 |

GPIO 34 belongs to ADC1. The ESP32 cannot read its ADC2 pins while WiFi is on, so the analog TDS signal must stay on an ADC1 pin.

## Power

```text
12 V 5 A adapter ── 5 A fuse ──┬── relay contacts ── pumps (12 V)
                               └── J1 ── LM2596, set to 5.0 V ── 5 V rail

5 V rail      → ESP32 VIN, C1, relays (H4, H7), LCD (H3), ultrasonic sensor (H6), buzzer
ESP32 3V3 pin → DHT22 (H1), DS18B20 (H5), TDS sensor (H10)
All GND points are joined.
```

- Set the LM2596 output to 5.0 V (4.9–5.1 V is fine) **before** connecting it to the board.
- The ESP32 makes 3.3 V itself from VIN. With the ESP32 out of its socket, the 3.3 V pins read 0 V; that is normal.
- The pumps' 12 V never goes through the board. The board only drives the relay inputs. Each relay switches the + wire of its pump: COM to the fused +12 V, NO to the pump's +, and the pump's − back to GND. A 1N4007 sits across each pump with its band (cathode) on the + side.
- Never connect 5 V to GND, to the 3.3 V rail, or to a sensor or GPIO pin. ESP32 pins tolerate 3.3 V only.
- Many ESP32 boards should not get power from USB and VIN at the same time. If you are not sure that your board allows it, unplug the 12 V adapter while the USB cable is connected.

## Board headers

The board is a perforated board of 52 × 32 holes. The parts plug into its headers with jumper wires. The pins below are listed in the order printed on the board drawing, from top to bottom.

![Board layout with headers H1–H10 and J1](images/pcb.webp)

*C1 is a 100 µF electrolytic capacitor. Its + lead goes to 5 V and its striped − lead to GND; reversed, it can be damaged.*

| Header | Part | Pins (top to bottom) | Supply |
|---|---|---|---|
| H1 | DHT22 | GND, 3V3, DATA | 3.3 V |
| H2 | Green and yellow LEDs | G, Y, GND | GPIO 16 / 17 through R1 / R2 |
| H3 | LCD (I2C) | GND, 5V, SDA, SCL | 5 V |
| H4 | Relay 1 (circulation) | GND, IN, VCC | 5 V |
| H5 | DS18B20 | GND, DQ, 3V3 | 3.3 V |
| H6 | JSN-SR04T | GND, ECHO, TRIG, 5V | 5 V |
| H7 | Relay 2 (refill) | GND, IN, VCC | 5 V |
| H9 | Red LED | R, GND | GPIO 32 through R6 |
| H10 | TDS sensor | A, 3V3, GND | 3.3 V |
| J1 | 12 V input (screw terminal) | − (GND), + (12 V) | 12 V for the LM2596 only |

The labels skip from H7 to H9; Q1, the buzzer transistor, sits between them. The buzzer, Q1, the LM2596 and C1 are soldered on the board. For the LEDs, the long leg (+) goes to G, Y or R and the short leg (−) to GND.

## Protection parts

| Part | Where | Why |
|---|---|---|
| R4 1 kΩ and R5 1.8 kΩ | ECHO → GPIO 27 | The JSN-SR04T sends a 5 V pulse. The divider brings it down to 5 × 1.8 ÷ 2.8 ≈ 3.2 V, which the ESP32 can take. |
| R3 4.7 kΩ | DS18B20 data line to 3.3 V | Pull-up for the 1-Wire bus. Without it the line floats and the reading fails (−127 °C). |
| R1, R2, R6 220 Ω | LEDs | Limit the current: (3.3 V − about 2 V) ÷ 220 Ω ≈ 6 mA. |
| Q1 2N2222 and R7 1 kΩ | Buzzer | A GPIO pin cannot drive the 5 V buzzer directly. Q1 switches the buzzer's − lead to GND; R7 limits the base current to about 2.6 mA. |
| C1 100 µF | 5 V rail | Holds the voltage steady when a relay or the buzzer switches on. |
| 1N4007 at each pump | Across the pump | Absorbs the voltage spike when the motor switches off. |
| 5 A fuse | 12 V supply | Limits the damage of a short circuit. |
| Relays OFF at start-up | H4, H7 | The firmware writes OFF to both relay pins before they become outputs. |

Four more points need care:

- **LCD lines.** The LCD module runs on 5 V and may pull SDA and SCL up to 5 V. Measure SDA to GND while the LCD is idle. If it reads about 5 V, remove the pull-up resistors on the LCD module (or use an I2C level shifter) before using it for long. Our board uses a 4-channel level converter: HV on the 5 V side with the LCD, LV on the 3.3 V side with the ESP32.
- **Ultrasonic sensor on our board.** The board built in December 2026 uses an HC-SR04. Pins and code are the same, but it is not waterproof, so keep it away from splashes.
- **JSN-SR04T blind zone.** The sensor cannot measure closer than about 20–25 cm. Mount it so that the highest water level is still about 25 cm below the sensor; use a bracket if the tank is shallow.
- **TDS cable.** Keep the TDS probe cable away from the pump cables to reduce noise.

## Before connecting the pumps

These checks follow the checklist in the board assembly guide by Richo Alifian Nokie. If any result is wrong, switch off and find the cause before going on.

**A. Power off, ESP32 out of its socket, multimeter in continuity (beep) mode**

- No beep between 5 V and GND (VIN and GND of the socket), 3.3 V and GND, 12 V and GND (J1), or 5 V and 3.3 V. A short beep while C1 charges is fine.
- A beep between the GND pins on the left and right side of the ESP32 socket.
- A beep from each socket pin to its header: D23 → H4 IN, D25 → H7 IN, D4 → H1 DATA, D21 → H3 SDA, D22 → H3 SCL, D13 → H5 DQ, D26 → H6 TRIG, D34 → H10 A, and Q1 C → buzzer −.
- No beep from any signal pin of the socket to GND.
- In resistance mode: about 220 Ω from D16 to H2 G and from D32 to H9 R, about 1 kΩ from H6 ECHO to D27.

**B. 12 V on, ESP32 still out, multimeter on DC volts**

- 5.0 V (4.9–5.1 V) on VIN and on the 5 V pins of H3, H4, H6 and H7 and the buzzer +.
- 0 V on the socket's 3V3 pin (normal: the 3.3 V comes from the ESP32).

**C. ESP32 in its socket, with the USB connector toward the top edge**

- About 3.3 V on the 3V3 pins of H1, H5 and H10.
- Upload [`uji_perangkat`](../firmware/uji_perangkat/uji_perangkat.ino) and test the relays with the pumps disconnected (menus 5 and 6). With 0 V on H4 IN or H7 IN the relay should click on; with 3.3 V it should release. Both relays must stay off while the ESP32 starts and after a reset. If a relay works the other way round, set `RELAY_AKTIF_LOW` to `false` in `konfigurasi.h` and in the test sketch.
- Connect the relays, sensors and LCD one at a time and check the result after each one.
- Measure the LCD SDA line as described above.

Safe habits while measuring: run beep tests only with the power off; touch one pin per probe; clip the black probe to GND so one hand is free; take out the ESP32 and the sensors for risky tests; reheat dull-looking solder joints, which may only look connected (cold joints). If the buzzer sounds when a probe touches the B and C legs of Q1 at the same time, that is expected: the probe bridges the two legs and switches Q1 on.
