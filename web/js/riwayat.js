/*
 * riwayat.js
 * Membaca riwayat dari Google Sheets lewat web app Apps Script (aksi=riwayat, hanya membaca),
 * menggambarnya, dan membuat file CSV langsung di browser.
 */

import { PENGATURAN } from './konfigurasi.js';
import { gambarRiwayat } from './grafik.js';

// Urutan kolom sama dengan sheet "Data" (apps-script/Code.gs).
const KOLOM = ['waktu', 'id', 'tds', 't_air', 'level', 't_udara', 'rh', 'status',
  'pompa_sir', 'pompa_isi', 'isi_gagal', 'tds_estimasi'];

let kunciAlat = PENGATURAN.alatAwal;
let jam = PENGATURAN.jamRiwayatAwal;
let baris = [];
let nomorMuat = 0;   // jawaban dari permintaan lama diabaikan

const el = (id) => document.getElementById(id);

export function siapkanRiwayat() {
  for (const tombol of el('pilih-jam').querySelectorAll('button')) {
    tombol.addEventListener('click', function () {
      jam = Number(tombol.dataset.jam);
      for (const lain of el('pilih-jam').querySelectorAll('button')) lain.setAttribute('aria-pressed', String(lain === tombol));
      muatRiwayat(kunciAlat);
    });
  }
  el('ulang-riwayat').addEventListener('click', function () { muatRiwayat(kunciAlat); });
  el('unduh-csv').addEventListener('click', unduhCsv);
}

export async function muatRiwayat(alat) {
  kunciAlat = alat;
  baris = [];
  gambarRiwayat([]);

  if (!PENGATURAN.alamatSheets) {
    tampilkanKeadaan('Riwayat belum tersedia: Google Sheets belum dihubungkan ke website ini.');
    return;
  }

  const nomorIni = ++nomorMuat;
  tampilkanKeadaan('Memuat riwayat ' + jam + ' jam terakhir…');
  try {
    // Permintaan GET biasa, tanpa header tambahan, supaya diizinkan browser dari alamat mana pun.
    const alamat = PENGATURAN.alamatSheets + '?aksi=riwayat&id=' +
      encodeURIComponent(PENGATURAN.alat[alat].id) + '&jam=' + jam;
    const jawaban = await fetch(alamat);
    const isi = await jawaban.json();
    if (nomorIni !== nomorMuat) return;   // pengguna sudah memilih yang lain
    if (!Array.isArray(isi.baris)) throw new Error('jawaban tidak berisi baris');

    baris = isi.baris;
    if (baris.length === 0) {
      tampilkanKeadaan('Belum ada data dari ' + PENGATURAN.alat[alat].nama.toLowerCase() + ' dalam ' + jam + ' jam terakhir.');
      return;
    }
    tampilkanKeadaan('');
    gambarRiwayat(baris);
    el('jumlah-riwayat').textContent = baris.length + ' baris dalam ' + jam + ' jam terakhir, mulai ' +
      waktuLokal(baris[0].waktu) + '.';
  } catch (salah) {
    if (nomorIni !== nomorMuat) return;
    tampilkanKeadaan('Riwayat gagal dimuat. Periksa internet, lalu coba lagi.', true);
  }
}

function tampilkanKeadaan(pesan, bisaDiulang) {
  el('keadaan-riwayat').textContent = pesan;
  el('keadaan-riwayat').hidden = pesan === '';
  el('wadah-riwayat').hidden = pesan !== '';
  el('jumlah-riwayat').textContent = '';
  el('ulang-riwayat').hidden = !bisaDiulang;
  el('unduh-csv').disabled = pesan !== '';
}

// CSV dibuat dari baris yang sudah dimuat, tanpa meminta data lagi.
function unduhCsv() {
  const isi = [KOLOM.join(',')];
  for (const b of baris) {
    isi.push(KOLOM.map((k) => selCsv(k === 'waktu' ? waktuLokal(b.waktu) : b[k])).join(','));
  }
  const berkas = new Blob(['﻿' + isi.join('\r\n')], { type: 'text/csv;charset=utf-8' });
  const tautan = document.createElement('a');
  tautan.href = URL.createObjectURL(berkas);
  tautan.download = 'hydrosense_riwayat_' + kunciAlat + '_' + waktuLokal(Date.now()).slice(0, 10) + '.csv';
  tautan.click();
  URL.revokeObjectURL(tautan.href);
}

function selCsv(nilai) {
  if (nilai === null || nilai === undefined) return '';
  const teks = String(nilai);
  return /[",\r\n]/.test(teks) ? '"' + teks.replace(/"/g, '""') + '"' : teks;
}

// Waktu setempat: "2026-12-15 09:31:05"
function waktuLokal(waktu) {
  const w = new Date(waktu);
  const dua = (n) => String(n).padStart(2, '0');
  return w.getFullYear() + '-' + dua(w.getMonth() + 1) + '-' + dua(w.getDate()) + ' ' +
    dua(w.getHours()) + ':' + dua(w.getMinutes()) + ':' + dua(w.getSeconds());
}
