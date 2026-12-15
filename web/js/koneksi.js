/*
 * koneksi.js
 * Jalur data antara website dan alat, lewat broker MQTT. Setara jaringan.ino di firmware.
 * Baca dari atas ke bawah:
 *   1. sambung ke broker
 *   2. berlangganan topik data, status, dan ack milik alat yang dipilih
 *   3. setiap pesan masuk dibaca, lalu diserahkan ke halaman
 *   4. kirim perintah pompa beserta nomor perintahnya
 *   5. tunggu balasan (ack) paling lama 5 detik, lalu laporkan hasilnya
 * Website tidak pernah bicara langsung dengan ESP32. Keduanya hanya bertemu di broker.
 */

import { PENGATURAN, topikAlat } from './konfigurasi.js';

// Pustaka MQTT.js dimuat oleh index.html (vendor/mqtt-5.17.0.min.js).
const mqtt = window.mqtt;

// Perintah yang boleh dikirim, persis seperti di kontrak MQTT (docs/mqtt-contract.md).
const PERINTAH_SAH = ['sir:auto', 'sir:on', 'sir:off', 'isi:auto', 'isi:on', 'isi:off', 'reset'];

let klien = null;        // koneksi ke broker
let idAlat = '';         // alat yang sedang dipantau
let halaman = null;      // fungsi-fungsi halaman yang dipanggil saat ada kabar baru
let nomorTerakhir = 0;   // penghitung nomor perintah dari browser ini

// Awalan acak supaya nomor perintah browser ini tidak sama dengan browser lain.
const awalanNomor = hurufAcak(4);

// Perintah dari browser ini yang belum dibalas. Kuncinya nomor perintah.
const perintahTerkirim = {};

// ---------------------------------------------------------------------------
// 1. Sambung ke broker
// ---------------------------------------------------------------------------
export function mulaiKoneksi(alatAwal, fungsiHalaman) {
  idAlat = alatAwal;
  halaman = fungsiHalaman;
  halaman.ubahKoneksi('menyambung');

  klien = mqtt.connect(PENGATURAN.alamatBroker, {
    clientId: 'hydrosense-web-' + hurufAcak(8),  // ID sendiri, tidak pernah ID alat
    clean: true,                                 // broker tidak perlu menyimpan sesi lama
    reconnectPeriod: PENGATURAN.jedaSambungUlangMs,  // putus? coba lagi otomatis
    keepalive: 30,                               // kabari broker tiap 30 detik bahwa kita masih ada
    connectTimeout: 10000,
  });

  // Saat tersambung (juga setelah sambung ulang), langsung berlangganan lagi.
  klien.on('connect', function () {
    halaman.ubahKoneksi('tersambung');
    langganan(idAlat);
  });
  klien.on('close', function () {
    halaman.ubahKoneksi('terputus');
  });
  klien.on('message', terimaPesan);
}

// ---------------------------------------------------------------------------
// 2. Berlangganan topik alat yang dipilih
// ---------------------------------------------------------------------------
function langganan(alat) {
  // QoS 0: cukup untuk data yang terus diperbarui tiap 5 detik.
  klien.subscribe([topikAlat(alat, 'data'), topikAlat(alat, 'status'), topikAlat(alat, 'ack')], { qos: 0 });
}

// Pindah dari alat asli ke simulasi Wokwi (atau sebaliknya).
export function gantiAlat(alatBaru) {
  if (klien.connected) {
    klien.unsubscribe([topikAlat(idAlat, 'data'), topikAlat(idAlat, 'status'), topikAlat(idAlat, 'ack')]);
  }
  // Perintah untuk alat lama tidak akan dibalas di topik alat baru.
  for (const nomor in perintahTerkirim) {
    clearTimeout(perintahTerkirim[nomor].batasWaktu);
    delete perintahTerkirim[nomor];
  }
  idAlat = alatBaru;
  if (klien.connected) {
    langganan(idAlat);
  }
}

