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
