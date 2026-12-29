# HydroSense

Pemantauan dan kendali hidroponik NFT berbasis ESP32.

[![CI](https://github.com/Zendin110206/hydrosense/actions/workflows/ci.yml/badge.svg)](https://github.com/Zendin110206/hydrosense/actions/workflows/ci.yml) [![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[English](README.md) | **Bahasa Indonesia**

## Apa yang dilakukan

HydroSense memantau tandon nutrisi pada rak NFT (nutrient film technique) dua tingkat untuk selada. ESP32 membaca empat sensor setiap 2 detik dan menentukan satu status. Alat ini menyalakan dan mematikan dua pompa 12 V dengan aturan pengaman yang juga berlaku untuk perintah manual, menampilkan hasilnya di LCD, LED, dan buzzer, lalu mengirim data lewat MQTT ke dashboard web, peringatan ke Telegram, dan riwayat ke Google Sheets. Pengaman pompa berjalan di ESP32 sendiri dan tetap bekerja tanpa internet.

HydroSense tidak mengukur pH; tim mengecek pH dan menambah nutrisi secara manual.

![Blok diagram: sensor, ESP32, keluaran, dan layanan cloud](docs/images/overview.id.webp)

## Fitur

- **Pengukuran:** kadar nutrisi (TDS dalam ppm, dikoreksi suhu air), suhu air, level tandon, serta suhu dan kelembapan udara.
- **Status:** NORMAL, WASPADA, BAHAYA, atau SENSOR ERROR, diambil dari parameter yang paling buruk.
- **Kendali pompa dengan pengaman di semua mode:** pompa sirkulasi dikunci di bawah 15 % dan dibuka lagi mulai 25 %; pompa isi ulang bekerja dari 30 % sampai 80 %, harus menaikkan air 2 cm setiap 90 detik, dan berhenti setelah paling lama 10 menit. Setiap pompa punya mode Auto, On, dan Off, dan mode On tidak bisa melewati aturan pengaman.
- **Indikator di lokasi:** LCD 16 × 2 dengan tiga halaman, LED hijau / kuning / merah, buzzer.
- **MQTT:** data setiap 5 detik, perintah pompa dari website, dan balasan (ack) untuk setiap perintah.
- **Dashboard web (PWA):** bacaan dan status secara langsung, kontrol pompa yang menampilkan jawaban alat, grafik live dan riwayat, serta unduh CSV; bisa dipasang di HP. Lihat [docs/web-dashboard.id.md](docs/web-dashboard.id.md).
- **Notifikasi Telegram** saat status berubah, dan pencatatan ke **Google Sheets** setiap 60 detik.
- **Deteksi sensor rusak:** tiga kali gagal berturut-turut membuat sensor dinyatakan rusak. Untuk sensor level, suhu air, dan TDS artinya SENSOR ERROR; untuk DHT22 hanya peringatan. Sensor level yang rusak mematikan kedua pompa.
- **Simulasi Wokwi** dengan firmware yang sama.

## Status proyek (29 Desember 2026)

- **Sudah di-compile:** ketiga sketch, untuk ESP32 Dev Module dan DOIT ESP32 DEVKIT V1 dengan versi yang dikunci, di laptop dan di CI.
- **Sudah disimulasikan:** skenario Wokwi A–H pada 12 Desember 2026 ([hasil](docs/testing.id.md)).
- **Pertama kali di papan asli:** pada 23 Desember 2026, dengan listrik USB, sensor, LCD, alarm, relay, WiFi, dan website bekerja bersama ([hasil](docs/testing.id.md#pertama-kali-di-papan-asli-23-desember-2026)). Pompa, catu 12 V, dan uji U1–U15 masih terbuka.
- **Website:** dibuat di [`web/`](web/) dan diuji di browser pada 15 Desember 2026 dengan firmware di simulasi Wokwi dan dengan pesan uji, lalu pada 23 Desember 2026 dengan alat asli. Bagian riwayat sudah terhubung ke Google Sheet dan web app Apps Script yang terpasang (diverifikasi di browser pada 29 Desember 2026); pencatatan berkelanjutan dari ESP32 menunggu uji U13. Alamat setelah diterbitkan: https://zendin110206.github.io/hydrosense/. Panduan: [docs/web-dashboard.id.md](docs/web-dashboard.id.md).

## Perangkat keras sekilas

| Komponen | Pin ESP32 |
|---|---|
| Sensor ultrasonik JSN-SR04T (level tandon) | TRIG 26, ECHO 27 (lewat pembagi 1 kΩ / 1,8 kΩ) |
| DS18B20 (suhu air) | 13 (pull-up 4,7 kΩ) |
| Sensor TDS DFRobot SEN0244 | 34 (ADC1) |
| DHT22 (suhu dan kelembapan udara) | 4 |
| LCD I2C 16 × 2 | SDA 21, SCL 22 |
| LED hijau / kuning / merah | 16 / 17 / 32 |
| Buzzer, lewat transistor 2N2222 | 33 |
| Relay 1, pompa sirkulasi / relay 2, pompa isi ulang | 23 / 25 |

Adaptor 12 V 5 A memberi daya untuk pompa dan papan. Modul LM2596 membuat 5 V untuk ESP32, relay, LCD, sensor ultrasonik, dan buzzer; ESP32 memberi 3,3 V untuk DHT22, DS18B20, dan sensor TDS. Komponen, daya, dan header papan: [docs/hardware.id.md](docs/hardware.id.md).

## Isi repositori

```text
firmware/HydroSense/     firmware utama ESP32: satu sketch Arduino, satu tab per tugas
firmware/uji_perangkat/  menu uji papan di lokasi
apps-script/             Google Apps Script yang menulis baris ke Google Sheets
simulation/wokwi/        rangkaian Wokwi dan sketch simulasi hasil generator
tools/                   skrip yang membuat sketch Wokwi dari firmware
web/                     dashboard web (PWA): HTML, CSS, dan JavaScript biasa, tanpa proses build
docs/                    panduan dalam bahasa Inggris dan Indonesia, beserta gambar
.github/                 workflow CI, templat, Dependabot
```

## Mulai cepat

1. Pasang Arduino IDE 2 dan paket board **esp32 by Espressif Systems** versi **3.3.0**.
2. Pasang enam library yang tercantum di [memulai](docs/getting-started.id.md).
3. Salin `firmware/HydroSense/rahasia_contoh.h` menjadi `rahasia.h` di folder yang sama, lalu isi nama dan password WiFi.
4. Upload `firmware/uji_perangkat` lebih dulu dan cek LCD, LED, buzzer, relay, dan sensor dengan pompa belum dipasang.
5. Isi nilai kalibrasi, pilih **ESP32 Dev Module** (atau **DOIT ESP32 DEVKIT V1**) dan port-nya, lalu upload `firmware/HydroSense`. Buka Serial Monitor pada 115200 baud.

Langkah lengkapnya: [docs/getting-started.id.md](docs/getting-started.id.md). Untuk memantau alat dan mengatur pompa, buka [dashboard web](docs/web-dashboard.id.md).

## Konfigurasi dan kalibrasi

Semua angka yang bisa diatur ada di `firmware/HydroSense/konfigurasi.h`: pin, jarak tandon, faktor TDS, alamat LCD, polaritas relay, batas status, aturan pompa, dan interval waktu. Password WiFi dan token layanan ada di `rahasia.h`, yang diabaikan Git. Apa yang harus diukur di lokasi: [docs/calibration.id.md](docs/calibration.id.md).

## Antarmuka MQTT

Broker `broker.hivemq.com`: alat memakai port 1883, website memakai WebSocket aman di port 8884.

| Topik | Arah | Isi |
|---|---|---|
| `hydrosense/<DEVICE_ID>/data` | alat → website | JSON bacaan sensor setiap 5 detik |
| `hydrosense/<DEVICE_ID>/status` | alat → website | `online` / `offline` (retained, Last Will) |
| `hydrosense/<DEVICE_ID>/cmd` | website → alat | `sir:auto`, `sir:on`, `sir:off`, `isi:auto`, `isi:on`, `isi:off`, `reset` |
| `hydrosense/<DEVICE_ID>/ack` | alat → website | diterima atau ditolak, beserta alasan dan keadaan pompa |

Semua format pesan: [docs/mqtt-contract.id.md](docs/mqtt-contract.id.md). Cara website memakainya: [docs/web-dashboard.id.md](docs/web-dashboard.id.md). Cara kerja firmware di dalamnya: [docs/architecture.id.md](docs/architecture.id.md).

## Simulasi

Firmware bisa dijalankan di simulator browser [Wokwi](https://wokwi.com) dengan komponen pengganti: HC-SR04 untuk JSN-SR04T dan potensiometer untuk probe TDS. Lihat [simulation/wokwi/README.id.md](simulation/wokwi/README.id.md).

## Keamanan

Rahasia disimpan di `rahasia.h` dan tidak pernah di-commit. Alat memakai broker MQTT publik tanpa password, jadi siapa pun yang tahu topiknya bisa membaca data dan mengirim perintah. Aturan pengaman di ESP32 tetap berlaku untuk setiap perintah, tetapi susunan ini hanya untuk uji yang diawasi. Lihat [SECURITY.id.md](SECURITY.id.md).

## Bahasa

Nama-nama di kode dan komentarnya memakai bahasa Indonesia, bahasa kerja tim. Dokumentasi tersedia dalam bahasa Inggris dan Indonesia.

## Tim

Proyek mata kuliah Mikroprosesor dan IoT, Telkom University, 2026. Peran dari proposal proyek, diperbarui pada Desember 2026:

| Anggota | Peran |
|---|---|
| Richo Alifian Nokie | Firmware dan IoT |
| Gading Rizky Maulana | Perancangan sistem dan validasi |
| Ariq Marwan Permana | Pencatatan data (Google Sheets) |
| Muhammad Zaenal Abidin Abdurrahman | Perangkat keras, mekanik, desain 3D, bot Telegram, dan dashboard web |

Pengkabelan papan di [docs/hardware.id.md](docs/hardware.id.md) disusun dari panduan perakitan papan karya Richo Alifian Nokie.

## Kontribusi dan lisensi

Cara tim bekerja: [CONTRIBUTING.id.md](CONTRIBUTING.id.md). Riwayat perubahan: [CHANGELOG.md](CHANGELOG.md). HydroSense dirilis dengan [Lisensi MIT](LICENSE).
