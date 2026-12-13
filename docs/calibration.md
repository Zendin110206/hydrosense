**English** | [Bahasa Indonesia](calibration.id.md)

# Calibration

What to measure on site, and where to write it. Every value is in `firmware/HydroSense/konfigurasi.h`: change it, save, and upload the firmware again.

**Status (13 December 2026):** the values in the code are starting values. None of them has been measured on the real rack yet.

## Order

1. Pumps disconnected: LCD address and relay polarity, with the test sketch `uji_perangkat`.
2. Full and empty distances of the tank, with the test sketch (menu 7).
3. TDS factor, against a TDS pen meter.
4. With water and pumps: refill rise and maximum time, then the circulation recovery level.

## 1. LCD address: `ALAMAT_LCD`

Default `0x27`. Run menu 1 of `uji_perangkat`; it prints the address it finds, usually `0x27` or `0x3F`. Write that value into `ALAMAT_LCD`. Menu 2 then writes text on the LCD. If the backlight is on but no text appears, turn the contrast potentiometer on the back of the LCD module.

## 2. Relay polarity: `RELAY_AKTIF_LOW`

Default `true`: the relay switches on when its IN pin is LOW. With the pumps disconnected, run menus 5 and 6. Each relay must click on for 3 seconds and then click off. If it works the other way round, set `RELAY_AKTIF_LOW = false` in `konfigurasi.h` and in `uji_perangkat.ino`.

Also check that both relays stay off while the ESP32 starts and after you press its EN (reset) button.

## 3. Tank distances: `JARAK_PENUH_CM` and `JARAK_KOSONG_CM`

| Setting | Default | Meaning |
|---|---|---|
| `JARAK_PENUH_CM` | 25.0 | Distance from the sensor to the water when the tank is full |
| `JARAK_KOSONG_CM` | 55.0 | Distance when the tank is at its lowest safe level |
| `TOLERANSI_JARAK_CM` | 3.0 | Readings this far outside the full–empty range are still accepted |

The JSN-SR04T cannot measure closer than about 20–25 cm, so the full water level must stay about 25 cm below the sensor.

1. Fill the tank to its full mark. Run menu 7 of `uji_perangkat` and note the distance (first column). That is `JARAK_PENUH_CM`.
2. Lower the water to the lowest level that is still safe for the circulation pump. Note the distance: that is `JARAK_KOSONG_CM`.
3. Write both values, upload the main firmware, and check the `[DATA]` line: about 100 % when full and about 0 % at the lowest level.

Use the test sketch for the measurement. The main firmware treats distances outside the configured range as sensor errors, so with wrong values it cannot show the real distance.

Example: 25 cm when full and 55 cm when empty, which are the default values.

## 4. TDS factor: `TDS_FAKTOR_KALIBRASI`

Default `1.0`. Put the HydroSense probe and a TDS pen meter in the same solution and wait until both readings settle. Then:

K = pen meter reading (ppm) ÷ HydroSense reading (ppm)

Example: pen meter 600 ppm, HydroSense 550 ppm → K = 600 ÷ 550 ≈ 1.09, so `TDS_FAKTOR_KALIBRASI = 1.09`. Repeat with two or three solutions, at two water temperatures as test U1 asks, and use the average. The proposal accepts a difference of 10 % or less. Keep the probe cable away from the pump cables.

## 5. Refill rise and maximum time: `ISI_KENAIKAN_MIN_CM` and `ISI_WAKTU_MAKS_MS`

Defaults: the water must rise 2.0 cm in every 90-second window, and one refill cycle may last 10 minutes.

1. With still water, watch the distance in the `[DATA]` lines for a minute and note how much it jumps (noise).
2. Lower the level under 30 % and let the refill pump fill the tank to 80 %. Time it.
3. Make the minimum rise at least three times the noise; 2 cm is fine while the noise stays within about ±0.7 cm. Set the maximum time to about twice the measured fill time.

## 6. Circulation recovery level: `SIRKULASI_HIDUP_LAGI_DARI`

Default 25 %. When the circulation pump stops, water from the pipes runs back into the tank and the level rises a little. After a stop below 15 %, check how high the level climbs. If the returning water alone lifts it to the recovery level, the pump will keep switching on and off; raise the value until that no longer happens.

## Other values

The status limits (section 6 of `konfigurasi.h`) and the intervals (section 9) follow the proposal. Change them only when the team agrees, and update the [architecture](architecture.md) page in the same pull request.
