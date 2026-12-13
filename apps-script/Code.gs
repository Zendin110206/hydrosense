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
 */

const NAMA_SHEET = 'Data';
const KOLOM = ['waktu', 'id', 'tds', 't_air', 'level', 't_udara', 'rh', 'status',
               'pompa_sir', 'pompa_isi', 'isi_gagal', 'tds_estimasi'];

function doGet(e) {
  const p = e.parameter;
  const token = PropertiesService.getScriptProperties().getProperty('SHEETS_TOKEN');
  if (!token || p.token !== token) {
    return ContentService.createTextOutput('DITOLAK');
  }

  const sheet = ambilSheet();
  const baris = KOLOM.map(function (nama) {
    return nama === 'waktu' ? new Date() : (p[nama] || '');
  });
  sheet.appendRow(baris);
  return ContentService.createTextOutput('OK');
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
