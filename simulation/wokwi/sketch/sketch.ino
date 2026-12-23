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
 * VERSI WOKWI: dibuat otomatis dari firmware/HydroSense, jangan diedit langsung.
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

/*
 * konfigurasi.h
 *
 * Semua angka yang boleh diubah ada di file ini: pin, kalibrasi,
 * batas status, aturan pompa, dan waktu. Saat kalibrasi di lokasi,
 * cukup ubah file ini lalu upload ulang. File lain tidak perlu disentuh.
 */


// =====================================================================
// 1. IDENTITAS ALAT
// =====================================================================
// Dipakai di topik MQTT (hydrosense/<DEVICE_ID>/...) dan di Google Sheets.
// Harus sama persis dengan yang dipakai website.
#define DEVICE_ID "hydrosense-tt48-kel9-wokwi"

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
const bool RELAY_AKTIF_LOW = false;  // relay Wokwi aktif HIGH

// =====================================================================
// 4. KALIBRASI TANDON  >>> WAJIB DIUKUR DI LOKASI <<<
// =====================================================================
// JSN-SR04T tidak bisa membaca jarak yang terlalu dekat (zona buta sekitar 20-25 cm).
// Jadi saat tandon penuh, permukaan air harus tetap sekitar 25 cm di bawah sensor.
const float JARAK_PENUH_CM = 5.0;    // tandon simulasi    // jarak sensor ke permukaan air saat tandon PENUH
const float JARAK_KOSONG_CM = 30.0;  // tandon simulasi   // jarak sensor ke permukaan air saat tandon KOSONG
const float TOLERANSI_JARAK_CM = 1.0; // kelonggaran pembacaan di luar rentang penuh-kosong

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


// rahasia.h dibuat sendiri dari rahasia_contoh.h. Jika belum ada, kode tetap bisa
// di-compile memakai contoh (WiFi tidak akan tersambung, sensor dan pompa tetap jalan).
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define WIFI_SSID_2 "Wokwi-GUEST"
#define WIFI_PASSWORD_2 ""
#define TELEGRAM_BOT_TOKEN ""
#define TELEGRAM_CHAT_ID ""
#define SHEETS_URL ""
#define SHEETS_TOKEN ""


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


/*
 * jaringan.ino
 * WiFi dan MQTT. Alat tetap membaca sensor dan mengatur pompa walaupun
 * internet putus; bagian ini hanya mencoba tersambung lagi tanpa menunggu.
 *
 * Topik MQTT (sama dengan website):
 *   hydrosense/<DEVICE_ID>/data    alat -> website, setiap 5 detik (JSON)
 *   hydrosense/<DEVICE_ID>/status  "online" / "offline" (retained, offline lewat Last Will)
 *   hydrosense/<DEVICE_ID>/cmd     website -> alat, contoh "sir:off#12"
 *   hydrosense/<DEVICE_ID>/ack     alat -> website, balasan setiap perintah
 */

#include <esp_wifi.h>

String idKlienMqtt;
bool wifiTersambungSebelumnya = false;
unsigned long waktuCobaWifiTerakhir = 0;
unsigned long waktuCobaMqttTerakhir = 0;

String topikMqtt(const char *akhiran) {
  return String("hydrosense/") + DEVICE_ID + "/" + akhiran;
}

// WiFi utama dan cadangan. Dicoba bergantian sampai salah satu tersambung.
const char *NAMA_WIFI[] = {WIFI_SSID, WIFI_SSID_2};
const char *PASSWORD_WIFI[] = {WIFI_PASSWORD, WIFI_PASSWORD_2};
int giliranWifi = 0;   // 0 = utama, 1 = cadangan

void cobaWifi() {
  waktuCobaWifiTerakhir = millis();
  Serial.printf("[WIFI] Mencoba \"%s\"...\n", NAMA_WIFI[giliranWifi]);

  // Hentikan pencarian WiFi sebelumnya. Kalau masih mencari, ESP32 menolak pindah.
  WiFi.setAutoReconnect(false);
  esp_wifi_disconnect();
  delay(100);

  WiFi.setAutoReconnect(true);   // ulangi terus WiFi ini sampai gilirannya habis
  WiFi.begin(NAMA_WIFI[giliranWifi], PASSWORD_WIFI[giliranWifi]);   // tidak menunggu
  giliranWifi = 1 - giliranWifi;   // percobaan berikutnya memakai yang satunya
}

void siapkanJaringan() {
  WiFi.mode(WIFI_STA);
  cobaWifi();

  // ID klien unik per papan ESP32, supaya tidak bentrok dengan klien lain di broker.
  idKlienMqtt = String(DEVICE_ID) + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(terimaPesanMqtt);
  mqtt.setBufferSize(512);                 // data JSON kita sekitar 350 byte
}

