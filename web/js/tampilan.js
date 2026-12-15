/*
 * tampilan.js
 * Menaruh angka, status, dan pesan ke halaman. File ini tidak tahu soal MQTT:
 * ia hanya menerima data dari koneksi.js (lewat aplikasi.js) lalu menampilkannya.
 * Status selalu dari alat (st.*); website tidak menghitung status sendiri.
 */

import { PENGATURAN, RENTANG_NORMAL } from './konfigurasi.js';

// Nama status dan mode persis seperti di alat (kontrak MQTT).
const NAMA_STATUS = ['NORMAL', 'WASPADA', 'BAHAYA', 'SENSOR ERROR'];
const KELAS_STATUS = ['normal', 'waspada', 'bahaya', 'error'];
const NAMA_PARAMETER = { tds: 'TDS', suhu: 'suhu air', level: 'level air' };
const NAMA_SENSOR = { sonar: 'sensor level (ultrasonik)', ds18b20: 'sensor suhu air (DS18B20)', tds: 'sensor TDS' };

// Alasan penolakan dari alat, dalam kalimat untuk pengguna.
const ALASAN = {
  'sensor level error': 'sensor level bermasalah',
  'level rendah': 'level air terlalu rendah',
  'isi gagal, reset dulu': 'alarm ISI GAGAL aktif, tekan Reset alarm dulu',
  'tandon sudah penuh': 'tandon sudah penuh',
  'perintah tidak dikenal': 'perintah tidak dikenal',
};

// Hal yang perlu diingat halaman.
const ingat = {
  broker: 'menyambung',        // menyambung | tersambung | terputus
  alat: 'belum-ada-kabar',     // online | offline | belum-ada-kabar
  data: null,                  // pesan data terakhir
  waktuData: 0,                // jam pesan data terakhir tiba (milidetik)
  mode: { sir: null, isi: null },
  menunggu: { sir: false, isi: false },
};

const el = (id) => document.getElementById(id);

// ---------------------------------------------------------------------------
// Koneksi ke broker dan keadaan alat (bar atas)
// ---------------------------------------------------------------------------
export function tampilkanKoneksi(keadaan) {
  ingat.broker = keadaan;
  const teks = { menyambung: 'menyambung…', tersambung: 'tersambung', terputus: 'terputus, mencoba lagi' };
  aturChip('broker', teks[keadaan], { tersambung: 'baik', menyambung: 'netral', terputus: 'buruk' }[keadaan]);
  el('umum-koneksi').textContent = 'Broker ' + teks[keadaan];
  aturKontrol();
}

export function tampilkanStatusAlat(keadaan) {
  ingat.alat = keadaan;
  aturChip('alat', keadaan, keadaan === 'online' ? 'baik' : 'buruk');
  el('umum-koneksi').textContent = 'Alat ' + keadaan;
  perbaruiBanner();
  aturKontrol();
}

function aturChip(nama, teks, keadaan) {
  el('teks-' + nama).textContent = teks;
  el('chip-' + nama).dataset.keadaan = keadaan;
}

