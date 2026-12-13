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