void jagaKoneksi() {
  bool wifiTersambung = WiFi.status() == WL_CONNECTED;

  if (wifiTersambung != wifiTersambungSebelumnya) {
    wifiTersambungSebelumnya = wifiTersambung;
    if (wifiTersambung) {
      Serial.print("[WIFI] Tersambung, IP ");
      Serial.println(WiFi.localIP());
    } else {
      Serial.println("[WIFI] Terputus, alat tetap jalan secara lokal");
      waktuCobaWifiTerakhir = millis();   // beri 15 detik untuk WiFi yang sama dulu
    }
  }

  if (!wifiTersambung) {
    // Belum tersambung setelah 15 detik: coba WiFi yang satunya.
    if (millis() - waktuCobaWifiTerakhir >= INTERVAL_COBA_WIFI) {
      cobaWifi();
    }
    return;
  }

  if (!mqtt.connected()) {
    if (millis() - waktuCobaMqttTerakhir >= INTERVAL_COBA_MQTT) {
      waktuCobaMqttTerakhir = millis();
      sambungMqtt();
    }
    return;
  }

  mqtt.loop();   // menerima perintah dan menjaga koneksi tetap hidup
}

void sambungMqtt() {
  Serial.print("[MQTT] Menyambung ke " MQTT_BROKER "... ");
  // Last Will: jika alat tiba-tiba putus, broker sendiri yang mengumumkan "offline".
  bool berhasil = mqtt.connect(idKlienMqtt.c_str(), topikMqtt("status").c_str(), 1, true, "offline");
  if (berhasil) {
    Serial.println("berhasil");
    mqtt.publish(topikMqtt("status").c_str(), "online", true);
    mqtt.subscribe(topikMqtt("cmd").c_str());
  } else {
    Serial.printf("gagal (kode %d), dicoba lagi\n", mqtt.state());
  }
}

// Angka untuk JSON. Nilai yang tidak tersedia dikirim sebagai null.
String angkaJson(float nilai, int desimal) {
  if (isnan(nilai)) return "null";
  return String(nilai, desimal);
}

void kirimDataMqtt() {
  if (!mqtt.connected()) return;

  String json = "{";
  json += "\"t_udara\":" + angkaJson(udaraError ? NAN : suhuUdara, 1);
  json += ",\"rh\":" + angkaJson(udaraError ? NAN : kelembapanUdara, 0);
  json += ",\"t_air\":" + angkaJson(suhuAir, 1);
  json += ",\"tds\":" + angkaJson(tdsPpm, 0);
  json += ",\"tds_mv\":" + angkaJson(teganganTdsMv, 0);
  json += ",\"tds_estimasi\":" + String(tdsEstimasi ? 1 : 0);
  json += ",\"level\":" + angkaJson(levelAirPersen, 0);
  json += ",\"jarak_cm\":" + angkaJson(jarakAirCm, 1);
  json += ",\"st\":{\"tds\":" + String(statusTds) + ",\"suhu\":" + String(statusSuhu) +
          ",\"level\":" + String(statusLevel) + ",\"total\":" + String(statusTotal) + "}";
  json += ",\"err\":{\"sonar\":" + String(levelError ? 1 : 0) + ",\"ds18b20\":" + String(suhuAirError ? 1 : 0) +
          ",\"tds\":" + String(tdsError ? 1 : 0) + ",\"dht\":" + String(udaraError ? 1 : 0) + "}";
  json += ",\"pompa_sir\":" + String(pompaSirkulasiNyala ? 1 : 0);
  json += ",\"pompa_isi\":" + String(pompaIsiUlangNyala ? 1 : 0);
  json += ",\"mode_sir\":" + String(modeSirkulasi);
  json += ",\"mode_isi\":" + String(modeIsiUlang);
  json += ",\"isi_gagal\":" + String(isiGagal ? 1 : 0);
  json += ",\"uptime\":" + String(millis() / 1000);
  json += "}";

  bool terkirim = mqtt.publish(topikMqtt("data").c_str(), json.c_str());
  if (!terkirim) {
    Serial.println("[MQTT] Data gagal dikirim");
  }
}

// Dipanggil otomatis oleh mqtt.loop() saat ada pesan di topik cmd.
// Format: "perintah" atau "perintah#nomor", contoh "sir:off#12".
void terimaPesanMqtt(char *topik, byte *isi, unsigned int panjang) {
  String pesan = "";
  for (unsigned int i = 0; i < panjang; i++) {
    pesan += (char)isi[i];
  }
  pesan.trim();
  pesan.replace("\"", "'");   // tanda kutip dibuang agar balasan JSON tetap valid

  String perintah = pesan;
  String nomor = "";
  int posisiPagar = pesan.indexOf('#');
  if (posisiPagar >= 0) {
    perintah = pesan.substring(0, posisiPagar);
    nomor = pesan.substring(posisiPagar + 1);
  }

  String alasanTolak = jalankanPerintah(perintah);
  Serial.printf("[PERINTAH] %s -> %s %s\n", perintah.c_str(),
                alasanTolak == "" ? "diterima" : "ditolak:", alasanTolak.c_str());
  kirimAck(nomor, perintah, alasanTolak);
  waktuLcdTerakhir = 0;   // LCD langsung diperbarui
}

