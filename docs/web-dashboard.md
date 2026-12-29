**English** | [Bahasa Indonesia](web-dashboard.id.md)

# Web dashboard

The HydroSense dashboard is a web page that shows the device's readings live and lets the team switch the two pumps. It is also a PWA (progressive web app), so it can be installed on a phone and opened like an app. It is written in plain HTML, CSS and JavaScript. There is no framework and no build step: the files in [`web/`](../web/) are exactly the files the browser loads.

The screen text is in Indonesian, like the device.

**Status (29 December 2026):**
- Tested in a browser against the real public broker:
  - with the real firmware running in the Wokwi simulation;
  - with a test sender for the cases the simulation cannot produce.
- Live readings and pump commands worked with the real board on 23 December 2026.
- The Google Sheet and Apps Script web app are set up and connected; reading history and CSV export worked in a browser on 29 December 2026 (continuous logging from the ESP32 is still open under test U13).

Results are in [testing](testing.md#web-dashboard).

![The dashboard on a laptop](images/web-dashboard.webp)

*The dashboard on a laptop, with readings from test messages in the device's format on the simulation topics (15 December 2026).*

## 1. Address and running it locally

- Public address, once the Pages workflow has run: https://zendin110206.github.io/hydrosense/
- To open the Wokwi simulation directly, add `?alat=wokwi` to the address.
- To run it on your own computer, start a small web server in the repository folder:

  ```sh
  python -m http.server 8000 --directory web
  ```

  Then open http://localhost:8000. Opening `index.html` as a file does not work, because browsers only run service workers and JavaScript modules from `localhost` or HTTPS.

## 2. From the sensor to the screen

The website never talks to the ESP32 directly. Both connect to the same MQTT broker (a message relay on the internet), and the broker passes messages between them.

```mermaid
sequenceDiagram
    participant E as ESP32
    participant B as MQTT broker (HiveMQ)
    participant W as Website (koneksi.js)
    participant P as Page (tampilan.js)
    W->>B: connect (wss, port 8884), subscribe to data, status, ack
    E->>B: publish hydrosense/ID/data every 5 s
    B->>W: the same message
    W->>P: tampilkanData(data, time of arrival)
    P->>P: show numbers, status and pump states
```

**Step 1. The ESP32 publishes a reading.** Every 5 seconds, `kirimDataMqtt()` in `firmware/HydroSense/jaringan.ino` sends one JSON message to `hydrosense/<DEVICE_ID>/data`:

```json
{"t_udara":28.4,"rh":71,"t_air":24.0,"tds":682,"tds_mv":1658,"tds_estimasi":0,"level":71,"jarak_cm":12.2,"st":{"tds":0,"suhu":0,"level":0,"total":0},"err":{"sonar":0,"ds18b20":0,"tds":0,"dht":0},"pompa_sir":1,"pompa_isi":0,"mode_sir":0,"mode_isi":0,"isi_gagal":0,"uptime":125}
```

**Step 2. The website connects to the broker.** `mulaiKoneksi()` in [`web/js/koneksi.js`](../web/js/koneksi.js) uses the MQTT.js library. The browser has to use a secure WebSocket (`wss://mqtt-dashboard.com:8884/mqtt`), and it uses its own client ID, never the device's:

```js
klien = mqtt.connect(PENGATURAN.alamatBroker, {
  clientId: 'hydrosense-web-' + hurufAcak(8),  // ID sendiri, tidak pernah ID alat
  clean: true,                                 // broker tidak perlu menyimpan sesi lama
  reconnectPeriod: PENGATURAN.jedaSambungUlangMs,  // putus? coba lagi otomatis
  keepalive: 30,                               // kabari broker tiap 30 detik bahwa kita masih ada
  connectTimeout: 10000,
});
```

**Step 3. It subscribes to the device's topics.** After every connection, including a reconnection, `langganan()` asks the broker for three topics of the selected device:

```js
klien.subscribe([topikAlat(alat, 'data'), topikAlat(alat, 'status'), topikAlat(alat, 'ack')], { qos: 0 });
```

**Step 4. A message arrives.** The broker forwards the reading, and MQTT.js calls `terimaPesan(topik, isi)`:
- It reads the last part of the topic (`data`, `status` or `ack`).
- For data and ack, it turns the text into an object with `JSON.parse`. A broken message is skipped, so the page keeps running.
- It hands the reading to the page, together with the time it arrived:

```js
const jenis = topik.split('/')[2];   // 'data', 'status', atau 'ack'
...
if (jenis === 'data') {
  halaman.tampilkanData(pesan, Date.now());   // catat juga jam pesan tiba
}
```

**Step 5. The page shows it.**
- `tampilkanData()` in [`web/js/tampilan.js`](../web/js/tampilan.js) writes the numbers into the cards and shows the status the device decided (`st.total`: 0 NORMAL, 1 WASPADA, 2 BAHAYA, 3 SENSOR ERROR). The website never computes a status from the numbers itself.
- [`web/js/grafik.js`](../web/js/grafik.js) adds one point to the live chart.

From a published message to the screen took about 0.2 seconds in the browser test.

## 3. From the button to the pump and back

```mermaid
sequenceDiagram
    participant P as Page
    participant W as Website (koneksi.js)
    participant B as MQTT broker
    participant E as ESP32
    P->>W: button Off for the circulation pump
    W->>B: publish "sir:off#k7qa12" to cmd (not retained)
    B->>E: the command
    E->>E: safety check, then run or reject
    E->>B: publish the ack with id "k7qa12"
    B->>W: the ack
    W->>P: "Diterima" or "Ditolak: reason", pump states from the ack
```

**Step 1. A button press becomes a command.**
- The buttons Auto, On and Off map to the contract words: `sir:auto`, `sir:on` and `sir:off` for the circulation pump, and `isi:auto`, `isi:on` and `isi:off` for the refill pump.
- The Reset alarm button sends `reset`.

**Step 2. The command gets a number.**
- `kirimPerintah()` adds `#` and a number made of a short random prefix and a counter, for example `sir:off#k7qa12`, so this browser can recognise its own reply.
- It publishes the command with `retain: false`. A retained command would be delivered again every time the device reconnects, and the device would run it again.

```js
klien.publish(topikAlat(idAlat, 'cmd'), perintah + '#' + nomor, { qos: 0, retain: false });
```

**Step 3. The ESP32 decides.**
- `terimaPesanMqtt()` in `jaringan.ino` splits the text at `#`.
- `jalankanPerintah()` in `pompa.ino` checks the safety rules. For example, `sir:on` is refused while the tank level is too low.
- The device replies on `hydrosense/<DEVICE_ID>/ack` with the same id, the result, the reason, and the real pump states.

**Step 4. The website shows the reply, not the button.**
- `terimaAck()` finds the command by its id and reports "Diterima" (accepted) or "Ditolak" (rejected) with the reason.
- The pump states and modes on the page come from the ack and from the next data message, never from the button that was pressed. A button press is only a request; the device can refuse it.

**Step 5. The 5-second rule.**
- If no ack arrives within 5 seconds, the page shows "Tidak terkonfirmasi" (not confirmed) and the buttons can be used again.
- A late ack still updates the result.
- While a pump waits for its reply, its buttons are disabled, so only one command per pump is on its way.

Reasons the device can give, and what the page says:

| Reason from the device | Shown on the page |
|---|---|
| `sensor level error` | sensor level bermasalah |
| `level rendah` | level air terlalu rendah |
| `isi gagal, reset dulu` | alarm ISI GAGAL aktif, tekan Reset alarm dulu |
| `tandon sudah penuh` | tandon sudah penuh |
| `perintah tidak dikenal` | perintah tidak dikenal |

The original reason is also shown in a small note, so the team can match it with the code.

## 4. Online, offline and stale data

- **Online:** after connecting, the device publishes `online` on `.../status` with the retain flag, so the broker keeps it and a website that opens later learns the state at once.
- **Offline:** the device also registers a Last Will with the broker, the message `offline`. If the device disappears (power cut, WiFi loss), the broker publishes it once the connection times out, about 20 seconds in the test.
- **Stale data:** that timeout takes a while, so the page also watches the data itself. After 15 seconds without a data message (three intervals) it says "data lama" (stale data) and greys out the numbers.
- While the broker is disconnected or the device is offline, the pump controls are disabled and the page says why.

## 5. History from Google Sheets and CSV

- **Where the history comes from:** the ESP32 writes one row per minute to a Google Sheet through [`apps-script/Code.gs`](../apps-script/Code.gs).
- **How the website reads it:** [`web/js/riwayat.js`](../web/js/riwayat.js) asks the same Apps Script web app for rows:

  ```text
  <Apps Script address>?aksi=riwayat&id=<DEVICE_ID>&jam=24
  ```

  The answer is JSON with the rows of the last 6, 24 or 72 hours, oldest first.
- **No token on the website:** reading needs no token, and the website holds no secret. Writing to the sheet still needs the token that only the device knows.
- **CSV:** "Unduh CSV" creates the file in the browser from the rows already loaded (local time, one header row).
- **Setting the address:**
  - The Apps Script address goes into `alamatSheets` in [`web/js/konfigurasi.js`](../web/js/konfigurasi.js).
  - Until then, the history section says that Google Sheets is not connected yet.
  - Deployment steps: [apps-script/README.md](../apps-script/README.md).

## 6. Real device or Wokwi simulation

- The switch at the top chooses "Alat asli" (`hydrosense-tt48-kel9`, the default) or "Simulasi Wokwi" (`hydrosense-tt48-kel9-wokwi`).
- The choice is remembered in the browser, and a link with `?alat=wokwi` opens the simulation directly.
- Switching unsubscribes from the old topics, subscribes to the new ones, and clears the screen.
- When the device arrives, nothing in `web/` changes. The team fills in `rahasia.h`, calibrates `konfigurasi.h`, uploads the firmware, and picks "Alat asli".

## 7. Installing the app on a phone

1. Open the public address in Chrome on Android, or Safari on an iPhone.
2. Install it:
   - Chrome: open the menu (⋮) and choose **Install app** or **Add to Home screen**.
   - Safari: tap **Share** and choose **Add to Home Screen**.
3. The app opens without the browser bar.

![The dashboard on a phone](images/web-dashboard-phone.webp)

Without internet, it still opens from the copy kept by the service worker (`web/sw.js`) and says that live data needs an internet connection.

## 8. Files

| File | Job |
|---|---|
| `web/index.html` | The one page: menu, status, readings, pump control, charts, history, about |
| `web/css/gaya.css` | All styles; colors and sizes as variables at the top |
| `web/js/konfigurasi.js` | Every setting: broker address, device IDs, timings, Sheets address. The website's `konfigurasi.h` |
| `web/js/koneksi.js` | MQTT: connect, subscribe, receive, send a command, wait for its ack. The website's `jaringan.ino` |
| `web/js/tampilan.js` | Puts values, statuses and command results on the page |
| `web/js/grafik.js` | The live chart and the history chart |
| `web/js/riwayat.js` | Reads the history from Google Sheets; builds the CSV |
| `web/js/aplikasi.js` | Starts everything: device choice, connection, buttons, menu, service worker |
| `web/sw.js` | Service worker: network first, the saved copy when offline; never stores MQTT or the history |
| `web/manifest.webmanifest`, `web/icons/` | App name, colors and icons for installing |
| `web/vendor/`, `web/fonts/` | Third-party files with their licenses (below) |

Third-party files, copied into the repository so the app works without a CDN:

| File | Source | Version | License |
|---|---|---|---|
| `vendor/mqtt-5.17.0.min.js` | MQTT.js browser build | 5.17.0 | MIT (`vendor/LICENSE-mqtt.txt`) |
| `vendor/chart-4.6.3.umd.min.js` | Chart.js UMD build | 4.6.3 | MIT (`vendor/LICENSE-chartjs.txt`) |
| `fonts/outfit.woff2` | Outfit font, Latin subset | Google Fonts v15 | SIL Open Font License (`fonts/OFL.txt`) |

The layout and component styles follow the free [TailAdmin](https://github.com/TailAdmin/tailadmin-free-tailwind-dashboard-template) dashboard template (MIT), rewritten as plain CSS; five menu icons are copied from it ([`vendor/LICENSE-tailadmin.txt`](../web/vendor/LICENSE-tailadmin.txt)).

## 9. Limits

- **Public broker:** the broker has no password. Anyone who knows the topics can read the data and send commands, with or without this website. The safety rules on the ESP32 still decide every command. See [SECURITY.md](../SECURITY.md).
- **No login:** the website has no accounts, so anyone with the address can use the controls.
- **History:** it works only after the Google Sheet and the Apps Script are set up, and it only has rows from the real device. The Wokwi simulation cannot reach Google.
- **Hardware:** the first run on the real board worked; the measured tests are still open (tests U5, U8–U11, U15 in [testing](testing.md)).
- **Telegram:** alerts are sent by the ESP32, not by the website.
