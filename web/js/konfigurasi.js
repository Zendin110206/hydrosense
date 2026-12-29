/*
 * konfigurasi.js
 * Semua setelan website ada di sini, seperti konfigurasi.h di firmware.
 * Kalau ada yang perlu diganti (misalnya alamat Google Sheets), cukup ubah file ini.
 */

export const PENGATURAN = {
  // Broker MQTT publik HiveMQ. Browser wajib memakai WebSocket aman (wss, port 8884);
  // ESP32 memakai port 1883. Keduanya bertemu di broker yang sama.
  // mqtt-dashboard.com adalah nama lain server broker.hivemq.com, tetapi hanya punya alamat
  // IPv4. Lewat data seluler, alamat IPv6 broker.hivemq.com terputus saat TLS dimulai.
  alamatBroker: 'wss://mqtt-dashboard.com:8884/mqtt',

  // Alat yang bisa dipilih. ID harus sama persis dengan DEVICE_ID di firmware.
  alat: {
    asli: { id: 'hydrosense-tt48-kel9', nama: 'Alat asli' },
    wokwi: { id: 'hydrosense-tt48-kel9-wokwi', nama: 'Simulasi Wokwi' },
  },
  alatAwal: 'asli',

  // Waktu (milidetik). Alat mengirim data tiap 5 detik (INTERVAL_KIRIM_MQTT di konfigurasi.h).
  batasDataLamaMs: 15000,    // 15 detik tanpa data (3 kali kiriman terlewat) = data lama
  batasTungguAckMs: 5000,    // tunggu balasan perintah paling lama 5 detik
  jedaSambungUlangMs: 3000,  // coba sambung lagi ke broker tiap 3 detik

  // Riwayat dari Google Sheets: alamat web app Apps Script (berakhiran /exec).
  // Alamat ini publik dan hanya untuk MEMBACA. Menulis ke sheet tetap butuh token
  // yang hanya diketahui alat. Kosong = riwayat belum dipasang.
  alamatSheets: 'https://script.google.com/macros/s/AKfycbykEUPPfvKdMf1X_RHOi2Ksj3kdNRIOK69BARX7Y92jjJhRtUSUlpVh9dRdVoMtusqa/exec',
  jamRiwayatAwal: 24,        // pilihan 6, 24, dan 72 jam ada di index.html

  // Grafik live: 120 titik x 5 detik = 10 menit terakhir
  titikGrafikLive: 120,
};

// Topik MQTT: hydrosense/<ID alat>/<jenis>; jenis = data, status, cmd, atau ack.
export function topikAlat(idAlat, jenis) {
  return 'hydrosense/' + idAlat + '/' + jenis;
}

// Rentang normal dari konfigurasi.h (Tabel 4.1 proposal), hanya untuk teks bantuan.
// Status sebenarnya selalu dikirim alat (st.*); website tidak menghitungnya sendiri.
export const RENTANG_NORMAL = {
  tds: '400–700 ppm',
  suhuAir: '15–26 °C',
};
