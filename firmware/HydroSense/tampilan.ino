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