// Balasan untuk website: perintah diterima atau ditolak, beserta keadaan pompa sebenarnya.
void kirimAck(const String &nomor, const String &perintah, const String &alasanTolak) {
  String json = "{";
  json += "\"id\":\"" + nomor + "\"";
  json += ",\"cmd\":\"" + perintah + "\"";
  json += ",\"hasil\":\"" + String(alasanTolak == "" ? "diterima" : "ditolak") + "\"";
  json += ",\"alasan\":\"" + alasanTolak + "\"";
  json += ",\"pompa_sir\":" + String(pompaSirkulasiNyala ? 1 : 0);
  json += ",\"pompa_isi\":" + String(pompaIsiUlangNyala ? 1 : 0);
  json += ",\"mode_sir\":" + String(modeSirkulasi);
  json += ",\"mode_isi\":" + String(modeIsiUlang);
  json += "}";
  mqtt.publish(topikMqtt("ack").c_str(), json.c_str());
}


/*
 * layanan.ino
 * Notifikasi Telegram dan pencatatan Google Sheets.
 *
 * Mengirim ke Telegram atau Google Sheets lewat HTTPS bisa makan waktu 1-5 detik.
 * Supaya sensor dan pompa tidak ikut menunggu, pengiriman diserahkan ke "kurir":
 * tugas kecil yang berjalan sendiri di inti (core) 0 ESP32. loop() cukup
 * menitipkan pesan ke antrean, lalu langsung lanjut bekerja.
 *
 * Jika token atau URL di rahasia.h masih kosong, fitur itu otomatis dilewati.
 */

const int KIRIM_TELEGRAM = 1;
const int KIRIM_SHEETS = 2;

// Satu titipan untuk kurir: jenisnya apa dan isinya apa.
struct Titipan {
  int jenis;
  char isi[360];
};

QueueHandle_t antreanKurir = NULL;

// Untuk mencegah pesan Telegram beruntun
Status statusTerakhirDiumumkan = NORMAL;
unsigned long waktuPesanTerakhir[4] = { 0, 0, 0, 0 };   // per status
bool pernahDiumumkan[4] = { false, false, false, false };

bool telegramAktif() {
  return strlen(TELEGRAM_BOT_TOKEN) > 0 && strlen(TELEGRAM_CHAT_ID) > 0;
}

bool sheetsAktif() {
  return strlen(SHEETS_URL) > 0;
}

void siapkanLayanan() {
  antreanKurir = xQueueCreate(6, sizeof(Titipan));
  // Kurir: nama tugas, ukuran memori 10 KB (HTTPS butuh cukup besar), prioritas 1, core 0.
  xTaskCreatePinnedToCore(tugasKurir, "kurir", 10240, NULL, 1, NULL, 0);

  Serial.printf("[LAYANAN] Telegram %s, Google Sheets %s\n",
                telegramAktif() ? "aktif" : "nonaktif (token kosong)",
                sheetsAktif() ? "aktif" : "nonaktif (URL kosong)");
}

// Dipanggil dari loop(): titipkan pesan, tidak menunggu terkirim.
void titipKeKurir(int jenis, const String &isi) {
  Titipan titipan;
  titipan.jenis = jenis;
  isi.toCharArray(titipan.isi, sizeof(titipan.isi));
  if (xQueueSend(antreanKurir, &titipan, 0) != pdTRUE) {
    Serial.println("[KURIR] Antrean penuh, pesan dilewati");
  }
}

// Kurir: menunggu titipan, lalu mengirimnya satu per satu.
void tugasKurir(void *parameter) {
  Titipan titipan;
  while (true) {
    if (xQueueReceive(antreanKurir, &titipan, portMAX_DELAY) == pdTRUE) {
      // Jika WiFi belum tersambung (misalnya alat baru menyala), tunggu paling lama 60 detik.
      // Kurir yang menunggu, bukan loop(), jadi sensor dan pompa tetap jalan.
      for (int detik = 0; detik < 60 && WiFi.status() != WL_CONNECTED; detik++) {
        vTaskDelay(pdMS_TO_TICKS(1000));
      }
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[KURIR] WiFi putus lebih dari 60 detik, pesan dilewati");
        continue;
      }
      if (titipan.jenis == KIRIM_TELEGRAM) {
        kirimTelegram(titipan.isi);
      } else if (titipan.jenis == KIRIM_SHEETS) {
        kirimSheets(titipan.isi);
      }
    }
  }
}

// =====================================================================
// TELEGRAM
// =====================================================================
// Dipanggil setiap 2 detik setelah status ditentukan.
// Pesan dikirim saat status BERUBAH (termasuk saat kembali NORMAL).
// Untuk status yang sama, jarak antarpesan minimal 10 menit.
void periksaNotifikasiTelegram() {
  if (statusTotal == statusTerakhirDiumumkan) return;

  Status statusBaru = statusTotal;
  statusTerakhirDiumumkan = statusBaru;

  bool masihJeda = pernahDiumumkan[statusBaru] &&
                   millis() - waktuPesanTerakhir[statusBaru] < JEDA_TELEGRAM_STATUS_SAMA;
  if (masihJeda || !telegramAktif()) return;

  pernahDiumumkan[statusBaru] = true;
  waktuPesanTerakhir[statusBaru] = millis();

  // "\\n" menjadi baris baru di pesan Telegram.
  String pesan = "HydroSense: " + String(NAMA_STATUS[statusBaru]);
  pesan += "\\nPenyebab: " + penyebabStatus();
  pesan += "\\nTDS " + String(tdsPpm, 0) + " ppm | air " + String(suhuAir, 1) + " C | level " +
           String(levelAirPersen, 0) + "%";
  pesan += "\\nPompa sirkulasi " + String(pompaSirkulasiNyala ? "ON" : "OFF") +
           ", isi ulang " + String(isiGagal ? "GAGAL" : (pompaIsiUlangNyala ? "ON" : "OFF"));
  titipKeKurir(KIRIM_TELEGRAM, pesan);
}

