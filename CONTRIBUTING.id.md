[English](CONTRIBUTING.md) | **Bahasa Indonesia**

# Panduan kontribusi

Cara tim HydroSense bekerja di repositori ini.

## Alur kerja

1. Mulai dari `main` yang terbaru, lalu buat cabang:

   ```sh
   git switch main
   git pull
   git switch -c docs/deskripsi-singkat
   ```

2. Beri nama cabang `feat/…`, `fix/…`, `docs/…`, `ci/…`, `chore/…`, `refactor/…`, atau `test/…`, diikuti deskripsi singkat berbahasa Inggris dalam format kebab-case, misalnya `docs/hardware-guide`. Satu tujuan untuk satu cabang.
3. Buat commit kecil dengan format di bawah. Tambahkan file satu per satu sesuai namanya dan cek `git status` sebelum setiap commit.
4. Push cabang, lalu buka pull request ke `main`. Isi templatnya, termasuk apa yang belum diverifikasi.
5. Tunggu CI. Jika ada pemeriksaan yang merah, perbaiki di cabang yang sama.
6. Setelah ditinjau (oleh anggota lain, atau "LGTM" terakhir dari pembuatnya setelah membaca ulang perubahannya), pull request digabung dengan **squash merge** dan cabangnya dihapus.

`main` dilindungi: setiap perubahan masuk lewat pull request dengan pemeriksaan yang lolos.

## Pesan commit dan judul pull request

Format: `type(scope): description`. Berbahasa Inggris, kalimat perintah ("add", bukan "added"), diawali huruf kecil, tanpa titik di akhir, paling panjang 100 karakter. Isi tambahan (opsional) menjelaskan *alasannya*.

| | Nilai yang boleh |
|---|---|
| Type | `feat`, `fix`, `docs`, `refactor`, `test`, `build`, `ci`, `chore`, `style`, `perf`, `revert` |
| Scope | `firmware`, `device-test`, `apps-script`, `simulation`, `hardware`, `docs`, `ci`, `deps`, `repo`, `web` |

Contoh:

```text
feat(firmware): add HydroSense ESP32 firmware
docs(hardware): document pin map, power rails, and board headers
fix(firmware): keep both pumps off when the level sensor is not trusted
```

CI memeriksa judul pull request, dan commit squash di `main` memakai judul tersebut.

## Aturan kode

- Arduino C++ untuk Arduino IDE, satu tab untuk satu tugas (sensor, status, pompa, tampilan, jaringan, layanan).
- Semua angka yang boleh berubah masuk ke `konfigurasi.h`; semua rahasia masuk ke `rahasia.h`, dengan templat `rahasia_contoh.h`.
- Nama, komentar, dan teks Serial memakai bahasa Indonesia, singkat dan jelas.
- Tidak ada `delay()` panjang di `loop()`; jadwalkan pekerjaan dengan `millis()`.
- Tidak ada library baru tanpa alasan tertulis di pull request, serta versi yang dikunci di CI dan di [memulai](docs/getting-started.id.md).
- Perubahan pada pengaman pompa juga memperbarui [arsitektur](docs/architecture.id.md); perubahan pada pesan juga memperbarui [kontrak MQTT](docs/mqtt-contract.id.md).

Website (`web/`):

- HTML, CSS, dan JavaScript biasa. Tanpa framework, tanpa proses build, tanpa package manager: file di `web/` adalah file yang dimuat browser.
- Hanya dua pustaka di `web/vendor/` (MQTT.js dan Chart.js), dengan versi yang dikunci dan lisensinya. Pustaka baru butuh alasan tertulis.
- Satu file untuk satu tugas, diberi nama seperti tab firmware; semua setelan di `web/js/konfigurasi.js`. Teks layar berbahasa Indonesia.
- `web/js/koneksi.js` tetap menjadi file yang paling mudah dibaca: dari atas ke bawah, fungsi biasa, ada komentar sebelum setiap langkah.
- Website mengikuti [kontrak MQTT](docs/mqtt-contract.id.md) persis: menampilkan apa yang dilaporkan alat, tidak pernah menghitung status sendiri, tidak pernah menampilkan hasil perintah sebelum ack datang, dan tidak pernah mengirim perintah dengan tanda retain.
- Tidak ada rahasia di `web/`: website adalah kode publik.

## Compile di laptop

Di Arduino IDE, buka sketch lalu klik **Verify** untuk kedua board. Dengan arduino-cli (salinan bawaan Arduino IDE juga bisa), dari folder utama repositori:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 --build-path ../build/esp32 firmware/HydroSense
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --build-path ../build/doit firmware/HydroSense
```

Lakukan hal yang sama untuk `firmware/uji_perangkat` dan `simulation/wokwi/sketch`. Simpan folder build di luar repositori.

## Menjalankan website di laptop

Dari folder utama repositori:

```sh
python -m http.server 8000 --directory web
```

Buka http://localhost:8000 dan pilih **Simulasi Wokwi** (atau buka http://localhost:8000/?alat=wokwi). Jalankan [simulasi Wokwi](simulation/wokwi/README.id.md) supaya ada data live. Cek halaman di lebar HP dan laptop sebelum membuka pull request. Rinciannya: [docs/web-dashboard.id.md](docs/web-dashboard.id.md).

## Sketch Wokwi

`simulation/wokwi/sketch/sketch.ino` dibuat otomatis. Setiap kali ada perubahan di `firmware/HydroSense/`, jalankan perintah ini dari folder utama repositori, lalu commit hasilnya:

```sh
python tools/buat_sketch_wokwi.py
```

CI menjalankan skrip yang sama dengan `--check` dan gagal jika sketch-nya tertinggal.

## Dokumen

Setiap dokumen punya file bahasa Inggris (`nama.md`) dan kembaran bahasa Indonesia (`nama.id.md`) dengan struktur dan isi yang sama. Diagram mengikuti aturan yang sama: `docs/images/nama.webp` (label bahasa Inggris) dan `nama.id.webp` (label bahasa Indonesia); tangkapan layar keluaran program yang asli tetap apa adanya. Perbarui keduanya di pull request yang sama. Setiap pernyataan status diberi tanggal dan menyebut cara memastikannya: di-compile, disimulasikan, atau diuji di alat asli.

## Rahasia

Jangan pernah meng-commit `rahasia.h`, password WiFi, token bot, token Sheets, nomor HP, atau NIM. Satu-satunya alamat Apps Script yang boleh ada di repositori adalah alamat di `web/js/konfigurasi.js`, yang dipakai website untuk membaca riwayat; menulis tetap butuh token. `.gitignore` mengabaikan setiap `rahasia.h`. Jika rahasia terlanjur di-push, ganti dulu dari sumbernya (token baru, password baru), baru hapus dari repositori. Lihat [SECURITY.id.md](SECURITY.id.md).
