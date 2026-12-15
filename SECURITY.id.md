[English](SECURITY.md) | **Bahasa Indonesia**

# Kebijakan keamanan

HydroSense adalah prototipe mahasiswa yang menyalakan pompa sungguhan. Baca halaman ini sebelum membiarkan alat berjalan sendiri.

## Versi yang didukung

| Versi | Didukung |
|---|---|
| 0.1.x (pra-rilis) | ya |

## Melaporkan celah keamanan

Gunakan **Security → Report a vulnerability** di repositori ini (pelaporan privat GitHub). Mohon jangan membuka issue publik untuk masalah keamanan, dan jangan pernah mencantumkan password, token, atau alamat layanan pribadi di laporan.

## Rahasia

- Data WiFi, token dan chat id bot Telegram, serta alamat dan token Google Apps Script hanya disimpan di `firmware/HydroSense/rahasia.h`, di laptop yang dipakai untuk upload firmware. File itu diabaikan Git; repositori hanya berisi templat kosong `rahasia_contoh.h`.
- Token Google Sheets juga disimpan di Script Properties proyek Apps Script, tidak pernah di kode.
- Dashboard web adalah kode publik yang berjalan di browser setiap pengunjung, jadi tidak menyimpan rahasia apa pun: hanya alamat broker, nama topik, ID alat, dan alamat Apps Script untuk membaca riwayat. Membaca riwayat tidak butuh token; menulis baris tetap butuh token yang hanya diketahui alat.
- Jika rahasia bocor: cabut token bot lewat @BotFather (`/revoke`), ganti Script Property `SHEETS_TOKEN`, ganti password WiFi, perbarui `rahasia.h`, lalu upload ulang firmware.

## Batasan yang diketahui

Batasan berikut hanya diterima untuk uji yang diawasi:

1. **Broker MQTT publik tanpa login dan TLS.** Alat tersambung ke `broker.hivemq.com` di port 1883 tanpa password dan tanpa enkripsi. Siapa pun bisa membaca topik data.
2. **Topik perintah bisa dibaca.** ID alat dan nama topik ada di repositori publik ini, jadi siapa pun bisa mengirim perintah pompa.
3. **HTTPS tanpa pemeriksaan sertifikat.** Permintaan ke Telegram dan Google Sheets memakai `setInsecure()`: koneksinya terenkripsi, tetapi identitas server tidak diperiksa.
4. **Token di alamat permintaan.** Token Google Sheets dikirim sebagai parameter URL.
5. **Dashboard web tanpa login.** Siapa pun yang membuka dashboard bisa memakai kontrol pompa, sama seperti klien MQTT mana pun. Website tidak menambahkan perlindungan sendiri dan tidak berpura-pura melakukannya.
6. **Riwayat bisa dibaca siapa pun yang tahu alamat Apps Script.** Isinya hanya bacaan sensor dan keadaan pompa.

## Yang tetap melindungi pompa

Aturan pengaman berjalan di ESP32 dan berlaku untuk setiap perintah, siapa pun pengirimnya:

- `sir:off` dan `isi:off` selalu mematikan pompa. `sir:on` ditolak selama level rendah atau sensor level rusak.
- Pompa isi ulang tidak pernah menyala saat tandon penuh, sensor level rusak, atau alarm ISI GAGAL aktif. Setiap siklus harus menaikkan air 2 cm dalam setiap 90 detik dan berakhir paling lama setelah 10 menit.
- Sensor level yang rusak mematikan kedua pompa. Semua ini tetap berjalan tanpa jaringan.

Orang asing tetap bisa mematikan pompa atau mengganti mode-nya, jadi jangan tinggalkan rak tanpa pengawasan selama memakai broker publik.

## Rencana perbaikan

- Broker pribadi dengan username, password, dan TLS, atau setidaknya ID alat yang disimpan di `rahasia.h` dan bukan di kode.
- Pemeriksaan sertifikat untuk koneksi Telegram dan Google Sheets.
- Mengirim token Google Sheets di isi permintaan, bukan di alamatnya.
