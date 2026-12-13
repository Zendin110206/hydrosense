/*
 * HydroSense
 * Monitoring dan kontrol hidroponik NFT berbasis ESP32
 * Kelompok 9, Mikroprosesor dan IoT, Telkom University
 *
 * Tab di Arduino IDE:
 *   HydroSense.ino   variabel bersama, setup(), dan loop()  <- file ini
 *   konfigurasi.h    pin, kalibrasi, batas status, dan waktu
 *   rahasia.h        WiFi, token Telegram, URL Google Sheets (tidak diunggah ke GitHub)
 *   sensor.ino       membaca 4 sensor dan memeriksa apakah hasilnya masuk akal
 *   status.ino       menentukan NORMAL / WASPADA / BAHAYA / SENSOR ERROR
 *   pompa.ino        kontrol dua pompa beserta pengamannya
 *   tampilan.ino     LED, buzzer, LCD, dan ringkasan di Serial Monitor
 *   jaringan.ino     WiFi, MQTT, perintah dari website, dan balasan (ack)
 *   layanan.ino      Telegram dan Google Sheets, dikirim oleh "kurir" di latar belakang
 *
 * Board: "ESP32 Dev Module" atau "DOIT ESP32 DEVKIT V1", Serial Monitor 115200.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#include "konfigurasi.h"

// rahasia.h dibuat sendiri dari rahasia_contoh.h. Jika belum ada, kode tetap bisa
// di-compile memakai contoh (WiFi tidak akan tersambung, sensor dan pompa tetap jalan).
#if __has_include("rahasia.h")
#include "rahasia.h"
#else
#warning "rahasia.h belum dibuat: memakai rahasia_contoh.h, WiFi tidak akan tersambung"
#include "rahasia_contoh.h"
#endif

// =====================================================================
// JENIS DATA
// =====================================================================
// Urutan angka penting: semakin besar, semakin buruk.
enum Status { NORMAL = 0, WASPADA = 1, BAHAYA = 2, SENSOR_ERROR = 3 };
const char *NAMA_STATUS[] = { "NORMAL", "WASPADA", "BAHAYA", "SENSOR ERROR" };

enum ModePompa { MODE_AUTO = 0, MODE_ON = 1, MODE_OFF = 2 };
const char *NAMA_MODE[] = { "Auto", "On", "Off" };

// =====================================================================
// OBJEK PERANGKAT
// =====================================================================
DHT dht(PIN_DHT22, DHT22);
OneWire jalurOneWire(PIN_DS18B20);
DallasTemperature ds18b20(&jalurOneWire);
LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);
WiFiClient klienWifi;
PubSubClient mqtt(klienWifi);

// =====================================================================
// VARIABEL BERSAMA (dipakai oleh beberapa tab)
// =====================================================================
// Hasil sensor
float jarakAirCm = 0;           // jarak sensor ke permukaan air
float levelAirPersen = 0;       // 0 % = kosong, 100 % = penuh
bool adaDataLevel = false;      // false sampai level pertama kali berhasil dibaca
float suhuAir = 25.0;           // derajat Celsius, dari DS18B20
float teganganTdsMv = 0;        // milivolt, keluaran sensor TDS
float tdsPpm = 0;               // kadar zat terlarut
bool tdsEstimasi = false;       // true jika suhu air rusak, kompensasi memakai 25 derajat C
float suhuUdara = NAN;          // dari DHT22, hanya informasi
float kelembapanUdara = NAN;

// Sensor rusak (true = rusak) dan hitungan gagal berturut-turut
bool levelError = true;         // dianggap rusak sampai pembacaan pertama berhasil
bool suhuAirError = false;
bool tdsError = false;
bool udaraError = false;
int gagalLevel = 0;
int gagalSuhuAir = 0;
int gagalTds = 0;
int gagalUdara = 0;

// Status
Status statusTds = NORMAL;
Status statusSuhu = NORMAL;
Status statusLevel = NORMAL;
Status statusTotal = NORMAL;

// Pompa
ModePompa modeSirkulasi = MODE_AUTO;
ModePompa modeIsiUlang = MODE_AUTO;
bool pompaSirkulasiNyala = false;
bool pompaIsiUlangNyala = false;
bool sirkulasiTerkunci = false;   // true setelah level < 15 %, sampai level >= 25 %
bool siklusIsiBerjalan = false;   // pompa isi ulang sedang dalam satu kali pengisian
bool isiGagal = false;            // alarm ISI GAGAL, hilang hanya lewat perintah reset
unsigned long waktuMulaiIsi = 0;
unsigned long waktuMulaiJendela = 0;
float jarakAwalJendela = 0;

// Penanda waktu (millis) untuk tiap pekerjaan berkala
unsigned long waktuBacaTerakhir = 0;
unsigned long waktuLcdTerakhir = 0;
unsigned long waktuKirimMqttTerakhir = 0;
unsigned long waktuLogSheetsTerakhir = 0;
int halamanLcd = 0;

// =====================================================================
// SETUP: dijalankan sekali saat ESP32 menyala
// =====================================================================
void setup() {
  // Relay dimatikan paling awal supaya pompa tidak sempat menyala saat boot.
  siapkanRelay();

  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("===== HydroSense mulai =====");

  siapkanTampilan();
  siapkanSensor();
  siapkanJaringan();
  siapkanLayanan();
}

// =====================================================================
// LOOP: daftar pekerjaan yang diulang terus.
// Tidak ada delay panjang; tiap pekerjaan punya jadwal sendiri (millis).
// =====================================================================
void loop() {
  unsigned long sekarang = millis();

  // Setiap 2 detik: baca sensor -> tentukan status -> kontrol pompa
  if (sekarang - waktuBacaTerakhir >= INTERVAL_BACA_SENSOR) {
    waktuBacaTerakhir = sekarang;
    bacaSemuaSensor();
    tentukanStatus();
    kontrolPompa();
    tampilkanRingkasanSerial();
    periksaNotifikasiTelegram();
  }

  // Setiap 3 detik: ganti halaman LCD
  if (sekarang - waktuLcdTerakhir >= INTERVAL_GANTI_LCD) {
    waktuLcdTerakhir = sekarang;
    tampilkanHalamanLcd();
  }

  // Setiap putaran: LED dan buzzer (supaya kedipnya rata)
  perbaruiLedDanBuzzer();

  // Setiap putaran: jaga WiFi dan MQTT, terima perintah dari website
  jagaKoneksi();

  // Setiap 5 detik: kirim data ke website lewat MQTT
  if (sekarang - waktuKirimMqttTerakhir >= INTERVAL_KIRIM_MQTT) {
    waktuKirimMqttTerakhir = sekarang;
    kirimDataMqtt();
  }

  // Setiap 60 detik: titipkan 1 baris data ke kurir untuk Google Sheets
  if (sekarang - waktuLogSheetsTerakhir >= INTERVAL_LOG_SHEETS) {
    waktuLogSheetsTerakhir = sekarang;
    titipLogSheets();
  }
}