// Dijalankan oleh kurir.
void kirimTelegram(const char *teks) {
  WiFiClientSecure klienAman;
  klienAman.setInsecure();   // sertifikat tidak dicek, cukup untuk prototipe tugas
  HTTPClient http;
  http.setConnectTimeout(10000);   // jabat tangan HTTPS bisa lambat di jaringan lemah
  http.setTimeout(10000);

  String url = String("https://api.telegram.org/bot") + TELEGRAM_BOT_TOKEN + "/sendMessage";
  String isiJson = String("{\"chat_id\":\"") + TELEGRAM_CHAT_ID + "\",\"text\":\"" + teks + "\"}";

  if (!http.begin(klienAman, url)) {
    Serial.println("[TELEGRAM] Gagal membuka koneksi");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  int kode = http.POST(isiJson);
  if (kode == 200) {
    Serial.println("[TELEGRAM] Pesan terkirim");
  } else if (kode > 0) {
    Serial.printf("[TELEGRAM] Ditolak server, kode HTTP %d (401/404: token atau chat id salah)\n", kode);
  } else {
    Serial.printf("[TELEGRAM] Gagal tersambung: %s\n", http.errorToString(kode).c_str());
  }
  http.end();
}

// =====================================================================
// GOOGLE SHEETS
// =====================================================================
// Dipanggil setiap 60 detik dari loop().
void titipLogSheets() {
  if (!sheetsAktif()) return;

  String namaStatus = NAMA_STATUS[statusTotal];
  namaStatus.replace(" ", "_");   // spasi tidak boleh ada di alamat URL

  String parameter = "id=" DEVICE_ID;
  parameter += "&tds=" + String(tdsPpm, 0);
  parameter += "&t_air=" + String(suhuAir, 1);
  parameter += "&level=" + String(levelAirPersen, 0);
  parameter += "&t_udara=" + (udaraError ? String("") : String(suhuUdara, 1));
  parameter += "&rh=" + (udaraError ? String("") : String(kelembapanUdara, 0));
  parameter += "&status=" + namaStatus;
  parameter += "&pompa_sir=" + String(pompaSirkulasiNyala ? 1 : 0);
  parameter += "&pompa_isi=" + String(pompaIsiUlangNyala ? 1 : 0);
  parameter += "&isi_gagal=" + String(isiGagal ? 1 : 0);
  parameter += "&tds_estimasi=" + String(tdsEstimasi ? 1 : 0);
  titipKeKurir(KIRIM_SHEETS, parameter);
}

// Dijalankan oleh kurir.
void kirimSheets(const char *parameter) {
  WiFiClientSecure klienAman;
  klienAman.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(10000);
  // Google Apps Script menjawab dengan pengalihan (redirect) ke alamat lain.
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String url = String(SHEETS_URL) + "?token=" + SHEETS_TOKEN + "&" + parameter;
  if (!http.begin(klienAman, url)) {
    Serial.println("[SHEETS] Gagal membuka koneksi");
    return;
  }
  int kode = http.GET();
  if (kode > 0) {
    // Apps Script menjawab "OK" jika baris tercatat, "DITOLAK" jika token salah.
    Serial.printf("[SHEETS] Kode HTTP %d, jawaban: %s\n", kode, http.getString().c_str());
  } else {
    Serial.printf("[SHEETS] Gagal tersambung: %s\n", http.errorToString(kode).c_str());
  }
  http.end();
}


/*
 * pompa.ino
 * Kontrol pompa sirkulasi (Gambar 6.2) dan pompa isi ulang (Gambar 6.3).
 *
 * Prinsip keselamatan:
 *   - Jika sensor level rusak, kedua pompa mati. Alat tidak tahu tinggi air.
 *   - Pengaman tetap berlaku walaupun pompa diatur manual (mode On) dari website.
 *   - Mode Off selalu mematikan pompa yang dituju.
 */

// Menulis keadaan relay. Mengurus aktif LOW / aktif HIGH di satu tempat.
void tulisRelay(int pin, bool nyala) {
  bool levelPin = RELAY_AKTIF_LOW ? !nyala : nyala;
  digitalWrite(pin, levelPin ? HIGH : LOW);
}

// Menyiapkan satu pin relay dalam keadaan MATI.
// Di ESP32 core 3.x, digitalWrite() belum berlaku sebelum pinMode(). Karena itu level
// MATI ditulis langsung ke register GPIO (gpio_set_level), baru pin dijadikan output.
// Dengan begitu tidak ada sesaat pun pin bernilai "menyala" saat ESP32 boot atau reset.
void siapkanSatuRelay(int pin) {
  int levelMati = RELAY_AKTIF_LOW ? HIGH : LOW;
  gpio_set_level((gpio_num_t)pin, levelMati);
  pinMode(pin, OUTPUT);
  tulisRelay(pin, false);
}

void siapkanRelay() {
  siapkanSatuRelay(PIN_RELAY_SIRKULASI);
  siapkanSatuRelay(PIN_RELAY_ISI_ULANG);
}

void kontrolPompa() {
  unsigned long sekarang = millis();
  bool levelBisaDipercaya = !levelError;

  // ---------------- Pompa sirkulasi ----------------
  // Dikunci saat level < 15 %, baru dibuka lagi setelah level >= 25 %.
  // Jarak 15-25 % ini mencegah pompa nyala-mati berulang, karena saat pompa
  // berhenti, air dari pipa NFT mengalir kembali dan level naik sedikit.
  if (levelAirPersen < SIRKULASI_MATI_DI_BAWAH) {
    sirkulasiTerkunci = true;
  } else if (levelAirPersen >= SIRKULASI_HIDUP_LAGI_DARI) {
    sirkulasiTerkunci = false;
  }
  pompaSirkulasiNyala = levelBisaDipercaya && !sirkulasiTerkunci && modeSirkulasi != MODE_OFF;

  // ---------------- Pompa isi ulang ----------------
  bool bolehMengisi = levelBisaDipercaya && !isiGagal && modeIsiUlang != MODE_OFF &&
                      levelAirPersen < ISI_BERHENTI_DI;

  if (!bolehMengisi) {
    // Pengisian selesai atau dihentikan. Perintah isi:on hanya berlaku satu kali isi.
    if (siklusIsiBerjalan && modeIsiUlang == MODE_ON) {
      modeIsiUlang = MODE_AUTO;
    }
    siklusIsiBerjalan = false;
  } else if (!siklusIsiBerjalan && (levelAirPersen < ISI_MULAI_DI_BAWAH || modeIsiUlang == MODE_ON)) {
    // Mulai satu kali pengisian dan catat titik awalnya.
    siklusIsiBerjalan = true;
    waktuMulaiIsi = sekarang;
    waktuMulaiJendela = sekarang;
    jarakAwalJendela = jarakAirCm;
    Serial.println("[POMPA] Isi ulang mulai");
  }

  if (siklusIsiBerjalan) {
    // Jarak sensor ke air mengecil = air naik.
    float kenaikanCm = jarakAwalJendela - jarakAirCm;
    if (kenaikanCm >= ISI_KENAIKAN_MIN_CM) {
      // Air terbukti naik: mulai jendela 90 detik yang baru dari posisi sekarang.
      waktuMulaiJendela = sekarang;
      jarakAwalJendela = jarakAirCm;
    }

    bool tidakNaik90Detik = sekarang - waktuMulaiJendela >= ISI_JENDELA_MS;
    bool terlaluLama = sekarang - waktuMulaiIsi >= ISI_WAKTU_MAKS_MS;
    if (tidakNaik90Detik || terlaluLama) {
      // Kemungkinan tandon cadangan habis, selang lepas, atau pompa rusak.
      siklusIsiBerjalan = false;
      isiGagal = true;
      if (modeIsiUlang == MODE_ON) {
        modeIsiUlang = MODE_AUTO;
      }
      Serial.println(terlaluLama ? "[POMPA] ISI GAGAL: melewati batas waktu total"
                                 : "[POMPA] ISI GAGAL: air tidak naik dalam 90 detik");
    }
  }
  pompaIsiUlangNyala = siklusIsiBerjalan;

  tulisRelay(PIN_RELAY_SIRKULASI, pompaSirkulasiNyala);
  tulisRelay(PIN_RELAY_ISI_ULANG, pompaIsiUlangNyala);
}

// Menjalankan perintah dari website, misalnya "sir:on" atau "reset".
// Mengembalikan "" jika diterima, atau alasan penolakan jika ditolak.
String jalankanPerintah(const String &perintah) {
  bool levelBisaDipercaya = !levelError;

  if (perintah == "sir:auto") {
    modeSirkulasi = MODE_AUTO;
  } else if (perintah == "sir:off") {
    modeSirkulasi = MODE_OFF;
  } else if (perintah == "sir:on") {
    if (!levelBisaDipercaya) return "sensor level error";
    if (sirkulasiTerkunci) return "level rendah";
    modeSirkulasi = MODE_ON;
  } else if (perintah == "isi:auto") {
    modeIsiUlang = MODE_AUTO;
  } else if (perintah == "isi:off") {
    modeIsiUlang = MODE_OFF;
  } else if (perintah == "isi:on") {
    if (!levelBisaDipercaya) return "sensor level error";
    if (isiGagal) return "isi gagal, reset dulu";
    if (levelAirPersen >= ISI_BERHENTI_DI) return "tandon sudah penuh";
    modeIsiUlang = MODE_ON;
  } else if (perintah == "reset") {
    if (!levelBisaDipercaya) return "sensor level error";
    isiGagal = false;
  } else {
    return "perintah tidak dikenal";
  }

  kontrolPompa();   // terapkan segera, tidak menunggu 2 detik
  return "";
}


/*
 * sensor.ino
 * Membaca 4 sensor dan memeriksa apakah hasilnya masuk akal (Tabel 7.4 proposal).
 *
 * Aturan umum: sensor baru dinyatakan RUSAK jika gagal 3 kali berturut-turut.
 * Satu kali gagal biasanya hanya derau, jadi nilai terakhir yang benar tetap dipakai.
 */

void siapkanSensor() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);

  analogReadResolution(12);                     // hasil ADC 0-4095
  analogSetPinAttenuation(PIN_TDS, ADC_11db);   // rentang ukur sampai sekitar 3,1 V

  dht.begin();

  ds18b20.begin();
  // Jangan menunggu 750 ms setiap kali mengukur suhu. Kita minta pengukuran
  // sekarang, lalu hasilnya diambil 2 detik kemudian di putaran berikutnya.
  ds18b20.setWaitForConversion(false);
  ds18b20.requestTemperatures();

  Serial.printf("[SENSOR] DS18B20 terdeteksi: %d buah\n", ds18b20.getDeviceCount());
}

