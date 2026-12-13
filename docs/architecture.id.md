[English](architecture.md) | **Bahasa Indonesia**

# Arsitektur

Bagaimana firmware disusun dan apa yang dikerjakannya dari detik ke detik.

**Status (13 Desember 2026):** perilaku di bawah ini diambil dari kode di `firmware/HydroSense/` dan sudah dicek di simulasi Wokwi ([pengujian](testing.id.md)). Perilaku ini belum diuji di alat asli.

![Blok diagram: masukan, ESP32, keluaran, dan layanan cloud](images/overview.webp)

*Blok diagram menggambar satu modul relay 2-channel. Alat yang dirakit memakai dua modul relay 1-channel, di GPIO 23 dan 25.*

## Alur data

Sensor → ESP32, yang memeriksa hasil bacaan, menentukan satu status, dan mengendalikan pompa → indikator di lokasi (LCD, LED, buzzer) dan jaringan (MQTT ke website, Telegram, Google Sheets).

Keselamatan pompa diputuskan oleh ESP32 sendiri. Tidak bergantung pada WiFi, broker, atau website.

## File firmware

Firmware adalah satu sketch Arduino yang dibagi menjadi beberapa tab. Arduino IDE menggabungkan semua tab menjadi satu program saat compile. Nama dan komentar di kode memakai bahasa Indonesia, bahasa kerja tim.

| File | Tugas |
|---|---|
| `HydroSense.ino` | Library, variabel bersama, `setup()`, dan `loop()` |
| `konfigurasi.h` | Semua angka yang boleh diubah: pin, kalibrasi, batas status, aturan pompa, interval waktu, broker MQTT |
| `rahasia_contoh.h` | Templat untuk `rahasia.h` (WiFi, Telegram, Google Sheets). `rahasia.h` tidak pernah di-commit |
| `sensor.ino` | Membaca empat sensor dan memeriksa apakah hasilnya masuk akal |
| `status.ino` | Menentukan NORMAL, WASPADA, BAHAYA, atau SENSOR ERROR |
| `pompa.ino` | Mengendalikan kedua pompa beserta pengamannya dan menjalankan perintah dari website |
| `tampilan.ino` | LED, buzzer, halaman LCD, dan baris ringkasan di Serial Monitor |
| `jaringan.ino` | WiFi, MQTT, perintah yang masuk, dan balasannya (ack) |
| `layanan.ino` | Telegram dan Google Sheets, dikirim oleh tugas di latar belakang |

## Saat menyala (`setup()`)

1. Kedua pin relay diatur OFF sebelum dijadikan output, supaya pompa tidak sempat menyala sesaat ketika ESP32 menyala atau reset. Di ESP32 Arduino core 3.x, `digitalWrite()` sebelum `pinMode()` diabaikan, jadi firmware lebih dulu menulis level OFF langsung ke register GPIO dengan `gpio_set_level()`.
2. Serial (115200 baud), LCD, LED, buzzer, dan sensor disiapkan.
3. WiFi dan MQTT mulai menyambung. `setup()` tidak menunggu sampai tersambung.
4. Tugas latar belakang untuk Telegram dan Google Sheets dijalankan.

## Putaran `loop()`

`loop()` tidak pernah menunggu. Setiap pekerjaan mengecek jam (`millis()`) dan hanya berjalan jika waktunya sudah tiba. Semua interval ada di bagian 9 `konfigurasi.h`.

| Kapan | Apa |
|---|---|
| Setiap 2 detik | Baca sensor → tentukan status → kendalikan pompa → cetak satu baris `[DATA]` → titip pesan Telegram jika status berubah |
| Setiap 3 detik | Tampilkan halaman LCD berikutnya |
| Setiap putaran | Perbarui LED dan buzzer (berkedip per 0,5 detik); jaga WiFi dan MQTT; proses perintah yang masuk |
| Setiap 5 detik | Kirim pesan data (hanya saat tersambung) |
| Setiap 60 detik | Titip satu baris untuk Google Sheets (hanya jika `SHEETS_URL` diisi) |