// ---------------------------------------------------------------------------
// Data dari alat (setiap 5 detik)
// ---------------------------------------------------------------------------
export function tampilkanData(data, waktu) {
  ingat.data = data;
  ingat.waktuData = waktu;
  const st = data.st || {};
  const err = data.err || {};

  // TDS. Jika sensor TDS bermasalah, alat mengirim nilai baik terakhir.
  el('nilai-tds').textContent = angka(data.tds, 0);
  aturLabel('status-tds', st.tds);
  el('judul-tds').closest('.bacaan').classList.toggle('tidak-dipercaya', err.tds === 1);
  if (err.tds === 1) {
    el('catatan-tds').textContent = 'Sensor bermasalah: tegangan ' + angka(data.tds_mv, 0) + ' mV di atas batas sensor, angka ini bukan bacaan baru';
  } else if (data.tds_estimasi === 1) {
    el('catatan-tds').textContent = 'Estimasi: dihitung dengan suhu 25 °C karena sensor suhu air bermasalah';
  } else {
    el('catatan-tds').textContent = 'Normal ' + RENTANG_NORMAL.tds + ' · tegangan sensor ' + angka(data.tds_mv, 0) + ' mV';
  }

  // Suhu air. Jika DS18B20 bermasalah, alat mengirim nilai baik terakhir (25,0 sebelum ada bacaan).
  el('nilai-suhu').textContent = angka(data.t_air, 1);
  aturLabel('status-suhu', st.suhu);
  el('judul-suhu').closest('.bacaan').classList.toggle('tidak-dipercaya', err.ds18b20 === 1);
  el('catatan-suhu').textContent = err.ds18b20 === 1
    ? 'Sensor bermasalah: angka ini bukan bacaan baru'
    : 'Normal ' + RENTANG_NORMAL.suhuAir;

  // Level tandon. Jika sensor level bermasalah, angkanya nilai lama dan tidak dapat dipercaya.
  const levelBermasalah = err.sonar === 1;
  el('nilai-level').textContent = angka(data.level, 0);
  aturLabel('status-level', st.level);
  el('judul-level').closest('.bacaan').classList.toggle('tidak-dipercaya', levelBermasalah);
  el('catatan-level').textContent = levelBermasalah
    ? 'Tidak dapat dipercaya: sensor level bermasalah, kedua pompa dimatikan alat'
    : 'Jarak sensor ke air ' + angka(data.jarak_cm, 1) + ' cm';
  const tinggi = levelBermasalah || !angkaSah(data.level) ? 0 : Math.max(0, Math.min(100, data.level));
  el('tandon-air').style.height = tinggi + '%';

  // Udara: hanya informasi, boleh kosong (null)
  el('nilai-udara').textContent = angka(data.t_udara, 1);
  el('nilai-rh').textContent = angka(data.rh, 0);
  el('catatan-udara').textContent = err.dht === 1
    ? 'Sensor udara bermasalah. Tidak memengaruhi status'
    : 'Suhu dan kelembapan udara, tidak memengaruhi status';

  // Kesehatan sensor
  for (const sensor of ['sonar', 'ds18b20', 'tds', 'dht']) {
    const label = el('sehat-' + sensor);
    label.textContent = err[sensor] === 1 ? 'Bermasalah' : 'Baik';
    label.dataset.status = err[sensor] === 1 ? 'error' : 'normal';
  }
  el('uptime').textContent = lamaWaktu(data.uptime);

  tampilkanPompa(data);
  el('alarm-isi').hidden = data.isi_gagal !== 1;
  perbaruiUmurData();
}

// Dipanggil setiap detik: "diperbarui 3 detik lalu", atau "data lama" setelah 15 detik.
export function perbaruiUmurData() {
  if (!ingat.data) return;
  const umur = Date.now() - ingat.waktuData;
  const lama = umur > PENGATURAN.batasDataLamaMs;
  const teks = umur < 1000 ? 'baru saja diperbarui' : (lama ? 'data lama, ' : 'diperbarui ') + lamaWaktu(umur / 1000) + ' lalu';
  aturChip('data', teks, lama ? 'awas' : 'baik');
  el('konten').classList.toggle('data-lama', lama);
  perbaruiBanner();
}

// Banner besar: status dari alat, atau keterangan jika data belum ada, lama, atau alat offline.
function perbaruiBanner() {
  const banner = el('banner');
  const data = ingat.data;
  const lama = data && Date.now() - ingat.waktuData > PENGATURAN.batasDataLamaMs;

  if (!data) {
    isiBanner('tunggu', 'Menunggu data', ingat.alat === 'offline'
      ? 'Alat sedang offline. Data muncul setelah alat tersambung lagi.'
      : 'Menunggu data pertama dari alat.');
  } else if (ingat.alat === 'offline' || lama) {
    const statusTerakhir = NAMA_STATUS[(data.st || {}).total] || '—';
    isiBanner('tunggu', ingat.alat === 'offline' ? 'Alat offline' : 'Data lama',
      'Status terakhir ' + statusTerakhir + ', diterima pukul ' + jam(ingat.waktuData) + '.');
  } else if (!(data.st && NAMA_STATUS[data.st.total])) {
    isiBanner('tunggu', '—', 'Status tidak terbaca dari data terakhir.');
  } else {
    isiBanner(KELAS_STATUS[data.st.total], NAMA_STATUS[data.st.total], sebabStatus(data.st, data.err || {}));
  }

  function isiBanner(kelas, judul, sebab) {
    banner.dataset.status = kelas;
    el('banner-status').textContent = judul;
    el('banner-sebab').textContent = sebab;
  }
}