void bacaSemuaSensor() {
  bacaLevelAir();
  bacaSuhuAir();
  bacaTds();      // setelah suhu air, karena TDS butuh suhu untuk koreksi
  bacaUdara();
}

// Mencatat hasil satu pembacaan. Mengembalikan true jika sensor dianggap rusak.
// Tanda & berarti variabel jumlahGagal milik pemanggil ikut berubah.
bool catatHasilBaca(bool berhasil, int &jumlahGagal) {
  if (berhasil) {
    jumlahGagal = 0;
  } else if (jumlahGagal < 100) {
    jumlahGagal++;
  }
  return jumlahGagal >= BATAS_GAGAL_BERUNTUN;
}

// =====================================================================
// ULTRASONIK JSN-SR04T: level air tandon
// =====================================================================
// Satu kali ukur. Mengembalikan jarak dalam cm, atau -1 jika tidak ada pantulan.
float ukurJarakSekaliCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(20);          // perintah ukur: pulsa HIGH minimal 10 mikrodetik
  digitalWrite(PIN_TRIG, LOW);

  unsigned long durasi = pulseIn(PIN_ECHO, HIGH, 30000);   // tunggu pantulan maksimal 30 ms
  if (durasi == 0) {
    return -1;
  }
  return durasi / 58.0;           // suara pergi-pulang: 58 mikrodetik untuk 1 cm
}

