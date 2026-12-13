[English](calibration.md) | **Bahasa Indonesia**

# Kalibrasi

Apa yang perlu diukur di lokasi, dan di mana menuliskannya. Semua nilai ada di `firmware/HydroSense/konfigurasi.h`: ubah, simpan, lalu upload ulang firmware.

**Status (13 Desember 2026):** nilai di kode adalah setelan awal. Belum ada satu pun yang diukur di rak asli.

## Urutan

1. Pompa belum dipasang: alamat LCD dan polaritas relay, dengan sketch uji `uji_perangkat`.
2. Jarak penuh dan kosong tandon, dengan sketch uji (menu 7).
3. Faktor TDS, dibandingkan dengan TDS meter pena.
4. Dengan air dan pompa: kenaikan dan waktu maksimal isi ulang, lalu level pulih pompa sirkulasi.

## 1. Alamat LCD: `ALAMAT_LCD`

Bawaan `0x27`. Jalankan menu 1 `uji_perangkat`; menu ini menulis alamat yang ditemukan, biasanya `0x27` atau `0x3F`. Tulis nilai itu ke `ALAMAT_LCD`. Menu 2 lalu menulis teks di LCD. Jika lampu latar menyala tetapi tidak ada tulisan, putar potensiometer kontras di belakang modul LCD.

## 2. Polaritas relay: `RELAY_AKTIF_LOW`

Bawaan `true`: relay menyala saat pin IN bernilai LOW. Dengan pompa belum dipasang, jalankan menu 5 dan 6. Setiap relay harus klik menyala selama 3 detik lalu klik mati. Jika bekerja terbalik, ubah `RELAY_AKTIF_LOW = false` di `konfigurasi.h` dan di `uji_perangkat.ino`.

Cek juga bahwa kedua relay tetap mati saat ESP32 baru menyala dan setelah tombol EN (reset) ditekan.

## 3. Jarak tandon: `JARAK_PENUH_CM` dan `JARAK_KOSONG_CM`

| Setelan | Bawaan | Arti |
|---|---|---|
| `JARAK_PENUH_CM` | 25,0 | Jarak sensor ke permukaan air saat tandon penuh |
| `JARAK_KOSONG_CM` | 55,0 | Jarak saat tandon berada di level terendah yang masih aman |
| `TOLERANSI_JARAK_CM` | 3,0 | Bacaan sejauh ini di luar rentang penuh–kosong masih diterima |

JSN-SR04T tidak bisa mengukur jarak yang lebih dekat dari sekitar 20–25 cm, jadi permukaan air saat penuh harus tetap sekitar 25 cm di bawah sensor.

1. Isi tandon sampai batas penuh. Jalankan menu 7 `uji_perangkat` dan catat jaraknya (kolom pertama). Itulah `JARAK_PENUH_CM`.
2. Turunkan air ke level terendah yang masih aman untuk pompa sirkulasi. Catat jaraknya: itulah `JARAK_KOSONG_CM`.
3. Tulis kedua nilai, upload firmware utama, lalu cek baris `[DATA]`: sekitar 100 % saat penuh dan sekitar 0 % di level terendah.

Pakai sketch uji untuk mengukur. Firmware utama menganggap jarak di luar rentang yang diatur sebagai sensor rusak, jadi dengan nilai yang salah firmware tidak bisa menampilkan jarak sebenarnya.

Contoh: 25 cm saat penuh dan 55 cm saat kosong, yaitu nilai bawaan.

## 4. Faktor TDS: `TDS_FAKTOR_KALIBRASI`

Bawaan `1.0`. Celupkan probe HydroSense dan TDS meter pena ke larutan yang sama, lalu tunggu sampai kedua bacaan stabil. Kemudian:

K = bacaan TDS meter (ppm) ÷ bacaan HydroSense (ppm)

Contoh: TDS meter 600 ppm, HydroSense 550 ppm → K = 600 ÷ 550 ≈ 1,09, jadi `TDS_FAKTOR_KALIBRASI = 1.09` (di kode memakai titik). Ulangi dengan dua atau tiga larutan, pada dua suhu air seperti diminta uji U1, lalu ambil rata-ratanya. Proposal menerima selisih 10 % atau kurang. Jauhkan kabel probe dari kabel pompa.

## 5. Kenaikan dan waktu maksimal isi ulang: `ISI_KENAIKAN_MIN_CM` dan `ISI_WAKTU_MAKS_MS`

Bawaan: air harus naik 2,0 cm dalam setiap jendela 90 detik, dan satu siklus isi ulang paling lama 10 menit.

1. Saat air diam, perhatikan jarak di baris `[DATA]` selama satu menit dan catat seberapa jauh angkanya meloncat (derau).
2. Turunkan level di bawah 30 % dan biarkan pompa isi ulang mengisi sampai 80 %. Catat waktunya.
3. Buat kenaikan minimal paling sedikit tiga kali derau; 2 cm sudah cukup selama derau tetap sekitar ±0,7 cm. Atur waktu maksimal sekitar dua kali waktu isi yang terukur.

## 6. Level pulih pompa sirkulasi: `SIRKULASI_HIDUP_LAGI_DARI`

Bawaan 25 %. Saat pompa sirkulasi berhenti, air dari pipa mengalir kembali ke tandon sehingga level naik sedikit. Setelah pompa berhenti di bawah 15 %, perhatikan setinggi apa level naik. Jika air yang kembali saja sudah mengangkat level sampai level pulih, pompa akan terus nyala-mati; naikkan nilainya sampai hal itu tidak terjadi lagi.

## Nilai lain

Batas status (bagian 6 `konfigurasi.h`) dan interval waktu (bagian 9) mengikuti proposal. Ubah hanya jika tim setuju, dan perbarui halaman [arsitektur](architecture.id.md) di pull request yang sama.
