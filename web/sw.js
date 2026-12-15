/*
 * sw.js — service worker HydroSense.
 * Menyimpan file website sendiri supaya halaman tetap terbuka tanpa internet.
 * Aturannya "jaringan dulu, cache cadangan": saat online selalu versi terbaru,
 * saat offline memakai salinan terakhir. Data MQTT dan riwayat Google Sheets tidak pernah disimpan.
 */

const NAMA_CACHE = 'hydrosense-v1';

// Saat dipasang: simpan halaman utama dan file-file pentingnya.
self.addEventListener('install', function (acara) {
  acara.waitUntil(
    caches.open(NAMA_CACHE).then(function (cache) {
      return cache.addAll([
        './',
        'index.html',
        'css/gaya.css',
        'js/konfigurasi.js',
        'js/koneksi.js',
        'js/tampilan.js',
        'js/grafik.js',
        'js/riwayat.js',
        'js/aplikasi.js',
        'vendor/mqtt-5.17.0.min.js',
        'vendor/chart-4.6.3.umd.min.js',
        'fonts/outfit.woff2',
        'icons/favicon.svg',
        'manifest.webmanifest',
      ]);
    })
  );
  self.skipWaiting();
});

// Saat aktif: buang cache versi lama.
self.addEventListener('activate', function (acara) {
  acara.waitUntil(
    caches.keys().then(function (nama) {
      return Promise.all(nama.filter((n) => n !== NAMA_CACHE).map((n) => caches.delete(n)));
    })
  );
  self.clients.claim();
});

// Setiap permintaan file website: coba jaringan dulu, simpan salinannya, pakai cache jika gagal.
self.addEventListener('fetch', function (acara) {
  const alamat = new URL(acara.request.url);
  // Hanya file dari situs ini. Broker MQTT dan Google Sheets dibiarkan lewat apa adanya.
  if (acara.request.method !== 'GET' || alamat.origin !== self.location.origin) return;

  acara.respondWith(
    fetch(acara.request)
      .then(function (jawaban) {
        const salinan = jawaban.clone();
        caches.open(NAMA_CACHE).then((cache) => cache.put(acara.request, salinan));
        return jawaban;
      })
      .catch(function () {
        return caches.match(acara.request, { ignoreSearch: true });
      })
  );
});