// Kalimat penyebab: parameter mana yang tidak normal, atau sensor mana yang bermasalah.
function sebabStatus(st, err) {
  if (st.total === 0) return 'Semua parameter dalam batas normal.';
  if (st.total === 3) {
    const rusak = Object.keys(NAMA_SENSOR).filter((s) => err[s] === 1).map((s) => NAMA_SENSOR[s]);
    return rusak.length ? 'Bermasalah: ' + rusak.join(', ') + '.' : 'Ada sensor yang bermasalah.';
  }
  const penyebab = Object.keys(NAMA_PARAMETER).filter((p) => st[p] > 0)
    .map((p) => NAMA_PARAMETER[p] + ' ' + NAMA_STATUS[st[p]]);
  return 'Penyebab: ' + penyebab.join(', ') + '.';
}

// ---------------------------------------------------------------------------
// Pompa: keadaan dari data atau dari balasan perintah (ack)
// ---------------------------------------------------------------------------
export function tampilkanPompa(sumber) {
  for (const pompa of ['sir', 'isi']) {
    const jalan = sumber['pompa_' + pompa];
    const label = el('jalan-' + pompa);
    label.textContent = jalan === 1 ? 'Menyala' : 'Mati';
    label.dataset.status = jalan === 1 ? 'normal' : 'kosong';

    ingat.mode[pompa] = sumber['mode_' + pompa];
    for (const tombol of document.querySelectorAll('[data-pompa="' + pompa + '"] .pilihan-mode button')) {
      tombol.setAttribute('aria-pressed', String(Number(tombol.dataset.mode) === ingat.mode[pompa]));
    }
  }
}

// Hasil perintah: mengirim → diterima / ditolak / tidak terkonfirmasi.
export function tampilkanHasilPerintah(pompa, hasil) {
  const baris = el('hasil-' + pompa);
  baris.dataset.keadaan = hasil.keadaan;
  if (hasil.keadaan === 'mengirim') {
    baris.textContent = 'Mengirim perintah ' + hasil.perintah + '…';
  } else if (hasil.keadaan === 'diterima') {
    baris.textContent = 'Diterima alat: ' + hasil.perintah + '.';
  } else if (hasil.keadaan === 'ditolak') {
    baris.textContent = 'Ditolak: ' + (ALASAN[hasil.alasan] || hasil.alasan) + '.';
    const asli = document.createElement('small');
    asli.textContent = 'Jawaban alat: "' + hasil.alasan + '" untuk ' + hasil.perintah;
    baris.append(asli);
  } else {
    baris.textContent = 'Tidak terkonfirmasi: belum ada jawaban dari alat dalam 5 detik. Cek koneksi alat.';
  }
  ingat.menunggu[pompa] = hasil.keadaan === 'mengirim';
  aturKontrol();
}

// Tombol aktif hanya jika broker tersambung, alat online, dan pompa tidak sedang menunggu jawaban.
function aturKontrol() {
  let alasan = '';
  if (ingat.broker !== 'tersambung') alasan = 'koneksi ke broker terputus';
  else if (ingat.alat === 'offline') alasan = 'alat sedang offline';
  else if (ingat.alat !== 'online') alasan = 'belum ada kabar dari alat';

  el('alasan-nonaktif').hidden = alasan === '';
  el('alasan-nonaktif').textContent = 'Kontrol belum bisa dipakai: ' + alasan + '.';
  for (const pompa of ['sir', 'isi']) {
    for (const tombol of document.querySelectorAll('[data-pompa="' + pompa + '"] button')) {
      tombol.disabled = alasan !== '' || ingat.menunggu[pompa];
    }
  }
}

