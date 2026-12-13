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