// Nilai tengah dari tiga angka (median). Satu angka aneh tidak ikut terpakai.
float nilaiTengah(float a, float b, float c) {
  return max(min(a, b), min(max(a, b), c));
}

void bacaLevelAir() {
  // Ukur 3 kali dengan jeda 60 ms (JSN-SR04T butuh jeda antarukur), ambil nilai tengah.
  float ukur1 = ukurJarakSekaliCm();
  delay(60);
  float ukur2 = ukurJarakSekaliCm();
  delay(60);
  float ukur3 = ukurJarakSekaliCm();
  float jarak = nilaiTengah(ukur1, ukur2, ukur3);

  // Masuk akal jika berada di antara posisi penuh dan kosong (plus toleransi).
  bool masukAkal = jarak >= JARAK_PENUH_CM - TOLERANSI_JARAK_CM &&
                   jarak <= JARAK_KOSONG_CM + TOLERANSI_JARAK_CM;

  if (masukAkal) {
    jarakAirCm = jarak;
    float tinggiMaksimum = JARAK_KOSONG_CM - JARAK_PENUH_CM;
    float tinggiAir = constrain(JARAK_KOSONG_CM - jarak, 0, tinggiMaksimum);
    levelAirPersen = tinggiAir / tinggiMaksimum * 100.0;
    adaDataLevel = true;
  }

  // Sebelum pernah terbaca sekali pun, level dianggap rusak (pompa tetap mati).
  levelError = catatHasilBaca(masukAkal, gagalLevel) || !adaDataLevel;
}

// =====================================================================
// DS18B20: suhu larutan
// =====================================================================
void bacaSuhuAir() {
  float hasil = ds18b20.getTempCByIndex(0);   // hasil pengukuran yang diminta 2 detik lalu
  ds18b20.requestTemperatures();              // minta pengukuran baru untuk putaran berikutnya

  // -127 = kabel lepas, 85 = nilai awal sensor yang belum selesai mengukur.
  bool masukAkal = hasil != DEVICE_DISCONNECTED_C &&
                   hasil != 85.0 &&
                   hasil >= SUHU_AIR_MIN_VALID &&
                   hasil <= SUHU_AIR_MAKS_VALID;

  if (masukAkal) {
    suhuAir = hasil;
  }
  suhuAirError = catatHasilBaca(masukAkal, gagalSuhuAir);
}