// ---------------------------------------------------------------------------
// 3. Pesan masuk dari broker
// ---------------------------------------------------------------------------
function terimaPesan(topik, isi) {
  // Abaikan sisa pesan dari alat yang baru saja ditinggalkan.
  if (!topik.startsWith(topikAlat(idAlat, ''))) return;

  const jenis = topik.split('/')[2];   // 'data', 'status', atau 'ack'
  const teks = isi.toString();

  // status berupa teks biasa: "online" (dari alat) atau "offline" (Last Will dari broker).
  if (jenis === 'status') {
    if (teks === 'online' || teks === 'offline') {
      halaman.ubahStatusAlat(teks);
    }
    return;
  }

  // data dan ack berupa JSON. Pesan rusak dilewati supaya halaman tetap jalan.
  const pesan = bacaJson(teks);
  if (pesan === null) {
    console.warn('Pesan rusak di ' + topik + ' dilewati');
    return;
  }

  if (jenis === 'data') {
    halaman.tampilkanData(pesan, Date.now());   // catat juga jam pesan tiba
  } else if (jenis === 'ack') {
    terimaAck(pesan);
  }
}

function bacaJson(teks) {
  try {
    const hasil = JSON.parse(teks);
    return typeof hasil === 'object' && hasil !== null ? hasil : null;
  } catch (salah) {
    return null;
  }
}

// ---------------------------------------------------------------------------
// 4. Kirim perintah pompa
// ---------------------------------------------------------------------------
// pompa = 'sir' (sirkulasi) atau 'isi' (isi ulang); reset alarm ISI GAGAL ikut pompa 'isi'.
// Mengembalikan false jika perintah tidak bisa dikirim sekarang.
export function kirimPerintah(perintah, pompa) {
  if (!PERINTAH_SAH.includes(perintah) || !klien.connected) return false;

  // Satu perintah per pompa: tunggu balasan perintah sebelumnya dulu.
  if (sedangMenunggu(pompa)) return false;

  nomorTerakhir = nomorTerakhir + 1;
  const nomor = awalanNomor + nomorTerakhir;   // hanya huruf dan angka, contoh "k7qa12"

  // Contoh isi pesan: "sir:off#k7qa12". Retain WAJIB false: perintah lama tidak boleh
  // dikirim ulang oleh broker saat alat tersambung lagi.
  klien.publish(topikAlat(idAlat, 'cmd'), perintah + '#' + nomor, { qos: 0, retain: false });
  halaman.hasilPerintah(pompa, { keadaan: 'mengirim', perintah: perintah });

  // ---------------------------------------------------------------------------
  // 5. Tunggu balasan paling lama 5 detik
  // ---------------------------------------------------------------------------
  perintahTerkirim[nomor] = {
    pompa: pompa,
    perintah: perintah,
    lewatBatas: false,
    batasWaktu: setTimeout(function () {
      // Tidak ada balasan. Tombol boleh dipakai lagi, tetapi catatan perintah disimpan:
      // jika balasan datang terlambat, hasilnya tetap ditampilkan.
      perintahTerkirim[nomor].lewatBatas = true;
      halaman.hasilPerintah(pompa, { keadaan: 'tidak-terkonfirmasi', perintah: perintah });
    }, PENGATURAN.batasTungguAckMs),
  };
  return true;
}

// Balasan dari alat. Contoh: {"id":"k7qa12","cmd":"sir:off","hasil":"diterima","alasan":"",...}
function terimaAck(ack) {
  // Keadaan pompa di balasan selalu dipakai, juga untuk perintah dari browser lain.
  halaman.perbaruiPompa(ack);

  const kiriman = perintahTerkirim[ack.id];
  if (!kiriman) return;   // bukan perintah dari browser ini

  clearTimeout(kiriman.batasWaktu);
  delete perintahTerkirim[ack.id];
  halaman.hasilPerintah(kiriman.pompa, {
    keadaan: ack.hasil === 'diterima' ? 'diterima' : 'ditolak',
    perintah: kiriman.perintah,
    alasan: ack.alasan,
  });
}

// Apakah pompa ini masih menunggu balasan perintah sebelumnya?
function sedangMenunggu(pompa) {
  for (const nomor in perintahTerkirim) {
    if (perintahTerkirim[nomor].pompa === pompa && !perintahTerkirim[nomor].lewatBatas) return true;
  }
  return false;
}

function hurufAcak(panjang) {
  const huruf = 'abcdefghijklmnopqrstuvwxyz0123456789';
  let hasil = '';
  for (let i = 0; i < panjang; i++) {
    hasil += huruf[Math.floor(Math.random() * huruf.length)];
  }
  return hasil;
}
