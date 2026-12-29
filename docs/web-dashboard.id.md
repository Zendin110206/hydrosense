[English](web-dashboard.md) | **Bahasa Indonesia**

# Web dashboard

Dashboard HydroSense adalah halaman web yang menampilkan bacaan alat secara langsung dan bisa menyalakan atau mematikan kedua pompa. Halaman ini juga PWA (progressive web app), jadi bisa dipasang di HP dan dibuka seperti aplikasi. Kodenya HTML, CSS, dan JavaScript biasa. Tidak ada framework dan tidak ada proses build: file di [`web/`](../web/) persis file yang dimuat browser.

Teks di layar berbahasa Indonesia, sama seperti alat.

**Status (29 Desember 2026):**
- Sudah diuji di browser dengan broker publik sungguhan:
  - memakai firmware asli yang berjalan di simulasi Wokwi;
  - memakai pengirim uji untuk kasus yang tidak bisa dibuat simulasi.
- Data live dan perintah pompa bekerja dengan papan asli pada 23 Desember 2026.
- Google Sheet dan web app Apps Script sudah dipasang dan terhubung; pembacaan riwayat dan ekspor CSV bekerja di browser pada 29 Desember 2026 (pencatatan berkelanjutan dari ESP32 masih terbuka pada uji U13).