// =====================================================================
// TDS SEN0244: kadar nutrisi
// =====================================================================
void bacaTds() {
  // Ambil 20 sampel tegangan lalu dirata-rata.
  // analogReadMilliVolts() sudah memakai data kalibrasi ADC dari pabrik ESP32.
  long total = 0;
  for (int i = 0; i < TDS_JUMLAH_SAMPEL; i++) {
    total += analogReadMilliVolts(PIN_TDS);
    delay(2);
  }
  teganganTdsMv = total / (float)TDS_JUMLAH_SAMPEL;

  // Keluaran sensor maksimal 2,3 V. Di atas itu kemungkinan korsleting.
  // Tegangan 0 V tidak dianggap rusak: air dengan TDS sangat rendah memang mendekati 0.
  bool masukAkal = teganganTdsMv <= TDS_TEGANGAN_MAKS_MV;

  if (masukAkal) {
    // Jika DS18B20 rusak, pakai 25 derajat C dan tandai sebagai estimasi.
    tdsEstimasi = suhuAirError;
    float suhuAcuan = suhuAirError ? 25.0 : suhuAir;

    // Rumus DFRobot: koreksi suhu ke 25 derajat C, lalu ubah tegangan ke ppm.
    float volt = teganganTdsMv / 1000.0;
    float voltTerkoreksi = volt / (1.0 + 0.02 * (suhuAcuan - 25.0));
    float tds = (133.42 * pow(voltTerkoreksi, 3)
               - 255.86 * pow(voltTerkoreksi, 2)
               + 857.39 * voltTerkoreksi) * 0.5 * TDS_FAKTOR_KALIBRASI;
    tdsPpm = max(tds, 0.0f);
  }
  tdsError = catatHasilBaca(masukAkal, gagalTds);
}

// =====================================================================
// DHT22: suhu dan kelembapan udara (hanya informasi, tidak memengaruhi pompa)
// =====================================================================
void bacaUdara() {
  float suhu = dht.readTemperature();
  float kelembapan = dht.readHumidity();
  bool masukAkal = !isnan(suhu) && !isnan(kelembapan);

  if (masukAkal) {
    suhuUdara = suhu;
    kelembapanUdara = kelembapan;
  }
  udaraError = catatHasilBaca(masukAkal, gagalUdara);
}


/*
 * status.ino
 * Menentukan status NORMAL / WASPADA / BAHAYA / SENSOR ERROR (Tabel 4.1 proposal).
 * Status keseluruhan = kondisi yang paling buruk.
 */

// Mengelompokkan satu nilai ke NORMAL, WASPADA, atau BAHAYA.
// NORMAL  : normalMin <= nilai <= normalMaks
// WASPADA : waspadaMin <= nilai < normalMin, atau normalMaks < nilai <= waspadaMaks
// BAHAYA  : di luar keduanya
Status nilaiStatus(float nilai, float normalMin, float normalMaks, float waspadaMin, float waspadaMaks) {
  if (nilai >= normalMin && nilai <= normalMaks) {
    return NORMAL;
  }
  if (nilai >= waspadaMin && nilai <= waspadaMaks) {
    return WASPADA;
  }
  return BAHAYA;
}

Status yangLebihBuruk(Status a, Status b) {
  return (a > b) ? a : b;
}

void tentukanStatus() {
  statusTds = nilaiStatus(tdsPpm, TDS_NORMAL_MIN, TDS_NORMAL_MAKS, TDS_WASPADA_MIN, TDS_WASPADA_MAKS);
  statusSuhu = nilaiStatus(suhuAir, SUHU_NORMAL_MIN, SUHU_NORMAL_MAKS, SUHU_NORMAL_MIN, SUHU_WASPADA_MAKS);

  if (isiGagal || levelAirPersen < LEVEL_BAHAYA_DI_BAWAH) {
    statusLevel = BAHAYA;
  } else if (levelAirPersen < LEVEL_NORMAL_MIN) {
    statusLevel = WASPADA;
  } else {
    statusLevel = NORMAL;
  }

  // Sensor rusak mengalahkan semua status lain. DHT22 tidak termasuk,
  // karena suhu udara hanya informasi lingkungan.
  if (levelError || suhuAirError || tdsError) {
    statusTotal = SENSOR_ERROR;
  } else {
    statusTotal = yangLebihBuruk(statusTds, yangLebihBuruk(statusSuhu, statusLevel));
  }
}

// Nama sensor rusak untuk LCD dan Telegram. Sensor level diutamakan
// karena paling berbahaya (kedua pompa mati).
String namaSensorRusak() {
  if (levelError) return "ULTRASONIK";
  if (suhuAirError) return "DS18B20";
  if (tdsError) return "TDS";
  return "-";
}

// Penjelasan singkat kenapa status tidak NORMAL, untuk pesan Telegram.
String penyebabStatus() {
  if (statusTotal == SENSOR_ERROR) {
    return "sensor " + namaSensorRusak() + " rusak";
  }
  String penyebab = "";
  if (statusTds != NORMAL) penyebab += "TDS " + String(tdsPpm, 0) + " ppm; ";
  if (statusSuhu != NORMAL) penyebab += "suhu air " + String(suhuAir, 1) + " C; ";
  if (isiGagal) penyebab += "isi ulang gagal; ";
  else if (statusLevel != NORMAL) penyebab += "level air " + String(levelAirPersen, 0) + "%; ";
  if (penyebab == "") return "semua parameter normal";
  return penyebab.substring(0, penyebab.length() - 2);
}


/*
 * tampilan.ino
 * Indikator di lokasi: LED tiga warna, buzzer, LCD 16x2, dan ringkasan di Serial Monitor.
 *
 *   NORMAL       : LED hijau
 *   WASPADA      : LED kuning
 *   BAHAYA       : LED merah + buzzer berbunyi putus-putus
 *   SENSOR ERROR : LED merah berkedip, LCD menyebut sensor yang rusak
 */

