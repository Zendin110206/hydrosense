[English](getting-started.md) | **Bahasa Indonesia**

# Memulai

Dari laptop kosong sampai HydroSense berjalan di papan.

**Status (13 Desember 2026):** sketch berhasil di-compile dengan versi di bawah ini, di laptop dan di CI. Sketch belum pernah di-upload ke papan asli.

## 1. Pasang Arduino IDE 2

Unduh Arduino IDE 2 dari https://www.arduino.cc/en/software, lalu pasang.

## 2. Tambahkan paket board ESP32

1. Buka **File → Preferences**. Di **Additional boards manager URLs**, tambahkan:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Buka **Tools → Board → Boards Manager**, cari `esp32`, pilih **esp32 by Espressif Systems**, pilih versi **3.3.0**, lalu klik **Install**.

Kode di-compile dengan versi 3.3.0 di CI. Tetap pakai versi itu kecuali tim memutuskan pindah versi.

## 3. Pasang library

Buka **Tools → Manage Libraries**, cari setiap nama, pilih versinya, lalu pasang:

| Library | Versi | Keterangan |
|---|---|---|
| PubSubClient | 2.8 | klien MQTT |
| LiquidCrystal I2C | 1.1.2 | yang dibuat Frank de Brabander |
| DHT sensor library | 1.4.7 | buatan Adafruit |
| Adafruit Unified Sensor | 1.1.15 | dibutuhkan library DHT |
| OneWire | 2.3.8 | jalur 1-Wire untuk DS18B20 |
| DallasTemperature | 4.0.3 | pembacaan DS18B20 |

Library lain (`WiFi`, `HTTPClient`, `WiFiClientSecure`, `Wire`) sudah ikut dalam paket board ESP32.

## 4. Buat `rahasia.h`

`rahasia.h` berisi password WiFi dan token layanan. File ini diabaikan Git; jangan pernah di-commit.

1. Di folder `firmware/HydroSense/`, salin `rahasia_contoh.h` lalu beri nama salinannya `rahasia.h`.
2. Isi `WIFI_SSID` dan `WIFI_PASSWORD` sesuai WiFi di lokasi rak. ESP32 hanya bisa memakai WiFi 2,4 GHz. `WIFI_SSID_2` dan `WIFI_PASSWORD_2` untuk jaringan cadangan, misalnya hotspot HP; alat mencoba keduanya bergantian tiap 15 detik sampai salah satu tersambung.
3. Nilai Telegram dan Google Sheets boleh dibiarkan kosong. Selama kosong, fitur tersebut mati sendiri; sensor dan pompa tidak terpengaruh.

**Telegram (opsional).** Di Telegram, buka @BotFather, kirim `/newbot`, lalu ikuti langkahnya; BotFather memberikan token bot. Kirim `/start` ke bot barumu (atau masukkan bot ke grup tim lalu kirim `/start` di sana). Lalu buka `https://api.telegram.org/bot<token>/getUpdates` di browser: angka setelah `"chat":{"id":` adalah chat id (id grup diawali tanda `-`). Isi token ke `TELEGRAM_BOT_TOKEN` dan chat id ke `TELEGRAM_CHAT_ID`.

**Google Sheets (opsional).** Lihat [apps-script/README.id.md](../apps-script/README.id.md).

## 5. Buka sketch dan pilih board

1. Buka `firmware/HydroSense/HydroSense.ino`. File lain di folder yang sama ikut terbuka sebagai tab.
2. **Tools → Board → esp32 → ESP32 Dev Module** (atau **DOIT ESP32 DEVKIT V1**).
3. Sambungkan ESP32 dengan kabel USB yang bisa mengirim data, lalu pilih port-nya di **Tools → Port**.
4. Klik **Verify** (✓). Proses harus selesai tanpa error.

Jika `rahasia.h` belum dibuat, compiler menampilkan peringatan ini:

```text
#warning "rahasia.h belum dibuat: memakai rahasia_contoh.h, WiFi tidak akan tersambung"
```

