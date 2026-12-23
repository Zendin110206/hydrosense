[English](mqtt-contract.md) | **Bahasa Indonesia**

# Kontrak MQTT

Pesan-pesan antara alat HydroSense dan website. Website harus mengikuti halaman ini dengan tepat. Isinya ditulis dari `firmware/HydroSense/jaringan.ino` dan `pompa.ino`; jika kodenya berubah, halaman ini ikut diubah di pull request yang sama.

**Status (15 Desember 2026):** pada simulasi Wokwi tanggal 12 Desember 2026, alat tersambung ke broker publik, dan perintah yang dikirim ke topik `cmd`-nya diterima dan dijalankan (log Serial). Pada 15 Desember 2026 [dashboard web](web-dashboard.id.md) diuji terhadap kontrak ini dengan firmware di Wokwi dan dengan pesan uji (lihat [pengujian](testing.id.md#web-dashboard)). Pada 23 Desember 2026 papan asli memakai topik yang sama dengan website.

## Broker

| | Alat (ESP32) | Website |
|---|---|---|
| Broker | `broker.hivemq.com` (publik) | sama |
| Koneksi | MQTT lewat TCP, port 1883, tanpa TLS | MQTT lewat WebSocket aman: `wss://mqtt-dashboard.com:8884/mqtt` |
| Login | tidak ada | tidak ada |
| Client ID | `<DEVICE_ID>-<angka hex dari MAC pabrik chip>` | ID unik lain apa pun |

`mqtt-dashboard.com` adalah nama lain untuk server HiveMQ yang sama, tetapi hanya punya alamat IPv4. Lewat data seluler (diuji 23 Desember 2026), alamat IPv6 `broker.hivemq.com` terputus saat TLS dimulai, sehingga website tidak bisa tersambung.

Dua klien dengan client ID yang sama akan saling memutus, jadi website tidak boleh memakai ID milik alat.

Broker publik hanya untuk uji yang diawasi: siapa pun bisa membaca topik ini dan mengirim perintah. Lihat [SECURITY.id.md](../SECURITY.id.md).

## Topik

`<DEVICE_ID>` diatur di `konfigurasi.h`: `hydrosense-tt48-kel9` untuk alat asli dan `hydrosense-tt48-kel9-wokwi` untuk simulasi.

| Topik | Arah | QoS | Retained | Isi |
|---|---|---|---|---|
| `hydrosense/<DEVICE_ID>/data` | alat → website | 0 | tidak | JSON berisi semua bacaan, setiap 5 detik |
| `hydrosense/<DEVICE_ID>/status` | alat → website | 0 untuk `online`, 1 untuk `offline` | ya | `online` setelah tersambung; `offline` dari broker (Last Will) |
| `hydrosense/<DEVICE_ID>/cmd` | website → alat | 0 | **tidak** | satu perintah berupa teks biasa |
| `hydrosense/<DEVICE_ID>/ack` | alat → website | 0 | tidak | JSON balasan untuk setiap perintah |

Jangan pernah mengirim perintah dengan tanda retain: broker akan mengirim ulang perintah itu setiap kali alat tersambung lagi, dan alat akan menjalankannya lagi.

Buffer MQTT alat berukuran 512 byte, untuk seluruh pesan termasuk topiknya. Satu pesan data beserta topiknya sekitar 320 byte.

## Pesan data

Topik `hydrosense/<DEVICE_ID>/data`, setiap 5 detik selama alat tersambung. Contoh, dengan nilai seperti pada simulasi:

```json
{"t_udara":28.4,"rh":71,"t_air":24.0,"tds":682,"tds_mv":1658,"tds_estimasi":0,"level":71,"jarak_cm":12.2,"st":{"tds":0,"suhu":0,"level":0,"total":0},"err":{"sonar":0,"ds18b20":0,"tds":0,"dht":0},"pompa_sir":1,"pompa_isi":0,"mode_sir":0,"mode_isi":0,"isi_gagal":0,"uptime":125}
```

| Field | Tipe | Satuan | Arti |
|---|---|---|---|
| `t_udara` | angka atau `null` | °C, 1 desimal | Suhu udara (DHT22). `null` jika belum ada bacaan yang bagus atau DHT22 rusak |
| `rh` | angka atau `null` | %, bilangan bulat | Kelembapan udara (DHT22). Aturan `null` sama |
| `t_air` | angka | °C, 1 desimal | Suhu air (DS18B20): bacaan bagus terakhir, 25,0 sebelum bacaan pertama |
| `tds` | angka | ppm, bilangan bulat | Kadar nutrisi, sudah dikoreksi suhu air |
| `tds_mv` | angka | mV, bilangan bulat | Rata-rata tegangan sensor TDS, berguna untuk kalibrasi |
| `tds_estimasi` | 0 atau 1 | | 1 jika DS18B20 rusak dan TDS dihitung dengan 25 °C |
| `level` | angka | %, bilangan bulat | Level tandon: 0 kosong, 100 penuh |
| `jarak_cm` | angka | cm, 1 desimal | Jarak bagus terakhir dari sensor ke permukaan air |
| `st.tds`, `st.suhu`, `st.level` | 0–2 | | Status TDS, suhu air, dan level |
| `st.total` | 0–3 | | Status keseluruhan |
| `err.sonar`, `err.ds18b20`, `err.tds`, `err.dht` | 0 atau 1 | | 1 = sensor itu dinyatakan rusak |
| `pompa_sir`, `pompa_isi` | 0 atau 1 | | Pompa sirkulasi / isi ulang benar-benar menyala (1) atau mati (0) |
| `mode_sir`, `mode_isi` | 0–2 | | Mode pompa |
| `isi_gagal` | 0 atau 1 | | 1 selama alarm ISI GAGAL (gagal isi ulang) aktif |
| `uptime` | angka | detik | Lama ESP32 menyala |

| Kode | Status | | Kode | Mode |
|---|---|---|---|---|
| 0 | NORMAL | | 0 | Auto |
| 1 | WASPADA | | 1 | On |
| 2 | BAHAYA | | 2 | Off |
| 3 | SENSOR ERROR | | | |

Cara website membacanya:

- Tampilkan `st.total` sebagai status utama. Jika nilainya 3, sebutkan sensor yang rusak dari `err`.
- Jika `err.sonar` bernilai 1, `level` dan `jarak_cm` adalah nilai lama (atau 0 sebelum bacaan bagus pertama). Tampilkan sebagai nilai yang tidak bisa dipercaya.
- Jika `err.ds18b20` bernilai 1, `t_air` adalah nilai bagus terakhir dan `tds_estimasi` bernilai 1.

## Perintah

Topik `hydrosense/<DEVICE_ID>/cmd`. Isinya teks biasa: satu perintah, boleh diikuti `#` dan nomor perintah yang dipilih website, contohnya `sir:off#12`. Alat membuang spasi dan baris baru di sekitarnya. Perintah memakai huruf kecil dan harus persis sama. Pakai hanya huruf, angka, `:`, dan `#`.

| Perintah | Akibat | Ditolak jika (`alasan` di balasan) |
|---|---|---|
| `sir:auto` | Pompa sirkulasi ke mode Auto | tidak pernah |
| `sir:on` | Pompa sirkulasi ke mode On (menyala selama aturan pengaman mengizinkan) | sensor level rusak (`sensor level error`); pompa sirkulasi terkunci karena level rendah (`level rendah`) |
| `sir:off` | Pompa sirkulasi ke mode Off: pompa mati | tidak pernah |
| `isi:auto` | Pompa isi ulang ke mode Auto | tidak pernah |
| `isi:on` | Mulai satu siklus isi ulang sekarang, lalu kembali ke Auto | sensor level rusak (`sensor level error`); ISI GAGAL aktif (`isi gagal, reset dulu`); level sudah 80 % atau lebih (`tandon sudah penuh`) |
| `isi:off` | Pompa isi ulang ke mode Off: pompa mati | tidak pernah |
| `reset` | Menghapus alarm ISI GAGAL | sensor level rusak (`sensor level error`) |
| selain itu | tidak ada | selalu (`perintah tidak dikenal`) |

Perintah yang diterima langsung berlaku; alat tidak menunggu putaran 2 detik berikutnya. Mode hanya disimpan di memori: setelah restart, kedua pompa kembali ke Auto.

## Balasan (ack)

Topik `hydrosense/<DEVICE_ID>/ack`, dikirim tepat setelah setiap perintah.

```json
{"id":"12","cmd":"sir:off","hasil":"diterima","alasan":"","pompa_sir":0,"pompa_isi":0,"mode_sir":2,"mode_isi":0}
```

Contoh perintah yang ditolak, dikirim saat tandon hampir kosong dan pompa isi ulang sedang menyala:

```json
{"id":"13","cmd":"sir:on","hasil":"ditolak","alasan":"level rendah","pompa_sir":0,"pompa_isi":1,"mode_sir":0,"mode_isi":0}
```

| Field | Arti |
|---|---|
| `id` | Teks setelah `#`, berupa string; `""` jika tidak dikirim |
| `cmd` | Perintah yang diterima, tanpa `#` dan nomornya |
| `hasil` | `diterima` atau `ditolak` |
| `alasan` | `""` jika diterima, selain itu salah satu alasan di tabel di atas |
| `pompa_sir`, `pompa_isi` | Keadaan pompa setelah perintah: 1 menyala, 0 mati |
| `mode_sir`, `mode_isi` | Mode pompa setelah perintah: 0 Auto, 1 On, 2 Off |

Tampilkan kepada pengguna apa yang dikatakan balasan, bukan apa yang diminta tombol. [Dashboard web](web-dashboard.id.md) (flowchart di bawah, Gambar 6.4 proposal) menunggu ack paling lama 5 detik; jika tidak datang, website menampilkan bahwa perintah tidak terkonfirmasi.

![Flowchart website](images/dashboard.id.webp)

## Online dan offline

Saat menyambung, alat mendaftarkan Last Will ke broker: pesan `offline`, QoS 1, retained, di `.../status`. Setelah itu alat mengirim `online` (retained) di topik yang sama dan subscribe ke `.../cmd`. Jika alat hilang tanpa memutus koneksi (listrik mati, WiFi putus), broker yang mengirim `offline` atas namanya setelah koneksinya habis waktu. Karena kedua pesan itu retained, website yang baru tersambung langsung melihat keadaan terakhir.

Habis waktu itu butuh sedikit jeda, jadi perhatikan juga datanya: jika tidak ada pesan data selama sekitar 15 detik (tiga interval), anggap bacaannya sudah basi.
