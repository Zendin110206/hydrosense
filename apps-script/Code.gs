/**
 * HydroSense - penerima data untuk Google Sheets.
 *
 * Pemasangan:
 *   1. Buat Google Sheets baru, beri nama sheet "Data".
 *   2. Extensions > Apps Script, tempel kode ini.
 *   3. Project Settings > Script Properties: tambah SHEETS_TOKEN berisi kata rahasia.
 *   4. Deploy > New deployment > Web app.
 *      Execute as: Me. Who has access: Anyone.
 *   5. Salin URL yang berakhiran /exec ke SHEETS_URL di rahasia.h,
 *      dan isi SHEETS_TOKEN di rahasia.h dengan kata rahasia yang sama.
 *
 * Website membaca riwayat dengan ?aksi=riwayat&id=<DEVICE_ID>&jam=<jam>.
 * Membaca tidak butuh token dan tidak pernah menulis; menulis tetap butuh token.
 */

const NAMA_SHEET = 'Data';
const KOLOM = ['waktu', 'id', 'tds', 't_air', 'level', 't_udara', 'rh', 'status',
               'pompa_sir', 'pompa_isi', 'isi_gagal', 'tds_estimasi'];
const KOLOM_ANGKA = new Set(['tds', 't_air', 'level', 't_udara', 'rh',
                             'pompa_sir', 'pompa_isi', 'isi_gagal', 'tds_estimasi']);

function keAngka(nilai) {
  if (typeof nilai === 'number') return Number.isFinite(nilai) ? nilai : null;
  if (nilai === null || nilai === undefined) return null;
  const teks = String(nilai).trim().replace(',', '.');
  if (teks === '') return null;
  const angka = Number(teks);
  return Number.isFinite(angka) ? angka : null;
}

function doGet(e) {
  const p = (e && e.parameter) || {};
  if (p.aksi === 'riwayat') {
    return bacaRiwayat(p.id, Number(p.jam) || 24);
  }

  const token = PropertiesService.getScriptProperties().getProperty('SHEETS_TOKEN');
  if (!token || p.token !== token) {
    return ContentService.createTextOutput('DITOLAK');
  }

  const sheet = ambilSheet();
  const baris = KOLOM.map(function (nama) {
    if (nama === 'waktu') return new Date();
    if (KOLOM_ANGKA.has(nama)) {
      const angka = keAngka(p[nama]);
      return angka === null ? '' : angka;
    }
    return p[nama] || '';
  });
  sheet.appendRow(baris);
  return ContentService.createTextOutput('OK');
}

// Baris milik satu alat dari beberapa jam terakhir, terlama dulu, sebagai JSON.
function bacaRiwayat(id, jam) {
  jam = Math.min(Math.max(jam, 1), 168);
  const batas = Date.now() - jam * 60 * 60 * 1000;
  const sheet = SpreadsheetApp.getActiveSpreadsheet().getSheetByName(NAMA_SHEET);
  const baris = [];

  if (sheet && sheet.getLastRow() > 1) {
    // Alat menulis 1 baris per menit. Cukup baca baris terakhir secukupnya
    // (2 alat x 60 baris per jam, ditambah cadangan), bukan seluruh sheet.
    const jumlah = Math.min(sheet.getLastRow() - 1, jam * 60 * 2 + 60);
    const nilai = sheet.getRange(sheet.getLastRow() - jumlah + 1, 1, jumlah, KOLOM.length).getValues();
    nilai.forEach(function (isi) {
      const waktu = new Date(isi[0]).getTime();
      if (isi[1] !== id || !(waktu >= batas)) return;
      const satu = {};
      KOLOM.forEach(function (nama, i) {
        if (nama === 'waktu') {
          satu[nama] = new Date(waktu).toISOString();
        } else if (KOLOM_ANGKA.has(nama)) {
          satu[nama] = keAngka(isi[i]);
        } else {
          satu[nama] = isi[i] === '' ? null : isi[i];
        }
      });
      baris.push(satu);
    });
  }

  const jawaban = JSON.stringify({ id: id, jam: jam, baris: baris });
  return ContentService.createTextOutput(jawaban).setMimeType(ContentService.MimeType.JSON);
}

function ambilSheet() {
  const file = SpreadsheetApp.getActiveSpreadsheet();
  let sheet = file.getSheetByName(NAMA_SHEET);
  if (!sheet) {
    sheet = file.insertSheet(NAMA_SHEET);
  }
  if (sheet.getLastRow() === 0) {
    sheet.appendRow(KOLOM);
  }
  return sheet;
}
