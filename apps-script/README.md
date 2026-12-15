**English** | [Bahasa Indonesia](README.id.md)

# Google Sheets receiver

[`Code.gs`](Code.gs) is a small Google Apps Script web app. Every 60 seconds the ESP32 sends one row of readings to it, and the script appends the row to a Google Sheet. The sheet keeps the history even when nobody has the website open.

**Status (13 December 2026):** not tested end to end. The Wokwi simulator could not reach any Google server, so the first real test happens with the device (test U13 in [testing](../docs/testing.md)).

**Status (15 December 2026):** the read action for the website was added and passed a logic test with stand-ins for the Google services (14 of 14 checks). It has not run on Google yet, because the sheet and the web app are not set up.

## How it works

1. The ESP32 calls the web app address with an HTTPS GET request. The readings travel as URL parameters, together with a shared token.
2. The script compares the token with the script property `SHEETS_TOKEN`. A missing or wrong token gets the reply `DITOLAK` (rejected), and nothing is written.
3. With the right token, the script appends one row to the sheet named `Data` and replies `OK`. If the sheet or its header row is missing, the script creates it.
4. **Reading the history (for the website).** A request with `aksi=riwayat` needs no token and never writes, for example `<web app address>?aksi=riwayat&id=hydrosense-tt48-kel9&jam=24`. The script reads only the last rows it needs (about two rows per minute for the requested hours, plus a margin), keeps the rows of that device from the last `jam` hours (24 by default, at most 168), and replies with JSON, oldest row first: `{"id":"…","jam":24,"baris":[{"waktu":"2026-12-15T02:30:00.000Z","id":"…","tds":682,…}]}`. Empty cells become `null`; times are ISO strings in UTC.

The firmware only sends rows when `SHEETS_URL` in `rahasia.h` is filled in. While it is empty, logging is switched off and nothing else is affected.

## Columns

| # | Column | Content |
|---|---|---|
| 1 | `waktu` | Time the row arrived, set by Google (not by the ESP32) |
| 2 | `id` | Device ID, `hydrosense-tt48-kel9` by default |
| 3 | `tds` | Nutrient concentration in ppm |
| 4 | `t_air` | Water temperature in °C |
| 5 | `level` | Tank level in % |
| 6 | `t_udara` | Air temperature in °C (empty when the DHT22 has failed) |
| 7 | `rh` | Relative humidity in % (empty when the DHT22 has failed) |
| 8 | `status` | `NORMAL`, `WASPADA`, `BAHAYA` or `SENSOR_ERROR` |
| 9 | `pompa_sir` | Circulation pump: 1 on, 0 off |
| 10 | `pompa_isi` | Refill pump: 1 on, 0 off |
| 11 | `isi_gagal` | 1 while the refill failure alarm (ISI GAGAL) is active |
| 12 | `tds_estimasi` | 1 when TDS was calculated at 25 °C because the water temperature sensor failed |

## Set it up

1. Create a new Google Sheet. You may name the first tab `Data`; the script creates it if it is missing.
2. Open **Extensions → Apps Script**, delete the sample code, and paste the content of [`Code.gs`](Code.gs). Save.
3. Open **Project Settings** (gear icon) → **Script Properties** → **Add script property**. Property: `SHEETS_TOKEN`. Value: a long random word that only the team knows.
4. Click **Deploy → New deployment**, choose the type **Web app**, and set **Execute as: Me** and **Who has access: Anyone**. Click **Deploy** and allow the permissions Google asks for.
5. Copy the **Web app URL**. It ends with `/exec`.
6. On the laptop that uploads the firmware, open `firmware/HydroSense/rahasia.h`. Put the `/exec` address in `SHEETS_URL` and the word from step 3 in `SHEETS_TOKEN`. Upload the firmware again.
7. For the website's history, put the same `/exec` address in `alamatSheets` in [`web/js/konfigurasi.js`](../web/js/konfigurasi.js). This address is public: anyone who has it can read the rows, but writing still needs the token.

After the upload, the Serial Monitor shows `Google Sheets aktif` at start-up. About every 60 seconds it prints a line such as `[SHEETS] Kode HTTP 200, jawaban: OK`.

If you change `Code.gs` later, publish the change with **Deploy → Manage deployments → Edit → Version: New version**. The `/exec` address stays the same.

After updating to the version with the read action, check three things:

1. Open `<web app address>?aksi=riwayat&id=hydrosense-tt48-kel9&jam=24` in a browser. The reply is JSON (`"baris":[]` while the sheet is empty).
2. A request without a token, such as `<web app address>?id=test`, still answers `DITOLAK` and writes nothing.
3. A request with the right token still answers `OK` and adds a row. Type the token yourself in your own browser, or let the device do it; never paste it into a chat, an issue or a screenshot.

## Security notes

- The token is stored in two places only: the Script Properties of the Apps Script project and `rahasia.h` on the upload laptop. Never put it in the repository, an issue, or a screenshot.
- "Who has access: Anyone" means anyone who knows the address can call the web app. The token check stops them from writing rows; reading the history needs no token, so anyone with the address can read the readings and pump states.
- The token travels inside the request address. HTTPS encrypts it on the way, but the firmware does not check the server certificate. See [SECURITY.md](../SECURITY.md).
- If the token or the address leaks, change the script property, update `rahasia.h`, and upload the firmware again.
