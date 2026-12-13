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