// Saat tombol pompa ditekan, kirim perintahnya (fungsi kirim dari aplikasi.js).
export function saatTombolPompa(kirim) {
  for (const tombol of document.querySelectorAll('[data-pompa] button')) {
    tombol.addEventListener('click', function () {
      const pompa = tombol.closest('[data-pompa]').dataset.pompa;
      // Mode yang sudah aktif tidak perlu dikirim lagi.
      if (tombol.dataset.mode !== undefined && Number(tombol.dataset.mode) === ingat.mode[pompa]) return;
      kirim(tombol.dataset.perintah, pompa);
    });
  }
}

// Saat pindah alat: kosongkan semua angka, karena itu milik alat sebelumnya.
export function kosongkan(namaAlat) {
  ingat.alat = 'belum-ada-kabar';
  ingat.data = null;
  ingat.mode = { sir: null, isi: null };
  ingat.menunggu = { sir: false, isi: false };
  el('nama-alat').textContent = namaAlat;
  aturChip('alat', 'belum ada kabar', 'netral');
  aturChip('data', 'menunggu data', 'netral');
  el('konten').classList.remove('data-lama');
  for (const id of ['nilai-tds', 'nilai-suhu', 'nilai-level', 'nilai-udara', 'nilai-rh', 'uptime']) el(id).textContent = '—';
  for (const label of document.querySelectorAll('#ringkasan .lencana[id], #kontrol .lencana')) {
    label.textContent = '—';
    label.dataset.status = 'kosong';
  }
  for (const tombol of document.querySelectorAll('.pilihan-mode button')) tombol.setAttribute('aria-pressed', 'false');
  for (const pompa of ['sir', 'isi']) el('hasil-' + pompa).textContent = '';
  el('catatan-tds').textContent = 'Normal ' + RENTANG_NORMAL.tds;
  el('catatan-suhu').textContent = 'Normal ' + RENTANG_NORMAL.suhuAir;
  el('catatan-level').textContent = 'Jarak sensor ke air: —';
  el('tandon-air').style.height = '0';
  for (const kartu of document.querySelectorAll('.bacaan')) kartu.classList.remove('tidak-dipercaya');
  el('alarm-isi').hidden = true;
  perbaruiBanner();
  aturKontrol();
}

// ---------------------------------------------------------------------------
// Alat bantu kecil
// ---------------------------------------------------------------------------
function aturLabel(id, kode) {
  const label = el(id);
  label.textContent = NAMA_STATUS[kode] || '—';
  label.dataset.status = KELAS_STATUS[kode] || 'kosong';
}

function angkaSah(nilai) {
  return typeof nilai === 'number' && Number.isFinite(nilai);
}

// Angka gaya Indonesia (koma desimal). Nilai kosong (null) ditampilkan sebagai "—", bukan 0.
function angka(nilai, desimal) {
  if (!angkaSah(nilai)) return '—';
  return nilai.toLocaleString('id-ID', { minimumFractionDigits: desimal, maximumFractionDigits: desimal });
}

function jam(milidetik) {
  return new Date(milidetik).toLocaleTimeString('id-ID', { hour: '2-digit', minute: '2-digit', second: '2-digit' });
}

// 75 detik → "1 menit 15 detik"; 7300 detik → "2 jam 1 menit"
function lamaWaktu(detik) {
  if (!angkaSah(detik)) return '—';
  detik = Math.floor(detik);
  if (detik < 60) return detik + ' detik';
  const hari = Math.floor(detik / 86400);
  const jamnya = Math.floor((detik % 86400) / 3600);
  const menit = Math.floor((detik % 3600) / 60);
  if (hari > 0) return hari + ' hari ' + jamnya + ' jam';
  if (jamnya > 0) return jamnya + ' jam ' + menit + ' menit';
  return menit + ' menit ' + (detik % 60) + ' detik';
}