bool lcdAda = false;   // true = LCD terpasang dan menjawab

// Menyapa LCD. Kalau LCD baru tersambung (lagi), layarnya disiapkan dari awal.
bool lcdSiap() {
  Wire.beginTransmission(ALAMAT_LCD);
  bool menjawab = Wire.endTransmission() == 0;   // 0 = LCD menjawab
  if (menjawab && !lcdAda) {
    lcd.init();
    lcd.backlight();
  }
  lcdAda = menjawab;
  return lcdAda;
}

void siapkanTampilan() {
  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_LED_KUNING, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin();        // menyalakan I2C di SDA 21 / SCL 22
  if (lcdSiap()) {
    tulisBarisLcd(0, "   HydroSense");
    tulisBarisLcd(1, "  menyiapkan...");
  }
}

// Dipanggil setiap putaran loop(). Kedip memakai jam millis(), bukan delay().
void perbaruiLedDanBuzzer() {
  bool fasaNyala = (millis() / 500) % 2 == 0;   // bergantian setiap 0,5 detik

  digitalWrite(PIN_LED_HIJAU, statusTotal == NORMAL ? HIGH : LOW);
  digitalWrite(PIN_LED_KUNING, statusTotal == WASPADA ? HIGH : LOW);

  bool merahNyala = statusTotal == BAHAYA || (statusTotal == SENSOR_ERROR && fasaNyala);
  digitalWrite(PIN_LED_MERAH, merahNyala ? HIGH : LOW);

  // Buzzer aktif: cukup diberi HIGH lewat transistor, bunyinya dibuat sendiri oleh buzzer.
  bool buzzerNyala = statusTotal == BAHAYA && fasaNyala;
  digitalWrite(PIN_BUZZER, buzzerNyala ? HIGH : LOW);
}

// Menulis satu baris LCD. Sisa kolom diisi spasi supaya tulisan lama tertimpa
// tanpa lcd.clear() (clear membuat layar berkedip).
void tulisBarisLcd(int baris, String teks) {
  while (teks.length() < 16) {
    teks += ' ';
  }
  lcd.setCursor(0, baris);
  lcd.print(teks.substring(0, 16));
}

// Tiga halaman bergantian setiap 3 detik.
void tampilkanHalamanLcd() {
  if (!lcdSiap()) return;   // tanpa LCD, sensor dan pompa tetap jalan

  if (halamanLcd == 0) {
    if (statusTotal == SENSOR_ERROR) {
      tulisBarisLcd(0, "SENSOR ERROR");
      tulisBarisLcd(1, "Cek " + namaSensorRusak());
    } else {
      tulisBarisLcd(0, "TDS:" + String(tdsPpm, 0) + " T:" + String(suhuAir, 1) + "C");
      tulisBarisLcd(1, "Air:" + String(levelAirPersen, 0) + "% " + NAMA_STATUS[statusTotal]);
    }
  } else if (halamanLcd == 1) {
    if (udaraError) {
      tulisBarisLcd(0, "Udara: DHT ERR");
    } else {
      tulisBarisLcd(0, "Udara:" + String(suhuUdara, 1) + "C " + String(kelembapanUdara, 0) + "%");
    }
    String wifi = (WiFi.status() == WL_CONNECTED) ? "OK" : "--";
    String broker = mqtt.connected() ? "OK" : "--";
    tulisBarisLcd(1, "WiFi:" + wifi + " MQTT:" + broker);
  } else {
    tulisBarisLcd(0, String("Sir:") + (pompaSirkulasiNyala ? "ON  " : "OFF ") + NAMA_MODE[modeSirkulasi]);
    String isi = isiGagal ? "GAGAL " : (pompaIsiUlangNyala ? "ON  " : "OFF ");
    tulisBarisLcd(1, "Isi:" + isi + NAMA_MODE[modeIsiUlang]);
  }
  halamanLcd = (halamanLcd + 1) % 3;
}

// Satu baris ringkasan setiap 2 detik. Angka mentah (jarak, mV) dipakai saat kalibrasi.
void tampilkanRingkasanSerial() {
  Serial.printf("[DATA] Level %.0f%% (jarak %.1f cm%s) | Air %.1fC%s | TDS %.0f ppm (%.0f mV%s%s) | "
                "Udara %.1fC %.0f%%%s | %s | Sirkulasi %s (%s) | Isi %s (%s)\n",
                levelAirPersen, jarakAirCm, levelError ? " ERR" : "",
                suhuAir, suhuAirError ? " ERR" : "",
                tdsPpm, teganganTdsMv, tdsEstimasi ? ", estimasi" : "", tdsError ? " ERR" : "",
                suhuUdara, kelembapanUdara, udaraError ? " ERR" : "",
                NAMA_STATUS[statusTotal],
                pompaSirkulasiNyala ? "ON" : "OFF", NAMA_MODE[modeSirkulasi],
                isiGagal ? "GAGAL" : (pompaIsiUlangNyala ? "ON" : "OFF"), NAMA_MODE[modeIsiUlang]);
}