Itu memang disengaja. Sketch tetap ter-compile dengan nilai contoh; hanya WiFi yang tidak akan tersambung. Peringatan lain yang mungkin muncul berasal dari library dan inti ESP32, bukan dari kode HydroSense.

## 6. Uji papan dulu dengan `uji_perangkat`

Lakukan ini sebelum firmware utama, dan **sebelum pompa dipasang**.

1. Buka `firmware/uji_perangkat/uji_perangkat.ino`, lalu upload.
2. Buka **Tools → Serial Monitor**, pilih **115200 baud** dan akhir baris **New Line**.
3. Ketik angka lalu tekan Enter:

| Menu | Uji |
|---|---|
| 1 | Mencari alamat I2C LCD |
| 2 | Menulis teks di LCD |
| 3 | LED hijau, kuning, dan merah, masing-masing satu detik |
| 4 | Buzzer selama satu detik |
| 5 | Relay 1 (sirkulasi, H4): menyala 3 detik, lalu mati |
| 6 | Relay 2 (isi ulang, H7): menyala 3 detik, lalu mati |
| 7 | Membaca semua sensor 10 kali: jarak, suhu air, tegangan TDS, udara |

Catat alamat LCD dan angka jaraknya; keduanya dipakai untuk [kalibrasi](calibration.id.md). Pemeriksaan sambungan yang harus dilakukan sebelum langkah ini ada di [perangkat keras](hardware.id.md#sebelum-memasang-pompa).

## 7. Upload firmware utama

1. Tulis nilai kalibrasi ke `konfigurasi.h` ([kalibrasi](calibration.id.md)).
2. Buka `firmware/HydroSense/HydroSense.ino`, lalu klik **Upload**.
3. Buka Serial Monitor pada 115200 baud. Harus muncul `===== HydroSense mulai =====`, lalu baris `[DATA]` setiap 2 detik, dan `[WIFI] Tersambung` setelah WiFi tersambung. Contoh baris `[DATA]` dari simulasi:

```text
[DATA] Level 71% (jarak 12.2 cm) | Air 24.0C | TDS 682 ppm (1658 mV) | Udara 28.4C 71% | NORMAL | Sirkulasi ON (Auto) | Isi OFF (Auto)
```

## Masalah yang sering muncul

| Gejala | Kemungkinan penyebab | Yang dicoba |
|---|---|---|
| Upload gagal dengan "Failed to connect" | ESP32 belum masuk mode upload | Tahan tombol BOOT selama muncul "Connecting..."; pastikan kabel USB bisa mengirim data |
| Port tidak muncul | Driver USB belum ada | Pasang driver CP210x atau CH340, sesuai chip di papan |
| LCD menyala tanpa tulisan | Kontras atau alamat | Putar potensiometer biru di modul LCD; cek alamat dengan menu 1 |
| `SENSOR ERROR`, LCD menulis `Cek ULTRASONIK` | Sambungan H6, air masuk zona buta, atau kalibrasi salah | Baca jarak mentah dengan menu 7; di bawah sekitar 25 cm sensor tidak bisa melihat air |
| Suhu air −127 °C | DS18B20 tidak terbaca | Cek H5 dan R3; saat mulai, Serial Monitor menulis jumlah DS18B20 yang ditemukan |
| TDS selalu 0 | Probe di udara atau sambungan H10 | Celupkan probe ke air dan perhatikan nilai mV |
| Relay bekerja terbalik | Polaritas relay | Ubah `RELAY_AKTIF_LOW` ([kalibrasi](calibration.id.md)) |
| ESP32 restart saat pompa menyala | Tegangan 5 V turun atau lonjakan motor | Cek dioda 1N4007 dan C1; jauhkan kabel pompa dari kabel sinyal |
| `[WIFI] Terputus` terus berulang | Nama atau password salah, atau WiFi 5 GHz | Cek `rahasia.h`; ESP32 butuh WiFi 2,4 GHz |
| `[MQTT] ... gagal (kode -2)` | Broker tidak terjangkau | Sebagian jaringan memblokir port 1883; coba hotspot HP |
