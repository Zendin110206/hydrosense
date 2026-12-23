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