LCD menampilkan tiga halaman bergantian: TDS, suhu air, level, dan status (atau `SENSOR ERROR` dan `Cek <sensor>`); suhu udara, kelembapan, dan keadaan WiFi/MQTT; kedua pompa beserta mode-nya.

![Flowchart program utama](images/main-loop.webp)

## Membaca sensor

- **Level (JSN-SR04T).** Tiga kali ukur dengan jeda 60 ms; yang dipakai nilai tengahnya (median), jadi satu pantulan aneh diabaikan. Jarak = waktu pantul dalam µs ÷ 58. Hasil hanya diterima jika berada di antara jarak penuh dan jarak kosong (ditambah toleransi). Level % = (kosong − jarak) ÷ (kosong − penuh) × 100.
- **Suhu air (DS18B20).** Firmware meminta pengukuran baru lalu mengambil hasilnya di putaran berikutnya, dua detik kemudian, sehingga tidak pernah menunggu 750 ms yang dibutuhkan sensor. Nilai −127 °C (tidak tersambung), 85 °C (nilai awal sensor), dan nilai di luar 0–50 °C ditolak.
- **TDS (SEN0244).** 20 sampel dengan `analogReadMilliVolts()`, yang memakai kalibrasi ADC bawaan pabrik ESP32, lalu dirata-rata. Bacaan di atas 2400 mV ditolak; keluaran sensor hanya 0–2,3 V. Tegangan dikoreksi ke 25 °C, V25 = V ÷ (1 + 0,02 × (T − 25)), lalu diubah dengan rumus DFRobot: TDS = (133,42 × V25³ − 255,86 × V25² + 857,39 × V25) × 0,5 × K, dengan K faktor kalibrasi. Jika DS18B20 rusak, T = 25 °C dan nilainya ditandai estimasi. Bacaan 0 V tidak dianggap rusak: air yang sangat bersih memang mendekati 0.
- **Udara (DHT22).** Suhu dan kelembapan, hanya sebagai informasi.

Sensor baru dinyatakan rusak setelah **tiga kali gagal berturut-turut** (sekitar 6 detik). Satu kali gagal dianggap derau, dan nilai bagus terakhir tetap dipakai. Sensor level juga dianggap rusak sampai berhasil terbaca pertama kali sejak alat menyala.

## Status

Setiap parameter dinilai NORMAL, WASPADA, atau BAHAYA. Batasnya diambil dari Tabel 4.1 proposal dan disimpan di bagian 6 `konfigurasi.h`.

| Parameter | NORMAL | WASPADA | BAHAYA |
|---|---|---|---|
| TDS (ppm) | 400–700 | 350 sampai di bawah 400, atau di atas 700 sampai 750 | di bawah 350 atau di atas 750 |
| Suhu air (°C) | 15–26 | di atas 26 sampai 28 | di bawah 15 atau di atas 28 |
| Level tandon (%) | 50 atau lebih | 15 sampai di bawah 50 | di bawah 15, atau alarm ISI GAGAL aktif |

Status keseluruhan adalah yang paling buruk dari ketiganya. **SENSOR ERROR** mengalahkan semuanya jika sensor level, DS18B20, atau sensor TDS rusak. DHT22 hanya informasi: jika rusak, LCD menulis `DHT ERR` dan data mencatatnya, tetapi status tidak berubah.

| Status | LED | Buzzer | Halaman pertama LCD |
|---|---|---|---|
| NORMAL | hijau | mati | nilai dan status |
| WASPADA | kuning | mati | nilai dan status |
| BAHAYA | merah | bunyi putus-putus setiap 0,5 detik | nilai dan status |
| SENSOR ERROR | merah berkedip | mati | `SENSOR ERROR` dan `Cek <sensor>` |

## Kendali pompa

