/*
 * konfigurasi.h
 *
 * Semua angka yang boleh diubah ada di file ini: pin, kalibrasi,
 * batas status, aturan pompa, dan waktu. Saat kalibrasi di lokasi,
 * cukup ubah file ini lalu upload ulang. File lain tidak perlu disentuh.
 */
#pragma once

// =====================================================================
// 1. IDENTITAS ALAT
// =====================================================================
// Dipakai di topik MQTT (hydrosense/<DEVICE_ID>/...) dan di Google Sheets.
// Harus sama persis dengan yang dipakai website.
#define DEVICE_ID "hydrosense-tt48-kel9"

// =====================================================================
// 2. PIN ESP32 (sesuai PCB dan Gambar 5.2 proposal)
// =====================================================================
const int PIN_DHT22 = 4;              // H1 DATA
const int PIN_DS18B20 = 13;           // H5 DQ, pull-up R3 4,7 kOhm ke 3,3 V
const int PIN_TDS = 34;               // H10 A, termasuk ADC1 (tetap bisa dibaca saat WiFi aktif)
const int PIN_TRIG = 26;              // H6 TRIG
const int PIN_ECHO = 27;              // H6 ECHO lewat pembagi tegangan R4 1 kOhm / R5 1,8 kOhm
const int PIN_LED_HIJAU = 16;         // H2 G lewat R1 220 Ohm
const int PIN_LED_KUNING = 17;        // H2 Y lewat R2 220 Ohm
const int PIN_LED_MERAH = 32;         // H9 R lewat R6 220 Ohm
const int PIN_BUZZER = 33;            // basis transistor Q1 (2N2222) lewat R7 1 kOhm
const int PIN_RELAY_SIRKULASI = 23;   // H4 IN, relay 1 (pompa sirkulasi)
const int PIN_RELAY_ISI_ULANG = 25;   // H7 IN, relay 2 (pompa isi ulang)
// LCD I2C memakai pin I2C bawaan ESP32: SDA = GPIO 21, SCL = GPIO 22 (H3).

// =====================================================================
// 3. PERANGKAT
// =====================================================================
// Alamat LCD I2C. Biasanya 0x27, kadang 0x3F. Cek dengan sketch uji_perangkat (menu 1).
const uint8_t ALAMAT_LCD = 0x27;

// Modul relay 1-channel umumnya menyala saat pin IN diberi LOW (aktif LOW).
// Jika saat diuji relay justru menyala ketika seharusnya mati, ubah ke false.
const bool RELAY_AKTIF_LOW = true;

// =====================================================================
// 4. KALIBRASI TANDON  >>> WAJIB DIUKUR DI LOKASI <<<
// =====================================================================
// JSN-SR04T tidak bisa membaca jarak yang terlalu dekat (zona buta sekitar 20-25 cm).
// Jadi saat tandon penuh, permukaan air harus tetap sekitar 25 cm di bawah sensor.
const float JARAK_PENUH_CM = 25.0;    // jarak sensor ke permukaan air saat tandon PENUH
const float JARAK_KOSONG_CM = 55.0;   // jarak sensor ke permukaan air saat tandon KOSONG
const float TOLERANSI_JARAK_CM = 3.0; // kelonggaran pembacaan di luar rentang penuh-kosong

// =====================================================================
// 5. KALIBRASI TDS
// =====================================================================
// Faktor K: bandingkan dengan TDS meter pena, lalu K = TDS meter / TDS alat.
const float TDS_FAKTOR_KALIBRASI = 1.0;
const int TDS_JUMLAH_SAMPEL = 20;       // dirata-rata agar angka tidak loncat-loncat
const float TDS_TEGANGAN_MAKS_MV = 2400; // keluaran sensor 0-2,3 V; di atas ini dianggap rusak

// =====================================================================
// 6. BATAS STATUS (Tabel 4.1 proposal)
// =====================================================================
const float TDS_NORMAL_MIN = 400;     // ppm
const float TDS_NORMAL_MAKS = 700;
const float TDS_WASPADA_MIN = 350;    // 350 <= TDS < 400 -> WASPADA
const float TDS_WASPADA_MAKS = 750;   // 700 < TDS <= 750 -> WASPADA

const float SUHU_NORMAL_MIN = 15;     // derajat Celsius
const float SUHU_NORMAL_MAKS = 26;
const float SUHU_WASPADA_MAKS = 28;   // 26 < suhu <= 28 -> WASPADA

const float LEVEL_NORMAL_MIN = 50;    // persen; 15 <= level < 50 -> WASPADA
const float LEVEL_BAHAYA_DI_BAWAH = 15;

// =====================================================================
// 7. ATURAN POMPA (Gambar 6.2 dan 6.3 proposal)
// =====================================================================
const float SIRKULASI_MATI_DI_BAWAH = 15;    // persen: pompa sirkulasi dikunci OFF
const float SIRKULASI_HIDUP_LAGI_DARI = 25;  // persen: kunci dibuka lagi
const float ISI_MULAI_DI_BAWAH = 30;         // persen: pompa isi ulang mulai
const float ISI_BERHENTI_DI = 80;            // persen: pompa isi ulang berhenti

const float ISI_KENAIKAN_MIN_CM = 2.0;                   // air harus naik minimal segini...
const unsigned long ISI_JENDELA_MS = 90UL * 1000;        // ...dalam setiap 90 detik
const unsigned long ISI_WAKTU_MAKS_MS = 10UL * 60 * 1000; // batas total satu kali isi (setelan awal 10 menit)

// =====================================================================
// 8. DETEKSI SENSOR RUSAK (Tabel 7.4 proposal)
// =====================================================================
const int BATAS_GAGAL_BERUNTUN = 3;   // rusak jika gagal 3 kali berturut-turut (sekitar 6 detik)
const float SUHU_AIR_MIN_VALID = 0;   // derajat Celsius
const float SUHU_AIR_MAKS_VALID = 50;

// =====================================================================
// 9. WAKTU (milidetik)
// =====================================================================
const unsigned long INTERVAL_BACA_SENSOR = 2000;          // baca sensor dan kontrol pompa
const unsigned long INTERVAL_GANTI_LCD = 3000;            // ganti halaman LCD
const unsigned long INTERVAL_KIRIM_MQTT = 5000;           // kirim data ke website
const unsigned long INTERVAL_LOG_SHEETS = 60000;          // catat 1 baris ke Google Sheets
const unsigned long JEDA_TELEGRAM_STATUS_SAMA = 600000;   // 10 menit antarpesan untuk status yang sama
const unsigned long INTERVAL_COBA_MQTT = 5000;            // coba sambung ulang MQTT
const unsigned long INTERVAL_COBA_WIFI = 15000;           // coba sambung ulang WiFi

// =====================================================================
// 10. MQTT
// =====================================================================
#define MQTT_BROKER "broker.hivemq.com"
const int MQTT_PORT = 1883;