Hasilnya ada di [pengujian](testing.id.md#web-dashboard).

![Dashboard di laptop](images/web-dashboard.webp)

*Dashboard di laptop, dengan bacaan dari pesan uji berformat alat pada topik simulasi (15 Desember 2026).*

## 1. Alamat dan cara menjalankan di laptop

- Alamat publik, setelah workflow Pages berjalan: https://zendin110206.github.io/hydrosense/
- Untuk langsung membuka simulasi Wokwi, tambahkan `?alat=wokwi` di belakang alamat.
- Untuk menjalankannya di laptop sendiri, nyalakan web server kecil di folder repositori:

  ```sh
  python -m http.server 8000 --directory web
  ```

  Lalu buka http://localhost:8000. Membuka `index.html` langsung sebagai file tidak bisa, karena browser hanya menjalankan service worker dan modul JavaScript dari `localhost` atau HTTPS.

## 2. Dari sensor ke layar

Website tidak pernah berbicara langsung dengan ESP32. Keduanya tersambung ke broker MQTT yang sama (perantara pesan di internet), dan broker meneruskan pesan di antara keduanya.

```mermaid
sequenceDiagram
    participant E as ESP32
    participant B as Broker MQTT (HiveMQ)
    participant W as Website (koneksi.js)
    participant P as Halaman (tampilan.js)
    W->>B: sambung (wss, port 8884), berlangganan data, status, ack
    E->>B: kirim hydrosense/ID/data tiap 5 detik
    B->>W: pesan yang sama
    W->>P: tampilkanData(data, jam tiba)
    P->>P: tampilkan angka, status, dan keadaan pompa
```

**Langkah 1. ESP32 mengirim bacaan.** Setiap 5 detik, `kirimDataMqtt()` di `firmware/HydroSense/jaringan.ino` mengirim satu pesan JSON ke `hydrosense/<DEVICE_ID>/data`:

```json
{"t_udara":28.4,"rh":71,"t_air":24.0,"tds":682,"tds_mv":1658,"tds_estimasi":0,"level":71,"jarak_cm":12.2,"st":{"tds":0,"suhu":0,"level":0,"total":0},"err":{"sonar":0,"ds18b20":0,"tds":0,"dht":0},"pompa_sir":1,"pompa_isi":0,"mode_sir":0,"mode_isi":0,"isi_gagal":0,"uptime":125}
```

**Langkah 2. Website tersambung ke broker.** `mulaiKoneksi()` di [`web/js/koneksi.js`](../web/js/koneksi.js) memakai pustaka MQTT.js. Browser wajib memakai WebSocket aman (`wss://mqtt-dashboard.com:8884/mqtt`) dan memakai ID klien sendiri, tidak pernah ID alat:

```js
klien = mqtt.connect(PENGATURAN.alamatBroker, {
  clientId: 'hydrosense-web-' + hurufAcak(8),  // ID sendiri, tidak pernah ID alat
  clean: true,                                 // broker tidak perlu menyimpan sesi lama
  reconnectPeriod: PENGATURAN.jedaSambungUlangMs,  // putus? coba lagi otomatis
  keepalive: 30,                               // kabari broker tiap 30 detik bahwa kita masih ada
  connectTimeout: 10000,
});
```

**Langkah 3. Berlangganan topik alat.** Setiap kali tersambung, termasuk setelah sambung ulang, `langganan()` meminta tiga topik milik alat yang dipilih ke broker:

```js
klien.subscribe([topikAlat(alat, 'data'), topikAlat(alat, 'status'), topikAlat(alat, 'ack')], { qos: 0 });
```

**Langkah 4. Pesan tiba.** Broker meneruskan bacaan itu, lalu MQTT.js memanggil `terimaPesan(topik, isi)`:
- Bagian terakhir topik dibaca (`data`, `status`, atau `ack`).
- Untuk data dan ack, teks diubah menjadi objek dengan `JSON.parse`. Pesan yang rusak dilewati, jadi halaman tetap jalan.
- Bacaan diserahkan ke halaman, beserta jam pesan itu tiba:

```js
const jenis = topik.split('/')[2];   // 'data', 'status', atau 'ack'
...
if (jenis === 'data') {
  halaman.tampilkanData(pesan, Date.now());   // catat juga jam pesan tiba
}
```

**Langkah 5. Halaman menampilkannya.**
- `tampilkanData()` di [`web/js/tampilan.js`](../web/js/tampilan.js) menulis angka ke kartu dan menampilkan status yang diputuskan alat (`st.total`: 0 NORMAL, 1 WASPADA, 2 BAHAYA, 3 SENSOR ERROR). Website tidak pernah menghitung status sendiri dari angka.
- [`web/js/grafik.js`](../web/js/grafik.js) menambah satu titik di grafik live.

Dari pesan dikirim sampai tampil di layar sekitar 0,2 detik pada uji di browser.

## 3. Dari tombol ke pompa dan kembali

```mermaid
sequenceDiagram
    participant P as Halaman
    participant W as Website (koneksi.js)
    participant B as Broker MQTT
    participant E as ESP32
    P->>W: tombol Off pompa sirkulasi
    W->>B: kirim "sir:off#k7qa12" ke cmd (tidak retained)
    B->>E: perintah
    E->>E: cek pengaman, lalu jalankan atau tolak
    E->>B: kirim ack dengan id "k7qa12"
    B->>W: ack
    W->>P: "Diterima" atau "Ditolak: alasan", keadaan pompa dari ack
```

**Langkah 1. Tombol menjadi perintah.**
- Tombol Auto, On, dan Off memakai kata kontrak: `sir:auto`, `sir:on`, dan `sir:off` untuk pompa sirkulasi, serta `isi:auto`, `isi:on`, dan `isi:off` untuk pompa isi ulang.
- Tombol Reset alarm mengirim `reset`.

**Langkah 2. Perintah diberi nomor.**
- `kirimPerintah()` menambahkan `#` dan nomor dari awalan acak pendek dan penghitung, misalnya `sir:off#k7qa12`, supaya browser ini bisa mengenali balasan untuk dirinya.
- Perintah dikirim dengan `retain: false`. Perintah yang retained akan dikirim ulang setiap kali alat tersambung lagi, lalu alat menjalankannya lagi.

```js
klien.publish(topikAlat(idAlat, 'cmd'), perintah + '#' + nomor, { qos: 0, retain: false });
```

**Langkah 3. ESP32 memutuskan.**
- `terimaPesanMqtt()` di `jaringan.ino` memisahkan teks di tanda `#`.
- `jalankanPerintah()` di `pompa.ino` memeriksa aturan pengaman. Misalnya, `sir:on` ditolak selama level tandon terlalu rendah.
- Alat membalas di `hydrosense/<DEVICE_ID>/ack` dengan id yang sama, hasilnya, alasannya, dan keadaan pompa yang sebenarnya.

**Langkah 4. Website menampilkan jawaban, bukan tombol.**
- `terimaAck()` mencari perintah dari id-nya, lalu melaporkan "Diterima" atau "Ditolak" beserta alasannya.
- Keadaan dan mode pompa di halaman diambil dari ack dan dari data berikutnya, tidak pernah dari tombol yang ditekan. Menekan tombol hanya permintaan; alat boleh menolaknya.

**Langkah 5. Aturan 5 detik.**
- Jika ack tidak datang dalam 5 detik, halaman menampilkan "Tidak terkonfirmasi" dan tombol bisa dipakai lagi.
- Ack yang terlambat tetap memperbarui hasilnya.
- Selama satu pompa menunggu balasan, tombolnya dinonaktifkan, jadi hanya ada satu perintah per pompa yang sedang berjalan.

Alasan yang bisa dikirim alat dan tulisan di halaman:

| Alasan dari alat | Tampil di halaman |
|---|---|
| `sensor level error` | sensor level bermasalah |
| `level rendah` | level air terlalu rendah |
| `isi gagal, reset dulu` | alarm ISI GAGAL aktif, tekan Reset alarm dulu |
| `tandon sudah penuh` | tandon sudah penuh |
| `perintah tidak dikenal` | perintah tidak dikenal |

Alasan aslinya juga ditampilkan dalam catatan kecil, supaya tim bisa mencocokkannya dengan kode.

## 4. Online, offline, dan data lama

- **Online:** setelah tersambung, alat mengirim `online` di `.../status` dengan tanda retained, jadi broker menyimpannya dan website yang dibuka belakangan langsung tahu keadaannya.
- **Offline:** alat juga mendaftarkan Last Will (pesan terakhir) ke broker, yaitu `offline`. Jika alat tiba-tiba hilang (listrik padam, WiFi putus), broker mengirim pesan itu setelah koneksinya habis waktu, sekitar 20 detik pada uji.
- **Data lama:** habis waktu itu agak lama, jadi halaman juga mengawasi datanya sendiri. Setelah 15 detik tanpa pesan data (tiga kali interval), halaman menulis "data lama" dan angkanya dibuat abu-abu.
- Selama broker terputus atau alat offline, kontrol pompa dinonaktifkan dan halaman menuliskan alasannya.

## 5. Riwayat dari Google Sheets dan CSV

- **Asal riwayat:** ESP32 menulis satu baris per menit ke Google Sheet lewat [`apps-script/Code.gs`](../apps-script/Code.gs).
- **Cara website membacanya:** [`web/js/riwayat.js`](../web/js/riwayat.js) meminta baris ke web app Apps Script yang sama:

  ```text
  <alamat Apps Script>?aksi=riwayat&id=<DEVICE_ID>&jam=24
  ```

  Jawabannya JSON berisi baris 6, 24, atau 72 jam terakhir, yang terlama lebih dulu.
- **Tanpa token di website:** membaca tidak butuh token, dan website tidak menyimpan rahasia apa pun. Menulis ke sheet tetap butuh token yang hanya diketahui alat.
- **CSV:** "Unduh CSV" membuat file langsung di browser dari baris yang sudah dimuat (waktu setempat, satu baris judul).
- **Mengisi alamat:**
  - Alamat Apps Script diisi di `alamatSheets` dalam [`web/js/konfigurasi.js`](../web/js/konfigurasi.js).
  - Sebelum itu, bagian riwayat menulis bahwa Google Sheets belum dihubungkan.
  - Langkah pemasangan: [apps-script/README.id.md](../apps-script/README.id.md).

## 6. Alat asli atau simulasi Wokwi

- Pilihan di atas halaman memilih "Alat asli" (`hydrosense-tt48-kel9`, bawaan) atau "Simulasi Wokwi" (`hydrosense-tt48-kel9-wokwi`).
- Pilihan itu diingat browser, dan tautan dengan `?alat=wokwi` langsung membuka simulasi.
- Saat berpindah, langganan topik lama dihentikan, topik baru dilanggani, dan layar dikosongkan.
- Saat alat datang, tidak ada yang berubah di `web/`. Tim cukup mengisi `rahasia.h`, mengkalibrasi `konfigurasi.h`, meng-upload firmware, lalu memilih "Alat asli".

## 7. Memasang aplikasi di HP

1. Buka alamat publiknya di Chrome di Android, atau Safari di iPhone.
2. Pasang aplikasinya:
   - Chrome: buka menu (⋮), lalu pilih **Instal aplikasi** atau **Tambahkan ke layar utama**.
   - Safari: ketuk **Bagikan**, lalu pilih **Tambahkan ke Layar Utama**.
3. Aplikasinya terbuka tanpa bilah browser.

![Dashboard di HP](images/web-dashboard-phone.webp)

Tanpa internet, aplikasi tetap terbuka dari salinan yang disimpan service worker (`web/sw.js`) dan memberi tahu bahwa data live butuh koneksi internet.

## 8. File

| File | Tugas |
|---|---|
| `web/index.html` | Satu-satunya halaman: menu, status, bacaan, kontrol pompa, grafik, riwayat, tentang |
| `web/css/gaya.css` | Semua tampilan; warna dan ukuran sebagai variabel di bagian atas |
| `web/js/konfigurasi.js` | Semua setelan: alamat broker, ID alat, waktu, alamat Sheets. `konfigurasi.h`-nya website |
| `web/js/koneksi.js` | MQTT: sambung, berlangganan, terima, kirim perintah, tunggu ack. `jaringan.ino`-nya website |
| `web/js/tampilan.js` | Menaruh angka, status, dan hasil perintah ke halaman |
| `web/js/grafik.js` | Grafik live dan grafik riwayat |
| `web/js/riwayat.js` | Membaca riwayat dari Google Sheets; membuat CSV |
| `web/js/aplikasi.js` | Menjalankan semuanya: pilihan alat, koneksi, tombol, menu, service worker |
| `web/sw.js` | Service worker: jaringan dulu, salinan tersimpan saat offline; tidak pernah menyimpan MQTT atau riwayat |
| `web/manifest.webmanifest`, `web/icons/` | Nama aplikasi, warna, dan ikon untuk dipasang |
| `web/vendor/`, `web/fonts/` | File pihak ketiga beserta lisensinya (di bawah) |

File pihak ketiga, disalin ke repositori supaya aplikasi jalan tanpa CDN:

| File | Sumber | Versi | Lisensi |
|---|---|---|---|
| `vendor/mqtt-5.17.0.min.js` | MQTT.js versi browser | 5.17.0 | MIT (`vendor/LICENSE-mqtt.txt`) |
| `vendor/chart-4.6.3.umd.min.js` | Chart.js versi UMD | 4.6.3 | MIT (`vendor/LICENSE-chartjs.txt`) |
| `fonts/outfit.woff2` | Huruf Outfit, subset Latin | Google Fonts v15 | SIL Open Font License (`fonts/OFL.txt`) |

Tata letak dan gaya komponennya mengikuti template dashboard gratis [TailAdmin](https://github.com/TailAdmin/tailadmin-free-tailwind-dashboard-template) (MIT), ditulis ulang sebagai CSS biasa; lima ikon menu disalin dari template itu ([`vendor/LICENSE-tailadmin.txt`](../web/vendor/LICENSE-tailadmin.txt)).

## 9. Batasan

- **Broker publik:** broker tidak memakai kata sandi. Siapa pun yang tahu topiknya bisa membaca data dan mengirim perintah, dengan atau tanpa website ini. Aturan pengaman di ESP32 tetap memutuskan setiap perintah. Lihat [SECURITY.id.md](../SECURITY.id.md).
- **Tanpa login:** website tidak punya akun, jadi siapa pun yang tahu alamatnya bisa memakai kontrolnya.
- **Riwayat:** baru berfungsi setelah Google Sheet dan Apps Script dipasang, dan isinya hanya baris dari alat asli. Simulasi Wokwi tidak bisa menjangkau Google.
- **Perangkat keras:** percobaan pertama di papan asli berhasil; uji terukurnya masih terbuka (uji U5, U8–U11, U15 di [pengujian](testing.id.md)).
- **Telegram:** peringatan dikirim oleh ESP32, bukan oleh website.