Setiap pompa punya mode: Auto, On, atau Off. Saat menyala, kedua pompa dalam mode Auto, dan mode hanya berubah lewat perintah. Aturan pengaman berlaku di semua mode.

**Pompa sirkulasi** (mengalirkan nutrisi ke pipa NFT):

- Pompa mati dan dikunci saat level turun di bawah 15 %, dan kuncinya baru dibuka lagi pada level 25 % atau lebih. Jarak ini mencegah pompa nyala-mati berulang ketika air dari pipa mengalir kembali ke tandon setelah pompa berhenti.
- Jika tidak terkunci, pompa menyala pada mode Auto maupun On; mode Off selalu mematikannya. Untuk pompa ini, mode On dan Auto pada praktiknya sama.
- Pompa selalu mati jika sensor level tidak bisa dipercaya.

![Flowchart pompa sirkulasi](images/circulation.webp)

**Pompa isi ulang** (memindahkan air dari tandon cadangan):

- Satu siklus dimulai saat level di bawah 30 % (atau ada perintah `isi:on`) dan selesai pada 80 %.
- Selama siklus, air harus naik minimal 2 cm dalam setiap jendela 90 detik, dan satu siklus paling lama 10 menit. Jika tidak, pompa dimatikan dan alarm **ISI GAGAL** tetap menyala sampai ada perintah `reset`. Penyebabnya bisa tandon cadangan habis, selang lepas, atau pompa rusak.
- `isi:on` menjalankan satu siklus lalu kembali ke Auto. Mode Off selalu mematikan pompa. Pompa tidak pernah menyala jika sensor level tidak bisa dipercaya atau alarm sedang aktif.

![Flowchart pompa isi ulang](images/refill.webp)

Level pulih 25 %, kenaikan 2 cm, dan batas 10 menit adalah setelan awal. Ketiganya harus ditetapkan ulang dari pengukuran di rak asli ([kalibrasi](calibration.id.md)).

Perintah tidak bisa melewati aturan ini. Misalnya, `sir:on` ditolak selama pompa sirkulasi terkunci, dan `isi:on` ditolak selama ISI GAGAL. Setiap perintah dibalas beserta alasannya ([kontrak MQTT](mqtt-contract.id.md)).

## Pengirim latar belakang: Telegram dan Google Sheets

Satu permintaan HTTPS bisa makan waktu beberapa detik. Supaya `loop()` tidak pernah ikut menunggu, pesan Telegram dan baris Sheets dimasukkan ke antrean (paling banyak 6 titipan), lalu sebuah tugas FreeRTOS kecil di core 0 mengirimnya satu per satu. Saat WiFi putus, tugas ini menunggu paling lama 60 detik untuk setiap titipan, lalu membuangnya. Jika antrean penuh, titipan baru dibuang. Token atau alamat yang dibiarkan kosong di `rahasia.h` mematikan layanan tersebut.

Telegram mendapat pesan setiap kali status keseluruhan berubah, termasuk saat kembali NORMAL. Status yang sama paling banyak diumumkan sekali setiap 10 menit.

## Tanpa jaringan

Sensor, status, LED, buzzer, LCD, dan kedua pompa tetap bekerja tanpa WiFi atau broker. Firmware mencoba WiFi lagi setiap 15 detik dan MQTT setiap 5 detik. Selama terputus, pesan data dilewati, dan titipan Telegram serta Sheets dibuang setelah 60 detik. Jika alat tiba-tiba hilang tanpa pamit, broker yang mengumumkan `offline` atas namanya (Last Will).

## Batasan yang diketahui

- Percobaan menyambung ke MQTT menahan `loop()` selama berlangsung: biasanya sebentar, tetapi di jaringan yang buruk bisa beberapa detik. Pembacaan sensor dan kendali pompa langsung berlanjut setelahnya. Selama itu relay tetap pada keadaan terakhirnya.
- Alarm ISI GAGAL dan mode pompa hanya disimpan di memori. Restart menghapus alarm dan mengembalikan kedua pompa ke Auto.
