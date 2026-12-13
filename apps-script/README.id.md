[English](README.md) | **Bahasa Indonesia**

# Penerima data Google Sheets

[`Code.gs`](Code.gs) adalah web app kecil di Google Apps Script. Setiap 60 detik ESP32 mengirim satu baris data ke sana, lalu skrip menambahkannya ke Google Sheets. Riwayat tetap tercatat walaupun website sedang tidak dibuka siapa pun.

**Status (13 Desember 2026):** belum diuji dari ujung ke ujung. Simulator Wokwi tidak bisa menjangkau server Google mana pun, jadi uji pertama dilakukan dengan alat asli (uji U13 di [pengujian](../docs/testing.id.md)).

## Cara kerja

1. ESP32 memanggil alamat web app dengan permintaan HTTPS GET. Data sensor dikirim sebagai parameter di alamat URL, bersama sebuah token rahasia.
2. Skrip mencocokkan token dengan Script Property `SHEETS_TOKEN`. Jika token kosong atau salah, balasannya `DITOLAK` dan tidak ada yang ditulis.
3. Jika token benar, skrip menambah satu baris ke sheet bernama `Data` lalu membalas `OK`. Jika sheet atau baris judulnya belum ada, skrip membuatnya sendiri.

Firmware hanya mengirim baris jika `SHEETS_URL` di `rahasia.h` sudah diisi. Selama masih kosong, pencatatan dimatikan dan bagian lain tidak terpengaruh.

## Kolom

| # | Kolom | Isi |
|---|---|---|
| 1 | `waktu` | Waktu baris diterima, diisi oleh Google (bukan oleh ESP32) |
| 2 | `id` | ID alat, bawaannya `hydrosense-tt48-kel9` |
| 3 | `tds` | Kadar nutrisi dalam ppm |
| 4 | `t_air` | Suhu air dalam °C |
| 5 | `level` | Level tandon dalam % |
| 6 | `t_udara` | Suhu udara dalam °C (kosong jika DHT22 rusak) |
| 7 | `rh` | Kelembapan udara dalam % (kosong jika DHT22 rusak) |
| 8 | `status` | `NORMAL`, `WASPADA`, `BAHAYA`, atau `SENSOR_ERROR` |
| 9 | `pompa_sir` | Pompa sirkulasi: 1 menyala, 0 mati |
| 10 | `pompa_isi` | Pompa isi ulang: 1 menyala, 0 mati |
| 11 | `isi_gagal` | 1 selama alarm gagal isi ulang (ISI GAGAL) aktif |
| 12 | `tds_estimasi` | 1 jika TDS dihitung dengan suhu 25 °C karena sensor suhu air rusak |

## Cara memasang

1. Buat Google Sheets baru. Tab pertama boleh diberi nama `Data`; jika belum ada, skrip akan membuatnya.
2. Buka **Extensions → Apps Script**, hapus kode contoh, lalu tempel isi [`Code.gs`](Code.gs). Simpan.
3. Buka **Project Settings** (ikon roda gigi) → **Script Properties** → **Add script property**. Property: `SHEETS_TOKEN`. Value: satu kata acak yang panjang dan hanya diketahui tim.
4. Klik **Deploy → New deployment**, pilih jenis **Web app**, lalu atur **Execute as: Me** dan **Who has access: Anyone**. Klik **Deploy** dan izinkan akses yang diminta Google.
5. Salin **Web app URL**, yaitu alamat yang berakhiran `/exec`.
6. Di laptop yang dipakai untuk upload, buka `firmware/HydroSense/rahasia.h`. Isi `SHEETS_URL` dengan alamat `/exec` tadi dan `SHEETS_TOKEN` dengan kata dari langkah 3. Upload ulang firmware.

Setelah upload, Serial Monitor menampilkan `Google Sheets aktif` saat alat mulai. Kira-kira setiap 60 detik muncul baris seperti `[SHEETS] Kode HTTP 200, jawaban: OK`.

Jika `Code.gs` diubah di kemudian hari, terbitkan perubahannya lewat **Deploy → Manage deployments → Edit → Version: New version**. Alamat `/exec` tetap sama.

## Catatan keamanan

- Token hanya disimpan di dua tempat: Script Properties pada proyek Apps Script dan `rahasia.h` di laptop upload. Jangan pernah memasukkannya ke repositori, issue, atau tangkapan layar.
- "Who has access: Anyone" artinya siapa pun yang tahu alamatnya bisa memanggil web app ini. Pemeriksaan token yang mencegah mereka menulis baris.
- Token ikut di dalam alamat permintaan. HTTPS mengenkripsinya selama perjalanan, tetapi firmware tidak memeriksa sertifikat server. Lihat [SECURITY.id.md](../SECURITY.id.md).
- Jika token atau alamat bocor, ganti Script Property, perbarui `rahasia.h`, lalu upload ulang firmware.
