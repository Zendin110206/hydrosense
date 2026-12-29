/*
 * grafik.js
 * Dua grafik dengan Chart.js: grafik live (sejak halaman dibuka) dan grafik riwayat
 * (dari Google Sheets). Satu grafik menampilkan satu jenis data; tab memilih jenisnya.
 */

import { PENGATURAN } from './konfigurasi.js';

// Pustaka Chart.js dimuat oleh index.html (vendor/chart-4.6.3.umd.min.js).
const Chart = window.Chart;

// Jenis data. "err" = sensor yang, jika bermasalah, membuat nilainya tidak dapat dipercaya.
const SERI = {
  tds: { nama: 'TDS', satuan: 'ppm', desimal: 0, warna: '--warna-tds', err: 'tds' },
  t_air: { nama: 'Suhu air', satuan: '°C', desimal: 1, warna: '--warna-suhu', err: 'ds18b20' },
  level: { nama: 'Level air', satuan: '%', desimal: 0, warna: '--warna-level', err: 'sonar' },
};

// Isi tiap grafik: daftar waktu dan nilai untuk ketiga jenis data.
const live = { waktu: [], tds: [], t_air: [], level: [], seri: 'tds', grafik: null, teks: 'ringkasan-live' };
const riwayat = { waktu: [], tds: [], t_air: [], level: [], seri: 'tds', grafik: null, teks: 'ringkasan-riwayat' };

export function siapkanGrafik() {
  live.grafik = buatGrafik(document.getElementById('kanvas-live'));
  riwayat.grafik = buatGrafik(document.getElementById('kanvas-riwayat'));

  // Tab TDS / Suhu air / Level untuk tiap grafik
  for (const grup of document.querySelectorAll('[data-grafik]')) {
    const isi = grup.dataset.grafik === 'live' ? live : riwayat;
    for (const tombol of grup.querySelectorAll('button')) {
      tombol.addEventListener('click', function () {
        isi.seri = tombol.dataset.seri;
        for (const lain of grup.querySelectorAll('button')) lain.setAttribute('aria-pressed', String(lain === tombol));
        gambar(isi);
      });
    }
  }
}

// Gaya grafik dibuat mirip grafik di template TailAdmin: garis halus, isian bergradasi, huruf Outfit.
function buatGrafik(kanvas) {
  const gaya = getComputedStyle(document.documentElement);
  Chart.defaults.font.family = getComputedStyle(document.body).fontFamily;
  Chart.defaults.color = gaya.getPropertyValue('--abu-500').trim();

  return new Chart(kanvas, {
    type: 'line',
    data: { labels: [], datasets: [{ data: [], borderWidth: 2, pointRadius: 0, pointHoverRadius: 4, tension: 0.35, fill: true }] },
    options: {
      animation: false,
      responsive: true,
      maintainAspectRatio: false,
      interaction: { mode: 'index', intersect: false },
      plugins: { legend: { display: false } },
      scales: {
        x: { grid: { display: false }, border: { display: false }, ticks: { maxTicksLimit: 6, maxRotation: 0 } },
        y: { grid: { color: gaya.getPropertyValue('--abu-100').trim() }, border: { display: false }, ticks: { maxTicksLimit: 6 } },
      },
    },
  });
}

// Isian di bawah garis: warna garis yang memudar ke bawah.
function isianGradasi(warna) {
  return function (konteks) {
    const area = konteks.chart.chartArea;
    if (!area) return 'transparent';
    const gradasi = konteks.chart.ctx.createLinearGradient(0, area.top, 0, area.bottom);
    gradasi.addColorStop(0, warna + '33');
    gradasi.addColorStop(1, warna + '00');
    return gradasi;
  };
}

// Satu titik baru setiap data tiba. Nilai dari sensor yang bermasalah dibuat kosong (celah di grafik).
export function tambahTitikLive(data, waktu) {
  live.waktu.push(waktu);
  for (const kunci in SERI) {
    const rusak = data.err && data.err[SERI[kunci].err] === 1;
    live[kunci].push(rusak || typeof data[kunci] !== 'number' ? null : data[kunci]);
  }
  // Simpan paling banyak 120 titik (10 menit); yang paling lama dibuang.
  if (live.waktu.length > PENGATURAN.titikGrafikLive) {
    for (const daftar of [live.waktu, live.tds, live.t_air, live.level]) daftar.shift();
  }
  gambar(live);
}

export function kosongkanLive() {
  for (const daftar of [live.waktu, live.tds, live.t_air, live.level]) daftar.length = 0;
  gambar(live);
}

// Baris riwayat dari Google Sheets: [{waktu: "2026-12-15T02:30:00.000Z", tds: 682, ...}, ...]
export function gambarRiwayat(baris) {
  riwayat.waktu = baris.map((b) => new Date(b.waktu).getTime());
  for (const kunci in SERI) {
    riwayat[kunci] = baris.map((b) => (typeof b[kunci] === 'number' ? b[kunci] : null));
  }
  gambar(riwayat);
}

// Menggambar ulang satu grafik dan menulis ringkasannya sebagai teks (untuk pembaca layar).
function gambar(isi) {
  const seri = SERI[isi.seri];
  const warna = getComputedStyle(document.documentElement).getPropertyValue(seri.warna).trim();
  const panjangRentang = isi === live ? 'jam' : 'tanggal';

  const nilai = isi[isi.seri].filter((n) => n !== null);

  isi.grafik.data.labels = isi.waktu.map((w) => labelWaktu(w, panjangRentang));
  isi.grafik.data.datasets[0].data = isi[isi.seri];
  isi.grafik.data.datasets[0].label = seri.nama + ' (' + seri.satuan + ')';
  isi.grafik.data.datasets[0].borderColor = warna;
  isi.grafik.data.datasets[0].backgroundColor = isianGradasi(warna);
  isi.grafik.data.datasets[0].pointRadius = nilai.length === 1 ? 3 : 0;
  isi.grafik.update();
  const teks = document.getElementById(isi.teks);
  if (nilai.length === 0) {
    teks.textContent = isi === live ? 'Grafik muncul setelah data pertama tiba.' : '';
  } else {
    const f = (n) => n.toLocaleString('id-ID', { maximumFractionDigits: seri.desimal });
    teks.textContent = seri.nama + ': terakhir ' + f(nilai[nilai.length - 1]) + ' ' + seri.satuan +
      ', terendah ' + f(Math.min(...nilai)) + ', tertinggi ' + f(Math.max(...nilai)) +
      ' (' + nilai.length + ' titik).';
  }
  isi.grafik.canvas.setAttribute('aria-label', 'Grafik ' + seri.nama + '. ' + teks.textContent);
}

function labelWaktu(milidetik, panjang) {
  const w = new Date(milidetik);
  const jam = w.toLocaleTimeString('id-ID', { hour: '2-digit', minute: '2-digit', second: panjang === 'jam' ? '2-digit' : undefined });
  return panjang === 'jam' ? jam : w.toLocaleDateString('id-ID', { day: '2-digit', month: '2-digit' }) + ' ' + jam;
}
