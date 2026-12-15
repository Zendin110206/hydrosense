/*
 * aplikasi.js
 * Titik mulai website: memilih alat, menghubungkan koneksi.js dengan halaman,
 * dan menyiapkan tombol, menu, riwayat, serta mode offline (PWA).
 */

import { PENGATURAN } from './konfigurasi.js';
import { mulaiKoneksi, gantiAlat, kirimPerintah } from './koneksi.js';
import * as tampilan from './tampilan.js';
import { siapkanGrafik, tambahTitikLive, kosongkanLive } from './grafik.js';
import { siapkanRiwayat, muatRiwayat } from './riwayat.js';

// 1. Alat yang dipantau: ?alat=wokwi di alamat, pilihan terakhir di browser ini, atau alat asli.
let kunciAlat = pilihAlatAwal();

function pilihAlatAwal() {
  const dariAlamat = new URLSearchParams(location.search).get('alat');
  if (dariAlamat in PENGATURAN.alat) return dariAlamat;
  const tersimpan = localStorage.getItem('hydrosense-alat');
  return tersimpan in PENGATURAN.alat ? tersimpan : PENGATURAN.alatAwal;
}

// 2. Siapkan halaman, lalu sambungkan. Setiap kabar dari koneksi.js diteruskan ke halaman.
siapkanGrafik();
siapkanRiwayat();
tampilan.kosongkan(PENGATURAN.alat[kunciAlat].nama);
document.querySelector('input[name="alat"][value="' + kunciAlat + '"]').checked = true;

mulaiKoneksi(PENGATURAN.alat[kunciAlat].id, {
  ubahKoneksi: tampilan.tampilkanKoneksi,
  ubahStatusAlat: tampilan.tampilkanStatusAlat,
  tampilkanData: function (data, waktu) {
    tampilan.tampilkanData(data, waktu);
    tambahTitikLive(data, waktu);
  },
  perbaruiPompa: tampilan.tampilkanPompa,
  hasilPerintah: tampilan.tampilkanHasilPerintah,
});
setInterval(tampilan.perbaruiUmurData, 1000);
muatRiwayat(kunciAlat);

// 3. Tombol pompa → perintah ke alat
tampilan.saatTombolPompa(kirimPerintah);

// 4. Pindah antara alat asli dan simulasi Wokwi
for (const pilihan of document.querySelectorAll('input[name="alat"]')) {
  pilihan.addEventListener('change', function () {
    kunciAlat = pilihan.value;
    localStorage.setItem('hydrosense-alat', kunciAlat);
    gantiAlat(PENGATURAN.alat[kunciAlat].id);
    tampilan.kosongkan(PENGATURAN.alat[kunciAlat].nama);
    kosongkanLive();
    muatRiwayat(kunciAlat);
  });
}

// 5. Menu di HP dan tablet: laci dari kiri
const menu = document.getElementById('menu');
const tirai = document.getElementById('tirai');
const tombolMenu = document.getElementById('buka-menu');

function aturMenu(terbuka) {
  menu.classList.toggle('terbuka', terbuka);
  tirai.hidden = !terbuka;
  tombolMenu.setAttribute('aria-expanded', String(terbuka));
  if (terbuka) menu.querySelector('a').focus();
  else if (menu.contains(document.activeElement)) tombolMenu.focus();
}
tombolMenu.addEventListener('click', function () { aturMenu(true); });
document.getElementById('tutup-menu').addEventListener('click', function () { aturMenu(false); });
tirai.addEventListener('click', function () { aturMenu(false); });
document.addEventListener('keydown', function (e) {
  if (e.key === 'Escape' && menu.classList.contains('terbuka')) aturMenu(false);
});
for (const tautan of menu.querySelectorAll('nav a')) {
  tautan.addEventListener('click', function () { aturMenu(false); });
}

// Tandai bagian yang sedang terlihat di menu.
const pengamat = new IntersectionObserver(function (daftar) {
  for (const bagian of daftar) {
    if (!bagian.isIntersecting) continue;
    for (const tautan of menu.querySelectorAll('nav a')) {
      tautan.classList.toggle('aktif', tautan.getAttribute('href') === '#' + bagian.target.id);
    }
  }
}, { rootMargin: '-40% 0px -55% 0px' });
for (const bagian of document.querySelectorAll('main .bagian')) pengamat.observe(bagian);

// 6. Internet perangkat putus: halaman tetap terbuka dari cache, beri tahu pengguna.
function aturPesanOffline() {
  document.getElementById('pesan-offline').hidden = navigator.onLine;
}
window.addEventListener('online', aturPesanOffline);
window.addEventListener('offline', aturPesanOffline);
aturPesanOffline();

// 7. Service worker: menyimpan file website supaya bisa dibuka tanpa internet dan dipasang di HP.
if ('serviceWorker' in navigator) {
  navigator.serviceWorker.register('sw.js');
}
