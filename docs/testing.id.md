[English](testing.md) | **Bahasa Indonesia**

# Pengujian

Apa yang sudah dicek, bagaimana caranya, dan apa yang masih terbuka. Berhasil di-compile dan disimulasikan tidak sama dengan sudah diuji di alat asli; halaman ini memisahkan ketiganya.

| Pemeriksaan | Hasil | Tanggal |
|---|---|---|
| Compile: tiga sketch untuk dua board dengan versi yang dikunci | lolos, di laptop dan di CI pada setiap pull request | 13 Desember 2026 |
| Simulasi Wokwi firmware, skenario A–H | sesuai harapan (di bawah) | 12 Desember 2026 |
| Skenario simulasi proposal S1–S9 | sesuai harapan, dengan sketch simulasi versi sebelumnya | 21 November 2026 |
| Uji perangkat keras U1–U15 | **belum diuji** | direncanakan di lokasi |
| Google Sheets dari ujung ke ujung | **belum diuji**: simulator tidak bisa menjangkau Google | bersama alat (U13) |
| Dashboard web di browser: firmware Wokwi, pesan uji, lima lebar layar, PWA | sesuai harapan ([di bawah](#web-dashboard)); belum dengan alat asli | 15 Desember 2026 |

## Compile

CI meng-compile `firmware/HydroSense`, `firmware/uji_perangkat`, dan `simulation/wokwi/sketch` untuk **ESP32 Dev Module** dan **DOIT ESP32 DEVKIT V1**, dengan ESP32 Arduino core 3.3.0, arduino-cli 1.5.1, dan versi library yang tercantum di [memulai](getting-started.id.md). Sketch yang sama juga di-compile di laptop dengan versi yang sama pada 13 Desember 2026; firmware utama memakai sekitar 84 % flash.

Satu-satunya peringatan dari kode proyek sendiri adalah `#warning` yang memang disengaja tentang `rahasia.h` yang belum dibuat. Peringatan lain berasal dari library (LiquidCrystal I2C, OneWire) dan inti ESP32.

## Skenario Wokwi A–H (12 Desember 2026)

Dijalankan di browser dengan sketch simulasi hasil generator ([simulasi](../simulation/wokwi/README.id.md)): HC-SR04 menggantikan JSN-SR04T, potensiometer menggantikan probe TDS, relay aktif HIGH, jarak penuh dan kosong 5 dan 30 cm. Perintah dikirim lewat broker publik.

| | Pengaturan | Hasil |
|---|---|---|
| A | Nilai normal, lalu perintah `sir:off`, `sir:auto`, `isi:on`, `isi:off`, `halo` | NORMAL. Empat perintah pertama diterima; `halo` ditolak (`perintah tidak dikenal`) |
| B | TDS 732 ppm | WASPADA |
| C | Suhu air 29 °C | BAHAYA, LED merah, buzzer |
| D | Level 19 %, lalu 88 % | Pompa isi ulang menyala (WASPADA), lalu mati pada 88 % (NORMAL) |
| E | Level 7 %, `sir:on`, tunggu, `isi:on`, naikkan level ke 23 % lalu 31 %, `reset` | `sir:on` ditolak (`level rendah`); ISI GAGAL setelah 90 detik tanpa kenaikan; `isi:on` ditolak (`isi gagal, reset dulu`); sirkulasi masih terkunci di 23 % dan menyala lagi di 31 %; `reset` diterima |
| F | Kabel data DS18B20 dilepas | SENSOR ERROR setelah tiga kali gagal; TDS ditandai estimasi; pompa tetap diatur oleh level |
| G | Kabel ECHO ultrasonik dilepas | SENSOR ERROR; kedua pompa mati |
| H | Token Telegram dan alamat Google Sheets palsu | Telegram sampai ke server dan mendapat HTTP 401, wajar untuk token palsu, sementara loop tetap berjalan. Google Sheets tidak bisa dijangkau dari simulator (`connection refused`) |

![Wokwi, skenario A: nilai normal; pompa sirkulasi dimatikan lewat perintah](images/wokwi-normal.webp)

![Wokwi, skenario E: sirkulasi terkunci di 23 %, menyala lagi di 31 %, lalu reset diterima](images/wokwi-refill-lock.webp)

![Wokwi, skenario G: kabel ECHO dilepas, SENSOR ERROR dan kedua pompa mati](images/wokwi-echo-off.webp)

Simulasi tidak menunjukkan ketelitian sensor, zona buta JSN-SR04T, polaritas relay, sambungan kabel dan tegangan, Telegram dengan token asli, Google Sheets, maupun perilaku dengan air sungguhan.

## Skenario proposal S1–S9

Tabel 7.2 proposal. Skenario ini dijalankan pada 21 November 2026 dengan sketch satu file versi sebelumnya yang dipakai di proposal. Skenario A–G mengulang pemeriksaan yang sama dengan firmware sekarang.

| Proposal | Yang dicek | Firmware sekarang |
|---|---|---|
| S1 | Nilai normal: NORMAL, sirkulasi menyala | A |
| S2 | TDS 730 ppm: WASPADA | B |
| S3 | Suhu air 29 °C: BAHAYA | C |
| S4 | Level 20 %, lalu 88 %: isi ulang menyala, lalu mati | D |
| S5 | Level di bawah 10 % yang tidak naik: ISI GAGAL | E |
| S6 | `sir:on` saat level rendah: ditolak | E |
| S7 | `sir:off`, lalu `sir:auto`: keduanya diterima | A |
| S8 | DS18B20 dilepas: SENSOR ERROR, pompa tetap diatur level | F |
| S9 | ECHO dilepas: kedua pompa mati | G |

## Web dashboard

Diuji pada 15 Desember 2026 di Chrome di laptop pengembangan, dengan broker publik sungguhan. Ada dua sumber data, tidak pernah bersamaan:

- firmware asli yang berjalan di simulasi Wokwi (ID alat `hydrosense-tt48-kel9-wokwi`);
- pengirim uji yang mengirim data dan ack dengan format kontrak, untuk kasus yang tidak bisa dibuat simulasi.

| Pemeriksaan | Cara | Hasil |
|---|---|---|
| Data live | Wokwi berjalan; dibandingkan dengan Serial Monitor | angka, status, dan keadaan pompa sama dengan baris `[DATA]` |
| WASPADA dan BAHAYA beserta penyebabnya | Wokwi: jarak 25 cm (level 19 %) dan 29 cm (level 3–4 %). Pengirim uji: TDS 732 ppm, air 29 °C | WASPADA "level air", BAHAYA "level air", WASPADA "TDS", BAHAYA "suhu air" |
| SENSOR ERROR | Wokwi: jarak di luar rentang; kabel DS18B20 dilepas. Pengirim uji: setiap tanda `err`, lalu semuanya sekaligus | sensor yang rusak disebut namanya; nilainya ditandai bukan bacaan baru; kedua pompa mati saat sensor level rusak |
| Perintah diterima | Wokwi: `sir:off`, `sir:auto`, `isi:on`, `isi:off`, `isi:auto`, `reset` | "Diterima"; 0,6–1,1 detik dari klik sampai balasan tampil |
| Perintah ditolak | Wokwi: `level rendah`, `isi gagal, reset dulu`, `sensor level error`, `tandon sudah penuh`. Pengirim uji: `perintah tidak dikenal` | "Ditolak" dengan alasan dalam kalimat biasa dan alasan aslinya |
| Tanpa ack, ack terlambat | Pengirim uji | "Tidak terkonfirmasi" setelah 5 detik dan tombol bisa dipakai lagi; ack setelah 6 detik tetap memperbarui hasil |
| Offline lalu online lagi | Wokwi dihentikan, lalu dijalankan | "data lama" setelah 15 detik, "offline" (Last Will) sekitar 22 detik setelah data terakhir; online dan ada data lagi setelah dijalankan ulang |
| Perintah tidak pernah retained | Klien MQTT baru berlangganan kedua topik `cmd` | tidak ada pesan tersimpan |
| Latensi di browser (U8) | Pengirim uji mengirim → layar | 0,20 detik (5 pesan) |
| Pesan rusak, nilai `null`, uptime panjang | Pengirim uji | dilewati tanpa menghentikan halaman; "—" untuk nilai kosong; "40 hari 3 jam" |
| Lebar 1440, 1024, 820, 390, dan 360 px | Browser | tidak bisa digeser ke samping; target sentuh minimal 44 px di HP; menu bisa dipakai dengan sentuhan dan keyboard |
| Aksesibilitas | Browser | satu `h1`, landmark, label di setiap kontrol, hasil perintah diumumkan, kontras teks terukur minimal 4,5 : 1 |
| PWA | Chrome di `localhost` | manifest dan ikon valid; service worker aktif; halaman terbuka dari cache saat server dimatikan |
| Aksi baca Apps Script | Uji logika dengan tiruan layanan Google | 14 dari 14 lolos; uji di Google menunggu sheet-nya dibuat |

Belum: alat asli, jaringan seluler (U9), riwayat dengan Google Sheet sungguhan, dan pemasangan di HP (U15).

## Uji perangkat keras U1–U15

Dari Tabel 7.5 proposal. Status per 13 Desember 2026: **belum ada yang dijalankan.** Hasilnya akan ditambahkan di sini, lengkap dengan tanggal, setelah pengujian di lokasi.

| Kode | Uji | Cara | Berhasil jika |
|---|---|---|---|
| U1 | Akurasi TDS | Bandingkan dengan TDS meter acuan pada minimal 3 larutan dan 2 suhu | selisih ≤ 10 % |
| U2 | Suhu air | Bandingkan DS18B20 dengan termometer | selisih ≤ 1 °C |
| U3 | Level tandon | Isi tandon 25, 50, 75, 80, dan 100 %, ukur dengan penggaris, catat derau 50 sampel | selisih ≤ 5 poin persen |
| U4 | Suhu dan kelembapan udara | Bandingkan DHT22 dengan alat acuan bila ada | bacaan stabil, selisih dicatat |
| U5 | Status dan indikator | Jalankan S1–S5 dengan larutan sungguhan | LED, buzzer, LCD, dan website sesuai Tabel 4.1 |
| U6 | Pompa sirkulasi | Turunkan level di bawah 15 %, lalu naikkan; coba Auto, On, dan Off | mati di bawah 15 %, menyala lagi mulai 25 %; mode On tidak melewati pengaman |
| U7 | Pompa isi ulang | Turunkan level di bawah 30 %, lalu kosongkan tandon cadangan; catat waktu isi 30–80 % | berhenti di 80 %; ISI GAGAL jika air tidak naik dalam 90 detik; waktu maksimal ditetapkan |
| U8 | Latensi website | Catat waktu dari perubahan sensor sampai tampil di website | ≤ 10 detik |
| U9 | Kontrol jarak jauh | Dari website lewat jaringan seluler, kirim perintah yang harus diterima dan yang harus ditolak | ack diterima atau ditolak, dan relay berubah, dalam 5 detik |
| U10 | Koneksi putus | Matikan WiFi selama 1 menit, lalu nyalakan lagi | kendali lokal tetap jalan; website menampilkan offline; alat tersambung lagi sendiri |
| U11 | Uji 24 jam | Biarkan alat berjalan, lalu unduh CSV | tanpa restart; data minimal 95 % lengkap |
| U12 | Notifikasi Telegram | Ubah kondisi ke WASPADA, BAHAYA, lalu NORMAL | pesan masuk dalam 30 detik; tidak berulang dalam 10 menit |
| U13 | Google Sheets | Jalankan pencatatan minimal 60 menit | sekitar 1 baris per menit; jeda dicatat |
| U14 | Deteksi sensor rusak | Cabut DS18B20 dan kabel ultrasonik satu per satu | SENSOR ERROR dalam 10 detik; sensor level rusak mematikan kedua pompa |
| U15 | PWA dan usability | Pasang website di HP; minimal 5 orang mengerjakan 4 tugas lalu mengisi kuesioner SUS | PWA terpasang; rata-rata skor SUS ≥ 68 |

U5, U8, U9, U11, dan U15 juga membutuhkan website. Website sudah siap dan diuji di browser pada 15 Desember 2026 ([di atas](#web-dashboard)).
